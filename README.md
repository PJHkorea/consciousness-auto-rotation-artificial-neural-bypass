# Consciousness Auto-Rotation & Artificial Neural Bypass (FluxMesh + TRAT)

A bare-metal, lock-free **3-tier real-time data-plane kernel** designed for safety-critical embedded Brain-Computer Interfaces (BCI) and neural bypass systems.

It combines a **2D Spatial Grid Mesh (`FluxMesh`)**—which isolates damaged electrodes (`-99.0f`) and reroutes signal flow via orthogonal curl vectors—with a **Temporal Rotation Artificial Topology (`TRAT`)** 3-chassis rolling scheduler for zero-jitter mode swaps, pre-warmup revalidation, and MMIO cold resets.


---

## 1. 3-Tier System Architecture

```text
[Sensor Array: 32-Ch (8x4 Grid)]
       │
       ▼
┌──────────────────────────────────────────────────────────────────────┐
│ LAYER 1: Peripheral & Spinal 2D Grid Core (fluxmesh_hybrid_test_core)│
│  • 32-Bit Cell Nodes : Padé approximants + Joseph Form covariance    │
│  • Apoptosis Latch   : Locks faulty channels (-99.0f) on EMP / NaN   │
│  • 64-Bit 2D Grid    : Inverse-square scaling + Curl vector bypass   │
│  • TRAT 3-Chassis    : Active / Next (Shadow Pre-heat) / Cold Wash   │
└──────────────────────────────────────────────────────────────────────┘
       │  (25-Byte Packed Frame + Ping-Pong Double Buffer)
       ▼
┌──────────────────────────────────────────────────────────────────────┐
│ BRIDGE: Spino-Cortical Direct Bridge (fluxmesh_spinal_direct_bridge) │
│  • Tear-Free Swap    : Atomic index flip with compiler memory barrier│
│  • O(1) Integrity    : Branchless 256-byte J1850 CRC8 fingerprint    │
└──────────────────────────────────────────────────────────────────────┘
       │  (1 kHz Real-Time Stream)
       ▼
┌─────────────────────────────────────────────────────────────────────────┐
│ LAYER 2: Cortical Resonance Engine (fluxmesh_cortical_resonance_engine) │
│  • Checksum Gate     : Rejects corrupted frames in O(1)                 │
│  • Flow Isolation    : Locks resonance energy to 0.0 on spinal death    │
│  • Matrix Recovery   : High-dimensional cross-term reconstruction       │
└─────────────────────────────────────────────────────────────────────────┘

```

---

## 2. Core Design Principles

* **2D Spatial Grid Routing (`FluxMesh`):** Instead of treating electrodes as isolated 1D channels, `fluxmesh_hybrid_test_core.h` maps sensors onto a 2D spatial grid (`E / W / N / S` topology). When an adjacent node triggers apoptosis (`-99.0f`), the 64-bit mesh core masks the dead node (`0.0`) and deflects the signal trajectory along a diagonal curl vector (`dy = -gy * inv_depth`) without matrix inversion or `exp()` calls.
* **Fail-Safe Apoptosis Latch (No Chattering):** In embedded BCI loops, auto-recovering an unstable electrode causes dangerous transient spikes. Damaged channels remain strictly locked (`is_isolated = true`) throughout the active cycle and are only re-evaluated during the isolated `TRAT Cold -> Next` zero-tolerance shadow pre-warm phase.
* **Zero-Jitter `TRAT` 3-Chassis Rotation:** Separates execution into **Active** (live duty), **Next** (shadow pre-warmup verification), and **Cold** (full state/covariance wash `x0=0.0, p00=1.0`), enabling single-clock pointer swaps.
* **Flattened Scalar Covariance & `TRAT` Synergy:** Running simultaneous `Active` execution and `Next` shadow pre-warming doubles per-tick compute density. To keep this overhead strictly deterministic within sub-microsecond budgets, `FluxMesh` manually flattens matrix covariance operations into contiguous, zero-allocation scalar equations (`x0, x1, p00, p11` using symmetric Joseph Form updates). This eliminates heap pointers and matrix inversions, making single-clock 3-chassis pointer swaps and instant `Cold` resets (`x0=0.0, p00=1.0`) physically achievable on bare-metal FPU registers.

