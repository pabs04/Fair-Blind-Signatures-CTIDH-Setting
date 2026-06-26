#include <stdlib.h>

#include "challenge_hash.h"
#include "../src/common/fips202.h"

static uint32_t load32_le(const uint8_t *in)
{
    return ((uint32_t)in[0]) |
           ((uint32_t)in[1] << 8) |
           ((uint32_t)in[2] << 16) |
           ((uint32_t)in[3] << 24);
}

int fbs_hash_to_challenge_vector(uint32_t *out, size_t m, size_t k,
                                 const uint8_t *data, size_t data_len)
{
    if (!out || !data || m == 0 || k == 0 || (m % 2) != 0)
        return -1;

    for (size_t i = 0; i < m; i++)
        out[i] = 1;

    size_t active = m / 2;
    if (active == 0 || k == 1)
        return 0;

    size_t hash_len = (m + active) * sizeof(uint32_t);
    uint8_t *hash = malloc(hash_len);
    size_t *perm = malloc(sizeof(size_t) * m);
    if (!hash || !perm) {
        free(perm);
        free(hash);
        return -1;
    }

    shake256(hash, hash_len, data, data_len);

    for (size_t i = 0; i < m; i++)
        perm[i] = i;

    for (size_t i = m; i > 1; i--) {
        uint32_t rv = load32_le(hash + (m - i) * sizeof(uint32_t));
        size_t j = (size_t)(rv % i);
        size_t tmp = perm[i - 1];
        perm[i - 1] = perm[j];
        perm[j] = tmp;
    }

    size_t value_offset = m * sizeof(uint32_t);
    for (size_t i = 0; i < active; i++) {
        uint32_t rv = load32_le(hash + value_offset + i * sizeof(uint32_t));
        out[perm[i]] = (uint32_t)((rv % (k - 1)) + 2);
    }

    free(perm);
    free(hash);
    return 0;
}

size_t fbs_challenge_weight(const uint32_t *challenge, size_t m)
{
    if (!challenge)
        return 0;

    size_t weight = 0;
    for (size_t i = 0; i < m; i++) {
        if (challenge[i] != 1)
            weight++;
    }
    return weight;
}
