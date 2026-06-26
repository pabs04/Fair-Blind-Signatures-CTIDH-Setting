#define _POSIX_C_SOURCE 200809L

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "challenge_hash.h"
#include "multikeygen.h"
#include "perm.h"
#include "public_key_seed.h"
#include "user_simulation.h"
#include "../main/cycle.h"
#include "../src/common/fp/fp-counters.h"
#include "../src/common/rng.h"

#ifndef GLOBAL_COUNTERS
#define GLOBAL_COUNTERS 0
#endif

#define PK_AT(a, j, k, i) ((a)[(j) * (k) + (i)])
#define MU_AT(a, j, mu, i) ((a)[(j) * (mu) + (i)])

typedef struct {
    ticks cycles;
    struct timespec time;
} metric_start_t;

static uint64_t timespec_diff_ns(struct timespec start, struct timespec end)
{
    uint64_t sec = (uint64_t)(end.tv_sec - start.tv_sec);
    uint64_t nsec;

    if (end.tv_nsec >= start.tv_nsec) {
        nsec = (uint64_t)(end.tv_nsec - start.tv_nsec);
    } else {
        sec--;
        nsec = (uint64_t)(1000000000L + end.tv_nsec - start.tv_nsec);
    }
    return sec * 1000000000ULL + nsec;
}

static void metric_begin(metric_start_t *start)
{
    fbs_counters_reset();
    init_counters();
    clock_gettime(CLOCK_MONOTONIC, &start->time);
    start->cycles = getticks();
}

static void metric_end(fbs_stage_metrics_t *metrics, const metric_start_t *start)
{
    struct timespec end_time;
    ticks end_cycles = getticks();

    clock_gettime(CLOCK_MONOTONIC, &end_time);
    metrics->cycles = (uint64_t)(end_cycles - start->cycles);
    metrics->milliseconds = (double)timespec_diff_ns(start->time, end_time) / 1000000.0;
#if GLOBAL_COUNTERS != 0
    metrics->fp_mul = fpmul;
    metrics->fp_sqr = fpsqr;
    metrics->fp_add = fpadd;
#else
    metrics->fp_mul = 0;
    metrics->fp_sqr = 0;
    metrics->fp_add = 0;
#endif
    metrics->fbs = fbs_counters_get();
}

static void metric_add(fbs_stage_metrics_t *out, const fbs_stage_metrics_t *in)
{
    out->cycles += in->cycles;
    out->milliseconds += in->milliseconds;
    out->fp_mul += in->fp_mul;
    out->fp_sqr += in->fp_sqr;
    out->fp_add += in->fp_add;
    out->fbs.group_actions += in->fbs.group_actions;
    out->fbs.seed_refreshes += in->fbs.seed_refreshes;
}

static void *calloc_array(size_t count, size_t size)
{
    if (count == 0 || size == 0 || count > ((size_t)-1) / size)
        return NULL;
    return calloc(count, size);
}

static int append_bytes(uint8_t **cursor, size_t *remaining,
                        const void *src, size_t len)
{
    if (*remaining < len)
        return -1;
    memcpy(*cursor, src, len);
    *cursor += len;
    *remaining -= len;
    return 0;
}

static int build_hash_input(uint8_t *buf, size_t buf_len,
                            const fbs_user_params_t *params,
                            const public_key *z, const public_key *pk_user,
                            const size_t *pi, const uint8_t *u,
                            const uint8_t *v, size_t fairness_bytes)
{
    static const uint8_t domain[] = "FBS-user-sim-v1";
    uint8_t *cursor = buf;
    size_t remaining = buf_len;
    uint64_t k64 = (uint64_t)params->k;
    uint64_t mu64 = (uint64_t)params->mu;

    if (append_bytes(&cursor, &remaining, domain, sizeof(domain)) != 0 ||
        append_bytes(&cursor, &remaining, &k64, sizeof(k64)) != 0 ||
        append_bytes(&cursor, &remaining, &mu64, sizeof(mu64)) != 0)
        return -1;

    for (size_t i = 0; i < params->mu; i++) {
        if (append_bytes(&cursor, &remaining, &z[pi[i]], sizeof(public_key)) != 0)
            return -1;
    }

    return append_bytes(&cursor, &remaining, pk_user,
                        params->k * sizeof(public_key)) ||
           append_bytes(&cursor, &remaining, u, fairness_bytes) ||
           append_bytes(&cursor, &remaining, v, fairness_bytes) ||
           append_bytes(&cursor, &remaining, params->message, params->message_len) ||
           append_bytes(&cursor, &remaining, params->user_id, params->user_id_len);
}

