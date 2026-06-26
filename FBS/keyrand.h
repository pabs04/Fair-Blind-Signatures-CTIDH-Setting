#ifndef FBS_KEYRAND_H
#define FBS_KEYRAND_H

#include <stddef.h>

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

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Randomize a CTIDH multikey public key with random private keys and permutation.
 *
 * Given a multikey of k public keys, this function:
 *  1. Samples k random CTIDH private keys (t_0, ..., t_{k-1})
 *  2. Samples a uniformly random permutation (sigma_0, ..., sigma_{k-1})
 *  3. Computes pk'_i = [t_{sigma[i]}] \star pk_{sigma[i]} for each i
 *
 * All output arrays must be pre-allocated by the caller with space for k elements.
 *
 * @param pk input public key array of length k
 * @param k  number of group elements
 * @param t  output private key array (random exponents), length k
 * @param sigma output permutation array (indices 0..k-1), length k
 * @param pk_prime output randomized public key array, length k
 * @return 0 on success, -1 on failure
 */
int key_randomize(const public_key *pk, size_t k,
                      private_key *t,
                      size_t *sigma,
                      public_key *pk_prime);

#ifdef __cplusplus
}
#endif

#endif // FBS_KEYRAND_H
