#ifndef FBS_COUNTERS_H
#define FBS_COUNTERS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint64_t group_actions;
    uint64_t seed_refreshes;
} fbs_counters_t;

void fbs_counters_reset(void);
void fbs_counter_group_action(void);
void fbs_counter_seed_refresh(void);
fbs_counters_t fbs_counters_get(void);

#ifdef __cplusplus
}
#endif

#endif
