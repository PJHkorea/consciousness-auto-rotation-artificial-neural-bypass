/* %%writefile fluxmesh_e2e_pipeline_demo.c */
/**
 * @file fluxmesh_e2e_pipeline_demo.c
 * @brief End-to-end integration demo: Layer 1 (8x4 Grid) -> Bridge (CRC8) -> Layer 2 (Cortex).
 * @warning Compile with -O2 or -O3. Do not use -ffast-math or -Ofast, which
 *          optimize away IEEE-754 NaN checks.
 * @license GNU GPLv3
 */

#include <stdio.h>
#include <math.h>
#include "fluxmesh_hybrid_test_core.h"
#include "fluxmesh_cortical_resonance_engine.h"

#define ROWS 4
#define COLS 8
#define TOTAL_CH (ROWS * COLS)

int main(void) {
    CellNode32 cells[TOTAL_CH];
    MeshNode64 mesh[TOTAL_CH];
    CorticalResonanceField cortex;

    for (int i = 0; i < TOTAL_CH; i++) {
        fluxmesh_cell32_init(&cells[i]);
        mesh[i].depth = 0.0;
        mesh[i].p00 = 1.0;
        mesh[i].is_broken = false;
    }
    fluxmesh_cortical_init(&cortex);

    printf("==========================================================================\n");
    printf("[E2E PIPELINE] Layer 1 (8x4 Grid) -> Bridge (CRC8) -> Layer 2 (Cortex)\n");
    printf("==========================================================================\n");

    uint32_t ok_packets = 0, cortical_locks = 0;

    for (uint32_t tick = 1; tick <= 60; tick++) {
        float cos_t = cosf(0.0628318f * (float)tick);
        float sin_t = sinf(0.0628318f * (float)tick);
        float cell_out[TOTAL_CH];

        /* [STAGE 1] Layer 1: 32-channel peripheral filtering and fault injection */
        for (int i = 0; i < TOTAL_CH; i++) {
            float raw = -0.60f - 0.05f * (float)(i / COLS);
            /* Ticks 1-15: Inject over-range fault at adjacent node [1][3] (idx 11) to trigger neighbor rerouting */
            if (tick <= 15 && i == 11) raw = 2.0e6f;
            /* Ticks 40-45: Inject simultaneous fault at target node [1][2] (idx 10) to trigger spinal death status */
            if (tick >= 40 && tick <= 45 && i == 10) raw = 2.0e6f;

            cell_out[i] = fluxmesh_cell32_process(&cells[i], raw, cos_t, sin_t);
        }

        /* [STAGE 2] Layer 1 -> 2: Compute 8x4 spatial gradients and curl rerouting vector for target node [1][2] (idx 10) */
        int idx = 10;
        int r = idx / COLS, c = idx % COLS;
        float nbr[DIR_MAX] = {
            (c < COLS - 1) ? cell_out[idx + 1]    : cell_out[idx],
            (c > 0)        ? cell_out[idx - 1]    : cell_out[idx],
            (r > 0)        ? cell_out[idx - COLS] : cell_out[idx],
            (r < ROWS - 1) ? cell_out[idx + COLS] : cell_out[idx]
        };
        MeshVector64 vec = fluxmesh_core64_process(&mesh[idx], nbr);

        /* [STAGE 3] Bridge: Serialize packet and compute O(1) J1850 CRC8 checksum */
        InboundSpinalPacket pkt = {0};
        pkt.sync = SPIN_SYNC_HEADER;
        pkt.node_id = (uint16_t)idx;
        pkt.sequence = tick;
        pkt.p00 = (float)mesh[idx].p00;

        if (cells[idx].is_isolated || cell_out[idx] == -99.0f) {
            pkt.status = 0xFF;
            pkt.dx = -99.0f;
            pkt.dy = -99.0f;
        } else {
            pkt.status = 0x00;
            pkt.dx = (float)vec.dx;
            pkt.dy = (float)vec.dy;
        }

        uint8_t crc = 0x00;
        const uint8_t* raw_bytes = (const uint8_t*)&pkt;
        for (size_t b = 0; b < sizeof(InboundSpinalPacket) - 1; b++) {
            crc = cortical_crc8_table[crc ^ raw_bytes[b]];
        }
        pkt.crc8 = crc;

        /* [STAGE 4] Layer 2: Ingest packet into cortical resonance field and verify fail-safe isolation */
        if (fluxmesh_cortical_ingest_packet(&cortex, &pkt)) {
            ok_packets++;
            if (cortex.is_spinal_dead) cortical_locks++;
        }

        if (tick == 15 || tick == 45) {
            printf("[Tick %02u] SpinalStatus=0x%02X | Vec=(%+.4f, %+.4f) | CortexDead=%s | Energy=%.6f\n",
                   tick, pkt.status, pkt.dx, pkt.dy,
                   cortex.is_spinal_dead ? "TRUE" : "FALSE", cortex.resonance_energy);
        }
    }

    printf("--------------------------------------------------------------------------\n");
    printf("Summary: E2E Verified Packets = %u/60 | Cortical Fail-Safe Locks = %u\n",
           ok_packets, cortical_locks);
    printf("==========================================================================\n");
    return 0;
}

/* ============================================================================
 * Build & Execution (Google Colab):
 *   !gcc -O3 -Wall fluxmesh_e2e_pipeline_demo.c -lm -o fluxmesh_e2e_pipeline_demo && ./fluxmesh_e2e_pipeline_demo
 * ============================================================================ */
