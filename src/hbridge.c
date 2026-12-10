#include "hbridge.h"

static void enter(hb_t *h, hb_state_t s)
{
    h->state = s;
    h->t_state = hal_ms();
}

static void legs_off(hb_t *h)
{
    h->duty = 0;
    hal_hb_duty(0);
    hal_hb_legs(HB_LEGS_OFF);
}

static void trip(hb_t *h, hb_fault_t f)
{
    legs_off(h);
    h->fault = f;
    h->next = HB_LEGS_OFF;
    enter(h, HB_FAULT);
}

static void go(hb_t *h, hb_legs_t dir)
{
    h->dir = dir;
    h->next = HB_LEGS_OFF;
    h->oc_count = 0;
    h->stalling = false;
    h->t_start = hal_ms();
    hal_hb_duty(0);
    hal_hb_legs(dir);
    enter(h, HB_RAMP_UP);
}

void hb_init(hb_t *h, const hb_cfg_t *cfg)
{
    h->cfg = *cfg;
    if (h->cfg.trip_samples == 0)
        h->cfg.trip_samples = 1;
    h->step = h->cfg.ramp_ms ? (uint16_t)(h->cfg.duty / h->cfg.ramp_ms) : h->cfg.duty;
    if (h->step == 0)
        h->step = 1;
    h->fault = HB_OK;
    h->dir = h->next = HB_LEGS_OFF;
    legs_off(h);
    enter(h, HB_IDLE);
}

bool hb_start(hb_t *h, hb_legs_t dir)
{
    if (h->state == HB_FAULT || dir == HB_LEGS_OFF)
        return false;

    switch (h->state) {
    case HB_IDLE:
        go(h, dir);
        break;
    case HB_RAMP_DOWN:
    case HB_BRAKE:
        h->next = dir;              /* starts after the dead time */
        break;
    default:                        /* ramping up or running */
        if (dir != h->dir) {        /* reverse: ramp down, dead time, then start */
            h->next = dir;
            enter(h, HB_RAMP_DOWN);
        }
        break;
    }
    return true;
}

void hb_stop(hb_t *h)
{
    if (h->state == HB_RAMP_UP || h->state == HB_RUN)
        enter(h, HB_RAMP_DOWN);
    h->next = HB_LEGS_OFF;
}

void hb_clear_fault(hb_t *h)
{
    if (h->state != HB_FAULT)
        return;
    h->fault = HB_OK;
    enter(h, HB_IDLE);
}

/* Current limits apply whenever the bridge is driven. Overcurrent trips after
 * trip_samples in a row; stall needs stall_ms over stall_ma once the inrush
 * window has passed. */
static bool check_current(hb_t *h, uint32_t now)
{
    uint16_t i = hal_hb_current_ma();

    h->oc_count = (i > h->cfg.trip_ma) ? (uint8_t)(h->oc_count + 1) : 0;
    if (h->oc_count >= h->cfg.trip_samples) {
        trip(h, HB_OVERCURRENT);
        return false;
    }

    if (now - h->t_start >= h->cfg.blank_ms && i > h->cfg.stall_ma) {
        if (!h->stalling) {
            h->stalling = true;
            h->t_stall = now;
        } else if (now - h->t_stall >= h->cfg.stall_ms) {
            trip(h, HB_STALL);
            return false;
        }
    } else {
        h->stalling = false;
    }
    return true;
}

void hb_tick(hb_t *h)
{
    uint32_t now = hal_ms();

    if (h->state == HB_RAMP_UP || h->state == HB_RUN || h->state == HB_RAMP_DOWN)
        if (!check_current(h, now))
            return;

    if ((h->state == HB_RAMP_UP || h->state == HB_RUN) &&
        h->cfg.run_ms && now - h->t_start >= h->cfg.run_ms)
        enter(h, HB_RAMP_DOWN);

    switch (h->state) {
    case HB_RAMP_UP:
        h->duty = (uint16_t)(h->duty + h->step);
        if (h->duty >= h->cfg.duty) {
            h->duty = h->cfg.duty;
            enter(h, HB_RUN);
        }
        hal_hb_duty(h->duty);
        break;
    case HB_RAMP_DOWN:
        h->duty = (h->duty > h->step) ? (uint16_t)(h->duty - h->step) : 0;
        hal_hb_duty(h->duty);
        if (h->duty == 0) {
            legs_off(h);
            enter(h, HB_BRAKE);
        }
        break;
    case HB_BRAKE:
        if (now - h->t_state >= h->cfg.dead_ms) {
            if (h->next != HB_LEGS_OFF)
                go(h, h->next);
            else
                enter(h, HB_IDLE);
        }
        break;
    default:
        break;
    }
}
