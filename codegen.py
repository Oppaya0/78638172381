import numpy as np
from config import PROG_LEN, NUM_REGS, IS_2D
from isa import (
    OP_NOP, OP_MOV, OP_ADD, OP_SUB, OP_MUL, OP_FMA, OP_RCP, OP_MAX0, OP_ABS,
    OP_MIN, OP_MAX, OP_BIT_MAGIC, OP_BIT_XOR, OP_BIT_AND, OP_SHR1, OP_CVT_F2I, OP_CVT_I2F,
    OP_SEL_LT
)

def _fmt_f32(val: float) -> str:
    value = np.float32(val)
    bits = np.array([value], dtype=np.float32).view(np.uint32)[0]
    if bits == 0x80000000:
        return "-0.0f"
    text = format(float(value), ".9g")
    if "." not in text and "e" not in text.lower():
        text += ".0"
    return f"{text}f"

def _collect_usage(prog: np.ndarray):
    used_consts = set()
    used_regs = set()
    has_bits = False
    has_rcp = False
    for i in range(PROG_LEN):
        op = prog[i, 0]
        if op == OP_NOP:
            continue
        if op == OP_RCP:
            has_rcp = True
        if op in (OP_BIT_MAGIC, OP_BIT_XOR, OP_BIT_AND, OP_SHR1, OP_CVT_F2I, OP_CVT_I2F):
            has_bits = True
        used_regs.add(prog[i, 1])
        for p in (2, 3, 4):
            val = prog[i, p]
            if val < NUM_REGS:
                used_regs.add(val)
            else:
                used_consts.add(val - NUM_REGS)
    return used_regs, used_consts, has_bits, has_rcp

