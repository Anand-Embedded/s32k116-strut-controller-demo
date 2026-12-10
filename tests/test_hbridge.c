#include "check.h"
#include "fake_hal.h"
#include "hbridge.h"

static const hb_cfg_t cfg = {
    .duty = 800, .ramp_ms = 100, .run_ms = 1000,
    .trip_ma = 12000, .trip_samples = 3,
    .stall_ma = 5000, .stall_ms = 200, .blank_ms = 100, .dead_ms = 20,
};

static void run(hb_t *h, uint32_t ms)
{
    while (ms--) {
        fake_ms++;
        hb_tick(h);
    }
}

static void test_ramp_and_run_timer(void)
{
    hb_t h;
    uint32_t t0;

    fake_reset();
    hb_init(&h, &cfg);
    t0 = fake_ms;
    CHECK(hb_start(&h, HB_LEGS_EXTEND));
    CHECK(fake_legs == HB_LEGS_EXTEND && fake_duty == 0);

    run(&h, 50);
    CHECK(h.state == HB_RAMP_UP && fake_duty == 400);
    run(&h, 50);
    CHECK(h.state == HB_RUN && fake_duty == 800);

    run(&h, (t0 + 999) - fake_ms);
    CHECK(h.state == HB_RUN);
    run(&h, 1);
    CHECK(h.state == HB_RAMP_DOWN);
    run(&h, 100);
    CHECK(h.state == HB_BRAKE && fake_legs == HB_LEGS_OFF && fake_duty == 0);
    run(&h, cfg.dead_ms);
    CHECK(h.state == HB_IDLE);
}

static void test_reverse_goes_through_dead_time(void)
{
    hb_t h;

    fake_reset();
    hb_init(&h, &cfg);
    hb_start(&h, HB_LEGS_EXTEND);
    run(&h, 200);
    CHECK(hb_start(&h, HB_LEGS_RETRACT));
    CHECK(h.state == HB_RAMP_DOWN && fake_legs == HB_LEGS_EXTEND);
    run(&h, 99);
    CHECK(fake_legs == HB_LEGS_EXTEND && fake_duty > 0);   /* still ramping down */
    run(&h, 300);
    CHECK(h.state == HB_RUN && h.dir == HB_LEGS_RETRACT && fake_legs == HB_LEGS_RETRACT);
    CHECK(fake_cross == 0);
    CHECK(fake_rev_gap >= cfg.dead_ms && fake_rev_gap != UINT32_MAX);
}

static void test_stop(void)
{
    hb_t h;

    fake_reset();
    hb_init(&h, &cfg);
    hb_start(&h, HB_LEGS_RETRACT);
    run(&h, 300);
    hb_stop(&h);
    run(&h, 100 + cfg.dead_ms);
    CHECK(h.state == HB_IDLE && fake_legs == HB_LEGS_OFF);
}

static void test_overcurrent(void)
{
    hb_t h;

    fake_reset();
    hb_init(&h, &cfg);
    hb_start(&h, HB_LEGS_EXTEND);
    run(&h, 150);

    fake_current = (uint16_t)(cfg.trip_ma + 1);     /* spikes shorter than trip_samples are ignored */
    run(&h, 2);
    fake_current = 1000;
    run(&h, 1);
    fake_current = (uint16_t)(cfg.trip_ma + 1);
    run(&h, 2);
    CHECK(h.state == HB_RUN);

    run(&h, 1);
    CHECK(h.state == HB_FAULT && h.fault == HB_OVERCURRENT);
    CHECK(fake_legs == HB_LEGS_OFF && fake_duty == 0);

    fake_current = 0;
    CHECK(!hb_start(&h, HB_LEGS_EXTEND));   /* latched */
    run(&h, 500);
    CHECK(h.state == HB_FAULT && fake_legs == HB_LEGS_OFF);
    hb_clear_fault(&h);
    CHECK(h.state == HB_IDLE && h.fault == HB_OK);
    CHECK(hb_start(&h, HB_LEGS_EXTEND));
}

static void test_stall_after_blanking(void)
{
    hb_t h;
    uint32_t t0;

    /* inrush above stall_ma inside the blank window: no fault */
    fake_reset();
    hb_init(&h, &cfg);
    hb_start(&h, HB_LEGS_EXTEND);
    fake_current = 8000;
    run(&h, cfg.blank_ms - 1);
    fake_current = 2000;
    run(&h, 600);
    CHECK(h.fault == HB_OK);

    /* held above stall_ma: trips stall_ms after the window closes */
    fake_reset();
    hb_init(&h, &cfg);
    t0 = fake_ms;
    hb_start(&h, HB_LEGS_EXTEND);
    fake_current = 8000;
    run(&h, (t0 + cfg.blank_ms + cfg.stall_ms - 1) - fake_ms);
    CHECK(h.state != HB_FAULT);
    run(&h, 1);
    CHECK(h.state == HB_FAULT && h.fault == HB_STALL && fake_legs == HB_LEGS_OFF);

    /* a dip below stall_ma restarts the stall timer */
    fake_reset();
    hb_init(&h, &cfg);
    hb_start(&h, HB_LEGS_EXTEND);
    run(&h, cfg.blank_ms);
    fake_current = 8000;
    run(&h, cfg.stall_ms - 10);
    fake_current = 2000;
    run(&h, 1);
    fake_current = 8000;
    run(&h, cfg.stall_ms - 10);
    CHECK(h.fault == HB_OK);
}

int main(void)
{
    test_ramp_and_run_timer();
    test_reverse_goes_through_dead_time();
    test_stop();
    test_overcurrent();
    test_stall_after_blanking();
    DONE("hbridge");
}
