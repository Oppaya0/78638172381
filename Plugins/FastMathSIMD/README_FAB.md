# FastMath SIMD — Fab submission notes

## Product summary

FastMath SIMD is a Win64 Unreal Engine 5 runtime plugin exposing batched Blueprint
math functions backed by generated scalar, AVX2, and AVX-512 kernels. Runtime
dispatch checks CPU support and OS-managed YMM/ZMM state before selecting an ISA;
unsupported modes are never selected automatically. A scalar implementation is
always available.

## Included functions

- `BatchSinCos`, `BatchAtan2`, `BatchDistance2D`, and `BatchNormalize2D`
- `BatchDistance3D`, `BatchNormalize3D`, `BatchExpDecay`, and `BatchSmoothstep`
- `BatchQuatSlerp` and `BatchGravityFalloff`
- `BatchExp`, `BatchLog`, `BatchPow`, and `BatchCbrt`
- `BatchSigmoid`, `BatchSiLU`, and `BatchGELU`
- `GetActiveSIMDInstructionSet`

Batch inputs are `TArray<float>` values. Binary operations require matching
input lengths. Normalize maps a zero vector to `(0, 0)`. Fast approximations
have operation-specific accuracy and input-domain limits; compare their error
characteristics with the reference benchmark before using them where strict
mathematical accuracy is required.

The 3D vector operations use structure-of-arrays inputs (`X`, `Y`, `Z`) and
return structure-of-arrays results; normalization maps zero vectors to zero.
`BatchExpDecay` takes per-element current, target, rate, and delta-time arrays,
clamps each rate-times-delta-time product to `[0, 20]`, and applies the
frame-rate-independent exponential interpolation. `BatchSmoothstep` supports
clamped cubic Hermite interpolation and the optional quintic smootherstep.
`BatchQuatSlerp` expects unit quaternion component arrays and takes the shortest
hemisphere path. `BatchGravityFalloff` accepts squared distances and a strictly
positive softening epsilon.

The generated `Log` kernel expects positive finite values, and the generated
`Pow` kernel is intended for positive finite bases. `Exp`, `Cbrt`, and the
activation kernels are approximations; validate the value range and error
requirements of the consuming project. `BatchAtan2` follows the usual
`atan2(Y, X)` argument order.

## Compatibility and packaging

- Unreal Engine 5, C++20, Win64.
- The runtime module loads in `PreDefault`.
- The scalar, AVX2, and AVX-512 translation units are built separately. Runtime
  dispatch will use AVX-512 only when both the processor and OS state support
  it, and will otherwise fall back to AVX2 or scalar.
- The standalone validation sources are in `Tests/`; they do not depend on an
  Unreal Engine installation.
- The generated kernel headers are bundled in
  `Source/FastMathSIMD/Private/Kernels/`.

## Validation

From a Visual Studio x64 developer PowerShell prompt, run:

```powershell
.\Tests\run_plugin_test.ps1
```

The script compiles each translation unit with `/O2 /W4 /WX`, uses the
appropriate ISA switch only for the matching SIMD translation unit, and runs an
unaligned odd-sized buffer test (`N = 100003`) plus a standard-math
head-to-head benchmark. It reports maximum absolute and relative error for
AVX-512, AVX2, and scalar dispatch, and checks the requested distance,
activation, interpolation, quaternion, and gravity error limits.

The `.uplugin` descriptor and README are submission materials, not a claim of
Epic Games endorsement or Fab acceptance. Confirm current Fab packaging,
trademark, and marketplace requirements before publishing.
