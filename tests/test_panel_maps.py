"""Fails if the arrow bitmaps or the WROOM column map drift apart between sketches.

Reads the .ino source as text. It checks that the sketches agree with each other, not that the arrows
point the right way on the real panel. pod_a.ino still maps the panel by rows, so its map is not compared.
It does not check the draw loops: swapping x and y in a call to idx() would still pass.
Run from the repo root:  python -m unittest discover -s tests
"""
import re
import unittest
from pathlib import Path

FW = Path(__file__).resolve().parent.parent / "firmware"
SKETCHES = {p.stem: p.read_text(encoding="utf-8") for p in sorted(FW.glob("*/*.ino"))}
DIRS = {"up", "right", "down", "left"}


def bitmap(text):
    return [int(v, 16) for v in re.findall(r"0x[0-9A-Fa-f]{2}", text)]


def arrows(src):
    """{direction: 8 row bytes}, from ARROW_UP[8] style arrays or an ARROWS[4][8] table plus its names."""
    single = re.findall(r"ARROW_(UP|RIGHT|DOWN|LEFT)\[8\]\s*=\s*\{(.*?)\}", src)
    if single:
        return {name.lower(): bitmap(rows) for name, rows in single}
    table = re.search(r"ARROWS\[4\]\[8\]\s*=\s*\{(.*?)\}\s*;", src, re.S)
    if not table:
        return {}
    names = re.search(r"\b(?:ARROW_)?NAMES\[4\]\s*=\s*\{(.*?)\}", src).group(1)
    return dict(zip(re.findall(r'"(\w+)"', names), map(bitmap, re.findall(r"\{(.*?)\}", table.group(1)))))


def column_map(src):
    """LED index for each (x, y), worked out from the sketch's own 'x * 8 + ((cond) ? a : b)' formula."""
    m = re.search(r"x \* 8 \+ \((\(.+\)) \? ([^:]+) : ([^)]+)\)", src)
    if not m:
        return None
    cond, a, b = m.groups()
    formula = f"x * 8 + (({a}) if {cond.replace('&&', 'and')} else ({b}))"
    snaking = "bool serpentine = false" not in src     # wroom_arrow_test can switch snaking off
    return [eval(formula, {"x": x, "y": y, "serpentine": snaking}) for y in range(8) for x in range(8)]


class PanelMaps(unittest.TestCase):
    def test_arrow_bitmaps_match(self):
        found = {name: a for name, src in SKETCHES.items() if (a := arrows(src))}
        self.assertLessEqual({"pod_a", "wroom_arrow_test", "wroom_button_modes"}, set(found), "arrows not found")
        for name, a in found.items():
            self.assertEqual(set(a), DIRS, name)
            self.assertEqual(a, found["pod_a"], f"{name} arrows differ from pod_a")

    def test_column_maps_match_and_cover_the_panel(self):
        found = {name: m for name, src in SKETCHES.items() if (m := column_map(src))}
        self.assertLessEqual({"wroom_arrow_test", "wroom_button_modes"}, set(found), "column map not found")
        for name, m in found.items():
            self.assertEqual(sorted(m), list(range(64)), f"{name} does not use each LED once")
            self.assertEqual(m, found["wroom_button_modes"], f"{name} map differs from wroom_button_modes")


if __name__ == "__main__":
    unittest.main()
