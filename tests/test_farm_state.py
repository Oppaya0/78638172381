import contextlib
import importlib
import io
import json
import sys
import tempfile
import types
import unittest
from pathlib import Path
from unittest.mock import patch


sync_hof_stub = types.ModuleType("scripts.sync_hof")
sync_hof_stub._record_score = lambda *_args: None
sync_hof_stub.sync_from_github = lambda **_kwargs: None
with patch.dict(sys.modules, {"scripts.sync_hof": sync_hof_stub}):
    farm = importlib.import_module("scripts.farm")


class FarmStateTests(unittest.TestCase):
    def test_read_resets_conflicted_json_with_warning(self):
        conflict = (
            '{\n  "stale_runs": {\n'
            "<<<<<<< Updated upstream\n"
            '    "fast_exp": 1\n=======\n'
            '    "fast_exp": 2\n>>>>>>> Stashed changes\n'
            "  }\n}\n"
        )
        with tempfile.TemporaryDirectory() as directory:
            state_path = Path(directory) / "farm_state.json"
            state_path.write_text(conflict, encoding="utf-8")
            output = io.StringIO()
            with patch.object(farm, "FARM_STATE_PATH", state_path):
                with contextlib.redirect_stderr(output):
                    state = farm._read_farm_state()

        self.assertEqual(state, {"stale_runs": {}})
        self.assertIn("Resetting stale-run counters", output.getvalue())

    def test_write_replaces_state_with_valid_json(self):
        state = {"stale_runs": {"fast_exp": 3}}
        with tempfile.TemporaryDirectory() as directory:
            state_path = Path(directory) / "farm_state.json"
            with patch.object(farm, "FARM_STATE_PATH", state_path):
                farm._write_farm_state(state)

            self.assertEqual(json.loads(state_path.read_text(encoding="utf-8")), state)
            self.assertEqual([path.name for path in Path(directory).iterdir()], [
                "farm_state.json"
            ])

    def test_snapshot_keeps_only_current_preset(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            include_dir = root / "include"
            results_dir = root / "results"
            include_dir.mkdir()
            results_dir.mkdir()
            (include_dir / "fast_exp_kernels.hpp").write_text(
                "new exp header", encoding="utf-8"
            )
            (include_dir / "fast_exp_decay_kernels.hpp").write_text(
                "decay header", encoding="utf-8"
            )
            for name in (
                "fast_exp_235959.hpp",
                "fast_exp_kernels_235959.hpp",
                "fast_exp_20261214_010203.hpp",
                "fast_exp_decay_235959.hpp",
                "fast_exp_notes.hpp",
            ):
                (results_dir / name).write_text("old", encoding="utf-8")

            output = io.StringIO()
            with patch.object(farm, "INCLUDE_DIR", include_dir):
                with patch.object(farm, "RESULTS_DIR", results_dir):
                    with contextlib.redirect_stdout(output):
                        snapshot = farm._snapshot_include_headers("fast_exp")

            self.assertIsNotNone(snapshot)
            self.assertEqual(
                snapshot.read_text(encoding="utf-8"), "new exp header"
            )
            self.assertEqual(
                sorted(path.name for path in results_dir.iterdir()),
                [
                    snapshot.name,
                    "fast_exp_decay_235959.hpp",
                    "fast_exp_notes.hpp",
                ],
            )
            self.assertIn("bench/results", output.getvalue())


if __name__ == "__main__":
    unittest.main()
