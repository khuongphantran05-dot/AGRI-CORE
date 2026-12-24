/**
 * @file    agricore_link_proto.h
 * @brief   Deterministic Binary Inter-MCU Protocol (STM32H563 <-> ESP32-S3)
 *          over USART6 / SPI6 with Sync Bytes (0xAA 0x55), SeqID & CRC-16/CCITT.
 */
#ifndef AGRICORE_LINK_PROTO_H
#define AGRICORE_LINK_PROTO_H

#include "agricore_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define AGRI_LINK_SYNC0         (0xAAU)
#define AGRI_LINK_SYNC1         (0x55U)
#define AGRI_LINK_MAX_PAYLOAD   (64U)
#define AGRI_LINK_OVERHEAD      (8U)   /* 2 sync + 1 type + 2 seq + 1 len + 2 crc16 */
#define AGRI_LINK_MAX_FRAME     (AGRI_LINK_MAX_PAYLOAD + AGRI_LINK_OVERHEAD)

typedef enum {
    AGRI_MSG_TELEMETRY = 0x01,  /* STM32 -> ESP32: 4-state EKF, BIST, safety, actuator status */
    AGRI_MSG_HEARTBEAT = 0x02,  /* Bidirectional keepalive */
    AGRI_MSG_ACK       = 0x03,
    AGRI_MSG_NACK      = 0x04,
    AGRI_MSG_CFG_SET   = 0x10   /* ESP32 -> STM32: Remote setpoint / ack request (bounded!) */
} agri_msg_type_t;

/** Fixed-layout telemetry payload (serialized little-endian explicitly, no struct padding issues) */
typedef struct {
    uint32_t timestamp_s;
    float    theta_hat;
    float    wr_hat;
    float    do_hat;
    float    ec_hat;
    float    vbus_v;
    float    i_act_a;
    uint8_t  fsm_state;
    uint8_t  bist_mask_bits;   /* bit0=m_th, bit1=m_do, bit2=m_ec */
    uint8_t  ctrl_mode_id;
    uint8_t  fault_flags_lo;
} agri_telemetry_pkt_t;

/** Compute CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF) */
uint16_t agri_crc16_ccitt(const uint8_t *data, size_t len);

/** Encode telemetry packet into wire frame; returns total bytes or 0 on error */
size_t agri_link_encode_telemetry(uint16_t seq_id,
                                  const agri_telemetry_pkt_t *pkt,
                                  uint8_t *out_buf,
                                  size_t out_cap);

/** Decode & verify CRC-16 of a received frame; returns true only if sync, len & CRC match */
bool agri_link_decode_telemetry(const uint8_t *frame,
                                size_t frame_len,
                                uint16_t *seq_id_out,
                                agri_telemetry_pkt_t *pkt_out);

#ifdef __cplusplus
}
#endif

#endif /* AGRICORE_LINK_PROTO_H */
