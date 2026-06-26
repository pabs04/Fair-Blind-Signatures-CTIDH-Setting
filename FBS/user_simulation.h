#ifndef FBS_USER_SIMULATION_H
#define FBS_USER_SIMULATION_H

#include <stddef.h>
#include <stdint.h>

#ifndef NAMESPACE_NAME
#define NAMESPACE_NAME CTIDH
#endif
#ifndef CTIDH
#define CTIDH
#endif
#ifndef GMP
#define GMP
#endif
#if !defined(P2047m1l226) && !defined(P2047m4l205) && !defined(P2047m6l194) && !defined(P2047m7l188)
#define P2047m6l194
#endif

#include "../src/CTIDH/ctidh.h"
#include "fbs_counters.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint64_t cycles;
    double milliseconds;
    uint64_t fp_mul;
    uint64_t fp_sqr;
    uint64_t fp_add;
    fbs_counters_t fbs;
} fbs_stage_metrics_t;

typedef struct {
    size_t lambda_bits;
    size_t k;
    size_t mu;
    size_t rounds;
    size_t open_count;
    const uint8_t *message;
    size_t message_len;
    const uint8_t *user_id;
    size_t user_id_len;
} fbs_user_params_t;

/* Local User keys plus the Signer and Judge material for all 2N rounds. */
typedef struct {
    public_key *pk;
    private_key *sk;
    public_key *signer_pk;
    public_key *commitments;
    private_key *signer_t;
    size_t *signer_sigma;
    private_key *signer_h;
    uint8_t *u;
    uint8_t *alpha;
    uint8_t *v;
} fbs_user_inputs_t;

/* Per-phase metrics remain available internally; CSV output aggregates them. */
typedef struct {
    fbs_stage_metrics_t input_setup;
    fbs_stage_metrics_t total_user;
    fbs_stage_metrics_t challenges;
    fbs_stage_metrics_t cut_and_choose;
    fbs_stage_metrics_t finalize;
    size_t opened;
    size_t signed_transcripts;
} fbs_user_report_t;

int fbs_user_params_validate(const fbs_user_params_t *params);
size_t fbs_user_fairness_bytes(const fbs_user_params_t *params);
void fbs_user_inputs_init(fbs_user_inputs_t *inputs);
void fbs_user_inputs_free(fbs_user_inputs_t *inputs);

/* Simulate the Signer/Judge setup material required by the User. */
int fbs_prepare_simulated_inputs(const fbs_user_params_t *params,
                                 fbs_user_inputs_t *inputs,
                                 fbs_stage_metrics_t *metrics);

/* Execute User challenges, cut-and-choose, and final signature composition. */
int fbs_user_simulate(const fbs_user_params_t *params,
                      const fbs_user_inputs_t *inputs,
                      fbs_user_report_t *report);

#ifdef __cplusplus
}
#endif

#endif
