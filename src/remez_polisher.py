import os
import json
import numpy as np
from numba import njit
from scipy.optimize import minimize
from pathlib import Path
from .config import PRESET_NAME, IS_2D, IS_PAIR, ALLOW_BIT_OPS, USE_ABS_ERROR, MAX_ERROR_REPORT_LIMIT, X_MIN, X_MAX, Y_MIN, Y_MAX, PROG_LEN, NUM_REGS, USE_LOG_GRID, target_function
from .isa import OP_NOP, OP_BIT_MAGIC
from .vm_core import eval_program_single, eval_program_pair, run_million_exam
from .codegen import generate_cpp_header
from scripts.sync_hof import _record_score

PROJECT_ROOT = Path(__file__).resolve().parents[1]
HOF_FILE = PROJECT_ROOT / "hall_of_fame.json"


@njit(fastmath=False)
def _eval_vec_single_jit(prog, consts, X, Y):
    n = X.shape[0]
    out = np.empty(n, dtype=np.float32)
    for i in range(n):
        v = eval_program_single(prog, consts, X[i], Y[i])
        if np.isnan(v) or np.isinf(v):
            out[0] = np.nan
            return out
        out[i] = v
    return out


@njit(fastmath=False)
def _eval_vec_pair_jit(prog, consts, X, Y):
    n = X.shape[0]
    out = np.empty((2, n), dtype=np.float32)
    for i in range(n):
        sin_value, cos_value = eval_program_pair(prog, consts, X[i], Y[i])
        if not np.isfinite(sin_value) or not np.isfinite(cos_value):
            out[0, 0] = np.nan
            return out
        out[0, i] = sin_value
        out[1, i] = cos_value
    return out


def _build_dense_grid(n_pts=32768):
    rng = np.random.default_rng(2026)
    if IS_2D:
        if PRESET_NAME in ("fast_pow", "fast_quat_slerp_approx"):
            x = rng.uniform(X_MIN, X_MAX, n_pts).astype(np.float32)
            y = rng.uniform(Y_MIN, Y_MAX, n_pts).astype(np.float32)
        else:
            n_edge = n_pts // 6
            x = np.concatenate([rng.uniform(X_MIN, X_MAX, n_pts - n_edge).astype(np.float32), rng.uniform(-1e-3, 1e-3, n_edge).astype(np.float32)])
            y = np.concatenate([rng.uniform(Y_MIN, Y_MAX, n_pts - n_edge).astype(np.float32), rng.uniform(-1e-3, 1e-3, n_edge).astype(np.float32)])
    else:
        x = (np.geomspace if USE_LOG_GRID else np.linspace)(X_MIN, X_MAX, n_pts).astype(np.float32)
        y = np.zeros_like(x, dtype=np.float32)
    values = target_function(x, y)
    z = np.stack((values[0].astype(np.float32), values[1].astype(np.float32))) if IS_PAIR else values.astype(np.float32)
    return x, y, z


def _eval_vec(prog, consts, X, Y):
    if IS_PAIR:
        out = _eval_vec_pair_jit(prog, consts, X, Y)
        return None if np.isnan(out[0, 0]) else out
    out = _eval_vec_single_jit(prog, consts, X, Y)
    return None if np.isnan(out[0]) else out


def _normalize_prog_shape(raw_prog) -> np.ndarray:
    arr = np.array(raw_prog, dtype=np.int32)
    if arr.ndim != 2 or arr.shape[1] != 5:
        return np.zeros((PROG_LEN, 5), dtype=np.int32)
    if arr.shape[0] == PROG_LEN:
        return arr
    if arr.shape[0] < PROG_LEN:
        padded = np.zeros((PROG_LEN, 5), dtype=np.int32)
        padded[:arr.shape[0]] = arr
        return padded
    return arr[:PROG_LEN].copy()


def polish_minimax_irls(prog: np.ndarray, init_consts: np.ndarray, X, Y, Z_true, iters=8):
    used = set()
    for i in range(prog.shape[0]):
        op = prog[i, 0]
        if op == OP_NOP:
            continue
        for p in (2, 3, 4):
            const_idx = prog[i, p] - NUM_REGS
            if not 0 <= const_idx < init_consts.shape[0]:
                continue
            if IS_2D and const_idx == 5:
                continue
            if ALLOW_BIT_OPS and op == OP_BIT_MAGIC and p == 3:
                continue
            used.add(const_idx)
    used = sorted(used)
    if not used:
        return init_consts

    best_c = init_consts.copy()
    weights = np.ones(X.shape[0], dtype=np.float64)

    def get_err(c):
        pred = _eval_vec(prog, c, X, Y)
        if pred is None:
            return None
        diff = np.abs(pred.astype(np.float64) - Z_true.astype(np.float64))
        return diff if USE_ABS_ERROR else (diff / np.maximum(np.abs(Z_true.astype(np.float64)), 1e-3))

    err0 = get_err(best_c)
    if err0 is None:
        return best_c
    best_max = float(np.max(err0))
    best_mean = float(np.mean(err0))

    for step in range(iters):
        def weighted_loss(p):
            tc = best_c.copy()
            for k, idx in enumerate(used):
                tc[idx] = np.float32(p[k])
            e = get_err(tc)
            if e is None:
                return 1e12
            return float(np.sum(weights * (e ** 2))) + 0.15 * float(np.max(e))

        x0 = np.array([float(best_c[i]) for i in used], dtype=np.float64)
        res = minimize(weighted_loss, x0, method="Powell", options={"maxiter": 1200, "ftol": 1e-10})
        cand = best_c.copy()
        for k, idx in enumerate(used):
            cand[idx] = np.float32(res.x[k])

        e_new = get_err(cand)
        if e_new is not None:
            mx, mn = float(np.max(e_new)), float(np.mean(e_new))
            if mx < best_max or (mx <= best_max * 1.02 and mn < best_mean):
                best_c, best_max, best_mean = cand, mx, mn
                weights *= np.power(np.maximum(e_new / max(mx, 1e-12), 1e-3), 0.65)
                weights /= np.mean(weights)

    return best_c


