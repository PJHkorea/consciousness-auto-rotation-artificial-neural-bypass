/* %%writefile fluxmesh_spinal_direct_bridge.h*/

/**
 * @file fluxmesh_spinal_direct_bridge.h
 * @brief Lock-free spino-cortical direct bridge with ping-pong double buffering and O(1) CRC8.
 * @warning Compile with -O2 or -O3. Do not use -ffast-math or -Ofast, which
 *          optimize away IEEE-754 NaN checks.
 * @license GNU GPLv3
 */

#ifndef FLUXMESH_SPINAL_DIRECT_BRIDGE_H
#define FLUXMESH_SPINAL_DIRECT_BRIDGE_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#define SPIN_SYNC_HEADER 0xAA55

/* J1850 256-byte branchless CRC8 lookup table */
static const uint8_t spinal_crc8_table[256] = {
    0x00,0x1D,0x3A,0x27,0x74,0x69,0x4E,0x53,0xE8,0xF5,0xD2,0xCF,0x9C,0x81,0xA6,0xBB,
    0xCD,0xD0,0xF7,0xEA,0xB9,0xA4,0x83,0x9E,0x25,0x38,0x1F,0x02,0x51,0x4C,0x6B,0x76,
    0x87,0x9A,0xBD,0xA0,0xF3,0xEE,0xC9,0xD4,0x6F,0x72,0x55,0x48,0x1B,0x06,0x21,0x3C,
    0x4A,0x57,0x70,0x6D,0x3E,0x23,0x04,0x19,0xA2,0xBF,0x98,0x85,0xD6,0xCB,0xEC,0xF1,
    0x13,0x0E,0x29,0x34,0x67,0x7A,0x5D,0x40,0xFB,0xE6,0xC1,0xDC,0x8F,0x92,0xB5,0xA8,
    0xDE,0xC3,0xE4,0xF9,0xAA,0xB7,0x90,0x8D,0x36,0x2B,0x0C,0x11,0x42,0x5F,0x78,0x65,
    0x94,0x89,0xAE,0xB3,0xE0,0xFD,0xDA,0xC7,0x7C,0x61,0x46,0x5B,0x08,0x15,0x32,0x2F,
    0x59,0x44,0x63,0x7E,0x2D,0x30,0x17,0x0A,0xB1,0xAC,0x8B,0x96,0xC5,0xD8,0xFF,0xE2,
    0x26,0x3B,0x1C,0x01,0x52,0x4F,0x68,0x75,0xCE,0xD3,0xF4,0xE9,0xBA,0xA7,0x80,0x9D,
    0xEB,0xF6,0xD1,0xCC,0x9F,0x82,0xA5,0xB8,0x03,0x1E,0x39,0x24,0x77,0x6A,0x4D,0x50,
    0xA1,0xBC,0x9B,0x86,0xD5,0xC8,0xEF,0xF2,0x49,0x54,0x73,0x6E,0x3D,0x20,0x07,0x1A,
    0x6C,0x71,0x56,0x4B,0x18,0x05,0x22,0x3F,0x84,0x99,0xBE,0xA3,0xF0,0xED,0xCA,0xD7,
    0x35,0x28,0x0F,0x12,0x41,0x5C,0x7B,0x66,0xDD,0xC0,0xE7,0xFA,0xA9,0xB4,0x93,0x8E,
    0xF8,0xE5,0xC2,0xDF,0x8C,0x91,0xB6,0xAB,0x10,0x0D,0x2A,0x37,0x64,0x79,0x5E,0x43,
    0xB2,0xAF,0x88,0x95,0xC6,0xDB,0xFC,0xE1,0x5A,0x47,0x60,0x7D,0x2E,0x33,0x14,0x09,
    0x7F,0x62,0x45,0x58,0x0B,0x16,0x31,0x2C,0x97,0x8A,0xAD,0xB0,0xE3,0xFE,0xD9,0xC4
};

/**
 * @brief Computes J1850 CRC8 checksum in O(1) per byte via lookup table.
 * @param data Pointer to volatile byte buffer.
 * @param len Number of bytes to checksum.
 * @return 8-bit CRC digest.
 */
static inline uint8_t calc_fast_crc8(const volatile uint8_t* data, size_t len) {
    uint8_t crc = 0x00;
    for (size_t i = 0; i < len; i++) {
        crc = spinal_crc8_table[crc ^ data[i]];
    }
    return crc;
}

