/* %%writefile fluxmesh_spinal_direct_bridge_test.h */

/**
 * @file fluxmesh_spinal_direct_bridge_test.h
 * @brief Deterministic 1 kHz stress test harness for the spino-cortical direct bridge.
 * @license GNU GPLv3
 */

#ifndef FLUXMESH_SPINAL_DIRECT_BRIDGE_TEST_H
#define FLUXMESH_SPINAL_DIRECT_BRIDGE_TEST_H

#include "fluxmesh_spinal_direct_bridge.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

/**
 * @struct BridgeTestTelemetry
 * @brief Telemetry metrics for CRC8 integrity, fault isolation, and filter convergence.
 */
typedef struct {
    uint32_t total_cycles;         /**< Total simulated 1 kHz steps */
    uint32_t isolated_events;      /**< Count of cycles with active fault isolation (0xFF) */
    uint32_t checksum_failures;    /**< Count of J1850 CRC8 verification errors */
    float    accumulated_variance; /**< Cumulative tracking error margin */
} BridgeTestTelemetry;

/**
 * @brief Runs a 1 kHz stress simulation with injected over-range surges and IEEE-754 NaN values.
 * @param telemetry Pointer to the telemetry output structure.
 * @param steps Number of simulation iterations to execute.
 */
static inline void fluxmesh_spinal_bridge_run_stress_test(BridgeTestTelemetry* const telemetry, uint32_t steps) {
    CellNode32 test_cell;
    fluxmesh_cell32_init(&test_cell);
    
    telemetry->total_cycles = 0;
    telemetry->isolated_events = 0;
    telemetry->checksum_failures = 0;
    telemetry->accumulated_variance = 0.0f;

    /* 10 Hz target harmonic sampled at 1 kHz */
    float theta = 0.0f;
    const float delta_theta = 2.0f * 3.14159265f * 10.0f / 1000.0f;

    for (uint32_t i = 0; i < steps; i++) {
        telemetry->total_cycles++;
        
        float cos_t = cosf(theta);
        float sin_t = sinf(theta);
        theta += delta_theta;

        /* Synthetic baseline signal with deterministic white-noise component */
        float raw_signal_input = 2.5f * sinf(theta * 0.5f) + (((float)(i % 13) - 6.0f) * 0.1f);

        /* Fault injection scenarios */
        if (i == 500) {
            /* Cycle 500: High-voltage surge injection */
            raw_signal_input = 2e6f; 
        } else if (i >= 501 && i <= 515) {
            /* Cycles 501-515: IEEE-754 quiet NaN injection via strict-aliasing safe copy */
            uint32_t nan_bits = 0x7FC00000;
            memcpy(&raw_signal_input, &nan_bits, sizeof(float));
        }

        /* 1. Execute Layer 1 filter, serialization, CRC8 signing, and atomic buffer flip */
        fluxmesh_spinal_bridge_execute(&test_cell, raw_signal_input, cos_t, sin_t);

        /* 2. Read active buffer post-swap */
        uint8_t active_idx = current_buffer_idx;
        volatile SpinalPacket* const read_out_packet = &tx_ping_pong_buffer[active_idx];

        /* 3. Verify O(1) CRC8 integrity */
        uint8_t verified_crc = calc_fast_crc8((const volatile uint8_t*)read_out_packet, sizeof(SpinalPacket) - 1);
        if (read_out_packet->crc8 != verified_crc) {
            telemetry->checksum_failures++;
        }

        /* 4. Validate fault isolation clamping (-99.0f) and nominal convergence */
        if (read_out_packet->status == 0xFF) {
            telemetry->isolated_events++;
            if (read_out_packet->dx != -99.0f || read_out_packet->dy != -99.0f) {
                telemetry->accumulated_variance += 999.0f; 
            }
        } else {
            telemetry->accumulated_variance += fabsf(read_out_packet->dx - (2.5f * sinf(theta * 0.5f)));
        }
    }
}

/**
 * @brief Prints the Layer 1 spino-cortical bridge verification report.
 * @param telemetry Pointer to the populated telemetry structure.
 */
static inline void fluxmesh_spinal_bridge_print_report(const BridgeTestTelemetry* const telemetry) {
    printf("\n==============================================================================\n");
    printf("FLUXMESH Spino-Cortical Direct Bridge (Layer 1) Verification Report\n");
    printf("==============================================================================\n");
    printf(" -> Total Processed Steps  : %u Steps (@ 1 kHz)\n", telemetry->total_cycles);
    printf(" -> Checksum Jitter Errors : %u (Target: 0)\n", telemetry->checksum_failures);
    printf(" -> Apoptosis Isolations   : %u (Target: >=15)\n", telemetry->isolated_events);
    printf(" -> Filter Residual Drift  : %f\n", telemetry->accumulated_variance / (float)telemetry->total_cycles);
    printf("------------------------------------------------------------------------------\n");
    
    if (telemetry->checksum_failures == 0 && telemetry->isolated_events >= 15) {
        printf("[RESULT] STATUS: PASSED\n");
    } else {
        printf("[RESULT] STATUS: FAILED\n");
    }
    printf("==============================================================================\n\n");
}

#endif /* FLUXMESH_SPINAL_DIRECT_BRIDGE_TEST_H */
