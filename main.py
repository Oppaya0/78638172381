import sys
sys.dont_write_bytecode = True

import json
import os
import time
import numpy as np
from src.config import (
    NUM_ISLANDS, ISLAND_POP, PROG_LEN, NUM_REGS, NUM_CONSTS,
    GENERATIONS, MIGRATION_INTERVAL, TRAIN_SAMPLES, POLISH_SAMPLES, VAL_SAMPLES,
    X_MIN, X_MAX, Y_MIN, Y_MAX, IS_2D, IS_PAIR, USE_ABS_ERROR, USE_LOG_GRID,
    NUM_OPS, PRESET_NAME, MAX_ERROR_REPORT_LIMIT, target_function
)
from src.isa import (
    OP_NOP, OP_ADD, OP_SUB, OP_MUL, OP_FMA, OP_RCP, OP_ABS,
    OP_BIT_MAGIC, OP_SEL_LT, OP_LDEXP, OP_ROUND_INT, OP_SINCOS
)
from src.vm_core import evaluate_individual, evolve_islands_step, run_million_exam, seed_2d_skeleton, seed_preset_skeleton
from src.optimizer import eliminate_dead_code, polish_constants
from src.codegen import generate_cpp_header
from scripts.sync_hof import _record_score, sync_from_github, write_preset_header
from scripts.generate_report import generate_report


PROJECT_ROOT = os.path.dirname(os.path.abspath(__file__))
INCLUDE_DIR = os.path.join(PROJECT_ROOT, "include")
HOF_PATH = os.path.join(PROJECT_ROOT, "hall_of_fame.json")

NEW_PRESETS = (
    "fast_rsqrt",
    "fast_inv_sqrt_rsqrt",
    "fast_gelu",
    "fast_silu",
    "fast_sigmoid",
    "fast_exp_decay",
    "fast_smoothstep_hermite",
    "fast_quat_slerp_approx",
    "fast_gravity_falloff",
    "fast_bessel_j0",
)


