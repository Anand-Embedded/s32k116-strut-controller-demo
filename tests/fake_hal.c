#include <string.h>
#include "fake_hal.h"

uint32_t  fake_ms;
uint16_t  fake_current;
hb_legs_t fake_legs;
uint16_t  fake_duty;
int       fake_cross;
uint32_t  fake_rev_gap;
uint8_t   fake_nvm[64];
int       fake_nvm_fail;
int       fake_nvm_writes;

static hb_legs_t last_dir;
static uint32_t  off_at;

void fake_reset(void)
{
    fake_ms = 1000;
    fake_current = 0;
    fake_legs = HB_LEGS_OFF;
    fake_duty = 0;
    fake_cross = 0;
    fake_rev_gap = UINT32_MAX;
    memset(fake_nvm, 0xFF, sizeof fake_nvm);   /* erased flash */
    fake_nvm_fail = 0;
    fake_nvm_writes = 0;
    last_dir = HB_LEGS_OFF;
}

void hal_hb_legs(hb_legs_t legs)
{
    if (legs != HB_LEGS_OFF && fake_legs != HB_LEGS_OFF && legs != fake_legs)
        fake_cross++;
    if (legs == HB_LEGS_OFF && fake_legs != HB_LEGS_OFF)
        off_at = fake_ms;
    if (legs != HB_LEGS_OFF && fake_legs == HB_LEGS_OFF && last_dir != HB_LEGS_OFF &&
        legs != last_dir && fake_ms - off_at < fake_rev_gap)
        fake_rev_gap = fake_ms - off_at;
    if (legs != HB_LEGS_OFF)
        last_dir = legs;
    fake_legs = legs;
}

void     hal_hb_duty(uint16_t permille) { fake_duty = permille; }
uint16_t hal_hb_current_ma(void)        { return fake_current; }
uint32_t hal_ms(void)                   { return fake_ms; }

int hal_nvm_read(void *dst, uint32_t len)
{
    if (fake_nvm_fail || len > sizeof fake_nvm)
        return -1;
    memcpy(dst, fake_nvm, len);
    return 0;
}

int hal_nvm_write(const void *src, uint32_t len)
{
    if (fake_nvm_fail || len > sizeof fake_nvm)
        return -1;
    memcpy(fake_nvm, src, len);
    fake_nvm_writes++;
    return 0;
}