/**
 * @struct SpinalPacket
 * @brief Packed 25-byte binary frame for tear-free spino-cortical transmission.
 */
#pragma pack(push, 1)
typedef struct {
    uint16_t sync;        /**< Sync header (0xAA55) */
    uint16_t node_id;     /**< Source channel identifier */
    uint8_t  status;      /**< Node health flag (0x00: nominal, 0xFF: isolated) */
    uint8_t  reserved[3]; /**< Explicit 32-bit alignment padding */
    uint32_t sequence;    /**< Monotonic packet sequence counter */
    float    p00;         /**< Scalar error covariance */
    float    dx;          /**< Filtered state x0 (or -99.0f on isolation) */
    float    dy;          /**< Filtered state x1 (or -99.0f on isolation) */
    uint8_t  crc8;        /**< J1850 CRC8 integrity checksum */
} SpinalPacket;
#pragma pack(pop)

/* Lock-free ping-pong double buffer state */
static volatile SpinalPacket tx_ping_pong_buffer[2];
static volatile uint8_t current_buffer_idx = 0;
static uint32_t spinal_tx_seq = 0;

/**
 * @struct CellNode32
 * @brief Single-precision peripheral filter node state.
 */
typedef struct {
    float    x0, x1, p00, p11; /**< Scalar state and covariance variables */
    uint32_t fail_cnt;         /**< Consecutive over-range fault counter */
    bool     is_isolated;      /**< Permanent isolation flag */
} CellNode32;

/**
 * @brief Initializes a 32-bit peripheral filter node.
 * @param self Pointer to the cell node instance.
 */
static inline void fluxmesh_cell32_init(CellNode32* const self) {
    self->x0 = 0.0f; self->x1 = 0.0f;
    self->p00 = 1.0f; self->p11 = 1.0f;
    self->fail_cnt = 0;
    self->is_isolated = false;
}

/**
 * @brief Executes Layer 1 filtering, packet serialization, CRC8 signing, and atomic buffer flip.
 * @param cell Pointer to the peripheral cell node.
 * @param raw_signal Volatile raw ADC/sensor sample.
 * @param cos_t Precomputed cosine phase factor.
 * @param sin_t Precomputed sine phase factor.
 */
static inline void fluxmesh_spinal_bridge_execute(
    CellNode32* const cell, volatile float raw_signal, float cos_t, float sin_t
) {
    uint8_t back_idx = current_buffer_idx ^ 1U;
    volatile SpinalPacket* const pkt = &tx_ping_pong_buffer[back_idx];

    pkt->sync = SPIN_SYNC_HEADER;
    pkt->node_id = 0x01;
    pkt->reserved[0] = 0; pkt->reserved[1] = 0; pkt->reserved[2] = 0;
    pkt->sequence = spinal_tx_seq++;

    /* Isolate on over-range voltage surge (>1e6f) or IEEE-754 NaN */
    if (raw_signal != raw_signal || raw_signal > 1e6f || raw_signal < -1e6f) {
        if (++cell->fail_cnt > 10) cell->is_isolated = true;
        pkt->status = 0xFF;
        pkt->p00 = cell->p00;
        pkt->dx = -99.0f;
        pkt->dy = -99.0f;
    } else if (cell->is_isolated) {
        pkt->status = 0xFF;
        pkt->p00 = cell->p00;
        pkt->dx = -99.0f;
        pkt->dy = -99.0f;
    } else {
        cell->fail_cnt = 0;
        float e = raw_signal * 0.01f;
        float k_scale = (6.0f * e) / (12.0f + e * e);
        float k0 = cell->p00 * k_scale;

        cell->x0 = (cell->x0 * k0) + (raw_signal * (1.0f - k0));
        cell->x1 = (cell->x0 * sin_t) + (raw_signal * cos_t * 0.1f);
        cell->p00 = (1.0f - k0) * cell->p00 * (1.0f - k0) + (k0 * k0);
        cell->p11 = cell->p00;

        pkt->status = 0x00;
        pkt->p00 = cell->p00;
        pkt->dx = cell->x0;
        pkt->dy = cell->x1;
    }

    pkt->crc8 = calc_fast_crc8((const volatile uint8_t*)pkt, sizeof(SpinalPacket) - 1);

    /* Enforce compiler memory barrier prior to atomic ping-pong buffer swap */
    __asm__ volatile("" ::: "memory");
    current_buffer_idx = back_idx;
}

#endif /* FLUXMESH_SPINAL_DIRECT_BRIDGE_H */
