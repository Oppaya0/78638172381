import re
import tempfile
import unittest
from pathlib import Path

from scripts.sync_hof import write_preset_header


class HeaderGenerationTests(unittest.TestCase):
    def test_tier_functions_get_unique_names(self):
        cpp = """
inline float fast_hypot_tier2_scalar(float x) noexcept { return x; }
inline __m256 fast_hypot_tier2_avx2(__m256 x) noexcept { return x; }
inline __m512 fast_hypot_tier2_avx512(__m512 x) noexcept { return x; }
"""
        tiers = {
            "Balanced (6..12 cycles)": {
                "cyc": 10.0,
                "mean": 0.01,
                "max": 0.02,
                "unit": "abs",
                "cpp": cpp,
            },
            "High-Prec (12..22 cycles)": {
                "cyc": 12.0,
                "mean": 0.005,
                "max": 0.01,
                "unit": "abs",
                "cpp": cpp,
            },
        }

        with tempfile.TemporaryDirectory() as directory:
            self.assertTrue(write_preset_header("fast_hypot", tiers, directory))
            header = (Path(directory) / "fast_hypot_kernels.hpp").read_text(
                encoding="utf-8"
            )

        names = re.findall(
            r"inline\s+(?:float|__m\d+)\s+(fast_hypot_tier\d+_\w+)\s*\(",
            header,
        )
        self.assertEqual(len(names), len(set(names)))
        self.assertIn("fast_hypot_tier2_scalar", names)
        self.assertIn("fast_hypot_tier3_scalar", names)


if __name__ == "__main__":
    unittest.main()
