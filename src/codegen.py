import numpy as np
import re
from .config import PROG_LEN, NUM_REGS, IS_2D, IS_PAIR
from .isa import (
    OP_NOP, OP_MOV, OP_ADD, OP_SUB, OP_MUL, OP_FMA, OP_RCP, OP_MAX0, OP_ABS,
    OP_MIN, OP_MAX, OP_BIT_MAGIC, OP_BIT_XOR, OP_BIT_AND, OP_SHR1, OP_CVT_F2I, OP_CVT_I2F,
    OP_SEL_LT, OP_FREXP_EXP, OP_FREXP_MANT, OP_LDEXP, OP_ROUND_INT, OP_SINCOS,
    OP_CBRT_SEED, OP_ATAN2
)

_INTEGER_FLOAT_LITERAL = re.compile(r"(?<![\w.+-])(?P<sign>[+-]?)(?P<integer>\d+)[fF]\b")
_FUNCTION_SIGNATURE = re.compile(r"^\s*inline\s+(?P<type>float|__m256|__m512)\s+\w+\(")
_DIRECT_RCP_ASSIGNMENT = re.compile(
    r"^(?P<indent>\s*)(?P<dst>r\d+)\s*=\s*"
    r"(?P<intrinsic>_mm256_rcp_ps|_mm512_rcp14_ps)\((?P<src>[^()]*)\);\s*$"
)
_FINITE_GUARD_MARKER = "    // Clamp exponent-all-ones return values to signed max finite."


def _fmt_f32(val: float) -> str:
    value = np.float32(val)
    if not np.isfinite(value):
        raise ValueError(f"Cannot emit a non-finite C++ float literal: {val!r}")
    bits = np.array([value], dtype=np.float32).view(np.uint32)[0]
    if bits == 0x80000000:
        return "-0.0f"
    text = format(float(value), ".9g")
    if "." not in text and "e" not in text.lower():
        text += ".0"
    return f"{text}f"


def _emit_finite_bit_result(mode: str, dst: str, bits_expr: str, prelude=()) -> list:
    if mode == "scalar":
        return [
            "    {",
            *[f"        {line}" for line in prelude],
            f"        std::uint32_t _bits = {bits_expr};",
            "        if ((_bits & 0x7f800000u) == 0x7f800000u)",
            "            _bits = (_bits & 0x80000000u) | 0x7f7fffffu;",
            f"        std::memcpy(&{dst}, &_bits, sizeof(_bits));",
            "    }",
        ]

    if mode == "avx2":
        prefix = "_mm256"
        suffix = "256"
        clamp = (
            "        auto _bad = _mm256_cmpeq_epi32("
            "   _mm256_and_si256(_bits, _mm256_set1_epi32(0x7f800000)), "
            "   _mm256_set1_epi32(0x7f800000));",
            "        auto _finite = _mm256_or_si256("
            "   _mm256_and_si256(_bits, _mm256_set1_epi32(-2147483647 - 1)), "
            "   _mm256_set1_epi32(0x7f7fffff));",
            "        _bits = _mm256_blendv_epi8(_bits, _finite, _bad);",
        )
    else:
        prefix = "_mm512"
        suffix = "512"
        clamp = (
            "        auto _bad = _mm512_cmpeq_epi32_mask("
            "   _mm512_and_si512(_bits, _mm512_set1_epi32(0x7f800000)), "
            "   _mm512_set1_epi32(0x7f800000));",
            "        auto _finite = _mm512_or_si512("
            "   _mm512_and_si512(_bits, _mm512_set1_epi32(-2147483647 - 1)), "
            "   _mm512_set1_epi32(0x7f7fffff));",
            "        _bits = _mm512_mask_blend_epi32(_bad, _bits, _finite);",
        )
    cast = f"{prefix}_castsi{suffix}_ps"
    return [
        "    {",
        f"        auto _bits = {bits_expr};",
        *clamp,
        f"        {dst} = {cast}(_bits);",
        "    }",
    ]


