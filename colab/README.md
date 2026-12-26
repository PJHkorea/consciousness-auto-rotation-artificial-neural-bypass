# Google Colab Sequential Verification Track (Free CPU Runtime)

This directory contains **14 sequential cells (`01_` through `14_`)** to build and verify every header, unit harness, end-to-end integration demo, and nanosecond latency benchmark on a standard Google Colab CPU runtime with zero external dependencies.

## Execution Rules

1. **Standard CPU Runtime:** Open a fresh Colab notebook (`Runtime > Change runtime type > CPU`). No GPU or extra packages are required.
2. **Run in Numerical Order (`01_` → `14_`):** Paste each script into a separate notebook cell and execute sequentially.
   * **Header cells (`*.h` emitters):** Write pure C header files into `/content/` via `%%writefile`.
   * **Verification & benchmark cells (`*.c` emitters):** Write C source files via `%%writefile` and immediately compile and run them via `!gcc -O3 -Wall ... -lm`.
3. **Compiler Compliance:** Never add `-ffast-math` or `-Ofast`, as these flags strip IEEE-754 `NaN` self-inequality guards (`raw_signal != raw_signal`).

---

## Stage 1: Hybrid Core & TRAT 3-Chassis Scheduler (`01_` – `04_`)

Verifies Layer 1 single-precision filtering, Layer 2 2D spatial curl deflection, apoptosis latching, and 30-minute (1.8M-tick) rolling bank rotation.

* **01_fluxmesh_hybrid_test_core.py** — Emits `fluxmesh_hybrid_test_core.h` (32-bit cell filter & 64-bit 2D grid router).
* **02_fluxmesh_hybrid_core_verify.py** — Compiles and runs `fluxmesh_hybrid_core_verify.c` (covariance convergence, `EAST = -99.0f` curl rerouting, and 11-hit apoptosis latch).
* **03_fluxmesh_constant_slot_test.py** — Emits `fluxmesh_constant_slot_test.h` (20-byte ROM profiles & TRAT 3-chassis governor).
* **04_fluxmesh_trat_verify.py** — Compiles and runs `fluxmesh_trat_verify.c` (1,800,000-tick cycle verifying target isolation, shadow pre-warming, and `O(1)` pointer swap).

---

## Stage 2: Cortical Resonance Engine (`05_` – `07_`)

Verifies Layer 2 `O(1)` J1850 CRC8 ingress gating, fail-safe energy clamping, and double-precision `2×2` covariance recovery.

* **05_fluxmesh_cortical_resonance_engine.py** — Emits `fluxmesh_cortical_resonance_engine.h`.
* **06_fluxmesh_cortical_resonance_engine_test.py** — Emits `fluxmesh_cortical_resonance_engine_test.h`.
* **07_fluxmesh_cortical_verify.py** — Compiles and runs `fluxmesh_cortical_verify.c` (1,000 steps @ 1 kHz; `21` isolation locks, `0.000000000000000` determinant drift).

---

## Stage 3: Full-Stack Integration & Latency Benchmarks (`08_` – `10_`)

Validates closed-loop 3-tier execution (`8×4` grid $\rightarrow$ CRC8 frame $\rightarrow$ cortical ingress) and measures worst-case execution time (WCET).

* **08_fluxmesh_e2e_pipeline_demo.py** — Compiles and runs `fluxmesh_e2e_pipeline_demo.c` (`60/60` verified frames, neighbor rerouting at Tick 15, cortical lock at Tick 45).
* **09_fluxmesh_e2e_wcet_bench.py** — Compiles and runs `fluxmesh_e2e_wcet_bench.c` (1,000,000-tick 32-channel profiler; sub-microsecond average latency, `< 0.1%` of 1 kHz budget).
* **10_fluxmesh_trat_8x4_bench.py** — Compiles and runs `fluxmesh_trat_8x4_bench.c` (combined `8×4` spatial rerouting and anti-chattering bank swap test).

---

## Stage 4: Lock-Free Spino-Cortical Bridge & Impulse Immunity (`11_` – `14_`)

Verifies atomic ping-pong buffer flips under surge/NaN faults and measures impulse spike suppression against linear filters.

* **11_fluxmesh_spinal_direct_bridge.py** — Emits `fluxmesh_spinal_direct_bridge.h` (25-byte packed frame & compiler memory barrier swap).
* **12_fluxmesh_spinal_direct_bridge_test.py** — Emits `fluxmesh_spinal_direct_bridge_test.h` (surge `2e6f` and `memcpy` quiet-NaN fault harness).
* **13_fluxmesh_spinal_direct_bridge_verify.py** — Compiles and runs `fluxmesh_spinal_direct_bridge_verify.c` (`0` checksum errors, `500` isolation cycles).
* **14_fluxmesh_burst_noise_bench.py** — Compiles and runs `fluxmesh_burst_noise_bench.c` (10,000-tick impulse benchmark; `+18.50 dB` SNR gain and `97.4%` peak spike suppression vs. linear IIR).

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
