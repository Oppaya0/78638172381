import numpy as np
from scipy.optimize import minimize, differential_evolution
from config import PROG_LEN, NUM_REGS, ALLOW_BIT_OPS, IS_2D
from isa import (
    OP_COSTS, OP_NOP, OP_ADD, OP_SUB, OP_MUL, OP_FMA, OP_RCP,
    OP_MIN, OP_MAX, OP_BIT_MAGIC, OP_BIT_XOR, OP_BIT_AND, OP_CVT_F2I, OP_CVT_I2F
)
from vm_core import eval_program_single, evaluate_individual

def eliminate_dead_code(prog: np.ndarray):
    clean = prog.copy()
    live, cycles = {0}, 0.0
    for i in range(PROG_LEN - 1, -1, -1):
        op = clean[i, 0]
        if op == OP_NOP: continue
        dst = clean[i, 1]
        if dst not in live:
            clean[i, 0] = OP_NOP
            continue
        cycles += OP_COSTS[op]
        live.remove(dst)
        args = [clean[i, 2]]
        if op in (OP_ADD, OP_SUB, OP_MUL, OP_FMA, OP_MIN, OP_MAX, OP_BIT_MAGIC, OP_BIT_XOR, OP_BIT_AND):
            args.append(clean[i, 3])
        if op == OP_FMA:
            args.append(clean[i, 4])
        for src in args:
            if 0 <= src < (NUM_REGS - 2): live.add(src)
    return clean, cycles

def _minimax_loss(prog, consts, X, Y, Z_true) -> float:
    base = evaluate_individual(prog, consts, X, Y, Z_true)
    if base >= 1e8: return base
    max_e = 0.0
    for i in range(0, X.shape[0], 4):
        pred = float(eval_program_single(prog, consts, X[i], Y[i]))
        if np.isnan(pred) or np.isinf(pred): return 1e12
        zt = float(Z_true[i])
        err = abs(pred - zt) if IS_2D else (abs(pred - zt) / max(abs(zt), 1e-3))
        if err > max_e: max_e = err
    return 0.75 * base + 0.25 * max_e

def polish_constants(prog, init_consts, X, Y, Z_true):
    best_c = init_consts.copy()
    best_loss = _minimax_loss(prog, best_c, X, Y, Z_true)
    used = {prog[i, p] - NUM_REGS for i in range(PROG_LEN) if prog[i, 0] != OP_NOP for p in (2, 3, 4) if prog[i, p] >= NUM_REGS}

    if ALLOW_BIT_OPS:
        for c_idx in (4, 5):
            if c_idx not in used: continue
            cur = int(np.array([best_c[c_idx]], dtype=np.float32).view(np.int32)[0])
            step = 0x00100000
            while step >= 1:
                imp = False
                for s in (-1, 1):
                    cb = cur + s * step
                    if 0x10000000 <= cb <= 0x7E000000:
                        tc = best_c.copy()
                        tc[c_idx] = np.array([cb], dtype=np.int32).view(np.float32)[0]
                        l = _minimax_loss(prog, tc, X, Y, Z_true)
                        if l < best_loss:
                            best_loss, best_c, cur, imp = l, tc, cb, True
                            break
                if not imp: step //= 2

    flist = sorted([i for i in used if i < 4])
    if flist:
        has_cvt = any(prog[i, 0] in (OP_CVT_F2I, OP_CVT_I2F) for i in range(PROG_LEN))
        has_rcp = any(prog[i, 0] == OP_RCP for i in range(PROG_LEN))
        x0 = np.array([float(best_c[i]) for i in flist], dtype=np.float64)

        def fn(p):
            tc = best_c.copy()
            for k, idx in enumerate(flist): tc[idx] = np.float32(p[k])
            return _minimax_loss(prog, tc, X, Y, Z_true)

        if has_cvt:
            de = differential_evolution(fn, [(-2e9, 2e9)] * len(flist), maxiter=120, popsize=12, tol=1e-5, polish=False, seed=42)
            res = minimize(fn, de.x if de.fun < best_loss else x0, method='Nelder-Mead', options={'maxiter': 1500, 'xatol': 1.0, 'fatol': 1e-7})
        elif has_rcp:
            de = differential_evolution(fn, [(-15.0, 15.0)] * len(flist), maxiter=100, popsize=12, tol=1e-5, polish=False, seed=42)
            res = minimize(fn, de.x if de.fun < best_loss else x0, method='Powell', options={'maxiter': 1000, 'ftol': 1e-9})
        else:
            res = minimize(fn, x0, method='Powell', options={'maxiter': 1000, 'ftol': 1e-9})

        cc = best_c.copy()
        for k, idx in enumerate(flist): cc[idx] = np.float32(res.x[k])
        if _minimax_loss(prog, cc, X, Y, Z_true) < best_loss: best_c = cc

    return best_c, evaluate_individual(prog, best_c, X, Y, Z_true)

