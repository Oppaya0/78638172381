# Project: Fast-Math & Physics Kernel Crafter (v6.3)

- **Target Hardware:** AMD Ryzen 5 7600X (Zen 4, native AVX-512, 6C/12T).
- **VM Architecture:** 6 registers (`r0..r3` R/W, `r4 = x` RO, `r5 = y` RO), 6 constants (`c0..c5` at indices `6..11`), 25 opcodes (`0..24`, including `OP_FMA = 5`, `OP_SEL_LT = 17` where `dst = (src1 < 0.0f) ? src2 : src3`, and `OP_ATAN2 = 24`).
- **Numba / SciPy Rules:** Keep `@njit` kernels allocation-free (`fastmath=False` where bit-casts `f2i`/`i2f` are used). Never mutate IEEE-754 sign mask `0x80000000` (`c5`) in 2D mode.
- **C++ / SIMD Codegen Rules:**
  - Always emit negative zero as `-0.0f` (never `-0f`).
  - Always follow `_mm256_rcp_ps` and `_mm512_rcp14_ps` with one Newton-Raphson refinement step (`_e * (2.0f - x * _e)`).
  - Map `OP_SEL_LT` to `_mm256_blendv_ps(a3, a2, a1)` in AVX2 and `_mm512_mask_blend_ps(_mm512_movepi32_mask(_mm512_castps_si512(a1)), a3, a2)` in AVX-512.