---

## 3. Repository Structure

```text
consciousness-auto-rotation-artificial-neural-bypass/
├── [End-to-End Full-Stack Pipeline Demo]
│   ├── fluxmesh_e2e_pipeline_demo.c              # Layer 1 (8x4 Grid) -> Bridge (CRC8) -> Layer 2 (Cortex)
│   └── fluxmesh_e2e_wcet_bench.c                 # 1,000,000-tick nanosecond latency & WCET profiler
│
├── [Layer 1: 2D Grid Core & TRAT Scheduler]
│   ├── fluxmesh_hybrid_test_core.h               # 32-bit cell filter & 64-bit 2D grid curl router
│   ├── fluxmesh_hybrid_core_verify.c             # Standalone unit verification runner for hybrid core
│   ├── fluxmesh_constant_slot_test.h             # 20-byte ROM wave profiles (Delta/Theta/Alpha/Beta)
│   ├── fluxmesh_trat_verify.c                    # 30-minute (1.8M ticks) TRAT 3-chassis cycle verifier
│   ├── fluxmesh_trat_8x4_bench.c                 # 32-channel (8x4) grid + TRAT revalidation benchmark
│   └── fluxmesh_burst_noise_bench.c              # 10-50 tick high-intensity burst noise SNR benchmark
│
├── [Bridge: Spino-Cortical Direct Interface]
│   ├── fluxmesh_spinal_direct_bridge.h           # Ping-pong double buffer & O(1) CRC8 serializer
│   ├── fluxmesh_spinal_direct_bridge_test.h      # EMP (2e6f) & IEEE-754 NaN injection harness
│   └── fluxmesh_spinal_direct_bridge_verify.c    # Layer-1 bridge verification runner
│
├── [Layer 2: Cortical Host Resonance Engine]
│   ├── fluxmesh_cortical_resonance_engine.h      # CRC8 ingress gate & cross-term matrix recovery
│   ├── fluxmesh_cortical_resonance_engine_test.h # Attractor convergence & drift verification harness
│   └── fluxmesh_cortical_verify.c                # Layer-2 cortical verification runner
│
├── colab/                                        # 14-step Google Colab sequential verification track
├── legacy/                                       # Early single-node PoC prototypes
└── LICENSE                                       # GNU General Public License v3.0


```

---

## 4. Build & Verification Benchmarks

> **No Local C Toolchain?** Run all 14 steps directly in your browser on a free CPU runtime via [`colab/`](./colab/README.md).
>
> **Compiler Warning:** Always compile with `-O2` or `-O3`. **Never use `-ffast-math` or `-Ofast`**, as they optimize away IEEE-754 `NaN` self-inequality guards (`raw_signal != raw_signal`).


### A. End-to-End Full-Stack Pipeline (`Layer 1 8×4 Grid -> Bridge -> Layer 2 Cortex`)
```bash
gcc -O3 -Wall fluxmesh_e2e_pipeline_demo.c -lm -o fluxmesh_e2e_pipeline_demo && ./fluxmesh_e2e_pipeline_demo
```
* **Verified Output:**
  * `[Tick 15]` Adjacent node `[1][3]` isolated $\rightarrow$ Target node `[1][2]` reroutes diagonally (`SpinalStatus=0x00 | Vec=(+0.0014, -0.0006) | CortexDead=FALSE | Energy=0.000002`).
  * `[Tick 45]` Target node `[1][2]` directly hit $\rightarrow$ Cortical flow locked (`SpinalStatus=0xFF | Vec=(-99.0000, -99.0000) | CortexDead=TRUE | Energy=0.000000`).
  * **Summary:** `E2E Verified Packets = 60/60 | Cortical Fail-Safe Locks = 6`

