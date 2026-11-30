# Reaction Pods

Two small battery-powered pods that time a soccer player's sprint and run reaction drills: one pod shows the light and keeps the clock, the other sends an infrared beam across the lane.

**Status: ongoing project. Phase 1 of 5: simulation done, hardware not built yet.** Nothing physical exists yet, and no parts are ordered. Every number on this page is simulated or calculated, not measured. Last updated 2026-11-30.

![Progress: phase 1 of 5 done. Simulate is done, Parts is next, then Breadboard, Pod Shells and Field test.](docs/images/progress.svg)

<img src="docs/images/sim-three-drills.gif" width="326" alt="Wokwi simulation of Pod A running the three drills: arrows, colour call, and red then green">

*Screen recording of the Wokwi simulator, not real hardware. The simulator ran at about 65% of real time, so the timing on screen is slower than the real pod will be.*

## Try it (no hardware needed)

The Pod A firmware runs in a free browser simulator. No account or install.

1. Open the simulator project: <https://wokwi.com/projects/479083922616713217>
2. Open [firmware/pod_a/pod_a.ino](firmware/pod_a/pod_a.ino) on this page, press **Copy raw file**, then in the simulator click the **sketch.ino** tab, select everything and paste. (The hosted project holds an earlier copy of the sketch; this step runs the exact version from this repo.)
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

![Drawing of the sprint lane: Pod A and Pod B face each other across the lane with the infrared beam between them](docs/images/sprint-gate-lane.png)

- **Pod A** has the 8×8 light panel, the infrared receiver and the clock.
- **Pod B** only sends the infrared beam. It has no light panel and no clock.
- The player starts when Pod A turns green. The clock stops when the player's body breaks the beam. Both moments are timed by the same board.

![Drawing of the pods on the field with the coach measuring the sprint distance](docs/images/on-the-field.png)

*These are drawings of the plan, not photos.*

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

<img src="docs/images/one-board-vs-two.png" width="420" alt="Drawing comparing one board keeping both times against two boards that would need to be synced">

Each firmware version is run in the Wokwi simulator and checked against the expected serial output. The firmware changes made after commit 3dd7df8 have not been run there yet (see Evidence).

The numbered requirements, the timing error budget, the power budget and which test checks what are in [docs/requirements.md](docs/requirements.md).

### Three problems caught from the datasheets

All three were found on paper, before buying parts. The margins are **calculated**, not measured.

| Problem | Fix | Calculated margin |
|---|---|---|
| The light panel on 5 V wants a data signal of at least 3.5 V. The board only gives 3.3 V. | A 1N4007 diode drops the panel supply to about 4.1 V, which lowers the level it accepts to about 2.9 V. | Signal: 0.4 V above the 2.9 V threshold. Supply: 0.6 V above the panel's 3.5 V minimum. |
| The infrared LED is rated for 100 mA. | Four 10 Ω resistors in series (40 Ω) set the current. | On the 18650 cell (3.5 to 4.2 V): about 49 to 66 mA peak, at least 34 mA under the rating. About 12 to 17 mA average. (86 mA peak would need a 5 V supply.) |
| Pod B draws so little current that a USB power bank would switch itself off. | One 18650 cell with a TP4056 charger board instead. | Not a number. Battery life is on the test list below. |

## Evidence

**Simulated (Wokwi, 2026-11-27).** `pod_a.ino` as of commit 3dd7df8 compiled, booted and passed all 8 serial tests. The firmware has changed since (see [CHANGELOG.md](CHANGELOG.md)), so these 8 tests must be re-run on the current version before this result applies to it. The times are when the simulator control was clicked. They are not human reaction times.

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

**Not compiled yet.** The hardware build of Pod A (`#define SIM 0`) and the Pod B sketch have not been compiled or run. A GitHub Actions check ([.github/workflows/compile.yml](.github/workflows/compile.yml)) is set up to compile all three builds on each push. Until it shows a passing run, treat them as not compiled. The simulator can only run one board per project, so the beam between two pods is untested.

**Logic model (Python).** [tests/test_beam_logic.py](tests/test_beam_logic.py) models the beam-gap rule and the beam check at the start of a cue. It is a copy of the firmware logic, not the firmware. In the model a break is detected 4.4 to 6.0 ms after the body enters the beam (simulated). Run it with `python -m unittest discover -s tests`.

**Not yet measured.** Everything that needs real parts. This table is the test sheet for the real build. The result column stays empty until there is a real result to put in it.

