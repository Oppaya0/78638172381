import json
import math
import os
from datetime import datetime, timezone


PRESETS = (
    "fast_exp",
    "fast_gelu",
    "fast_silu",
    "fast_rsqrt",
    "fast_sigmoid",
    "fast_atan2",
    "fast_hypot",
    "fast_pow",
    "fast_sin_cos",
    "fast_cbrt",
    "fast_log",
)

TARGET_ARCHITECTURE = "AMD Ryzen 5 7600X / Zen 4 Native AVX-512"
README_START = "<!-- BENCHMARKS_START -->"
README_END = "<!-- BENCHMARKS_END -->"

BASELINES = (
    (
        "fast_atan2",
        "CodeReview SE AVX approximation",
        "about 0.0002 rad maximum absolute error; author reports under 0.1 degree",
        "[CodeReview SE](https://codereview.stackexchange.com/questions/174617/avx-assembly-for-fast-atan2-approximation)",
    ),
    (
        "fast_atan2",
        "mazzo.li vectorized atan2 auto_1",
        "0.000109283 degree maximum error; 8.29 cycles per element on Xeon W-2145",
        "[mazzo.li](https://mazzo.li/posts/vectorized-atan2.html)",
    ),
    (
        "fast_hypot",
        "Alpha-Max-Plus-Beta-Min",
        "2.41% mean and 3.96% maximum relative error for the optimum alpha/beta coefficients",
        "[Alpha-max-plus-beta-min algorithm](https://en.wikipedia.org/wiki/Alpha_max_plus_beta_min_algorithm)",
    ),
    (
        "fast_pow",
        "PJRC bit-hack",
        "4% to 8% error (legacy local claim; underlying PJRC source was not verified)",
        "Legacy report entry; no matching PJRC source was verified",
    ),
    (
        "fast_pow",
        "HXA7241 table approximation",
        "mean error below 0.01%; maximum error below 0.02%; 8 KiB table at precision 11",
        "[HXA7241 source](https://github.com/hxa7241/powfast/blob/master/fast-pow-adjustable_hxa7241_2007.html)",
    ),
    (
        "fast_rsqrt",
        "`_mm512_rsqrt14_ps` plus one Newton–Raphson step",
        "initial intrinsic error below 0.006103515625%; ideal-arithmetic NR residual below 5.588049134520255e-7%; floating-point rounding is excluded",
        "[VRSQRT14PS instruction reference](https://www.felixcloutier.com/x86/vrsqrt14ps)",
    ),
    (
        "fast_rsqrt",
        "Local Quake-Plus fast_rsqrt kernel",
        "0.043% error at 9 optimizer cycles (legacy code comment; not an `_mm512_rsqrt14_ps` measurement)",
        "[Local benchmark notes](benchmark_py.py)",
    ),
    (
        "fast_exp",
        "Fifth-order minimax polynomial",
        "0.001 to 0.002 absolute error (existing project reference claim)",
        "Legacy report entry; coefficients and test domain were not recorded",
    ),
    (
        "fast_gelu",
        "Fifth-order minimax polynomial",
        "0.001 to 0.002 absolute error (existing project reference claim)",
        "Legacy report entry; coefficients and test domain were not recorded",
    ),
    (
        "fast_silu",
        "Fifth-order minimax polynomial",
        "0.001 to 0.002 absolute error (existing project reference claim)",
        "Legacy report entry; coefficients and test domain were not recorded",
    ),
    (
        "fast_sigmoid",
        "Fifth-order minimax polynomial",
        "0.001 to 0.002 absolute error (existing project reference claim)",
        "Legacy report entry; coefficients and test domain were not recorded",
    ),
    (
        "fast_exp",
        "SLEEF single-precision math",
        "up to 1 ULP maximum error for supported accurate functions; no per-function cycle figure quoted here",
        "[SLEEF accuracy and benchmark documentation](https://sleef.org/)",
    ),
    (
        "fast_gelu",
        "SLEEF single-precision math",
        "up to 1 ULP maximum error for supported accurate functions; no per-function cycle figure quoted here",
        "[SLEEF accuracy and benchmark documentation](https://sleef.org/)",
    ),
    (
        "fast_silu",
        "SLEEF single-precision math",
        "up to 1 ULP maximum error for supported accurate functions; no per-function cycle figure quoted here",
        "[SLEEF accuracy and benchmark documentation](https://sleef.org/)",
    ),
    (
        "fast_sigmoid",
        "SLEEF single-precision math",
        "up to 1 ULP maximum error for supported accurate functions; no per-function cycle figure quoted here",
        "[SLEEF accuracy and benchmark documentation](https://sleef.org/)",
    ),
)

