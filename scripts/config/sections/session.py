"""session: defaults for a new breathing session (length and pace)."""
from config.core import ConfigError, fields

KEY, REQUIRED = "session", False
DEFAULT = {"default_minutes": 3, "default_pace": 1.0}
INCLUDES = ("<stdint.h>",)
MINUTES = (1, 3, 5, 10)
PACES = (0.75, 1.0, 1.25, 1.5)


def _choice(value, allowed, path):
    # bool is an int subclass; reject it so `true` never reads as 1 minute.
    if isinstance(value, bool) or not isinstance(value, (int, float)) or value not in allowed:
        raise ConfigError(path, f"must be one of {list(allowed)}")
    return value


def validate(value, ctx):
    value = fields(value, [], KEY, DEFAULT)
    value = {**DEFAULT, **value}
    return {"default_minutes": _choice(value["default_minutes"], MINUTES, "session.default_minutes"),
            "default_pace": float(_choice(value["default_pace"], PACES, "session.default_pace"))}


def emit(cfg, ctx):
    return [f"constexpr uint8_t SESSION_DEFAULT_MINUTES = {cfg['default_minutes']};",
            f"constexpr uint8_t SESSION_DEFAULT_PACE_PCT = {round(cfg['default_pace'] * 100)};"]
