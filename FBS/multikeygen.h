#ifndef FBS_MULTIKEYGEN_H
#define FBS_MULTIKEYGEN_H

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
 * Generates a CTIDH multikey of length k.
 *
 * The output vector pk must have space for k public_key values.
 * The output vector sk must have space for k private_key values.
 * pk[0] is set to the identity curve base, and sk[0] is the zero secret key.
 * Each subsequent element is obtained by sampling a random CSIDH secret key
 * and applying the action on the origin curve.
 *
 * @param pk output public key array of length k
 * @param sk output secret key array of length k
 * @param k  number of group elements to generate
 */
void multikeygen(public_key *pk, private_key *sk, size_t k);

/* Convenience helper for simple tests: fill `seeds` with the
 * `public_key.seed` field for each generated key. This allows small
 * standalone tests to avoid depending on the full CTIDH headers.
 */
void multikeygen_seeds(uint64_t *seeds, size_t k);
#ifdef __cplusplus
}
#endif

#endif // FBS_MULTIKEYGEN_H
