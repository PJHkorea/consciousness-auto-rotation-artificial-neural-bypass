/* %%writefile fluxmesh_burst_noise_bench.c */
/**
 * @file fluxmesh_burst_noise_bench.c
 * @brief Comparative impulse noise immunity benchmark (Linear IIR vs. Linear KF vs. FluxMesh).
 * @warning Compile with -O2 or -O3. Do not use -ffast-math or -Ofast, which
 *          optimize away IEEE-754 NaN checks.
 * @license GNU GPLv3
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stdbool.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef struct {
    float x0, x1;
    float p00, p11;
    unsigned int fail_cnt;
    bool is_isolated;
} BenchCell32;

static inline void bench_cell_init(BenchCell32* c) {
    c->x0 = 0.0f; c->x1 = 0.0f;
    c->p00 = 1.0f; c->p11 = 1.0f;
    c->fail_cnt = 0; c->is_isolated = false;
}

/* Baseline 1: Standard linear Kalman filter with 10 Hz state rotation and Joseph form covariance */
static inline float linear_kalman_step(BenchCell32* c, float in_sig, float cos_t, float sin_t) {
    float x0_p = (cos_t * c->x0) - (sin_t * c->x1);
    float x1_p = (sin_t * c->x0) + (cos_t * c->x1);
    float k = c->p00 / (c->p00 + 1.0f);
    float ik = 1.0f - k;
    c->p00 = (ik * c->p00 * ik) + (k * k);
    c->p11 = c->p00;
    c->x0 = x0_p + k * (in_sig - x0_p);
    c->x1 = x1_p;
    return c->x0;
}

/* Target: FluxMesh 32-bit scalar core with Padé [1/2] nonlinear gain gating */
static inline float bench_cell_step(BenchCell32* c, float in_sig, float cos_t, float sin_t) {
    if (in_sig != in_sig || in_sig > 1e6f || in_sig < -1e6f) return c->x0;
    float x0_p = (cos_t * c->x0) - (sin_t * c->x1);
    float x1_p = (sin_t * c->x0) + (cos_t * c->x1);
    float k = c->p00 / (c->p00 + 1.0f);
    float ik = 1.0f - k;
    c->p00 = (ik * c->p00 * ik) + (k * k);
    c->p11 = c->p00;
    float e = (x0_p * x0_p) + (x1_p * x1_p) + (in_sig * in_sig * 0.01f);
    float gain = (6.0f * e) / (12.0f + e * e);
    c->x0 = x0_p + (k * (in_sig - x0_p)) * gain;
    c->x1 = x1_p;
    return c->x0;
}

