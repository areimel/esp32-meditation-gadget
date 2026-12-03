import copy
import unittest

from support import BOARDS
from config.boards import board_defines, button_count, validate_board, select_board
from config.core import ConfigError


def macros(board_id):
    strings, plain = board_defines(board_id, BOARDS[board_id], {"FEATURE_DISPLAY": True}, "1.2.3")
    return dict(strings), dict(plain)


class BoardTests(unittest.TestCase):
    def test_real_rows_validate(self):
        self.assertEqual(sorted(BOARDS), ["cyd", "cyd-cap", "cyd-st7789"])
        for board_id, board in BOARDS.items():
            validate_board(board_id, board)
            self.assertEqual(button_count(board), 0)

    def test_cyd_macros(self):
        strings, plain = macros("cyd")
        self.assertEqual(strings["APP_BOARD_ID"], "cyd")
        self.assertEqual(strings["FIRMWARE_VERSION"], "1.2.3")
        self.assertIn("ILI9341", strings["BOARD_LABEL"])
        expected = {"BOARD_HAS_DISPLAY": 1, "BOARD_PANEL_ILI9341": 1, "BOARD_PANEL_ST7789": 0,
                    "BOARD_BL_PIN": 21, "BOARD_TOUCH_XPT2046": 1, "BOARD_TOUCH_CST820": 0,
                    "BOARD_TOUCH_SCLK": 25, "BOARD_TOUCH_MOSI": 32, "BOARD_TOUCH_MISO": 39,
                    "BOARD_TOUCH_CS": 33, "BOARD_TOUCH_IRQ": 36, "BOARD_TOUCH_X_MIN": 300,
                    "BOARD_TOUCH_X_MAX": 3800, "BOARD_TOUCH_Y_MIN": 250, "BOARD_TOUCH_Y_MAX": 3800,
                    "BOARD_TOUCH_SWAP_XY": 0, "BOARD_TOUCH_INVERT_X": 0, "BOARD_TOUCH_INVERT_Y": 0,
                    "FEATURE_DISPLAY": 1}
        self.assertEqual(plain, expected)

    def test_cap_macros(self):
        _, plain = macros("cyd-cap")
        self.assertEqual((plain["BOARD_PANEL_ST7789"], plain["BOARD_BL_PIN"]), (1, 27))
        self.assertEqual((plain["BOARD_TOUCH_CST820"], plain["BOARD_TOUCH_XPT2046"]), (1, 0))
        for name, value in (("SDA", 33), ("SCL", 32), ("RST", 25), ("IRQ", 21)):
            self.assertEqual(plain[f"BOARD_TOUCH_{name}"], value)
        self.assertNotIn("BOARD_TOUCH_CS", plain)
        self.assertNotIn("BOARD_DRIVER_M5", plain)

    def test_unknown_keys_reported_with_path(self):
        board = copy.deepcopy(BOARDS["cyd"])
        board["led"] = {"pin": 1}
        with self.assertRaisesRegex(ConfigError, r"cyd\.led"):
            validate_board("cyd", board)
        board = copy.deepcopy(BOARDS["cyd"])
        board["touch"]["sda"] = 1
        with self.assertRaisesRegex(ConfigError, r"cyd\.touch\.sda"):
            validate_board("cyd", board)

    def test_invalid_values(self):
        cases = [("panel", "ili9486", "cyd.panel"), ("backlight_pin", "21", "cyd.backlight_pin"),
                 ("display", 1, "cyd.display")]
        for key, value, path in cases:
            board = copy.deepcopy(BOARDS["cyd"])
            board[key] = value
            with self.assertRaisesRegex(ConfigError, path):
                validate_board("cyd", board)
        board = copy.deepcopy(BOARDS["cyd"])
        board["touch"]["invert_x"] = 1
        with self.assertRaisesRegex(ConfigError, r"cyd\.touch\.invert_x"):
            validate_board("cyd", board)
        board["touch"] = {"type": "ft6236"}
        with self.assertRaisesRegex(ConfigError, r"cyd\.touch\.type"):
            validate_board("cyd", board)

    def test_unknown_board(self):
        with self.assertRaises(ConfigError):
            select_board(BOARDS, "sticks3")


if __name__ == "__main__":
    unittest.main()
