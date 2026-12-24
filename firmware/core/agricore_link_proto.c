/**
 * @file    agricore_link_proto.c
 * @brief   Little-endian wire serialization + CRC-16/CCITT-FALSE framing.
 */
#include "agricore_link_proto.h"
#include <string.h>

#define TELEMETRY_WIRE_LEN  (32U)  /* 4 + 6*4 + 4 = 32 bytes exact */

static void put_u16_le(uint8_t *b, uint16_t v)
{
    b[0] = (uint8_t)(v & 0xFFU);
    b[1] = (uint8_t)((v >> 8) & 0xFFU);
}

static uint16_t get_u16_le(const uint8_t *b)
{
    return (uint16_t)((uint16_t)b[0] | ((uint16_t)b[1] << 8));
}

static void put_u32_le(uint8_t *b, uint32_t v)
{
    b[0] = (uint8_t)(v & 0xFFU);
    b[1] = (uint8_t)((v >> 8) & 0xFFU);
    b[2] = (uint8_t)((v >> 16) & 0xFFU);
    b[3] = (uint8_t)((v >> 24) & 0xFFU);
}

static uint32_t get_u32_le(const uint8_t *b)
{
    return (uint32_t)b[0]
         | ((uint32_t)b[1] << 8)
         | ((uint32_t)b[2] << 16)
         | ((uint32_t)b[3] << 24);
}

static void put_f32_le(uint8_t *b, float v)
{
    uint32_t u = 0U;
    memcpy(&u, &v, sizeof(u));
    put_u32_le(b, u);
}

static float get_f32_le(const uint8_t *b)
{
    uint32_t u = get_u32_le(b);
    float v = 0.0f;
    memcpy(&v, &u, sizeof(v));
    return v;
}

uint16_t agri_crc16_ccitt(const uint8_t *data, size_t len)
{
    uint16_t crc = 0xFFFFU;
    if (!data) { return crc; }
    for (size_t i = 0U; i < len; ++i) {
        crc ^= (uint16_t)((uint16_t)data[i] << 8);
        for (uint8_t bit = 0U; bit < 8U; ++bit) {
            if ((crc & 0x8000U) != 0U) {
                crc = (uint16_t)((crc << 1) ^ 0x1021U);
            } else {
                crc = (uint16_t)(crc << 1);
            }
        }
    }
    return crc;
}

size_t agri_link_encode_telemetry(uint16_t seq_id,
                                  const agri_telemetry_pkt_t *pkt,
                                  uint8_t *out_buf,
                                  size_t out_cap)
{
    const size_t total = TELEMETRY_WIRE_LEN + AGRI_LINK_OVERHEAD;
    if (!pkt || !out_buf || out_cap < total) {
        return 0U;
    }

    out_buf[0] = AGRI_LINK_SYNC0;
    out_buf[1] = AGRI_LINK_SYNC1;
    out_buf[2] = (uint8_t)AGRI_MSG_TELEMETRY;
    put_u16_le(&out_buf[3], seq_id);
    out_buf[5] = (uint8_t)TELEMETRY_WIRE_LEN;

    uint8_t *p = &out_buf[6];
    put_u32_le(&p[0],  pkt->timestamp_s);
    put_f32_le(&p[4],  pkt->theta_hat);
    put_f32_le(&p[8],  pkt->wr_hat);
    put_f32_le(&p[12], pkt->do_hat);
    put_f32_le(&p[16], pkt->ec_hat);
    put_f32_le(&p[20], pkt->vbus_v);
    put_f32_le(&p[24], pkt->i_act_a);
    p[28] = pkt->fsm_state;
    p[29] = pkt->bist_mask_bits;
    p[30] = pkt->ctrl_mode_id;
    p[31] = pkt->fault_flags_lo;

    /* CRC covers [type .. end of payload] = bytes [2 .. 6+32-1] */
    uint16_t crc = agri_crc16_ccitt(&out_buf[2], 4U + TELEMETRY_WIRE_LEN);
    put_u16_le(&out_buf[6U + TELEMETRY_WIRE_LEN], crc);
    return total;
}

bool agri_link_decode_telemetry(const uint8_t *frame,
                                size_t frame_len,
                                uint16_t *seq_id_out,
                                agri_telemetry_pkt_t *pkt_out)
{
    const size_t expected = TELEMETRY_WIRE_LEN + AGRI_LINK_OVERHEAD;
    if (!frame || !pkt_out || frame_len != expected) {
        return false;
    }
    if (frame[0] != AGRI_LINK_SYNC0 || frame[1] != AGRI_LINK_SYNC1) {
        return false;
    }
    if (frame[2] != (uint8_t)AGRI_MSG_TELEMETRY || frame[5] != (uint8_t)TELEMETRY_WIRE_LEN) {
        return false;
    }

    uint16_t rx_crc = get_u16_le(&frame[6U + TELEMETRY_WIRE_LEN]);
    uint16_t calc_crc = agri_crc16_ccitt(&frame[2], 4U + TELEMETRY_WIRE_LEN);
    if (rx_crc != calc_crc) {
        return false;
    }

    if (seq_id_out) {
        *seq_id_out = get_u16_le(&frame[3]);
    }
    const uint8_t *p = &frame[6];
    pkt_out->timestamp_s    = get_u32_le(&p[0]);
    pkt_out->theta_hat      = get_f32_le(&p[4]);
    pkt_out->wr_hat         = get_f32_le(&p[8]);
    pkt_out->do_hat         = get_f32_le(&p[12]);
    pkt_out->ec_hat         = get_f32_le(&p[16]);
    pkt_out->vbus_v         = get_f32_le(&p[20]);
    pkt_out->i_act_a        = get_f32_le(&p[24]);
    pkt_out->fsm_state      = p[28];
    pkt_out->bist_mask_bits = p[29];
    pkt_out->ctrl_mode_id   = p[30];
    pkt_out->fault_flags_lo = p[31];
    return true;
}
