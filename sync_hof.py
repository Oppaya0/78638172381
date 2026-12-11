import copy
import http.client
import json
import math
import os
import subprocess
import tempfile
import urllib.error
import urllib.request

from codegen import sanitize_cpp_header
from generate_report import generate_report


DEFAULT_REPO_URL = "https://raw.githubusercontent.com/Oppaya0/78638172381/main/hall_of_fame.json"
HEADER_PREAMBLE = (
    "// Hall-of-Fame kernels\n"
    "#pragma once\n"
    "#include <cmath>\n"
    "#include <cstdint>\n"
    "#include <cstring>\n"
    "#include <immintrin.h>\n"
)


def _run_git(args, cwd, timeout=5):
    try:
        return subprocess.run(
            args,
            cwd=cwd,
            capture_output=True,
            text=True,
            timeout=timeout,
            check=False,
        )
    except (FileNotFoundError, subprocess.TimeoutExpired) as exc:
        print(f"[sync] Git command unavailable or timed out: {exc}")
        return None


def _pull_if_clean(hof_path):
    hof_path = os.path.abspath(hof_path)
    work_dir = os.path.dirname(hof_path)
    probe = _run_git(["git", "rev-parse", "--show-toplevel"], work_dir)
    if probe is None or probe.returncode != 0:
        return

    repo_root = probe.stdout.strip()
    relative_hof = os.path.relpath(hof_path, repo_root)
    if relative_hof == os.pardir or relative_hof.startswith(os.pardir + os.sep):
        return

    status = _run_git(["git", "status", "--porcelain"], repo_root)
    if status is None or status.returncode != 0:
        return
    if status.stdout.strip():
        print("[sync] Skipping git pull: worktree is dirty; remote JSON merge is still enabled.")
        return

    tracked = _run_git(
        ["git", "ls-files", "--error-unmatch", "--", relative_hof],
        repo_root,
    )
    if tracked is None or tracked.returncode != 0:
        return

    upstream = _run_git(
        ["git", "rev-parse", "--abbrev-ref", "--symbolic-full-name", "@{upstream}"],
        repo_root,
    )
    if upstream is None or upstream.returncode != 0:
        return

    pulled = _run_git(
        ["git", "pull", "--rebase", "--autostash"],
        repo_root,
        timeout=20,
    )
    if pulled is not None and pulled.returncode != 0:
        detail = pulled.stderr.strip() or pulled.stdout.strip()
        print(f"[sync] git pull did not complete; continuing with JSON sync. {detail}")


def _fetch_remote(repo_url):
    try:
        with urllib.request.urlopen(repo_url, timeout=5) as response:
            data = json.loads(response.read().decode("utf-8"))
    except (
        urllib.error.URLError,
        http.client.HTTPException,
        TimeoutError,
        OSError,
        UnicodeDecodeError,
        json.JSONDecodeError,
    ) as exc:
        print(f"[sync] Remote Hall of Fame unavailable; using local records. {exc}")
        return {}

    if not isinstance(data, dict):
        print("[sync] Remote Hall of Fame has an invalid top-level format; using local records.")
        return {}
    return data


def _read_local(hof_path):
    try:
        with open(hof_path, "r", encoding="utf-8") as file:
            data = json.load(file)
    except FileNotFoundError:
        return {}

    if not isinstance(data, dict):
        raise ValueError(f"{hof_path} must contain a JSON object at the top level")
    return data


def _score(entry):
    if not isinstance(entry, dict):
        return None
    try:
        mean = float(entry["mean"])
        maximum = float(entry["max"])
    except (KeyError, TypeError, ValueError):
        return None
    if not math.isfinite(mean) or not math.isfinite(maximum):
        return None
    return 0.75 * mean + 0.25 * maximum


def _uses_obsolete_reciprocal_guard(preset, entry):
    if preset not in {"fast_exp", "fast_pow", "fast_atan2"} or not isinstance(entry, dict):
        return False
    cpp = entry.get("cpp")
    if isinstance(cpp, str) and "1.0e-5f" in cpp:
        return True
    try:
        mean, maximum = float(entry["mean"]), float(entry["max"])
    except (KeyError, TypeError, ValueError):
        return False
    if preset == "fast_exp":
        return maximum > 5.0
    if preset == "fast_pow":
        return maximum > 1.0
    return maximum > 0.01


