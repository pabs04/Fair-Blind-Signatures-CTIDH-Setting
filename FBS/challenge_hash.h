#ifndef FBS_CHALLENGE_HASH_H
#define FBS_CHALLENGE_HASH_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Hash H : X^m x X^k x {0,1}* -> [k]^m.
 *
 * The current FBS code indexes challenges as values in 1..k, so this helper
 * represents the inactive challenge by 1 and gives exactly m/2 positions a
 * non-default value in 2..k when k > 1.
 */
int fbs_hash_to_challenge_vector(uint32_t *out, size_t m, size_t k,
                                 const uint8_t *data, size_t data_len);

size_t fbs_challenge_weight(const uint32_t *challenge, size_t m);

#ifdef __cplusplus
}
#endif

#endif
