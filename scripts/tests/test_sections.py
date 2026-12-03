import copy
import unittest

from support import make_ctx, default_config
from config.core import ConfigError
from generate_config import render


class SectionTests(unittest.TestCase):
    def setUp(self):
        self.data = default_config()

    def rejected(self, section, key, value):
        data = copy.deepcopy(self.data)
        data[section][key] = value
        with self.assertRaises(ConfigError) as caught:
            render(data, make_ctx())
        self.assertIn(f"{section}.{key}", str(caught.exception))

    def test_default_renders(self):
        header, features = render(self.data, make_ctx())
        self.assertIn("#pragma once", header)
        self.assertIn("namespace AppConfig {", header)
        self.assertIn('PROJECT_NAME = "Meditation Gadget"', header)
        self.assertIn("DISPLAY_BRIGHTNESS = 200;", header)
        self.assertIn("DEBOUNCE_MS = 20;", header)
        self.assertIn("DOUBLE_CLICK_MS = 250;", header)
        self.assertIn("LONG_PRESS_MS = 600;", header)
        self.assertIn("constexpr uint8_t SESSION_DEFAULT_MINUTES = 3;", header)
        self.assertIn("constexpr uint8_t SESSION_DEFAULT_PACE_PCT = 100;", header)
        self.assertEqual(features, {"FEATURE_DISPLAY": True})

    def test_optional_sections_default(self):
        for key in ("display", "gestures", "session"):
            del self.data[key]
        header, _ = render(self.data, make_ctx())
        self.assertIn("LONG_PRESS_MS = 600;", header)
        self.assertIn("SESSION_DEFAULT_MINUTES = 3;", header)
        self.assertIn("DISPLAY_BRIGHTNESS = 200;", header)

    def test_bounds(self):
        self.rejected("project", "name", "")
        self.rejected("project", "name", "x" * 33)
        self.rejected("display", "brightness", 0)
        self.rejected("display", "brightness", 256)
        self.rejected("gestures", "debounce_ms", 0)
        self.rejected("gestures", "double_click_ms", 49)
        self.rejected("gestures", "long_press_ms", 99)

    def test_gesture_ordering_message_unchanged(self):
        self.data["gestures"] = {"debounce_ms": 100, "double_click_ms": 80, "long_press_ms": 650}
        with self.assertRaises(ConfigError) as caught:
            render(self.data, make_ctx())
        self.assertIn("Gesture timing must satisfy debounce_ms < double_click_ms < long_press_ms",
                      str(caught.exception))

    def test_session_values(self):
        self.data["session"] = {"default_minutes": 10, "default_pace": 1.25}
        header, _ = render(self.data, make_ctx())
        self.assertIn("SESSION_DEFAULT_MINUTES = 10;", header)
        self.assertIn("SESSION_DEFAULT_PACE_PCT = 125;", header)
        self.data["session"] = {"default_pace": 0.75}
        header, _ = render(self.data, make_ctx())
        self.assertIn("SESSION_DEFAULT_PACE_PCT = 75;", header)

    def test_session_validation(self):
        for minutes in (0, 2, 15, True, "3", 3.5):
            with self.subTest(minutes=minutes):
                self.rejected("session", "default_minutes", minutes)
        for pace in (0.5, 2, 1.1, "1.0", True):
            with self.subTest(pace=pace):
                self.rejected("session", "default_pace", pace)
        self.rejected("session", "default_seconds", 5)

    def test_removed_sections_are_unknown(self):
        for key in ("ble", "wifi", "ota", "buttons"):
            data = dict(self.data, **{key: {}})
            with self.assertRaises(ConfigError) as caught:
                render(data, make_ctx())
            self.assertIn(key, str(caught.exception))

    def test_display_feature_follows_config_and_board(self):
        self.data["display"]["enabled"] = False
        _, features = render(self.data, make_ctx())
        self.assertFalse(features["FEATURE_DISPLAY"])


if __name__ == "__main__":
    unittest.main()
