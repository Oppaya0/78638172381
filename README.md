# Fast-Math & Physics Kernel Crafter

![Zen 4 AVX-512 speedup versus accuracy](assets/zen4_avx512_benchmark.png)

Benchmark results are generated from the local Hall of Fame.

## What this is

A genetic-programming engine that evolves tiny register-VM programs
(scalar/AVX2/AVX-512 C++ kernels) for 19 fast-math functions, polishes their
constants (bit-pattern hill-climb + differential-evolution/Powell minimax),
validates on a 1M-point exam, and farms improvements via GitHub Actions
(`.github/workflows/farm.yml`, hourly). Best kernels live in `hall_of_fame.json`
and are emitted to `include/*_kernels.hpp` (mirrored to `best_hpp/` and the
UE5 plugin `Plugins/FastMathSIMD/` via `scripts/sync_copies.py`).

## Quick start

```bash
python -m pip install .          # numpy, numba, scipy, pillow (pyproject.toml)
python -m unittest discover -s tests -v

GP_PRESET=fast_rsqrt python main.py                 # full evolution (600 gen)
GP_SMOKE=1 GP_PRESET=fast_rsqrt python main.py      # 10-gen smoke run
GP_QUICK=1 GP_PRESET=fast_rsqrt python main.py      # 50-gen quick run
python scripts/farm.py --minutes 45                 # local farm loop
python scripts/farm.py --presets fast_exp,fast_pow --runs 1
python scripts/sync_copies.py                       # include/ -> best_hpp/ + plugin
python scripts/sync_copies.py --check               # CI drift gate
python scripts/generate_report.py                   # refresh README/BENCHMARKS/chart
```

Presets: `fast_exp, fast_gelu, fast_silu, fast_rsqrt, fast_sigmoid, fast_atan2,
fast_hypot, fast_pow, fast_sin_cos, fast_cbrt, fast_log, fast_inv_sqrt_rsqrt,
fast_exp_decay, fast_smoothstep_hermite, fast_quat_slerp_approx,
fast_gravity_falloff, fast_gaussian, fast_erf, fast_bessel_j0`
(see `scripts/presets.py`; domains in `src/config.py`).

## Using a kernel

```cpp
#include "include/fast_rsqrt_kernels.hpp"  // scalar + AVX2 + AVX-512 tiers
float y = fast_rsqrt_tier2_scalar(x);      // validated on x in [0.01, 1000]
// AVX paths are compile-guarded: __AVX2__ / __AVX512F__ (need e.g. /arch:AVX512).
// Every rcp intrinsic is followed by one Newton-Raphson step; see BENCHMARKS.md.
```

Cycle figures in the tables below are optimizer cost-model estimates, not
measured hardware counters. Validated input domain per preset is recorded in
each header comment (`// Domain: ...`) and in `src/config.py`.

Experimental (not wired into farm/CI): `src/meta_evolver.py` (meta-GP over
evolution hyperparameters), `src/pade_refiner.py` (rational Padé activations).
Stale pre-v6.3 headers are kept in `legacy_hpp/` for reference only.

<!-- BENCHMARKS_START -->
## Benchmarks — generated 2026-12-14T03:00:40Z

**Target:** AMD Ryzen 5 7600X / Zen 4 Native AVX-512. Cycle counts are optimizer estimates, not hardware counters. Measured native Zen 4 hardware results (ns/elem, speedup vs. `std::`, errors): [BENCHMARKS.md](BENCHMARKS.md).

| Preset | Best tier | Cycles (est.) | Max error |
| --- | --- | ---: | ---: |
| fast_exp | Balanced | 11.5 | 0.000556% |
| fast_gelu | High-Prec | 13.0 | 0.0105% |
| fast_silu | High-Prec | 14.5 | 2.87e-05% |
| fast_rsqrt | Balanced | 11.0 | 0.000288% |
| fast_sigmoid | High-Prec | 13.0 | 3.01e-05% |
| fast_atan2 | High-Prec | 13.0 | 1.17e-05 abs |
| fast_hypot | High-Prec | 14.5 | 0.00724 abs |
| fast_pow | High-Prec | 27.5 | 0.126 abs |
| fast_sin_cos | Balanced | 8.0 | 8.94e-08 abs |
| fast_cbrt | High-Prec | 14.0 | 3.53e-05% |
| fast_log | High-Prec | 14.0 | 0.000298% |
| fast_inv_sqrt_rsqrt | Balanced | 11.0 | 0.000265 abs |
| fast_exp_decay | Balanced | 12.0 | 4.35e-06 abs |
| fast_smoothstep_hermite | Ultra-Fast | 3.5 | 0 abs |
| fast_quat_slerp_approx | High-Prec | 16.5 | 0.000304 abs |
| fast_gravity_falloff | High-Prec | 17.5 | 4.63e-05 abs |
| fast_gaussian | Balanced | 7.0 | 0.0231 abs |
| fast_erf | Ultra-Fast | 5.0 | 0.0756 abs |
| fast_bessel_j0 | High-Prec | 21.5 | 0.013 abs |

