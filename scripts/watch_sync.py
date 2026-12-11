import argparse
import json
import os
import subprocess
import sys
import threading
import time
from datetime import datetime
from pathlib import Path

PROJECT_DIR = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(PROJECT_DIR))
from scripts.sync_hof import sync_from_github

HOF_PATH = PROJECT_DIR / "hall_of_fame.json"
INCLUDE_DIR = PROJECT_DIR / "include"
SUBPROCESS_CREATION_FLAGS = (
    subprocess.CREATE_NO_WINDOW if sys.platform == "win32" else 0
)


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
    if INCLUDE_DIR.is_dir():
        for path in INCLUDE_DIR.glob("*_kernels.hpp"):
            headers[path] = path.read_bytes()
    return headers


def sync_once():
    before_records = _read_local_records(HOF_PATH)
    before_headers = _header_snapshot()
    merged = sync_from_github(hof_path=str(HOF_PATH))
    after_headers = _header_snapshot()

    updated_presets = set()
    for preset, tiers in merged.items():
        if not isinstance(tiers, dict):
            continue
        previous_tiers = before_records.get(preset, {})
        if not isinstance(previous_tiers, dict):
            previous_tiers = {}
        for tier, entry in tiers.items():
            if entry != previous_tiers.get(tier) and isinstance(entry, dict):
                updated_presets.add(preset)

    updated_headers = sorted(
        str(path.relative_to(PROJECT_DIR))
        for path, content in after_headers.items()
        if before_headers.get(path) != content
    )
    return sorted(updated_presets), updated_headers


def _timestamp():
    return datetime.now().astimezone().isoformat(timespec="seconds")


def _report_sync(updated_presets, updated_headers, timestamp):
    if updated_presets or updated_headers:
        details = []
        if updated_presets:
            details.append("updated preset(s): " + ", ".join(updated_presets))
        if updated_headers:
            details.append("updated header(s): " + ", ".join(updated_headers))
        print(f"[{timestamp}] Hall-of-Fame sync: {'; '.join(details)}", flush=True)
    else:
        print(f"[{timestamp}] No new records or header updates.", flush=True)


class TrayApplication:
    def __init__(self, interval):
        self.interval = interval
        self.icon = None
        self.stop_event = threading.Event()
        self.sync_lock = threading.Lock()
        self.status_lock = threading.Lock()
        self.last_sync = "never"

    def _set_tooltip(self, status, timestamp=None):
        with self.status_lock:
            if timestamp is not None:
                self.last_sync = timestamp
            title = (
                f"Hall-of-Fame Sync | Last: {self.last_sync} | "
                f"Status: {status}"
            )
            self.icon.title = title[:127]

    def _run_sync(self):
        if not self.sync_lock.acquire(blocking=False):
            self._set_tooltip("Sync already running")
            return

        self._set_tooltip("Syncing")
        try:
            updated_presets, updated_headers = sync_once()
        except Exception as exc:
            timestamp = _timestamp()
            status = f"Failed: {exc}"
            self._set_tooltip(status, timestamp)
            print(f"[{timestamp}] Hall-of-Fame sync failed: {exc}", flush=True)
            self.icon.notify(str(exc), "Hall-of-Fame sync failed")
        else:
            timestamp = _timestamp()
            if updated_presets:
                status = f"Updated {len(updated_presets)} preset(s)"
            elif updated_headers:
                status = f"Updated {len(updated_headers)} header(s)"
            else:
                status = "Up to date"
            self._set_tooltip(status, timestamp)
            _report_sync(updated_presets, updated_headers, timestamp)
            if updated_presets:
                self.icon.notify(
                    "New records for: " + ", ".join(updated_presets),
                    "Hall-of-Fame records updated",
                )
        finally:
            self.sync_lock.release()

    def sync_now(self, icon, item):
        threading.Thread(
            target=self._run_sync,
            name="hall-of-fame-sync-now",
            daemon=True,
        ).start()

    def open_hpp_folder(self, icon, item):
        try:
            subprocess.Popen(
                ["explorer.exe", str(INCLUDE_DIR)],
                creationflags=SUBPROCESS_CREATION_FLAGS,
            )
        except OSError as exc:
            self._set_tooltip(f"Could not open include: {exc}")
            self.icon.notify(str(exc), "Could not open include folder")

    def exit(self, icon, item):
        self.stop_event.set()
        self.icon.stop()

    def _periodic_sync(self):
        while not self.stop_event.is_set():
            self._run_sync()
            self.stop_event.wait(self.interval)

    def run(self, pystray, image):
        menu = pystray.Menu(
            pystray.MenuItem("Sync Now", self.sync_now),
            pystray.MenuItem("Open include Folder", self.open_hpp_folder),
            pystray.MenuItem("Exit", self.exit),
        )
        self.icon = pystray.Icon(
            "HallOfFameSync",
            image,
            "Hall-of-Fame Sync | Last: never | Status: Starting",
            menu,
        )

        def setup(icon):
            icon.visible = True
            threading.Thread(
                target=self._periodic_sync,
                name="hall-of-fame-periodic-sync",
                daemon=True,
            ).start()

        self.icon.run(setup=setup)


def _create_tray_image(Image, ImageDraw):
    image = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    draw.ellipse((2, 2, 61, 61), fill="#16A34A", outline="#22D3EE", width=4)
    draw.line((16, 33, 27, 44, 49, 20), fill="#FFFFFF", width=6, joint="curve")
    return image


def _run_background(interval):
    while True:
        try:
            updated_presets, updated_headers = sync_once()
        except Exception as exc:
            print(f"[{_timestamp()}] Hall-of-Fame sync failed: {exc}", flush=True)
        else:
            _report_sync(updated_presets, updated_headers, _timestamp())
        time.sleep(interval)


def _ensure_standard_streams():
    if sys.stdout is None:
        sys.stdout = open(os.devnull, "w", encoding="utf-8")
    if sys.stderr is None:
        sys.stderr = open(os.devnull, "w", encoding="utf-8")


def main():
    _ensure_standard_streams()
    parser = argparse.ArgumentParser(description="Poll GitHub for Hall-of-Fame updates.")
    parser.add_argument(
        "--interval",
        type=float,
        default=3600,
        help="polling interval in seconds (default: 3600)",
    )
    parser.add_argument(
        "--once",
        action="store_true",
        help="run one sync pass and exit",
    )
    parser.add_argument(
        "--tray",
        action="store_true",
        help="run as a system-tray application",
    )
    args = parser.parse_args()
    if args.interval <= 0:
        parser.error("--interval must be greater than zero")

    if args.once:
        try:
            updated_presets, updated_headers = sync_once()
        except Exception as exc:
            print(f"[{_timestamp()}] Hall-of-Fame sync failed: {exc}", flush=True)
            return 1
        _report_sync(updated_presets, updated_headers, _timestamp())
        return 0

    if args.tray:
        try:
            import pystray
            from PIL import Image, ImageDraw
        except ImportError as exc:
            print(f"[{_timestamp()}] Tray dependencies unavailable: {exc}", flush=True)
            _run_background(args.interval)
            return 0
        TrayApplication(args.interval).run(
            pystray,
            _create_tray_image(Image, ImageDraw),
        )
        return 0

    _run_background(args.interval)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
