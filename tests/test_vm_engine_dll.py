import ctypes, unittest
from pathlib import Path
import numpy as np
from src.config import PROG_LEN, USE_ABS_ERROR, IS_PAIR
from src.vm_core import eval_program_single, eval_program_pair, run_million_exam

DLL = Path(__file__).resolve().parents[1] / "src" / "vm_engine.dll"


def _load():
    lib = ctypes.CDLL(str(DLL))
    lib.eval_batch.argtypes = [ctypes.POINTER(ctypes.c_int32), ctypes.c_int, ctypes.POINTER(ctypes.c_float),
        ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float),
        ctypes.c_int, ctypes.c_int]
    lib.eval_batch.restype = ctypes.c_int
    lib.run_exam.argtypes = [ctypes.POINTER(ctypes.c_int32), ctypes.c_int, ctypes.POINTER(ctypes.c_float),
        ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float),
        ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.POINTER(ctypes.c_double), ctypes.POINTER(ctypes.c_double)]
    lib.run_exam.restype = None
    return lib


@unittest.skipUnless(DLL.exists(), "vm_engine.dll absent")
class DllParityTests(unittest.TestCase):
    def setUp(self):
        self.lib = _load()
        rng = np.random.default_rng(3)
        self.X = rng.uniform(-3, 3, 256).astype(np.float32)
        self.Y = rng.uniform(-2, 2, 256).astype(np.float32)
        self.prog = np.zeros((PROG_LEN, 5), dtype=np.int32)
        self.prog[0] = [4, 1, 4, 4, 0]   # r1 = x*x
        self.prog[1] = [2, 0, 1, 5, 0]   # r0 = r1 + y
        self.consts = np.zeros(6, dtype=np.float32)

    def test_eval_batch_matches_python(self):
        n = self.X.shape[0]
        out = np.zeros((2, n), dtype=np.float32) if IS_PAIR else np.zeros(n, dtype=np.float32)
        p = np.ascontiguousarray(self.prog, dtype=np.int32); c = self.consts
        ok = self.lib.eval_batch(p.ctypes.data_as(ctypes.POINTER(ctypes.c_int32)), PROG_LEN,
            c.ctypes.data_as(ctypes.POINTER(ctypes.c_float)),
            self.X.ctypes.data_as(ctypes.POINTER(ctypes.c_float)),
            self.Y.ctypes.data_as(ctypes.POINTER(ctypes.c_float)),
            out.ctypes.data_as(ctypes.POINTER(ctypes.c_float)), n, 1 if IS_PAIR else 0)
        self.assertEqual(ok, 1)
        for i in range(n):
            if IS_PAIR:
                s, co = eval_program_pair(self.prog, self.consts, self.X[i], self.Y[i])
                self.assertEqual(float(out[0, i]), float(s)); self.assertEqual(float(out[1, i]), float(co))
            else:
                self.assertEqual(float(out[i]), float(eval_program_single(self.prog, self.consts, self.X[i], self.Y[i])))

    def test_run_exam_matches_python(self):
        n = self.X.shape[0]
        if IS_PAIR:
            Z = np.stack([np.sin(self.X), np.cos(self.X)]).astype(np.float32)
        else:
            Z = (self.X.astype(np.float64) ** 2 + self.Y).astype(np.float32)
        p = np.ascontiguousarray(self.prog, dtype=np.int32)
        me, mx = ctypes.c_double(0), ctypes.c_double(0)
        self.lib.run_exam(p.ctypes.data_as(ctypes.POINTER(ctypes.c_int32)), PROG_LEN,
            self.consts.ctypes.data_as(ctypes.POINTER(ctypes.c_float)),
            self.X.ctypes.data_as(ctypes.POINTER(ctypes.c_float)),
            self.Y.ctypes.data_as(ctypes.POINTER(ctypes.c_float)),
            np.ascontiguousarray(Z).ctypes.data_as(ctypes.POINTER(ctypes.c_float)),
            n, 1 if IS_PAIR else 0, 1 if USE_ABS_ERROR else 0, ctypes.byref(me), ctypes.byref(mx))
        pmean, pmax = run_million_exam(self.prog, self.consts, self.X, self.Y, Z)
        self.assertAlmostEqual(float(me.value), float(pmean), places=9)
        self.assertAlmostEqual(float(mx.value), float(pmax), places=9)


if __name__ == "__main__":
    unittest.main()
