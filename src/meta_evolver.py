import os
import json
import time
import random
from pathlib import Path
from .config import PRESET_NAME, USE_ABS_ERROR
try:
    from main import run_evolution
    from scripts.sync_hof import _record_score
except ImportError:  # installed layout (src/ on path directly)
    from main import run_evolution  # type: ignore
    from sync_hof import _record_score  # type: ignore

PROJECT_ROOT = Path(__file__).resolve().parents[1]
HOF_FILE = PROJECT_ROOT / "hall_of_fame.json"
META_FILE = PROJECT_ROOT / "best_meta_genome.json"

DEFAULT_META = {
    "mut_lo": 0.05,
    "mut_hi": 0.35,
    "macro_prob": 0.18,
    "skel_prob": 0.25,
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
    scores = [
        score
        for entry in res.values()
        if (score := _record_score(PRESET_NAME, entry)) is not None
    ]
    return min(scores, default=1e12)

def run_meta_loop(max_rounds=20):
    hof = _load_json(HOF_FILE, {})
    best_meta = _load_json(META_FILE, DEFAULT_META.copy())
    preset_hof = hof.get(PRESET_NAME, {})
    best_overall_score = _score_run(preset_hof)
    unit = "abs" if USE_ABS_ERROR else "%"

    print(f"[*] Запуск цикличной мета-эволюции для '{PRESET_NAME}' (раундов: {max_rounds})")
    for rnd in range(1, max_rounds + 1):
        candidate_meta = best_meta.copy() if rnd == 1 else _mutate_meta(best_meta)
        print(f"\n{'#'*70}\n[РАУНД {rnd}/{max_rounds}] Геном стратегий: {candidate_meta}\n{'#'*70}")

        res = run_evolution(meta_params=candidate_meta, save_hpp=False, seed=42 + rnd * 17)
        score = _score_run(res)
        improved_any = False

        for tier_name, data in res.items():
            old = preset_hof.get(tier_name)
            old_metric = _record_score(PRESET_NAME, old)
            new_metric = _record_score(PRESET_NAME, data)
            if new_metric is not None and (old_metric is None or new_metric < old_metric):
                preset_hof[tier_name] = data
                improved_any = True
                print(f"    [NEW RECORD] {tier_name}: Mean={data['mean']:.5f} {unit}, Max={data['max']:.5f} {unit}, Cycles={data['cyc']:.1f}")

        if improved_any and score < best_overall_score:
            best_overall_score = score
            best_meta = candidate_meta
            _save_json(META_FILE, best_meta)
            print(f"    [+] Геном стратегий принят (новый рекордный скор: {score:.6f})")
        else:
            print(
                f"    [-] Геном не принят: нет нового composite-рекорда "
                f"(скор {score:.6f}, текущий {best_overall_score:.6f})."
            )

        if improved_any:
            hof[PRESET_NAME] = preset_hof
            _save_json(HOF_FILE, hof)
            from scripts.sync_hof import write_preset_header
            out_fn = PROJECT_ROOT / "include" / f"{PRESET_NAME}_kernels.hpp"
            if not write_preset_header(PRESET_NAME, preset_hof, str(out_fn.parent)):
                raise RuntimeError(f"No valid Hall-of-Fame tiers remain for {PRESET_NAME}")
            print(f"    [+] Обновлён {out_fn} из Hall of Fame!")

if __name__ == "__main__":
    run_meta_loop(max_rounds=10)
