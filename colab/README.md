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
