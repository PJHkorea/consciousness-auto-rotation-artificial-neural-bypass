  %%writefile fluxmesh_spinal_direct_bridge_verify.c
  /**
  * @file fluxmesh_spinal_direct_bridge_verify.c
  * @brief Entry point runner for Layer 1 spino-cortical direct bridge verification.
  * @license GNU GPLv3
  */

  #include <stdio.h>
  #include "fluxmesh_spinal_direct_bridge_test.h"

  int main(void) {
      BridgeTestTelemetry telemetry;

      /* Run 1,000-step 1 kHz stream injection (surge at cycle 500, NaN at cycles 501-515) */
      fluxmesh_spinal_bridge_run_stress_test(&telemetry, 1000);

      /* Print verification telemetry report */
      fluxmesh_spinal_bridge_print_report(&telemetry);

      return 0;
  }

  /* ============================================================================
  * Build & Execution:
  *  !gcc -O3 -Wall fluxmesh_spinal_direct_bridge_verify.c -lm -o fluxmesh_spinal_direct_bridge_verify && ./fluxmesh_spinal_direct_bridge_verify
  * ============================================================================ */
