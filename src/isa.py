import numpy as np

OP_NOP       = 0
OP_MOV       = 1   # dst = src1
OP_ADD       = 2   # dst = src1 + src2
OP_SUB       = 3   # dst = src1 - src2
OP_MUL       = 4   # dst = src1 * src2
OP_FMA       = 5   # dst = src1 * src2 + src3
OP_RCP       = 6   # dst = 1.0f / src1
OP_MAX0      = 7   # dst = max(0.0f, src1)
OP_ABS       = 8   # dst = |src1|
OP_MIN       = 9   # dst = min(src1, src2)
OP_MAX       = 10  # dst = max(src1, src2)
OP_BIT_MAGIC = 11  # dst = bits_to_float(float_to_bits(src2) - (float_to_bits(src1) >> 1))
OP_BIT_XOR   = 12  # dst = bits_to_float(float_to_bits(src1) ^ float_to_bits(src2))
OP_BIT_AND   = 13  # dst = bits_to_float(float_to_bits(src1) & float_to_bits(src2))
OP_SHR1      = 14  # dst = bits_to_float(float_to_bits(src1) >> 1)
OP_CVT_F2I   = 15  # dst = bits_to_float(int32(src1))
OP_CVT_I2F   = 16  # dst = float(float_to_bits(src1))
OP_SEL_LT    = 17  # dst = (src1 < 0.0f) ? src2 : src3
OP_FREXP_EXP = 18  # dst = floor(log2(abs(src1))) for finite nonzero src1
OP_FREXP_MANT= 19  # dst = abs(src1) / 2**OP_FREXP_EXP(src1), in [1, 2)
OP_LDEXP     = 20  # dst = src1 * 2**trunc(src2)
OP_ROUND_INT = 21  # dst = nearest integer to src1, ties to even
OP_SINCOS    = 22  # pair preset: writes reduced sin(x) to r0 and cos(x) to r1
OP_CBRT_SEED = 23  # dst = IEEE-754 bit-hack initial estimate for cbrt(src1)
OP_ATAN2     = 24  # dst = octant-reduced atan2(src2, src1), including signed-zero quadrants
TOTAL_OPS    = 25

OP_COSTS = np.array([
    0.0, 0.5, 1.0, 1.0, 1.0, 1.5, 1.5, 0.5, 0.5, 0.5, 0.5, 2.0, 1.0,
    1.0, 1.0, 1.5, 1.5, 1.0, 1.0, 1.0, 1.5, 1.0, 8.0, 2.0, 13.0
], dtype=np.float64)
