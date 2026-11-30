# Requirements, error budget and power budget

This page lists what the pods must do, how much timing error I expect, how much current they draw, and which test checks each requirement. Nothing is built yet, so no number here is measured.

Labels: **measured** (read on real parts, none yet), **simulated** (Wokwi or the Python model), **computed** (worked out from other numbers, shown below), **datasheet** (from a part's datasheet), **assumed** (my estimate, to be checked).

## Requirements

| # | Requirement |
|---|---|
| R1 | Pod A times the run from green light to beam break on its own clock. Pod B only sends the beam. |
| R2 | A pod time is within ±10 ms of the video time, after removing the fixed beam-gap delay. |
| R3 | One missed burst from Pod B does not count as a break. A break is a gap longer than `BEAM_GAP_MS` (5 ms). |
| R4 | A beam cue does not start if Pod A sees no beam. The pod answers `{"err":"beam"}` instead. |
| R5 | No missed breaks in 20 passes at 2 m, then 3 m, then wider. |
| R6 | No false breaks in 5 minutes under the facility lights with nobody in the lane. |
| R7 | Pod B lasts a full 2-hour session on one charge, with charge left. |
| R8 | The light panel supply is between 3.6 V and 4.7 V, so the 3.3 V data signal is read correctly. |
| R9 | The infrared LED stays under its 100 mA peak rating (datasheet). |
| R10 | Arrows and colours are readable from 10 m. |
| R11 | Every command gets exactly one JSON line back, and the drills can be switched or paused at any time. |

## Timing error budget (R2)

| Term | Size | Label | Where it comes from |
|---|---|---|---|
| `millis()` steps | ±1 ms | computed | Start and stop are both read in whole milliseconds. |
| Beam-gap detection delay | 4.4 to 6.0 ms, mean 5.3 ms | simulated | Python model of the gap rule against 600 µs bursts ([tests/test_beam_logic.py](../tests/test_beam_logic.py)). After removing the 5.3 ms mean, about ±0.9 ms is left. |
| Light panel update | 0 to about 2 ms | computed | 64 LEDs × 24 bits × 1.25 µs = 1.9 ms to send one frame at 800 kHz (datasheet). The firmware reads the start time after the frame is sent, so most of this should not show up. I keep it as an upper bound until I check it. |
| Video reference, 240 fps | ±2.1 ms per frame read | computed | 1 / 240 s = 4.2 ms per frame. Each run needs two reads (green, break). |
| Video reference, 120 fps | ±4.2 ms per frame read | computed | 1 / 120 s = 8.3 ms per frame. |

Worst case, terms added straight (computed):

- Pod side: 1 + 0.9 + 2 = 3.9 ms.
- With 240 fps video: 3.9 + 2 × 2.1 = 8.1 ms. Inside ±10 ms.
- With 120 fps video: 3.9 + 2 × 4.2 = 12.3 ms. Outside ±10 ms, so a 120 fps phone video cannot confirm R2 run by run. It can still compare the average over 20 runs.

What 5 ms means on the field (computed): at 8 m/s (assumed, a fast sprint) the player covers 8 × 0.005 = 0.04 m, so about 4 cm. 1 ms is about 0.8 cm.

Not in the budget yet: the loop rate of Pod A (not measured) and the receiver's own response time. The model assumes the loop checks the beam every 20 µs (assumed).

## Power budget

### Pod B (R7, R9)

Pod B runs straight from the 18650 cell (TP4056 board → slide switch → 5 V pin), so the LED chain sees 3.5 to 4.2 V, not 5 V.

Infrared LED current, peak (computed):

- I = (V_battery − V_LED − V_transistor) / 40 Ω.
- The 86 mA design figure at 5 V gives V_LED + V_transistor = 5 − 0.086 × 40 = 1.56 V.
- Full cell, 4.2 V: (4.2 − 1.56) / 40 = 66 mA.
- Cell at 3.5 V (recharge point): (3.5 − 1.56) / 40 = 49 mA.
- 49 to 66 mA is 34 to 51 mA under the 100 mA rating (datasheet).

Average: the LED is on half of each 38 kHz cycle and only during bursts (another half), so the average is a quarter of the peak: 12 to 17 mA (computed).

| Load | Current | Label |
|---|---|---|
| Infrared LED, average | 12 to 17 mA | computed |
| ESP32-C3, CPU running, radio off | 25 mA | assumed |
| Board LEDs (power and blink) | 3 mA | assumed |
| **Total** | **40 to 45 mA** | computed |

Battery life (computed): a 2800 mAh cell (datasheet rating) with about 80 % usable down to 3.5 V (assumed) gives 2240 mAh. 2240 / 45 = 50 h, 2240 / 40 = 56 h. So about 50 h, or about 25 two-hour sessions.

### Pod A

Pod A runs from a 5 V USB power bank (5000 mAh).

| Load | Current | Label |
|---|---|---|
| ESP32-C3, CPU running, radio off | 25 mA | assumed |
| Infrared receiver (TSOP38238) | under 1 mA | datasheet |
| 64 panel LEDs, all off | 32 to 64 mA (0.5 to 1 mA each) | assumed |
| **Total, panel dark** | **about 60 to 90 mA** | computed |

Each lit colour channel adds about 20 mA × 40 / 255 = 3.1 mA at `BRIGHTNESS` 40 (20 mA full is assumed, typical for WS2812B). So (computed):

- One-colour arrow, 28 LEDs: about +90 mA.
- Cyan arrow in drill 1 (two channels): about +180 mA.
- Whole panel one colour in drill 2: about +200 mA.
- Whole panel white, worst case: about +600 mA. This matches the 0.6 A note next to `BRIGHTNESS` in the firmware.

## Trace table

| Req | Test | Evidence today |
|---|---|---|
| R1 | Wokwi test 4 (`cue ... b`, slide switch); "Timing against video" on the test sheet | Simulated: passed on commit 3dd7df8. Not yet tested on hardware. |
| R2 | "Timing against video" (20 runs at 240 fps) | Budget above (computed). Not yet tested on hardware. |
| R3 | Host test `test_one_missed_burst_is_not_a_break`, `test_break_detected_4_to_6_ms_after_body_enters`; "Facility lights" | Host model passes. It models the firmware logic, it is not the firmware. Not yet tested on hardware. |
| R4 | Host test `test_no_beam_at_start_is_refused`; Wokwi: `cue up 0 255 0 b 30000` with the switch set to "blocked" should answer `{"err":"beam"}` | Host model passes. The firmware change has not been run in Wokwi yet. Not yet tested on hardware. |
| R5 | "Beam range" | Not yet tested on hardware. |
| R6 | "Facility lights" | Not yet tested on hardware. |
| R7 | "Pod B battery" | Budget above (computed, about 50 h). Not yet tested on hardware. |
| R8 | "Panel supply voltage" | Design value about 4.1 V (computed). Not yet tested on hardware. |
| R9 | "Infrared LED current" | 49 to 66 mA peak (computed). Not yet tested on hardware. |
| R10 | "Drills on the lid" | Not yet tested on hardware. |
| R11 | Wokwi tests 1 to 8 and drills 1 to 3 | Simulated: passed on commit 3dd7df8. Must be re-run after the firmware changes made since. |

## Open checks for the real build

- **Battery reading on Pod A.** The firmware reads the battery on GPIO0 through a 100 k / 100 k divider and sleeps below 3.4 V. Pod A runs from a USB power bank and the wiring table has no divider. If GPIO0 is left unconnected it floats, and a reading that lands between 1.0 V and 3.4 V (after the ×2) puts Pod A into deep sleep 10 s after boot. First check on the bench: run `status` with SIM 0 and look at `batt_mv`.
- **Power bank auto-off.** Many power banks switch off below a minimum current. Pod A draws about 60 to 90 mA with the panel dark (computed), which may be close to that limit. Check with the panel blank for 5 minutes.
- **Blocking waits.** The drills use timers, but two places still wait with `delay()`: 200 ms after each cue result, and about 4.8 s during `test` (7 × 600 ms + 600 ms). Commands typed during these waits are held until the wait ends. This does not change a measured time.
