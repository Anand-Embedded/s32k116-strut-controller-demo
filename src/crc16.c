#include "crc16.h"

uint16_t crc16_update(uint16_t crc, uint8_t b)
{
    uint32_t c = (uint32_t)crc ^ ((uint32_t)b << 8);
    for (int i = 0; i < 8; i++)
        c = (c & 0x8000u) ? (c << 1) ^ 0x1021u : c << 1;
    return (uint16_t)c;
}

uint16_t crc16_ccitt(const uint8_t *d, uint32_t n)
{
    uint16_t crc = 0xFFFF;
    while (n--)
        crc = crc16_update(crc, *d++);
    return crc;
}
