import numpy as np
from numba import njit, prange
from config import NUM_ISLANDS, ISLAND_POP, PROG_LEN, NUM_REGS, NUM_CONSTS, NUM_OPS, ALLOW_BIT_OPS, IS_2D, USE_ABS_ERROR
from isa import (
    OP_NOP, OP_MOV, OP_ADD, OP_SUB, OP_MUL, OP_FMA, OP_RCP, OP_MAX0, OP_ABS,
    OP_MIN, OP_MAX, OP_BIT_MAGIC, OP_BIT_XOR, OP_BIT_AND, OP_SHR1, OP_CVT_F2I, OP_CVT_I2F,
    OP_SEL_LT
)

@njit(inline='always')
def f2i(val: np.float32) -> np.int32:
    return np.float32(val).view(np.int32)

@njit(inline='always')
def i2f(val: np.int32) -> np.float32:
    return np.int32(val).view(np.float32)

@njit(inline='always')
def get_val(idx: int, r0, r1, r2, r3, r4, r5, c0, c1, c2, c3, c4, c5) -> np.float32:
    if idx == 0: return r0
    if idx == 1: return r1
    if idx == 2: return r2
    if idx == 3: return r3
    if idx == 4: return r4
    if idx == 5: return r5
    if idx == 6: return c0
    if idx == 7: return c1
    if idx == 8: return c2
    if idx == 9: return c3
    if idx == 10: return c4
    return c5

@njit(fastmath=False, cache=True)
def eval_program_single(prog: np.ndarray, consts: np.ndarray, x: np.float32, y: np.float32) -> np.float32:
    r0, r1, r2, r3, r4, r5 = x, np.float32(0.0), np.float32(0.0), np.float32(0.0), x, y
    c0, c1, c2, c3, c4, c5 = consts[0], consts[1], consts[2], consts[3], consts[4], consts[5]

    for i in range(PROG_LEN):
        op = prog[i, 0]
        if op == OP_NOP: continue
        dst = prog[i, 1]
        v1 = get_val(prog[i, 2], r0, r1, r2, r3, r4, r5, c0, c1, c2, c3, c4, c5)
        v2 = get_val(prog[i, 3], r0, r1, r2, r3, r4, r5, c0, c1, c2, c3, c4, c5)
        res = np.float32(0.0)

        if op == OP_MOV: res = v1
        elif op == OP_ADD: res = v1 + v2
        elif op == OP_SUB: res = v1 - v2
        elif op == OP_MUL: res = v1 * v2
        elif op == OP_FMA:
            res = v1 * v2 + get_val(prog[i, 4], r0, r1, r2, r3, r4, r5, c0, c1, c2, c3, c4, c5)
        elif op == OP_SEL_LT:
            v3 = get_val(prog[i, 4], r0, r1, r2, r3, r4, r5, c0, c1, c2, c3, c4, c5)
            res = v2 if v1 < np.float32(0.0) else v3
        elif op == OP_RCP:
            if abs(v1) < np.float32(1e-5): return np.float32(np.nan)
            res = np.float32(1.0) / v1
        elif op == OP_MAX0: res = v1 if v1 > np.float32(0.0) else np.float32(0.0)
        elif op == OP_ABS: res = abs(v1)
        elif op == OP_MIN: res = v1 if v1 < v2 else v2
        elif op == OP_MAX: res = v1 if v1 > v2 else v2
        elif op == OP_BIT_MAGIC: res = i2f(f2i(v2) - (f2i(v1) >> np.int32(1)))
        elif op == OP_BIT_XOR: res = i2f(f2i(v1) ^ f2i(v2))
        elif op == OP_BIT_AND: res = i2f(f2i(v1) & f2i(v2))
        elif op == OP_SHR1: res = i2f(f2i(v1) >> np.int32(1))
        elif op == OP_CVT_F2I:
            if -2147483000.0 <= v1 <= 2147483000.0: res = i2f(np.int32(v1))
            else: return np.float32(np.nan)
        elif op == OP_CVT_I2F: res = np.float32(f2i(v1))

        if dst == 0: r0 = res
        elif dst == 1: r1 = res
        elif dst == 2: r2 = res
        elif dst == 3: r3 = res
    return r0

@njit(cache=True)
def evaluate_individual(prog: np.ndarray, consts: np.ndarray, X: np.ndarray, Y: np.ndarray, Z_true: np.ndarray) -> float:
    n = X.shape[0]
    total_err, first_pred, is_constant = 0.0, np.float32(0.0), True
    probe = min(32, n)
    for i in range(probe):
        pred = eval_program_single(prog, consts, X[i], Y[i])
        if np.isnan(pred) or np.isinf(pred): return 1e12
        if i == 0: first_pred = pred
        elif pred != first_pred: is_constant = False
        zt = float(Z_true[i])
        total_err += abs(float(pred) - zt) if USE_ABS_ERROR else (abs(float(pred) - zt) / max(abs(zt), 1e-3))
    if is_constant: return 1e9
    for i in range(probe, n):
        pred = eval_program_single(prog, consts, X[i], Y[i])
        if np.isnan(pred) or np.isinf(pred): return 1e12
        zt = float(Z_true[i])
        total_err += abs(float(pred) - zt) if USE_ABS_ERROR else (abs(float(pred) - zt) / max(abs(zt), 1e-3))
    return total_err / n

