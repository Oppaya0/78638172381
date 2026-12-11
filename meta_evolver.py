import os
import json
import time
import random
from config import PRESET_NAME, IS_2D
from main import run_evolution

HOF_FILE = "hall_of_fame.json"
META_FILE = "best_meta_genome.json"

DEFAULT_META = {
    "mut_lo": 0.05,
    "mut_hi": 0.35,
    "macro_prob": 0.18,
    "skel_prob": 0.30,
    "edge_ratio": 0.16,
    "stagnation_limit": 100
}

def _load_json(path, default):
    if os.path.exists(path):
        with open(path, "r", encoding="utf-8") as f:
            return json.load(f)
    return default

def _save_json(path, data):
    with open(path, "w", encoding="utf-8") as f:
        json.dump(data, f, indent=2, ensure_ascii=False)

def _mutate_meta(parent: dict) -> dict:
    child = parent.copy()
    key = random.choice(list(child.keys()))
    if key == "mut_lo":
        child[key] = round(min(0.15, max(0.01, child[key] * random.uniform(0.7, 1.3))), 4)
    elif key == "mut_hi":
        child[key] = round(min(0.60, max(0.15, child[key] * random.uniform(0.8, 1.2))), 4)
    elif key in ("macro_prob", "skel_prob", "edge_ratio"):
        child[key] = round(min(0.55, max(0.05, child[key] + random.uniform(-0.06, 0.06))), 4)
    elif key == "stagnation_limit":
        child[key] = int(min(200, max(50, child[key] + random.choice([-25, 25]))))
    return child

def _score_run(res: dict) -> float:
    if not res:
        return 1e12
    best_mean = min(v["mean"] for v in res.values())
    best_max = min(v["max"] for v in res.values())
    coverage_bonus = 1.0 - 0.05 * len(res)
    return (0.75 * best_mean + 0.25 * best_max) * coverage_bonus

def run_meta_loop(max_rounds=20):
    hof = _load_json(HOF_FILE, {})
    best_meta = _load_json(META_FILE, DEFAULT_META.copy())
    preset_hof = hof.get(PRESET_NAME, {})
    best_overall_score = min(
        (0.75 * v["mean"] + 0.25 * v["max"] for v in preset_hof.values()),
        default=1e12
    )
    unit = "abs" if IS_2D else "%"

    print(f"[*] Запуск цикличной мета-эволюции для '{PRESET_NAME}' (раундов: {max_rounds})")
    for rnd in range(1, max_rounds + 1):
        candidate_meta = best_meta.copy() if rnd == 1 else _mutate_meta(best_meta)
        print(f"\n{'#'*70}\n[РАУНД {rnd}/{max_rounds}] Геном стратегий: {candidate_meta}\n{'#'*70}")

        res = run_evolution(meta_params=candidate_meta, save_hpp=False, seed=42 + rnd * 17)
        score = _score_run(res)
        improved_any = False

        for tier_name, data in res.items():
            old = preset_hof.get(tier_name)
            old_metric = (0.75 * old["mean"] + 0.25 * old["max"]) if old else 1e12
            new_metric = 0.75 * data["mean"] + 0.25 * data["max"]
            if new_metric < old_metric:
                preset_hof[tier_name] = data
                improved_any = True
                print(f"    [NEW RECORD] {tier_name}: Mean={data['mean']:.5f} {unit}, Max={data['max']:.5f} {unit}, Cycles={data['cyc']:.1f}")

        if score < best_overall_score:
            best_overall_score = score
            best_meta = candidate_meta
            _save_json(META_FILE, best_meta)
            print(f"    [+] Геном стратегий принят (новый рекордный скор: {score:.6f})")
        else:
            print(f"    [-] Откат генома стратегий к лучшему (скор {score:.6f} >= {best_overall_score:.6f})")

        if improved_any:
            hof[PRESET_NAME] = preset_hof
            _save_json(HOF_FILE, hof)
            dim = "2D" if IS_2D else "1D"
            out_fn = f"{PRESET_NAME}_kernels.hpp"
            with open(out_fn, "w", encoding="utf-8") as f:
                f.write(f"// Hall-of-Fame Best Kernels ({dim}) for {PRESET_NAME}\n#pragma once\n#include <cmath>\n#include <cstdint>\n#include <cstring>\n#include <immintrin.h>\n\n")
                for t_name, t_data in preset_hof.items():
                    f.write(f"// {t_name} | Cycles: {t_data['cyc']:.1f} | Mean: {t_data['mean']:.5f} {unit} | Max: {t_data['max']:.5f} {unit}\n{t_data['cpp']}\n\n")
            print(f"    [+] Обновлён {out_fn} из Hall of Fame!")

if __name__ == "__main__":
    run_meta_loop(max_rounds=10)
