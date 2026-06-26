#ifndef FBS_MULTKEYGEN2_H
#define FBS_MULTKEYGEN2_H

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
 * Apply a given randomization to a public-key multikey.
 *
 * This is like KeyRand, but the private exponents `t` and permutation `sigma`
 * are provided by the caller instead of sampled.
 *
 * @param pk input public key array of length k
 * @param k number of group elements
 * @param t private key array of length k
 * @param sigma permutation array of length k
 * @param pk_prime output randomized public key array of length k
 * @return 0 on success, -1 on failure
 */
int multikeygen2(const public_key *pk, size_t k,
                 const private_key *t,
                 const size_t *sigma,
                 public_key *pk_prime);

#ifdef __cplusplus
}
#endif

#endif // FBS_MULTKEYGEN2_H
