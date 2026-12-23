#include <stdio.h>
#include "fluxmesh_cortical_resonance_engine_test.h"

int main(void) {
    CorticalTestTelemetry telemetry;
    fluxmesh_cortical_run_stress_test(&telemetry, 1000);
    fluxmesh_cortical_print_report(&telemetry);
    return 0;
}


%%bash
python3 -c '
s = open("fluxmesh_cortical_resonance_engine_test.h").read()
s = s.replace("test_field.P_mat != 0.0 || test_field.P_mat != 0.0", "test_field.P_mat[0][0] != 0.0 || test_field.P_mat[0][1] != 0.0")
s = s.replace("double expected_det = ((double)packet.p00 * (double)packet.p00) - (field_p01_val * field_p01_val);", "double p01_v = (double)packet.dx * (double)packet.dy * 0.01;\n            double expected_det = ((double)packet.p00 * (double)packet.p00) - (p01_v * p01_v);")
s = s.replace("(test_field.P_mat * test_field.P_mat) - (test_field.P_mat * test_field.P_mat)", "(test_field.P_mat[0][0] * test_field.P_mat[1][1]) - (test_field.P_mat[0][1] * test_field.P_mat[1][0])")
open("fluxmesh_cortical_resonance_engine_test.h", "w").write(s)
'
gcc -O3 -Wall run_cortical_verify.c -lm -o run_cortical_verify && ./run_cortical_verify
