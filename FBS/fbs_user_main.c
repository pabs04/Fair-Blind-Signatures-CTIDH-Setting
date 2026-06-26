#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "user_simulation.h"

#ifndef BITS
#define BITS unknown
#endif

#define STR2(x) #x
#define STR(x) STR2(x)

typedef struct {
    const char *name;
    size_t lambda_bits;
    size_t k;
    size_t mu;
    size_t n;
} bench_case_t;

static const uint8_t default_message[] = "FBS benchmark message";
static const uint8_t default_user_id[] = "user@example";

static void usage(const char *argv0)
{
    printf("usage:\n");
    printf("  %s\n", argv0);
    printf("  %s -run lambda_bits k mu rounds open_count\n", argv0);
    printf("  %s -bench-fbs runs\n", argv0);
    printf("  %s -bench-fbs-one Toy|Small|Medium|Large runs\n", argv0);
    printf("\n");
    printf("FBS profiles use rounds = 2N and open_count = N.\n");
    printf("Each run simulates setup, challenges, cut-and-choose, and finalization.\n");
}

static void set_raw_params(fbs_user_params_t *params, size_t lambda_bits,
                           size_t k, size_t mu,
                           size_t rounds, size_t open_count)
{
    params->lambda_bits = lambda_bits;
    params->k = k;
    params->mu = mu;
    params->rounds = rounds;
    params->open_count = open_count;
    params->message = default_message;
    params->message_len = sizeof(default_message) - 1;
    params->user_id = default_user_id;
    params->user_id_len = sizeof(default_user_id) - 1;
}

static void set_case_params(fbs_user_params_t *params, const bench_case_t *bench)
{
    set_raw_params(params, bench->lambda_bits, bench->k, bench->mu,
                   2 * bench->n, bench->n);
}

/*
 * Compact signing output: header, then one s/t/sigma/alpha/v record for each
 * unopened transcript.  The z curves are computed by the simulator but are not
 * serialized in the signature byte estimate.
 */
