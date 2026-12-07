"""Fails if the beam constants in the Python model drift from the firmware.

Checks the numbers only. The logic in test_beam_logic.py is still a hand-kept copy of pod_a.ino.
Run from the repo root:  python -m unittest discover -s tests
"""
import re
import unittest
from pathlib import Path

from test_beam_logic import BEAM_GAP_MS, BURST_US

FW = Path(__file__).resolve().parent.parent / "firmware"


def fw_const(sketch, name):
    m = re.search(rf"\b{name}\s*=\s*(\d+)\s*;", (FW / sketch).read_text(encoding="utf-8"))
    assert m, f"{name} not found in {sketch}"
    return int(m.group(1))


class ModelMatchesFirmware(unittest.TestCase):
    def test_beam_gap_ms(self):
        self.assertEqual(fw_const("pod_a/pod_a.ino", "BEAM_GAP_MS"), BEAM_GAP_MS, "model out of step with firmware")

    def test_burst_us(self):
        self.assertEqual(fw_const("pod_b/pod_b.ino", "BURST_US"), BURST_US, "model out of step with firmware")


if __name__ == "__main__":
    unittest.main()