### B. 8×4 (32-Channel) 2D Grid Bypass & TRAT Pre-Warmup Revalidation
```bash
gcc -O3 -Wall fluxmesh_trat_8x4_bench.c -lm -o fluxmesh_trat_8x4_bench && ./fluxmesh_trat_8x4_bench
```
* **Verified Output:**
  * `[Tick 16]` Node `[1][3]` isolated (`-99.0`) $\rightarrow$ Neighbor `[1][2]` reroutes diagonally (`dx = +0.453752, dy = -0.069808`).
  * `[Tick 30]` 1-clock bank swap (`BETA_COGNITIVE`): Stabilized Node `[1][3]` restored (`locked_out = FALSE`); relapsed Node `[2][5]` blocked (`locked_out = TRUE`).

### C. Layer 1 Spino-Cortical Direct Bridge (1,000 Steps @ 1 kHz)
```bash
gcc -O3 -Wall fluxmesh_spinal_direct_bridge_verify.c -lm -o fluxmesh_spinal_direct_bridge_verify && ./fluxmesh_spinal_direct_bridge_verify
```
* **Verified Output:** `Checksum Jitter Errors: 0` | `Apoptosis Isolations: 500` | **`[RESULT] STATUS: PASSED`**

### D. Layer 2 Cortical Resonance Engine (1,000 Steps @ 1 kHz)
```bash
gcc -O3 -Wall fluxmesh_cortical_verify.c -lm -o fluxmesh_cortical_verify && ./fluxmesh_cortical_verify
```
* **Verified Output:** `Fail-Safe Isolation Locks: 21` | `Max Matrix Det Drift: 0.000000000000000` | **`[RESULT] STATUS: PASSED`**

### E. Full-Stack E2E Latency & WCET Benchmark (1,000,000 Ticks @ 32-Ch)
```bash
gcc -O3 -Wall fluxmesh_e2e_wcet_bench.c -lm -o fluxmesh_e2e_wcet_bench && ./fluxmesh_e2e_wcet_bench
```
* **Verified Output (32-Ch Full Grid + CRC8 + Cortex):**
  * `Avg Tick Latency: 818.05 ns / tick` (`Min: 535 ns / tick`, ~25.5 ns per node)
  * `1 kHz Real-Time Budget Usage: 0.0818 %` (1,000,000 ticks executed in `856.480 ms`)


### F. High-Intensity Burst Noise Immunity Benchmark (10,000 Ticks @ 1 kHz)
```bash
gcc -O3 -Wall fluxmesh_burst_noise_bench.c -lm -o fluxmesh_burst_noise_bench && ./fluxmesh_burst_noise_bench
```
* **Verified Output (26 Bursts, Amp 500–2,000, Dur 10–50 Ticks):**
  * `vs. Standard Linear IIR`: **+18.50 dB SNR Gain** (`+7.77 dB` vs `-10.73 dB`), **97.4% Peak Spike Suppression** (`5.14` vs `195.40`).
  * `vs. Standard Linear KF`: **29.9% tighter Peak Spike Suppression** (`5.14` vs `7.32`), trading off `-5.62 dB` steady-state SNR (`+7.77 dB` vs `+13.39 dB`) to guarantee deterministic **O(1) nanosecond execution** and maximum hardware safety against sudden impulse surges.

### G. Standalone Core & 30-Minute TRAT Cycle Unit Verifiers
```bash
gcc -O3 -Wall fluxmesh_hybrid_core_verify.c -lm -o fluxmesh_hybrid_core_verify && ./fluxmesh_hybrid_core_verify
gcc -O3 -Wall fluxmesh_trat_verify.c -lm -o fluxmesh_trat_verify && ./fluxmesh_trat_verify
```
* **Verified Output:**
  * `fluxmesh_hybrid_core_verify`: Confirms unitary covariance convergence (`1/n+1`), orthogonal curl deflection (`EAST = -99.0f`), and 11-hit apoptosis latching.
  * `fluxmesh_trat_verify`: Confirms mid-cycle target isolation (`Tick 1,000,000`), 10-minute shadow pre-warming (`Tick 1,500,000`), and `O(1)` 30-minute pointer rotation with cold state wash (`Tick 1,800,000`) $\rightarrow$ **`[RESULT] STATUS: PASSED`**.


