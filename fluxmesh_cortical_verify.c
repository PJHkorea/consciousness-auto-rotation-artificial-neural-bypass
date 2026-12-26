/* %%writefile fluxmesh_cortical_verify.c */
/**
 * @file fluxmesh_cortical_verify.c
 * @brief Entry point runner for Layer 2 cortical resonance engine verification.
 * @license GNU GPLv3
 */

#include <stdio.h>
#include "fluxmesh_cortical_resonance_engine_test.h"

int main(void) {
    CorticalTestTelemetry telemetry;

    /* Run 1,000-step 1 kHz stream injection with simulated spinal faults (cycles 300-320) */
    fluxmesh_cortical_run_stress_test(&telemetry, 1000);

    /* Print verification telemetry report */
    fluxmesh_cortical_print_report(&telemetry);

    return 0;
}

/* ============================================================================
 * Build & Execution:
 *   gcc -O3 -Wall fluxmesh_cortical_verify.c -lm -o fluxmesh_cortical_verify
 *   ./fluxmesh_cortical_verify
 * ============================================================================ */
