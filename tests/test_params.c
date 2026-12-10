#include <stddef.h>
#include <string.h>
#include "check.h"
#include "fake_hal.h"
#include "crc16.h"
#include "params.h"

static void test_crc(void)
{
    CHECK(crc16_ccitt((const uint8_t *)"123456789", 9) == 0x29B1);
}

static void test_defaults(void)
{
    params_t p;

    fake_reset();                       /* erased EEPROM */
    CHECK(!params_load(&p));
    CHECK(p.v[P_DUTY] == 800 && p.v[P_RUN_MS] == 4000 && p.v[P_LIMIT_IN] == 0);

    fake_reset();
    fake_nvm_fail = 1;
    CHECK(!params_load(&p));
    CHECK(p.v[P_TRIP_MA] == 12000);
}

static void test_clamp_on_write(void)
{
    params_t p;

    params_defaults(&p);
    CHECK(params_set(&p, P_DUTY, 5000) && p.v[P_DUTY] == 1000);
    CHECK(params_set(&p, P_RUN_MS, 0) && p.v[P_RUN_MS] == 100);
    CHECK(params_set(&p, P_CH_MASK, 0xFF) && p.v[P_CH_MASK] == 7);
    CHECK(params_set(&p, P_STALL_MS, 1000) && p.v[P_STALL_MS] == 1000);
    CHECK(!params_set(&p, P_COUNT, 1));

    /* stall limit never above the trip limit, whichever is written last */
    CHECK(params_set(&p, P_TRIP_MA, 2000) && p.v[P_TRIP_MA] == 2000);
    CHECK(params_set(&p, P_STALL_MA, 8000) && p.v[P_STALL_MA] == 2000);
    CHECK(params_set(&p, P_TRIP_MA, 15000) && params_set(&p, P_STALL_MA, 9000) && p.v[P_STALL_MA] == 9000);
    CHECK(params_set(&p, P_TRIP_MA, 4000) && p.v[P_STALL_MA] == 4000);
}

static void test_roundtrip_and_corruption(void)
{
    params_t p, q;

    fake_reset();
    params_defaults(&p);
    params_set(&p, P_DUTY, 650);
    params_set(&p, P_LIMIT_IN, 1);
    CHECK(params_save(&p) == 0 && fake_nvm_writes == 1);
    CHECK(params_load(&q));
    CHECK(q.v[P_DUTY] == 650 && q.v[P_LIMIT_IN] == 1);

    fake_nvm[offsetof(params_t, v) + 1] ^= 0x01;   /* one flipped bit */
    CHECK(!params_load(&q));
    CHECK(q.v[P_DUTY] == 800);
}

static void test_version_mismatch(void)
{
    params_t p, q;

    fake_reset();
    params_defaults(&p);
    params_set(&p, P_DUTY, 650);
    p.version = PARAMS_VERSION + 1;
    p.crc = crc16_ccitt((const uint8_t *)&p, offsetof(params_t, crc));   /* good CRC, old layout */
    memcpy(fake_nvm, &p, sizeof p);
    CHECK(!params_load(&q));
    CHECK(q.v[P_DUTY] == 800);
}

static void test_clamp_on_load(void)
{
    params_t p, q;

    fake_reset();
    params_defaults(&p);
    p.v[P_DUTY] = 3000;                 /* written by something that skipped the clamp */
    p.v[P_STALL_MA] = 15000;
    p.crc = crc16_ccitt((const uint8_t *)&p, offsetof(params_t, crc));
    memcpy(fake_nvm, &p, sizeof p);
    CHECK(params_load(&q));
    CHECK(q.v[P_DUTY] == 1000);
    CHECK(q.v[P_STALL_MA] == q.v[P_TRIP_MA]);
}

int main(void)
{
    test_crc();
    test_defaults();
    test_clamp_on_write();
    test_roundtrip_and_corruption();
    test_version_mismatch();
    test_clamp_on_load();
    DONE("params");
}
