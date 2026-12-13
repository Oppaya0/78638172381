"""Sync kernel header copies: include/ -> best_hpp/ and plugin Private/Kernels/.

include/ is the source of truth (written by sync_hof.write_preset_header).
Plugin ships the subset its TUs include (11 originals + erf/gaussian and the
remaining families added later); best_hpp mirrors all 19.
Run: python scripts/sync_copies.py [--check]
"""
import argparse
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
INC = ROOT / "include"
BEST = ROOT / "best_hpp"
PLUGIN = ROOT / "Plugins" / "FastMathSIMD" / "Source" / "FastMathSIMD" / "Private" / "Kernels"


def plan():
    jobs = []
    if INC.is_dir():
        for f in sorted(INC.glob("*_kernels.hpp")):
            jobs.append((f, BEST / f.name))
    if PLUGIN.is_dir():
        for f in sorted(PLUGIN.glob("*_kernels.hpp")):
            src = INC / f.name
            if src.is_file():
                jobs.append((src, f))
    return jobs


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--check", action="store_true", help="exit 1 if any copy drifts")
    args = ap.parse_args()
    drift = 0
    for src, dst in plan():
        if dst.is_file() and src.read_bytes() == dst.read_bytes():
            continue
        drift += 1
        print(f"{'DRIFT' if args.check else 'SYNC'} {src.name} -> {dst}")
        if not args.check:
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(src, dst)
    print(f"{drift} drifted copie(s)")
    return 1 if (args.check and drift) else 0


if __name__ == "__main__":
    raise SystemExit(main())
