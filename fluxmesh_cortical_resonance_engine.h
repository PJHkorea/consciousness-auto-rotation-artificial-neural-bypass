/* %%writefile fluxmesh_cortical_resonance_engine.h */
// Paste the cleaned C header contents below this magic line.

/**
 * @file fluxmesh_cortical_resonance_engine.h
 * @brief Layer 2 cortical ingress validation gate and covariance matrix recovery engine.
 * @license GNU GPLv3
 */

#ifndef FLUXMESH_CORTICAL_RESONANCE_ENGINE_H
#define FLUXMESH_CORTICAL_RESONANCE_ENGINE_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#define SPIN_SYNC_HEADER 0xAA55

/* J1850 256-byte branchless CRC8 lookup table */
static const uint8_t cortical_crc8_table[256] = {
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
 * @struct InboundSpinalPacket
 * @brief Packed 25-byte binary frame received from the spino-cortical bridge.
 */
#pragma pack(push, 1)
typedef struct {
    uint16_t sync;        /**< Sync header (0xAA55) */
    uint16_t node_id;     /**< Source node identifier */
    uint8_t  status;      /**< Node health flag (0x00: nominal, 0xFF: isolated) */
    uint8_t  reserved[3]; /**< Explicit 32-bit alignment padding */
    uint32_t sequence;    /**< Monotonic packet sequence counter */
    float    p00;         /**< Scalar error covariance from Layer 1 */
    float    dx;          /**< Rerouted X-axis displacement */
    float    dy;          /**< Rerouted Y-axis displacement */
    uint8_t  crc8;        /**< J1850 CRC8 integrity checksum */
} InboundSpinalPacket;
#pragma pack(pop)

/**
 * @struct CorticalResonanceField
 * @brief Double-precision host attractor state and recovered 2x2 covariance matrix.
 */
typedef struct {
    bool   is_spinal_dead;   /**< Upstream spinal isolation lock flag */
    double resonance_energy; /**< Squared displacement magnitude */
    double context_weight;   /**< Normalized attractor context gain */
    double P_mat[2][2];      /**< Reconstructed 2x2 covariance matrix */
} CorticalResonanceField;

/**
 * @brief Initializes the cortical resonance field to unitary covariance state.
 * @param field Pointer to the cortical field instance.
 */
static inline void fluxmesh_cortical_init(CorticalResonanceField* const field) {
    field->is_spinal_dead = false;
    field->resonance_energy = 0.0;
    field->context_weight = 0.0;
    field->P_mat[0][0] = 1.0; field->P_mat[0][1] = 0.0;
    field->P_mat[1][0] = 0.0; field->P_mat[1][1] = 1.0;
}

/**
 * @brief Validates an inbound packet via sync/CRC8 and updates the cortical field.
 * @param field Pointer to the cortical field instance.
 * @param pkt Pointer to the incoming 25-byte spinal packet.
 * @return True if packet integrity passed; false if dropped due to sync/CRC mismatch.
 */
static inline bool fluxmesh_cortical_ingest_packet(CorticalResonanceField* const field, const InboundSpinalPacket* const pkt) {
    if (!field || !pkt || pkt->sync != SPIN_SYNC_HEADER) return false;

    /* Verify J1850 CRC8 checksum in O(1) per byte */
    uint8_t crc = 0x00;
    const uint8_t* bytes = (const uint8_t*)pkt;
    for (size_t i = 0; i < sizeof(InboundSpinalPacket) - 1; i++) {
        crc = cortical_crc8_table[crc ^ bytes[i]];
    }
    if (crc != pkt->crc8) return false;

    /* Fail-safe lock: zero out resonance energy and covariance on spinal isolation */
    if (pkt->status == 0xFF || pkt->dx == -99.0f || pkt->dy == -99.0f) {
        field->is_spinal_dead = true;
        field->resonance_energy = 0.0;
        field->P_mat[0][0] = 0.0; field->P_mat[0][1] = 0.0;
        field->P_mat[1][0] = 0.0; field->P_mat[1][1] = 0.0;
        return true;
    }

    /* Promote to double precision and reconstruct cross-covariance terms */
    field->is_spinal_dead = false;
    double p00_d = (double)pkt->p00;
    double p01_d = (double)pkt->dx * (double)pkt->dy * 0.01;
    field->P_mat[0][0] = p00_d; field->P_mat[0][1] = p01_d;
    field->P_mat[1][0] = p01_d; field->P_mat[1][1] = p00_d;

    field->resonance_energy = (double)(pkt->dx * pkt->dx + pkt->dy * pkt->dy);
    field->context_weight = 1.0 / (1.0 + field->resonance_energy * 0.1);
    return true;
}

#endif /* FLUXMESH_CORTICAL_RESONANCE_ENGINE_H */