static int sample_open_set(bool *opened, size_t rounds, size_t open_count)
{
    size_t *permutation = calloc_array(rounds, sizeof(size_t));
    if (!permutation || sample_perm(permutation, rounds) != 0) {
        free(permutation);
        return -1;
    }
    for (size_t i = 0; i < open_count; i++)
        opened[permutation[i]] = true;
    free(permutation);
    return 0;
}

static int private_key_term(const private_key *key, size_t idx)
{
    if (!key || idx >= WOMBATKEYS || key->directions[idx] == 0)
        return 0;
    return key->directions[idx] == 2 ? -(int)key->ells[idx] : (int)key->ells[idx];
}

static void compose_private_key(private_key *out, const private_key *a,
                                const private_key *b)
{
    memset(out, 0, sizeof(*out));
    for (size_t i = 0; i < WOMBATKEYS; i++) {
        int value = private_key_term(a, i) + private_key_term(b, i);
        if (value < 0) {
            out->directions[i] = 2;
            out->ells[i] = (uint8_t)(-value);
        } else if (value > 0) {
            out->directions[i] = 1;
            out->ells[i] = (uint8_t)value;
        }
    }
}

static void append_private_key(private_key *acc, const private_key *term)
{
    private_key tmp;
    compose_private_key(&tmp, acc, term);
    *acc = tmp;
}

static void invert_private_key(private_key *out, const private_key *in)
{
    memcpy(out, in, sizeof(*out));
    for (size_t i = 0; i < WOMBATKEYS; i++) {
        if (out->directions[i] == 1)
            out->directions[i] = 2;
        else if (out->directions[i] == 2)
            out->directions[i] = 1;
    }
}

int fbs_user_params_validate(const fbs_user_params_t *params)
{
    if (!params || params->lambda_bits == 0 || params->k == 0 || params->mu == 0 ||
        params->rounds == 0 || params->open_count > params->rounds ||
        (params->mu % 2) != 0 ||
        (params->message_len != 0 && !params->message) ||
        (params->user_id_len != 0 && !params->user_id))
        return -1;
    return 0;
}

size_t fbs_user_fairness_bytes(const fbs_user_params_t *params)
{
    return !params || params->lambda_bits == 0 ? 0 : (params->lambda_bits + 7) / 8;
}

void fbs_user_inputs_init(fbs_user_inputs_t *inputs)
{
    if (inputs)
        memset(inputs, 0, sizeof(*inputs));
}

void fbs_user_inputs_free(fbs_user_inputs_t *inputs)
{
    if (!inputs)
        return;
    free(inputs->pk);
    free(inputs->sk);
    free(inputs->signer_pk);
    free(inputs->commitments);
    free(inputs->signer_t);
    free(inputs->signer_sigma);
    free(inputs->signer_h);
    free(inputs->u);
    free(inputs->alpha);
    free(inputs->v);
    fbs_user_inputs_init(inputs);
}

