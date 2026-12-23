/* %%writefile main.c */


#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "fluxmesh_constant_slot_test.h"
#include "fluxmesh_hybrid_test_core.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define GRID_ROWS 4
#define GRID_COLS 4

const char* get_phase_name(TRAT_Chassis_Phase phase) {
    switch (phase) {
        case TRAT_PHASE_ACTIVE: return "ACTIVE (근무조)";
        case TRAT_PHASE_NEXT:   return "NEXT   (예비조)";
        case TRAT_PHASE_COLD:   return "COLD   (세척조)";
        default:                return "UNKNOWN";
    }
}

int main(void) {
    printf("=================================================================\n");
    printf("   FluxMesh 분산 그리드 & TRAT 스케줄러 통합 검증 시뮬레이터\n");
    printf("=================================================================\n\n");

    printf("[STEP 1 & 2] 4x4 분산 그리드 신호 필터링 및 고장 노드(-99.0f) 우회 검증\n");
    printf("-----------------------------------------------------------------\n");

    CellNode32 grid_cells[GRID_ROWS][GRID_COLS];
    MeshNode64 grid_meshes[GRID_ROWS][GRID_COLS];
    float cell_outputs[GRID_ROWS][GRID_COLS];

    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            fluxmesh_cell32_init(&grid_cells[r][c]);
            grid_meshes[r][c].depth = 0.0;
            grid_meshes[r][c].p00 = 1.0;
            grid_meshes[r][c].is_broken = false;
            cell_outputs[r][c] = 0.0f;
        }
    }

    float dt = 0.001f;
    float omega = 2.0f * (float)M_PI * 10.0f * dt;
    float cos_t = cosf(omega);
    float sin_t = sinf(omega);

    for (int tick = 0; tick < 50; tick++) {
        float t = tick * dt;
        float clean_10hz = 10.0f * sinf(2.0f * (float)M_PI * 10.0f * t);
        float noise_60hz = 3.0f * sinf(2.0f * (float)M_PI * 60.0f * t);

        for (int r = 0; r < GRID_ROWS; r++) {
            for (int c = 0; c < GRID_COLS; c++) {
                float raw_input = clean_10hz + noise_60hz;
                if (r == 1 && c == 2) raw_input = 2.0e6f;
                cell_outputs[r][c] = fluxmesh_cell32_process(&grid_cells[r][c], raw_input, cos_t, sin_t);
            }
        }
    }

    printf("1) [1][2] 고장 노드 상태: is_isolated = %s, 출력값 = %.1f\n",
           grid_cells[1][2].is_isolated ? "TRUE" : "FALSE", cell_outputs[1][2]);

    int target_r = 1, target_c = 1;
    float neighbors[DIR_MAX];
    neighbors[DIR_EAST]  = (target_c + 1 < GRID_COLS) ? cell_outputs[target_r][target_c + 1] : -99.0f;
    neighbors[DIR_WEST]  = (target_c - 1 >= 0)        ? cell_outputs[target_r][target_c - 1] : -99.0f;
    neighbors[DIR_NORTH] = (target_r - 1 >= 0)        ? cell_outputs[target_r - 1][target_c] : -99.0f;
    neighbors[DIR_SOUTH] = (target_r + 1 < GRID_ROWS) ? cell_outputs[target_r + 1][target_c] : -99.0f;

    MeshVector64 vec = fluxmesh_core64_process(&grid_meshes[target_r][target_c], neighbors);

    printf("2) [1][1] 인접 노드 수신 -> 동(고장): %.1f, 서: %.3f, 북: %.3f, 남: %.3f\n",
           neighbors[DIR_EAST], neighbors[DIR_WEST], neighbors[DIR_NORTH], neighbors[DIR_SOUTH]);
    printf("3) [1][1] 메쉬 우회 벡터 -> dx = %+.6f, dy = %+.6f\n\n", vec.dx, vec.dy);

    printf("[STEP 3] TRAT 3중 섀시 30분(1,800,000틱) 무중단 위상 순환 검증\n");
    printf("-----------------------------------------------------------------\n");

    FluxMesh_Master_System sys;
    fluxmesh_system_topology_init(&sys);

    printf("초기 기동 (0분): Chassis A=[%s], B=[%s], C=[%s] | 현재 슬롯=%s\n",
           get_phase_name(sys.chassis_A.current_phase),
           get_phase_name(sys.chassis_B.current_phase),
           get_phase_name(sys.chassis_C.current_phase),
           sys.active_chassis_ptr->nodes[0].current_slot->slot_name);

    float dummy_32ch_input[FLUXMESH_GRID_SIZE];
    for (int i = 0; i < FLUXMESH_GRID_SIZE; i++) dummy_32ch_input[i] = 5.0f;

    for (unsigned long long tick = 1; tick <= 1800000; tick++) {
        if (tick == 900000) {
            sys.global_target_slot = &Slot_Beta_Cognitive;
            printf("\n[15분 경과] 외부 모드 변경 요청 -> %s\n", sys.global_target_slot->slot_name);
            printf("   -> 근무조(Active) 격리 상태 확인: %s (오염 없음)\n",
                   sys.active_chassis_ptr->nodes[0].current_slot->slot_name);
        }
        if (tick == 1200001) {
            printf("[20분 경과] 예비조(Next) 사전 예열 돌입 -> 예비조 슬롯: %s\n",
                   sys.next_chassis_ptr->nodes[0].current_slot->slot_name);
        }

        fluxmesh_master_stream_step(&sys, dummy_32ch_input);

        if (tick == 1800000) {
            printf("\n[30분 만기] 1클럭 포인터 삼각 스왑 완료!\n");
            printf("   -> 교대 후 위상: Chassis A=[%s], B=[%s], C=[%s]\n",
                   get_phase_name(sys.chassis_A.current_phase),
                   get_phase_name(sys.chassis_B.current_phase),
                   get_phase_name(sys.chassis_C.current_phase));
            printf("   -> 신임 근무조(Active) 적용 슬롯: %s\n",
                   sys.active_chassis_ptr->nodes[0].current_slot->slot_name);
            printf("   -> 퇴역 세척조(Cold) 초기화 확인: x0=%.1f, p00=%.1f, 슬롯=%s\n",
                   sys.cold_chassis_ptr->nodes[0].x0,
                   sys.cold_chassis_ptr->nodes[0].p00,
                   sys.cold_chassis_ptr->nodes[0].current_slot->slot_name);
        }
    }
    return 0;
}


/* !gcc -O2 -Wall main.c -o fluxmesh_sim -lm && ./fluxmesh_sim */
