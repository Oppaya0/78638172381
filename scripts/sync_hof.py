import copy
import http.client
import json
import math
import os
import re
import subprocess
import tempfile
from pathlib import Path
import sys
import urllib.error
import urllib.request

PROJECT_ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(PROJECT_ROOT))
from src.codegen import sanitize_cpp_header
from scripts.generate_report import generate_report
from scripts.presets import (
    LEGACY_TIER_NUMBERS,
    PERCENT_PRESETS,
    PRESETS,
    entry_unit,
)

# Remote HoF payloads are capped: the real file is ~252 KB, so 5 MB is
# generous headroom while bounding memory/CPU on a hostile or broken URL.
_MAX_REMOTE_BYTES = 5 * 1024 * 1024
_TIER_FAMILIES = ("Ultra-Fast", "Balanced", "High-Prec")
# Anything that could break out of a // comment or the header structure.
_UNSAFE_COMMENT_CHARS_RE = re.compile(r"[\r\n\x00-\x1f\x7f-]+")


def canonical_tier(tier) -> str | None:
    """Map a (possibly legacy/Cyrillic/malformed) tier key to a canonical
    family name, or None if it does not resolve to a known family."""
    if not isinstance(tier, str):
        return None
    base = tier.split(" [", 1)[0].strip()
    for family in _TIER_FAMILIES:
        if base.startswith(family):
            return family
    if any(0x0400 <= ord(ch) <= 0x04FF for ch in base):
        return None  # unrecognised Cyrillic label: reject, don't guess
    return None


def _safe_comment(text) -> str:
    """Strip control/newline characters so tier text cannot break the
    generated // comment and inject code into the header."""
    cleaned = _UNSAFE_COMMENT_CHARS_RE.sub(" ", str(text))
    cleaned = cleaned.replace("*/", "* /")
    return cleaned.strip()

SUBPROCESS_CREATION_FLAGS = (
    subprocess.CREATE_NO_WINDOW if sys.platform == "win32" else 0
)

DEFAULT_REPO_URL = "https://raw.githubusercontent.com/Oppaya0/78638172381/main/hall_of_fame.json"
HEADER_PREAMBLE = (
    "// Hall-of-Fame kernels\n"
    "#pragma once\n"
    "#include <cmath>\n"
    "#include <cstdint>\n"
    "#include <cstring>\n"
    "#include <immintrin.h>\n"
)

# Validated domains from src/config.py (evolution/exam domain per preset).
PRESET_DOMAINS = {
    "fast_exp": "x in [-10, 0]",
    "fast_gelu": "x in [-4, 4]",
    "fast_silu": "x in [-6, 6]",
    "fast_rsqrt": "x in [0.01, 1000]",
    "fast_sigmoid": "x in [-8, 8]",
    "fast_atan2": "x, y in [-10, 10]",
    "fast_sin_cos": "x in [-pi, pi]",
    "fast_cbrt": "x in [1e-6, 1e6]",
    "fast_log": "x in [1e-6, 1e6]",
    "fast_pow": "x in [0.1, 10], y in [-3, 3]",
    "fast_hypot": "x, y in [-100, 100]",
    "fast_inv_sqrt_rsqrt": "x in [1e-4, 1e4]",
    "fast_exp_decay": "x in [0, 20]",
    "fast_smoothstep_hermite": "x in [0, 1]",
    "fast_quat_slerp_approx": "x in [0, 1], y in [0, 1]",
    "fast_gravity_falloff": "x in [0, 100]",
    "fast_gaussian": "x in [-4, 4]",
    "fast_erf": "x in [-4, 4]",
    "fast_bessel_j0": "x in [0, 15]",
}


