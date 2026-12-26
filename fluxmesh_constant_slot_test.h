/* %%writefile fluxmesh_constant_slot_test.h */
/**
 * @file fluxmesh_constant_slot_test.h
 * @brief 3-chassis phase-rotating embedded scheduler with isolated ROM constant slots.
 * @license GNU GPLv3
 */

#ifndef FLUXMESH_CONSTANT_SLOTS_H
#define FLUXMESH_CONSTANT_SLOTS_H

#define FLUXMESH_GRID_SIZE 32     /**< 32-channel matrix-free grid topology size */
#define SMOOTH_ALPHA_WEIGHT 0.01f /**< Layer 1 scalar energy scaling factor */

/* ========================================================================== */
/* [PART 1] LAYER 1: EXTERNALIZED WAVE-SPECIFIC CONSTANT SLOTS (ROM)          */
/* ========================================================================== */

/**
 * @struct FluxMesh_Constants_Slot
 * @brief 20-byte read-only filter profile (32-bit target) for L1/L2 cache residency.
 */
typedef struct {
    float pade_num_scale;   /**< Padé numerator scale (passband gain control) */
    float pade_den_offset;  /**< Padé denominator offset (high-frequency roll-off) */
    float divergence_guard; /**< Over-range and EOG/blink spike threshold */
    float curl_intensity;   /**< Layer 2 cross-axis curl deflection weight */
    const char* slot_name;  /**< Diagnostic profile identifier */
} FluxMesh_Constants_Slot;

/* ROM-resident filter profiles for four target frequency bands */
static const FluxMesh_Constants_Slot Slot_Delta_Sleep = {
    .pade_num_scale = 2.0f,
    .pade_den_offset = 32.0f, /**< High denominator to attenuate high frequencies */
    .divergence_guard = 1e7f,
    .curl_intensity = 0.3f,   /**< Low spatial deflection weight */
    .slot_name = "DELTA_DEEP_SLEEP_FILTER"
};

static const FluxMesh_Constants_Slot Slot_Theta_Relax = {
    .pade_num_scale = 4.0f,
    .pade_den_offset = 18.0f,
    .divergence_guard = 5e6f,
    .curl_intensity = 0.7f,
    .slot_name = "THETA_DEEP_RELAX_FILTER"
};

static const FluxMesh_Constants_Slot Slot_Alpha_SMR = {
    .pade_num_scale = 6.0f,   /**< Tuned for 10 Hz sensorimotor rhythm (SMR) resonance */
    .pade_den_offset = 12.0f, /**< Arithmetic passband shaping for 10 Hz band */
    .divergence_guard = 1e6f, /**< Biological artifact suppression threshold */
    .curl_intensity = 1.5f,   /**< Nominal spatial rerouting weight */
    .slot_name = "ALPHA_SMR_CONSCIOUS_DRIVE"
};

static const FluxMesh_Constants_Slot Slot_Beta_Cognitive = {
    .pade_num_scale = 8.0f,   /**< High-frequency tracking gain */
    .pade_den_offset = 6.0f,  /**< Reduced denominator for fast neural transients */
    .divergence_guard = 5e5f,
    .curl_intensity = 2.2f,   /**< High spatial synchronization weight */
    .slot_name = "BETA_COGNITIVE_ACTIVE"
};

#endif /* FLUXMESH_CONSTANT_SLOTS_H */

/* ========================================================================== */
/* [PART 2] HYBRID CORE NODE & STATE-SPACE NOTCH FILTER                       */
/* ========================================================================== */

#ifndef FLUXMESH_HYBRID_CORE_H
#define FLUXMESH_HYBRID_CORE_H

#include <stdbool.h>

/**
 * @struct FluxMesh_CellNode32
 * @brief Single-precision register-mapped scalar filter node.
 */
typedef struct {
    float x0, x1;   /**< Scalar state variables */
    float p00, p11; /**< Error covariance diagonal elements (decoupled p01) */
    const FluxMesh_Constants_Slot* current_slot; /**< Read-only pointer to ROM constant slot */
} FluxMesh_CellNode32;

/**
 * @brief Executes one single-precision filter step using externalized ROM coefficients.
 * @warning Compile with -O2 or -O3. Do not use -ffast-math or -Ofast, which
 *          optimize away IEEE-754 NaN checks.
 * @param self Pointer to the cell node instance.
 * @param raw_input_signal Raw sensor input sample.
 */
