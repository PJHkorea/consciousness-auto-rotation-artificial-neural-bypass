/* %%writefile fluxmesh_trat_8x4_bench.c */
/**
 * @file fluxmesh_trat_8x4_bench.c
 * @brief Integrated 8x4 (32-channel) spatial fault bypass and TRAT 3-chassis swap benchmark.
 * @warning Compile with -O2 or -O3. Do not use -ffast-math or -Ofast, which
 *          optimize away IEEE-754 NaN checks.
 * @license GNU GPLv3
 */

#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

#define ROWS 4
#define COLS 8
#define TOTAL_CH (ROWS * COLS)

typedef struct {
    float num_scale, den_offset, blast_limit;
    const char* label;
} WaveProfile;

typedef struct {
    float x0, x1, p00, p11;
    uint32_t err_streak;
    bool locked_out;
    const WaveProfile* prof;
} SensorCell32;

typedef struct {
    double depth, p00, vx, vy;
} GridRouter64;

typedef struct {
    SensorCell32 bank[3][TOTAL_CH];
    bool preheat_ok[TOTAL_CH];
    int active_id, next_id, cold_id;
    uint64_t tick;
} TripleBankGovernor;

static const WaveProfile PROF_DELTA = { 2.0f, 32.0f, 1e7f, "DELTA_SLEEP" };
static const WaveProfile PROF_ALPHA = { 6.0f, 12.0f, 1e6f, "ALPHA_SMR" };
static const WaveProfile PROF_BETA  = { 8.0f,  6.0f, 5e5f, "BETA_COGNITIVE" };

static inline void reset_cell(SensorCell32* c, const WaveProfile* p) {
    c->x0 = 0.0f; c->x1 = 0.0f; c->p00 = 1.0f; c->p11 = 1.0f;
    c->err_streak = 0; c->locked_out = false; c->prof = p;
}

static inline float step_cell32(SensorCell32* c, volatile float sig) {
    if (sig != sig || sig > c->prof->blast_limit || sig < -c->prof->blast_limit) {
        if (++c->err_streak > 10) c->locked_out = true;
        return -99.0f;
    }
    if (c->locked_out) return -99.0f;
    c->err_streak = 0;

    float e = sig * 0.01f;
    float k_scale = (c->prof->num_scale * e) / (c->prof->den_offset + e * e);
    float k0 = c->p00 * k_scale;
    float k1 = c->p11 * (1.0f - k_scale);

    c->x0 = (c->x0 * k0) + (sig * (1.0f - k0));
    c->x1 = (c->x1 * k1) - (sig * k1);
    c->p00 = (1.0f - k0) * c->p00 * (1.0f - k0) + (k0 * k0);
    c->p11 = c->p00;
    return c->x0;
}

static inline void route_grid64(GridRouter64* g, float e, float w, float n, float s) {
    double de = (e == -99.0f) ? 0.0 : (double)e;
    double dw = (w == -99.0f) ? 0.0 : (double)w;
    double dn = (n == -99.0f) ? 0.0 : (double)n;
    double ds = (s == -99.0f) ? 0.0 : (double)s;

    double gx = de - dw;
    double gy = dn - ds;
    double k = g->p00 / (g->p00 + 1.0);
    g->p00 = (1.0 - k) * g->p00 * (1.0 - k) + (k * k);

    g->depth = (gx * gx) + (gy * gy);
    double inv = 1.0 / (1.0 + g->depth);
    g->vx = gx * inv;
    g->vy = -gy * inv;
}