def _seed_new_preset(prog, consts):
    prog[:] = 0
    prog[:, 0] = OP_NOP
    if IS_2D:
        # c5 is reserved for 2D bit-mask use.
        consts[:5] = np.float32(0.0)
    else:
        consts[:] = np.float32(0.0)

    def emit(index, opcode, dst, src1, src2=0, src3=0):
        if index < PROG_LEN:
            prog[index] = np.array(
                [opcode, dst, src1, src2, src3], dtype=np.int32
            )

    if PRESET_NAME in ("fast_rsqrt", "fast_inv_sqrt_rsqrt", "fast_gravity_falloff"):
        magic = 0x5F372353 if PRESET_NAME == "fast_gravity_falloff" else 0x5F3759DF
        consts[0] = np.asarray([magic], dtype=np.uint32).view(np.float32)[0]
        consts[1] = np.float32(-0.49999756 if PRESET_NAME == "fast_gravity_falloff" else -0.5)
        consts[2] = np.float32(1.5)
        if PRESET_NAME in ("fast_rsqrt", "fast_inv_sqrt_rsqrt"):
            # Quake bit-hack + 2 Newton-Raphson iterations (~0.0004% max error)
            emit(0, OP_BIT_MAGIC, 0, 4, NUM_REGS)
            emit(1, OP_MUL, 1, 0, 0)
            emit(2, OP_MUL, 1, 4, 1)
            emit(3, OP_FMA, 2, 1, NUM_REGS + 1, NUM_REGS + 2)
            emit(4, OP_MUL, 0, 0, 2)
            emit(5, OP_MUL, 1, 0, 0)
            emit(6, OP_MUL, 1, 4, 1)
            emit(7, OP_FMA, 2, 1, NUM_REGS + 1, NUM_REGS + 2)
            emit(8, OP_MUL, 0, 0, 2)
        else:
            consts[3] = np.float32(0.01)
            emit(0, OP_ADD, 1, 4, NUM_REGS + 3)
            emit(1, OP_BIT_MAGIC, 0, 1, NUM_REGS)
            consts[4] = np.float32(-0.5)
            emit(2, OP_MUL, 2, 1, NUM_REGS + 1)
            emit(3, OP_MUL, 3, 0, 0)
            emit(4, OP_FMA, 3, 3, 2, NUM_REGS + 2)
            emit(5, OP_MUL, 0, 0, 3)
            emit(6, OP_MUL, 3, 0, 0)
            emit(7, OP_FMA, 3, 3, 2, NUM_REGS + 2)
            emit(8, OP_MUL, 0, 0, 3)
            emit(9, OP_MUL, 2, 1, NUM_REGS + 4)
            emit(10, OP_MUL, 3, 0, 0)
            emit(11, OP_FMA, 3, 3, 2, NUM_REGS + 2)
            emit(12, OP_MUL, 0, 0, 3)
            emit(13, OP_MUL, 1, 0, 0)
            emit(14, OP_MUL, 0, 1, 0)
    elif PRESET_NAME == "fast_gelu":
        consts[0] = np.float32(-1.702 * 1.4426950408889634)
        consts[1] = np.float32(-0.6931471805599453)
        consts[2] = np.float32(-1.702)
        consts[3] = np.float32(1.0 / 6.0)
        consts[4] = np.float32(0.5)
        consts[5] = np.float32(1.0)
        emit(0, OP_MUL, 1, 4, NUM_REGS)
        emit(1, OP_ROUND_INT, 1, 1)
        emit(2, OP_MUL, 2, 4, NUM_REGS + 2)
        emit(3, OP_FMA, 2, 1, NUM_REGS + 1, 2)
        emit(4, OP_FMA, 3, 2, NUM_REGS + 3, NUM_REGS + 4)
        emit(5, OP_FMA, 3, 2, 3, NUM_REGS + 5)
        emit(6, OP_FMA, 3, 2, 3, NUM_REGS + 5)
        emit(7, OP_LDEXP, 2, 3, 1)
        emit(8, OP_ADD, 2, NUM_REGS + 5, 2)
        emit(9, OP_RCP, 0, 2)
        emit(10, OP_MUL, 0, 4, 0)
    elif PRESET_NAME == "fast_bessel_j0":
        consts[0] = np.float32(np.pi / 4.0)
        consts[1] = np.float32(-0.21027770)
        consts[2] = np.float32(0.00564376)
        consts[3] = np.float32(-0.01066859)
        consts[4] = np.float32(0.00681705)
        # Fold sqrt(2/pi) into the rsqrt bit-hack seed.
        consts[5] = np.asarray([0x5F0C422A], dtype=np.uint32).view(np.float32)[0]
        emit(0, OP_MUL, 2, 4, 4)
        emit(1, OP_RCP, 3, NUM_REGS)
        emit(2, OP_MUL, 3, NUM_REGS, 3)
        emit(3, OP_FMA, 0, 2, NUM_REGS + 2, NUM_REGS + 1)
        emit(4, OP_FMA, 0, 2, 0, 3)
        emit(5, OP_FMA, 1, 2, NUM_REGS + 4, NUM_REGS + 3)
        emit(6, OP_FMA, 1, 2, 1, 3)
        emit(7, OP_RCP, 1, 1)
        emit(8, OP_MUL, 2, 0, 1)
        emit(9, OP_ADD, 3, 3, 3)
        emit(10, OP_ADD, 3, 3, 3)
        emit(11, OP_ADD, 3, 3, 3)
        emit(12, OP_SUB, 3, 4, 3)
        emit(13, OP_SUB, 0, 4, NUM_REGS)
        emit(14, OP_SINCOS, 0, 0)
        emit(15, OP_BIT_MAGIC, 0, 4, NUM_REGS + 5)
        emit(16, OP_MUL, 0, 0, 1)
        emit(17, OP_SEL_LT, 0, 3, 2, 0)
    elif PRESET_NAME in ("fast_silu", "fast_sigmoid"):
        # Sigmoid(x) = 1 / (1 + exp(-x)) via range-reduced exp
        consts[0] = np.float32(-1.44269504)
        consts[1] = np.float32(0.69314718)
        consts[2] = np.float32(0.16666667)
        consts[3] = np.float32(0.5)
        consts[4] = np.float32(1.0)
        emit(0, OP_MUL, 1, 4, NUM_REGS)                         # r1 = -x * log2(e)
        emit(1, OP_ROUND_INT, 1, 1)                             # r1 = k
        emit(2, OP_FMA, 2, 1, NUM_REGS + 1, 4)                  # r2 = x + k*ln(2) = -r
        emit(3, OP_SUB, 2, 5, 2)                                # r2 = r = -x - k*ln(2)
        emit(4, OP_FMA, 3, 2, NUM_REGS + 2, NUM_REGS + 3)       # r3 = r/6 + 0.5
        emit(5, OP_FMA, 3, 2, 3, NUM_REGS + 4)                  # r3 = r*(r/6 + 0.5) + 1.0
        emit(6, OP_FMA, 3, 2, 3, NUM_REGS + 4)                  # r3 = r*r3 + 1.0
        emit(7, OP_LDEXP, 1, 3, 1)                              # r1 = exp(-x)
        emit(8, OP_ADD, 1, NUM_REGS + 4, 1)                     # r1 = 1 + exp(-x)
        emit(9, OP_RCP, 0, 1)                                   # r0 = sigmoid(x)
        if PRESET_NAME == "fast_silu":
            emit(10, OP_MUL, 0, 4, 0)                           # r0 = x * sigmoid(x)
    elif PRESET_NAME == "fast_exp_decay":
        consts[0] = np.float32(-1.44269504)
        consts[1] = np.float32(0.69314718)
        consts[2] = np.float32(0.16666667)
        consts[3] = np.float32(0.5)
        consts[4] = np.float32(1.0)
        consts[5] = np.float32(0.04166667)
        emit(0, OP_MUL, 1, 4, NUM_REGS)
        emit(1, OP_ROUND_INT, 1, 1)
        emit(2, OP_FMA, 2, 1, NUM_REGS + 1, 4)
        emit(3, OP_SUB, 2, 5, 2)
        emit(4, OP_FMA, 3, 2, NUM_REGS + 5, NUM_REGS + 2)
        emit(5, OP_FMA, 3, 2, 3, NUM_REGS + 3)
        emit(6, OP_FMA, 3, 2, 3, NUM_REGS + 4)
        emit(7, OP_FMA, 3, 2, 3, NUM_REGS + 4)
        emit(8, OP_LDEXP, 0, 3, 1)
    elif PRESET_NAME == "fast_smoothstep_hermite":
        consts[0] = np.float32(-2.0)
        consts[1] = np.float32(3.0)
        emit(0, OP_MUL, 0, 4, 4)
        emit(1, OP_FMA, 1, 4, NUM_REGS, NUM_REGS + 1)
        emit(2, OP_MUL, 0, 0, 1)
    elif PRESET_NAME == "fast_quat_slerp_approx":
        consts[0] = np.float32(1.0)
        consts[1] = np.float32(1.10367834)
        consts[2] = np.float32(-0.24654061)
        consts[3] = np.float32(0.24871981)
        consts[4] = np.float32(-0.25747171)
        emit(0, OP_SUB, 0, NUM_REGS, 5)
        emit(1, OP_SUB, 1, NUM_REGS, 4)
        emit(2, OP_ADD, 3, NUM_REGS, NUM_REGS)
        emit(3, OP_SUB, 3, 3, 5)
        emit(4, OP_MUL, 2, 5, 3)
        emit(5, OP_MUL, 2, 2, 1)
        emit(6, OP_FMA, 3, 4, NUM_REGS + 1, NUM_REGS)
        emit(7, OP_FMA, 3, 5, NUM_REGS + 2, 3)
        emit(8, OP_MUL, 1, 5, 4)
        emit(9, OP_FMA, 3, 1, NUM_REGS + 3, 3)
        emit(10, OP_MUL, 1, 5, 0)
        emit(11, OP_FMA, 3, 1, NUM_REGS + 4, 3)
        emit(12, OP_RCP, 3, 3)
        emit(13, OP_MUL, 2, 2, 3)
        emit(14, OP_ADD, 2, NUM_REGS, 2)
        emit(15, OP_MUL, 0, 0, 2)