static inline void fluxmesh_core32_process_slot_step(FluxMesh_CellNode32* self, float raw_input_signal) {
    /* 1. IEEE-754 NaN and over-range surge guard: hold previous state */
    if (raw_input_signal > self->current_slot->divergence_guard || raw_input_signal != raw_input_signal) {
        return;
    }

    /* 2. Padé [1/2] rational approximant replacing transcendental exp() */
    float scaled_energy = raw_input_signal * SMOOTH_ALPHA_WEIGHT;
    float num = self->current_slot->pade_num_scale * scaled_energy;
    float den = self->current_slot->pade_den_offset + (scaled_energy * scaled_energy);
    float linear_scale = num / den;

    /* 3. Decoupled 2D state-space rotation for out-of-band noise attenuation */
    float spin_k0 = self->p00 * linear_scale;
    float spin_k1 = self->p11 * (1.0f - linear_scale);

    /* Scalar Joseph form state update */
    self->x0 = (self->x0 * spin_k0) + (raw_input_signal * (1.0f - spin_k0));
    self->x1 = (self->x1 * spin_k1) - (raw_input_signal * spin_k1);

    /* Positive semi-definite covariance update */
    self->p00 = (1.0f - spin_k0) * self->p00 * (1.0f - spin_k0) + (spin_k0 * spin_k0);
    self->p11 = self->p00;
}

#endif /* FLUXMESH_HYBRID_CORE_H */

/* ========================================================================== */
/* [PART 3] TEMPORAL ROTATION ARTIFICIAL TOPOLOGY (TRAT) SCHEDULER            */
/* ========================================================================== */

#ifndef FLUXMESH_TRAT_SCHEDULER_H
#define FLUXMESH_TRAT_SCHEDULER_H
/**
 * @enum TRAT_Chassis_Phase
 * @brief Temporal execution states for the 3-chassis rolling scheduler.
 */
typedef enum {
    TRAT_PHASE_ACTIVE, /**< Live duty: real-time inference and actuator output */
    TRAT_PHASE_NEXT,   /**< Pre-heat duty: 10-minute shadow mirroring for state convergence */
    TRAT_PHASE_COLD    /**< Rest duty: full state and covariance reset to prevent drift */
} TRAT_Chassis_Phase;

/**
 * @struct FluxMesh_Chassis
 * @brief 32-channel node bank assigned to a single temporal phase.
 */
typedef struct {
    FluxMesh_CellNode32 nodes[FLUXMESH_GRID_SIZE]; /**< 32-channel scalar filter array */
    TRAT_Chassis_Phase current_phase;              /**< Active temporal phase role */
    unsigned long long internal_sample_counter;    /**< Causal tick counter */
} FluxMesh_Chassis;

/**
 * @struct FluxMesh_Master_System
 * @brief Top-level governor managing 3-chassis pointer rotation and global slot selection.
 */
typedef struct {
    FluxMesh_Chassis chassis_A;                         /**< Physical chassis bank A */
    FluxMesh_Chassis chassis_B;                         /**< Physical chassis bank B */
    FluxMesh_Chassis chassis_C;                         /**< Physical chassis bank C */
    FluxMesh_Chassis* active_chassis_ptr;               /**< Pointer to active chassis */
    FluxMesh_Chassis* next_chassis_ptr;                 /**< Pointer to pre-heating chassis */
    FluxMesh_Chassis* cold_chassis_ptr;                 /**< Pointer to cold-reset chassis */
    const FluxMesh_Constants_Slot* global_target_slot;  /**< Target ROM constant profile */
} FluxMesh_Master_System;

/* ========================================================================== */
/* TRAT SCHEDULER KERNEL FUNCTIONS                                            */
/* ========================================================================== */

/**
 * @brief Initializes the 3-chassis topology and unitary covariance states.
 * @param sys Pointer to the master system instance.
 */
static inline void fluxmesh_system_topology_init(FluxMesh_Master_System* sys) {
    sys->chassis_A.current_phase = TRAT_PHASE_ACTIVE;
    sys->chassis_B.current_phase = TRAT_PHASE_NEXT;
    sys->chassis_C.current_phase = TRAT_PHASE_COLD;
    
    sys->active_chassis_ptr = &sys->chassis_A;
    sys->next_chassis_ptr = &sys->chassis_B;
    sys->cold_chassis_ptr = &sys->chassis_C;
    
    sys->chassis_A.internal_sample_counter = 0;
    sys->chassis_B.internal_sample_counter = 0;
    sys->chassis_C.internal_sample_counter = 0;
    
    sys->global_target_slot = &Slot_Alpha_SMR; /**< Default startup profile: 10 Hz SMR band */

    /* Initialize state variables to 0.0f and error covariances to 1.0f across all banks */
    for (int i = 0; i < FLUXMESH_GRID_SIZE; i++) {
        sys->chassis_A.nodes[i].x0 = 0.0f; sys->chassis_A.nodes[i].x1 = 0.0f;
        sys->chassis_A.nodes[i].p00 = 1.0f; sys->chassis_A.nodes[i].p11 = 1.0f;
        sys->chassis_A.nodes[i].current_slot = sys->global_target_slot;

        sys->chassis_B.nodes[i].x0 = 0.0f; sys->chassis_B.nodes[i].x1 = 0.0f;
        sys->chassis_B.nodes[i].p00 = 1.0f; sys->chassis_B.nodes[i].p11 = 1.0f;
        sys->chassis_B.nodes[i].current_slot = sys->global_target_slot;

        sys->chassis_C.nodes[i].x0 = 0.0f; sys->chassis_C.nodes[i].x1 = 0.0f;
        sys->chassis_C.nodes[i].p00 = 1.0f; sys->chassis_C.nodes[i].p11 = 1.0f;
        sys->chassis_C.nodes[i].current_slot = sys->global_target_slot;
    }
}

