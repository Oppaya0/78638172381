import numpy as np
from numba import njit
from scipy.optimize import minimize, differential_evolution
from .config import (
    PROG_LEN, NUM_REGS, ALLOW_BIT_OPS, USE_ABS_ERROR, IS_2D, IS_PAIR,
    MAX_ERROR_LIMIT,
)
from .isa import (
    OP_COSTS, OP_NOP, OP_ADD, OP_SUB, OP_MUL, OP_FMA, OP_RCP,
    OP_MIN, OP_MAX, OP_BIT_MAGIC, OP_BIT_XOR, OP_BIT_AND, OP_SHR1,
    OP_CVT_F2I, OP_CVT_I2F, OP_SEL_LT, OP_LDEXP, OP_SINCOS, OP_ATAN2
)
from .vm_core import (
    eval_program_single, eval_program_pair, evaluate_individual, VALIDATION_X, VALIDATION_Y,
)

@njit(cache=True)
def evaluate_minimax_njit(prog, consts, X, Y, Z_true):
    n = X.shape[0]
    if n == 0:
        return np.inf

    for i in range(consts.shape[0]):
        if not np.isfinite(consts[i]):
            return np.inf
    for i in range(VALIDATION_X.shape[0]):
        if IS_PAIR:
            pred_s, pred_c = eval_program_pair(prog, consts, VALIDATION_X[i], VALIDATION_Y[i])
            if not np.isfinite(pred_s) or not np.isfinite(pred_c):
                return np.inf
        else:
            pred = eval_program_single(prog, consts, VALIDATION_X[i], VALIDATION_Y[i])
            if not np.isfinite(pred):
                return np.inf

    total_err = 0.0
    max_e = 0.0
    first_pred = np.float32(0.0)
    first_cos = np.float32(0.0)
    is_constant = True
    probe = min(32, n)
    for i in range(n):
        if IS_PAIR:
            pred, pred_cos = eval_program_pair(prog, consts, X[i], Y[i])
            if not np.isfinite(pred) or not np.isfinite(pred_cos):
                return np.inf
            if i == 0:
                first_pred, first_cos = pred, pred_cos
            elif i < probe and (pred != first_pred or pred_cos != first_cos):
                is_constant = False
            for output, value in ((0, pred), (1, pred_cos)):
                zt = float(Z_true[output, i])
                err = abs(float(value) - zt) if USE_ABS_ERROR else (abs(float(value) - zt) / max(abs(zt), 1e-3))
                total_err += err
                if err > MAX_ERROR_LIMIT:
                    return np.inf
                if err > max_e:
                    max_e = err
        else:
            pred = eval_program_single(prog, consts, X[i], Y[i])
            if not np.isfinite(pred):
                return np.inf
            if i == 0:
                first_pred = pred
            elif i < probe and pred != first_pred:
                is_constant = False
            zt = float(Z_true[i])
            err = abs(float(pred) - zt) if USE_ABS_ERROR else (abs(float(pred) - zt) / max(abs(zt), 1e-3))
            total_err += err
            if err > MAX_ERROR_LIMIT:
                return np.inf
            if err > max_e:
                max_e = err

    if is_constant:
        return 1e9
    return 0.75 * (total_err / (n * (2 if IS_PAIR else 1))) + 0.25 * max_e


def eliminate_dead_code(prog: np.ndarray):
    clean = prog.copy()
    live, cycles = ({0, 1} if IS_PAIR else {0}), 0.0
    for i in range(PROG_LEN - 1, -1, -1):
        op = clean[i, 0]
        if op == OP_NOP: continue
        dst = clean[i, 1]
        if op == OP_SINCOS:
            if 0 not in live and 1 not in live:
                clean[i, 0] = OP_NOP
                continue
            cycles += OP_COSTS[op]
            live.discard(0)
            live.discard(1)
            src = clean[i, 2]
            if 0 <= src < (NUM_REGS - 2): live.add(src)
            continue
        if dst not in live:
            clean[i, 0] = OP_NOP
            continue
        cycles += OP_COSTS[op]
        live.remove(dst)
        args = [clean[i, 2]]
        if op in (OP_ADD, OP_SUB, OP_MUL, OP_FMA, OP_MIN, OP_MAX, OP_BIT_MAGIC, OP_BIT_XOR, OP_BIT_AND, OP_SEL_LT, OP_LDEXP, OP_ATAN2):
            args.append(clean[i, 3])
        if op in (OP_FMA, OP_SEL_LT):
            args.append(clean[i, 4])
        for src in args:
            if 0 <= src < (NUM_REGS - 2): live.add(src)
    return clean, cycles