def run_remez_pass():
    if not os.path.exists(HOF_FILE):
        print(f"[!] Файл {HOF_FILE} не найден. Дождитесь завершения хотя бы 1 раунда meta_evolver.py.")
        return

    with open(HOF_FILE, "r", encoding="utf-8") as f:
        hof = json.load(f)

    preset_hof = hof.get(PRESET_NAME)
    if not preset_hof:
        print(f"[!] В {HOF_FILE} пока нет записей для {PRESET_NAME}.")
        return

    grid_pts = 32768 if (USE_LOG_GRID or IS_2D) else 8192
    print(f"[*] Запуск минимаксной доводки Чебышёва/IRLS для {PRESET_NAME} ({grid_pts} точек)...")
    X_d, Y_d, Z_d = _build_dense_grid(grid_pts)
    rng = np.random.default_rng(42)
    X_val = rng.uniform(X_MIN, X_MAX, 1_000_000).astype(np.float32)
    Y_val = rng.uniform(Y_MIN, Y_MAX, 1_000_000).astype(np.float32) if IS_2D else np.zeros(1_000_000, dtype=np.float32)
    values = target_function(X_val, Y_val)
    Z_val = np.stack((values[0].astype(np.float32), values[1].astype(np.float32))) if IS_PAIR else values.astype(np.float32)

    unit = "abs" if USE_ABS_ERROR else "%"
    updated = False
    for idx_t, (t_name, t_data) in enumerate(preset_hof.items(), 1):
        if "prog" not in t_data or "consts" not in t_data:
            print(f"    [-] {t_name}: нет сохранённого байткода (добавим сохранение prog/consts в meta_evolver).")
            continue
        prog = _normalize_prog_shape(t_data["prog"])
        consts = np.array(t_data["consts"], dtype=np.float32)
        new_c = polish_minimax_irls(prog, consts, X_d, Y_d, Z_d)
        me, mxe = run_million_exam(prog, new_c, X_val, Y_val, Z_val)
        candidate = dict(t_data, mean=me, max=mxe)
        if (
            not np.isfinite(me)
            or not np.isfinite(mxe)
            or mxe > MAX_ERROR_REPORT_LIMIT
            or _record_score(PRESET_NAME, candidate) is None
        ):
            print(f"    [-] {t_name}: max error {mxe:.6g} exceeds the v6.3 gate.")
            continue
        old_score = _record_score(PRESET_NAME, t_data)
        new_score = _record_score(PRESET_NAME, candidate)
        if old_score is None or new_score < old_score:
            print(f"    [+] {t_name} УЛУЧШЕН: Mean {t_data['mean']:.5f} -> {me:.5f} {unit} | Max {t_data['max']:.5f} -> {mxe:.5f} {unit}")
            t_data["prog"] = prog.tolist()
            t_data["consts"] = new_c.tolist()
            t_data["mean"] = float(me)
            t_data["max"] = float(mxe)
            t_data["cpp"] = generate_cpp_header(prog, new_c, f"{PRESET_NAME}_tier{idx_t}")
            updated = True
        else:
            print(f"    [=] {t_name}: константы уже на оптимуме (Max={t_data['max']:.5f} {unit}).")

    if updated:
        with open(HOF_FILE, "w", encoding="utf-8") as f:
            json.dump(hof, f, indent=2, ensure_ascii=False)
        out_fn = PROJECT_ROOT / "include" / f"{PRESET_NAME}_kernels.hpp"
        dim = "2D" if IS_2D else "1D"
        with open(out_fn, "w", encoding="utf-8") as f:
            f.write(f"// Remez-Polished Hall-of-Fame Kernels ({dim}) for {PRESET_NAME}\n#pragma once\n#include <cmath>\n#include <cstdint>\n#include <cstring>\n#include <immintrin.h>\n\n")
            for t_name, t_data in preset_hof.items():
                f.write(f"// {t_name} | Cycles: {t_data['cyc']:.1f} | Mean: {t_data['mean']:.5f} {unit} | Max: {t_data['max']:.5f} {unit}\n{t_data['cpp']}\n\n")
        print(f"[*] Обновлённый заголовок записан в {out_fn}!")


if __name__ == "__main__":
    run_remez_pass()