def _target_values(x, y):
    values = target_function(x, y)
    if IS_PAIR:
        return np.stack((values[0].astype(np.float32), values[1].astype(np.float32)))
    return values.astype(np.float32)


def _init_population(rng, progs, consts, fitness, X_train, Y_train, Z_train, skel_prob):
    tot_in = NUM_REGS + NUM_CONSTS
    n_isl = progs.shape[0]
    for isl in range(n_isl):
        for p in range(ISLAND_POP):
            seedable = (
                IS_2D
                or PRESET_NAME in ("fast_exp", "fast_log", "fast_cbrt", "fast_sin_cos")
                or PRESET_NAME in NEW_PRESETS
            )
            if seedable and p < int(ISLAND_POP * skel_prob):
                if PRESET_NAME in NEW_PRESETS:
                    _seed_new_preset(progs[isl, p], consts[isl, p])
                elif PRESET_NAME == "fast_atan2":
                    seed_preset_skeleton(progs[isl, p], consts[isl, p], 5)
                elif PRESET_NAME == "fast_hypot":
                    seed_2d_skeleton(progs[isl, p], consts[isl, p], 4)
                elif PRESET_NAME == "fast_pow":
                    seed_preset_skeleton(
                        progs[isl, p], consts[isl, p], 4 if p % 2 == 0 else 6
                    )
                else:
                    mode = {
                        "fast_sin_cos": 0,
                        "fast_cbrt": 1,
                        "fast_log": 2,
                        "fast_exp": 3,
                    }[PRESET_NAME]
                    seed_preset_skeleton(progs[isl, p], consts[isl, p], mode)
                if PRESET_NAME == "fast_atan2":
                    consts[isl, p, :3] *= rng.uniform(0.85, 1.15, size=3).astype(np.float32)
            else:
                ops = rng.integers(1, NUM_OPS, size=PROG_LEN)
                ops[rng.random(PROG_LEN) < 0.70] = OP_NOP
                progs[isl, p, :, 0] = ops
                progs[isl, p, :, 1] = rng.integers(0, NUM_REGS - 2, size=PROG_LEN)
                progs[isl, p, :, 2] = np.where(rng.random(PROG_LEN) < 0.40, 4, rng.integers(0, tot_in, size=PROG_LEN))
                progs[isl, p, :, 3] = np.where(rng.random(PROG_LEN) < 0.35, 5 if IS_2D else 10, rng.integers(0, tot_in, size=PROG_LEN))
                progs[isl, p, :, 4] = rng.integers(0, tot_in, size=PROG_LEN)
                b1 = np.int32(-2147483648).view(np.float32) if IS_2D else np.int32(rng.integers(0x35000000, 0x65000000)).view(np.float32)
                b2 = np.int32(rng.integers(0x30000000, 0x70000000)).view(np.float32)
                consts[isl, p] = np.array([rng.uniform(-1.5, 1.5), rng.uniform(-1.5, 1.5), rng.uniform(-1.5, 1.5), rng.uniform(-1.5, 1.5), b1, b2], dtype=np.float32)
            fitness[isl, p] = evaluate_individual(progs[isl, p], consts[isl, p], X_train, Y_train, Z_train)