---

### fluxmesh_hybrid_core_verify.c
```text
=== 1. Nominal Signal Filtering & Covariance Convergence ===
Tick 0 | Filtered Out: 2.3077 | Cov p00: 0.5000
Tick 1 | Filtered Out: 3.4716 | Cov p00: 0.3333
Tick 2 | Filtered Out: 4.1542 | Cov p00: 0.2500
Tick 3 | Filtered Out: 4.5537 | Cov p00: 0.2000
Tick 4 | Filtered Out: 4.7523 | Cov p00: 0.1667

=== 2. 2D Curl Rerouting on Neighbor Fault (EAST = -99.0f) ===
Rerouted Vector -> dx: -0.080645, dy: -0.096774 (Depth: 61.0000)

=== 3. Over-Range Surge (2e6f) & Apoptosis Latch Verification ===
Hit 01 | Output: -99.0 | fail_cnt: 1 | isolated: FALSE
Hit 10 | Output: -99.0 | fail_cnt: 10 | isolated: FALSE
Hit 11 | Output: -99.0 | fail_cnt: 11 | isolated: TRUE
```

### fluxmesh_trat_verify.c
```text
==========================================================================
[TRAT SCHEDULER VERIFY] 30-Minute (1,800,000 Ticks @ 1 kHz) Cycle Test
==========================================================================
[Tick 0000000] Active=ALPHA_SMR_CONSCIOUS_DRIVE | Next=ALPHA_SMR_CONSCIOUS_DRIVE | Cold=ALPHA_SMR_CONSCIOUS_DRIVE
[Tick 1000000] Target updated -> Active Slot=ALPHA_SMR_CONSCIOUS_DRIVE (Isolated), Next x0=0.0000
[Tick 1500000] Pre-heat zone  -> Active Slot=ALPHA_SMR_CONSCIOUS_DRIVE, Next Slot=BETA_COGNITIVE_ACTIVE (Next x0=1.5000)
[Tick 1800000] 1-Clock Swap   -> Active Slot=BETA_COGNITIVE_ACTIVE (Active x0=1.5000) | Cold Wash x0=0.0000, p00=1.0000
--------------------------------------------------------------------------
[RESULT] STATUS: PASSED
==========================================================================
```


### fluxmesh_cortical_verify.c
```text
==============================================================================
FLUXMESH Cortical Resonance Engine (Layer 2) Verification Report
==============================================================================
 -> Total Ingested Packets : 1000 Steps
 -> Fail-Safe Isolation Locks: 21 (Target: ==21)
 -> Max Matrix Det Drift   : 0.000000000000000
 -> Avg Attractor Power    : 0.6153846132
------------------------------------------------------------------------------
[RESULT] STATUS: PASSED
==============================================================================
```

### fluxmesh_e2e_pipeline_demo.c
```text
==========================================================================
[E2E PIPELINE] Layer 1 (8x4 Grid) -> Bridge (CRC8) -> Layer 2 (Cortex)
==========================================================================
[Tick 15] SpinalStatus=0x00 | Vec=(+0.0014, -0.0006) | CortexDead=FALSE | Energy=0.000002
[Tick 45] SpinalStatus=0xFF | Vec=(-99.0000, -99.0000) | CortexDead=TRUE | Energy=0.000000
--------------------------------------------------------------------------
Summary: E2E Verified Packets = 60/60 | Cortical Fail-Safe Locks = 6
==========================================================================
```

