/* %%writefile fluxmesh_hybrid_core_verify.c */
/**
 * @file fluxmesh_hybrid_core_verify.c
 * @brief Standalone unit verification runner for the 32/64-bit hybrid core.
 * @license GNU GPLv3
 */

#include <stdio.h>
#include <math.h>
#include "fluxmesh_hybrid_test_core.h"

int main(void) {
    CellNode32 cell;
    fluxmesh_cell32_init(&cell);

    MeshNode64 node = {0.0, 1.0, false};

    printf("=== 1. Nominal Signal Filtering & Covariance Convergence ===\n");
    for (int t = 0; t < 5; t++) {
        float out = fluxmesh_cell32_process(&cell, 10.0f, 0.99f, 0.14f);
        printf("Tick %d | Filtered Out: %.4f | Cov p00: %.4f\n", t, out, cell.p00);
    }

    printf("\n=== 2. 2D Curl Rerouting on Neighbor Fault (EAST = -99.0f) ===\n");
    float neighbors[DIR_MAX] = { -99.0f, 5.0f, 8.0f, 2.0f }; /* EAST isolated, WEST=5, NORTH=8, SOUTH=2 */
    MeshVector64 vec = fluxmesh_core64_process(&node, neighbors);
    printf("Rerouted Vector -> dx: %.6f, dy: %.6f (Depth: %.4f)\n", vec.dx, vec.dy, node.depth);

    printf("\n=== 3. Over-Range Surge (2e6f) & Apoptosis Latch Verification ===\n");
    for (int t = 0; t < 12; t++) {
        float res = fluxmesh_cell32_process(&cell, 2.0e6f, 0.99f, 0.14f);
        if (t == 0 || t == 9 || t == 10) {
            printf("Hit %02d | Output: %.1f | fail_cnt: %u | isolated: %s\n",
                   t + 1, res, cell.fail_cnt, cell.is_isolated ? "TRUE" : "FALSE");
        }
    }

    return 0;
}

/* ============================================================================
 * Build & Execution (Google Colab):
 *   !gcc -O3 -Wall fluxmesh_hybrid_core_verify.c -lm -o fluxmesh_hybrid_core_verify && ./fluxmesh_hybrid_core_verify
 * ============================================================================ */
