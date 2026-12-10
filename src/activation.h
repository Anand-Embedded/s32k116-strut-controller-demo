#ifndef ACTIVATION_H
#define ACTIVATION_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define ACT_UID_LEN    12   /* 96-bit chip unique ID */
#define ACT_KEY_LEN    8
#define ACT_SECRET_LEN 16

/* key = MAC(secret, UID). Host reference MAC is SipHash-2-4; on the S32K116
 * the CSEc engine computes AES-CMAC with the secret in a write-only key slot. */
uint64_t siphash24(const uint8_t k[16], const uint8_t *m, size_t n);
void act_derive(const uint8_t secret[ACT_SECRET_LEN], const uint8_t uid[ACT_UID_LEN], uint8_t key[ACT_KEY_LEN]);
bool act_verify(const uint8_t secret[ACT_SECRET_LEN], const uint8_t uid[ACT_UID_LEN], const uint8_t key[ACT_KEY_LEN]);

#endif