| Test | Pass when | Result |
|---|---|---|
| Beam range | No missed breaks in 20 passes at 2 m, then 3 m, then wider | not tested yet |
| Facility lights | No false breaks in 5 minutes with nobody in the lane | not tested yet |
| Timing against video | 20 runs. Pod time matches the frame count from green to beam at 240 fps, within about ±10 ms after removing the fixed 5 ms | not tested yet |
| Beam height | Try 0.9, 1.0 and 1.2 m. Pick the height where only the torso trips the beam | not tested yet |
| Pod B battery | Lasts a full 2-hour session with charge left | not tested yet |
| Drills on the lid | Arrows and colours readable from 10 m | not tested yet |
| Panel supply voltage | Between 3.6 V and 4.7 V at the panel (design value about 4.1 V). Above 4.7 V the 3.3 V data signal is below the panel's threshold | not tested yet |
| Infrared LED current | 10 to 25 mA average (0.4 to 1.0 V across the 40 Ω chain) | not tested yet |

## Commands

Type these in the Serial Monitor at 115200 baud. Each answer is one JSON line.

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

Today the beam-timed sprint is the `cue ... b` command. Drill 3 shows red then green but does not time the run yet. A sprint mode that does both is on the roadmap.

## Circuit

![Labelled screenshot of the Pod A circuit in the Wokwi simulator](docs/images/wokwi-circuit-labelled.png)

*Simulator circuit. A dial stands in for the hand sensor and a slide switch stands in for the beam receiver.*

**Pod A (lights and clock) on the real build**

| Part | Pin | Note |
|---|---|---|
| Light panel data in | GPIO10 | Through a 330 Ω resistor |
| Light panel power | 5 V pin | Through a 1N4007 diode, with a 470 µF or larger capacitor across the panel |
| Infrared receiver output | GPIO4 | Receiver powered from 3.3 V, never 5 V |
| Touch pad (TTP223) | GPIO5 | Planned. The firmware does not read it yet, and the simulator uses this pin for the motion sensor |

**Pod B (beam sender)**

| Part | Pin | Note |
|---|---|---|
| Transistor (PN2222) base | GPIO3 | Through a 1 kΩ resistor |
| Infrared LED (TSAL6200) | 5 V pin to transistor | In series with four 10 Ω resistors |
| Power | 5 V pin | 18650 cell → TP4056 → slide switch |

<img src="docs/images/breadboard-pod-a.png" width="48%" alt="Drawing of the Pod A breadboard layout"> <img src="docs/images/breadboard-pod-b.png" width="48%" alt="Drawing of the Pod B breadboard layout">

<img src="docs/images/inside-pod-shell.png" width="420" alt="Drawing of the parts packed inside the Pod Shell">

*Drawings of the planned breadboards and case, not photos. The Pod Shell is a 115 × 90 × 55 mm ABS box with a clear lid.*

## Build it (planned)

These steps are written but not carried out yet. The full guides are in [docs/](docs/):

- [Build guide (PDF)](docs/reaction-pods-v1-build-guide.pdf): parts list, wiring and bench tests
- [Build notes (PDF)](docs/reaction-pods-build-notes.pdf): the reasoning and the calculations

Parts cost is an estimate: about $244 to $366 CAD with tax for both pods.

1. Install **Arduino IDE 2**. In **Boards Manager** install **esp32 by Espressif**.
2. In **Library Manager** install **Adafruit NeoPixel** and **VL53L0X by Pololu**.
3. Pick the board **ESP32C3 Dev Module** and set **USB CDC On Boot** to **Enabled**.
4. Pod A: open `firmware/pod_a/pod_a.ino`, change `#define SIM 1` to `#define SIM 0`, and upload. Lines with `"err":"imu"` and `"err":"tof"` are expected, because those two sensors are not part of the first build.
5. Pod B: open `firmware/pod_b/pod_b.ino` and upload. Never plug USB into Pod B with its power switch on.
6. Bench test: with the pods facing each other, `status` should show `"beam":0` when clear and `"beam":1` when blocked.

## Roadmap

- [x] Phase 1: firmware and circuit in the simulator
- [ ] Phase 2: order parts
- [ ] Phase 3: breadboard both pods and bench-test the beam
- [ ] Phase 4: drill and pack the two Pod Shells
- [ ] Phase 5: field test against 240 fps video

Firmware still to write: touch to start, a sprint mode with distance and speed, and Pod B's beam in the same codebase. A later version adds two more triggers that already work in the simulator: a hand swipe (VL53L0X) and a ball strike (MPU6050).

## Repo layout

```
firmware/pod_a/   Pod A sketch, plus the Wokwi circuit (diagram.json) and library list
firmware/pod_b/   Pod B beam sender sketch
docs/             Requirements and budgets, build guide, build notes and the images on this page
tests/            Python model of the beam logic (standard library only)
.github/          Compile check for both sketches
CHANGELOG.md      What changed and when
```

## Licence

MIT. See [LICENSE](LICENSE).