@njit(cache=True)
def seed_2d_skeleton(prog: np.ndarray, consts: np.ndarray, mode: int):
    for i in range(PROG_LEN):
        prog[i, 0] = OP_NOP
    if mode == 0:
        consts[0] = np.float32(1e-6)
        consts[1] = np.float32(0.97239411)
        consts[2] = np.float32(-0.19194795)
        consts[3] = np.float32(1.5707963)
        consts[4] = np.float32(3.1415927)
        consts[5] = i2f(np.int32(-2147483648))
        prog[0] = np.array([OP_ABS, 1, 4, 0, 0], dtype=np.int32)
        prog[1] = np.array([OP_ABS, 2, 5, 0, 0], dtype=np.int32)
        prog[2] = np.array([OP_MIN, 3, 1, 2, 0], dtype=np.int32)
        prog[3] = np.array([OP_MAX, 0, 1, 2, 0], dtype=np.int32)
        prog[4] = np.array([OP_ADD, 0, 0, 6, 0], dtype=np.int32)
        prog[5] = np.array([OP_RCP, 0, 0, 0, 0], dtype=np.int32)
        prog[6] = np.array([OP_MUL, 3, 3, 0, 0], dtype=np.int32)
        prog[7] = np.array([OP_MUL, 0, 3, 3, 0], dtype=np.int32)
        prog[8] = np.array([OP_FMA, 0, 0, 8, 7], dtype=np.int32)
        prog[9] = np.array([OP_MUL, 0, 0, 3, 0], dtype=np.int32)
        prog[10] = np.array([OP_SUB, 1, 1, 2, 0], dtype=np.int32)
        prog[11] = np.array([OP_SUB, 2, 9, 0, 0], dtype=np.int32)
        prog[12] = np.array([OP_SEL_LT, 0, 1, 2, 0], dtype=np.int32)
        prog[13] = np.array([OP_SUB, 2, 10, 0, 0], dtype=np.int32)
        prog[14] = np.array([OP_SEL_LT, 0, 4, 2, 0], dtype=np.int32)
        prog[15] = np.array([OP_BIT_AND, 2, 5, 11, 0], dtype=np.int32)
        prog[16] = np.array([OP_BIT_XOR, 0, 0, 2, 0], dtype=np.int32)
    elif mode == 1:
        consts[0] = np.float32(0.28125)
        consts[1] = np.float32(1e-6)
        consts[2] = np.float32(1.5707963)
        consts[3] = np.float32(3.1415927)
        consts[4] = i2f(np.int32(-2147483648))
        consts[5] = np.float32(0.0)
        prog[0] = np.array([OP_ABS, 1, 4, 0, 0], dtype=np.int32)
        prog[1] = np.array([OP_ABS, 2, 5, 0, 0], dtype=np.int32)
        prog[2] = np.array([OP_MIN, 3, 1, 2, 0], dtype=np.int32)
        prog[3] = np.array([OP_MAX, 0, 1, 2, 0], dtype=np.int32)
        prog[4] = np.array([OP_SUB, 1, 1, 2, 0], dtype=np.int32)
        prog[5] = np.array([OP_MUL, 2, 3, 3, 0], dtype=np.int32)
        prog[6] = np.array([OP_MUL, 3, 3, 0, 0], dtype=np.int32)
        prog[7] = np.array([OP_MUL, 0, 0, 0, 0], dtype=np.int32)
        prog[8] = np.array([OP_FMA, 0, 6, 2, 0], dtype=np.int32)
        prog[9] = np.array([OP_ADD, 0, 0, 7, 0], dtype=np.int32)
        prog[10] = np.array([OP_RCP, 0, 0, 0, 0], dtype=np.int32)
        prog[11] = np.array([OP_MUL, 0, 3, 0, 0], dtype=np.int32)
        prog[12] = np.array([OP_SUB, 2, 8, 0, 0], dtype=np.int32)
        prog[13] = np.array([OP_SEL_LT, 0, 1, 2, 0], dtype=np.int32)
        prog[14] = np.array([OP_SUB, 2, 9, 0, 0], dtype=np.int32)
        prog[15] = np.array([OP_SEL_LT, 0, 4, 2, 0], dtype=np.int32)
        prog[16] = np.array([OP_BIT_AND, 2, 10, 5, 0], dtype=np.int32)
        prog[17] = np.array([OP_BIT_XOR, 0, 0, 2, 0], dtype=np.int32)
    elif mode == 2:
        consts[0] = np.float32(0.875)
        consts[1] = np.float32(0.5)
        consts[2] = np.float32(0.0)
        consts[3] = np.float32(1.0)
        consts[4] = np.float32(0.0)
        consts[5] = np.float32(0.0)
        prog[0] = np.array([OP_ABS, 1, 4, 0, 0], dtype=np.int32)
        prog[1] = np.array([OP_ABS, 2, 5, 0, 0], dtype=np.int32)
        prog[2] = np.array([OP_MAX, 3, 1, 2, 0], dtype=np.int32)
        prog[3] = np.array([OP_MIN, 1, 1, 2, 0], dtype=np.int32)
        prog[4] = np.array([OP_FMA, 0, 3, 6, 8], dtype=np.int32)
        prog[5] = np.array([OP_FMA, 0, 1, 7, 0], dtype=np.int32)
        prog[6] = np.array([OP_MAX, 0, 0, 3, 0], dtype=np.int32)
    elif mode == 3:
        consts[0] = np.float32(1e-12)
        consts[1] = np.float32(1.5)
        consts[2] = np.float32(-0.5)
        consts[3] = np.float32(0.0)
        consts[4] = i2f(np.int32(0x5f3759df))
        consts[5] = np.float32(0.0)
        prog[0] = np.array([OP_MUL, 1, 4, 4, 0], dtype=np.int32)
        prog[1] = np.array([OP_FMA, 1, 5, 5, 1], dtype=np.int32)
        prog[2] = np.array([OP_ADD, 1, 1, 6, 0], dtype=np.int32)
        prog[3] = np.array([OP_BIT_MAGIC, 2, 1, 10, 0], dtype=np.int32)
        prog[4] = np.array([OP_MUL, 3, 2, 2, 0], dtype=np.int32)
        prog[5] = np.array([OP_MUL, 3, 3, 1, 0], dtype=np.int32)
        prog[6] = np.array([OP_FMA, 3, 3, 8, 7], dtype=np.int32)
        prog[7] = np.array([OP_MUL, 2, 2, 3, 0], dtype=np.int32)
        prog[8] = np.array([OP_MUL, 0, 1, 2, 0], dtype=np.int32)
    elif mode == 4:
        consts[0] = np.float32(1.1920929e-7)
        consts[1] = np.float32(-126.942695)
        consts[2] = np.float32(8388608.0)
        consts[3] = np.float32(1064872507.0)
        consts[4] = np.float32(0.0)
        consts[5] = np.float32(0.0)
        prog[0] = np.array([OP_CVT_I2F, 1, 4, 0, 0], dtype=np.int32)
        prog[1] = np.array([OP_FMA, 1, 1, 6, 7], dtype=np.int32)
        prog[2] = np.array([OP_MUL, 1, 1, 5, 0], dtype=np.int32)
        prog[3] = np.array([OP_FMA, 1, 1, 8, 9], dtype=np.int32)
        prog[4] = np.array([OP_CVT_F2I, 0, 1, 0, 0], dtype=np.int32)