PERCENT_PRESETS = {"fast_exp", "fast_gelu", "fast_silu", "fast_rsqrt", "fast_sigmoid", "fast_cbrt", "fast_log"}


def _finite_number(value):
    try:
        number = float(value)
    except (TypeError, ValueError):
        return None
    return number if math.isfinite(number) else None


def _format_number(value):
    number = _finite_number(value)
    if number is None:
        raise ValueError(f"Expected a finite numeric value, got {value!r}")
    return repr(number)


def _tier_label(tier):
    for label in ("Ultra-Fast", "Balanced", "High-Prec"):
        if tier.startswith(label):
            return label
    return tier


def _best_record(tiers):
    best = None
    for tier, entry in tiers.items():
        if not isinstance(tier, str) or not isinstance(entry, dict):
            continue
        mean = _finite_number(entry.get("mean"))
        maximum = _finite_number(entry.get("max"))
        cycles = _finite_number(entry.get("cyc"))
        if mean is None or maximum is None or cycles is None:
            continue
        score = 0.75 * mean + 0.25 * maximum
        if best is None or score < best["score"]:
            best = {
                "tier": _tier_label(tier),
                "cyc": cycles,
                "mean": mean,
                "max": maximum,
                "score": score,
                "unit": entry.get("unit", "%" if tier in PERCENT_PRESETS else None),
                "validation_samples": entry.get("validation_samples"),
            }
    return best


def _markdown_cell(value):
    return str(value).replace("|", r"\|").replace("\r", " ").replace("\n", " ")


def _records_from_hof(hall_of_fame):
    records = {}
    for preset in PRESETS:
        tiers = hall_of_fame.get(preset)
        if isinstance(tiers, dict):
            best = _best_record(tiers)
            if best is not None:
                records[preset] = best
    return records


def _benchmark_tables(records):
    current_rows = [
        "| Preset | Best tier | Cycles (optimizer estimate) | Mean error | Max error | Composite score |",
        "| --- | --- | ---: | ---: | ---: | ---: |",
    ]
    for preset in PRESETS:
        record = records.get(preset)
        if record is None:
            continue
        unit = record["unit"] or ("%" if preset in PERCENT_PRESETS else "absolute")
        suffix = "%" if unit == "%" else " abs"
        current_rows.append(
            "| "
            + " | ".join(
                _markdown_cell(value)
                for value in (
                    preset,
                    record["tier"],
                    _format_number(record["cyc"]),
                    f"{_format_number(record['mean'])}{suffix}",
                    f"{_format_number(record['max'])}{suffix}",
                    _format_number(record["score"]),
                )
            )
            + " |"
        )

    comparison_rows = [
        "| Preset | Current cycles (optimizer estimate) | Current mean error | Current max error | Free reference and published result | Source |",
        "| --- | ---: | ---: | ---: | --- | --- |",
    ]
    for preset, name, result, source in BASELINES:
        record = records.get(preset)
        if record is None:
            continue
        unit = record["unit"] or ("%" if preset in PERCENT_PRESETS else "absolute")
        suffix = "%" if unit == "%" else " abs"
        comparison_rows.append(
            "| "
            + " | ".join(
                _markdown_cell(value)
                for value in (
                    preset,
                    _format_number(record["cyc"]),
                    f"{_format_number(record['mean'])}{suffix}",
                    f"{_format_number(record['max'])}{suffix}",
                    f"{name}: {result}",
                    source,
                )
            )
            + " |"
        )
    return current_rows, comparison_rows


