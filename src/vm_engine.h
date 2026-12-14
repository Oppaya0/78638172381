#pragma once
// Public C ABI for the VM engine DLL (src/vm_engine.cpp).
// Program layout: prog_len instructions x 5 int32 (op, dst, a1, a2, a3);
// consts holds NUM_CONSTS (6) float constants; see src/vm_core.py.
#include <cstdint>

#if defined(VM_ENGINE_BUILDING_DLL)
#define VM_ENGINE_API __declspec(dllexport)
#elif defined(_WIN32)
#define VM_ENGINE_API __declspec(dllimport)
#else
#define VM_ENGINE_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

// Evaluate n points. If is_pair != 0, writes out[i] = r0 and out[n+i] = r1;
// otherwise out[i] = r0. Returns 1 on success, 0 on invalid/non-finite.
VM_ENGINE_API int eval_batch(
    const int32_t* prog, int prog_len, const float* consts,
    const float* X, const float* Y, float* out, int n, int is_pair);

// Runs the exam over n points; writes mean/max error (relative % unless
// use_abs_error != 0). On invalid/non-finite, both outputs = +infinity.
VM_ENGINE_API void run_exam(
    const int32_t* prog, int prog_len, const float* consts,
    const float* X, const float* Y, const float* Z_val,
    int n, int is_pair, int use_abs_error, double* out_mean, double* out_max);

#ifdef __cplusplus
} // extern "C"
#endif