def _minimax_loss(prog, consts, X, Y, Z_true) -> float:
    return evaluate_minimax_njit(prog, consts, X, Y, Z_true)


def polish_constants(prog, init_consts, X, Y, Z_true, fast_mode: bool = False):
    best_c = init_consts.copy()
    best_loss = _minimax_loss(prog, best_c, X, Y, Z_true)
    used, bit_used, bit_mask_used = set(), set(), set()
    binary_ops = (OP_ADD, OP_SUB, OP_MUL, OP_MIN, OP_MAX, OP_BIT_MAGIC, OP_BIT_XOR, OP_BIT_AND, OP_LDEXP, OP_ATAN2)
    bit_ops = (OP_BIT_MAGIC, OP_BIT_XOR, OP_BIT_AND, OP_SHR1)
    for i in range(PROG_LEN):
        op = prog[i, 0]
        if op == OP_NOP:
            continue
        if op in (OP_FMA, OP_SEL_LT):
            operands = (2, 3, 4)
        elif op in binary_ops:
            operands = (2, 3)
        else:
            operands = (2,)
        for operand_pos in operands:
            operand = prog[i, operand_pos]
            if NUM_REGS <= operand < NUM_REGS + best_c.shape[0]:
                const_idx = operand - NUM_REGS
                used.add(const_idx)
                if op in bit_ops:
                    bit_used.add(const_idx)
                if op == OP_BIT_MAGIC and operand_pos == 3:
                    bit_mask_used.add(const_idx)

    if ALLOW_BIT_OPS:
        for c_idx in sorted(bit_used):
            if IS_2D and c_idx == 5:
                continue
            cur = int(np.array([best_c[c_idx]], dtype=np.float32).view(np.uint32)[0])
            step = 0x00100000
            while step >= 1:
                imp = False
                for s in (-1, 1):
                    cb = cur + s * step
                    if 0x10000000 <= cb <= 0xFE000000:
                        tc = best_c.copy()
                        tc[c_idx] = np.array([cb], dtype=np.uint32).view(np.float32)[0]
                        l = _minimax_loss(prog, tc, X, Y, Z_true)
                        if l < best_loss:
                            best_loss, best_c, cur, imp = l, tc, cb, True
                            break
                if not imp: step //= 2

    float_used = used if not ALLOW_BIT_OPS else used - bit_mask_used
    if IS_2D:
        float_used = float_used - {5}
    flist = sorted(float_used)
    if flist:
        has_cvt = any(prog[i, 0] in (OP_CVT_F2I, OP_CVT_I2F) for i in range(PROG_LEN))
        has_rcp = any(prog[i, 0] == OP_RCP for i in range(PROG_LEN))
        has_ldexp = any(prog[i, 0] == OP_LDEXP for i in range(PROG_LEN))
        x0 = np.array([float(best_c[i]) for i in flist], dtype=np.float64)
        de_maxiter = 35 if fast_mode else 160
        de_popsize = 10 if fast_mode else 14
        minimize_maxiter = 400 if fast_mode else 1600

        def fn(p):
            tc = best_c.copy()
            for k, idx in enumerate(flist): tc[idx] = np.float32(p[k])
            return _minimax_loss(prog, tc, X, Y, Z_true)

        if has_cvt:
            de = differential_evolution(fn, [(-2e9, 2e9)] * len(flist), maxiter=de_maxiter, popsize=de_popsize, tol=1e-5, polish=False, seed=42)
            res = minimize(fn, de.x if de.fun < best_loss else x0, method='Nelder-Mead', options={'maxiter': minimize_maxiter, 'xatol': 1.0, 'fatol': 1e-7})
        elif has_rcp or has_ldexp or not fast_mode:
            de = differential_evolution(fn, [(-15.0, 15.0)] * len(flist), maxiter=de_maxiter, popsize=de_popsize, tol=1e-6, polish=False, seed=42)
            start_pt = de.x if de.fun < best_loss else x0
            res = minimize(fn, start_pt, method='Powell', options={'maxiter': minimize_maxiter, 'ftol': 1e-10})
            if start_pt is not x0:
                res_x0 = minimize(fn, x0, method='Powell', options={'maxiter': minimize_maxiter // 2, 'ftol': 1e-10})
                if res_x0.fun < res.fun:
                    res = res_x0
        else:
            res = minimize(fn, x0, method='Powell', options={'maxiter': minimize_maxiter, 'ftol': 1e-9})

        cc = best_c.copy()
        for k, idx in enumerate(flist): cc[idx] = np.float32(res.x[k])
        if _minimax_loss(prog, cc, X, Y, Z_true) < best_loss: best_c = cc

    return best_c, evaluate_individual(prog, best_c, X, Y, Z_true)