static size_t signature_bytes(const fbs_user_params_t *params)
{
    const size_t header_bytes = 4 + 1 + 4 * sizeof(uint64_t);
    size_t fairness_bytes;
    size_t round_bytes;
    size_t count;

    if (fbs_user_params_validate(params) != 0)
        return 0;

    fairness_bytes = fbs_user_fairness_bytes(params);
    count = params->rounds - params->open_count;
    round_bytes = sizeof(uint64_t) +
        params->mu * sizeof(private_key) +
        params->k * sizeof(private_key) + params->k * sizeof(uint64_t) +
        2 * fairness_bytes;

    if (round_bytes == 0 || count > (((size_t)-1) - header_bytes) / round_bytes)
        return 0;

    return header_bytes + count * round_bytes;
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

static void print_metric_csv(const char *profile, long long run,
                             const fbs_user_params_t *params,
                             const fbs_stage_metrics_t *m)
{
    printf("%s,%lld,%s,%zu,%zu,%zu,%zu,%zu,%.6f,%llu,%llu,%llu,%llu,%llu,%zu,%zu,%zu\n",
           STR(BITS), run, profile,
           params->lambda_bits, params->k, params->mu, params->open_count,
           params->rounds,
           m->milliseconds,
           (unsigned long long)m->cycles,
           (unsigned long long)m->fp_mul,
           (unsigned long long)m->fp_sqr,
           (unsigned long long)m->fp_add,
           (unsigned long long)m->fbs.group_actions,
           params->k * sizeof(public_key),
           params->k * sizeof(private_key),
           signature_bytes(params));
}

static int run_once(const char *profile, long long run,
                    const fbs_user_params_t *params, int csv)
{
    fbs_user_inputs_t inputs;
    fbs_user_report_t report;
    fbs_stage_metrics_t setup_metric;
    fbs_stage_metrics_t total_metric;
    int rc = -1;

    fbs_user_inputs_init(&inputs);
    memset(&report, 0, sizeof(report));
    memset(&setup_metric, 0, sizeof(setup_metric));
    memset(&total_metric, 0, sizeof(total_metric));

    if (fbs_prepare_simulated_inputs(params, &inputs, &setup_metric) != 0)
        goto cleanup;
    if (fbs_user_simulate(params, &inputs, &report) != 0)
        goto cleanup;
    report.input_setup = setup_metric;

    metric_add(&total_metric, &report.input_setup);
    metric_add(&total_metric, &report.total_user);

    if (csv) {
        print_metric_csv(profile, run, params, &total_metric);
    } else {
        printf("FBS user simulation (%s)\n", STR(BITS));
        printf("  params: lambda=%zu kappa=%zu mu=%zu rounds=%zu open=%zu\n",
               params->lambda_bits, params->k, params->mu,
               params->rounds, params->open_count);
        printf("  total: %.3f ms, cycles=%llu, fp_mul=%llu, group_actions=%llu\n",
               total_metric.milliseconds,
               (unsigned long long)total_metric.cycles,
               (unsigned long long)total_metric.fp_mul,
               (unsigned long long)total_metric.fbs.group_actions);
        printf("  stages: setup=%.3f ms, challenges=%.3f ms, cut-and-choose=%.3f ms, finalize=%.3f ms\n",
               report.input_setup.milliseconds, report.challenges.milliseconds,
               report.cut_and_choose.milliseconds, report.finalize.milliseconds);
        printf("  sizes: public key=%zu bytes, signer secret key=%zu bytes, signature=%zu bytes\n",
               params->k * sizeof(public_key),
               params->k * sizeof(private_key), signature_bytes(params));
    }

    rc = 0;

cleanup:
    fbs_user_inputs_free(&inputs);
    return rc;
}

static const bench_case_t fbs_table_cases[] = {
    {"Toy", 64, 8, 8, 4},
    {"Small", 128, 16, 16, 8},
    {"Medium", 128, 32, 32, 20},
    {"Large", 128, 64, 64, 40},
};

static void print_benchmark_header(void)
{
    printf("param_set,run,profile,lambda_bits,kappa,mu,N,rounds,time_ms,cycles,fp_mul,fp_sqr,fp_add,group_actions,public_key_bytes,signer_secret_key_bytes,signature_bytes\n");
}

static int run_fbs_table(long long runs)
{
    print_benchmark_header();

    for (size_t c = 0; c < sizeof(fbs_table_cases) / sizeof(fbs_table_cases[0]); c++) {
        fbs_user_params_t params;
        set_case_params(&params, &fbs_table_cases[c]);

        for (long long run = 0; run < runs; run++) {
            if (run_once(fbs_table_cases[c].name, run, &params, 1) != 0)
                return -1;
        }
    }

    return 0;
}

static int run_fbs_profile(const char *profile, long long runs)
{
    print_benchmark_header();

    for (size_t c = 0; c < sizeof(fbs_table_cases) / sizeof(fbs_table_cases[0]); c++) {
        if (strcmp(profile, fbs_table_cases[c].name) != 0)
            continue;

        fbs_user_params_t params;
        set_case_params(&params, &fbs_table_cases[c]);

        for (long long run = 0; run < runs; run++) {
            if (run_once(fbs_table_cases[c].name, run, &params, 1) != 0)
                return -1;
        }
        return 0;
    }

    fprintf(stderr, "Unknown FBS profile '%s'. Use Toy, Small, Medium, or Large.\n",
            profile);
    return -1;
}

int main(int argc, char **argv)
{
    fbs_user_params_t params;

    if (argc == 1) {
        set_raw_params(&params, 64, 1, 2, 1, 0);
        if (run_once("quick", 0, &params, 0) != 0) {
            fprintf(stderr, "FBS user input preparation failed\n");
            return 1;
        }
        return 0;
    }

    if (argc == 3 && strcmp(argv[1], "-bench-fbs") == 0) {
        long long runs = atoll(argv[2]);
        if (runs <= 0) {
            usage(argv[0]);
            return 1;
        }
        return run_fbs_table(runs) == 0 ? 0 : 1;
    }

    if (argc == 4 && strcmp(argv[1], "-bench-fbs-one") == 0) {
        long long runs = atoll(argv[3]);
        if (runs <= 0) {
            usage(argv[0]);
            return 1;
        }
        return run_fbs_profile(argv[2], runs) == 0 ? 0 : 1;
    }

    if (argc == 7 && strcmp(argv[1], "-run") == 0) {
        size_t lambda_bits = (size_t)strtoull(argv[2], NULL, 10);
        size_t k = (size_t)strtoull(argv[3], NULL, 10);
        size_t mu = (size_t)strtoull(argv[4], NULL, 10);
        size_t rounds = (size_t)strtoull(argv[5], NULL, 10);
        size_t open_count = (size_t)strtoull(argv[6], NULL, 10);
        set_raw_params(&params, lambda_bits, k, mu, rounds, open_count);

        if (fbs_user_params_validate(&params) != 0) {
            usage(argv[0]);
            return 1;
        }

        return run_once("custom", 0, &params, 0) == 0 ? 0 : 1;
    }

    usage(argv[0]);
    return 1;
}