def _emit_body(prog: np.ndarray, consts: np.ndarray, used_regs: set, used_consts: set, has_bits: bool, has_rcp: bool, mode: str) -> list:
    def arg_name(idx: int) -> str:
        if idx == 4: return "x"
        if idx == 5: return "y"
        return f"r{idx}" if idx < NUM_REGS else f"c{idx - NUM_REGS}"

    lines = []
    if mode == "scalar":
        lines.append("    float r0 = x;")
        for r in sorted(used_regs):
            if r not in (0, 4, 5): lines.append(f"    float r{r} = 0.0f;")
        for c in sorted(used_consts):
            hex_b = f"0x{np.array([consts[c]], dtype=np.float32).view(np.uint32)[0]:08x}"
            lines.append(f"    const float c{c} = {_fmt_f32(consts[c])}; // {hex_b}")
        if has_bits:
            lines.append("    int32_t ia, ib, ir;")
    elif mode == "avx2":
        lines.append("    __m256 r0 = x;")
        for r in sorted(used_regs):
            if r not in (0, 4, 5): lines.append(f"    __m256 r{r} = _mm256_setzero_ps();")
        for c in sorted(used_consts):
            lines.append(f"    const __m256 c{c} = _mm256_set1_ps({_fmt_f32(consts[c])});")
        if has_rcp:
            lines.append("    const __m256 two = _mm256_set1_ps(2.0f);")
    else:
        lines.append("    __m512 r0 = x;")
        for r in sorted(used_regs):
            if r not in (0, 4, 5): lines.append(f"    __m512 r{r} = _mm512_setzero_ps();")
        for c in sorted(used_consts):
            lines.append(f"    const __m512 c{c} = _mm512_set1_ps({_fmt_f32(consts[c])});")
        if has_rcp:
            lines.append("    const __m512 two = _mm512_set1_ps(2.0f);")

    p = "_mm256" if mode == "avx2" else "_mm512"
    bits_t = "si256" if mode == "avx2" else "si512"
    rcp_fn = "_mm256_rcp_ps" if mode == "avx2" else "_mm512_rcp14_ps"

    for i in range(PROG_LEN):
        op = prog[i, 0]
        if op == OP_NOP: continue
        dst, a1, a2, a3 = f"r{prog[i, 1]}", arg_name(prog[i, 2]), arg_name(prog[i, 3]), arg_name(prog[i, 4])

        if mode == "scalar":
            if op == OP_MOV: lines.append(f"    {dst} = {a1};")
            elif op == OP_ADD: lines.append(f"    {dst} = {a1} + {a2};")
            elif op == OP_SUB: lines.append(f"    {dst} = {a1} - {a2};")
            elif op == OP_MUL: lines.append(f"    {dst} = {a1} * {a2};")
            elif op == OP_FMA: lines.append(f"    {dst} = {a1} * {a2} + {a3};")
            elif op == OP_SEL_LT: lines.append(f"    {dst} = ({a1} < 0.0f) ? {a2} : {a3};")
            elif op == OP_RCP: lines.append(f"    {dst} = 1.0f / {a1};")
            elif op == OP_MAX0: lines.append(f"    {dst} = {a1} > 0.0f ? {a1} : 0.0f;")
            elif op == OP_ABS: lines.append(f"    {dst} = std::fabs({a1});")
            elif op == OP_MIN: lines.append(f"    {dst} = std::fmin({a1}, {a2});")
            elif op == OP_MAX: lines.append(f"    {dst} = std::fmax({a1}, {a2});")
            elif op == OP_BIT_MAGIC: lines.append(f"    std::memcpy(&ia, &{a1}, 4); std::memcpy(&ib, &{a2}, 4); ir = ib - (ia >> 1); std::memcpy(&{dst}, &ir, 4);")
            elif op == OP_BIT_XOR: lines.append(f"    std::memcpy(&ia, &{a1}, 4); std::memcpy(&ib, &{a2}, 4); ir = ia ^ ib; std::memcpy(&{dst}, &ir, 4);")
            elif op == OP_BIT_AND: lines.append(f"    std::memcpy(&ia, &{a1}, 4); std::memcpy(&ib, &{a2}, 4); ir = ia & ib; std::memcpy(&{dst}, &ir, 4);")
            elif op == OP_SHR1: lines.append(f"    std::memcpy(&ia, &{a1}, 4); ir = ia >> 1; std::memcpy(&{dst}, &ir, 4);")
            elif op == OP_CVT_F2I: lines.append(f"    ir = static_cast<int32_t>({a1}); std::memcpy(&{dst}, &ir, 4);")
            elif op == OP_CVT_I2F: lines.append(f"    std::memcpy(&ia, &{a1}, 4); {dst} = static_cast<float>(ia);")
        else:
            if op == OP_MOV: lines.append(f"    {dst} = {a1};")
            elif op == OP_ADD: lines.append(f"    {dst} = {p}_add_ps({a1}, {a2});")
            elif op == OP_SUB: lines.append(f"    {dst} = {p}_sub_ps({a1}, {a2});")
            elif op == OP_MUL: lines.append(f"    {dst} = {p}_mul_ps({a1}, {a2});")
            elif op == OP_FMA: lines.append(f"    {dst} = {p}_fmadd_ps({a1}, {a2}, {a3});")
            elif op == OP_SEL_LT:
                if mode == "avx2":
                    lines.append(f"    {dst} = _mm256_blendv_ps({a3}, {a2}, {a1});")
                else:
                    lines.append(f"    {dst} = _mm512_mask_blend_ps(_mm512_movepi32_mask(_mm512_castps_si512({a1})), {a3}, {a2});")
            elif op == OP_RCP:
                lines.append(f"    {{ auto _e = {rcp_fn}({a1}); {dst} = {p}_mul_ps(_e, {p}_fnmadd_ps({a1}, _e, two)); }}")
            elif op == OP_MAX0: lines.append(f"    {dst} = {p}_max_ps({a1}, {p}_setzero_ps());")
            elif op == OP_ABS:
                lines.append(f"    {dst} = _mm512_abs_ps({a1});" if mode == "avx512" else f"    {dst} = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), {a1});")
            elif op == OP_MIN: lines.append(f"    {dst} = {p}_min_ps({a1}, {a2});")
            elif op == OP_MAX: lines.append(f"    {dst} = {p}_max_ps({a1}, {a2});")
            elif op == OP_BIT_MAGIC: lines.append(f"    {dst} = {p}_cast{bits_t}_ps({p}_sub_epi32({p}_castps_{bits_t}({a2}), {p}_srai_epi32({p}_castps_{bits_t}({a1}), 1)));")
            elif op == OP_BIT_XOR: lines.append(f"    {dst} = {p}_xor_ps({a1}, {a2});")
            elif op == OP_BIT_AND: lines.append(f"    {dst} = {p}_and_ps({a1}, {a2});")
            elif op == OP_SHR1: lines.append(f"    {dst} = {p}_cast{bits_t}_ps({p}_srai_epi32({p}_castps_{bits_t}({a1}), 1));")
            elif op == OP_CVT_F2I: lines.append(f"    {dst} = {p}_cast{bits_t}_ps({p}_cvtps_epi32({a1}));")
            elif op == OP_CVT_I2F: lines.append(f"    {dst} = {p}_cvtepi32_ps({p}_castps_{bits_t}({a1}));")

    lines.append("    return r0;\n}")
    return lines

def generate_cpp_header(prog: np.ndarray, consts: np.ndarray, func_name: str) -> str:
    used_regs, used_consts, has_bits, has_rcp = _collect_usage(prog)
    sig_sc = "float x, float y" if IS_2D else "float x"
    sig_256 = "__m256 x, __m256 y" if IS_2D else "__m256 x"
    sig_512 = "__m512 x, __m512 y" if IS_2D else "__m512 x"

    sc = [f"inline float {func_name}_scalar({sig_sc}) noexcept {{"] + _emit_body(prog, consts, used_regs, used_consts, has_bits, has_rcp, "scalar")
    avx2 = [f"#if defined(__AVX2__)\ninline __m256 {func_name}_avx2({sig_256}) noexcept {{"] + _emit_body(prog, consts, used_regs, used_consts, has_bits, has_rcp, "avx2") + ["#endif"]
    avx512 = [f"#if defined(__AVX512F__)\ninline __m512 {func_name}_avx512({sig_512}) noexcept {{"] + _emit_body(prog, consts, used_regs, used_consts, has_bits, has_rcp, "avx512") + ["#endif"]

    return "\n".join(sc) + "\n\n" + "\n".join(avx2) + "\n\n" + "\n".join(avx512)
