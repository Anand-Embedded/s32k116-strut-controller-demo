#include <string.h>
#include "check.h"
#include "activation.h"

static const uint8_t secret[ACT_SECRET_LEN] = {
    0x3a, 0x91, 0x0c, 0x5e, 0x77, 0x12, 0xd4, 0x08, 0xbe, 0x46, 0x2f, 0x99, 0x60, 0x1d, 0xc3, 0x85,
};
static const uint8_t uid[ACT_UID_LEN] = { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa, 0xbb };

static void test_siphash_vectors(void)
{
    uint8_t k[16], m[15];

    for (int i = 0; i < 16; i++) k[i] = (uint8_t)i;
    for (int i = 0; i < 15; i++) m[i] = (uint8_t)i;
    /* reference vectors from the SipHash paper / reference code */
    CHECK(siphash24(k, m, 0) == 0x726fdb47dd0e0e31ULL);
    CHECK(siphash24(k, m, 15) == 0xa129ca6149be45e5ULL);
}

static void test_accept_reject(void)
{
    uint8_t key[ACT_KEY_LEN], bad[ACT_KEY_LEN], uid2[ACT_UID_LEN], secret2[ACT_SECRET_LEN];

    act_derive(secret, uid, key);
    CHECK(act_verify(secret, uid, key));

    for (int i = 0; i < ACT_KEY_LEN; i++) {          /* any single bit wrong */
        memcpy(bad, key, sizeof bad);
        bad[i] ^= 0x80;
        CHECK(!act_verify(secret, uid, bad));
    }

    memcpy(uid2, uid, sizeof uid2);                    /* key copied to another unit */
    uid2[11] ^= 1;
    CHECK(!act_verify(secret, uid2, key));

    memcpy(secret2, secret, sizeof secret2);
    secret2[0] ^= 1;
    CHECK(!act_verify(secret2, uid, key));

    memset(bad, 0, sizeof bad);
    CHECK(!act_verify(secret, uid, bad));
}

int main(void)
{
    test_siphash_vectors();
    test_accept_reject();
    DONE("activation");
}