int fbs_prepare_simulated_inputs(const fbs_user_params_t *params,
                                 fbs_user_inputs_t *inputs,
                                 fbs_stage_metrics_t *metrics)
{
    metric_start_t start;
    size_t fairness_bytes;

    if (fbs_user_params_validate(params) != 0 || !inputs)
        return -1;
    fairness_bytes = fbs_user_fairness_bytes(params);
    fbs_user_inputs_free(inputs);

    inputs->pk = calloc_array(params->k, sizeof(public_key));
    inputs->sk = calloc_array(params->k, sizeof(private_key));
    inputs->signer_pk = calloc_array(params->rounds * params->k, sizeof(public_key));
    inputs->commitments = calloc_array(params->rounds * params->mu, sizeof(public_key));
    inputs->signer_t = calloc_array(params->rounds * params->k, sizeof(private_key));
    inputs->signer_sigma = calloc_array(params->rounds * params->k, sizeof(size_t));
    inputs->signer_h = calloc_array(params->rounds * params->mu, sizeof(private_key));
    inputs->u = calloc_array(params->rounds * fairness_bytes, sizeof(uint8_t));
    inputs->alpha = calloc_array(params->rounds * fairness_bytes, sizeof(uint8_t));
    inputs->v = calloc_array(params->rounds * fairness_bytes, sizeof(uint8_t));
    if (!inputs->pk || !inputs->sk || !inputs->signer_pk || !inputs->commitments ||
        !inputs->signer_t || !inputs->signer_sigma || !inputs->signer_h ||
        !inputs->u || !inputs->alpha || !inputs->v) {
        fbs_user_inputs_free(inputs);
        return -1;
    }

    metric_begin(&start);
    multikeygen(inputs->pk, inputs->sk, params->k);
    for (size_t j = 0; j < params->rounds; j++) {
        for (size_t i = 0; i < params->k; i++)
            ctidh_private(&PK_AT(inputs->signer_t, j, params->k, i));
        if (sample_perm(&PK_AT(inputs->signer_sigma, j, params->k, 0), params->k) != 0)
            goto failure;
        randombytes(&inputs->u[j * fairness_bytes], fairness_bytes);
        randombytes(&inputs->alpha[j * fairness_bytes], fairness_bytes);
        randombytes(&inputs->v[j * fairness_bytes], fairness_bytes);
    }

#if defined(_OPENMP)
    #pragma omp parallel for collapse(2) schedule(static)
#endif
    for (size_t j = 0; j < params->rounds; j++) {
        for (size_t i = 0; i < params->k; i++) {
            size_t idx = PK_AT(inputs->signer_sigma, j, params->k, i);
            fbs_counter_group_action();
            action(&PK_AT(inputs->signer_pk, j, params->k, i), &inputs->pk[idx],
                   &PK_AT(inputs->signer_t, j, params->k, idx));
            fbs_refresh_public_key_seed(&PK_AT(inputs->signer_pk, j, params->k, i));
        }
    }

#if defined(_OPENMP)
    #pragma omp parallel for collapse(2) schedule(static)
#endif
    for (size_t j = 0; j < params->rounds; j++) {
        for (size_t i = 0; i < params->mu; i++) {
            private_key h;
            ctidh_private(&h);
            MU_AT(inputs->signer_h, j, params->mu, i) = h;
            fbs_counter_group_action();
            action(&MU_AT(inputs->commitments, j, params->mu, i), &base, &h);
            fbs_refresh_public_key_seed(&MU_AT(inputs->commitments, j, params->mu, i));
        }
    }
    if (metrics)
        metric_end(metrics, &start);
    return 0;

failure:
    fbs_user_inputs_free(inputs);
    return -1;
}

