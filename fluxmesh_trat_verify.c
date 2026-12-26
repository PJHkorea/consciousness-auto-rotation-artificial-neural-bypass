/* %%writefile fluxmesh_trat_verify.c */
/**
 * @file fluxmesh_trat_verify.c
 * @brief Standalone verification runner for the TRAT 3-chassis rolling scheduler.
 * @license GNU GPLv3
 */

#include <stdio.h>
#include "fluxmesh_constant_slot_test.h"

int main(void) {
    FluxMesh_Master_System sys;
    fluxmesh_system_topology_init(&sys);

    float dummy_inputs[FLUXMESH_GRID_SIZE];
    for (int i = 0; i < FLUXMESH_GRID_SIZE; i++) {
        dummy_inputs[i] = 1.5f + (float)i * 0.05f;
    }

    printf("==========================================================================\n");
    printf("[TRAT SCHEDULER VERIFY] 30-Minute (1,800,000 Ticks @ 1 kHz) Cycle Test\n");
    printf("==========================================================================\n");
    printf("[Tick 0000000] Active=%s | Next=%s | Cold=%s\n",
           sys.active_chassis_ptr->nodes[0].current_slot->slot_name,
           sys.next_chassis_ptr->nodes[0].current_slot->slot_name,
           sys.cold_chassis_ptr->nodes[0].current_slot->slot_name);

    for (unsigned long long tick = 1; tick <= 1800000ULL; tick++) {
        /* Request mode switch to BETA_COGNITIVE mid-cycle (at 1,000,000 ticks) */
        if (tick == 1000000ULL) {
            sys.global_target_slot = &Slot_Beta_Cognitive;
        }

        fluxmesh_master_stream_step(&sys, dummy_inputs);

        if (tick == 1000000ULL) {
            printf("[Tick 1000000] Target updated -> Active Slot=%s (Isolated), Next x0=%.4f\n",
                   sys.active_chassis_ptr->nodes[0].current_slot->slot_name,
                   sys.next_chassis_ptr->nodes[0].x0);
        } else if (tick == 1500000ULL) {
            printf("[Tick 1500000] Pre-heat zone  -> Active Slot=%s, Next Slot=%s (Next x0=%.4f)\n",
                   sys.active_chassis_ptr->nodes[0].current_slot->slot_name,
                   sys.next_chassis_ptr->nodes[0].current_slot->slot_name,
                   sys.next_chassis_ptr->nodes[0].x0);
        } else if (tick == 1800000ULL) {
            printf("[Tick 1800000] 1-Clock Swap   -> Active Slot=%s (Active x0=%.4f) | Cold Wash x0=%.4f, p00=%.4f\n",
                   sys.active_chassis_ptr->nodes[0].current_slot->slot_name,
                   sys.active_chassis_ptr->nodes[0].x0,
                   sys.cold_chassis_ptr->nodes[0].x0,
                   sys.cold_chassis_ptr->nodes[0].p00);
        }
    }

    int passed = (sys.active_chassis_ptr == &sys.chassis_B) &&
                 (sys.active_chassis_ptr->nodes[0].current_slot == &Slot_Beta_Cognitive) &&
                 (sys.cold_chassis_ptr->nodes[0].x0 == 0.0f) &&
                 (sys.cold_chassis_ptr->nodes[0].p00 == 1.0f);

    printf("--------------------------------------------------------------------------\n");
    printf("[RESULT] STATUS: %s\n", passed ? "PASSED" : "FAILED");
    printf("==========================================================================\n");
    return passed ? 0 : 1;
}

/* ============================================================================
 * Build & Execution (Google Colab):
 *   !gcc -O3 -Wall fluxmesh_trat_verify.c -lm -o fluxmesh_trat_verify && ./fluxmesh_trat_verify
 * ============================================================================ */
