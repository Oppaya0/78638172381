# Fast-Math & Physics Kernel Crafter — Benchmarks

**Generated:** 2026-12-13T14:16:10Z

## Benchmark results — generated 2026-12-13T14:16:10Z

**Target:** AMD Ryzen 5 7600X / Zen 4 Native AVX-512. Cycles are the optimizer's instruction-cost estimates, not measured hardware cycle counters.

### Hall of Fame (theoretical optimizer estimates — not measured hardware results; see the native table below)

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

## Native Zen 4 benchmark

### Native Zen 4 hardware results (measured)

| Family | Input domain | std ns/elem | AVX2 ns/elem (×std) | AVX-512 ns/elem (×std) | Best tier | Mean abs err | Max abs err | Max rel % |
| --- | --- | ---: | ---: | ---: | --- | ---: | ---: | ---: |
| fast_exp | src/config.py [-10, 0] with zero and negative near-zero edges | 1.36 | 0.132 (10.3×) | 0.146 (9.31×) | Balanced | 2.3e-07 | 4.09e-06 | 0.000551 |
| fast_gelu | src/config.py [-4, 4] with signed near-zero edges | 11.1 | 0.165 (67.1×) | 0.165 (67.2×) | Balanced | 0.00834 | 0.0222 | 966 |
| fast_silu | src/config.py [-6, 6] with signed near-zero edges | 2.51 | 0.165 (15.2×) | 0.116 (21.6×) | Ultra-Fast | 0.00869 | 0.0213 | 102 |
| fast_rsqrt | src/config.py log-grid [0.01, 1000] plus positive 0.0001 and 10000 edges | 0.531 | 0.0721 (7.36×) | 0.0828 (6.41×) | Balanced | 2.61e-06 | 0.000108 | 0.00029 |
| fast_sigmoid | src/config.py [-8, 8] with signed near-zero edges | 1.8 | 0.167 (10.7×) | 0.131 (13.7×) | Ultra-Fast | 0.000366 | 0.00247 | 100 |
| fast_atan2 | src/config.py x,y in [-10, 10] including axes and origin | 13.7 | 0.315 (43.6×) | 0.177 (77.5×) | High-Prec | 7.26e-06 | 1.17e-05 | 0.0134 |
| fast_hypot | src/config.py x,y in [-100, 100] including near-zero and large magnitudes | 1.92 | 0.282 (6.82×) | 0.166 (11.6×) | High-Prec | 8.49e-06 | 5.64e-05 | 5.9e-05 |
| fast_pow | src/config.py x in [0.1, 10], y in [-3, 3], positive bases and in-domain edge cases | 9.82 | 0.847 (11.6×) | 0.538 (18.3×) | High-Prec | 0.000204 | 0.0223 | 0.00272 |
| fast_sin_cos | src/config.py x in [-pi, pi] with quadrant boundaries | 9.28 | 0.266 (35×) | 0.186 (50×) | Balanced | 3.22e-08 | 1.21e-07 | 0.00874 |
| fast_cbrt | src/config.py x in [1e-6, 1e6] on a log grid | 15.8 | 0.289 (54.7×) | 0.216 (73.3×) | High-Prec | 1.03e-06 | 2.59e-05 | 2.96e-05 |
| fast_log | src/config.py x in [1e-6, 1e6] on a log grid | 2.89 | 0.327 (8.83×) | 0.153 (18.9×) | High-Prec | 2.18e-06 | 6.17e-06 | 0.069 |
| fast_inv_sqrt_rsqrt | src/config.py x in [1e-4, 1e4] on a log grid | 0.519 | 0.132 (3.94×) | 0.119 (4.35×) | High-Prec | 1.64e-05 | 0.00128 | 0.000263 |
| fast_exp_decay | src/config.py x in [0, 20] | 1.8 | 0.135 (13.3×) | 0.123 (14.6×) | Balanced | 9.83e-08 | 4.61e-06 | 0.000759 |
| fast_smoothstep_hermite | src/config.py x in [0, 1] | 0.293 | 0.0548 (5.34×) | 0.0602 (4.87×) | Ultra-Fast | 1.42e-08 | 7.6e-08 | 1.58e-05 |
| fast_quat_slerp_approx | src/config.py x,y in [0, 1] | 19.2 | 0.311 (61.8×) | 0.191 (101×) | High-Prec | 0.000119 | 0.000304 | 8.3 |
| fast_gravity_falloff | src/config.py x in [0, 100] | 0.717 | 0.251 (2.85×) | 0.175 (4.1×) | High-Prec | 2.15e-08 | 0.000374 | 4.66e-05 |
| fast_gaussian | src/config.py x in [-4, 4] | 1.33 | 0.0773 (17.1×) | 0.0717 (18.5×) | Ultra-Fast | 0.0189 | 0.0584 | 877 |
| fast_erf | src/config.py x in [-4, 4] | 8.65 | 0.131 (66×) | 0.113 (76.7×) | Ultra-Fast | 0.0464 | 0.0756 | 16.5 |
| fast_bessel_j0 | src/config.py x in [0, 15] | 21.4 | 0.128 (167×) | 0.0888 (241×) | High-Prec | 0.00512 | 0.013 | 662 |

Compiler: `Clang 23.1.7 (https://github.com/llvm/llvm-project 6532c21545b74e8dbc62183785d397da73e2442e)`. Timings are median ns/elem over 1,048,576 elements (1 warmup + 3 measured passes); errors are against double-precision reference formulas. Full per-tier rows: [`bench/native_bench_results.json`](./bench/native_bench_results.json).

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

Refresh this report and the README chart with `python scripts/generate_report.py`. The native Zen 4 table above is rendered directly from `bench/native_bench_results.json` (Clang is the primary benchmark compiler — see `bench/run_bench.ps1`); regenerate it with `.\bench\run_bench.ps1 -Compiler Clang`. The Hall-of-Fame figures earlier in this file are theoretical optimizer estimates and are kept separate from the measured hardware results. Chart generation requires Pillow (`python -m pip install pillow`).
