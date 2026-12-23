%%bash
# 1. 기존 코어 헤더 3종 다운로드 (각 파일의 순수 C 본문 확보)
wget -q -O fluxmesh_hybrid_test_core.h "https://githubusercontent.com"
wget -q -O fluxmesh_cortical_resonance_engine.h "https://githubusercontent.com"

# 2. 전 계층 종단간(End-to-End) 통합 데모 소스 생성
cat << 'EOF' > fluxmesh_e2e_pipeline_demo.c
#include <stdio.h>
#include <math.h>
#include "fluxmesh_hybrid_test_core.h"
#include "fluxmesh_cortical_resonance_engine.h"

#define ROWS 4
#define COLS 8
#define TOTAL_CH (ROWS * COLS)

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

    printf("==========================================================================\n");
    printf("[E2E PIPELINE] Layer 1 (8x4 Grid) -> Bridge (CRC8) -> Layer 2 (Cortex)\n");
    printf("==========================================================================\n");

    uint32_t ok_packets = 0, cortical_locks = 0;

    for (uint32_t tick = 1; tick <= 60; tick++) {
        float cos_t = cosf(0.0628318f * (float)tick);
        float sin_t = sinf(0.0628318f * (float)tick);
        float cell_out[TOTAL_CH];

        /* [STAGE 1] Layer 1: 32채널 말초 필터링 & 결함 주입 */
        for (int i = 0; i < TOTAL_CH; i++) {
            float raw = -0.60f - 0.05f * (float)(i / COLS);
            /* 1~15틱: 인접 노드 [1][3](idx 11) 단선 폭주 -> 주변 노드 우회 유도 */
            if (tick <= 15 && i == 11) raw = 2.0e6f;
            /* 40~45틱: 타겟 노드 [1][2](idx 10) 자체까지 동시 피폭 -> 척수 사멸 송신 */
            if (tick >= 40 && tick <= 45 && i == 10) raw = 2.0e6f;

            cell_out[i] = fluxmesh_cell32_process(&cells[i], raw, cos_t, sin_t);
        }

        /* [STAGE 2] Layer 1 -> 2: 타겟 노드 [1][2](idx 10)의 8x4 이웃 구배 및 우회 벡터 산출 */
        int idx = 10; // [1][2]
        int r = idx / COLS, c = idx % COLS;
        float nbr[DIR_MAX] = {
            (c < COLS - 1) ? cell_out[idx + 1]    : cell_out[idx], // East ([1][3])
            (c > 0)        ? cell_out[idx - 1]    : cell_out[idx], // West ([1][1])
            (r > 0)        ? cell_out[idx - COLS] : cell_out[idx], // North ([0][2])
            (r < ROWS - 1) ? cell_out[idx + COLS] : cell_out[idx]  // South ([2][2])
        };
        MeshVector64 vec = fluxmesh_core64_process(&mesh[idx], nbr);

        /* [STAGE 3] Bridge: 24바이트 패킷 조립 및 O(1) J1850 CRC8 날인 */
        InboundSpinalPacket pkt = {0};
        pkt.sync = SPIN_SYNC_HEADER;
        pkt.node_id = (uint16_t)idx;
        pkt.sequence = tick;
        pkt.p00 = (float)mesh[idx].p00;

        if (cells[idx].is_isolated || cell_out[idx] == -99.0f) {
            pkt.status = 0xFF;
            pkt.dx = -99.0f;
            pkt.dy = -99.0f;
        } else {
            pkt.status = 0x00;
            pkt.dx = (float)vec.dx;
            pkt.dy = (float)vec.dy;
        }

        uint8_t crc = 0x00;
        const uint8_t* raw_bytes = (const uint8_t*)&pkt;
        for (size_t b = 0; b < sizeof(InboundSpinalPacket) - 1; b++) {
            crc = cortical_crc8_table[crc ^ raw_bytes[b]];
        }
        pkt.crc8 = crc;

        /* [STAGE 4] Layer 2: 대뇌 공명장 수신 및 자율 격리 검증 */
        if (fluxmesh_cortical_ingest_packet(&cortex, &pkt)) {
            ok_packets++;
            if (cortex.is_spinal_dead) cortical_locks++;
        }

        if (tick == 15 || tick == 45) {
            printf("[Tick %02u] SpinalStatus=0x%02X | Vec=(%+.4f, %+.4f) | CortexDead=%s | Energy=%.6f\n",
                   tick, pkt.status, pkt.dx, pkt.dy,
                   cortex.is_spinal_dead ? "TRUE" : "FALSE", cortex.resonance_energy);
        }
    }

    printf("--------------------------------------------------------------------------\n");
    printf("Summary: E2E Verified Packets = %u/60 | Cortical Fail-Safe Locks = %u\n",
           ok_packets, cortical_locks);
    printf("==========================================================================\n");
    return 0;
}
EOF

# 3. 빌드 및 실행 (-ffast-math 금지)
gcc -O3 -Wall fluxmesh_e2e_pipeline_demo.c -lm -o fluxmesh_e2e_pipeline_demo
./fluxmesh_e2e_pipeline_demo
