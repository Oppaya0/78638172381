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
    "fast_inv_sqrt_rsqrt",
    "fast_exp_decay",
    "fast_smoothstep_hermite",
    "fast_quat_slerp_approx",
    "fast_gravity_falloff",
    "fast_gaussian",
    "fast_erf",
    "fast_bessel_j0",
)

# Single source of truth for HoF/report error units + gates.
PERCENT_PRESETS = {
    "fast_exp", "fast_gelu", "fast_silu", "fast_rsqrt", "fast_sigmoid",
    "fast_cbrt", "fast_log",
}
LEGACY_TIER_NUMBERS = {
    "fast_exp": {1, 3},
    "fast_sigmoid": {2},
    "fast_silu": {2, 3},
    "fast_pow": {1, 2},
}
MAX_ERROR_LIMITS = {"%": 5.0, "abs": 0.5}


def entry_unit(preset, entry):
    # Entry-supplied "unit" is untrusted remote input: always resolve the
    # authoritative unit from the local registry (gate-bypass fix).
    return "%" if preset in PERCENT_PRESETS else "abs"


def error_limit_for_unit(unit):
    return MAX_ERROR_LIMITS.get(unit, -1)
