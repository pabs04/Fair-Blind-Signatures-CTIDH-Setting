#ifndef FBS_PUBLIC_KEY_SEED_H
#define FBS_PUBLIC_KEY_SEED_H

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

void fbs_refresh_public_key_seed(public_key *pk);

#ifdef __cplusplus
}
#endif

#endif
