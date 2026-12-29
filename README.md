# Reaction Pods

A design for two small battery-powered pods that time a soccer player's sprint and run reaction drills: one pod shows the light and keeps the clock, the other sends an infrared beam across the lane. The two pods are not built yet. What works today is the light half: one panel on a stand that runs six random drill programs, which I have used in ball drills. A personal project by Andres Delascio, Mechanical Engineering Graduate.

<p align="center">
  <img src="docs/images/facility-arrow-drill.webp" width="640" alt="Clip of a player passing, looking back at a lit panel on a stand, receiving the ball and moving it left; an inset at the top right shows the arrow on the panel">
</p>

*The light panel in an arrow drill at an indoor training facility, 2026-12-28, real speed. I pass, check my shoulder, receive and take a touch. The inset enlarges the panel. Lights only: no beam, no sensor and no player timing.*

**[Project portfolio (PDF, 6 pages)](docs/reaction-pods-portfolio.pdf)**: how it works, the wiring, the code, the six programs and what comes next, with pictures.

**Where it stands (last updated 2026-12-29).** Ongoing project, phase 1 of 5 (simulation) done, plus desk tests and first drills with the light panel.

| Basis | Result |
|---|---|
| **Run on real hardware** | One 8×8 WS2812B panel ran the colour drill correctly on an ESP32-WROOM-32 dev board (2026-12-11, seen by eye, serial logs saved). The first arrows were mirrored; video from 2026-12-28 shows all four the right way round after the fix. Six random drill programs, switched with the board's BOOT button, have run since 2026-12-20 and were used in ball drills on 2026-12-28. |
| **Measured from video** | The panel holds its cue timing: 3.000 s average over 42 cues set to 3 s. This is the timing of the lights, not of a player. [How](#cue-timing-measured-from-video). |
| **Simulated** | Pod A firmware passed 8 serial tests and 3 drills in the Wokwi simulator, re-run on the current version (tests 2026-12-24, drills 2026-12-27). A Python model of the beam logic detects a break 4.5 to 6.0 ms after the body enters the beam. |
| **Computed** | Worst-case timing error about 8.1 ms against a ±10 ms target when checked with 240 fps video. Three part-rating problems caught from the datasheets before buying parts. |
| **Compiled** | GitHub Actions compiles Pod A (simulator and hardware builds), Pod B and the desk-test sketches, and runs the Python tests, on every push. |
| **Not built, not measured** | The two pods, the infrared beam and every sprint timing number. No reaction time or sprint time on this page is measured. |

**The one design decision:** the green light is the start and the beam break is the stop. Both are timed by Pod A's own clock, so the two pods never need to agree on the time.

Start with: [Button drills, the sketch that runs on the real panel](firmware/wroom_button_modes/wroom_button_modes.ino) ([how to run it](#run-it-yourself)) · [Requirements and budgets](docs/requirements.md) · [Pod A firmware](firmware/pod_a/pod_a.ino) · [Beam logic model](tests/test_beam_logic.py) · [Test sheet for the real build](docs/requirements.md#test-sheet) · [Wiring and build](docs/hardware.md)

## The trainer in use

The first working piece is a single-panel trainer: one light panel on a stand, six random drill programs, one button. It sets the rhythm of a drill. It does not sense the player or the ball.

### From a phone to the panel

| Old setup, 2026-11-16 | First panel, 2026-12-11 | New setup, 2026-12-28 |
|:---:|:---:|:---:|
| <img src="docs/images/old-setup-phone.jpg" width="250" alt="A phone on a hand-held tripod over turf, showing a black number 3 on a red screen"> | <img src="docs/images/desk-test-panel-green.jpg" width="250" alt="The 8×8 LED panel lit green on a desk, wired to an ESP32 on a breadboard"> | <img src="docs/images/facility-stand.jpg" width="250" alt="The LED panel and ESP32 clamped to the top of a tall black stand on indoor turf, showing a blue arrow"> |
| A phone on a tripod showing a colour and a number | Panel and ESP32 on a breadboard | The same panel and board on a stand |

### One repetition

<img src="docs/images/facility-one-rep.jpg" width="720" alt="Four frames of one repetition: passing the ball, looking back over the shoulder, receiving the ball, and taking it away with the next touch, with the lit panel on a stand behind">

*Four frames from my drill video, 2026-12-28. The ball goes to a wall that is off camera. While it is away I check my shoulder, then I receive it and take the next touch.*

### Colour drill with cones

<img src="docs/images/facility-colour-drill.webp" width="640" alt="Clip of ball work beside blue, red and yellow cones while the panel changes colour; an inset at the top left shows the panel enlarged">

*Six seconds at real speed, 2026-12-28, with the panel enlarged at the top left. The idea is to take the ball to the cone that matches the light. This was an early practice run and I did not do that on every repetition.*

### The complete setup

| The whole stand, then up close | BOOT changes the program |
|:---:|:---:|
| <img src="docs/images/facility-setup-tour.webp" width="270" alt="Clip that starts on the whole stand, moves in to the panel and steps through all six programs with the button"> | <img src="docs/images/facility-boot-press.webp" width="420" alt="Close-up clip: a thumb presses the ESP32's BOOT button, the panel changes from a blue arrow to a magenta 5, then to a white number 3 and to orange"> |
| All six programs in 18 seconds, 2026-12-22 | Program 4 (arrows) to program 5 (colours and numbers), 2026-12-28 |

### The six programs

<img src="docs/images/six-programs.webp" width="800" alt="Six pairs of photos, one pair per program: the program number in magenta on the left and one of its cues on the right. 1 colours slow, 2 colours fast, 3 arrows slow, 4 arrows fast, 5 colours and numbers slow, 6 colours and numbers fast">

*Each press shows the program number in magenta for one second, then the drill starts. What each program does is in the [table below](#six-programs).*

All of these clips were filmed with the first colour set, which also had green and orange and drew the arrows in cyan. The code now uses red, blue, yellow and white, with white arrows, because green and orange were hard to tell apart from yellow at the facility.

## The problem

I coach soccer, and I want sprint times and reaction drills at practice without a hand stopwatch. A stopwatch adds the coach's own reaction time to every run, at the start and again at the finish. Commercial timing gates fix that but are expensive, so I am designing a low-cost pair of pods that also runs reaction drills.

## How it works

<p align="center">
  <img src="docs/images/sprint-gate-design-animation.gif" width="420" alt="Animation of the planned sprint gate: Pod A at the finish turns red, then green; a runner crosses 10 m and breaks the infrared beam from Pod B, which stops the clock">
</p>

*Animation of the planned design, not real and not measured. The 1.91 s on the clock is an example run, not a result.*

- **Pod A** has the 8×8 light panel, the infrared receiver and the clock.
- **Pod B** only sends the infrared beam. It has no light panel and no clock.
- The player starts when Pod A turns green. The clock stops when the player's body breaks the beam.

The system diagram, wiring tables and planned build are in [docs/hardware.md](docs/hardware.md).

## Design

| Decision | Why |
|---|---|
| 2 pods instead of 4 | The first plan had 4 pods and needed clock sync between them. With start and stop both on Pod A's clock, 2 pods need none. |
| Beam sent in 600 µs bursts | The receiver (TSOP38238) is made for remote-control signals and tunes out a steady 38 kHz beam. Short bursts keep it listening. |
| A break is a gap longer than 5 ms | The receiver output flickers with the bursts, so one missed burst must not count. This adds a fixed delay of about 5 ms to every run, which can be subtracted. |
| Drills run on timers, with no `delay()` | The pod keeps reading commands while a drill runs, so drills can be switched or paused at any moment. |
| One JSON line per event | Easy to read on screen and easy to log later. |
| One sketch for simulator and hardware | `#define SIM 1` swaps the real sensors for simulator stand-ins. The logic being tested is the same code that will run on the board. |
| Pins and tuning values in one block | Everything to adjust on the real build sits at the top of each sketch. |

<img src="docs/images/one-board-vs-two.png" width="640" alt="Diagram: in Wokwi one ESP32 holds the parts of both pods; in the real build Pod A and Pod B each have their own ESP32 and the only link between them is light">

*Wokwi runs one microcontroller per project, so the simulator puts both pods' parts on one ESP32. The real build splits them across two boards. The beam between the two boards is untested.*

### Timing error budget

![Bar chart of the worst-case timing error, computed: pod side 3.9 ms; with 240 fps video 8.1 ms, inside the 10 ms target; with 120 fps video 12.3 ms, outside it](docs/images/error-budget.svg)

The check for the real build is 20 runs timed against video. At 240 fps the worst case is about 8.1 ms, inside the ±10 ms target. At 120 fps it is 12.3 ms, so a 120 fps phone video cannot confirm a single run; that is why the test sheet asks for 240 fps. All computed, from the [error budget](docs/requirements.md#timing-error-budget-r2).

### Three problems caught from the datasheets

All three were found on paper, before buying parts. The margins are **calculated**, not measured.

| Problem | Fix | Calculated margin |
|---|---|---|
| The light panel on 5 V wants a data signal of at least 3.5 V. The board only gives 3.3 V. | A 1N4007 diode drops the panel supply to about 4.1 V, which lowers the level it accepts to about 2.9 V. | Signal: 0.4 V above the 2.9 V threshold. Supply: 0.6 V above the panel's 3.5 V minimum. |
| The infrared LED is rated for 100 mA. | Four 10 Ω resistors in series (40 Ω) set the current. | On the 18650 cell (3.5 to 4.2 V): about 49 to 66 mA peak, at least 34 mA under the rating. About 12 to 17 mA average. [Working](docs/requirements.md#pod-b-r7-r9). |
| Pod B draws so little current that a USB power bank would switch itself off. | One 18650 cell with a TP4056 charger board instead. | Not a number. Battery life is on the [test sheet](docs/requirements.md#test-sheet). |

My first infrared LED figure, 86 mA peak, assumed a 5 V supply. Pod B runs from the 18650 cell, so I corrected it to 49 to 66 mA on 2026-11-30 ([CHANGELOG](CHANGELOG.md)).

## Evidence

### Run on real hardware (desk tests, 2026-12-11 and 2026-12-20)

<img src="docs/images/desk-test-colour-drill.jpg" width="420" alt="Four frames from one phone video of the real 8×8 panel, in a 2×2 grid: red, green, yellow and blue">

*Real hardware: four moments of one take of the colour drill, at real speed, from my phone video. Yellow reads pale on camera.*

One 8×8 WS2812B panel on an ESP32-WROOM-32 dev board, powered from USB. Three wires: VIN to the panel's 5 V, GND to GND, and GPIO13 straight to the panel's data input. Brightness 40 of 255. [Photo and wiring](docs/hardware.md#desk-test-of-the-light-panel-built-2026-12-11).

- [firmware/wroom_colour_test](firmware/wroom_colour_test/wroom_colour_test.ino): red, green, yellow and blue, 3 s on and 1 s off, the same colours and timing as drill 2 in `pod_a.ino`. I watched the panel, and the [serial log](firmware/wroom_colour_test/wiring/serial_log.txt) is a short part of the run (yellow, blue, red).
- [firmware/wroom_arrow_test](firmware/wroom_arrow_test/wroom_arrow_test.ino): up, right, down and left arrows, 3 s each, and the [serial log](firmware/wroom_arrow_test/serial_log.txt) shows the arrow events. The arrows were drawn mirrored (below).

<img src="docs/images/desk-test-arrow-drill.webp" width="360" alt="Real hardware at real speed: the 8×8 panel on the breadboard showing three cyan arrows one after another">

*Real hardware, real speed: the arrow drill on the panel on 2026-12-11, before the mapping change, from my phone video. These arrows are mirrored.*

**Bug found on video: the arrows draw mirrored.** The sketch stepped through up, right, down, left. On the filmed panel they pointed left, down, right, up. The order turns the wrong way round, so this is a mirror across the diagonal, not a rotation, and turning the panel cannot fix it. It fits a panel whose LEDs snake column by column, while the sketch mapped them row by row. Both sketches that draw arrows on this panel now use a column mapping. **Checked on video, 2026-12-28:** with `wroom_button_modes`, all four arrows and the digits 1 to 6 are the right way round, compared with the shapes in the sketch. They were not compared with a serial log, and `wroom_arrow_test` itself was not run again. `pod_a.ino` still maps rows, so its arrows would be wrong on this panel, and setting `SERPENTINE` to true would not be enough.

#### Six programs

Run on the board since 2026-12-20. [firmware/wroom_button_modes](firmware/wroom_button_modes/wroom_button_modes.ino) runs on the same wiring. Each press of BOOT moves to the next program. Every cue is random and never the same as the one before it. [Steps to run it](#run-it-yourself).

| Program | Cues | Change every |
|---|---|---|
| 1, 2 | Red, blue, yellow, white | 3 s, 1.5 s |
| 3, 4 | Up, right, down, left arrows (white) | 3 s, 1.5 s |
| 5, 6 | The four colours and the numbers 1 to 3 (white), mixed (the player checks their shoulder and calls out what they see) | 3 s, 1.5 s |

The first version also used green and orange. They were hard to tell apart from yellow at the training facility, so the set is now red, blue, yellow and white. On 2026-12-29 program 1 ran on the board with the new colours: 15 cues in 45 s, only those four colours, no repeats ([serial log](firmware/wroom_button_modes/serial_log.txt)).

I checked by hand on the first version that BOOT steps through the programs. Not checked: programs 2 to 6 with the new colours.

#### Cue timing, measured from video

I found the frames where the panel changes in three facility clips, filmed with the first colour set. The timing code has not changed since.

| What | Set in the sketch | Measured | Sample |
|---|---|---|---|
| Slow cue interval | 3000 ms | 3.000 s average | 42 intervals, two clips at 30 frames/s |
| Fast cue interval | 1500 ms | 1.49 s average | 2 intervals, one clip at 60 frames/s |
| Program number on screen | 1000 ms | 1.00 s average | 5 button presses, one clip at 60 frames/s |

One frame is 33 ms at 30 frames/s and 17 ms at 60 frames/s, so a single interval is only that exact. Two fast intervals are a small sample.

What the desk tests do not show: these are three short test sketches, not `pod_a.ino`, which is written for the ESP32-C3 pins. No beam, no sensor and no player timing was tested. The 3.3 V data line worked without a level shifter on this one panel at this brightness; that is one observation, not a margin check.

### Simulated (Wokwi, 2026-11-27 and 2026-12-24)

<img src="docs/images/sim-three-drills.gif" width="326" alt="Wokwi simulation of the Pod A firmware cycling through the arrow, colour and red-then-green drills on the 8×8 light panel">

*Screen recording of the Wokwi simulator, not real hardware. The simulator ran at about 65% of real time, so the timing on screen is slower than the real pod will be.*

`pod_a.ino` passed all 8 serial tests on 2026-11-27 (commit a9dbb04) and again on 2026-12-24 (commit 0915c80, after the cue fixes in [CHANGELOG.md](CHANGELOG.md)). The second run also checked that a beam cue is refused when the beam is already blocked, and that `p`, `test` and `show` stop a running cue: [serial log](firmware/pod_a/wokwi_log_2026-12-24.txt). The times in the table are from the first run. They are when the simulator control was clicked. They are not human reaction times.

<details>
<summary>The 8 simulator tests and what the pod answered</summary>

| # | Command | Then | Pod answered |
|---|---|---|---|
| 1 | `test` | | `{"ok":"test"}` |
| 2 | `cue left 255 0 0 t 30000` | turn the dial (hand sensor stand-in) all the way down | `{"event":"tof","glyph":"left","rt_ms":0}` |
| 3 | `cue 7 0 0 255 i 30000` | click the MPU6050, drag acceleration **X** to 2 g | `{"event":"impact","glyph":"7","rt_ms":625}` |
| 4 | `cue up 0 255 0 b 30000` | click the slide switch | `{"event":"beam","glyph":"up","rt_ms":703}` |
| 5 | `cue up 0 255 0 tib 2000` | first set the dial, the acceleration and the switch back, then do nothing | `{"event":"timeout","glyph":"up","rt_ms":2000}` |
| 6 | `show 123 0 0 0` | | `{"err":"glyph"}` |
| 7 | `status` | | `{"tof_mm":2000,"g":1.00,"beam":0,"batt_mv":4000,"ir":0}` |
| 8 | `ir on` | | `{"ok":"ir","ir":1}` and the red LED lights |

In test 2 the dial was already down when the simulator read the command, so the time shows 0. The three drills were also run: `1` printed `{"event":"arrow","dir":"left"}`, `2` printed `{"event":"color","color":"red"}`, and `3` printed `{"event":"set"}` then `{"event":"go","delay_ms":3622}`.

</details>

### Compiled (GitHub Actions)

GitHub Actions ([.github/workflows/compile.yml](.github/workflows/compile.yml)) compiles Pod A (simulator build `SIM=1` and hardware build `SIM=0`), Pod B and every desk-test sketch, and runs the Python tests, on every push, with ESP32 Arduino core 4.0.0 ([latest runs](https://github.com/AndresDelascio/reaction-pods/actions)). The pod builds first passed on 2026-11-30; the desk-test sketches joined the check on 2026-12-24. Compiling does not prove the code works: the Pod A hardware build and Pod B have never run on a board.

### Logic model (Python, simulated)

[tests/test_beam_logic.py](tests/test_beam_logic.py) models the beam-gap rule and the beam check at the start of a cue. It is a copy of the firmware logic, not the firmware. Two more test files check that the model's `BEAM_GAP_MS` and `BURST_US` match the sketches, and that the arrow shapes and the column mapping are the same in every sketch that uses them. They do not show which way an arrow points on the real panel. In the model a break is detected 4.5 to 6.0 ms after the body enters the beam (simulated). Run it with `python -m unittest discover -s tests`.

![Histogram of the beam-break detection delay from the Python model: all 500 trials fall between 4.47 and 6.00 ms (simulated)](docs/images/beam-gap-delay.svg)

### Not yet measured

Everything else that needs real parts. The [test sheet for the real build](docs/requirements.md#test-sheet) lists 8 tests with pass criteria. None has been run.

## Limits and open assumptions

From [docs/requirements.md](docs/requirements.md#assumptions-that-could-move-the-answer). Each one could move a number on this page.

- **Pod A loop period, not measured.** The model checks the beam every 20 µs (assumed). The real loop also reads serial input and the sensors, so it is slower, and a slower loop adds up to one loop period to the detection delay.
- **Receiver limits, not checked.** The 600 µs burst (about 23 cycles of 38 kHz) has not been checked against the TSOP38238 datasheet limits for burst length and gap. The receiver's response time is not in the budget yet.
- **Pod B burst timing, not measured.** The real gap is slightly longer than 600 µs.
- **The model is a hand copy** of the firmware logic.
- **Panel mapping.** `pod_a.ino` does not have the column mapping that this panel needs yet.

## Roadmap

![Progress: phase 1 of 5 done, plus desk tests of the light panel on 2026-12-11 and 2026-12-20. Simulate is done (serial tests last run 2026-12-24), Parts is next, then Breadboard, Pod Shells and Field test.](docs/images/progress.svg)

The desk tests of the light panel sit outside the five phases. Next is Phase 2, the parts for the two pods.

Firmware still to write: the column mapping in `pod_a.ino`, touch to start, a sprint mode with distance and speed, and Pod B's beam in the same codebase. A later version adds two more triggers that passed in the simulator: a hand swipe (VL53L0X) and a ball strike (MPU6050).

## Run it yourself

### The button drills on a real 8×8 panel

You need an ESP32-WROOM-32 dev board, an 8×8 WS2812B panel, jumper wires, a USB data cable and Arduino IDE 2.

1. With USB unplugged, connect **VIN** to the panel's **5V**, **GND** to **GND**, and **GPIO13** (marked D13) to the panel's data input (**DIN**). [Wiring pictures](firmware/wroom_colour_test/wiring).
2. In Arduino IDE, install **esp32 by Espressif** in **Boards Manager** and **Adafruit NeoPixel** in **Library Manager**.
3. On this page press **Code**, then **Download ZIP**. Unzip it and open `firmware/wroom_button_modes/wroom_button_modes.ino`.
4. Plug in the board without holding **BOOT**. Pick the board **ESP32 Dev Module** and its port, set **Upload Speed** to 115200, and press **Upload**.
5. The panel fills green one LED at a time (a wiring check), shows a magenta **1**, then starts program 1.
6. Press **BOOT** for the next program. **EN** resets the board to program 1.

### Pod A simulator and reference

<details>
<summary>Try Pod A in the browser simulator (no hardware, no account)</summary>

1. Open the simulator project: <https://wokwi.com/projects/479083922616713217>
2. Open [firmware/pod_a/pod_a.ino](firmware/pod_a/pod_a.ino) on this page, press **Copy raw file**, then in the simulator click the **sketch.ino** tab, select everything and paste. (The hosted project holds an earlier copy of the sketch; this step runs the exact version from this repo. To try the earlier version, skip this step.)
3. Press the green **Play** button. Wait for `{"ok":"boot","fw":"pod-v0"}` in the black box at the bottom.
4. Click in the input line under that box, type `1` and press **Enter**. The light panel shows arrows. Type `2` for colours, `3` for the sprint start, `p` to pause.
5. For a timed run, type `cue up 0 255 0 b 30000` and press **Enter**. Then click the small **slide switch** at the bottom right (it stands in for the beam). The pod prints the time from green light to beam break. Click the switch back before the next run, or the pod answers `{"err":"beam"}`.

Example from the simulator on 2026-11-27. The 703 ms is only when the switch was clicked. It is not a player's time.

```
{"ok":"cue","glyph":"up"}
{"event":"beam","glyph":"up","rt_ms":703}
```

![Labelled screenshot of the Pod A circuit in the Wokwi simulator: a dial stands in for the hand sensor and a slide switch for the beam receiver](docs/images/wokwi-circuit-labelled.png)

*Simulator circuit. A dial stands in for the hand sensor and a slide switch stands in for the beam receiver.*

</details>

<details>
<summary>All serial commands (Serial Monitor, 115200 baud, one JSON line per answer)</summary>

| Command | What it does |
|---|---|
| `1` | Arrow drill: a new random arrow every 3 s, never the same one twice in a row |
| `2` | Colour drill: red, green, yellow, blue, each for 3 s with a 1 s blank between |
| `3` | Sprint start: red ("set"), a random 2 to 4 s wait, then green ("go") |
| `p` | Pause: stop the drill and any running cue |
| `cue <glyph> r g b <t,i,b> <timeout_ms>` | Show a glyph, then time the first trigger: `t` hand sensor, `i` impact, `b` beam. With `b`, the pod answers `{"err":"beam"}` and does not start if it sees no beam |
| `show <glyph> r g b` | Show a glyph. Glyphs are `up`, `down`, `left`, `right` or a number from 0 to 99 |
| `ir on`, `ir off` | Simulator only: turn the stand-in LED on or off |
| `status` | Print the sensor readings |
| `test` | Stop any drill or cue, then run the light panel test |
| `clear` | Turn the panel off |

Today the beam-timed sprint is the `cue ... b` command. Drill 3 shows red then green but does not time the run yet. A sprint mode that does both is on the roadmap.

</details>

<details>
<summary>Repo layout</summary>

```
firmware/pod_a/   Pod A sketch, plus the Wokwi circuit (diagram.json) and library list
firmware/pod_b/   Pod B beam sender sketch
firmware/wroom_colour_test/, firmware/wroom_arrow_test/   Desk-test sketches for the light panel on an ESP32-WROOM-32, with serial logs and wiring pictures
firmware/wroom_button_modes/   Six random drill programs on the same panel, switched with the BOOT button
docs/             Requirements and budgets, wiring, planned build steps, build notes (PDF, 2026-11-27), project portfolio (PDF, 2026-12-29), images
tests/            Python model of the beam logic, checks that constants, arrow shapes and panel maps match, and the plot script (standard library only)
.github/          Compile check for every sketch, and the Python tests
CHANGELOG.md      What changed and when
```

</details>

## Licence

MIT. See [LICENSE](LICENSE).
