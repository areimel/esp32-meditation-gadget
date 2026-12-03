"""display: screen brightness (1-255); the feature needs board support too."""
from config.core import boolean, fields, integer

KEY, REQUIRED = "display", False
DEFAULT = {"enabled": True, "brightness": 200}
INCLUDES = ("<stdint.h>",)


def validate(value, ctx):
    value = fields(value, [], KEY, ["enabled", "brightness"])
    return {"enabled": boolean(value.get("enabled", True), "display.enabled"),
            "brightness": integer(value.get("brightness", 200), 1, 255, "display.brightness")}


def features(cfg, ctx):
    return {"FEATURE_DISPLAY": cfg["enabled"] and bool(ctx.board.get("display"))}


def emit(cfg, ctx):
    return [f"constexpr uint8_t DISPLAY_BRIGHTNESS = {cfg['brightness']};"]
