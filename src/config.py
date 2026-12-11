import numpy as np
from .isa import TOTAL_OPS

ACTIVE_PRESET = "fast_pow"

NUM_ISLANDS = 12
ISLAND_POP = 300
NUM_REGS = 6      # r0..r3 рабочие, r4=x (RO), r5=y (RO)
NUM_CONSTS = 6    # индексы 6..11 (c0..c5)

GENERATIONS = 600
MIGRATION_INTERVAL = 25
TRAIN_SAMPLES = 512
POLISH_SAMPLES = 4096
VAL_SAMPLES = 1_000_000

IS_2D = False
IS_PAIR = False
Y_MIN, Y_MAX = 0.0, 0.0
USE_LOG_GRID = False
ALLOW_BIT_OPS = False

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

PROG_LEN = 26 if ACTIVE_PRESET == "fast_pow" else (13 if ACTIVE_PRESET == "fast_exp" else (18 if IS_2D else 12))
NUM_OPS = TOTAL_OPS if ALLOW_BIT_OPS else 11
USE_ABS_ERROR = IS_PAIR or (IS_2D and PRESET_NAME in ("fast_atan2", "fast_hypot", "fast_pow")) or (
    PRESET_NAME in ("fast_silu", "fast_gelu", "fast_sigmoid")
)
MAX_ERROR_LIMIT = 0.5 if USE_ABS_ERROR else 0.05
MAX_ERROR_REPORT_LIMIT = 0.5 if USE_ABS_ERROR else 5.0
