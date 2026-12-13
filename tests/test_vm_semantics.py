import struct, unittest
import numpy as np

def f32bits(v): return struct.unpack("<I", struct.pack("<f", v))[0]
def frombits(b): return np.float32(struct.unpack("<f", struct.pack("<I", b & 0xFFFFFFFF))[0])

# Expected values computed independently from the documented clamp spec.
FLT_MAX = struct.unpack("<f", struct.pack("<I", 0x7F7FFFFF))[0]

def one_op(op, x, y=0.0, consts=None):
    from src.vm_core import eval_program_single
    from src.config import PROG_LEN
    prog = np.zeros((PROG_LEN, 5), dtype=np.int32)
    prog[0] = [op, 0, 4, 5, 0]  # r0 = op(x=r4, y=r5)
    c = np.zeros(6, dtype=np.float32) if consts is None else np.array(consts, dtype=np.float32)
    return eval_program_single(prog, c, np.float32(x), np.float32(y))

class BitOpClampTests(unittest.TestCase):
    def test_bit_magic_clamps_exponent_all_ones(self):
        # bits(c2) - (bits(x)>>1) engineered to land on 0x7F800000
        # x=0 bits=0 -> result bits = bits(y); y=inf bits -> clamps to FLT_MAX
        r = one_op(11, 0.0, float("inf"))
        self.assertEqual(r, np.float32(FLT_MAX))
        r = one_op(11, 0.0, float("-inf"))
        self.assertEqual(r, np.float32(-FLT_MAX))
    def test_bit_xor_clamps(self):
        r = one_op(12, float("inf"), 0.0)  # inf ^ 0 = inf bits -> clamp
        self.assertEqual(r, np.float32(FLT_MAX))
    def test_shr1_passthrough_finite(self):
        r = one_op(14, 2.0, 0.0)
        exp = frombits(f32bits(2.0) >> 1)
        self.assertEqual(f32bits(float(r)), f32bits(float(exp)))
    def test_cvt_f2i_out_of_range_is_zero(self):
        self.assertEqual(one_op(15, 1e30), np.float32(0.0))
        self.assertEqual(one_op(15, float("inf")), np.float32(0.0))
        self.assertEqual(one_op(15, float("nan")), np.float32(0.0))
    def test_cvt_f2i_in_range(self):
        r = one_op(15, 3.7)
        self.assertEqual(f32bits(float(r)), 3)  # bits of int 3
    def test_cbrt_seed_preserves_sign_of_neg_zero(self):
        r = one_op(23, -0.0)
        self.assertTrue(bool(np.signbit(r)))
        r2 = one_op(23, 0.0)
        self.assertFalse(bool(np.signbit(r2)))
        self.assertEqual(f32bits(float(r)) & 0x7FFFFFFF, f32bits(float(r2)) & 0x7FFFFFFF)

if __name__ == "__main__":
    unittest.main()