def _emit_sincos(mode: str, value: str) -> list:
    if mode == "scalar":
        return [
            "    {",
            f"        const int _q = static_cast<int>(std::nearbyint({value} * 0.63661977236758134308f));",
            f"        const float _r = {value} - static_cast<float>(_q) * 1.57079632679489661923f;",
            "        const float _z = _r * _r;",
            "        const float _s = _r * (1.0f + _z * (-0.16666666666666666667f + _z * (0.00833333333333333333f + _z * (-0.00019841269841269841f + _z * 0.00000275573192239859f))));",
            "        const float _c = 1.0f + _z * (-0.5f + _z * (0.04166666666666666667f + _z * (-0.00138888888888888889f + _z * 0.00002480158730158730f)));",
            "        switch (static_cast<unsigned>(_q) & 3u) {",
            "        case 0u: r0 = _s; r1 = _c; break;",
            "        case 1u: r0 = _c; r1 = -_s; break;",
            "        case 2u: r0 = -_s; r1 = -_c; break;",
            "        default: r0 = -_c; r1 = _s; break;",
            "        }",
            "    }",
        ]

    lanes = "256" if mode == "avx2" else "512"
    prefix = f"_mm{lanes}"
    if mode == "avx2":
        return [
            "    {",
            f"        const __m256 _q = _mm256_round_ps(_mm256_mul_ps({value}, _mm256_set1_ps(0.63661977236758134308f)), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);",
            "        const __m256i _qi = _mm256_cvtps_epi32(_q);",
            f"        const __m256 _r = _mm256_fnmadd_ps(_q, _mm256_set1_ps(1.57079632679489661923f), {value});",
            "        const __m256 _z = _mm256_mul_ps(_r, _r);",
            "        __m256 _s = _mm256_fmadd_ps(_z, _mm256_set1_ps(0.00000275573192239859f), _mm256_set1_ps(-0.00019841269841269841f));",
            "        _s = _mm256_fmadd_ps(_s, _z, _mm256_set1_ps(0.00833333333333333333f));",
            "        _s = _mm256_fmadd_ps(_s, _z, _mm256_set1_ps(-0.16666666666666666667f));",
            "        _s = _mm256_fmadd_ps(_s, _z, _mm256_set1_ps(1.0f));",
            "        _s = _mm256_mul_ps(_s, _r);",
            "        __m256 _c = _mm256_fmadd_ps(_z, _mm256_set1_ps(0.00002480158730158730f), _mm256_set1_ps(-0.00138888888888888889f));",
            "        _c = _mm256_fmadd_ps(_c, _z, _mm256_set1_ps(0.04166666666666666667f));",
            "        _c = _mm256_fmadd_ps(_c, _z, _mm256_set1_ps(-0.5f));",
            "        _c = _mm256_fmadd_ps(_c, _z, _mm256_set1_ps(1.0f));",
            "        const __m256i _qmod = _mm256_and_si256(_qi, _mm256_set1_epi32(3));",
            "        const __m256i _swap_bits = _mm256_slli_epi32(_qmod, 31);",
            "        const __m256 _swap = _mm256_castsi256_ps(_swap_bits);",
            "        const __m256i _sin_sign = _mm256_slli_epi32(_mm256_and_si256(_qmod, _mm256_set1_epi32(2)), 30);",
            "        const __m256i _cos_sign = _mm256_slli_epi32(_mm256_and_si256(_mm256_xor_si256(_qmod, _mm256_srli_epi32(_qmod, 1)), _mm256_set1_epi32(1)), 31);",
            "        __m256 _sin = _mm256_xor_ps(_mm256_blendv_ps(_s, _c, _swap), _mm256_castsi256_ps(_sin_sign));",
            "        __m256 _cos = _mm256_xor_ps(_mm256_blendv_ps(_c, _s, _swap), _mm256_castsi256_ps(_cos_sign));",
            "        r0 = _sin; r1 = _cos;",
            "    }",
        ]

    return [
        "    {",
        f"        const __m512 _q = _mm512_roundscale_ps(_mm512_mul_ps({value}, _mm512_set1_ps(0.63661977236758134308f)), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);",
        "        const __m512i _qi = _mm512_cvtps_epi32(_q);",
        f"        const __m512 _r = _mm512_fnmadd_ps(_q, _mm512_set1_ps(1.57079632679489661923f), {value});",
        "        const __m512 _z = _mm512_mul_ps(_r, _r);",
        "        __m512 _s = _mm512_fmadd_ps(_z, _mm512_set1_ps(0.00000275573192239859f), _mm512_set1_ps(-0.00019841269841269841f));",
        "        _s = _mm512_fmadd_ps(_s, _z, _mm512_set1_ps(0.00833333333333333333f));",
        "        _s = _mm512_fmadd_ps(_s, _z, _mm512_set1_ps(-0.16666666666666666667f));",
        "        _s = _mm512_fmadd_ps(_s, _z, _mm512_set1_ps(1.0f));",
        "        _s = _mm512_mul_ps(_s, _r);",
        "        __m512 _c = _mm512_fmadd_ps(_z, _mm512_set1_ps(0.00002480158730158730f), _mm512_set1_ps(-0.00138888888888888889f));",
        "        _c = _mm512_fmadd_ps(_c, _z, _mm512_set1_ps(0.04166666666666666667f));",
        "        _c = _mm512_fmadd_ps(_c, _z, _mm512_set1_ps(-0.5f));",
        "        _c = _mm512_fmadd_ps(_c, _z, _mm512_set1_ps(1.0f));",
        "        const __m512i _qmod = _mm512_and_si512(_qi, _mm512_set1_epi32(3));",
        "        const __m512i _swap_bits = _mm512_slli_epi32(_qmod, 31);",
        "        const __mmask16 _swap = _mm512_movepi32_mask(_swap_bits);",
        "        const __m512i _sin_sign = _mm512_slli_epi32(_mm512_and_si512(_qmod, _mm512_set1_epi32(2)), 30);",
        "        const __m512i _cos_sign = _mm512_slli_epi32(_mm512_and_si512(_mm512_xor_si512(_qmod, _mm512_srli_epi32(_qmod, 1)), _mm512_set1_epi32(1)), 31);",
        "        __m512 _sin = _mm512_xor_ps(_mm512_mask_blend_ps(_swap, _s, _c), _mm512_castsi512_ps(_sin_sign));",
        "        __m512 _cos = _mm512_xor_ps(_mm512_mask_blend_ps(_swap, _c, _s), _mm512_castsi512_ps(_cos_sign));",
        "        r0 = _sin; r1 = _cos;",
        "    }",
    ]


