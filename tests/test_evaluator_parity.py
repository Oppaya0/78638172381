import unittest
import numpy as np
from src.config import PROG_LEN, MAX_ERROR_LIMIT, USE_ABS_ERROR, IS_PAIR
from src.vm_core import eval_program_single, evaluate_individual, run_million_exam
from src.optimizer import evaluate_minimax_njit


def reference_mean(prog, consts, X, Y, Z):
    # Independent loop: mean of per-point errors (no early exits).
    errs = []
    for i in range(X.shape[0]):
        pred = float(eval_program_single(prog, consts, X[i], Y[i]))
        zt = float(Z[0, i]) if IS_PAIR else float(Z[i])
        errs.append(abs(pred - zt) if USE_ABS_ERROR else abs(pred - zt) / max(abs(zt), 1e-3))
    return float(np.mean(errs))


class EvaluatorParityTests(unittest.TestCase):
    def setUp(self):
        rng = np.random.default_rng(7)
        self.X = rng.uniform(0.05, 20.0, 64).astype(np.float32)
        self.Y = np.zeros_like(self.X)
        # Target within ~1% of identity so errors stay under MAX_ERROR_LIMIT.
        self.Z = (self.X.astype(np.float64) * 1.01).astype(np.float32)
        self.prog = np.zeros((PROG_LEN, 5), dtype=np.int32)
        self.prog[0] = [1, 0, 4, 0, 0]  # r0 = x (finite/varying, ~1% off)
        self.consts = np.zeros(6, dtype=np.float32)

    def test_mean_matches_reference(self):
        got = evaluate_individual(self.prog, self.consts, self.X, self.Y, self.Z)
        exp = reference_mean(self.prog, self.consts, self.X, self.Y, self.Z)
        self.assertTrue(np.isfinite(got))
        self.assertAlmostEqual(got, exp, places=12)

    def test_minimax_is_blend_of_mean_and_max(self):
        mean = evaluate_individual(self.prog, self.consts, self.X, self.Y, self.Z)
        mini = evaluate_minimax_njit(self.prog, self.consts, self.X, self.Y, self.Z)
        # minimax = 0.75*mean + 0.25*max >= 0.75*mean, finite when mean finite
        self.assertTrue(np.isfinite(mini))
        self.assertGreaterEqual(mini, 0.75 * mean - 1e-12)

    def test_nonfinite_const_rejected(self):
        bad = self.consts.copy(); bad[0] = np.float32(np.inf)
        self.assertEqual(evaluate_individual(self.prog, bad, self.X, self.Y, self.Z), np.inf)
        self.assertEqual(evaluate_minimax_njit(self.prog, bad, self.X, self.Y, self.Z), np.inf)

    def test_over_limit_rejected(self):
        bad_Z = (self.X.astype(np.float64) * 100.0).astype(np.float32)
        got = evaluate_individual(self.prog, self.consts, self.X, self.Y, bad_Z)
        self.assertEqual(got, np.inf)

    def test_constant_program_rejected(self):
        prog = np.zeros((PROG_LEN, 5), dtype=np.int32)
        prog[0] = [1, 0, 6, 0, 0]  # r0 = c0 constant
        consts = np.array([1.0, 0, 0, 0, 0, 0], dtype=np.float32)
        # constant on probe => 1e9 sentinel (or inf if over limit first)
        got = evaluate_individual(prog, consts, self.X, self.Y, self.Z)
        self.assertIn(got, (1e9, np.inf))

    def test_exam_matches_reference(self):
        mean, mx = run_million_exam(self.prog, self.consts, self.X, self.Y, self.Z)
        f = 1.0 if USE_ABS_ERROR else 100.0
        exp_mean = reference_mean(self.prog, self.consts, self.X, self.Y, self.Z) * f
        self.assertAlmostEqual(mean, exp_mean, delta=max(1e-6, abs(exp_mean) * 1e-9))
        self.assertGreaterEqual(mx, mean)

    def test_exam_nan_program_is_inf(self):
        prog = np.zeros((PROG_LEN, 5), dtype=np.int32)
        prog[0] = [20, 0, 4, 6, 0]  # ldexp(x, c0); c0 out of [-1000,1000] -> NaN
        consts = np.array([1e9, 0, 0, 0, 0, 0], dtype=np.float32)
        mean, mx = run_million_exam(prog, consts, self.X, self.Y, self.Z)
        self.assertEqual(mean, np.inf)
        self.assertEqual(mx, np.inf)


if __name__ == "__main__":
    unittest.main()
