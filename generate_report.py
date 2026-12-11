import json
import math
import os
from datetime import datetime, timezone


TARGET_ARCHITECTURE = "AMD Ryzen 5 7600X / Zen 4 Native AVX-512 / Zero-LUT"

BASELINES = (
    ("fast_atan2", "CodeReview SE 7th-order AVX polynomial", "~0.004 rad max", "~20 cyc", ""),
    ("fast_atan2", "mazzo.li Hastings polynomial", "~0.00017 rad max", "~22 cyc", ""),
    ("fast_hypot", "Alpha-Max-Plus-Beta-Min", "3.96% max", "Not specified", "0 divisions"),
    ("fast_hypot", "2-region Alpha-Max", "~1.0% max", "Not specified", ""),
    ("fast_pow", "PJRC bit-hack", "4–8% error", "Not specified", ""),
    ("fast_pow", "HXA7241 LUT", "0.02% max", "Not specified", "Requires an 8 KB L1 LUT"),
    ("fast_rsqrt", "`_mm512_rsqrt14_ps` + 1 Newton–Raphson step", "0.0437% max", "~9 cyc", ""),
)

ACTIVATION_PRESETS = ("fast_silu", "fast_gelu", "fast_sigmoid")


def _finite_number(value):
    try:
        number = float(value)
    except (TypeError, ValueError):
        return None
    return number if math.isfinite(number) else None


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
        if mean is None or maximum is None:
            continue
        score = 0.75 * mean + 0.25 * maximum
        if best is None or score < best["score"]:
            best = {
                "tier": _tier_label(tier),
                "cyc": _finite_number(entry.get("cyc")),
                "mean": mean,
                "max": maximum,
                "score": score,
            }
    return best


def _format_number(value):
    return "—" if value is None else f"{value:.6g}"


def _markdown_cell(value):
    return str(value).replace("|", r"\|").replace("\r", " ").replace("\n", " ")


def _current_record_text(record):
    if record is None:
        return "—"
    cyc = _format_number(record["cyc"])
    return (
        f'{record["tier"]}; {cyc} cyc; '
        f'mean {_format_number(record["mean"])}; '
        f'max {_format_number(record["max"])}; '
        f'composite {_format_number(record["score"])}'
    )


def _comparison_rows(records):
    baselines = list(BASELINES)
    for preset in ACTIVATION_PRESETS:
        baselines.extend(
            (
                (preset, "5th-order minimax polynomial", "0.001–0.002 absolute", "Not specified", ""),
                (preset, "SLEEF", "1–3.5 ULP", "~25–40 cyc", ""),
            )
        )

    lines = []
    for preset, alternative, error, cycles, notes in baselines:
        record = records.get(preset)
        lines.append(
            "| "
            + " | ".join(
                _markdown_cell(value)
                for value in (
                    preset,
                    _current_record_text(record),
                    alternative,
                    error,
                    cycles,
                    notes or "—",
                )
            )
            + " |"
        )
    return lines


def generate_benchmarks_md(hof_path="hall_of_fame.json", output_path=None):
    """Generate BENCHMARKS.md from the current Hall-of-Fame JSON records."""
    if output_path is None:
        output_path = os.path.join(
            os.path.dirname(os.path.abspath(hof_path)),
            "BENCHMARKS.md",
        )

    if os.path.exists(hof_path):
        with open(hof_path, "r", encoding="utf-8") as file:
            hall_of_fame = json.load(file)
        if not isinstance(hall_of_fame, dict):
            raise ValueError(f"{hof_path} must contain a JSON object at the top level")
    else:
        hall_of_fame = {}

    records = {
        preset: _best_record(tiers) if isinstance(tiers, dict) else None
        for preset, tiers in hall_of_fame.items()
    }

    timestamp = datetime.now(timezone.utc).isoformat(timespec="seconds").replace("+00:00", "Z")
    lines = [
        "# Fast-Math & Physics Kernel Crafter — v6.2 Benchmarks & SOTA Comparison",
        "",
        f"**Generated:** {timestamp}",
        f"**Target architecture:** {TARGET_ARCHITECTURE}",
        "",
        "## 1. Current Hall-of-Fame Scores (v6.2)",
        "",
        "| Preset | Best tier | Estimated cycles | Mean error | Max error | Composite score |",
        "| --- | --- | ---: | ---: | ---: | ---: |",
    ]

    if records:
        for preset in sorted(records):
            record = records[preset]
            if record is None:
                values = (preset, "—", "—", "—", "—", "—")
            else:
                values = (
                    preset,
                    record["tier"],
                    _format_number(record["cyc"]),
                    _format_number(record["mean"]),
                    _format_number(record["max"]),
                    _format_number(record["score"]),
                )
            lines.append("| " + " | ".join(_markdown_cell(value) for value in values) + " |")
    else:
        lines.append("| No Hall-of-Fame records found | — | — | — | — | — |")

    lines.extend(
        [
            "",
            "Composite score = `0.75 × mean error + 0.25 × max error`; the lowest-scoring valid tier is shown for each preset.",
            "",
            "## 2. Head-to-Head vs. Best Open-Source / Free Alternatives",
            "",
            "| Preset | Current v6.2 best record | Free alternative | Reference error | Reference cycles | Notes |",
            "| --- | --- | --- | --- | --- | --- |",
        ]
    )
    lines.extend(_comparison_rows(records))
    lines.extend(
        [
            "",
            "Current errors and reference errors use the conventions stated for each benchmark; units can differ by function. Alternative figures are reference values supplied for comparison, not measurements made by this report.",
            "",
            "## 3. Next Milestones / Roadmap",
            "",
            "## Next Block / Upcoming Targets",
            "",
            "- [ ] v6.3+: `fast_sin_cos`",
            "- [ ] v6.3+: `fast_cbrt`",
            "- [ ] v6.3+: `fast_log`",
            "- [ ] Native C++ AVX-512 throughput microbenchmarks",
            "",
        ]
    )

    with open(output_path, "w", encoding="utf-8", newline="\n") as file:
        file.write("\n".join(lines))
    return output_path


if __name__ == "__main__":
    generate_benchmarks_md()