Fastest native AVX-512 tiers on this machine (vs. the standard library): fast_bessel_j0 (Ultra-Fast) 216.4×, fast_gelu (Ultra-Fast) 139.7×, fast_erf (Ultra-Fast) 103.1×, fast_quat_slerp_approx (High-Prec) 80.5×, fast_atan2 (High-Prec) 76.2×.

### Native Zen 4 hardware results (measured, best tier per family)

| Family | Input domain | AVX-512 ns/elem (×std) | AVX2 ns/elem (×std) | Max abs err | Max rel % |
| --- | --- | ---: | ---: | ---: | ---: |
| fast_exp | src/config.py [-10, 0] with zero and negative near-zero edges | 0.115 (12×) | 0.132 (10.4×) | 4.09e-06 | 0.000551 |
| fast_gelu | src/config.py [-4, 4] with signed near-zero edges | 0.0568 (140×) | 0.0599 (133×) | 0.0222 | 966 |
| fast_silu | src/config.py [-6, 6] with signed near-zero edges | 0.0583 (24.2×) | 0.0608 (23.2×) | 0.143 | 1.43e+04 |
| fast_rsqrt | src/config.py log-grid [0.01, 1000] plus positive 0.0001 and 10000 edges | 0.0562 (1.29×) | 0.0693 (1.04×) | 0.000108 | 0.00029 |
| fast_sigmoid | src/config.py [-8, 8] with signed near-zero edges | 0.0606 (23×) | 0.0549 (25.4×) | 0.0787 | 7.87e+03 |
| fast_atan2 | src/config.py x,y in [-10, 10] including axes and origin | 0.151 (76.2×) | 0.208 (55.3×) | 1.17e-05 | 0.0134 |
| fast_hypot | src/config.py x,y in [-100, 100] including near-zero and large magnitudes | 0.0861 (19.8×) | 0.0961 (17.7×) | 0.0806 | 0.1 |
| fast_pow | src/config.py x in [0.1, 10], y in [-3, 3], positive bases and in-domain edge cases | 0.422 (19.8×) | 0.684 (12.2×) | 0.0223 | 0.00272 |
| fast_sin_cos | src/config.py x in [-pi, pi] with quadrant boundaries | 0.179 (71.6×) | 0.229 (56.2×) | 1.21e-07 | 0.00874 |
| fast_cbrt | src/config.py x in [1e-6, 1e6] on a log grid | 0.206 (69.1×) | 0.282 (50.5×) | 2.59e-05 | 2.96e-05 |
| fast_log | src/config.py x in [1e-6, 1e6] on a log grid | 0.145 (12.5×) | 0.223 (8.17×) | 6.17e-06 | 0.069 |
| fast_inv_sqrt_rsqrt | src/config.py x in [1e-4, 1e4] on a log grid | 0.116 (0.58×) | 0.136 (0.495×) | 0.00128 | 0.000263 |
| fast_exp_decay | src/config.py x in [0, 20] | 0.117 (12×) | 0.13 (10.8×) | 4.28e-06 | 0.000605 |
| fast_smoothstep_hermite | src/config.py x in [0, 1] | 0.0585 (0.971×) | 0.0546 (1.04×) | 7.6e-08 | 1.58e-05 |
| fast_quat_slerp_approx | src/config.py x,y in [0, 1] | 0.161 (80.5×) | 0.212 (61.1×) | 0.000304 | 8.3 |
| fast_gravity_falloff | src/config.py x in [0, 100] | 0.174 (0.501×) | 0.21 (0.415×) | 0.000374 | 4.66e-05 |
| fast_gaussian | src/config.py x in [-4, 4] | 0.0707 (20.4×) | 0.076 (19×) | 0.0584 | 877 |
| fast_erf | src/config.py x in [-4, 4] | 0.0713 (103×) | 0.0768 (95.8×) | 0.0756 | 16.5 |
| fast_bessel_j0 | src/config.py x in [0, 15] | 0.0886 (216×) | 0.116 (165×) | 0.013 | 662 |
<!-- BENCHMARKS_END -->