_ALLOWED_PP_DIRECTIVES = frozenset({"if", "ifdef", "ifndef", "else", "elif", "endif", "pragma"})
_ALLOWED_IDENTIFIERS = frozenset({
    # types / keywords
    "float", "int", "unsigned", "const", "auto", "inline", "void", "return", "noexcept",
    "if", "else", "switch", "case", "break", "default", "while",
    "int32_t", "uint32_t", "int64_t", "uint64_t",
    "__m256", "__m256i", "__m512", "__m512i", "__mmask16", "__mmask8",
    "sizeof", "static_cast", "defined",
    "__AVX2__", "__AVX512F__", "FASTMATH_SAFE_CLAMP",
    # std:: / global math + memory (qualified or not)
    "std", "fabs", "fmin", "fmax", "copysign", "ldexp", "nearbyint", "rint",
    "isfinite", "signbit", "nan", "memcpy", "sqrt", "exp", "log",
    # intrinsic imm/select constants
    "_CMP_EQ_OQ", "_CMP_GT_OQ", "_CMP_LT_OQ", "_CMP_UNORD_Q", "_CMP_GE_OQ",
    "_MM_CMPINT_GT", "_MM_CMPINT_LT",
    "_MM_FROUND_NO_EXC", "_MM_FROUND_TO_NEAREST_INT",
    "_MM_MANT_NORM_1_2", "_MM_MANT_SIGN_src",
})
_REGISTER_IDENT_RE = re.compile(
    r"^(?:r\d+|c\d+|x|y|two|out_sin|out_cos|ia|ib|ir|a\d+|u|ax|ay|yi|xf|yf)$"
    r"|^(?:ac|di|dm|e|flips|h|i|m|mn|mx|n|p|q|r|s|t|a|z|Phi|base|zero|one|absm|neg|zm|big|asym)$"
)
_LOCAL_IDENT_RE = re.compile(r"^_[A-Za-z0-9_]*$")
_KERNEL_FUNC_RE = re.compile(
    r"^[A-Za-z_][A-Za-z0-9_]*_tier\d+_(?:scalar|avx2|avx512)$"
    r"|^[A-Za-z_][A-Za-z0-9_]*_(?:scalar|avx2|avx512)$"
)
_IDENTIFIER_RE = re.compile(r"[A-Za-z_]\w*")
_STRING_LITERAL_RE = re.compile(r'"(?:\\.|[^"\\])*"')
_LINE_COMMENT_RE = re.compile(r"//[^\n]*")
_BLOCK_COMMENT_RE = re.compile(r"/\*.*?\*/", re.S)
_PP_DIRECTIVE_RE = re.compile(r"(?m)^\s*#\s*([A-Za-z_]+)")
_FORBIDDEN_RE = re.compile(r"\b(?:asm|__asm|__asm__|_asm)\b|::\s*operator\b")


def _validate_kernel_cpp(cpp: str) -> None:
    """Sandbox check for remotely sourced kernel bodies.

    Rejects preprocessor directives other than the conditional guards the
    generator itself emits, asm blocks, and any identifier outside the
    arithmetic/intrinsic allowlist. Raises ValueError on violation.
    """
    body = _BLOCK_COMMENT_RE.sub(" ", cpp)
    body = _LINE_COMMENT_RE.sub(" ", body)
    body = _STRING_LITERAL_RE.sub('""', body)
    for directive in _PP_DIRECTIVE_RE.findall(body):
        if directive not in _ALLOWED_PP_DIRECTIVES:
            raise ValueError(f"Forbidden preprocessor directive: #{directive}")
    if _FORBIDDEN_RE.search(body):
        raise ValueError("Forbidden asm/operator construct in kernel code")
    # Strip hex literals (0x...frags) and float suffixes before scanning.
    scan = re.sub(r"(?m)^[ \t]*#[ \t]*(?:if|ifdef|ifndef|else|elif|endif|pragma)\b[^\r\n]*", " ", body)
    scan = re.sub(r"\b0[xX][0-9A-Fa-f]+[uUlL]*\b", "0", scan)
    scan = re.sub(r"(?<![\w.])\d+\.\d+(?:[eE][+-]?\d+)?[fF]?\b", "0", scan)
    scan = re.sub(r"\b\d+[fF]\b", "0", scan)
    for ident in _IDENTIFIER_RE.findall(scan):
        if (
            ident in _ALLOWED_IDENTIFIERS
            or ident.startswith("_mm256_")
            or ident.startswith("_mm512_")
            or _REGISTER_IDENT_RE.match(ident)
            or _KERNEL_FUNC_RE.match(ident)
            or _LOCAL_IDENT_RE.match(ident)
        ):
            continue
        raise ValueError(f"Identifier not allowlisted in kernel code: {ident!r}")


