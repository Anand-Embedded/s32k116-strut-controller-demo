#include <stddef.h>
#include "params.h"
#include "crc16.h"
#include "hal.h"

typedef char params_layout_check[(sizeof(params_t) == 2u * (P_COUNT + 2u)) ? 1 : -1];

static const struct { uint16_t lo, hi, def; } lim[P_COUNT] = {
    [P_DUTY]     = {  100,  1000,   800 },
    [P_RAMP_MS]  = {    0,  2000,   300 },
    [P_RUN_MS]   = {  100, 30000,  4000 },  /* no "run forever" in the field */
    [P_TRIP_MA]  = { 1000, 20000, 12000 },
    [P_STALL_MA] = {  500, 20000,  8000 },
    [P_STALL_MS] = {   50,  2000,   300 },
    [P_CH_MASK]  = {    0,     7,     7 },
    [P_LIMIT_IN] = {    0,     1,     0 },
};

static uint16_t clamp(unsigned id, uint16_t v)
{
    if (v < lim[id].lo) return lim[id].lo;
    if (v > lim[id].hi) return lim[id].hi;
    return v;
}

static void clamp_all(params_t *p)
{
    for (unsigned i = 0; i < P_COUNT; i++)
        p->v[i] = clamp(i, p->v[i]);
    if (p->v[P_STALL_MA] > p->v[P_TRIP_MA])
        p->v[P_STALL_MA] = p->v[P_TRIP_MA];
}

static uint16_t calc_crc(const params_t *p)
{
    return crc16_ccitt((const uint8_t *)p, (uint32_t)offsetof(params_t, crc));
}

void params_defaults(params_t *p)
{
    p->version = PARAMS_VERSION;
    for (unsigned i = 0; i < P_COUNT; i++)
        p->v[i] = lim[i].def;
    p->crc = calc_crc(p);
}

bool params_load(params_t *p)
{
    if (hal_nvm_read(p, sizeof *p) != 0 || p->version != PARAMS_VERSION || p->crc != calc_crc(p)) {
        params_defaults(p);
        return false;
    }
    clamp_all(p);   /* a valid CRC doesn't make an old or forged value safe */
    return true;
}

int params_save(params_t *p)
{
    p->version = PARAMS_VERSION;
    p->crc = calc_crc(p);
    return hal_nvm_write(p, sizeof *p);
}

bool params_set(params_t *p, unsigned id, uint16_t val)
{
    if (id >= P_COUNT)
        return false;
    p->v[id] = val;
    clamp_all(p);
    return true;
}
