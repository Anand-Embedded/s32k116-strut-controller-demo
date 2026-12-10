#ifndef HBRIDGE_H
#define HBRIDGE_H

#include <stdbool.h>
#include <stdint.h>
#include "hal.h"

typedef enum { HB_IDLE, HB_RAMP_UP, HB_RUN, HB_RAMP_DOWN, HB_BRAKE, HB_FAULT } hb_state_t;
typedef enum { HB_OK, HB_OVERCURRENT, HB_STALL } hb_fault_t;

typedef struct {
    uint16_t duty;         /* target, permille */
    uint16_t ramp_ms;      /* 0 to full duty; 0 = no ramp */
    uint32_t run_ms;       /* run timer from start; 0 = until stopped */
    uint16_t trip_ma;      /* overcurrent */
    uint8_t  trip_samples; /* consecutive samples over trip_ma */
    uint16_t stall_ma;
    uint32_t stall_ms;
    uint32_t blank_ms;     /* inrush window after start, stall check off */
    uint32_t dead_ms;      /* legs off before the next start */
} hb_cfg_t;

typedef struct {
    hb_cfg_t   cfg;
    hb_state_t state;
    hb_fault_t fault;
    hb_legs_t  dir, next;
    uint16_t   duty, step;
    uint32_t   t_start, t_state, t_stall;
    uint8_t    oc_count;
    bool       stalling;
} hb_t;

void hb_init(hb_t *h, const hb_cfg_t *cfg);
bool hb_start(hb_t *h, hb_legs_t dir);  /* false while faulted */
void hb_stop(hb_t *h);
void hb_clear_fault(hb_t *h);
void hb_tick(hb_t *h);                  /* once per 1 ms, after the current sample */

#endif
