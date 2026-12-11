# Fast-Math & Physics Kernel Crafter — v6.2 Benchmarks & SOTA Comparison

**Generated:** 2026-12-11T01:24:50Z
**Target architecture:** AMD Ryzen 5 7600X / Zen 4 Native AVX-512 / Zero-LUT

## 1. Current Hall-of-Fame Scores (v6.2)

| Preset | Best tier | Estimated cycles | Mean error | Max error | Composite score |
| --- | --- | ---: | ---: | ---: | ---: |
| fast_atan2 | Balanced | 11 | 0.0261253 | 0.0590615 | 0.0343594 |
| fast_hypot | Balanced | 10.5 | 0.0285873 | 0.0806351 | 0.0415992 |
| fast_pow | Balanced | 11.5 | 0.777023 | 64.8575 | 16.7971 |

Composite score = `0.75 × mean error + 0.25 × max error`; the lowest-scoring valid tier is shown for each preset.

## 2. Head-to-Head vs. Best Open-Source / Free Alternatives

| Preset | Current v6.2 best record | Free alternative | Reference error | Reference cycles | Notes |
| --- | --- | --- | --- | --- | --- |
| fast_atan2 | Balanced; 11 cyc; mean 0.0261253; max 0.0590615; composite 0.0343594 | CodeReview SE 7th-order AVX polynomial | ~0.004 rad max | ~20 cyc | — |
| fast_atan2 | Balanced; 11 cyc; mean 0.0261253; max 0.0590615; composite 0.0343594 | mazzo.li Hastings polynomial | ~0.00017 rad max | ~22 cyc | — |
| fast_hypot | Balanced; 10.5 cyc; mean 0.0285873; max 0.0806351; composite 0.0415992 | Alpha-Max-Plus-Beta-Min | 3.96% max | Not specified | 0 divisions |
| fast_hypot | Balanced; 10.5 cyc; mean 0.0285873; max 0.0806351; composite 0.0415992 | 2-region Alpha-Max | ~1.0% max | Not specified | — |
| fast_pow | Balanced; 11.5 cyc; mean 0.777023; max 64.8575; composite 16.7971 | PJRC bit-hack | 4–8% error | Not specified | — |
| fast_pow | Balanced; 11.5 cyc; mean 0.777023; max 64.8575; composite 16.7971 | HXA7241 LUT | 0.02% max | Not specified | Requires an 8 KB L1 LUT |
| fast_rsqrt | — | `_mm512_rsqrt14_ps` + 1 Newton–Raphson step | 0.0437% max | ~9 cyc | — |
| fast_silu | — | 5th-order minimax polynomial | 0.001–0.002 absolute | Not specified | — |
| fast_silu | — | SLEEF | 1–3.5 ULP | ~25–40 cyc | — |
| fast_gelu | — | 5th-order minimax polynomial | 0.001–0.002 absolute | Not specified | — |
| fast_gelu | — | SLEEF | 1–3.5 ULP | ~25–40 cyc | — |
| fast_sigmoid | — | 5th-order minimax polynomial | 0.001–0.002 absolute | Not specified | — |
| fast_sigmoid | — | SLEEF | 1–3.5 ULP | ~25–40 cyc | — |

Current errors and reference errors use the conventions stated for each benchmark; units can differ by function. Alternative figures are reference values supplied for comparison, not measurements made by this report.

## 3. Next Milestones / Roadmap

## Next Block / Upcoming Targets

- [ ] v6.3+: `fast_sin_cos`
- [ ] v6.3+: `fast_cbrt`
- [ ] v6.3+: `fast_log`
- [ ] Native C++ AVX-512 throughput microbenchmarks
