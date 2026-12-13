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
## Benchmark results — generated 2026-12-13T13:06:35Z

**Target:** AMD Ryzen 5 7600X / Zen 4 Native AVX-512. Cycles are the optimizer's instruction-cost estimates, not measured hardware cycle counters.

### Hall of Fame

| Preset | Best tier | Cycles (optimizer estimate) | Mean error | Max error | Composite score |
| --- | --- | ---: | ---: | ---: | ---: |
| fast_exp | Balanced | 11.5 | 0.00018349725168496434% | 0.0005564317012966714% | 0.00027673086408789107 |
| fast_gelu | High-Prec | 13.0 | 0.004003072605631885 abs | 0.01049034297466278 abs | 0.005624890197889609 |
| fast_silu | High-Prec | 14.0 | 5.732305284534504e-06 abs | 2.7835369110107422e-05 abs | 1.1258071240927735e-05 |
| fast_rsqrt | Balanced | 11.0 | 0.00014545230081100056% | 0.00028833513677350216% | 0.00018117300980162595 |
| fast_sigmoid | High-Prec | 13.0 | 3.2850150479061994e-06 abs | 3.0100345611572266e-05 abs | 9.988847688822716e-06 |
| fast_atan2 | High-Prec | 13.0 | 7.277410662831244e-06 abs | 1.1682510375976562e-05 abs | 8.378685591117574e-06 |
| fast_hypot | High-Prec | 14.5 | 0.0010784293807707727 abs | 0.007238864898681641 abs | 0.0026185382602484895 |
| fast_pow | High-Prec | 27.5 | 0.0011348675158554687 abs | 0.12579345703125 abs | 0.032299514894704104 |
| fast_sin_cos | Balanced | 8.0 | 2.7878504975547e-08 abs | 1.1920928955078125e-07 abs | 5.071120111935556e-08 |
| fast_cbrt | High-Prec | 14.0 | 7.948065692841902e-06% | 3.532554907384064e-05% | 1.4792436538091587e-05 |
| fast_log | High-Prec | 14.0 | 2.0555509362387808e-05% | 0.00029799611367222216% | 8.99156604398464e-05 |
| fast_inv_sqrt_rsqrt | Balanced | 11.0 | 0.00014609901355879928% | 0.00026524397486778743% | 0.00017588525388604633 |
| fast_exp_decay | Balanced | 12.0 | 9.751467361600463e-08 abs | 4.708766937255859e-06 abs | 1.2503277395259683e-06 |
| fast_smoothstep_hermite | Ultra-Fast | 3.5 | 0.0 abs | 0.0 abs | 0.0 |
| fast_quat_slerp_approx | High-Prec | 16.5 | 0.00011913165685334752 abs | 0.0003039240837097168 abs | 0.00016532976356743983 |
| fast_gravity_falloff | High-Prec | 17.5 | 8.423112967199508e-06% | 4.627266189155932e-05% | 1.788550019828946e-05 |
| fast_gaussian | Balanced | 7.0 | 0.012838025250206934 abs | 0.023066096007823944 abs | 0.015395042939611187 |
| fast_erf | Ultra-Fast | 5.0 | 0.04645812224544227 abs | 0.07561701536178589 abs | 0.05374784552452817 |
| fast_bessel_j0 | High-Prec | 21.5 | 0.005119129981516291 abs | 0.012990593910217285 abs | 0.007086995963691539 |

Composite score = `0.75 × mean error + 0.25 × max error`; lower is better. Errors retain the unit reported by the benchmark.

### Open-source reference comparisons