### fluxmesh_e2e_wcet_bench.c
```text
==========================================================================
[WCET BENCHMARK] 1,000,000 Ticks Full-Stack E2E Latency Report
==========================================================================
 -> Total Simulated Ticks : 1000000 Ticks (16.67 mins @ 1 kHz)
 -> Total Wall-Clock Time : 856.480 ms
 -> Avg Tick Latency      : 818.05 ns / tick
 -> Min Tick Latency      : 535 ns / tick
 -> Worst-Case (WCET)     : 4026313 ns / tick (incl. OS jitter)
 -> 1 kHz Budget Usage    : 0.0818 % (Budget: 1,000,000 ns)
 -> Anti-DCE Checksum Sink: 5.904746
==========================================================================
```

### fluxmesh_trat_8x4_bench.c
```text
=== 8x4 (32-Channel) FluxMesh + TRAT Integrated Benchmark ===

[Tick 16] Fault Isolation & 8x4 Mesh Bypass Snapshot:
  -> Node [1][3] (idx 11): isolated=TRUE | out=-99.0
  -> Node [1][2] (idx 10) Neighbors: E=-99.00, W=-0.650, N=-0.600, S=-0.700
  -> Node [1][2] (idx 10) Bypass Vec: dx=+0.453752, dy=-0.069808 (depth=0.432500)

[Tick 30] 1-Clock Bank Swap Done! Active Bank=1 (BETA_COGNITIVE)
  -> Recovered Node [1][3] (idx 11) locked_out = FALSE
  -> Relapsed  Node [2][5] (idx 21) locked_out = TRUE
```

### fluxmesh_spinal_direct_bridge_verify.c
```text
==============================================================================
FLUXMESH Spino-Cortical Direct Bridge (Layer 1) Verification Report
==============================================================================
 -> Total Processed Steps  : 1000 Steps (@ 1 kHz)
 -> Checksum Jitter Errors : 0 (Target: 0)
 -> Apoptosis Isolations   : 500 (Target: >=15)
 -> Filter Residual Drift  : 0.161704
------------------------------------------------------------------------------
[RESULT] STATUS: PASSED
==============================================================================
```

### fluxmesh_burst_noise_bench.c
```text
==========================================================================
[BURST NOISE BENCHMARK] 10-50 Tick High-Intensity Impulse Immunity
==========================================================================
 -> Total Simulated Ticks : 10000 Ticks (10.0s @ 1 kHz)
 -> Injected Burst Events : 26 bursts (Amp 500-2,000, Dur 10-50 ticks)
--------------------------------------------------------------------------
 1) Corrupted Raw Input   : SNR = -35.10 dB
 2) Standard Linear IIR   : SNR = -10.73 dB | Peak Spike = 195.40
 3) Standard Linear Kalman: SNR = +13.39 dB | Peak Spike = 7.32
 4) FluxMesh 32-Bit Core  : SNR =  +7.77 dB | Peak Spike = 5.14
--------------------------------------------------------------------------
 => SNR Gain vs Linear IIR: +18.50 dB | Spike Suppression: 97.4%
 => SNR Gain vs Linear KF : -5.62 dB | Spike Suppression: 29.9%
==========================================================================
```
---

## 5. Related Architecture & Physical AI Extension

The core mathematical and fault-tolerance principles of **FluxMesh** (scalar Joseph Form covariance, Padé rational impulse gating, apoptosis latching, and matrix-free curl rerouting) have been extended to **3D non-planar geometries** for robotics and dexterous manipulation:

* **[Physical AI Tactile Spinal Kernel (`physical-ai-tactile-spinal-kernel`)](https://github.com/PJHkorea/physical-ai-tactile-spinal-kernel):** A 100% branchless 3D extension engineered for curved robotic joints and multi-finger tactile arrays. It generalizes 2D orthogonal curl routing into 3D tangent-plane cross-product rerouting ($\vec{n} \times \vec{G}$) and integrates a 1 kHz fault-immune incipient slip torque compensator (`~0.77 µs` for 16-Ch single finger, `~7.67 µs` for 80-Ch 5-finger dexterous hand).


---
## License
Distributed under the **GNU General Public License v3.0 (GPLv3)**. See `LICENSE` for details.
