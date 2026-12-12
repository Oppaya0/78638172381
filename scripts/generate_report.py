import json
import math
import os
import sys
from datetime import datetime, timezone
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

PROJECT_ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(PROJECT_ROOT))
from scripts.presets import PRESETS


TARGET_ARCHITECTURE = "AMD Ryzen 5 7600X / Zen 4 Native AVX-512"
README_START = "<!-- BENCHMARKS_START -->"
README_END = "<!-- BENCHMARKS_END -->"
CHART_MARKDOWN = "![Zen 4 AVX-512 speedup versus accuracy](assets/zen4_avx512_benchmark.png)"
CHART_COLORS = (
    "#38bdf8", "#a78bfa", "#34d399", "#fbbf24", "#fb7185", "#22d3ee",
    "#c084fc", "#4ade80", "#f97316", "#60a5fa", "#e879f9",
)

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
        "[Local benchmark notes](bench/benchmark_py.py)",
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


def _best_record(tiers, preset):
    best = None
    for tier, entry in tiers.items():
        if not isinstance(tier, str) or not isinstance(entry, dict):
            continue
        mean = _finite_number(entry.get("mean"))
        maximum = _finite_number(entry.get("max"))
        cycles = _finite_number(entry.get("cyc"))
        if mean is None or maximum is None or cycles is None:
            continue
        unit = entry.get("unit", "%" if preset in PERCENT_PRESETS else "abs")
        error_limit = 5.0 if unit == "%" else 0.5 if unit == "abs" else -1
        if mean < 0 or maximum < 0 or maximum > error_limit:
            continue
        score = 0.75 * mean + 0.25 * maximum
        if best is None or score < best["score"]:
            best = {
                "tier": _tier_label(tier),
                "cyc": cycles,
                "mean": mean,
                "max": maximum,
                "score": score,
                "unit": unit,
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
            best = _best_record(tiers, preset)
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
    lines = [line for line in readme.splitlines() if line != CHART_MARKDOWN]
    if lines and lines[0].startswith("# "):
        content = lines[1:]
        while content and not content[0].strip():
            content.pop(0)
        lines = [lines[0], "", CHART_MARKDOWN, ""] + content
    else:
        while lines and not lines[0].strip():
            lines.pop(0)
        lines[:0] = [CHART_MARKDOWN, ""]
    readme = "\n".join(lines) + "\n"
    before, remainder = readme.split(README_START, 1)
    _, after = remainder.split(README_END, 1)
    return f"{before}{README_START}\n{report}\n{README_END}{after}"


def _chart_font(size):
    try:
        return ImageFont.truetype("DejaVuSans.ttf", size)
    except OSError:
        return ImageFont.load_default()


def _draw_marker(draw, x, y, tier, color):
    radius = 7
    bounds = (x - radius, y - radius, x + radius, y + radius)
    if tier == "Ultra-Fast":
        draw.rectangle(bounds, fill=color, outline="#f8fafc", width=1)
    elif tier == "Balanced":
        draw.polygon(
            ((x, y - radius - 1), (x + radius + 1, y),
             (x, y + radius + 1), (x - radius - 1, y)),
            fill=color,
            outline="#f8fafc",
        )
    else:
        draw.ellipse(bounds, fill=color, outline="#f8fafc", width=1)


def _generate_speedup_chart(native_results_path, output_path):
    with open(native_results_path, "r", encoding="utf-8") as file:
        native_results = json.load(file)
    rows = [
        row for row in native_results.get("results", [])
        if row.get("implementation") == "AVX-512"
        and _finite_number(row.get("speedup_vs_std")) is not None
        and _finite_number(row.get("max_rel_percent")) is not None
        and row.get("non_finite_outputs", 1) == 0
    ]
    if not rows:
        raise ValueError(f"{native_results_path} contains no valid AVX-512 benchmark rows")

    width, height = 1800, 1100
    image = Image.new("RGB", (width, height), "#0b1120")
    draw = ImageDraw.Draw(image)
    title_font = _chart_font(34)
    subtitle_font = _chart_font(17)
    label_font = _chart_font(16)
    small_font = _chart_font(13)
    draw.text((100, 42), "Zen 4 AVX-512 | Speedup vs. Accuracy", font=title_font, fill="#f8fafc")
    draw.text(
        (102, 95),
        "Each point is an AVX-512 kernel tier. Lower maximum relative error is better.",
        font=subtitle_font,
        fill="#94a3b8",
    )

    left, top, right, bottom = 135, 175, 1400, 895
    plot_bg = "#111b2e"
    grid = "#26344a"
    draw.rectangle((left, top, right, bottom), fill=plot_bg)
    errors = [
        max(float(row["max_rel_percent"]), 1.0e-6)
        for row in rows
    ]
    minimum_log = math.floor(math.log10(min(errors)))
    maximum_log = math.ceil(math.log10(max(errors)))
    if minimum_log == maximum_log:
        maximum_log += 1
    x_min, x_max = 10.0 ** minimum_log, 10.0 ** maximum_log
    max_speedup = max(float(row["speedup_vs_std"]) for row in rows)
    y_max = max(10, math.ceil(max_speedup / 10.0) * 10)

    def x_position(error):
        fraction = (math.log10(max(error, x_min)) - minimum_log) / (maximum_log - minimum_log)
        return int(left + fraction * (right - left))

    def y_position(speedup):
        return int(bottom - speedup / y_max * (bottom - top))

    for power in range(minimum_log, maximum_log + 1):
        error = 10.0 ** power
        x = x_position(error)
        draw.line((x, top, x, bottom), fill=grid, width=1)
        label = f"{error:g}%"
        bounds = draw.textbbox((0, 0), label, font=small_font)
        draw.text((x - (bounds[2] - bounds[0]) // 2, bottom + 12), label, font=small_font, fill="#cbd5e1")

    tick_step = max(1, math.ceil(y_max / 8 / 5) * 5)
    for speedup in range(0, y_max + 1, tick_step):
        y = y_position(speedup)
        draw.line((left, y, right, y), fill=grid, width=1)
        draw.text((left - 55, y - 10), f"{speedup}×", font=small_font, fill="#cbd5e1")
    one_x = y_position(1.0)
    draw.line((left, one_x, right, one_x), fill="#64748b", width=2)
    draw.text((left + 10, one_x - 20), "standard library baseline", font=small_font, fill="#94a3b8")

    families = list(dict.fromkeys(row["family"] for row in rows))
    colors = {family: CHART_COLORS[index % len(CHART_COLORS)] for index, family in enumerate(families)}
    for row in rows:
        error = max(float(row["max_rel_percent"]), 1.0e-6)
        speedup = float(row["speedup_vs_std"])
        if speedup < 0:
            continue
        tier = row.get("tier", "")
        tier_marker = tier if tier in ("Ultra-Fast", "Balanced") else "High-Prec"
        _draw_marker(draw, x_position(error), y_position(speedup), tier_marker, colors[row["family"]])

    draw.text((left + (right - left) // 2 - 150, bottom + 48), "Maximum relative error (%) — logarithmic scale", font=label_font, fill="#e2e8f0")
    draw.text((left, top - 28), "Speedup vs. standard library (×)", font=label_font, fill="#e2e8f0")

    legend_x, legend_y = 1460, 180
    draw.text((legend_x, legend_y), "KERNEL FAMILY", font=label_font, fill="#f8fafc")
    for index, family in enumerate(families):
        y = legend_y + 36 + index * 29
        draw.ellipse((legend_x, y + 3, legend_x + 14, y + 17), fill=colors[family])
        draw.text((legend_x + 24, y), family, font=small_font, fill="#cbd5e1")

    tier_y = legend_y + 36 + len(families) * 29 + 22
    draw.text((legend_x, tier_y), "TIER MARKERS", font=label_font, fill="#f8fafc")
    for index, tier in enumerate(("Ultra-Fast", "Balanced", "High-Prec")):
        y = tier_y + 34 + index * 28
        _draw_marker(draw, legend_x + 8, y + 7, tier, "#93c5fd")
        draw.text((legend_x + 24, y), tier, font=small_font, fill="#cbd5e1")

    draw.text(
        (left, height - 42),
        "Benchmark input domains and measurement details: bench/native_bench_results.json",
        font=small_font,
        fill="#64748b",
    )
    Path(output_path).parent.mkdir(parents=True, exist_ok=True)
    image.save(output_path, format="PNG", optimize=True)


def generate_report(hof_path=None, readme_path=None, benchmarks_path=None):
    """Generate the README benchmark section and standalone BENCHMARKS.md."""
    if hof_path is None:
        hof_path = str(Path(__file__).resolve().parents[1] / "hall_of_fame.json")
    directory = os.path.dirname(os.path.abspath(hof_path))
    if readme_path is None:
        readme_path = os.path.join(directory, "README.md")
    if benchmarks_path is None:
        benchmarks_path = os.path.join(directory, "BENCHMARKS.md")
    native_results_path = os.path.join(directory, "bench", "native_bench_results.json")
    chart_path = os.path.join(directory, "assets", "zen4_avx512_benchmark.png")

    with open(hof_path, "r", encoding="utf-8") as file:
        hall_of_fame = json.load(file)
    if not isinstance(hall_of_fame, dict):
        raise ValueError(f"{hof_path} must contain a JSON object at the top level")

    records = _records_from_hof(hall_of_fame)
    if not records:
        raise ValueError(f"{hof_path} contains no valid numeric benchmark records")

    _generate_speedup_chart(native_results_path, chart_path)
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
    ]
    missing_presets = [preset for preset in PRESETS if preset not in records]
    if missing_presets:
        report_lines.extend(
            [
                "",
                "### Presets without a validated kernel",
                "",
                "| Preset | Status |",
                "| --- | --- |",
                *(
                    f"| {_markdown_cell(preset)} | No Hall-of-Fame record passed the accuracy gate. |"
                    for preset in missing_presets
                ),
            ]
        )
    report_lines.extend(
        [
            "",
            "### Open-source reference comparisons",
            "",
            *comparison_rows,
            "",
            "Reference figures retain their original domain and measurement qualifiers; published cycle counts are included only where the cited source reports them. The 4% to 8% PJRC claim and the fifth-order minimax ranges are legacy report entries without verified source coefficients or test domains. The rsqrt Newton–Raphson bound is for ideal arithmetic and excludes floating-point rounding. SLEEF's published accuracy bounds apply to supported accurate-function variants, and its benchmark documentation uses a separate Intel Core i7-6700 setup.",
        ]
    )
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
        "Refresh this report and the README chart with `python scripts/generate_report.py`. Chart generation requires Pillow (`python -m pip install pillow`).",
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


def generate_benchmarks_md(hof_path=None, output_path=None):
    """Compatibility wrapper for earlier callers; also refreshes README.md."""
    if hof_path is None:
        hof_path = str(Path(__file__).resolve().parents[1] / "hall_of_fame.json")
    directory = os.path.dirname(os.path.abspath(hof_path))
    return generate_report(
        hof_path=hof_path,
        benchmarks_path=output_path or os.path.join(directory, "BENCHMARKS.md"),
    )[1]


if __name__ == "__main__":
    readme, benchmarks = generate_report()
    print(f"Generated {readme} and {benchmarks}")