int main(void) {
    const int TOTAL_TICKS = 10000; /* 10.0 seconds @ 1 kHz */
    const float dt = 0.001f;
    const float omega = 2.0f * (float)M_PI * 10.0f * dt;
    const float cos_t = cosf(omega);
    const float sin_t = sinf(omega);

    BenchCell32 lk_cell;
    BenchCell32 fm_cell;
    bench_cell_init(&lk_cell);
    bench_cell_init(&fm_cell);

    float iir_state = 0.0f;
    const float iir_alpha = 0.1f;

    double sig_power  = 0.0;
    double raw_err_sq = 0.0;
    double iir_err_sq = 0.0;
    double lk_err_sq  = 0.0;
    double fm_err_sq  = 0.0;

    float max_iir_spike = 0.0f;
    float max_lk_spike  = 0.0f;
    float max_fm_spike  = 0.0f;

    srand(42);
    int burst_rem = 0;
    float burst_amp = 0.0f;
    int burst_events = 0;

    for (int t = 0; t < TOTAL_TICKS; t++) {
        float clean = 10.0f * sinf(omega * (float)t);
        float white_noise = ((float)rand() / (float)RAND_MAX - 0.5f) * 1.0f;

        if (burst_rem == 0 && (rand() % 400) == 0) {
            burst_rem = 10 + (rand() % 41); /* 10-50 tick burst duration */
            burst_amp = 500.0f + (float)(rand() % 1500);
            burst_events++;
        }

        float burst = 0.0f;
        if (burst_rem > 0) {
            float sign = (t % 2 == 0) ? 1.0f : -1.0f;
            burst = sign * burst_amp;
            burst_rem--;
        }

        float corrupted = clean + white_noise + burst;

        /* 1. First-order linear IIR low-pass filter */
        iir_state = iir_state + iir_alpha * (corrupted - iir_state);

        /* 2. Standard linear Kalman filter */
        float lk_out = linear_kalman_step(&lk_cell, corrupted, cos_t, sin_t);

        /* 3. FluxMesh 32-bit nonlinear core */
        float fm_out = bench_cell_step(&fm_cell, corrupted, cos_t, sin_t);

        if (t >= 200) {
            sig_power  += (double)(clean * clean);
            raw_err_sq += (double)((corrupted - clean) * (corrupted - clean));
            iir_err_sq += (double)((iir_state - clean) * (iir_state - clean));
            lk_err_sq  += (double)((lk_out - clean) * (lk_out - clean));
            fm_err_sq  += (double)((fm_out - clean) * (fm_out - clean));

            float iir_dev = fabsf(iir_state - clean);
            float lk_dev  = fabsf(lk_out - clean);
            float fm_dev  = fabsf(fm_out - clean);
            if (iir_dev > max_iir_spike) max_iir_spike = iir_dev;
            if (lk_dev  > max_lk_spike)  max_lk_spike  = lk_dev;
            if (fm_dev  > max_fm_spike)  max_fm_spike  = fm_dev;
        }
    }

    double snr_raw = 10.0 * log10(sig_power / raw_err_sq);
    double snr_iir = 10.0 * log10(sig_power / iir_err_sq);
    double snr_lk  = 10.0 * log10(sig_power / lk_err_sq);
    double snr_fm  = 10.0 * log10(sig_power / fm_err_sq);

    printf("==========================================================================\n");
    printf("[BURST NOISE BENCHMARK] 10-50 Tick High-Intensity Impulse Immunity\n");
    printf("==========================================================================\n");
    printf(" -> Total Simulated Ticks : %d Ticks (10.0s @ 1 kHz)\n", TOTAL_TICKS);
    printf(" -> Injected Burst Events : %d bursts (Amp 500-2,000, Dur 10-50 ticks)\n", burst_events);
    printf("--------------------------------------------------------------------------\n");
    printf(" 1) Corrupted Raw Input   : SNR = %+6.2f dB\n", snr_raw);
    printf(" 2) Standard Linear IIR   : SNR = %+6.2f dB | Peak Spike = %.2f\n", snr_iir, max_iir_spike);
    printf(" 3) Standard Linear Kalman: SNR = %+6.2f dB | Peak Spike = %.2f\n", snr_lk, max_lk_spike);
    printf(" 4) FluxMesh 32-Bit Core  : SNR = %+6.2f dB | Peak Spike = %.2f\n", snr_fm, max_fm_spike);
    printf("--------------------------------------------------------------------------\n");
    printf(" => SNR Gain vs Linear IIR: %+.2f dB | Spike Suppression: %.1f%%\n",
           snr_fm - snr_iir, (1.0f - (max_fm_spike / max_iir_spike)) * 100.0f);
    printf(" => SNR Gain vs Linear KF : %+.2f dB | Spike Suppression: %.1f%%\n",
           snr_fm - snr_lk, (1.0f - (max_fm_spike / max_lk_spike)) * 100.0f);
    printf("==========================================================================\n");

    return 0;
}

/* ============================================================================
 * Build & Execution (Google Colab):
 *   !gcc -O3 -Wall fluxmesh_burst_noise_bench.c -lm -o fluxmesh_burst_noise_bench && ./fluxmesh_burst_noise_bench
 * ============================================================================ */
