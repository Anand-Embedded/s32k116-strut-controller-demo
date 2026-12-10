#ifndef PARAMS_H
#define PARAMS_H

#include <stdbool.h>
#include <stdint.h>

#define PARAMS_VERSION 1u

enum {
    P_DUTY,      /* strut PWM, permille */
    P_RAMP_MS,
    P_RUN_MS,
    P_TRIP_MA,
    P_STALL_MA,  /* never above P_TRIP_MA */
    P_STALL_MS,
    P_CH_MASK,   /* bit0 latch, bit1 strut, bit2 aux */
    P_LIMIT_IN,  /* door switch input, off by default */
    P_COUNT
};

/* Stored as-is in emulated EEPROM. All 16-bit, so no padding. */
typedef struct {
    uint16_t version;
    uint16_t v[P_COUNT];
    uint16_t crc;
} params_t;

void params_defaults(params_t *p);
bool params_load(params_t *p);          /* false: stored copy bad, defaults loaded */
int  params_save(params_t *p);          /* 0 = ok */
bool params_set(params_t *p, unsigned id, uint16_t val);  /* clamps; false on bad id */

#endif