def run_evolution(meta_params=None, save_hpp=True, seed=42):
    sync_from_github(
        hof_path=HOF_PATH,
        regenerate=False,
        prune_invalid=False,
    )
    mp = meta_params or {}
    mut_lo = mp.get("mut_lo", 0.05)
    mut_hi = mp.get("mut_hi", 0.35)
    macro_prob = mp.get("macro_prob", 0.18)
    skel_prob = mp.get("skel_prob", 0.25)
    edge_ratio = mp.get("edge_ratio", 0.16)
    stagnation_limit = mp.get("stagnation_limit", 100)

    dim = "2D" if IS_2D else "1D"
    print(f"[*] Fast-Math Crafter v6.3 ({dim}) | Цель: {PRESET_NAME} | Потоков: {NUM_ISLANDS}")
    t0 = time.perf_counter()
    rng = np.random.default_rng(seed)


    if IS_2D:
        n_tr = TRAIN_SAMPLES * 4
        n_edge = max(64, int(n_tr * edge_ratio))
        if PRESET_NAME in ("fast_pow", "fast_quat_slerp_approx"):
            X_train = rng.uniform(X_MIN, X_MAX, n_tr).astype(np.float32)
            Y_train = rng.uniform(Y_MIN, Y_MAX, n_tr).astype(np.float32)
        else:
            X_train = np.concatenate([rng.uniform(X_MIN, X_MAX, n_tr - n_edge).astype(np.float32), rng.uniform(-1e-3, 1e-3, n_edge).astype(np.float32)])
            Y_train = np.concatenate([rng.uniform(Y_MIN, Y_MAX, n_tr - n_edge).astype(np.float32), rng.uniform(-1e-3, 1e-3, n_edge).astype(np.float32)])
            perm = rng.permutation(len(X_train))
            edge_mask = perm >= n_tr - n_edge
            perm = np.concatenate((perm[edge_mask], perm[~edge_mask]))
            X_train, Y_train = X_train[perm], Y_train[perm]
        n_pol = POLISH_SAMPLES * 2
        n_pedge = max(128, int(n_pol * edge_ratio * 0.8))
        if PRESET_NAME in ("fast_pow", "fast_quat_slerp_approx"):
            X_polish = rng.uniform(X_MIN, X_MAX, n_pol).astype(np.float32)
            Y_polish = rng.uniform(Y_MIN, Y_MAX, n_pol).astype(np.float32)
        else:
            X_polish = np.concatenate([rng.uniform(X_MIN, X_MAX, n_pol - n_pedge).astype(np.float32), rng.uniform(-1e-3, 1e-3, n_pedge).astype(np.float32)])
            Y_polish = np.concatenate([rng.uniform(Y_MIN, Y_MAX, n_pol - n_pedge).astype(np.float32), rng.uniform(-1e-3, 1e-3, n_pedge).astype(np.float32)])
            perm = rng.permutation(len(X_polish))
            edge_mask = perm >= n_pol - n_pedge
            perm = np.concatenate((perm[edge_mask], perm[~edge_mask]))
            X_polish, Y_polish = X_polish[perm], Y_polish[perm]
    else:
        X_train = (np.geomspace if USE_LOG_GRID else np.linspace)(X_MIN, X_MAX, TRAIN_SAMPLES).astype(np.float32)
        X_polish = (np.geomspace if USE_LOG_GRID else np.linspace)(X_MIN, X_MAX, POLISH_SAMPLES).astype(np.float32)
        Y_train = np.zeros_like(X_train, dtype=np.float32)
        Y_polish = np.zeros_like(X_polish, dtype=np.float32)

    Z_train = _target_values(X_train, Y_train)
    Z_polish = _target_values(X_polish, Y_polish)

    mut_rates = np.linspace(mut_lo, mut_hi, NUM_ISLANDS).astype(np.float64)
    locked = np.zeros(NUM_ISLANDS, dtype=np.int32)
    progs = np.zeros((NUM_ISLANDS, ISLAND_POP, PROG_LEN, 5), dtype=np.int32)
    consts = np.zeros((NUM_ISLANDS, ISLAND_POP, NUM_CONSTS), dtype=np.float32)
    fitness = np.full((NUM_ISLANDS, ISLAND_POP), 1e12, dtype=np.float64)

    _init_population(rng, progs, consts, fitness, X_train, Y_train, Z_train, skel_prob)
    high_prec_limit = 40.0 if PRESET_NAME == "fast_pow" else 22.0
    high_prec_range = "12..40" if PRESET_NAME == "fast_pow" else "12..22"
    buckets = {
        "Ultra-Fast (<= 6 тактов)":   {"min": 0.1,   "max": 6.0,  "err": 1e12, "prog": None, "consts": None, "cyc": 0.0},
        "Balanced (6..12 тактов)":    {"min": 6.01,  "max": 12.0, "err": 1e12, "prog": None, "consts": None, "cyc": 0.0},
        f"High-Prec ({high_prec_range} тактов)": {"min": 12.01, "max": high_prec_limit, "err": 1e12, "prog": None, "consts": None, "cyc": 0.0},
    }
    seed_modes = {
        "fast_sin_cos": 0,
        "fast_cbrt": 1,
        "fast_log": 2,
        "fast_exp": 3,
        "fast_pow": 4,
        "fast_atan2": 5,
    }
    if PRESET_NAME in NEW_PRESETS or PRESET_NAME in seed_modes or PRESET_NAME == "fast_hypot":
        seed_modes_to_check = (
            (4, 6) if PRESET_NAME == "fast_pow"
            else (seed_modes.get(PRESET_NAME, -1),)
        )
        for seed_mode in seed_modes_to_check:
            seed_prog = np.zeros((PROG_LEN, 5), dtype=np.int32)
            seed_consts = np.zeros(NUM_CONSTS, dtype=np.float32)
            if PRESET_NAME == "fast_hypot":
                seed_2d_skeleton(seed_prog, seed_consts, 4)
            elif PRESET_NAME in NEW_PRESETS:
                _seed_new_preset(seed_prog, seed_consts)
            else:
                seed_preset_skeleton(seed_prog, seed_consts, seed_mode)
            seed_prog, seed_cycles = eliminate_dead_code(seed_prog)
            for bucket in buckets.values():
                if bucket["min"] <= seed_cycles <= bucket["max"]:
                    seed_error = evaluate_individual(
                        seed_prog, seed_consts, X_train, Y_train, Z_train
                    )
                    if seed_error < bucket["err"]:
                        bucket.update(
                            err=seed_error,
                            prog=seed_prog.copy(),
                            consts=seed_consts.copy(),
                            cyc=seed_cycles,
                        )
                    break
    unit = "abs" if USE_ABS_ERROR else "%"
    disp = 1.0 if USE_ABS_ERROR else 100.0
    best_hist, stag_gens = np.min(fitness), 0

    print("[*] Фаза 1: Универсальная каскадная эволюция...")
    for gen in range(0, GENERATIONS, MIGRATION_INTERVAL):
        evolve_islands_step(progs, consts, fitness, mut_rates, locked, macro_prob, X_train, Y_train, Z_train, MIGRATION_INTERVAL * ISLAND_POP, gen * 100 + seed)
        group_size = 4
        for gs in range(0, NUM_ISLANDS, group_size):
            for off in range(group_size):
                i, ni = gs + off, gs + ((off + 1) % group_size)
                if ni >= NUM_ISLANDS:
                    continue
                bi, wn = np.argmin(fitness[i]), np.argmax(fitness[ni])
                progs[ni, wn], consts[ni, wn], fitness[ni, wn] = progs[i, bi].copy(), consts[i, bi].copy(), fitness[i, bi]

        cur_best = np.min(fitness)
        if cur_best < best_hist * 0.999:
            best_hist, stag_gens = cur_best, 0
        else:
            stag_gens += MIGRATION_INTERVAL

        if stag_gens >= stagnation_limit:
            reseed_from = max(1, NUM_ISLANDS // 3)
            print(f"    [!] Стагнация ({stag_gens} пок.) -> перезасев островов {reseed_from}..{NUM_ISLANDS - 1}...")
            _init_population(rng, progs[reseed_from:], consts[reseed_from:], fitness[reseed_from:], X_train, Y_train, Z_train, skel_prob)
            stag_gens = 0

        if (gen + MIGRATION_INTERVAL) % 200 == 0:
            for isl in range(NUM_ISLANDS):
                bi = np.argmin(fitness[isl])
                cp, _ = eliminate_dead_code(progs[isl, bi])
                pc, ne = polish_constants(cp, consts[isl, bi], X_train, Y_train, Z_train, fast_mode=True)
                if ne < fitness[isl, bi]: consts[isl, bi], fitness[isl, bi] = pc, ne

        for isl in range(NUM_ISLANDS):
            for p_idx in (np.argmin(fitness[isl]), rng.integers(0, ISLAND_POP)):
                cp, cyc = eliminate_dead_code(progs[isl, p_idx])
                err = fitness[isl, p_idx]
                for b in buckets.values():
                    if b["min"] <= cyc <= b["max"] and err < b["err"]:
                        b["err"], b["prog"], b["consts"], b["cyc"] = err, cp.copy(), consts[isl, p_idx].copy(), cyc

        print(f"    Поколение {gen + MIGRATION_INTERVAL:3d}/{GENERATIONS} | Лучшая ошибка: {np.min(fitness) * disp:.5f} {unit}")

    print("\n[*] Фаза 2: Финальная полировка + Экзамен 1M точек...")
    if not IS_2D and USE_LOG_GRID and X_MIN > 0:
        X_val = np.exp(
            rng.uniform(np.log(X_MIN), np.log(X_MAX), VAL_SAMPLES)
        ).astype(np.float32)
    else:
        X_val = rng.uniform(X_MIN, X_MAX, VAL_SAMPLES).astype(np.float32)
    Y_val = rng.uniform(Y_MIN, Y_MAX, VAL_SAMPLES).astype(np.float32) if IS_2D else np.zeros(VAL_SAMPLES, dtype=np.float32)
    Z_val = _target_values(X_val, Y_val)

    results = {}
    out_fn = f"{PRESET_NAME}_kernels.hpp"

    for idx_b, (name, b) in enumerate(buckets.items()):
        if b["prog"] is None: continue
        pc, _ = polish_constants(
            b["prog"], b["consts"], X_polish, Y_polish, Z_polish,
            fast_mode=os.environ.get("GP_SMOKE") == "1",
        )
        me, mxe = run_million_exam(b["prog"], pc, X_val, Y_val, Z_val)
        if mxe > MAX_ERROR_REPORT_LIMIT:
            print(
                f"[!] Пропуск {name}: максимальная ошибка {mxe:.6g} "
                f"превышает лимит {MAX_ERROR_REPORT_LIMIT:g} {unit}"
            )
            continue
        cpp = generate_cpp_header(b["prog"], pc, f"{PRESET_NAME}_tier{idx_b+1}")
        results[name] = {
            "cyc": float(b["cyc"]),
            "mean": float(me),
            "max": float(mxe),
            "unit": unit,
            "validation_samples": int(X_val.size),
            "prog": b["prog"].tolist(),
            "consts": pc.tolist(),
            "cpp": cpp,
        }
        if _record_score(PRESET_NAME, results[name]) is None:
            del results[name]
            print(f"[!] Пропуск {name}: результат не прошёл конечные значения или accuracy gate.")
            continue
        print(f"{'='*70}\nКАТЕГОРИЯ: {name} | Тактов: {b['cyc']:.1f} | Mean: {me:.5f} {unit} | Max: {mxe:.5f} {unit}\n{'-'*70}\n{cpp}")

    if save_hpp:
        hof_file = HOF_PATH
        hof = {}
        if os.path.exists(hof_file):
            with open(hof_file, "r", encoding="utf-8") as f:
                hof = json.load(f)
        preset_hof = hof.setdefault(PRESET_NAME, {})
        improved_records = 0
        for name, data in results.items():
            old = preset_hof.get(name)
            old_score = _record_score(PRESET_NAME, old)
            new_score = _record_score(PRESET_NAME, data)
            if new_score is not None and (old_score is None or new_score < old_score):
                preset_hof[name] = data
                improved_records += 1

        if improved_records:
            with open(hof_file, "w", encoding="utf-8") as f:
                json.dump(hof, f, indent=2, ensure_ascii=False)
            if write_preset_header(PRESET_NAME, preset_hof, INCLUDE_DIR):
                out_fn = os.path.join(INCLUDE_DIR, out_fn)
                print(f"{'='*70}\n[*] Сохранено в {out_fn} за {time.perf_counter() - t0:.2f} сек.")
            generate_report(hof_path=HOF_PATH)
    return results


if __name__ == "__main__":
    run_evolution()
