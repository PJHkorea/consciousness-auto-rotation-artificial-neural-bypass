/**
 * @file fluxmesh_spinal_direct_bridge_verify.c
 * @brief Entry point runner for Layer-1 Spinal-Direct Bridge Kernel verification.
 * @license GNU GPLv3
 */

#include <stdio.h>
#include "fluxmesh_spinal_direct_bridge_test.h"

int main(void) {
    BridgeTestTelemetry telemetry;

    /* 1,000스텝 1kHz 스트림 주입 (500사이클 EMP 및 501~515사이클 NaN 격리 검증) */
    fluxmesh_spinal_bridge_run_stress_test(&telemetry, 1000);

    /* 최종 규격 합격 성적표 출력 */
    fluxmesh_spinal_bridge_print_report(&telemetry);

    return 0;
}

/* ============================================================================
 * [Colab Quick-Test Execution Guide]
 * Google Colab에서 이 파일을 바로 테스트하려면 아래 블록을 코드 셀에 붙여넣으세요.
 *
%%bash
cat << 'EOF' > run_bridge_verify.c
#include <stdio.h>
#include "fluxmesh_spinal_direct_bridge_test.h"

int main(void) {
    BridgeTestTelemetry telemetry;
    fluxmesh_spinal_bridge_run_stress_test(&telemetry, 1000);
    fluxmesh_spinal_bridge_print_report(&telemetry);
    return 0;
}
EOF

gcc -O3 -Wall run_bridge_verify.c -lm -o run_bridge_verify && ./run_bridge_verify

 * ============================================================================ */
