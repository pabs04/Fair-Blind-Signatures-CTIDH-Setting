#ifndef FBS_PERM_H
#define FBS_PERM_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Sample a uniformly random permutation of length n.
 *
 * The caller must allocate an array of size n for `perm`.
 * Returns 0 on success, -1 on failure.
 */
int sample_perm(size_t *perm, size_t n);

/**
 * Invert a permutation of length n.
 *
 * The caller must allocate an array of size n for `inverse`.
 * Returns 0 on success, -1 on failure.
 */
int invert_perm(size_t *inverse, const size_t *perm, size_t n);

/**
 * Compose two permutations of length n.
 *
 * Computes result[i] = first[second[i]] for all i.
 * This corresponds to applying `second` then `first`.
 * Returns 0 on success, -1 on failure.
 */
int compose_perm(size_t *result, const size_t *first, const size_t *second, size_t n);

#ifdef __cplusplus
}
#endif

#endif // FBS_PERM_H