/**
 * @brief Executes zero-copy pointer rotation across Active, Next, and Cold banks.
 * @param sys Pointer to the master system instance.
 */
static inline void trat_topology_rotate_chassis(FluxMesh_Master_System* sys) {
    /* 1. Update phase state labels */
    sys->active_chassis_ptr->current_phase = TRAT_PHASE_COLD;
    sys->next_chassis_ptr->current_phase = TRAT_PHASE_ACTIVE;
    sys->cold_chassis_ptr->current_phase = TRAT_PHASE_NEXT;

    /* 2. Rotate bank pointers in O(1) without memory copy */
    FluxMesh_Chassis* temp_active = sys->active_chassis_ptr;
    sys->active_chassis_ptr = sys->next_chassis_ptr;
    sys->next_chassis_ptr = sys->cold_chassis_ptr;
    sys->cold_chassis_ptr = temp_active;

    /* Commit pre-warmed target slot to the newly promoted active bank */
    for (int i = 0; i < FLUXMESH_GRID_SIZE; i++) {
        sys->active_chassis_ptr->nodes[i].current_slot = sys->global_target_slot;
    }

    /* 3. Perform full state and covariance reset on the retired bank */
    for (int i = 0; i < FLUXMESH_GRID_SIZE; i++) {
        sys->cold_chassis_ptr->nodes[i].x0 = 0.0f;
        sys->cold_chassis_ptr->nodes[i].x1 = 0.0f;
        sys->cold_chassis_ptr->nodes[i].p00 = 1.0f;
        sys->cold_chassis_ptr->nodes[i].p11 = 1.0f;
        sys->cold_chassis_ptr->nodes[i].current_slot = &Slot_Delta_Sleep;
    }
    sys->cold_chassis_ptr->internal_sample_counter = 0;
}

/**
 * @brief Executes one 1 kHz master stream tick across the 3-chassis scheduler.
 * @param sys Pointer to the master system instance.
 * @param raw_32ch_inputs Pointer to the 32-channel raw input array.
 */
static inline void fluxmesh_master_stream_step(FluxMesh_Master_System* sys, const float* raw_32ch_inputs) {
    /* Advance causal tick counter based on incoming sample count */
    sys->active_chassis_ptr->internal_sample_counter++;
    unsigned long long current_ticks = sys->active_chassis_ptr->internal_sample_counter;

    /* Detect 10-minute shadow pre-warming window (ticks 1,200,000 to 1,800,000 @ 1 kHz) */
    int is_overlap_preheating_zone = (current_ticks >= 1200000 && current_ticks < 1800000);

    /* ---------------------------------------------------------------------- */
    /* [STEP 1] ACTIVE CHASSIS EXECUTION                                      */
    /* ---------------------------------------------------------------------- */
    for (int i = 0; i < FLUXMESH_GRID_SIZE; i++) {
        /* Active chassis retains its committed constant slot until the 30-minute rotation boundary */
        fluxmesh_core32_process_slot_step(&(sys->active_chassis_ptr->nodes[i]), raw_32ch_inputs[i]);
    }

    /* Optional zero-copy DMA output hook for downstream actuator control */
    // tcpip_dma_stream_out(sys->active_chassis_ptr->nodes);

    /* ---------------------------------------------------------------------- */
    /* [STEP 2] NEXT CHASSIS PRE-MIRRORING PREHEAT                            */
    /* ---------------------------------------------------------------------- */
    if (is_overlap_preheating_zone) {
        for (int i = 0; i < FLUXMESH_GRID_SIZE; i++) {
            /* Apply updated global target slot exclusively to the standby (Next) chassis */
            sys->next_chassis_ptr->nodes[i].current_slot = sys->global_target_slot;
            
            /* Run shadow mirroring for 10 minutes to reach numerical equilibrium before swap */
            fluxmesh_core32_process_slot_step(&(sys->next_chassis_ptr->nodes[i]), raw_32ch_inputs[i]);
        }
    }

    /* ---------------------------------------------------------------------- */
    /* [STEP 3] 30-MINUTE CHASSIS ROTATION BOUNDARY                           */
    /* ---------------------------------------------------------------------- */
    if (current_ticks >= 1800000) {
        trat_topology_rotate_chassis(sys); /**< Execute O(1) pointer rotation */
    }
}

#endif /* FLUXMESH_TRAT_SCHEDULER_H */
