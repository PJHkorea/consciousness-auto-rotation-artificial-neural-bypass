/* %%writefile fluxmesh_cortical_resonance_engine_test.h */
/**
 * @file fluxmesh_cortical_resonance_engine_test.h
 * @brief Deterministic test harness for Layer 2 cortical ingress gating and covariance matrix recovery.
 * @license GNU GPLv3
 */

#ifndef FLUXMESH_CORTICAL_RESONANCE_ENGINE_TEST_H
#define FLUXMESH_CORTICAL_RESONANCE_ENGINE_TEST_H

#include "fluxmesh_cortical_resonance_engine.h"
#include <stdio.h>
#include <math.h>

/**
 * @struct CorticalTestTelemetry
 * @brief Telemetry metrics for covariance matrix determinant accuracy and attractor stability.
 */
typedef struct {
    uint32_t total_packets;       /**< Total valid packets ingested */
    uint32_t rerouted_cycles;     /**< Count of fail-safe isolation locks triggered */
    double   max_matrix_drift;    /**< Maximum determinant numerical error */
    double   avg_attractor_power; /**< Mean normalized context weight during nominal operation */
} CorticalTestTelemetry;

/**
 * @brief Initializes the cortical test telemetry container.
 * @param telemetry Pointer to the telemetry structure.
 */
static inline void fluxmesh_cortical_test_init(CorticalTestTelemetry* const telemetry) {
    telemetry->total_packets = 0;
    telemetry->rerouted_cycles = 0;
    telemetry->max_matrix_drift = 0.0;
    telemetry->avg_attractor_power = 0.0;
}

/**
 * @brief Executes a 1 kHz deterministic stress test with injected spinal fault packets.
 * @param telemetry Pointer to the telemetry output structure.
 * @param total_steps Number of 1 kHz simulation steps to run.
 */
static inline void fluxmesh_cortical_run_stress_test(CorticalTestTelemetry* const telemetry, uint32_t total_steps) {
    CorticalResonanceField test_field;
    fluxmesh_cortical_init(&test_field);
    
    fluxmesh_cortical_test_init(telemetry);
    double cumulative_attractor = 0.0;

    for (uint32_t i = 0; i < total_steps; i++) {
        InboundSpinalPacket packet = {0};
        packet.sync = SPIN_SYNC_HEADER;
        packet.node_id = 0x01;
        packet.status = 0x00;
        packet.sequence = i;
        
        /* Simulated scalar covariance trajectory from Layer 1 */
        packet.p00 = 1.0f / (1.0f + ((float)i * 0.0001f)); 

        /* 10 Hz harmonic test signal sampled at 1 kHz */
        float theta = 2.0f * 3.14159265f * 10.0f / 1000.0f * (float)i;
        packet.dx = 2.5f * sinf(theta);
        packet.dy = 2.5f * cosf(theta);

        /* Cycles 300-320: Inject upstream spinal isolation fault (0xFF, -99.0f) */
        if (i >= 300 && i <= 320) {
            packet.status = 0xFF;
            packet.dx = -99.0f;
            packet.dy = -99.0f;
        }

        /* Compute J1850 CRC8 checksum */
        uint8_t pre_crc = 0x00;
        const uint8_t* raw_bytes = (const uint8_t*)&packet;
        for (size_t j = 0; j < sizeof(InboundSpinalPacket) - 1; j++) {
            pre_crc = cortical_crc8_table[pre_crc ^ raw_bytes[j]];
        }
        packet.crc8 = pre_crc;

        /* Ingest packet into Layer 2 cortical resonance engine */
        bool is_processed = fluxmesh_cortical_ingest_packet(&test_field, &packet);
        if (!is_processed) continue;

        telemetry->total_packets++;

        /* Verify fail-safe energy lock during spinal death */
        if (test_field.is_spinal_dead) {
            telemetry->rerouted_cycles++;
            if (test_field.resonance_energy != 0.0 || test_field.P_mat[0][0] != 0.0 || test_field.P_mat[0][1] != 0.0) {
                telemetry->max_matrix_drift += 9999.0;
            }
        } else {
            /* Verify determinant accuracy of reconstructed 2x2 covariance matrix */
            double expected_p01 = (double)packet.dx * (double)packet.dy * 0.01;
            double expected_det = ((double)packet.p00 * (double)packet.p00) - (expected_p01 * expected_p01);
            double actual_det = (test_field.P_mat[0][0] * test_field.P_mat[1][1]) - (test_field.P_mat[0][1] * test_field.P_mat[1][0]);
            double current_drift = fabs(actual_det - expected_det);
            
            if (current_drift > telemetry->max_matrix_drift) {
                telemetry->max_matrix_drift = current_drift;
            }
            cumulative_attractor += test_field.context_weight;
        }
    }

    if (telemetry->total_packets > telemetry->rerouted_cycles) {
        telemetry->avg_attractor_power = cumulative_attractor / (double)(telemetry->total_packets - telemetry->rerouted_cycles);
    }
}

/**
 * @brief Prints the Layer 2 cortical verification metrics report.
 * @param telemetry Pointer to the populated telemetry structure.
 */
static inline void fluxmesh_cortical_print_report(const CorticalTestTelemetry* const telemetry) {
    printf("\n==============================================================================\n");
    printf("FLUXMESH Cortical Resonance Engine (Layer 2) Verification Report\n");
    printf("==============================================================================\n");
    printf(" -> Total Ingested Packets : %u Steps\n", telemetry->total_packets);
    printf(" -> Fail-Safe Isolation Locks: %u (Target: ==21)\n", telemetry->rerouted_cycles);
    printf(" -> Max Matrix Det Drift   : %.15f\n", telemetry->max_matrix_drift);
    printf(" -> Avg Attractor Power    : %.10f\n", telemetry->avg_attractor_power);
    printf("------------------------------------------------------------------------------\n");
    
    if (telemetry->max_matrix_drift < 1e-12 && telemetry->rerouted_cycles == 21) {
        printf("[RESULT] STATUS: PASSED\n");
    } else {
        printf("[RESULT] STATUS: FAILED\n");
    }
    printf("==============================================================================\n\n");
}

#endif /* FLUXMESH_CORTICAL_RESONANCE_ENGINE_TEST_H */
