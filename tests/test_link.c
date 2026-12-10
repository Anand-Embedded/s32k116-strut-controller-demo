#include <string.h>
#include "check.h"
#include "fake_hal.h"
#include "activation.h"
#include "link.h"

static const uint8_t secret[ACT_SECRET_LEN] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 };
static const uint8_t uid[ACT_UID_LEN] = { 0xde, 0xad, 0xbe, 0xef, 0, 1, 2, 3, 4, 5, 6, 7 };

/* feed bytes, return how many good frames came out; last one left in rx->f */
static int feed(link_rx_t *rx, const uint8_t *b, int n)
{
    int frames = 0;
    for (int i = 0; i < n; i++)
        frames += link_rx_byte(rx, b[i]);
    return frames;
}

static void test_roundtrip(void)
{
    uint8_t buf[LINK_FRAME_MAX], d[3] = { 7, 0x12, 0x34 };
    link_rx_t rx;
    uint8_t n;

    link_rx_reset(&rx);
    n = link_build(buf, CMD_SET_PARAM, d, 3);
    CHECK(n == 8 && buf[0] == LINK_SOF);
    CHECK(feed(&rx, buf, n) == 1);
    CHECK(rx.f.cmd == CMD_SET_PARAM && rx.f.len == 3 && memcmp(rx.f.data, d, 3) == 0);

    n = link_build(buf, CMD_STATUS, NULL, 0);
    CHECK(feed(&rx, buf, n) == 1 && rx.f.cmd == CMD_STATUS && rx.f.len == 0);
}

static void test_resync(void)
{
    uint8_t buf[LINK_FRAME_MAX + 8], good[LINK_FRAME_MAX], d[1] = { 3 };
    uint8_t garbage[] = { 0x00, 0x13, 0xFF, 0x5A };
    link_rx_t rx;
    uint8_t n;

    link_rx_reset(&rx);
    n = link_build(good, CMD_GET_PARAM, d, 1);

    CHECK(feed(&rx, garbage, sizeof garbage) == 0);
    CHECK(feed(&rx, good, n) == 1 && rx.f.cmd == CMD_GET_PARAM);

    buf[0] = LINK_SOF;                  /* stray SOF right before a real frame */
    memcpy(&buf[1], good, n);
    CHECK(feed(&rx, buf, n + 1) == 1 && rx.f.cmd == CMD_GET_PARAM);

    buf[0] = LINK_SOF;                  /* length over LINK_MAX is dropped */
    buf[1] = LINK_MAX + 1;
    memcpy(&buf[2], good, n);
    CHECK(feed(&rx, buf, n + 2) == 1);

    memcpy(buf, good, n);               /* bad CRC: dropped, next frame still parsed */
    buf[n - 1] ^= 0x01;
    CHECK(feed(&rx, buf, n) == 0);
    CHECK(feed(&rx, good, n) == 1);

    memcpy(buf, good, n);               /* corrupted payload */
    buf[3] ^= 0x10;
    CHECK(feed(&rx, buf, n) == 0);
}

/* send one request through build -> parse -> dispatch, parse the reply */
static link_frame_t call(link_ctx_t *c, uint8_t cmd, const uint8_t *d, uint8_t len)
{
    uint8_t buf[LINK_FRAME_MAX], out[LINK_FRAME_MAX], n;
    link_rx_t rx;

    link_rx_reset(&rx);
    n = link_build(buf, cmd, d, len);
    CHECK(feed(&rx, buf, n) == 1);
    n = link_dispatch(c, &rx.f, out);
    link_rx_reset(&rx);
    CHECK(feed(&rx, out, n) == 1);
    return rx.f;
}

static void test_dispatch(void)
{
    params_t p;
    hb_t strut;
    hb_cfg_t cfg = { .duty = 800, .ramp_ms = 100, .trip_ma = 12000, .trip_samples = 3, .stall_ma = 5000 };
    link_ctx_t c;
    link_frame_t r;
    uint8_t key[ACT_KEY_LEN], set_duty[3] = { P_DUTY, 0x13, 0x88 };   /* 5000 permille */
    uint8_t id;

    fake_reset();
    params_defaults(&p);
    hb_init(&strut, &cfg);
    c.params = &p; c.strut = &strut; c.uid = uid; c.secret = secret; c.activated = false;

    r = call(&c, CMD_STATUS, NULL, 0);
    CHECK(r.cmd == (CMD_STATUS | CMD_REPLY) && r.len == 3 && r.data[0] == 0 && r.data[1] == HB_IDLE);

    r = call(&c, CMD_READ_UID, NULL, 0);
    CHECK(r.len == ACT_UID_LEN && memcmp(r.data, uid, ACT_UID_LEN) == 0);

    id = P_RUN_MS;
    r = call(&c, CMD_GET_PARAM, &id, 1);
    CHECK(r.cmd == (CMD_GET_PARAM | CMD_REPLY) && ((r.data[1] << 8) | r.data[2]) == 4000);
    id = P_COUNT;
    r = call(&c, CMD_GET_PARAM, &id, 1);
    CHECK(r.cmd == CMD_NAK && r.data[1] == ERR_ARG);

    r = call(&c, CMD_SET_PARAM, set_duty, 3);              /* locked until activated */
    CHECK(r.cmd == CMD_NAK && r.data[0] == CMD_SET_PARAM && r.data[1] == ERR_LOCKED);
    CHECK(p.v[P_DUTY] == 800 && fake_nvm_writes == 0);

    act_derive(secret, uid, key);
    key[0] ^= 1;
    r = call(&c, CMD_WRITE_KEY, key, ACT_KEY_LEN);
    CHECK(r.cmd == CMD_NAK && r.data[1] == ERR_KEY && !c.activated);
    key[0] ^= 1;
    r = call(&c, CMD_WRITE_KEY, key, ACT_KEY_LEN - 1);
    CHECK(r.cmd == CMD_NAK && r.data[1] == ERR_ARG && !c.activated);
    r = call(&c, CMD_WRITE_KEY, key, ACT_KEY_LEN);
    CHECK(r.cmd == (CMD_WRITE_KEY | CMD_REPLY) && c.activated);

    r = call(&c, CMD_SET_PARAM, set_duty, 3);              /* clamped, saved, real value echoed */
    CHECK(r.cmd == (CMD_SET_PARAM | CMD_REPLY) && ((r.data[1] << 8) | r.data[2]) == 1000);
    CHECK(p.v[P_DUTY] == 1000 && fake_nvm_writes == 1);

    fake_nvm_fail = 1;
    r = call(&c, CMD_SET_PARAM, set_duty, 3);
    CHECK(r.cmd == CMD_NAK && r.data[1] == ERR_NVM);
    fake_nvm_fail = 0;

    r = call(&c, 0x42, NULL, 0);
    CHECK(r.cmd == CMD_NAK && r.data[1] == ERR_CMD);
}

int main(void)
{
    test_roundtrip();
    test_resync();
    test_dispatch();
    DONE("link");
}