def _readme_content(path, report):
    if os.path.exists(path):
        with open(path, "r", encoding="utf-8") as file:
            readme = file.read()
    else:
        readme = (
            "# Fast-Math & Physics Kernel Crafter\n\n"
            "Benchmark results are generated from the local Hall of Fame.\n\n"
            f"{README_START}\n{README_END}\n"
        )

    start_count = readme.count(README_START)
    end_count = readme.count(README_END)
    if start_count != end_count or start_count > 1:
        raise ValueError(f"{path} must contain exactly one balanced benchmark marker pair")
    if start_count == 0:
        readme = readme.rstrip() + f"\n\n{README_START}\n{README_END}\n"
    before, remainder = readme.split(README_START, 1)
    _, after = remainder.split(README_END, 1)
    return f"{before}{README_START}\n{report}\n{README_END}{after}"


def generate_report(hof_path="hall_of_fame.json", readme_path=None, benchmarks_path=None):
    """Generate the README benchmark section and standalone BENCHMARKS.md."""
    directory = os.path.dirname(os.path.abspath(hof_path))
    if readme_path is None:
        readme_path = os.path.join(directory, "README.md")
    if benchmarks_path is None:
        benchmarks_path = os.path.join(directory, "BENCHMARKS.md")

    with open(hof_path, "r", encoding="utf-8") as file:
        hall_of_fame = json.load(file)
    if not isinstance(hall_of_fame, dict):
        raise ValueError(f"{hof_path} must contain a JSON object at the top level")

    records = _records_from_hof(hall_of_fame)
    if not records:
        raise ValueError(f"{hof_path} contains no valid numeric benchmark records")

    current_rows, comparison_rows = _benchmark_tables(records)
    timestamp = datetime.now(timezone.utc).isoformat(timespec="seconds").replace("+00:00", "Z")
    report_lines = [
        f"## Benchmark results — generated {timestamp}",
        "",
        f"**Target:** {TARGET_ARCHITECTURE}. Cycles are the optimizer's instruction-cost estimates, not measured hardware cycle counters.",
        "",
        "### Hall of Fame",
        "",
        *current_rows,
        "",
        "Composite score = `0.75 × mean error + 0.25 × max error`; lower is better. Errors retain the unit reported by the benchmark.",
        "",
        "### Open-source reference comparisons",
        "",
        *comparison_rows,
        "",
        "Reference figures retain their original domain and measurement qualifiers; published cycle counts are included only where the cited source reports them. The 4% to 8% PJRC claim and the fifth-order minimax ranges are legacy report entries without verified source coefficients or test domains. The rsqrt Newton–Raphson bound is for ideal arithmetic and excludes floating-point rounding. SLEEF's published accuracy bounds apply to supported accurate-function variants, and its benchmark documentation uses a separate Intel Core i7-6700 setup.",
    ]
    report = "\n".join(report_lines)

    readme = _readme_content(readme_path, report)
    with open(readme_path, "w", encoding="utf-8", newline="\n") as file:
        file.write(readme)

    benchmarks_lines = [
        "# Fast-Math & Physics Kernel Crafter — Benchmarks",
        "",
        f"**Generated:** {timestamp}",
        "",
        report,
        "",
    ]
    native_marker = "## Native Zen 4 benchmark"
    if os.path.exists(benchmarks_path):
        with open(benchmarks_path, "r", encoding="utf-8") as file:
            existing_benchmarks = file.read()
        native_start = existing_benchmarks.find(native_marker)
        if native_start >= 0:
            benchmarks_lines.extend(["", existing_benchmarks[native_start:].rstrip(), ""])
    with open(benchmarks_path, "w", encoding="utf-8", newline="\n") as file:
        file.write("\n".join(benchmarks_lines))
    return readme_path, benchmarks_path


def generate_benchmarks_md(hof_path="hall_of_fame.json", output_path=None):
    """Compatibility wrapper for earlier callers; also refreshes README.md."""
    directory = os.path.dirname(os.path.abspath(hof_path))
    return generate_report(
        hof_path=hof_path,
        benchmarks_path=output_path or os.path.join(directory, "BENCHMARKS.md"),
    )[1]


if __name__ == "__main__":
    readme, benchmarks = generate_report()
    print(f"Generated {readme} and {benchmarks}")
