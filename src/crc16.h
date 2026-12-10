#ifndef CRC16_H
#define CRC16_H

#include <stdint.h>

/* CRC-16/CCITT-FALSE: poly 0x1021, init 0xFFFF. "123456789" -> 0x29B1 */
uint16_t crc16_update(uint16_t crc, uint8_t b);
uint16_t crc16_ccitt(const uint8_t *d, uint32_t n);

#endif