| Preset | Current cycles (optimizer estimate) | Current mean error | Current max error | Free reference and published result | Source |
| --- | ---: | ---: | ---: | --- | --- |
| fast_atan2 | 13.0 | 7.277410662831244e-06 abs | 1.1682510375976562e-05 abs | CodeReview SE AVX approximation: about 0.0002 rad maximum absolute error; author reports under 0.1 degree | [CodeReview SE](https://codereview.stackexchange.com/questions/174617/avx-assembly-for-fast-atan2-approximation) |
| fast_atan2 | 13.0 | 7.277410662831244e-06 abs | 1.1682510375976562e-05 abs | mazzo.li vectorized atan2 auto_1: 0.000109283 degree maximum error; 8.29 cycles per element on Xeon W-2145 | [mazzo.li](https://mazzo.li/posts/vectorized-atan2.html) |
| fast_hypot | 14.5 | 0.0010784293807707727 abs | 0.007238864898681641 abs | Alpha-Max-Plus-Beta-Min: 2.41% mean and 3.96% maximum relative error for the optimum alpha/beta coefficients | [Alpha-max-plus-beta-min algorithm](https://en.wikipedia.org/wiki/Alpha_max_plus_beta_min_algorithm) |
| fast_pow | 27.5 | 0.0011348675158554687 abs | 0.12579345703125 abs | PJRC bit-hack: 4% to 8% error (legacy local claim; underlying PJRC source was not verified) | Legacy report entry; no matching PJRC source was verified |
| fast_pow | 27.5 | 0.0011348675158554687 abs | 0.12579345703125 abs | HXA7241 table approximation: mean error below 0.01%; maximum error below 0.02%; 8 KiB table at precision 11 | [HXA7241 source](https://github.com/hxa7241/powfast/blob/master/fast-pow-adjustable_hxa7241_2007.html) |
| fast_rsqrt | 11.0 | 0.00014545230081100056% | 0.00028833513677350216% | `_mm512_rsqrt14_ps` plus one Newton–Raphson step: initial intrinsic error below 0.006103515625%; ideal-arithmetic NR residual below 5.588049134520255e-7%; floating-point rounding is excluded | [VRSQRT14PS instruction reference](https://www.felixcloutier.com/x86/vrsqrt14ps) |
| fast_rsqrt | 11.0 | 0.00014545230081100056% | 0.00028833513677350216% | Local Quake-Plus fast_rsqrt kernel: 0.043% error at 9 optimizer cycles (legacy code comment; not an `_mm512_rsqrt14_ps` measurement) | [Local benchmark notes](bench/benchmark_py.py) |
| fast_exp | 11.5 | 0.00018349725168496434% | 0.0005564317012966714% | Fifth-order minimax polynomial: 0.001 to 0.002 absolute error (existing project reference claim) | Legacy report entry; coefficients and test domain were not recorded |
| fast_gelu | 13.0 | 0.004003072605631885 abs | 0.01049034297466278 abs | Fifth-order minimax polynomial: 0.001 to 0.002 absolute error (existing project reference claim) | Legacy report entry; coefficients and test domain were not recorded |
| fast_silu | 14.0 | 5.732305284534504e-06 abs | 2.7835369110107422e-05 abs | Fifth-order minimax polynomial: 0.001 to 0.002 absolute error (existing project reference claim) | Legacy report entry; coefficients and test domain were not recorded |
| fast_sigmoid | 13.0 | 3.2850150479061994e-06 abs | 3.0100345611572266e-05 abs | Fifth-order minimax polynomial: 0.001 to 0.002 absolute error (existing project reference claim) | Legacy report entry; coefficients and test domain were not recorded |
| fast_exp | 11.5 | 0.00018349725168496434% | 0.0005564317012966714% | SLEEF single-precision math: up to 1 ULP maximum error for supported accurate functions; no per-function cycle figure quoted here | [SLEEF accuracy and benchmark documentation](https://sleef.org/) |
| fast_gelu | 13.0 | 0.004003072605631885 abs | 0.01049034297466278 abs | SLEEF single-precision math: up to 1 ULP maximum error for supported accurate functions; no per-function cycle figure quoted here | [SLEEF accuracy and benchmark documentation](https://sleef.org/) |
| fast_silu | 14.0 | 5.732305284534504e-06 abs | 2.7835369110107422e-05 abs | SLEEF single-precision math: up to 1 ULP maximum error for supported accurate functions; no per-function cycle figure quoted here | [SLEEF accuracy and benchmark documentation](https://sleef.org/) |
| fast_sigmoid | 13.0 | 3.2850150479061994e-06 abs | 3.0100345611572266e-05 abs | SLEEF single-precision math: up to 1 ULP maximum error for supported accurate functions; no per-function cycle figure quoted here | [SLEEF accuracy and benchmark documentation](https://sleef.org/) |

Reference figures retain their original domain and measurement qualifiers; published cycle counts are included only where the cited source reports them. The 4% to 8% PJRC claim and the fifth-order minimax ranges are legacy report entries without verified source coefficients or test domains. The rsqrt Newton–Raphson bound is for ideal arithmetic and excludes floating-point rounding. SLEEF's published accuracy bounds apply to supported accurate-function variants, and its benchmark documentation uses a separate Intel Core i7-6700 setup.
<!-- BENCHMARKS_END -->
