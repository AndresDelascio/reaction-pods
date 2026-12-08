"""Draws docs/images/beam-gap-delay.svg: how long after the body enters the beam the gap rule
reports a break, from the Python model in test_beam_logic.py (simulated, not measured).

Same 500 trials and seed as test_break_detected_4_to_6_ms_after_body_enters. Standard library only.
Run from the repo root:  python tests/plot_gap_delay.py
"""
import random
from pathlib import Path

from test_beam_logic import BEAM_GAP_MS, BURST_US, pod_b, run_cue

OUT = Path(__file__).resolve().parent.parent / "docs" / "images" / "beam-gap-delay.svg"

rng = random.Random(1)
lat_ms = []
for _ in range(500):
    brk = rng.randint(20000, 60000)
    _, _, t = run_cue(pod_b(break_us=brk, phase_us=rng.randint(0, 2 * BURST_US - 1)))
    lat_ms.append((t - brk) / 1000)

lo, hi, mean = min(lat_ms), max(lat_ms), sum(lat_ms) / len(lat_ms)
BIN_MS, X0_MS, X1_MS = 0.1, 4.0, 6.5
counts = [0] * round((X1_MS - X0_MS) / BIN_MS)
for v in lat_ms:
    counts[int((v - X0_MS) / BIN_MS)] += 1

# Plot area in SVG pixels
W, H, L, R, T, B = 900, 420, 70, 30, 70, 70
pw, ph, ymax = W - L - R, H - T - B, max(counts) * 1.15
x = lambda ms: L + (ms - X0_MS) / (X1_MS - X0_MS) * pw
y = lambda n: T + ph - n / ymax * ph

s = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" width="{W}" height="{H}" '
     f'font-family="\'Segoe UI\', Helvetica, Arial, sans-serif" fill="#1e242c">',
     f'<rect width="{W}" height="{H}" fill="#f3f5ee"/>',
     f'<text x="{L}" y="32" font-size="19" font-weight="bold">Beam-break detection delay, Python model of the '
     f'{BEAM_GAP_MS} ms gap rule (simulated, not measured)</text>',
     f'<text x="{L}" y="54" font-size="14" fill="#69727c">{len(lat_ms)} trials, body enters at a random phase of '
     f'Pod B\'s {BURST_US} µs on / {BURST_US} µs off bursts. Model time step 20 µs (assumed).</text>']
for i, n in enumerate(counts):
    if n:
        x0 = x(X0_MS + i * BIN_MS)
        s.append(f'<rect x="{x0 + 1:.1f}" y="{y(n):.1f}" width="{pw * BIN_MS / (X1_MS - X0_MS) - 2:.1f}" '
                 f'height="{T + ph - y(n):.1f}" fill="#69727c"/>')
for v, label, colour in ((lo, "min", "#18b057"), (mean, "mean", "#c4372c"), (hi, "max", "#18b057")):
    s.append(f'<line x1="{x(v):.1f}" y1="{T}" x2="{x(v):.1f}" y2="{T + ph}" stroke="{colour}" '
             f'stroke-width="2" stroke-dasharray="6 4"/>')
    s.append(f'<text x="{x(v) + 4:.1f}" y="{T + 14}" font-size="14" fill="{colour}">{label} {v:.2f} ms</text>')
s.append(f'<line x1="{L}" y1="{T + ph}" x2="{L + pw}" y2="{T + ph}" stroke="#1e242c"/>')
for n in range(0, int(ymax) + 1, 20):
    s.append(f'<text x="{L - 8}" y="{y(n) + 4:.1f}" font-size="13" text-anchor="end">{n}</text>')
for k in range(round((X1_MS - X0_MS) / 0.5) + 1):
    ms = X0_MS + k * 0.5
    s.append(f'<text x="{x(ms):.1f}" y="{T + ph + 20}" font-size="13" text-anchor="middle">{ms:.1f}</text>')
s.append(f'<text x="{L + pw / 2}" y="{H - 18}" font-size="14" text-anchor="middle">time from body entering '
         f'the beam to the break being reported (ms)</text>')
s.append(f'<text x="20" y="{T + ph / 2}" font-size="14" text-anchor="middle" '
         f'transform="rotate(-90 20 {T + ph / 2})">trials per 0.1 ms</text>')
s.append("</svg>\n")

OUT.write_text("\n".join(s), encoding="utf-8")
print(f"min {lo:.2f} ms, mean {mean:.2f} ms, max {hi:.2f} ms -> {OUT}")