int fbs_user_simulate(const fbs_user_params_t *params,
                      const fbs_user_inputs_t *inputs,
                      fbs_user_report_t *report)
{
    public_key *pk_user = NULL, *z = NULL, *final_z = NULL;
    private_key *user_t = NULL, *blindings = NULL, *final_s = NULL, *final_t = NULL;
    uint32_t *challenge = NULL, *challenge_prime = NULL;
    size_t *user_sigma = NULL, *pi = NULL, *pi_inv = NULL, *combined_sigma = NULL,
           *final_sigma = NULL;
    bool *opened = NULL;
    uint8_t *hash_buf = NULL;
    size_t hash_buf_len, fairness_bytes;
    metric_start_t stage_start;
    int rc = -1;

    if (fbs_user_params_validate(params) != 0 || !inputs || !report ||
        !inputs->pk || !inputs->sk || !inputs->signer_pk || !inputs->commitments ||
        !inputs->signer_t || !inputs->signer_sigma || !inputs->signer_h ||
        !inputs->u || !inputs->alpha || !inputs->v)
        return -1;

    memset(report, 0, sizeof(*report));
    fairness_bytes = fbs_user_fairness_bytes(params);
    pk_user = calloc_array(params->rounds * params->k, sizeof(public_key));
    z = calloc_array(params->rounds * params->mu, sizeof(public_key));
    user_t = calloc_array(params->rounds * params->k, sizeof(private_key));
    blindings = calloc_array(params->rounds * params->mu, sizeof(private_key));
    challenge = calloc_array(params->rounds * params->mu, sizeof(uint32_t));
    challenge_prime = calloc_array(params->rounds * params->mu, sizeof(uint32_t));
    user_sigma = calloc_array(params->rounds * params->k, sizeof(size_t));
    pi = calloc_array(params->rounds * params->mu, sizeof(size_t));
    pi_inv = calloc_array(params->mu, sizeof(size_t));
    combined_sigma = calloc_array(params->k, sizeof(size_t));
    final_sigma = calloc_array(params->rounds * params->k, sizeof(size_t));
    final_s = calloc_array(params->rounds * params->mu, sizeof(private_key));
    final_t = calloc_array(params->rounds * params->k, sizeof(private_key));
    final_z = calloc_array(params->rounds * params->mu, sizeof(public_key));
    opened = calloc_array(params->rounds, sizeof(bool));
    hash_buf_len = sizeof("FBS-user-sim-v1") + 2 * sizeof(uint64_t) +
        params->mu * sizeof(public_key) + params->k * sizeof(public_key) +
        2 * fairness_bytes + params->message_len + params->user_id_len;
    hash_buf = calloc_array(hash_buf_len, sizeof(uint8_t));
    if (!pk_user || !z || !user_t || !blindings || !challenge || !challenge_prime ||
        !user_sigma || !pi || !pi_inv || !combined_sigma || !final_sigma ||
        !final_s || !final_t || !final_z || !opened || !hash_buf)
        goto cleanup;

    metric_begin(&stage_start);
    for (size_t j = 0; j < params->rounds; j++) {
        size_t *sigma_j = &PK_AT(user_sigma, j, params->k, 0);
        for (size_t i = 0; i < params->k; i++)
            ctidh_private(&PK_AT(user_t, j, params->k, i));
        if (sample_perm(sigma_j, params->k) != 0)
            goto cleanup;
    }

#if defined(_OPENMP)
    #pragma omp parallel for collapse(2) schedule(static)
#endif
    for (size_t j = 0; j < params->rounds; j++) {
        for (size_t i = 0; i < params->k; i++) {
            size_t idx = PK_AT(user_sigma, j, params->k, i);
            fbs_counter_group_action();
            action(&PK_AT(pk_user, j, params->k, i),
                   &PK_AT(inputs->signer_pk, j, params->k, idx),
                   &PK_AT(user_t, j, params->k, idx));
            fbs_refresh_public_key_seed(&PK_AT(pk_user, j, params->k, i));
        }
    }

#if defined(_OPENMP)
    #pragma omp parallel for collapse(2) schedule(static)
#endif
    for (size_t j = 0; j < params->rounds; j++) {
        for (size_t i = 0; i < params->mu; i++) {
            ctidh_private(&MU_AT(blindings, j, params->mu, i));
            fbs_counter_group_action();
            action(&MU_AT(z, j, params->mu, i), &MU_AT(inputs->commitments, j, params->mu, i),
                   &MU_AT(blindings, j, params->mu, i));
            fbs_refresh_public_key_seed(&MU_AT(z, j, params->mu, i));
        }
    }

    for (size_t j = 0; j < params->rounds; j++) {
        size_t *pi_j = &MU_AT(pi, j, params->mu, 0);
        uint32_t *challenge_j = &MU_AT(challenge, j, params->mu, 0);
        uint32_t *challenge_prime_j = &MU_AT(challenge_prime, j, params->mu, 0);
        if (sample_perm(pi_j, params->mu) != 0 || invert_perm(pi_inv, pi_j, params->mu) != 0 ||
            build_hash_input(hash_buf, hash_buf_len, params,
                             &MU_AT(z, j, params->mu, 0), &PK_AT(pk_user, j, params->k, 0),
                             pi_j, &inputs->u[j * fairness_bytes],
                             &inputs->v[j * fairness_bytes], fairness_bytes) != 0 ||
            fbs_hash_to_challenge_vector(challenge_j, params->mu, params->k,
                                         hash_buf, hash_buf_len) != 0)
            goto cleanup;
        for (size_t i = 0; i < params->mu; i++) {
            uint32_t value = challenge_j[pi_inv[i]];
            challenge_prime_j[i] = (uint32_t)(PK_AT(user_sigma, j, params->k, value - 1) + 1);
        }
    }
    metric_end(&report->challenges, &stage_start);

    metric_begin(&stage_start);
    if (sample_open_set(opened, params->rounds, params->open_count) != 0)
        goto cleanup;
    for (size_t j = 0; j < params->rounds; j++)
        if (opened[j])
            report->opened++;
    metric_end(&report->cut_and_choose, &stage_start);

    metric_begin(&stage_start);
    for (size_t j = 0; j < params->rounds; j++) {
        if (opened[j])
            continue;
        if (compose_perm(combined_sigma, &PK_AT(inputs->signer_sigma, j, params->k, 0),
                         &PK_AT(user_sigma, j, params->k, 0), params->k) != 0 ||
            invert_perm(pi_inv, &MU_AT(pi, j, params->mu, 0), params->mu) != 0)
            goto cleanup;
        memcpy(&PK_AT(final_sigma, j, params->k, 0), combined_sigma, params->k * sizeof(size_t));
        for (size_t i = 0; i < params->mu; i++) {
            uint32_t c = MU_AT(challenge_prime, j, params->mu, i);
            size_t out_i = pi_inv[i];
            size_t signer_index;
            private_key t_inv, signer_t_inv, sk_inv;
            if (c == 0 || c > params->k)
                goto cleanup;
            signer_index = PK_AT(inputs->signer_sigma, j, params->k, c - 1);
            if (signer_index >= params->k)
                goto cleanup;
            invert_private_key(&t_inv, &PK_AT(user_t, j, params->k, c - 1));
            invert_private_key(&signer_t_inv, &PK_AT(inputs->signer_t, j, params->k, signer_index));
            invert_private_key(&sk_inv, &inputs->sk[signer_index]);
            MU_AT(final_s, j, params->mu, out_i) = MU_AT(blindings, j, params->mu, i);
            append_private_key(&MU_AT(final_s, j, params->mu, out_i),
                               &MU_AT(inputs->signer_h, j, params->mu, i));
            append_private_key(&MU_AT(final_s, j, params->mu, out_i), &signer_t_inv);
            append_private_key(&MU_AT(final_s, j, params->mu, out_i), &sk_inv);
            append_private_key(&MU_AT(final_s, j, params->mu, out_i), &t_inv);
            MU_AT(final_z, j, params->mu, out_i) = MU_AT(z, j, params->mu, i);
        }
        for (size_t i = 0; i < params->k; i++) {
            size_t user_idx = PK_AT(user_sigma, j, params->k, i);
            size_t origin_idx = combined_sigma[i];
            if (user_idx >= params->k || origin_idx >= params->k)
                goto cleanup;
            compose_private_key(&PK_AT(final_t, j, params->k, origin_idx),
                                &PK_AT(user_t, j, params->k, user_idx),
                                &PK_AT(inputs->signer_t, j, params->k, origin_idx));
        }
        report->signed_transcripts++;
    }
    metric_end(&report->finalize, &stage_start);
    metric_add(&report->total_user, &report->challenges);
    metric_add(&report->total_user, &report->cut_and_choose);
    metric_add(&report->total_user, &report->finalize);
    rc = 0;

cleanup:
    free(pk_user); free(z); free(user_t); free(blindings); free(challenge);
    free(challenge_prime); free(user_sigma); free(pi); free(pi_inv);
    free(combined_sigma); free(final_sigma); free(final_s); free(final_t);
    free(final_z); free(opened); free(hash_buf);
    return rc;
}
