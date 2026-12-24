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
       │  (24-Byte Packed Frame + Ping-Pong Double Buffer)
       ▼
┌──────────────────────────────────────────────────────────────────────┐
│ BRIDGE: Spino-Cortical Direct Bridge (fluxmesh_spinal_direct_bridge) │
│  • Tear-Free Swap    : Atomic index flip with compiler memory barrier│
│  • O(1) Integrity    : Branchless 256-byte J1850 CRC8 fingerprint    │
└──────────────────────────────────────────────────────────────────────┘
       │  (1 kHz Real-Time Stream)
       ▼
┌──────────────────────────────────────────────────────────────────────┐
│ LAYER 2: Cortical Resonance Engine (fluxmesh_cortical_resonance)     │
│  • Checksum Gate     : Rejects corrupted frames in O(1)              │
│  • Flow Isolation    : Locks resonance energy to 0.0 on spinal death │
│  • Matrix Recovery   : High-dimensional cross-term reconstruction    │
└──────────────────────────────────────────────────────────────────────┘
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
│   ├── fluxmesh_constant_slot_test.h             # 20-byte ROM wave profiles (Delta/Theta/Alpha/Beta)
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
├── legacy/                                       # Early single-node PoC prototypes
└── LICENSE                                       # GNU General Public License v3.0
```

---

## 4. Build & Verification Benchmarks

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
* **Verified Output:** `Autonomic AI Reroutes: 21` | `Max Matrix Atten Drift: 0.000000000000000` | **`[RESULT] STATUS: PASSED`**

### E. Full-Stack E2E Latency & WCET Benchmark (1,000,000 Ticks @ 32-Ch)
```bash
gcc -O3 -Wall fluxmesh_e2e_wcet_bench.c -lm -o fluxmesh_e2e_wcet_bench && ./fluxmesh_e2e_wcet_bench
```
* **Verified Output (32-Ch Full Grid + CRC8 + Cortex):**
  * `Avg Tick Latency: 632.49 ns / tick` (`Min: 517 ns / tick`, ~19.7 ns per node)
  * `1 kHz Real-Time Budget Usage: 0.0632 %` (1,000,000 ticks executed in `660.789 ms`)

### F. High-Intensity Burst Noise Immunity Benchmark (10,000 Ticks @ 1 kHz)
```bash
gcc -O3 -Wall fluxmesh_burst_noise_bench.c -lm -o fluxmesh_burst_noise_bench && ./fluxmesh_burst_noise_bench
```
* **Verified Output (26 Bursts, Amp 500–2,000, Dur 10–50 Ticks):**
  * `vs. Standard Linear IIR`: **+18.50 dB SNR Gain** (`+7.77 dB` vs `-10.73 dB`), **97.4% Peak Spike Suppression** (`5.14` vs `195.40`).
  * `vs. Standard Linear KF`: **29.9% tighter Peak Spike Suppression** (`5.14` vs `7.32`), trading off `-5.62 dB` steady-state SNR (`+7.77 dB` vs `+13.39 dB`) to guarantee deterministic **O(1) nanosecond execution** and maximum hardware safety against sudden impulse surges.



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

```text
==========================================================================
[WCET BENCHMARK] 1,000,000 Ticks Full-Stack E2E Latency Report
==========================================================================
 -> Total Simulated Ticks : 1000000 Ticks (16.67 mins @ 1 kHz)
 -> Total Wall-Clock Time : 660.789 ms
 -> Avg Tick Latency      : 632.49 ns / tick
 -> Min Tick Latency      : 517 ns / tick
 -> Worst-Case (WCET)     : 6023515 ns / tick (incl. OS jitter)
 -> 1 kHz Budget Usage    : 0.0632 % (Budget: 1,000,000 ns)
 -> Anti-DCE Checksum Sink: 5.904746
==========================================================================
```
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

* **[Physical AI Tactile Spinal Kernel (`physical-ai-tactile-spinal-kernel`)](https://github.com/PJHkorea/physical-ai-tactile-spinal-kernel):** A 100% branchless 3D extension engineered for curved robotic joints and multi-finger tactile arrays. It generalizes 2D orthogonal curl routing into 3D tangent-plane cross-product rerouting ($\vec{n} \times \vec{G}$) and integrates a 1 kHz fault-immune incipient slip torque compensator (`~1.27 µs` for 16-Ch single finger, `~6.83 µs` for 80-Ch 5-finger dexterous hand).

---
## License
Distributed under the **GNU General Public License v3.0 (GPLv3)**. See `LICENSE` for details.
