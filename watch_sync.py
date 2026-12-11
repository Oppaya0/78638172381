import argparse
import json
import time
from datetime import datetime
from pathlib import Path

from sync_hof import sync_from_github


PROJECT_DIR = Path(__file__).resolve().parent
HOF_PATH = PROJECT_DIR / "hall_of_fame.json"


def _read_local_records(path):
    try:
        with path.open("r", encoding="utf-8") as file:
            data = json.load(file)
    except FileNotFoundError:
        return {}
    if not isinstance(data, dict):
        raise ValueError(f"{path} must contain a JSON object at the top level")
    return data


def _header_snapshot():
    headers = {}
    for directory in (PROJECT_DIR, PROJECT_DIR / "hpp"):
        if directory.is_dir():
            for path in directory.glob("*_kernels.hpp"):
                headers[path] = path.read_bytes()
    return headers


def sync_once():
    before_records = _read_local_records(HOF_PATH)
    before_headers = _header_snapshot()
    merged = sync_from_github(hof_path=str(HOF_PATH))
    after_headers = _header_snapshot()

    updated_records = []
    for preset, tiers in merged.items():
        if not isinstance(tiers, dict):
            continue
        previous_tiers = before_records.get(preset, {})
        if not isinstance(previous_tiers, dict):
            previous_tiers = {}
        for tier, entry in tiers.items():
            if entry != previous_tiers.get(tier) and isinstance(entry, dict):
                updated_records.append(f"{preset}/{tier}")

    updated_headers = sorted(
        str(path.relative_to(PROJECT_DIR))
        for path, content in after_headers.items()
        if before_headers.get(path) != content
    )
    timestamp = datetime.now().astimezone().isoformat(timespec="seconds")
    if updated_records or updated_headers:
        details = []
        if updated_records:
            details.append("new record(s): " + ", ".join(sorted(updated_records)))
        if updated_headers:
            details.append("updated header(s): " + ", ".join(updated_headers))
        print(f"[{timestamp}] Hall-of-Fame sync: {'; '.join(details)}", flush=True)
    else:
        print(f"[{timestamp}] No new records or header updates.", flush=True)


def main():
    parser = argparse.ArgumentParser(description="Poll GitHub for Hall-of-Fame updates.")
    parser.add_argument(
        "--interval",
        type=float,
        default=300,
        help="polling interval in seconds (default: 300)",
    )
    parser.add_argument(
        "--once",
        action="store_true",
        help="run one sync pass and exit",
    )
    args = parser.parse_args()
    if args.interval <= 0:
        parser.error("--interval must be greater than zero")

    while True:
        sync_once()
        if args.once:
            return
        time.sleep(args.interval)


if __name__ == "__main__":
    main()
