#include <stdint.h>
#include <stdlib.h>

#include "perm.h"
#include "../src/common/rng.h"

int sample_perm(size_t *perm, size_t n)
{
    if (!perm || n == 0)
        return -1;

    for (size_t i = 0; i < n; i++)
        perm[i] = i;

    for (size_t i = n; i > 1; i--) {
        uint32_t rv = 0;
        randombytes(&rv, sizeof(rv));
        size_t j = (size_t)(rv % i);
        size_t tmp = perm[i - 1];
        perm[i - 1] = perm[j];
        perm[j] = tmp;
    }

    return 0;
}

int invert_perm(size_t *inverse, const size_t *perm, size_t n)
{
    if (!inverse || !perm || n == 0)
        return -1;

    for (size_t i = 0; i < n; i++)
        inverse[perm[i]] = i;

    return 0;
}

int compose_perm(size_t *result, const size_t *first, const size_t *second, size_t n)
{
    if (!result || !first || !second || n == 0)
        return -1;

    for (size_t i = 0; i < n; i++)
        result[i] = first[second[i]];

    return 0;
}
