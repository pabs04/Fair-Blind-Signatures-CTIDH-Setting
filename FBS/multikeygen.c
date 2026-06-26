#include <stddef.h>
#include <string.h>

#ifdef _OPENMP
#include <omp.h>
#endif

#include "fbs_counters.h"
#include "multikeygen.h"

#include <stdint.h>
#include <stdlib.h>

void multikeygen(public_key *pk, private_key *sk, size_t k)
{
    if (pk == NULL || sk == NULL || k == 0)
        return;

    pk[0] = base;
    memset(&sk[0], 0, sizeof(private_key));

#if defined(_OPENMP)
    #pragma omp parallel for schedule(static)
#endif
    for (size_t i = 1; i < k; i++) {
        ctidh_private(&sk[i]); // Generate a random secret key
        fbs_counter_group_action();
        action(&pk[i], &base, &sk[i]);

        fp u;
        fulltorsion_points(u, pk[i].A);
        fbs_counter_seed_refresh();
        pk[i].seed = u[0];
    }
}

void multikeygen_seeds(uint64_t *seeds, size_t k)
{
    if (seeds == NULL || k == 0)
        return;

    public_key *pk = malloc(sizeof(public_key) * k);
    private_key *sk = malloc(sizeof(private_key) * k);
    if (!pk || !sk) {
        free(pk);
        free(sk);
        return;
    }

    multikeygen(pk, sk, k);

    for (size_t i = 0; i < k; i++)
        seeds[i] = pk[i].seed;

    free(pk);
    free(sk);
}
