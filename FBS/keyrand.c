#include <stdint.h>
#include <string.h>

#ifdef _OPENMP
#include <omp.h>
#endif

#include "fbs_counters.h"
#include "keyrand.h"
#include "perm.h"
#include "public_key_seed.h"
#include "../src/CTIDH/ctidh_api.h"
#include "../src/common/rng.h"

int key_randomize(const public_key *pk, size_t k,
                      private_key *t,
                      size_t *sigma,
                      public_key *pk_prime)
{
    if (!pk || !t || !sigma || !pk_prime || k == 0)
        return -1;

    // sample random private keys t_i
    for (size_t i = 0; i < k; i++) {
        ctidh_private(&t[i]);
    }

    if (sample_perm(sigma, k) != 0)
        return -1;

    // apply action: pk_prime[i] = [t_{sigma[i]}] \star pk_{sigma[i]}
#if defined(_OPENMP)
    #pragma omp parallel for schedule(static)
#endif
    for (size_t i = 0; i < k; i++) {
        size_t idx = sigma[i];
        fbs_counter_group_action();
        action(&pk_prime[i], &pk[idx], &t[idx]);
        fbs_refresh_public_key_seed(&pk_prime[i]);
    }

    return 0;
}
