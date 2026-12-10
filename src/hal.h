#ifndef HAL_H
#define HAL_H

#include <stdint.h>

/* One diagonal pair at a time: no value turns on both FETs of one leg. */
typedef enum { HB_LEGS_OFF, HB_LEGS_EXTEND, HB_LEGS_RETRACT } hb_legs_t;

void     hal_hb_legs(hb_legs_t legs);
void     hal_hb_duty(uint16_t permille);
uint16_t hal_hb_current_ma(void);
uint32_t hal_ms(void);

int hal_nvm_read(void *dst, uint32_t len);        /* 0 = ok */
int hal_nvm_write(const void *src, uint32_t len); /* 0 = ok */

#endif
