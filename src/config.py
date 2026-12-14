import os
import numpy as np
from scipy.special import erf, j0
from .isa import TOTAL_OPS
from scripts.presets import PRESETS

ACTIVE_PRESET = os.getenv("GP_PRESET", "fast_rsqrt")
if ACTIVE_PRESET not in PRESETS:
    raise ValueError(
        f"Unknown GP_PRESET {ACTIVE_PRESET!r}; "
        f"expected one of: {', '.join(PRESETS)}"
    )

NUM_ISLANDS = 12
ISLAND_POP = 300
NUM_REGS = 6      # r0..r3 рабочие, r4=x (RO), r5=y (RO)
NUM_CONSTS = 6    # индексы 6..11 (c0..c5)

GENERATIONS = 50 if os.getenv("GP_QUICK") in ("1", "true") else 600
MIGRATION_INTERVAL = 25
TRAIN_SAMPLES = 512
POLISH_SAMPLES = 4096
VAL_SAMPLES = 1_000_000

IS_2D = False
IS_PAIR = False
Y_MIN, Y_MAX = 0.0, 0.0
USE_LOG_GRID = False
ALLOW_BIT_OPS = False
SMOOTHSTEP_QUINTIC = False

if ACTIVE_PRESET == "fast_exp":
    PRESET_NAME = "fast_exp"
    X_MIN, X_MAX = -10.0, 0.0
    ALLOW_BIT_OPS = True
    def target_function(x, y): return np.exp(x)

elif ACTIVE_PRESET == "fast_gelu":
    PRESET_NAME = "fast_gelu"
    X_MIN, X_MAX = -4.0, 4.0
    def target_function(x, y): return 0.5 * x * (1.0 + np.tanh(np.sqrt(2.0 / np.pi) * (x + 0.044715 * x**3)))

elif ACTIVE_PRESET == "fast_silu":
    PRESET_NAME = "fast_silu"
    X_MIN, X_MAX = -6.0, 6.0
    def target_function(x, y): return x / (1.0 + np.exp(-x))

elif ACTIVE_PRESET == "fast_rsqrt":
    PRESET_NAME = "fast_rsqrt"
    X_MIN, X_MAX = 0.01, 1000.0
    USE_LOG_GRID = True
    ALLOW_BIT_OPS = True
    def target_function(x, y): return 1.0 / np.sqrt(x)

elif ACTIVE_PRESET == "fast_sigmoid":
    PRESET_NAME = "fast_sigmoid"
    X_MIN, X_MAX = -8.0, 8.0
    def target_function(x, y): return 1.0 / (1.0 + np.exp(-x))

elif ACTIVE_PRESET == "fast_atan2":
    PRESET_NAME = "fast_atan2"
    IS_2D = True
    ALLOW_BIT_OPS = True
    X_MIN, X_MAX = -10.0, 10.0
    Y_MIN, Y_MAX = -10.0, 10.0
    def target_function(x, y): return np.arctan2(y, x)

elif ACTIVE_PRESET == "fast_sin_cos":
    PRESET_NAME = "fast_sin_cos"
    IS_PAIR = True
    ALLOW_BIT_OPS = True
    X_MIN, X_MAX = -np.pi, np.pi
    def target_function(x, y): return np.sin(x), np.cos(x)

elif ACTIVE_PRESET == "fast_cbrt":
    PRESET_NAME = "fast_cbrt"
    ALLOW_BIT_OPS = True
    USE_LOG_GRID = True
    X_MIN, X_MAX = 1.0e-6, 1.0e6
    def target_function(x, y): return np.cbrt(x)

elif ACTIVE_PRESET == "fast_log":
    PRESET_NAME = "fast_log"
    ALLOW_BIT_OPS = True
    USE_LOG_GRID = True
    X_MIN, X_MAX = 1.0e-6, 1.0e6
    def target_function(x, y): return np.log(x)

elif ACTIVE_PRESET == "fast_pow":
    PRESET_NAME = "fast_pow"
    IS_2D = True
    ALLOW_BIT_OPS = True
    X_MIN, X_MAX = 0.1, 10.0
    Y_MIN, Y_MAX = -3.0, 3.0
    def target_function(x, y): return np.power(x, y)

elif ACTIVE_PRESET == "fast_hypot":
    PRESET_NAME = "fast_hypot"
    IS_2D = True
    ALLOW_BIT_OPS = True
    X_MIN, X_MAX = -100.0, 100.0
    Y_MIN, Y_MAX = -100.0, 100.0
    def target_function(x, y): return np.hypot(x, y)

elif ACTIVE_PRESET == "fast_inv_sqrt_rsqrt":
    PRESET_NAME = "fast_inv_sqrt_rsqrt"
    X_MIN, X_MAX = 1.0e-4, 1.0e4
    USE_LOG_GRID = True
    ALLOW_BIT_OPS = True
    def target_function(x, y): return 1.0 / np.sqrt(x)

