#ifndef LINK_H
#define LINK_H

#include <stdbool.h>
#include <stdint.h>
#include "hbridge.h"
#include "params.h"

/* Frame: SOF | LEN | CMD | DATA[LEN] | CRC16 hi | CRC16 lo, CRC over LEN..DATA */
#define LINK_SOF       0xA5u
#define LINK_MAX       32u
#define LINK_FRAME_MAX (LINK_MAX + 5u)

enum {
    CMD_STATUS    = 0x01,
    CMD_GET_PARAM = 0x02,  /* [id] -> [id, hi, lo] */
    CMD_SET_PARAM = 0x03,  /* [id, hi, lo] -> [id, stored hi, lo], needs activation */
    CMD_READ_UID  = 0x04,  /* -> uid[12] */
    CMD_WRITE_KEY = 0x05,  /* key[8] -> [1] */
    CMD_NAK       = 0x7F,  /* [request cmd, error] */
    CMD_REPLY     = 0x80   /* reply cmd = request | CMD_REPLY */
};
enum { ERR_CMD = 1, ERR_ARG, ERR_LOCKED, ERR_KEY, ERR_NVM };

typedef struct {
    uint8_t cmd, len;
    uint8_t data[LINK_MAX];
} link_frame_t;

typedef struct {
    uint8_t      state, n, crc_hi;
    uint16_t     crc;
    link_frame_t f;
} link_rx_t;

typedef struct {
    params_t      *params;
    const hb_t    *strut;
    const uint8_t *uid;      /* 12 bytes */
    const uint8_t *secret;   /* 16 bytes; a CSEc key slot on the target */
    bool           activated;
} link_ctx_t;

void    link_rx_reset(link_rx_t *rx);   /* also on inter-byte timeout */
bool    link_rx_byte(link_rx_t *rx, uint8_t b);   /* true: rx->f holds a good frame */
uint8_t link_build(uint8_t *out, uint8_t cmd, const uint8_t *data, uint8_t len);
uint8_t link_dispatch(link_ctx_t *c, const link_frame_t *req, uint8_t *out);  /* reply length */

#endif
