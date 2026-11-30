"""Host model of the Pod A beam logic, checked with Python's built-in unittest.

This models the firmware logic. It is not the firmware: it is a Python copy of two rules in
firmware/pod_a/pod_a.ino, and it has to be kept in step with that file by hand.

  1. Beam-gap rule (beamBroken): the beam counts as broken when millis() has moved on more than
     BEAM_GAP_MS since the receiver last read LOW. millis() is whole milliseconds.
  2. Cue-arming rule (the "cue" command with b, plus beamPresent): a beam cue only starts if the
     receiver reads LOW at least once within BEAM_GAP_MS. Otherwise the pod answers {"err":"beam"}.

Pod B is modelled as 600 us of beam, 600 us of nothing, repeating (BURST_US in pod_b.ino).
The receiver is assumed to read LOW for the whole burst and HIGH for the whole gap.

Run from the repo root:  python -m unittest discover -s tests
"""
import random
import unittest

BEAM_GAP_MS = 5      # pod_a.ino
BURST_US = 600       # pod_b.ino: burst on for 600 us, then off for 600 us
STEP_US = 20         # model time step; the real loop rate is not measured


def ms(t_us):
    return t_us // 1000          # millis() only counts whole milliseconds


def pod_b(break_us=None, phase_us=0, missing_burst=None):
    """Receiver output: True = LOW = beam seen. The body enters the beam at break_us."""
    def low(t_us):
        if break_us is not None and t_us >= break_us:
            return False
        burst = (t_us + phase_us) // (2 * BURST_US)
        if burst == missing_burst:
            return False
        return (t_us + phase_us) % (2 * BURST_US) < BURST_US
    return low


def no_beam(t_us):
    return False                 # Pod B off or not aimed at Pod A


def beam_present(low, t_us):
    """beamPresent(): watch for up to BEAM_GAP_MS. Returns (seen, time when it returned)."""
    t0 = t_us
    while ms(t_us) - ms(t0) <= BEAM_GAP_MS:
        if low(t_us):
            return True, t_us
        t_us += STEP_US
    return False, t_us


def run_cue(low, start_us=0, timeout_ms=30000):
    """'cue ... b <timeout_ms>' then loop(). Returns (event, rt_ms, detect_time_us)."""
    seen, t = beam_present(low, start_us)
    if not seen:
        return "err_beam", None, None
    cue_start = last_seen = ms(t)  # lastBeamSeen and cueStart are both set to millis() at arming
    while True:
        now = ms(t)
        if low(t):
            last_seen = now
        rt = now - cue_start
        if now - last_seen > BEAM_GAP_MS:
            return "beam", rt, t
        if rt >= timeout_ms:
            return "timeout", rt, t
        t += STEP_US


class BeamLogic(unittest.TestCase):
    def test_steady_beam_never_breaks(self):
        for phase in range(0, 2 * BURST_US, 100):
            event, rt, _ = run_cue(pod_b(phase_us=phase), timeout_ms=200)
            self.assertEqual(event, "timeout", f"false break at phase {phase} us")

    def test_one_missed_burst_is_not_a_break(self):
        event, _, _ = run_cue(pod_b(missing_burst=20), timeout_ms=200)
        self.assertEqual(event, "timeout")

    def test_break_detected_4_to_6_ms_after_body_enters(self):
        rng = random.Random(1)
        lat_ms = []
        for _ in range(500):
            brk = rng.randint(20000, 60000)
            event, _, t = run_cue(pod_b(break_us=brk, phase_us=rng.randint(0, 2 * BURST_US - 1)))
            self.assertEqual(event, "beam")
            lat_ms.append((t - brk) / 1000)
        # Earlier run of the same model: 4.4 to 6.0 ms, mean 5.3 ms (simulated, not measured).
        self.assertGreaterEqual(min(lat_ms), BEAM_GAP_MS - 1)
        self.assertLessEqual(max(lat_ms), BEAM_GAP_MS + 1)
        self.assertAlmostEqual(sum(lat_ms) / len(lat_ms), 5.3, delta=0.3)

    def test_no_beam_at_start_is_refused(self):
        # Without the arming check the pod armed anyway and reported a valid-looking
        # {"event":"beam",...,"rt_ms":6} with nobody in the lane.
        event, rt, _ = run_cue(no_beam)
        self.assertEqual((event, rt), ("err_beam", None))


if __name__ == "__main__":
    unittest.main()
