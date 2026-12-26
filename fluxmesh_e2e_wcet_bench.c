/* %%writefile fluxmesh_e2e_wcet_bench.c */
/**
 * @file fluxmesh_e2e_wcet_bench.c
 * @brief 1,000,000-tick end-to-end latency and worst-case execution time (WCET) profiler.
 * @warning Compile with -O2 or -O3. Do not use -ffast-math or -Ofast, which
 *          optimize away IEEE-754 NaN checks.
 * @license GNU GPLv3
 */

#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <time.h>
#include <math.h>
#include "fluxmesh_hybrid_test_core.h"
#include "fluxmesh_cortical_resonance_engine.h"

#define ROWS 4
#define COLS 8
#define TOTAL_CH (ROWS * COLS)
#define BENCH_TICKS 1000000ULL

static inline uint64_t now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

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

    /* Cache and branch predictor warmup (10,000 ticks) */
    for (uint32_t w = 0; w < 10000; w++) {
        fluxmesh_cell32_process(&cells[0], -0.65f, 0.99f, 0.14f);
    }

    uint64_t total_ns = 0;
    uint64_t min_ns = UINT64_MAX;
    uint64_t max_wcet_ns = 0;
    volatile double sink = 0.0; /* Volatile sink to prevent dead code elimination (DCE) */

    uint64_t bench_start = now_ns();

    for (uint64_t tick = 1; tick <= BENCH_TICKS; tick++) {
        uint64_t t0 = now_ns();

        float cos_t = 0.9980267f;
        float sin_t = 0.0627905f;
        float cell_out[TOTAL_CH];

        /* [STAGE 1] Layer 1: 32-channel peripheral filtering with periodic fault injection */
        for (int i = 0; i < TOTAL_CH; i++) {
            float raw = -0.60f - 0.05f * (float)(i / COLS);
            if ((tick % 50000ULL) < 15ULL && i == 11) raw = 2.0e6f;
            cell_out[i] = fluxmesh_cell32_process(&cells[i], raw, cos_t, sin_t);
        }

        /* [STAGE 2] Layer 1 -> 2: Full 32-node (8x4) 2D mesh curl routing pass */
        for (int idx = 0; idx < TOTAL_CH; idx++) {
            int r = idx / COLS, c = idx % COLS;
            float nbr[DIR_MAX] = {
                (c < COLS - 1) ? cell_out[idx + 1]    : cell_out[idx],
                (c > 0)        ? cell_out[idx - 1]    : cell_out[idx],
                (r > 0)        ? cell_out[idx - COLS] : cell_out[idx],
                (r < ROWS - 1) ? cell_out[idx + COLS] : cell_out[idx]
            };
            MeshVector64 vec = fluxmesh_core64_process(&mesh[idx], nbr);
            if (idx == 10) {
                /* [STAGE 3] Bridge: Serialize 25-byte frame and compute O(1) CRC8 checksum */
                InboundSpinalPacket pkt = {0};
                pkt.sync = SPIN_SYNC_HEADER;
                pkt.node_id = (uint16_t)idx;
                pkt.sequence = (uint32_t)tick;
                pkt.p00 = (float)mesh[idx].p00;
                pkt.status = (cells[idx].is_isolated) ? 0xFF : 0x00;
                pkt.dx = (cells[idx].is_isolated) ? -99.0f : (float)vec.dx;
                pkt.dy = (cells[idx].is_isolated) ? -99.0f : (float)vec.dy;

                uint8_t crc = 0x00;
                const uint8_t* raw_bytes = (const uint8_t*)&pkt;
                for (size_t b = 0; b < sizeof(InboundSpinalPacket) - 1; b++) {
                    crc = cortical_crc8_table[crc ^ raw_bytes[b]];
                }
                pkt.crc8 = crc;

                /* [STAGE 4] Layer 2: Ingest packet into cortical resonance engine */
                fluxmesh_cortical_ingest_packet(&cortex, &pkt);
                sink += cortex.resonance_energy;
            }
        }

        uint64_t dt = now_ns() - t0;
        total_ns += dt;
        if (dt < min_ns) min_ns = dt;
        if (dt > max_wcet_ns) max_wcet_ns = dt;
    }

    uint64_t bench_elapsed = now_ns() - bench_start;
    double avg_ns = (double)total_ns / (double)BENCH_TICKS;
    double cpu_load_pct = (avg_ns / 1000000.0) * 100.0; /* Percentage of 1 kHz (1,000,000 ns) budget */

    printf("==========================================================================\n");
    printf("[WCET BENCHMARK] 1,000,000 Ticks Full-Stack E2E Latency Report\n");
    printf("==========================================================================\n");
    printf(" -> Total Simulated Ticks : %llu Ticks (16.67 mins @ 1 kHz)\n", BENCH_TICKS);
    printf(" -> Total Wall-Clock Time : %.3f ms\n", (double)bench_elapsed / 1e6);
    printf(" -> Avg Tick Latency      : %.2f ns / tick\n", avg_ns);
    printf(" -> Min Tick Latency      : %" PRIu64 " ns / tick\n", min_ns);
    printf(" -> Worst-Case (WCET)     : %" PRIu64 " ns / tick (incl. OS jitter)\n", max_wcet_ns);
    printf(" -> 1 kHz Budget Usage    : %.4f %% (Budget: 1,000,000 ns)\n", cpu_load_pct);
    printf(" -> Anti-DCE Checksum Sink: %.6f\n", sink);
    printf("==========================================================================\n");
    return 0;
}

/* ============================================================================
 * Build & Execution (Google Colab):
 *   !gcc -O3 -Wall fluxmesh_e2e_wcet_bench.c -lm -o fluxmesh_e2e_wcet_bench && ./fluxmesh_e2e_wcet_bench
 * ============================================================================ */