def sanitize_cpp_header(cpp: str) -> str:
    def normalize_integer_float(match):
        return f"{match.group('sign')}{match.group('integer')}.0f"

    cpp = cpp.replace("-0f", "-0.0f")
    cpp = _INTEGER_FLOAT_LITERAL.sub(normalize_integer_float, cpp)
    _validate_kernel_cpp(cpp)

    lines = []
    mode = None
    for line in cpp.splitlines():
        signature = _FUNCTION_SIGNATURE.match(line)
        if signature:
            mode = {
                "float": "scalar",
                "__m256": "avx2",
                "__m512": "avx512",
            }[signature.group("type")]
        reciprocal = _DIRECT_RCP_ASSIGNMENT.match(line)
        if reciprocal:
            intrinsic = reciprocal.group("intrinsic")
            prefix = "_mm256" if intrinsic == "_mm256_rcp_ps" else "_mm512"
            dst, src = reciprocal.group("dst", "src")
            indent = reciprocal.group("indent")
            lines.append(
                f"{indent}{{ auto _e = {intrinsic}({src}); "
                f"{dst} = {prefix}_mul_ps(_e, "
                f"{prefix}_fnmadd_ps({src}, _e, {prefix}_set1_ps(2.0f))); }}"
            )
            continue
        if line.strip() == "return r0;" and mode is not None:
            if not any(line == _FINITE_GUARD_MARKER for line in lines[-20:]):
                lines.append("#ifdef FASTMATH_SAFE_CLAMP")
                lines.append(_FINITE_GUARD_MARKER)
                lines.extend(_emit_finite_bit_result(
                    mode,
                    "r0",
                    "_result_bits" if mode == "scalar"
                    else f"{'_mm256' if mode == 'avx2' else '_mm512'}_castps_si{256 if mode == 'avx2' else 512}(r0)",
                    ("std::uint32_t _result_bits; std::memcpy(&_result_bits, &r0, sizeof(r0));",)
                    if mode == "scalar" else (),
                ))
                lines.append("#endif")
        lines.append(line)
    return "\n".join(lines) + ("\n" if cpp.endswith("\n") else "")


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
        if op == OP_SINCOS:
            used_regs.add(1)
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
        if idx == 5: return "y" if IS_2D else "r5"
        return f"r{idx}" if idx < NUM_REGS else f"c{idx - NUM_REGS}"

    lines = []
    if mode == "scalar":
        lines.append("    float r0 = x;")
        if IS_PAIR: used_regs = set(used_regs) | {1}
        if not IS_2D and 5 in used_regs:
            lines.append("    float r5 = 0.0f;")
        for r in sorted(used_regs):
            if r not in (0, 4, 5): lines.append(f"    float r{r} = 0.0f;")
        for c in sorted(used_consts):
            hex_b = f"0x{np.array([consts[c]], dtype=np.float32).view(np.uint32)[0]:08x}"
            lines.append(f"    const float c{c} = {_fmt_f32(consts[c])}; // {hex_b}")
        if has_bits:
            lines.append("    std::int32_t ia, ib, ir;")
    elif mode == "avx2":
        lines.append("    __m256 r0 = x;")
        if IS_PAIR: used_regs = set(used_regs) | {1}
        if not IS_2D and 5 in used_regs:
            lines.append("    __m256 r5 = _mm256_setzero_ps();")
        for r in sorted(used_regs):
            if r not in (0, 4, 5): lines.append(f"    __m256 r{r} = _mm256_setzero_ps();")
        for c in sorted(used_consts):
            lines.append(f"    const __m256 c{c} = _mm256_set1_ps({_fmt_f32(consts[c])});")
        if has_rcp:
            lines.append("    const __m256 two = _mm256_set1_ps(2.0f);")
    else:
        lines.append("    __m512 r0 = x;")
        if IS_PAIR: used_regs = set(used_regs) | {1}
        if not IS_2D and 5 in used_regs:
            lines.append("    __m512 r5 = _mm512_setzero_ps();")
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
            elif op == OP_RCP:
                lines.append(
                    f"    {{ const float _d = std::fabs({a1}) < 1.0e-30f "
                    f"? std::copysign(1.0e-30f, {a1}) : {a1}; "
                    f"{dst} = 1.0f / _d; }}"
                )
            elif op == OP_MAX0: lines.append(f"    {dst} = {a1} > 0.0f ? {a1} : 0.0f;")
            elif op == OP_ABS: lines.append(f"    {dst} = std::fabs({a1});")
            elif op == OP_MIN: lines.append(f"    {dst} = std::fmin({a1}, {a2});")
            elif op == OP_MAX: lines.append(f"    {dst} = std::fmax({a1}, {a2});")
            elif op == OP_BIT_MAGIC:
                lines.extend(_emit_finite_bit_result(
                    mode,
                    dst,
                    "static_cast<std::uint32_t>(_ib) - "
                    "static_cast<std::uint32_t>(_ia >> 1)",
                    (
                        f"std::int32_t _ia, _ib; std::memcpy(&_ia, &{a1}, sizeof(_ia)); "
                        f"std::memcpy(&_ib, &{a2}, sizeof(_ib));",
                    ),
                ))
            elif op == OP_BIT_XOR:
                lines.append(
                    f"    std::memcpy(&ia, &{a1}, 4); std::memcpy(&ib, &{a2}, 4); "
                    "ir = ia ^ ib;"
                )
                lines.extend(_emit_finite_bit_result(
                    mode, dst, "static_cast<std::uint32_t>(ir)"
                ))
            elif op == OP_BIT_AND:
                lines.append(
                    f"    std::memcpy(&ia, &{a1}, 4); std::memcpy(&ib, &{a2}, 4); "
                    "ir = ia & ib;"
                )
                lines.extend(_emit_finite_bit_result(
                    mode, dst, "static_cast<std::uint32_t>(ir)"
                ))
            elif op == OP_SHR1:
                lines.append(f"    std::memcpy(&ia, &{a1}, 4); ir = ia >> 1;")
                lines.extend(_emit_finite_bit_result(
                    mode, dst, "static_cast<std::uint32_t>(ir)"
                ))
            elif op == OP_CVT_F2I:
                # Match VM/DLL: finite && [-2^31, 2^31) -> trunc int bits, else 0.
                lines.append(
                    f"    ir = (std::isfinite({a1}) && {a1} >= -2147483648.0f && {a1} < 2147483648.0f) "
                    f"? static_cast<std::int32_t>({a1}) : 0;"
                )
                lines.extend(_emit_finite_bit_result(
                    mode, dst, "static_cast<std::uint32_t>(ir)"
                ))
            elif op == OP_CVT_I2F: lines.append(f"    std::memcpy(&ia, &{a1}, 4); {dst} = static_cast<float>(ia);")
            elif op == OP_FREXP_EXP:
                lines.extend([
                    "    {",
                    f"        float _v = std::fabs({a1});",
                    "        std::uint32_t _bits; std::memcpy(&_bits, &_v, sizeof(_bits));",
                    "        int _e = static_cast<int>((_bits >> 23) & 0xffu);",
                    "        if (_v == 0.0f) _e = 0;",
                    "        else if (_e == 0) { _v *= 8388608.0f; std::memcpy(&_bits, &_v, sizeof(_bits)); _e = static_cast<int>((_bits >> 23) & 0xffu) - 150; }",
                    "        else _e -= 127;",
                    f"        {dst} = static_cast<float>(_e);",
                    "    }",
                ])
            elif op == OP_FREXP_MANT:
                lines.extend([
                    "    {",
                    f"        float _v = std::fabs({a1});",
                    "        std::uint32_t _bits; std::memcpy(&_bits, &_v, sizeof(_bits));",
                    "        if (_v == 0.0f) {",
                    f"            {dst} = 0.0f;",
                    "        } else {",
                    "            if (((_bits >> 23) & 0xffu) == 0) { _v *= 8388608.0f; std::memcpy(&_bits, &_v, sizeof(_bits)); }",
                    f"            _bits = (_bits & 0x007fffffu) | 0x3f800000u; std::memcpy(&{dst}, &_bits, sizeof(_bits));",
                    "        }",
                    "    }",
                ])
            elif op == OP_LDEXP:
                # Match VM/DLL/AVX: exponent outside [-1000,1000] -> NaN (rejected).
                lines.append(
                    f"    {dst} = ({a2} >= -1000.0f && {a2} <= 1000.0f) "
                    f"? std::ldexp({a1}, static_cast<int>({a2})) : std::nan(\"\");"
                )
            elif op == OP_ROUND_INT:
                lines.append(f"    {dst} = std::nearbyint({a1});")
            elif op == OP_SINCOS:
                lines.extend(_emit_sincos(mode, a1))
            elif op == OP_CBRT_SEED:
                lines.extend([
                    "    {",
                    f"        float _v = {a1};",
                    "        std::uint32_t _bits; std::memcpy(&_bits, &_v, sizeof(_bits));",
                    "        const std::uint32_t _sign = _bits & 0x80000000u;",
                    "        _bits = (_bits & 0x7fffffffu) / 3u + 0x2a5137a0u;",
                    "        _bits = (_bits & 0x7fffffffu) | _sign;",
                    f"        std::memcpy(&{dst}, &_bits, sizeof(_bits));",
                    "    }",
                ])
            elif op == OP_ATAN2:
                lines.extend([
                    "    {",
                    f"        const float _ax = std::fabs({a1});",
                    f"        const float _ay = std::fabs({a2});",
                    "        const float _lo = std::fmin(_ax, _ay);",
                    "        const float _hi = std::fmax(_ax, _ay);",
                    "        const float _ratio = _lo / (_hi + 1.0e-30f);",
                    "        const float _z = _ratio * _ratio;",
                    "        const float _p = 0.9998660f + _z * (-0.3302995f + _z * (0.1801410f + _z * (-0.0851330f + _z * 0.0208351f)));",
                    "        float _angle = _ratio * _p;",
                    "        if (_ay > _ax) _angle = 1.5707963267948966f - _angle;",
                    f"        if (std::signbit({a1})) _angle = 3.141592653589793f - _angle;",
                    f"        if (std::signbit({a2})) _angle = -_angle;",
                    f"        {dst} = _angle;",
                    "    }",
                ])
        else:
            if op == OP_MOV: lines.append(f"    {dst} = {a1};")
            elif op == OP_ADD: lines.append(f"    {dst} = {p}_add_ps({a1}, {a2});")
            elif op == OP_SUB: lines.append(f"    {dst} = {p}_sub_ps({a1}, {a2});")
            elif op == OP_MUL: lines.append(f"    {dst} = {p}_mul_ps({a1}, {a2});")
            elif op == OP_FMA: lines.append(f"    {dst} = {p}_fmadd_ps({a1}, {a2}, {a3});")
            elif op == OP_SEL_LT:
                # Match vm_core/scalar: true (a1 < 0.0f) compare, not a
                # sign-bit test (NaN lanes must select a3, -0.0 is false).
                if mode == "avx2":
                    lines.append(
                        f"    {dst} = _mm256_blendv_ps({a3}, {a2}, "
                        f"_mm256_cmp_ps({a1}, _mm256_setzero_ps(), _CMP_LT_OQ));"
                    )
                else:
                    lines.append(
                        f"    {dst} = _mm512_mask_blend_ps("
                        f"_mm512_cmp_ps_mask({a1}, _mm512_setzero_ps(), _CMP_LT_OQ), {a3}, {a2});"
                    )
            elif op == OP_RCP:
                if mode == "avx2":
                    lines.append(
                        f"    {{ const __m256 _eps = _mm256_set1_ps(1.0e-30f); "
                        f"const __m256 _sign = _mm256_and_ps({a1}, _mm256_set1_ps(-0.0f)); "
                        f"const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), {a1}); "
                        f"const __m256 _d = _mm256_or_ps(_mm256_max_ps(_abs, _eps), _sign); "
                        f"auto _e = {rcp_fn}(_d); "
                        f"{dst} = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_d, _e, two)); }}"
                    )
                else:
                    lines.append(
                        f"    {{ const __m512 _eps = _mm512_set1_ps(1.0e-30f); "
                        f"const __m512 _sign = _mm512_and_ps({a1}, _mm512_set1_ps(-0.0f)); "
                        f"const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), {a1}); "
                        f"const __m512 _d = _mm512_or_ps(_mm512_max_ps(_abs, _eps), _sign); "
                        f"auto _e = {rcp_fn}(_d); "
                        f"{dst} = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_d, _e, two)); }}"
                    )
            elif op == OP_MAX0: lines.append(f"    {dst} = {p}_max_ps({a1}, {p}_setzero_ps());")
            elif op == OP_ABS:
                lines.append(f"    {dst} = {p}_andnot_ps({p}_set1_ps(-0.0f), {a1});")
            elif op == OP_MIN: lines.append(f"    {dst} = {p}_min_ps({a1}, {a2});")
            elif op == OP_MAX: lines.append(f"    {dst} = {p}_max_ps({a1}, {a2});")
            elif op == OP_BIT_MAGIC:
                lines.extend(_emit_finite_bit_result(
                    mode,
                    dst,
                    f"{p}_sub_epi32({p}_castps_{bits_t}({a2}), "
                    f"{p}_srai_epi32({p}_castps_{bits_t}({a1}), 1))",
                ))
            elif op == OP_BIT_XOR:
                lines.extend(_emit_finite_bit_result(
                    mode,
                    dst,
                    f"{p}_xor_si{256 if mode == 'avx2' else 512}"
                    f"({p}_castps_{bits_t}({a1}), {p}_castps_{bits_t}({a2}))",
                ))
            elif op == OP_BIT_AND:
                lines.extend(_emit_finite_bit_result(
                    mode,
                    dst,
                    f"{p}_and_si{256 if mode == 'avx2' else 512}"
                    f"({p}_castps_{bits_t}({a1}), {p}_castps_{bits_t}({a2}))",
                ))
            elif op == OP_SHR1:
                lines.extend(_emit_finite_bit_result(
                    mode,
                    dst,
                    f"{p}_srai_epi32({p}_castps_{bits_t}({a1}), 1)",
                ))
            elif op == OP_CVT_F2I:
                # Match VM/DLL: finite && [-2^31, 2^31) -> trunc int bits, else 0.
                # Saturate first so cvttps is defined, then zero bad lanes.
                if mode == "avx2":
                    bad = (f"_mm256_or_ps(_mm256_or_ps(_mm256_cmp_ps({a1}, {a1}, _CMP_UNORD_Q), "
                           f"_mm256_cmp_ps({a1}, _mm256_set1_ps(2147483648.0f), _CMP_GE_OQ)), "
                           f"_mm256_cmp_ps({a1}, _mm256_set1_ps(-2147483648.0f), _CMP_LT_OQ))")
                    conv = (f"_mm256_cvttps_epi32(_mm256_max_ps(_mm256_min_ps({a1}, "
                            f"_mm256_set1_ps(2147483520.0f)), _mm256_set1_ps(-2147483648.0f)))")
                    expr = f"_mm256_blendv_epi8({conv}, _mm256_setzero_si256(), _mm256_castps_si256({bad}))"
                else:
                    inrange = (f"_mm512_cmp_ps_mask({a1}, _mm512_set1_ps(-2147483648.0f), _CMP_GE_OQ) & "
                               f"_mm512_cmp_ps_mask({a1}, _mm512_set1_ps(2147483648.0f), _CMP_LT_OQ)")
                    conv = (f"_mm512_cvttps_epi32(_mm512_max_ps(_mm512_min_ps({a1}, "
                            f"_mm512_set1_ps(2147483520.0f)), _mm512_set1_ps(-2147483648.0f)))")
                    expr = f"_mm512_maskz_mov_epi32({inrange}, {conv})"
                lines.extend(_emit_finite_bit_result(mode, dst, expr))
            elif op == OP_CVT_I2F: lines.append(f"    {dst} = {p}_cvtepi32_ps({p}_castps_{bits_t}({a1}));")
            elif op == OP_FREXP_EXP:
                scale = f"{p}_set1_ps(8388608.0f)"
                if mode == "avx2":
                    lines.extend([
                        "    {",
                        f"        const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), {a1});",
                        "        const __m256i _bits = _mm256_castps_si256(_abs);",
                        "        const __m256i _field = _mm256_and_si256(_mm256_srli_epi32(_bits, 23), _mm256_set1_epi32(0xff));",
                        "        const __m256i _sub = _mm256_cmpeq_epi32(_field, _mm256_setzero_si256());",
                        f"        const __m256 _scaled = _mm256_blendv_ps(_abs, _mm256_mul_ps(_abs, {scale}), _mm256_castsi256_ps(_sub));",
                        "        const __m256i _scaled_field = _mm256_and_si256(_mm256_srli_epi32(_mm256_castps_si256(_scaled), 23), _mm256_set1_epi32(0xff));",
                        "        __m256i _e = _mm256_sub_epi32(_scaled_field, _mm256_set1_epi32(127));",
                        "        _e = _mm256_sub_epi32(_e, _mm256_and_si256(_sub, _mm256_set1_epi32(23)));",
                        "        const __m256i _zero = _mm256_cmpeq_epi32(_bits, _mm256_setzero_si256());",
                        "        _e = _mm256_andnot_si256(_zero, _e);",
                        f"        {dst} = _mm256_cvtepi32_ps(_e);",
                        "    }",
                    ])
                else:
                    lines.extend([
                        "    {",
                        f"        const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), {a1});",
                        "        const __mmask16 _zero = _mm512_cmp_ps_mask(_abs, _mm512_setzero_ps(), _CMP_EQ_OQ);",
                        "        const __m512 _exponent = _mm512_getexp_ps(_abs);",
                        f"        {dst} = _mm512_mask_mov_ps(_exponent, _zero, _mm512_setzero_ps());",
                        "    }",
                    ])
            elif op == OP_FREXP_MANT:
                if mode == "avx2":
                    lines.extend([
                        "    {",
                        f"        const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), {a1});",
                        "        const __m256i _bits = _mm256_castps_si256(_abs);",
                        "        const __m256i _field = _mm256_and_si256(_mm256_srli_epi32(_bits, 23), _mm256_set1_epi32(0xff));",
                        "        const __m256i _sub = _mm256_cmpeq_epi32(_field, _mm256_setzero_si256());",
                        "        const __m256 _scaled = _mm256_blendv_ps(_abs, _mm256_mul_ps(_abs, _mm256_set1_ps(8388608.0f)), _mm256_castsi256_ps(_sub));",
                        "        auto _mant = _mm256_or_si256(_mm256_and_si256(_mm256_castps_si256(_scaled), _mm256_set1_epi32(0x007fffff)), _mm256_set1_epi32(0x3f800000));",
                        "        const __m256i _zero = _mm256_cmpeq_epi32(_bits, _mm256_setzero_si256());",
                        "        _mant = _mm256_andnot_si256(_zero, _mant);",
                        f"        {dst} = _mm256_castsi256_ps(_mant);",
                        "    }",
                    ])
                else:
                    lines.extend([
                        "    {",
                        f"        const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), {a1});",
                        "        const __mmask16 _zero = _mm512_cmp_ps_mask(_abs, _mm512_setzero_ps(), _CMP_EQ_OQ);",
                        "        const __m512 _mant = _mm512_getmant_ps(_abs, _MM_MANT_NORM_1_2, _MM_MANT_SIGN_src);",
                        f"        {dst} = _mm512_mask_mov_ps(_mant, _zero, _mm512_setzero_ps());",
                        "    }",
                    ])
            elif op == OP_LDEXP:
                # Match vm_core/scalar: exponent lanes outside [-1000, 1000]
                # (or NaN) produce NaN instead of a clamped scale.
                if mode == "avx2":
                    lines.append(
                        f"    {{ auto _k = _mm256_min_epi32(_mm256_max_epi32(_mm256_cvttps_epi32({a2}), _mm256_set1_epi32(-149)), _mm256_set1_epi32(127)); "
                        "auto _normal = _mm256_cmpgt_epi32(_k, _mm256_set1_epi32(-127)); "
                        "auto _normal_bits = _mm256_slli_epi32(_mm256_add_epi32(_k, _mm256_set1_epi32(127)), 23); "
                        "auto _sub_bits = _mm256_sllv_epi32(_mm256_set1_epi32(1), _mm256_add_epi32(_k, _mm256_set1_epi32(149))); "
                        "auto _scale_bits = _mm256_blendv_epi8(_sub_bits, _normal_bits, _normal); "
                        f"auto _bad = _mm256_cmp_ps({a2}, _mm256_set1_ps(-1000.0f), _CMP_LT_OQ); "
                        f"_bad = _mm256_or_ps(_bad, _mm256_cmp_ps({a2}, _mm256_set1_ps(1000.0f), _CMP_GT_OQ)); "
                        f"_bad = _mm256_or_ps(_bad, _mm256_cmp_ps({a2}, {a2}, _CMP_UNORD_Q)); "
                        f"{dst} = _mm256_blendv_ps(_mm256_mul_ps({a1}, _mm256_castsi256_ps(_scale_bits)), _mm256_set1_ps(std::nan(\"\")), _bad); }}"
                    )
                else:
                    lines.append(
                        f"    {{ auto _k = _mm512_min_epi32(_mm512_max_epi32(_mm512_cvttps_epi32({a2}), _mm512_set1_epi32(-149)), _mm512_set1_epi32(127)); "
                        "auto _normal = _mm512_cmp_epi32_mask(_k, _mm512_set1_epi32(-127), _MM_CMPINT_GT); "
                        "auto _normal_bits = _mm512_slli_epi32(_mm512_add_epi32(_k, _mm512_set1_epi32(127)), 23); "
                        "auto _sub_bits = _mm512_sllv_epi32(_mm512_set1_epi32(1), _mm512_add_epi32(_k, _mm512_set1_epi32(149))); "
                        "auto _scale_bits = _mm512_mask_blend_epi32(_normal, _sub_bits, _normal_bits); "
                        f"auto _bad = _mm512_cmp_ps_mask({a2}, _mm512_set1_ps(-1000.0f), _CMP_LT_OQ) "
                        f"| _mm512_cmp_ps_mask({a2}, _mm512_set1_ps(1000.0f), _CMP_GT_OQ) "
                        f"| _mm512_cmp_ps_mask({a2}, {a2}, _CMP_UNORD_Q); "
                        f"{dst} = _mm512_mask_blend_ps(_bad, _mm512_mul_ps({a1}, _mm512_castsi512_ps(_scale_bits)), _mm512_set1_ps(std::nan(\"\"))); }}"
                    )
            elif op == OP_ROUND_INT:
                if mode == "avx2":
                    lines.append(f"    {dst} = _mm256_round_ps({a1}, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);")
                else:
                    lines.append(f"    {dst} = _mm512_roundscale_ps({a1}, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);")
            elif op == OP_SINCOS:
                lines.extend(_emit_sincos(mode, a1))
            elif op == OP_CBRT_SEED:
                vector = "_mm256" if mode == "avx2" else "_mm512"
                integer = "si256" if mode == "avx2" else "si512"
                lines.append(
                    f"    {{ auto _bits = {vector}_and_si{256 if mode == 'avx2' else '512'}"
                    f"({vector}_castps_{integer}({a1}), {vector}_set1_epi32(0x7fffffff)); "
                    f"auto _q = {vector}_cvttps_epi32({vector}_mul_ps({vector}_cvtepi32_ps(_bits), "
                    f"{vector}_set1_ps(0.33333333333333333333f))); "
                    f"_q = {vector}_add_epi32(_q, {vector}_set1_epi32(0x2a5137a0)); "
                    f"auto _sign = {vector}_and_si{256 if mode == 'avx2' else '512'}"
                    f"({vector}_castps_{integer}({a1}), {vector}_set1_epi32(-2147483647 - 1)); "
                    f"{dst} = {vector}_cast{integer}_ps({vector}_or_si{256 if mode == 'avx2' else '512'}(_q, _sign)); }}"
                )
            elif op == OP_ATAN2:
                if mode == "avx2":
                    lines.append(
                        f"    {{ const __m256 _ax = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), {a1}); "
                        f"const __m256 _ay = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), {a2}); "
                        "const __m256 _lo = _mm256_min_ps(_ax, _ay); "
                        "const __m256 _hi = _mm256_max_ps(_ax, _ay); "
                        "const __m256 _den = _mm256_add_ps(_hi, _mm256_set1_ps(1.0e-30f)); "
                        "auto _e = _mm256_rcp_ps(_den); "
                        "const __m256 _two = _mm256_set1_ps(2.0f); "
                        "_e = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_den, _e, _two)); "
                        "const __m256 _t = _mm256_mul_ps(_lo, _e); "
                        "const __m256 _z = _mm256_mul_ps(_t, _t); "
                        "auto _p = _mm256_fmadd_ps(_z, _mm256_set1_ps(0.0208351f), _mm256_set1_ps(-0.0851330f)); "
                        "_p = _mm256_fmadd_ps(_p, _z, _mm256_set1_ps(0.1801410f)); "
                        "_p = _mm256_fmadd_ps(_p, _z, _mm256_set1_ps(-0.3302995f)); "
                        "_p = _mm256_fmadd_ps(_p, _z, _mm256_set1_ps(0.9998660f)); "
                        "auto _angle = _mm256_mul_ps(_t, _p); "
                        "const __m256 _swap = _mm256_cmp_ps(_ay, _ax, _CMP_GT_OQ); "
                        "const __m256 _swapped = _mm256_sub_ps(_mm256_set1_ps(1.5707963267948966f), _angle); "
                        "_angle = _mm256_blendv_ps(_angle, _swapped, _swap); "
                        f"const __m256i _xbits = _mm256_castps_si256({a1}); "
                        f"const __m256i _ybits = _mm256_castps_si256({a2}); "
                        "const __m256i _zero = _mm256_setzero_si256(); "
                        "const __m256 _xneg = _mm256_castsi256_ps(_mm256_cmpgt_epi32(_zero, _xbits)); "
                        "const __m256 _yneg = _mm256_castsi256_ps(_mm256_cmpgt_epi32(_zero, _ybits)); "
                        "const __m256 _left = _mm256_sub_ps(_mm256_set1_ps(3.141592653589793f), _angle); "
                        "_angle = _mm256_blendv_ps(_angle, _left, _xneg); "
                        "auto _sign = _mm256_and_ps(_yneg, _mm256_set1_ps(-0.0f)); "
                        f"{dst} = _mm256_xor_ps(_angle, _sign); }}"
                    )
                else:
                    lines.append(
                        f"    {{ const __m512 _ax = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), {a1}); "
                        f"const __m512 _ay = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), {a2}); "
                        "const __m512 _lo = _mm512_min_ps(_ax, _ay); "
                        "const __m512 _hi = _mm512_max_ps(_ax, _ay); "
                        "const __m512 _den = _mm512_add_ps(_hi, _mm512_set1_ps(1.0e-30f)); "
                        "auto _e = _mm512_rcp14_ps(_den); "
                        "const __m512 _two = _mm512_set1_ps(2.0f); "
                        "_e = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_den, _e, _two)); "
                        "const __m512 _t = _mm512_mul_ps(_lo, _e); "
                        "const __m512 _z = _mm512_mul_ps(_t, _t); "
                        "auto _p = _mm512_fmadd_ps(_z, _mm512_set1_ps(0.0208351f), _mm512_set1_ps(-0.0851330f)); "
                        "_p = _mm512_fmadd_ps(_p, _z, _mm512_set1_ps(0.1801410f)); "
                        "_p = _mm512_fmadd_ps(_p, _z, _mm512_set1_ps(-0.3302995f)); "
                        "_p = _mm512_fmadd_ps(_p, _z, _mm512_set1_ps(0.9998660f)); "
                        "auto _angle = _mm512_mul_ps(_t, _p); "
                        "const __mmask16 _swap = _mm512_cmp_ps_mask(_ay, _ax, _CMP_GT_OQ); "
                        "const __m512 _swapped = _mm512_sub_ps(_mm512_set1_ps(1.5707963267948966f), _angle); "
                        "_angle = _mm512_mask_blend_ps(_swap, _angle, _swapped); "
                        f"const __m512i _xbits = _mm512_castps_si512({a1}); "
                        f"const __m512i _ybits = _mm512_castps_si512({a2}); "
                        "const __mmask16 _xneg = _mm512_cmp_epi32_mask(_xbits, _mm512_setzero_si512(), _MM_CMPINT_LT); "
                        "const __mmask16 _yneg = _mm512_cmp_epi32_mask(_ybits, _mm512_setzero_si512(), _MM_CMPINT_LT); "
                        "const __m512 _left = _mm512_sub_ps(_mm512_set1_ps(3.141592653589793f), _angle); "
                        "_angle = _mm512_mask_blend_ps(_xneg, _angle, _left); "
                        "const __m512 _sign = _mm512_castsi512_ps(_mm512_maskz_mov_epi32(_yneg, _mm512_set1_epi32(-2147483647 - 1))); "
                        f"{dst} = _mm512_xor_ps(_angle, _sign); }}"
                    )

    if IS_PAIR:
        if mode == "scalar":
            lines.append("    *out_sin = r0; *out_cos = r1;")
        else:
            lines.append("    *out_sin = r0; *out_cos = r1;")
        lines.append("    return;\n}")
    else:
        lines.append("    return r0;\n}")
    return lines

