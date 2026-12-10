#include <string.h>
#include "link.h"
#include "activation.h"
#include "crc16.h"

enum { RX_HUNT, RX_LEN, RX_CMD, RX_DATA, RX_CRC_HI, RX_CRC_LO };

void link_rx_reset(link_rx_t *rx)
{
    rx->state = RX_HUNT;
}

bool link_rx_byte(link_rx_t *rx, uint8_t b)
{
    switch (rx->state) {
    case RX_HUNT:
        if (b == LINK_SOF)
            rx->state = RX_LEN;
        return false;
    case RX_LEN:
        if (b > LINK_MAX) {
            rx->state = (b == LINK_SOF) ? RX_LEN : RX_HUNT;   /* a stray SOF before the real one */
            return false;
        }
        rx->f.len = b;
        rx->n = 0;
        rx->crc = crc16_update(0xFFFF, b);
        rx->state = RX_CMD;
        return false;
    case RX_CMD:
        rx->f.cmd = b;
        rx->crc = crc16_update(rx->crc, b);
        rx->state = rx->f.len ? RX_DATA : RX_CRC_HI;
        return false;
    case RX_DATA:
        rx->f.data[rx->n++] = b;
        rx->crc = crc16_update(rx->crc, b);
        if (rx->n == rx->f.len)
            rx->state = RX_CRC_HI;
        return false;
    case RX_CRC_HI:
        rx->crc_hi = b;
        rx->state = RX_CRC_LO;
        return false;
    default:
        rx->state = RX_HUNT;
        return (uint16_t)((rx->crc_hi << 8) | b) == rx->crc;
    }
}

uint8_t link_build(uint8_t *out, uint8_t cmd, const uint8_t *data, uint8_t len)
{
    uint16_t crc;

    out[0] = LINK_SOF;
    out[1] = len;
    out[2] = cmd;
    if (len)
        memcpy(&out[3], data, len);
    crc = crc16_ccitt(&out[1], (uint32_t)len + 2u);
    out[3 + len] = (uint8_t)(crc >> 8);
    out[4 + len] = (uint8_t)crc;
    return (uint8_t)(len + 5u);
}

static uint8_t nak(uint8_t *out, uint8_t cmd, uint8_t err)
{
    uint8_t d[2] = { cmd, err };
    return link_build(out, CMD_NAK, d, 2);
}

static uint8_t reply(uint8_t *out, uint8_t cmd, const uint8_t *d, uint8_t len)
{
    return link_build(out, (uint8_t)(cmd | CMD_REPLY), d, len);
}

uint8_t link_dispatch(link_ctx_t *c, const link_frame_t *req, uint8_t *out)
{
    const uint8_t *in = req->data;
    uint8_t d[3];

    switch (req->cmd) {
    case CMD_STATUS:
        d[0] = c->activated;
        d[1] = (uint8_t)c->strut->state;
        d[2] = (uint8_t)c->strut->fault;
        return reply(out, req->cmd, d, 3);

    case CMD_GET_PARAM:
        if (req->len != 1 || in[0] >= P_COUNT)
            return nak(out, req->cmd, ERR_ARG);
        d[0] = in[0];
        d[1] = (uint8_t)(c->params->v[in[0]] >> 8);
        d[2] = (uint8_t)c->params->v[in[0]];
        return reply(out, req->cmd, d, 3);

    case CMD_SET_PARAM:
        if (!c->activated)
            return nak(out, req->cmd, ERR_LOCKED);
        if (req->len != 3 || !params_set(c->params, in[0], (uint16_t)((in[1] << 8) | in[2])))
            return nak(out, req->cmd, ERR_ARG);
        if (params_save(c->params) != 0)
            return nak(out, req->cmd, ERR_NVM);
        d[0] = in[0];
        d[1] = (uint8_t)(c->params->v[in[0]] >> 8);
        d[2] = (uint8_t)c->params->v[in[0]];
        return reply(out, req->cmd, d, 3);

    case CMD_READ_UID:
        return reply(out, req->cmd, c->uid, ACT_UID_LEN);

    case CMD_WRITE_KEY:
        if (req->len != ACT_KEY_LEN)
            return nak(out, req->cmd, ERR_ARG);
        if (!act_verify(c->secret, c->uid, in))
            return nak(out, req->cmd, ERR_KEY);
        c->activated = true;
        d[0] = 1;
        return reply(out, req->cmd, d, 1);

    default:
        return nak(out, req->cmd, ERR_CMD);
    }
}
