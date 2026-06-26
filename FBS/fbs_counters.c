#include "fbs_counters.h"

#if defined(__STDC_NO_ATOMICS__)
static uint64_t group_actions;
static uint64_t seed_refreshes;

void fbs_counters_reset(void)
{
    group_actions = 0;
    seed_refreshes = 0;
}

void fbs_counter_group_action(void)
{
    group_actions++;
}

void fbs_counter_seed_refresh(void)
{
    seed_refreshes++;
}

fbs_counters_t fbs_counters_get(void)
{
    fbs_counters_t counters = {group_actions, seed_refreshes};
    return counters;
}
#else
#include <stdatomic.h>

static atomic_uint_fast64_t group_actions;
static atomic_uint_fast64_t seed_refreshes;

void fbs_counters_reset(void)
{
    atomic_store(&group_actions, 0);
    atomic_store(&seed_refreshes, 0);
}

void fbs_counter_group_action(void)
{
    atomic_fetch_add(&group_actions, 1);
}

void fbs_counter_seed_refresh(void)
{
    atomic_fetch_add(&seed_refreshes, 1);
}

fbs_counters_t fbs_counters_get(void)
{
    fbs_counters_t counters = {
        atomic_load(&group_actions),
        atomic_load(&seed_refreshes)
    };
    return counters;
}
#endif
