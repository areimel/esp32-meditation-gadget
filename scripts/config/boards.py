"""Board table lookup, validation and the compiler defines derived from it."""
import subprocess

from config.core import ConfigError, fields, load_yaml

PANELS = ("ili9341", "st7789")
XPT_PINS = ["sclk", "mosi", "miso", "cs", "irq"]
XPT_CAL = ["x_min", "x_max", "y_min", "y_max"]
XPT_FLAGS = ["swap_xy", "invert_x", "invert_y"]
CST_PINS = ["sda", "scl", "rst", "irq"]
TOUCH_TYPES = {"xpt2046": XPT_PINS + XPT_CAL + XPT_FLAGS, "cst820": CST_PINS}


def load_boards(path):
    return load_yaml(path)


def select_board(boards, board_id):
    if board_id not in boards:
        raise ConfigError("custom_board", f"unknown board {board_id!r}; known: {sorted(boards)}")
    return boards[board_id]


def button_count(board):
    return board.get("buttons", 0)


def _int(value, path, low, high):
    if type(value) is not int or not low <= value <= high:
        raise ConfigError(path, f"must be an integer between {low} and {high}")
    return value


def validate_touch(touch, path):
    if not isinstance(touch, dict) or touch.get("type") not in TOUCH_TYPES:
        raise ConfigError(f"{path}.type", f"must be one of {sorted(TOUCH_TYPES)}")
    keys = TOUCH_TYPES[touch["type"]]
    fields(touch, ["type", *keys], path)
    for key in keys:
        if key in XPT_FLAGS:
            if type(touch[key]) is not bool:
                raise ConfigError(f"{path}.{key}", "must be true or false")
        else:
            _int(touch[key], f"{path}.{key}", 0, 4095 if key in XPT_CAL else 48)


def validate_board(board_id, board):
    """Check one boards.yaml row; unknown keys are errors reported with their path."""
    path = board_id
    fields(board, ["label", "chip", "buttons", "display", "battery", "panel", "backlight_pin", "touch"], path)
    for key in ("label", "chip"):
        if not isinstance(board[key], str) or not board[key]:
            raise ConfigError(f"{path}.{key}", "must be non-empty text")
    _int(board["buttons"], f"{path}.buttons", 0, 8)
    for key in ("display", "battery"):
        if type(board[key]) is not bool:
            raise ConfigError(f"{path}.{key}", "must be true or false")
    if board["panel"] not in PANELS:
        raise ConfigError(f"{path}.panel", f"must be one of {list(PANELS)}")
    _int(board["backlight_pin"], f"{path}.backlight_pin", 0, 48)
    validate_touch(board["touch"], f"{path}.touch")


def firmware_version(cwd):
    try:
        out = subprocess.run(["git", "describe", "--tags", "--always"], cwd=cwd, capture_output=True,
                             text=True, timeout=10, check=True).stdout.strip()
    except (OSError, subprocess.SubprocessError):
        out = ""
    return out or "0.0.0-dev"


def board_defines(board_id, board, features, version):
    """Return ([(name, str)], [(name, value)]) for CPPDEFINES; the first list is stringified."""
    validate_board(board_id, board)
    touch = board["touch"]
    kind = touch["type"]
    strings = [("APP_BOARD_ID", board_id), ("BOARD_LABEL", board["label"]), ("FIRMWARE_VERSION", version)]
    plain = [("BOARD_HAS_DISPLAY", int(board["display"])),
             *[(f"BOARD_PANEL_{p.upper()}", int(board["panel"] == p)) for p in PANELS],
             ("BOARD_BL_PIN", board["backlight_pin"]),
             *[(f"BOARD_TOUCH_{t.upper()}", int(kind == t)) for t in TOUCH_TYPES]]
    for key in TOUCH_TYPES[kind]:
        value = touch[key]
        plain.append((f"BOARD_TOUCH_{key.upper()}", int(value) if isinstance(value, bool) else value))
    plain += [(name, int(on)) for name, on in sorted(features.items())]
    return strings, plain
