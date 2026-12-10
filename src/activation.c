#include "activation.h"

#define ROTL(x, b) (uint64_t)(((x) << (b)) | ((x) >> (64 - (b))))
#define SIPROUND do {                                                    \
        v0 += v1; v1 = ROTL(v1, 13); v1 ^= v0; v0 = ROTL(v0, 32);        \
        v2 += v3; v3 = ROTL(v3, 16); v3 ^= v2;                           \
        v0 += v3; v3 = ROTL(v3, 21); v3 ^= v0;                           \
        v2 += v1; v1 = ROTL(v1, 17); v1 ^= v2; v2 = ROTL(v2, 32);        \
    } while (0)

static uint64_t rd64(const uint8_t *p)
{
    uint64_t v = 0;
    for (int i = 7; i >= 0; i--)
        v = (v << 8) | p[i];
    return v;
}

uint64_t siphash24(const uint8_t k[16], const uint8_t *m, size_t n)
{
    uint64_t k0 = rd64(k), k1 = rd64(k + 8);
    uint64_t v0 = 0x736f6d6570736575ULL ^ k0, v1 = 0x646f72616e646f6dULL ^ k1;
    uint64_t v2 = 0x6c7967656e657261ULL ^ k0, v3 = 0x7465646279746573ULL ^ k1;
    uint64_t last = (uint64_t)n << 56;
    size_t i = 0;

    for (; i + 8 <= n; i += 8) {
        uint64_t mi = rd64(m + i);
        v3 ^= mi;
        SIPROUND; SIPROUND;
        v0 ^= mi;
    }
    for (size_t j = 0; i + j < n; j++)
        last |= (uint64_t)m[i + j] << (8 * j);

    v3 ^= last;
    SIPROUND; SIPROUND;
    v0 ^= last;
    v2 ^= 0xff;
    SIPROUND; SIPROUND; SIPROUND; SIPROUND;
    return v0 ^ v1 ^ v2 ^ v3;
}

void act_derive(const uint8_t secret[ACT_SECRET_LEN], const uint8_t uid[ACT_UID_LEN], uint8_t key[ACT_KEY_LEN])
{
    uint64_t t = siphash24(secret, uid, ACT_UID_LEN);
    for (int i = 0; i < ACT_KEY_LEN; i++)
        key[i] = (uint8_t)(t >> (8 * i));
}

bool act_verify(const uint8_t secret[ACT_SECRET_LEN], const uint8_t uid[ACT_UID_LEN], const uint8_t key[ACT_KEY_LEN])
{
    uint8_t want[ACT_KEY_LEN], diff = 0;

    act_derive(secret, uid, want);
    for (int i = 0; i < ACT_KEY_LEN; i++)   /* no early exit: same time for any wrong key */
        diff |= (uint8_t)(want[i] ^ key[i]);
    return diff == 0;
}