def _run_git(args, cwd, timeout=5):
    try:
        return subprocess.run(
            args,
            cwd=cwd,
            capture_output=True,
            text=True,
            timeout=timeout,
            check=False,
            creationflags=SUBPROCESS_CREATION_FLAGS,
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
            raw = response.read(_MAX_REMOTE_BYTES + 1)
            if len(raw) > _MAX_REMOTE_BYTES:
                print("[sync] Remote Hall of Fame exceeds size cap; using local records.")
                return {}
            data = json.loads(raw.decode("utf-8"))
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
    except (KeyError, TypeError, ValueError, OverflowError):
        return None
    if not math.isfinite(mean) or not math.isfinite(maximum) or mean < 0 or maximum < 0:
        return None
    # Absolute errors are rounded half-up to 6dp by the farm; re-round here
    # so stored values (which may arrive with float noise) cannot drift.
    return 0.75 * mean + 0.25 * maximum


def _round_abs(value):
    return math.floor(value * 1e6 + 0.5) / 1e6


def _record_score(preset, entry):
    score = _score(entry)
    if score is None or not _within_error_gate(preset, entry):
        return None
    try:
        cycles = float(entry["cyc"])
    except (KeyError, TypeError, ValueError, OverflowError):
        return None
    if not math.isfinite(cycles) or cycles < 0:
        return None
    return score


def _within_error_gate(preset, entry):
    if not isinstance(entry, dict):
        return False
    unit = entry_unit(preset, entry)
    if unit not in {"%", "abs"}:
        return False
    try:
        maximum = float(entry["max"])
    except (KeyError, TypeError, ValueError, OverflowError):
        return False
    limit = 5.0 if unit == "%" else 0.5
    if unit == "abs":
        maximum = _round_abs(maximum)
    return math.isfinite(maximum) and 0 <= maximum <= limit


def _legacy_tier_number(name):
    if name.startswith("Ultra-Fast"):
        return 1
    if name.startswith("Balanced"):
        return 2
    if name.startswith("High-Prec"):
        return 3
    return None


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


def write_preset_header(preset, tiers, output_dir=None):
    output_dir = output_dir or str(PROJECT_ROOT / "include")
    output_path = os.path.join(output_dir, f"{preset}_kernels.hpp")
    blocks = [HEADER_PREAMBLE]
    tier_order = {"Ultra-Fast": 0, "Balanced": 1, "High-Prec": 2}
    best_by_tier = {}
    for tier, entry in tiers.items():
        if not isinstance(tier, str) or not isinstance(entry, dict):
            continue
        if _legacy_tier_number(tier) in LEGACY_TIER_NUMBERS.get(preset, set()):
            continue
        if not _within_error_gate(preset, entry):
            continue
        cpp = entry.get("cpp") if isinstance(entry, dict) else None
        if not isinstance(cpp, str) or not cpp.strip():
            continue
        stripped_tier = tier.split(" [", 1)[0]
        family = canonical_tier(tier) or stripped_tier
        current = best_by_tier.get(family)
        score = _score(entry)
        if score is None:
            continue
        if current is None or score < current[0]:
            best_by_tier[family] = (score, stripped_tier, entry)

    if not best_by_tier:
        if os.path.isfile(output_path):
            os.remove(output_path)
        return False

    for tier_index, (_, tier, entry) in enumerate(sorted(
        best_by_tier.values(),
        key=lambda item: (tier_order.get(item[1].split(" ", 1)[0], 3), item[1]),
    ), 1):
        unit = entry_unit(preset, entry)
        mean_label = "Mean Err" if unit == "%" else "Mean"
        max_label = "Max Err" if unit == "%" else "Max"
        unit_suffix = "%" if unit == "%" else " abs"
        comment = (
            f"// {_safe_comment(tier)} | Cycles: {float(entry['cyc']):.17g} | "
            f"{mean_label}: {float(entry['mean']):.17g}{unit_suffix} | "
            f"{max_label}: {float(entry['max']):.17g}{unit_suffix}"
        )
        family = tier.split(" ", 1)[0]
        canonical_index = {"Ultra-Fast": 1, "Balanced": 2, "High-Prec": 3}.get(
            family, tier_index
        )
        cpp = sanitize_cpp_header(entry["cpp"]).rstrip()
        cpp = re.sub(
            rf"\b{re.escape(preset)}_tier\d+_",
            f"{preset}_tier{canonical_index}_",
            cpp,
        )
        domain = PRESET_DOMAINS.get(preset)
        if domain:
            comment += f" | Domain: {domain}"
        blocks.append(f"{comment}\n{cpp}\n")

    _atomic_write(output_path, "\n".join(blocks))
    return True


def sync_from_github(
    repo_url=DEFAULT_REPO_URL,
    hof_path=None,
    regenerate=True,
    prune_invalid=True,
):
    hof_path = hof_path or str(PROJECT_ROOT / "hall_of_fame.json")
    _pull_if_clean(hof_path)
    local = _read_local(hof_path)
    remote = _fetch_remote(repo_url)
    merged = copy.deepcopy(local)
    updated_presets = set()

    if prune_invalid:
        for preset, tiers in merged.items():
            if not isinstance(tiers, dict):
                continue
            legacy_numbers = LEGACY_TIER_NUMBERS.get(preset, set())
            for tier, entry in list(tiers.items()):
                if (
                    _legacy_tier_number(tier) in legacy_numbers
                    or not isinstance(entry, dict)
                    or not _within_error_gate(preset, entry)
                ):
                    print(f"[sync] Removing stale or over-limit local record: {preset}/{tier}")
                    del tiers[tier]
                    updated_presets.add(preset)

    for preset, remote_tiers in remote.items():
        if preset not in PRESETS:
            # Unknown preset keys (incl. path-traversal attempts such as
            # "../evil") are never merged or used to build output paths.
            print(f"[sync] Skipping unknown preset entry: {preset!r}")
            continue
        if not isinstance(remote_tiers, dict):
            print(f"[sync] Skipping invalid preset entry: {preset}")
            continue
        local_tiers = merged.get(preset)
        if not isinstance(local_tiers, dict):
            local_tiers = {}
            merged[preset] = local_tiers

        for tier, remote_entry in remote_tiers.items():
            if _legacy_tier_number(tier) in LEGACY_TIER_NUMBERS.get(preset, set()):
                print(f"[sync] Skipping legacy degraded tier: {preset}/{tier}")
                continue
            if _uses_obsolete_reciprocal_guard(preset, remote_entry):
                print(f"[sync] Skipping stale {preset}/{tier}: obsolete 1e-5 reciprocal guard.")
                continue
            if not _within_error_gate(preset, remote_entry):
                print(f"[sync] Skipping {preset}/{tier}: maximum error exceeds the v6.3 gate.")
                continue
            remote_score = _record_score(preset, remote_entry)
            if (
                remote_score is None
                or not isinstance(remote_entry.get("cpp"), str)
                or not remote_entry["cpp"].strip()
            ):
                print(f"[sync] Skipping invalid tier entry: {preset}/{tier}")
                continue
            local_score = _record_score(preset, local_tiers.get(tier))
            if local_score is None or remote_score < local_score:
                local_tiers[tier] = remote_entry
                updated_presets.add(preset)

    if updated_presets:
        _atomic_write(hof_path, json.dumps(merged, indent=2, ensure_ascii=False))
        if regenerate:
            output_dir = os.path.join(os.path.dirname(os.path.abspath(hof_path)), "include")
            for preset in sorted(updated_presets):
                write_preset_header(preset, merged[preset], output_dir)
    if regenerate:
        generate_report(hof_path=hof_path)
    return merged


def regenerate_outputs(hof_path=None):
    hof_path = hof_path or str(PROJECT_ROOT / "hall_of_fame.json")
    hall_of_fame = _read_local(hof_path)
    output_dir = os.path.join(os.path.dirname(os.path.abspath(hof_path)), "include")
    presets = set(hall_of_fame)
    if os.path.isdir(output_dir):
        presets.update(
            os.path.basename(path).removesuffix("_kernels.hpp")
            for path in (
                os.path.join(output_dir, name)
                for name in os.listdir(output_dir)
                if name.endswith("_kernels.hpp")
            )
        )
    for preset in sorted(presets):
        tiers = hall_of_fame.get(preset)
        write_preset_header(preset, tiers if isinstance(tiers, dict) else {}, output_dir)
    generate_report(hof_path=hof_path)
