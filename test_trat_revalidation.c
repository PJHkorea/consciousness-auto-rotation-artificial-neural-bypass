%%bash
cat << 'EOF' > test_trat_revalidation.c
#include <stdio.h>
#include <stdbool.h>
#include "fluxmesh_hybrid_test_core.h"

#define GRID_SIZE 4

typedef enum {
    PHASE_ACTIVE = 0, // 근무조: 실제 2층 메쉬 제어 출력 반영
    PHASE_NEXT   = 1, // 예비조: 무부하 예열 및 건전성 재검증 (Shadow Mode)
    PHASE_COLD   = 2  // 세척조: 상태 초기화 및 대기
} TratPhase;

typedef struct {
    CellNode32 cells[GRID_SIZE];
    bool revalidation_passed[GRID_SIZE]; // 예열 심사 통과 여부
    TratPhase phase;
} TratChassis;

/* [STEP 1] Cold 세척조: 모든 셀 초기화 및 심사 플래그 리셋 */
void trat_cold_wash(TratChassis* chassis) {
    chassis->phase = PHASE_COLD;
    for (int i = 0; i < GRID_SIZE; i++) {
        fluxmesh_cell32_init(&chassis->cells[i]);
        chassis->revalidation_passed[i] = true; // 초기 합격 가정 후 예열 중 감점 방식
    }
}

/* [STEP 2] Next 예비조: 실제 출력은 차단하고 신호 안정성만 틱 단위로 검증 */
void trat_next_prewarmup_tick(TratChassis* chassis, const float raw_signals[GRID_SIZE], float cos_t, float sin_t) {
    for (int i = 0; i < GRID_SIZE; i++) {
        float out = fluxmesh_cell32_process(&chassis->cells[i], raw_signals[i], cos_t, sin_t);
        
        // 예열 구간 중 단 한 번이라도 이상 신호(-99.0f) 또는 격리가 발생하면 영구 탈락 처리
        if (out == -99.0f || chassis->cells[i].is_isolated) {
            chassis->revalidation_passed[i] = false;
            chassis->cells[i].is_isolated = true; // 다음 Active 승격 시 즉시 우회되도록 래치 잠금
        }
    }
}

/* [STEP 3] 30분 만기 1클럭 스왑 직전 최종 승격 게이트 */
void trat_promote_to_active(TratChassis* chassis) {
    chassis->phase = PHASE_ACTIVE;
    for (int i = 0; i < GRID_SIZE; i++) {
        if (!chassis->revalidation_passed[i]) {
            chassis->cells[i].is_isolated = true; // 불합격 채널은 첫 틱부터 -99.0f 격리 보장
        }
    }
}

int main(void) {
    TratChassis chassis;
    
    // 시나리오 설정:
    // 채널 0: 정상 유지
    // 채널 1: 과거 고장났으나 전극 재안정화되어 완전히 정상 복구된 채널
    // 채널 2: 과거 고장났고, 세척 후 예열 구간에서 다시 간헐적 폭주(1e7f)가 재발한 불량 채널
    // 채널 3: 정상 유지
    
    // 1. Cold 세척 실행
    trat_cold_wash(&chassis);
    printf("[1. COLD 세척 완료] 모든 채널 초기화 (is_isolated = false)\n");

    // 2. Next 예비조 예열 진입 (100틱 동안 무부하 감시 시뮬레이션)
    chassis.phase = PHASE_NEXT;
    for (int tick = 0; tick < 100; tick++) {
        float fault_ch2 = (tick == 50) ? 1e7f : -0.696f; // 50틱째 채널 2에서 고전압 스파이크 재발
        float signals[GRID_SIZE] = { -0.696f, -0.696f, fault_ch2, -0.696f };
        trat_next_prewarmup_tick(&chassis, signals, 0.99f, 0.14f);
    }
    printf("[2. NEXT 예열 완료] 채널1 심사=%s | 채널2 심사=%s\n",
           chassis.revalidation_passed[1] ? "PASS(복구승인)" : "FAIL",
           chassis.revalidation_passed[2] ? "PASS" : "FAIL(재격리)");

    // 3. Active 승격 및 첫 제어 틱 출력 확인
    trat_promote_to_active(&chassis);
    float active_signals[GRID_SIZE] = { -0.696f, -0.696f, -0.696f, -0.696f }; // 스왑 직후 모두 정상 신호가 들어와도
    
    printf("[3. ACTIVE 승격 첫 틱 출력]\n");
    for (int i = 0; i < GRID_SIZE; i++) {
        float final_out = fluxmesh_cell32_process(&chassis.cells[i], active_signals[i], 0.99f, 0.14f);
        printf("  -> 채널 [%d]: 출력 = %+.6f (is_isolated = %s)\n",
               i, final_out, chassis.cells[i].is_isolated ? "TRUE" : "FALSE");
    }

    return 0;
}
EOF

gcc -O3 -Wall test_trat_revalidation.c -o test_trat_revalidation
./test_trat_revalidation
