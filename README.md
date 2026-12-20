# Reaction Pods

Two small battery-powered pods that time a soccer player's sprint and run reaction drills: one pod shows the light and keeps the clock, the other sends an infrared beam across the lane.

**Status: ongoing project. Phase 1 of 5 (simulation) is done. First hardware test on 2026-12-11: the light panel runs the colour and arrow drills on a spare dev board. The two pods are not built yet.** That desk test is the only real-hardware result. Every timing number on this page is simulated or calculated, not measured. Last updated 2026-12-14.

**Result so far**

- **Design:** 2 pods, one clock. Start (green light) and stop (beam break) are both timed by Pod A, so the pods never need clock sync. Worst-case timing error is about 8.1 ms against a ±10 ms target when checked with 240 fps video (computed, [error budget](docs/requirements.md#timing-error-budget-r2)).
- **Caught on paper, before buying parts:** a 3.3 V data signal below the light panel's 3.5 V input threshold, the infrared LED's 100 mA rating, and a power bank that would switch itself off at Pod B's low current draw. Fixes and margins below (computed).
- **Checked so far:** 8 serial tests and 3 drills passed in the Wokwi simulator, on an earlier version of the sketch (commit 3dd7df8). GitHub Actions compiles all three firmware builds and runs a Python model of the beam logic.
- **First hardware (2026-12-11):** one 8×8 WS2812B panel ran the colour drill and the arrow drill on an ESP32-WROOM-32 dev board from USB power (seen by eye, serial logs saved). It tests the lights only: no beam, no sensors, no timing, and not the ESP32-C3 the pods will use. Details under [Evidence](#evidence).

Start with: [Requirements and budgets](docs/requirements.md) · [Pod A firmware](firmware/pod_a/pod_a.ino) · [Beam logic model](tests/test_beam_logic.py) · [Test sheet for the real build](docs/requirements.md#test-sheet) · [Wiring and build](docs/hardware.md)

```mermaid
flowchart LR
  subgraph PB["Pod B: beam sender"]
    B1["ESP32-C3<br/>38 kHz bursts, 600 µs on / 600 µs off"] --> B2["GPIO3 → 1 kΩ → PN2222"] --> B3["TSAL6200 IR LED<br/>4 × 10 Ω in series"]
  end
  subgraph PA["Pod A: lights and clock"]
    A4["8×8 WS2812B panel on GPIO10<br/>green = start"] -- "start time" --> A3["millis() clock<br/>on the same board"]
    A1["TSOP38238 receiver on GPIO4"] --> A2["Gap rule: no burst<br/>for more than 5 ms = break"] -- "stop time" --> A3
    A3 --> A5["USB serial, 115200 baud<br/>one JSON line per event"]
  end
  B3 -. "IR beam across the lane: the only link between the pods, no clock sync" .-> A1
```

<img src="docs/images/sim-three-drills.gif" width="326" alt="Wokwi simulation of the Pod A firmware cycling through the arrow, colour and red-then-green drills on the 8×8 light panel">

*Screen recording of the Wokwi simulator, not real hardware. The simulator ran at about 65% of real time, so the timing on screen is slower than the real pod will be.*

<img src="docs/images/desk-test-panel-green.jpg" width="326" alt="Photo of the desk test: an ESP32-WROOM-32 dev board on a breadboard, wired to an 8×8 LED panel that is lit green">

*Real hardware, 2026-12-11: the 8×8 panel showing green in the colour drill, driven by an ESP32-WROOM-32 dev board. A frame from my phone video of the desk test.*

## Try it (no hardware needed)

The Pod A firmware runs in a free browser simulator. No account or install.

1. Open the simulator project: <https://wokwi.com/projects/479083922616713217>
2. Open [firmware/pod_a/pod_a.ino](firmware/pod_a/pod_a.ino) on this page, press **Copy raw file**, then in the simulator click the **sketch.ino** tab, select everything and paste. (The hosted project holds an earlier copy of the sketch; this step runs the exact version from this repo. To try the earlier version, skip this step.)
3. Press the green **Play** button. Wait for `{"ok":"boot","fw":"pod-v0"}` in the black box at the bottom.
4. Click in the input line under that box, type `1` and press **Enter**. The light panel shows arrows. Type `2` for colours, `3` for the sprint start, `p` to pause.
5. For a timed run, type `cue up 0 255 0 b 30000` and press **Enter**. Then click the small **slide switch** at the bottom right (it stands in for the beam). The pod prints the time from green light to beam break.

Example from the simulator on 2026-11-27. The 703 ms is only when the switch was clicked. It is not a player's time.

```
{"ok":"cue","glyph":"up"}
{"event":"beam","glyph":"up","rt_ms":703}
```

## The problem

I coach soccer, and I want sprint times and reaction drills at practice without a hand stopwatch. A stopwatch adds the coach's own reaction time to every run, at the start and again at the finish. Commercial timing gates fix that but are expensive, so I am designing a low-cost pair of pods that also runs reaction drills.

## How it works

![Top view of the sprint lane: Pod A and Pod B face each other across the lane at the finish, 10 m from the start line, with the infrared beam between them](docs/images/sprint-gate-lane.png)

*Top view, a drawing of the plan, not a photo. The pods face each other across the lane at the finish. The coach measures the 10 m from the start line to the beam once.*

- **Pod A** has the 8×8 light panel, the infrared receiver and the clock.
- **Pod B** only sends the infrared beam. It has no light panel and no clock.
- The player starts when Pod A turns green. The clock stops when the player's body breaks the beam. Both moments are timed by the same board.

### Three problems caught from the datasheets

All three were found on paper, before buying parts. The margins are **calculated**, not measured.

| Problem | Fix | Calculated margin |
|---|---|---|
| The light panel on 5 V wants a data signal of at least 3.5 V. The board only gives 3.3 V. | A 1N4007 diode drops the panel supply to about 4.1 V, which lowers the level it accepts to about 2.9 V. | Signal: 0.4 V above the 2.9 V threshold. Supply: 0.6 V above the panel's 3.5 V minimum. |
| The infrared LED is rated for 100 mA. | Four 10 Ω resistors in series (40 Ω) set the current. | On the 18650 cell (3.5 to 4.2 V): about 49 to 66 mA peak, at least 34 mA under the rating. About 12 to 17 mA average. (86 mA peak would need a 5 V supply.) [Working](docs/requirements.md#pod-b-r7-r9). |
| Pod B draws so little current that a USB power bank would switch itself off. | One 18650 cell with a TP4056 charger board instead. | Not a number. Battery life is on the [test sheet](docs/requirements.md#test-sheet). |

## Design

| Decision | Why |
|---|---|
| 2 pods instead of 4 | The green light is the start and the beam break is the stop. Both happen on Pod A's clock, so the two boards never have to agree on the time. The first plan had 4 pods and needed clock sync between them. |
| Beam sent in 600 µs bursts | The receiver (TSOP38238) is made for remote-control signals and tunes out a steady 38 kHz beam. Short bursts keep it listening. |
| A break is a gap longer than 5 ms | The receiver output flickers with the bursts, so one missed burst must not count. This adds a fixed delay of about 5 ms to every run, which can be subtracted. |
| Drills run on timers, with no `delay()` | The pod keeps reading commands while a drill runs, so drills can be switched or paused at any moment. |
| One JSON line per event | Easy to read on screen and easy to log later. |
| One sketch for simulator and hardware | `#define SIM 1` swaps the real sensors for simulator stand-ins. The logic being tested is the same code that will run on the board. |
| Pins and tuning values in one block | Everything to adjust on the real build sits at the top of each sketch. |

<img src="docs/images/one-board-vs-two.png" width="640" alt="Diagram: in Wokwi one ESP32 holds the parts of both pods; in the real build Pod A and Pod B each have their own ESP32 and the only link between them is light">

*Wokwi runs one microcontroller per project, so the simulator puts both pods' parts on one ESP32. The real build splits them across two boards. The beam between the two boards is untested.*

The numbered requirements, the timing error budget, the power budget and which test checks what are in [docs/requirements.md](docs/requirements.md).

## Evidence

**Simulated (Wokwi, 2026-11-27).** `pod_a.ino` as of commit 3dd7df8 compiled, booted and passed all 8 serial tests. The firmware has changed since (see [CHANGELOG.md](CHANGELOG.md)), so these 8 tests must be re-run on the current version before this result applies to it. The times are when the simulator control was clicked. They are not human reaction times.

<details>
<summary>The 8 simulator tests and what the pod answered</summary>

| # | Command | Then | Pod answered |
|---|---|---|---|
| 1 | `test` | | `{"ok":"test"}` |
| 2 | `cue left 255 0 0 t 30000` | turn the dial (hand sensor stand-in) all the way down | `{"event":"tof","glyph":"left","rt_ms":0}` |
| 3 | `cue 7 0 0 255 i 30000` | click the MPU6050, drag acceleration **X** to 2 g | `{"event":"impact","glyph":"7","rt_ms":625}` |
| 4 | `cue up 0 255 0 b 30000` | click the slide switch | `{"event":"beam","glyph":"up","rt_ms":703}` |
| 5 | `cue up 0 255 0 tib 2000` | do nothing | `{"event":"timeout","glyph":"up","rt_ms":2000}` |
| 6 | `show 123 0 0 0` | | `{"err":"glyph"}` |
| 7 | `ir on` | | `{"ok":"ir","ir":1}` and the red LED lights |
| 8 | `status` | | `{"tof_mm":2000,"g":1.00,"beam":0,"batt_mv":4000,"ir":0}` |

In test 2 the dial was already down when the simulator read the command, so the time shows 0. The three drills were also run: `1` printed `{"event":"arrow","dir":"left"}`, `2` printed `{"event":"color","color":"red"}`, and `3` printed `{"event":"set"}` then `{"event":"go","delay_ms":3622}`.

</details>

**Run on real hardware (desk test, 2026-12-11).** One 8×8 WS2812B panel on an ESP32-WROOM-32 dev board, powered from USB. Three wires: VIN to the panel's 5 V, GND to GND, and GPIO13 straight to the panel's data input. Brightness 40 of 255.

- [firmware/wroom_colour_test](firmware/wroom_colour_test/wroom_colour_test.ino): red, green, yellow and blue, 3 s on and 1 s off, the same colours and timing as drill 2 in `pod_a.ino`. I watched the panel, and the [serial log](firmware/wroom_colour_test/wiring/serial_log.txt) shows the colour events.
- [firmware/wroom_arrow_test](firmware/wroom_arrow_test/wroom_arrow_test.ino): up, right, down and left arrows, 3 s each. The arrows drew correctly with the rows mapped in a snake pattern (`"serpentine":1` in the [serial log](firmware/wroom_arrow_test/serial_log.txt)), so `SERPENTINE` in `pod_a.ino` has to be set to true for this panel.

What this does not show: these are two short test sketches, not `pod_a.ino`, which is written for the ESP32-C3 pins. No beam, no sensor and no timing was tested. The 3.3 V data line worked without a level shifter on this one panel at this brightness; that is one observation, not a margin check. The sketches were compiled and uploaded with arduino-cli on my PC and are not part of the GitHub Actions check. The wiring pictures I worked from are in [firmware/wroom_colour_test/wiring](firmware/wroom_colour_test/wiring).

**Six drill programs on the BOOT button (run on the board 2026-12-20).** [firmware/wroom_button_modes](firmware/wroom_button_modes/wroom_button_modes.ino) runs on the same wiring. Each press of the dev board's BOOT button (GPIO0) moves to the next program, and the panel shows the program number in magenta for 1 s. Every cue is random and never the same as the one before it.

| Program | Cues | Change every |
|---|---|---|
| 1, 2 | Red, green, yellow, blue, orange | 3 s, 1.5 s |
| 3, 4 | Up, right, down, left arrows | 3 s, 1.5 s |
| 5, 6 | The five colours and the numbers 1 to 3, mixed (the player checks their shoulder and calls out what they see) | 3 s, 1.5 s |

The EN button resets the board, which starts again at program 1. On the board, program 1 logged green, yellow, red, yellow over 12 s (one change every 3 s, no repeats), and I checked by hand that BOOT steps through the programs. Orange (`0xFF4000`) was not checked by eye.

**Compiled, not run on a board.** GitHub Actions ([.github/workflows/compile.yml](.github/workflows/compile.yml)) compiles Pod A (simulator build `SIM=1` and hardware build `SIM=0`) and Pod B, and runs the Python tests, on every push. The runs of 2026-11-30 passed ([Actions](https://github.com/AndresDelascio/reaction-pods/actions)), with ESP32 Arduino core 4.0.0. Compiling does not prove the code works: the hardware build and Pod B have never run on a board, and the simulator can only run one board per project, so the beam between two pods is untested.

**Logic model (Python).** [tests/test_beam_logic.py](tests/test_beam_logic.py) models the beam-gap rule and the beam check at the start of a cue. It is a copy of the firmware logic, not the firmware. A second test checks in CI that the model's `BEAM_GAP_MS` and `BURST_US` match the sketches; the logic itself is still copied by hand. In the model a break is detected 4.4 to 6.0 ms after the body enters the beam (simulated). Run it with `python -m unittest discover -s tests`.

![Histogram of the beam-break detection delay from the Python model: all 500 trials fall between 4.47 and 6.00 ms (simulated)](docs/images/beam-gap-delay.svg)

**Not yet measured.** Everything else that needs real parts. The [test sheet for the real build](docs/requirements.md#test-sheet) lists 8 tests with pass criteria. None has been run.

## Commands

Type these in the Serial Monitor at 115200 baud. Each answer is one JSON line.

<details>
<summary>All serial commands</summary>

| Command | What it does |
|---|---|
| `1` | Arrow drill: a new random arrow every 3 s, never the same one twice in a row |
| `2` | Colour drill: red, green, yellow, blue, each for 3 s with a 1 s blank between |
| `3` | Sprint start: red ("set"), a random 2 to 4 s wait, then green ("go") |
| `p` | Pause the drill |
| `cue <glyph> r g b <t,i,b> <timeout_ms>` | Show a glyph, then time the first trigger: `t` hand sensor, `i` impact, `b` beam. With `b`, the pod answers `{"err":"beam"}` and does not start if it sees no beam (added after the simulator run, not run yet) |
| `show <glyph> r g b` | Show a glyph. Glyphs are `up`, `down`, `left`, `right` or a number from 0 to 99 |
| `ir on`, `ir off` | Simulator only: turn the stand-in LED on or off |
| `status` | Print the sensor readings |
| `test` | Run the light panel test |
| `clear` | Turn the panel off |

</details>

Today the beam-timed sprint is the `cue ... b` command. Drill 3 shows red then green but does not time the run yet. A sprint mode that does both is on the roadmap.

## Circuit

![Labelled screenshot of the Pod A circuit in the Wokwi simulator: a dial stands in for the hand sensor and a slide switch for the beam receiver](docs/images/wokwi-circuit-labelled.png)

*Simulator circuit. A dial stands in for the hand sensor and a slide switch stands in for the beam receiver.*

The real-build wiring tables for both pods, the planned breadboard and case drawings, and the build steps are in [docs/hardware.md](docs/hardware.md).

## Roadmap

![Progress: phase 1 of 5 done. Simulate is done, Parts is next, then Breadboard, Pod Shells and Field test.](docs/images/progress.svg)

The desk test of the light panel (2026-12-11) used a spare dev board and sits outside the five phases. Next is Phase 2, the parts for the two pods. Phase 5 checks the pod times against 240 fps video.

Firmware still to write: touch to start, a sprint mode with distance and speed, and Pod B's beam in the same codebase. A later version adds two more triggers that already work in the simulator: a hand swipe (VL53L0X) and a ball strike (MPU6050).

## Repo layout

```
firmware/pod_a/   Pod A sketch, plus the Wokwi circuit (diagram.json) and library list
firmware/pod_b/   Pod B beam sender sketch
firmware/wroom_colour_test/, firmware/wroom_arrow_test/   Desk-test sketches for the light panel on an ESP32-WROOM-32, with serial logs and wiring pictures
firmware/wroom_button_modes/   Six random drill programs on the same panel, switched with the BOOT button
docs/             Requirements and budgets, wiring and build steps, build guide and build notes (PDFs, 2026-11-27), images
tests/            Python model of the beam logic, firmware constant check, and the plot script (standard library only)
.github/          Compile check for both sketches
CHANGELOG.md      What changed and when
```

## Licence

MIT. See [LICENSE](LICENSE).
