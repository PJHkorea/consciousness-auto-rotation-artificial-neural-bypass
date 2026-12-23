%%bash

#  비대칭 Y축 편차 검증용 C 파일 생성
cat << 'EOF' > test_asymmetric.c
#include <stdio.h>
#include "fluxmesh_hybrid_test_core.h"

int main(void) {
    MeshNode64 node = { .depth = 0.0, .p00 = 1.0, .is_broken = false };
    
    // [동, 서, 북, 남] 비대칭 편차 입력 (동쪽 고장 -99.0f, 북쪽 -0.200f, 남쪽 -0.800f)
    float signals[DIR_MAX] = { -99.0f, -0.696f, -0.200f, -0.800f };
    
    MeshVector64 vec = fluxmesh_core64_process(&node, signals);
    printf("[Asymmetric Y Test] depth = %.6f | dx = %+.6f, dy = %+.6f\n", 
           node.depth, vec.dx, vec.dy);
    return 0;
}
EOF

# 3. IEEE 754 준수 표준 최적화(-O3)로 컴파일 및 실행 (-ffast-math 금지)
gcc -O3 -Wall test_asymmetric.c -o test_asymmetric
./test_asymmetric
