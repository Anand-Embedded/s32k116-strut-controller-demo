#ifndef FAKE_HAL_H
#define FAKE_HAL_H

#include "hal.h"

extern uint32_t  fake_ms;
extern uint16_t  fake_current;
extern hb_legs_t fake_legs;
extern uint16_t  fake_duty;
extern int       fake_cross;      /* EXTEND <-> RETRACT without OFF in between */
extern uint32_t  fake_rev_gap;    /* shortest off time before a reversal */
extern uint8_t   fake_nvm[64];
extern int       fake_nvm_fail;
extern int       fake_nvm_writes;

void fake_reset(void);

#endif
