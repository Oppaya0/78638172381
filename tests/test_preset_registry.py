import ast, re, unittest
from pathlib import Path
from scripts.presets import PRESETS

ROOT = Path(__file__).resolve().parents[1]


class PresetRegistryTests(unittest.TestCase):
    def test_every_preset_has_config_branch(self):
        src = (ROOT / "src" / "config.py").read_text(encoding="utf-8")
        branches = set(re.findall(r'ACTIVE_PRESET\s*==\s*"([^"]+)"', src))
        for p in PRESETS:
            self.assertIn(p, branches, f"missing config branch: {p}")
        self.assertEqual(set(PRESETS), branches)

    def test_presets_module_parses(self):
        tree = ast.parse((ROOT / "scripts" / "presets.py").read_text(encoding="utf-8"))
        names = [n.value for n in ast.walk(tree) if isinstance(n, ast.Constant) and isinstance(n.value, str)]
        for p in PRESETS:
            self.assertIn(p, names)


if __name__ == "__main__":
    unittest.main()
