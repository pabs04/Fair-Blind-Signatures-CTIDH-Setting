#include "public_key_seed.h"
#include "fbs_counters.h"

void fbs_refresh_public_key_seed(public_key *pk)
{
    if (!pk)
        return;

    fp u;
    fulltorsion_points(u, pk->A);
    fbs_counter_seed_refresh();
    pk->seed = u[0];
}