@njit(cache=True)
def mutate_genome(prog: np.ndarray, consts: np.ndarray, mut_rate: float, start_idx: int, macro_prob: float):
    total_inputs = NUM_REGS + NUM_CONSTS
    if np.random.random() < macro_prob:
        last_idx = -1
        for i in range(PROG_LEN - 1, start_idx - 1, -1):
            if prog[i, 0] != OP_NOP:
                last_idx = i
                break
        if start_idx <= last_idx <= PROG_LEN - 4:
            ca, cb = 6 + np.random.randint(0, 4), 6 + np.random.randint(0, 4)
            rm = np.random.random()
            if rm < 0.45:
                prog[last_idx + 1] = np.array([OP_MUL, 1, 4, 4, 0], dtype=np.int32)
                prog[last_idx + 2] = np.array([OP_FMA, 2, 1, ca, cb], dtype=np.int32)
                prog[last_idx + 3] = np.array([OP_RCP, 2, 2, 0, 0], dtype=np.int32)
                prog[last_idx + 4] = np.array([OP_MUL, 0, 0, 2, 0], dtype=np.int32)
            elif rm < 0.80:
                prog[last_idx + 1] = np.array([OP_MUL, 1, 4, 4, 0], dtype=np.int32)
                prog[last_idx + 2] = np.array([OP_FMA, 0, 0, 1, ca], dtype=np.int32)
            else:
                prog[last_idx + 1] = np.array([OP_FMA, 0, 0, ca, cb], dtype=np.int32)

    for i in range(start_idx, PROG_LEN):
        if np.random.random() < mut_rate:
            ch = np.random.random()
            if ch < 0.35:
                ro = np.random.random()
                prog[i, 0] = OP_NOP if ro < 0.2 else (OP_FMA if ro < 0.55 else (OP_RCP if ro < 0.72 else np.random.randint(1, NUM_OPS)))
            elif ch < 0.55: prog[i, 1] = np.random.randint(0, NUM_REGS - 2)
            elif ch < 0.75:
                prog[i, 2] = (4 if np.random.random() < 0.5 else 5) if (IS_2D and np.random.random() < 0.35) else (4 if np.random.random() < 0.25 else np.random.randint(0, total_inputs))
            elif ch < 0.90:
                if ALLOW_BIT_OPS and prog[i, 0] == OP_BIT_MAGIC and np.random.random() < 0.75:
                    prog[i, 3] = 10 if np.random.random() < 0.5 else 11
                elif IS_2D and np.random.random() < 0.30:
                    prog[i, 3] = 4 if np.random.random() < 0.5 else 5
                else:
                    prog[i, 3] = 4 if np.random.random() < 0.20 else np.random.randint(0, total_inputs)
            else: prog[i, 4] = np.random.randint(0, total_inputs)

    for c in range(4):
        if np.random.random() < mut_rate:
            rc = np.random.random()
            if rc < 0.15 and ALLOW_BIT_OPS: consts[c] = np.float32(np.random.uniform(-1.5e9, 1.5e9))
            elif rc < 0.65: consts[c] *= np.float32(1.0 + np.random.normal(0.0, 0.06))
            else: consts[c] += np.float32(np.random.normal(0.0, 0.12))

    if ALLOW_BIT_OPS:
        for c in range(4, 5 if IS_2D else 6):
            if np.random.random() < mut_rate:
                if np.random.random() < 0.20:
                    consts[c] = i2f(np.int32(-2147483648))
                else:
                    nb = f2i(consts[c]) + np.int32(np.random.randint(-0x00100000, 0x00100000))
                    if 0x10000000 <= nb <= 0x7E000000: consts[c] = i2f(nb)

