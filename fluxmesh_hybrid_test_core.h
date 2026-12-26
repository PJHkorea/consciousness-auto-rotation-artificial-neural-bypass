/* %%writefile fluxmesh_hybrid_test_core.h */
/**
 * @file fluxmesh_hybrid_test_core.h
 * @brief Matrix-free 32/64-bit hybrid scalar engine for 2D fault-tolerant routing.
 * @note Integrates 32-bit peripheral filtering with 64-bit spatial grid curl routing
 *       for native 64-bit FPU architectures (x86_64, ARM64).
 * @warning Compile with -O2 or -O3. Do not use -ffast-math or -Ofast, which
 *          optimize away IEEE-754 NaN checks and volatile boundaries.
 * @license GNU GPLv3
 */

#ifndef FLUXMESH_HYBRID_TEST_CORE_H
#define FLUXMESH_HYBRID_TEST_CORE_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @enum MeshDirection
 * @brief Neighbor topology indices for 2D grid coupling.
 */
typedef enum {
    DIR_EAST  = 0,
    DIR_WEST  = 1,
    DIR_NORTH = 2,
    DIR_SOUTH = 3,
    DIR_MAX   = 4
} MeshDirection;

/* ========================================================================== */
/* [LAYER 1] 32-BIT SCALAR CELL CORE                                          */
/* ========================================================================== */

/**
 * @struct CellNode32
 * @brief Single-precision register-mapped scalar filter state.
 */
typedef struct {
    float x0;           /**< State 0: Local charge estimate */
    float x1;           /**< State 1: Charge rate of change */
    float p00;          /**< Error covariance p00 (Joseph form) */
    float p11;          /**< Error covariance p11 (symmetric copy) */
    uint32_t fail_cnt;  /**< Consecutive over-range fault counter */
    bool is_isolated;   /**< Permanent fault isolation flag */
} CellNode32;

/**
 * @brief Initializes a 32-bit peripheral cell node.
 * @param self Pointer to the cell node instance.
 */
static inline void fluxmesh_cell32_init(CellNode32* const self) {
    self->x0 = 0.0f;
    self->x1 = 0.0f;
    self->p00 = 1.0f;
    self->p11 = 1.0f;
    self->fail_cnt = 0;
    self->is_isolated = false;
}

/**
 * @brief Filters peripheral sensor data via 2D state-space rotation and Padé gating.
 * @param self Pointer to the cell node instance.
 * @param raw_signal Volatile raw ADC/sensor input.
 * @param cos_t Precomputed cosine of the sampling phase step.
 * @param sin_t Precomputed sine of the sampling phase step.
 * @return Filtered scalar output, or -99.0f if fault-isolated.
 */
static inline float fluxmesh_cell32_process(CellNode32* const self, volatile float raw_signal, float cos_t, float sin_t) {
    /* Isolate on out-of-bounds voltage spike or IEEE-754 NaN */
    if (raw_signal != raw_signal || raw_signal > 1e6f || raw_signal < -1e6f) {
        self->fail_cnt++;
        if (self->fail_cnt > 10) {
            self->is_isolated = true;
        }
        return -99.0f;
    }

    if (self->is_isolated) return -99.0f;
    self->fail_cnt = 0;

    /* Branchless 2D planar state rotation for narrowband noise attenuation */
    float x0_pred = (cos_t * self->x0) - (sin_t * self->x1);
    float x1_pred = (sin_t * self->x0) + (cos_t * self->x1);

    /* Scalar Joseph form covariance update (decoupled p01 cross-term) */
    float K_gain = self->p00 / (self->p00 + 1.0f);
    float ImKH = 1.0f - K_gain;
    self->p00 = (ImKH * self->p00 * ImKH) + (K_gain * 1.0f * K_gain);
    self->p11 = self->p00;

    /* Padé [1/2] rational approximant replacing transcendental exp() */
    float scaled_energy = (raw_signal * raw_signal) * 0.01f;
    float num = 6.0f * scaled_energy;
    float den = 12.0f + (scaled_energy * scaled_energy);
    float linear_scale = num / den;

    /* Deterministic state update */
    self->x0 = x0_pred + (K_gain * (raw_signal - x0_pred)) * linear_scale;
    self->x1 = x1_pred;

    return self->x0;
}

/* ========================================================================== */
/* [LAYER 2] 64-BIT MESH GRID CORE                                            */
/* ========================================================================== */

/**
 * @struct MeshVector64
 * @brief Output displacement vector for 2D grid routing.
 */
typedef struct {
    double dx; /**< X-axis rerouted flow component */
    double dy; /**< Y-axis rerouted flow component */
} MeshVector64;

/**
 * @struct MeshNode64
 * @brief Double-precision 2D grid topology node state.
 */
typedef struct {
    double depth;   /**< Squared spatial gradient magnitude */
    double p00;     /**< Double-precision Joseph form covariance */
    bool is_broken; /**< Node fault status flag */
} MeshNode64;

/**
 * @brief Computes 2D curl-rerouted flow vectors using finite neighbor differences.
 * @param self Pointer to the 64-bit mesh node.
 * @param neighbor_signals Array of filtered outputs from adjacent nodes.
 * @return 2D displacement vector deflected around isolated neighbors (-99.0f).
 */
static inline MeshVector64 fluxmesh_core64_process(MeshNode64* const self, const float neighbor_signals[DIR_MAX]) {
    MeshVector64 output_vector = {0.0, 0.0};

    /* Mask isolated neighbors (-99.0f) to 0.0 without branching */
    double east  = (neighbor_signals[DIR_EAST]  == -99.0f) ? 0.0 : (double)neighbor_signals[DIR_EAST];
    double west  = (neighbor_signals[DIR_WEST]  == -99.0f) ? 0.0 : (double)neighbor_signals[DIR_WEST];
    double north = (neighbor_signals[DIR_NORTH] == -99.0f) ? 0.0 : (double)neighbor_signals[DIR_NORTH];
    double south = (neighbor_signals[DIR_SOUTH] == -99.0f) ? 0.0 : (double)neighbor_signals[DIR_SOUTH];

    /* Finite spatial gradients across orthogonal axes */
    double Spatial_Gradient_X = east - west;
    double Spatial_Gradient_Y = north - south;

    /* Double-precision Joseph form covariance update */
    double K_gain = self->p00 / (self->p00 + 1.0);
    double ImKH = 1.0 - K_gain;
    self->p00 = (ImKH * self->p00 * ImKH) + (K_gain * 1.0 * K_gain);

    /* Singularity-free inverse-square normalization */
    self->depth = (Spatial_Gradient_X * Spatial_Gradient_X) + (Spatial_Gradient_Y * Spatial_Gradient_Y);
    double linear_scale = 1.0 / (1.0 + self->depth);

    /* Cross-axis sign inversion to induce orthogonal curl deflection around dead zones */
    output_vector.dx = Spatial_Gradient_X * linear_scale;
    output_vector.dy = -Spatial_Gradient_Y * linear_scale;

    return output_vector;
}

#endif /* FLUXMESH_HYBRID_TEST_CORE_H */