int main(void) {
    TripleBankGovernor gov = { .active_id = 0, .next_id = 1, .cold_id = 2, .tick = 0 };
    GridRouter64 routers[TOTAL_CH];
    float cell_out[TOTAL_CH];

    for (int b = 0; b < 3; b++)
        for (int i = 0; i < TOTAL_CH; i++)
            reset_cell(&gov.bank[b][i], &PROF_ALPHA);

    for (int i = 0; i < TOTAL_CH; i++) {
        routers[i].p00 = 1.0;
        gov.preheat_ok[i] = true;
    }

    printf("=== 8x4 (32-Channel) FluxMesh + TRAT Integrated Benchmark ===\n");

    for (int step = 1; step <= 35; step++) {
        gov.tick++;
        float inputs[TOTAL_CH];
        for (int i = 0; i < TOTAL_CH; i++) {
            int r = i / COLS;
            inputs[i] = -0.60f - (0.05f * r); /* Apply row-wise potential gradient for asymmetric Y-axis response */
        }

        /* Ticks 1-14: Inject persistent over-range fault at node [1][3] (idx 11) */
        if (step <= 14) inputs[11] = 2.5e6f;
        /* Tick 22 (pre-heat window): Inject transient relapse fault at node [2][5] (idx 21) */
        if (step == 22) inputs[21] = 2.5e6f;

        /* Layer 1: Execute 32-channel active bank filtering */
        for (int i = 0; i < TOTAL_CH; i++) {
            cell_out[i] = step_cell32(&gov.bank[gov.active_id][i], inputs[i]);
        }

        /* Layer 2: Compute 8x4 neighbor gradients and curl bypass vectors */
        for (int i = 0; i < TOTAL_CH; i++) {
            int r = i / COLS, c = i % COLS;
            float e = (c < COLS - 1) ? cell_out[i + 1] : cell_out[i];
            float w = (c > 0)        ? cell_out[i - 1] : cell_out[i];
            float n = (r > 0)        ? cell_out[i - COLS] : cell_out[i];
            float s = (r < ROWS - 1) ? cell_out[i + COLS] : cell_out[i];
            route_grid64(&routers[i], e, w, n, s);
        }

        /* Tick 16: Log fault isolation on node [1][3] (idx 11) and bypass vector on neighbor [1][2] (idx 10) */
        if (step == 16) {
            printf("\n[Tick %02d] Fault Isolation & 8x4 Mesh Bypass Snapshot:\n", step);
            printf("  -> Node [1][3] (idx 11): isolated=%s | out=%.1f\n",
                   gov.bank[gov.active_id][11].locked_out ? "TRUE" : "FALSE", cell_out[11]);
            printf("  -> Node [1][2] (idx 10) Neighbors: E=%.2f, W=%.3f, N=%.3f, S=%.3f\n",
                   cell_out[11], cell_out[9], cell_out[2], cell_out[18]);
            printf("  -> Node [1][2] (idx 10) Bypass Vec: dx=%+.6f, dy=%+.6f (depth=%.6f)\n",
                   routers[10].vx, routers[10].vy, routers[10].depth);
        }

        /* Ticks 20-29: Shadow pre-heat and anti-chattering health validation on standby (Next) bank */
        if (gov.tick >= 20 && gov.tick < 30) {
            if (gov.tick == 20) {
                for (int i = 0; i < TOTAL_CH; i++) {
                    reset_cell(&gov.bank[gov.next_id][i], &PROF_BETA);
                    gov.preheat_ok[i] = true;
                }
            }
            for (int i = 0; i < TOTAL_CH; i++) {
                float sim = step_cell32(&gov.bank[gov.next_id][i], inputs[i]);
                if (sim == -99.0f || gov.bank[gov.next_id][i].locked_out) {
                    gov.preheat_ok[i] = false;
                }
            }
        }

        /* Tick 30: Execute O(1) pointer rotation and cold-bank state reset */
        if (gov.tick >= 30) {
            for (int i = 0; i < TOTAL_CH; i++) {
                if (!gov.preheat_ok[i]) gov.bank[gov.next_id][i].locked_out = true;
            }
            int old_active = gov.active_id;
            gov.active_id = gov.next_id;
            gov.next_id   = gov.cold_id;
            gov.cold_id   = old_active;
            gov.tick      = 0;

            for (int i = 0; i < TOTAL_CH; i++) {
                reset_cell(&gov.bank[gov.cold_id][i], &PROF_DELTA);
            }
            printf("\n[Tick 30] 1-Clock Bank Swap Done! Active Bank=%d (%s)\n",
                   gov.active_id, gov.bank[gov.active_id][0].prof->label);
            printf("  -> Recovered Node [1][3] (idx 11) locked_out = %s\n",
                   gov.bank[gov.active_id][11].locked_out ? "TRUE" : "FALSE");
            printf("  -> Relapsed  Node [2][5] (idx 21) locked_out = %s\n",
                   gov.bank[gov.active_id][21].locked_out ? "TRUE" : "FALSE");
        }
    }
    return 0;
}

/* ============================================================================
 * Build & Execution (Google Colab):
 *   !gcc -O3 -Wall fluxmesh_trat_8x4_bench.c -lm -o fluxmesh_trat_8x4_bench && ./fluxmesh_trat_8x4_bench
 * ============================================================================ */