def generate_cpp_header(prog: np.ndarray, consts: np.ndarray, func_name: str) -> str:
    used_regs, used_consts, has_bits, has_rcp = _collect_usage(prog)
    if IS_PAIR:
        sig_sc, sig_256, sig_512 = (
            "float x, float* out_sin, float* out_cos",
            "__m256 x, __m256* out_sin, __m256* out_cos",
            "__m512 x, __m512* out_sin, __m512* out_cos",
        )
        return_type, vector_type_256, vector_type_512 = "void", "void", "void"
    else:
        sig_sc = "float x, float y" if IS_2D else "float x"
        sig_256 = "__m256 x, __m256 y" if IS_2D else "__m256 x"
        sig_512 = "__m512 x, __m512 y" if IS_2D else "__m512 x"
        return_type, vector_type_256, vector_type_512 = "float", "__m256", "__m512"

    sc = [f"inline {return_type} {func_name}_scalar({sig_sc}) noexcept {{"] + _emit_body(prog, consts, used_regs, used_consts, has_bits, has_rcp, "scalar")
    avx2 = [f"#if defined(__AVX2__)\ninline {vector_type_256} {func_name}_avx2({sig_256}) noexcept {{"] + _emit_body(prog, consts, used_regs, used_consts, has_bits, has_rcp, "avx2") + ["#endif"]
    avx512 = [f"#if defined(__AVX512F__)\ninline {vector_type_512} {func_name}_avx512({sig_512}) noexcept {{"] + _emit_body(prog, consts, used_regs, used_consts, has_bits, has_rcp, "avx512") + ["#endif"]

    return sanitize_cpp_header(
        "\n".join(sc) + "\n\n" + "\n".join(avx2) + "\n\n" + "\n".join(avx512)
    )