def _atomic_write(path, text):
    directory = os.path.dirname(os.path.abspath(path))
    os.makedirs(directory, exist_ok=True)
    temporary_path = None
    try:
        with tempfile.NamedTemporaryFile(
            "w",
            encoding="utf-8",
            dir=directory,
            delete=False,
        ) as file:
            temporary_path = file.name
            file.write(text)
        os.replace(temporary_path, path)
    finally:
        if temporary_path and os.path.exists(temporary_path):
            os.remove(temporary_path)


def write_preset_header(preset, tiers, output_dir="."):
    blocks = [HEADER_PREAMBLE]
    tier_order = {"Ultra-Fast": 0, "Balanced": 1, "High-Prec": 2}
    best_by_tier = {}
    for tier, entry in tiers.items():
        if not isinstance(tier, str) or not isinstance(entry, dict):
            continue
        cpp = entry.get("cpp") if isinstance(entry, dict) else None
        if not isinstance(cpp, str) or not cpp.strip():
            continue
        canonical_tier = tier.split(" [", 1)[0]
        family = next(
            (label for label in tier_order if canonical_tier.startswith(label)),
            canonical_tier,
        )
        current = best_by_tier.get(family)
        score = _score(entry)
        if score is None:
            continue
        if current is None or score < current[0]:
            best_by_tier[family] = (score, canonical_tier, entry)

    if not best_by_tier:
        return False

    for _, tier, entry in sorted(
        best_by_tier.values(),
        key=lambda item: (tier_order.get(item[1].split(" ", 1)[0], 3), item[1]),
    ):
        unit = entry.get("unit", "%" if preset in {"fast_exp", "fast_gelu", "fast_silu", "fast_rsqrt", "fast_sigmoid"} else "abs")
        mean_label = "Mean Err" if unit == "%" else "Mean"
        max_label = "Max Err" if unit == "%" else "Max"
        unit_suffix = "%" if unit == "%" else " abs"
        comment = (
            f"// {tier} | Cycles: {float(entry['cyc']):.17g} | "
            f"{mean_label}: {float(entry['mean']):.17g}{unit_suffix} | "
            f"{max_label}: {float(entry['max']):.17g}{unit_suffix}"
        )
        blocks.append(f"{comment}\n{sanitize_cpp_header(entry['cpp']).rstrip()}\n")

    output_path = os.path.join(output_dir, f"{preset}_kernels.hpp")
    _atomic_write(output_path, "\n".join(blocks))
    return True


def sync_from_github(
    repo_url=DEFAULT_REPO_URL,
    hof_path="hall_of_fame.json",
):
    _pull_if_clean(hof_path)
    local = _read_local(hof_path)
    remote = _fetch_remote(repo_url)
    merged = copy.deepcopy(local)
    updated_presets = set()

    for preset, remote_tiers in remote.items():
        if not isinstance(remote_tiers, dict):
            print(f"[sync] Skipping invalid preset entry: {preset}")
            continue
        local_tiers = merged.get(preset)
        if not isinstance(local_tiers, dict):
            local_tiers = {}
            merged[preset] = local_tiers

        for tier, remote_entry in remote_tiers.items():
            if _uses_obsolete_reciprocal_guard(preset, remote_entry):
                print(f"[sync] Skipping stale {preset}/{tier}: obsolete 1e-5 reciprocal guard.")
                continue
            remote_score = _score(remote_entry)
            if (
                remote_score is None
                or not isinstance(remote_entry.get("cpp"), str)
                or not remote_entry["cpp"].strip()
            ):
                print(f"[sync] Skipping invalid tier entry: {preset}/{tier}")
                continue
            local_score = _score(local_tiers.get(tier))
            if local_score is None or remote_score < local_score:
                local_tiers[tier] = remote_entry
                updated_presets.add(preset)

    if updated_presets:
        _atomic_write(hof_path, json.dumps(merged, indent=2, ensure_ascii=False))
        output_dir = os.path.dirname(os.path.abspath(hof_path))
        for preset in sorted(updated_presets):
            write_preset_header(preset, merged[preset], output_dir)
            write_preset_header(
                preset,
                merged[preset],
                os.path.join(output_dir, "hpp"),
            )
    generate_report(hof_path=hof_path)
    return merged