elif ACTIVE_PRESET == "fast_exp_decay":
    PRESET_NAME = "fast_exp_decay"
    X_MIN, X_MAX = 0.0, 20.0
    ALLOW_BIT_OPS = True
    def target_function(x, y): return np.exp(-x)

elif ACTIVE_PRESET == "fast_smoothstep_hermite":
    PRESET_NAME = "fast_smoothstep_hermite"
    X_MIN, X_MAX = 0.0, 1.0
    def target_function(x, y):
        t = np.clip(x, 0.0, 1.0)
        if SMOOTHSTEP_QUINTIC:
            return t * t * t * (t * (t * 6.0 - 15.0) + 10.0)
        return t * t * (3.0 - 2.0 * t)

elif ACTIVE_PRESET == "fast_quat_slerp_approx":
    PRESET_NAME = "fast_quat_slerp_approx"
    IS_2D = True
    X_MIN, X_MAX = 0.0, 1.0
    Y_MIN, Y_MAX = 0.0, 1.0
    def target_function(x, y):
        dot = np.clip(x, 0.0, 1.0)
        t = np.clip(y, 0.0, 1.0)
        theta = np.arccos(dot)
        sin_theta = np.sin(theta)
        numerator = np.sin((1.0 - t) * theta)
        result = 1.0 - t
        np.divide(numerator, sin_theta, out=result, where=sin_theta > 1.0e-8)
        return result

elif ACTIVE_PRESET == "fast_gravity_falloff":
    PRESET_NAME = "fast_gravity_falloff"
    X_MIN, X_MAX = 0.0, 100.0
    ALLOW_BIT_OPS = True
    def target_function(x, y): return 1.0 / np.power(x + 0.01, 1.5)

elif ACTIVE_PRESET == "fast_gaussian":
    PRESET_NAME = "fast_gaussian"
    X_MIN, X_MAX = -4.0, 4.0
    def target_function(x, y): return np.exp(-x * x)

elif ACTIVE_PRESET == "fast_erf":
    PRESET_NAME = "fast_erf"
    X_MIN, X_MAX = -4.0, 4.0
    def target_function(x, y): return erf(x)

elif ACTIVE_PRESET == "fast_bessel_j0":
    PRESET_NAME = "fast_bessel_j0"
    X_MIN, X_MAX = 0.0, 15.0
    ALLOW_BIT_OPS = True
    def target_function(x, y): return j0(x)

PROG_LEN = 26 if ACTIVE_PRESET == "fast_pow" else (
    18 if ACTIVE_PRESET == "fast_bessel_j0" else
    15 if ACTIVE_PRESET == "fast_gravity_falloff" else
    (13 if ACTIVE_PRESET == "fast_exp" else (18 if IS_2D else 12))
)
NUM_OPS = TOTAL_OPS if ALLOW_BIT_OPS else 11
USE_ABS_ERROR = IS_PAIR or (IS_2D and PRESET_NAME in ("fast_atan2", "fast_hypot", "fast_pow")) or (
    PRESET_NAME in ("fast_silu", "fast_gelu", "fast_sigmoid", "fast_exp_decay",
                    "fast_smoothstep_hermite",
                    "fast_quat_slerp_approx",
                    "fast_gaussian", "fast_erf", "fast_bessel_j0")
)
if PRESET_NAME == "fast_inv_sqrt_rsqrt":
    MAX_ERROR_LIMIT = 0.01
    MAX_ERROR_REPORT_LIMIT = 0.002
elif PRESET_NAME == "fast_exp_decay":
    MAX_ERROR_LIMIT = 0.5
    MAX_ERROR_REPORT_LIMIT = 1.0e-5
elif PRESET_NAME == "fast_smoothstep_hermite":
    MAX_ERROR_LIMIT = 0.0001
    MAX_ERROR_REPORT_LIMIT = 1.0e-6
elif PRESET_NAME == "fast_quat_slerp_approx":
    MAX_ERROR_LIMIT = 0.5
    MAX_ERROR_REPORT_LIMIT = 5.0e-4
elif PRESET_NAME == "fast_gravity_falloff":
    MAX_ERROR_LIMIT = 0.01
    MAX_ERROR_REPORT_LIMIT = 5.0e-4
else:
    MAX_ERROR_LIMIT = 0.5 if USE_ABS_ERROR else 0.05
    MAX_ERROR_REPORT_LIMIT = 0.5 if USE_ABS_ERROR else 5.0

if os.environ.get("GP_SMOKE") == "1":
    GENERATIONS = int(os.environ.get("GP_SMOKE_GENERATIONS", "10"))
    if GENERATIONS <= 0:
        raise ValueError("GP_SMOKE_GENERATIONS must be greater than zero")
    MIGRATION_INTERVAL = 1
    ISLAND_POP = 16
    TRAIN_SAMPLES = 32
    POLISH_SAMPLES = 64
    VAL_SAMPLES = 512
