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
TOTAL_OPS    = 18

OP_COSTS = np.array([
    0.0, 0.5, 1.0, 1.0, 1.0, 1.5, 1.5, 0.5, 0.5, 0.5, 0.5, 2.0, 1.0, 1.0, 1.0, 1.5, 1.5, 1.0
], dtype=np.float64)