@njit(parallel=True, cache=True)
def evolve_islands_step(progs, consts, fitness, mut_rates, locked_prefixes, macro_prob, X, Y, Z_true, steps, seed_offset):
    for isl in prange(NUM_ISLANDS):
        np.random.seed(seed_offset + isl * 1337)
        m_rate, start_idx = mut_rates[isl], locked_prefixes[isl]
        c_prog = np.empty((PROG_LEN, 5), dtype=np.int32)
        c_const = np.empty(NUM_CONSTS, dtype=np.float32)

        for _ in range(steps):
            i1, i2, i3 = np.random.randint(0, ISLAND_POP), np.random.randint(0, ISLAND_POP), np.random.randint(0, ISLAND_POP)
            b = i2 if fitness[isl, i2] < fitness[isl, i1] else i1
            if fitness[isl, i3] < fitness[isl, b]: b = i3
            w = i2 if fitness[isl, i2] > fitness[isl, i1] else i1
            if fitness[isl, i3] > fitness[isl, w]: w = i3
            if b == w: continue

            for r in range(PROG_LEN):
                for col in range(5): c_prog[r, col] = progs[isl, b, r, col]
            for c in range(NUM_CONSTS): c_const[c] = consts[isl, b, c]

            if np.random.random() < 0.4 and start_idx < PROG_LEN - 1:
                mate = np.random.randint(0, ISLAND_POP)
                cut = np.random.randint(start_idx + 1, PROG_LEN)
                for r in range(cut, PROG_LEN):
                    for col in range(5): c_prog[r, col] = progs[isl, mate, r, col]
                for c in range(NUM_CONSTS):
                    if np.random.random() < 0.5: c_const[c] = consts[isl, mate, c]

            mutate_genome(c_prog, c_const, m_rate, start_idx, macro_prob)
            fit = evaluate_individual(c_prog, c_const, X, Y, Z_true)
            if fit <= fitness[isl, w]:
                for r in range(PROG_LEN):
                    for col in range(5): progs[isl, w, r, col] = c_prog[r, col]
                for c in range(NUM_CONSTS): consts[isl, w, c] = c_const[c]
                fitness[isl, w] = fit

@njit(parallel=True, cache=True)
def run_million_exam(prog, consts, X_val, Y_val, Z_val):
    n = X_val.shape[0]
    errs = np.empty(n, dtype=np.float64)
    for i in prange(n):
        pred = eval_program_single(prog, consts, X_val[i], Y_val[i])
        zt = float(Z_val[i])
        errs[i] = abs(float(pred) - zt) if USE_ABS_ERROR else (abs(float(pred) - zt) / max(abs(zt), 1e-3))
    f = 100.0 if not USE_ABS_ERROR else 1.0
    return np.mean(errs) * f, np.max(errs) * f
