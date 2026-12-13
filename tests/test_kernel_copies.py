import hashlib, unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
INC = ROOT / "include"
BEST = ROOT / "best_hpp"
PLUGIN = ROOT / "Plugins" / "FastMathSIMD" / "Source" / "FastMathSIMD" / "Private" / "Kernels"

def h(p): return hashlib.sha256(p.read_bytes()).hexdigest() if p.exists() else None

class KernelCopyTests(unittest.TestCase):
    def test_best_hpp_matches_include(self):
        if not BEST.is_dir(): self.skipTest("best_hpp absent")
        for f in sorted(INC.glob("*_kernels.hpp")):
            self.assertEqual(h(BEST / f.name), h(f), f"best_hpp drift: {f.name}")
    def test_plugin_matches_include(self):
        if not PLUGIN.is_dir(): self.skipTest("plugin kernels absent")
        for f in sorted(PLUGIN.glob("*_kernels.hpp")):
            self.assertEqual(h(INC / f.name), h(f), f"plugin drift: {f.name}")

if __name__ == "__main__":
    unittest.main()
