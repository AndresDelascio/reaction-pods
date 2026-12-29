# Changelog

## 2026-12-29: facility videos, program pictures and a project portfolio

Project state: simulation, desk tests, and a single-panel trainer used in ball drills on a stand. The two pods are not built. No code behaviour changed in this entry.

- **Hardware test:** video from the training facility (2026-12-28) shows all four arrows and the digits 1 to 6 the right way round, so the column mapping is right for this panel. Compared with the shapes in the sketch, not with a serial log.
- **Measured:** cue timing of the panel from video. 3.000 s average over 42 slow cues (set to 3 s), 1.49 s over 2 fast cues (set to 1.5 s). No sprint or reaction time was measured.
- **Images:** clips of the arrow and colour drills, the complete setup and a program change, a still for each of the six programs, and old and new setup photos. They show the first colour set.
- **Docs:** new 6-page portfolio, `docs/reaction-pods-portfolio.pdf`. The README has a new section, "The trainer in use".
- **Comments:** the notes in both arrow sketches that called the arrow direction not re-tested are corrected.

## 2026-12-29: four colours in the button drills

- **Firmware:** `wroom_button_modes` now uses only red, blue, yellow and white. Green and orange were hard to tell apart from yellow at the training facility. Arrows changed from cyan to white. White is set to 2/3 level, so a full white panel draws about the same current as yellow (about 400 mA, computed). Not changed: timing and brightness.
- **Hardware test:** uploaded to the ESP32-WROOM-32 board. Program 1 logged 15 cues in 45 s, only the four colours, no repeats (`firmware/wroom_button_modes/serial_log.txt`). Programs 2 to 6 were not logged.

## 2026-12-24: cue fixes, column mapping in the arrow test, README up to date

Project state: simulation, plus desk tests of the light panel. The two pods are not built. The Pod A changes were run in Wokwi. Nothing in this entry has been run on hardware. No tuned values and no timing numbers changed.

- **Pod A firmware:** `test`, pause (`p`) and `show` now stop a running cue, and `show` also stops a running drill. Before, the cue kept running, so it could report a result after a pause, or a false beam break after the roughly 4.8 s that `test` blocks (computed). Found by reading the code.
- **Simulator check:** on this version (commit 0915c80), all 8 serial tests passed in Wokwi on 2026-12-24 and the three drills on 2026-12-27. Also passed: a beam cue is refused when the beam is already blocked (the 2026-11-30 change, not run until now); `test`, `p` and `show` stop a running cue with no late result; `show` stops a running drill. Log: `firmware/pod_a/wokwi_log_2026-12-24.txt`.
- **Corrections:** the simulated beam delay is 4.5 to 6.0 ms, mean 5.4 ms (was written as 4.4 to 6.0, mean 5.3); the error budget does not change. The simulator test table now says to set the controls back before test 5, and runs `status` before `ir on`.
- **Arrow test sketch:** `wroom_arrow_test.ino` now has the column mapping written on 2026-12-14. The arrow direction has not been re-tested on the panel. `serial_log.txt` is from the 2026-12-11 run, before this change. The comment in `wroom_button_modes.ino` that called the mapping checked is corrected.
- **Tests:** two new checks fail if the arrow shapes or the column mapping differ between sketches. All 8 Python tests pass.
- **Compile check:** GitHub Actions now also compiles the desk-test sketches (`firmware/wroom_*`).
- **Docs:** README status, evidence and test descriptions brought up to date, with steps to run the button drills.
- **Build guide PDF removed (2026-12-27):** it was out of date. The parts list, bench tests, drilling, assembly and troubleshooting are now in `docs/build-steps.md`, with the infrared LED current, panel supply limit and firmware steps corrected.
- **Docs, earlier the same day:** the first paragraph now says this is a design and the two pods are not built yet. The status table says the colour drill ran correctly and the arrow drill drew mirrored. The hidden video placeholder comment is gone.

## 2026-12-20: six drill programs on the BOOT button

Project state: unchanged. Lights only, no timing measured.

- **Firmware:** new sketch `firmware/wroom_button_modes/` for the desk-test board and panel. Six random programs (colours, arrows, colours mixed with the numbers 1 to 3, each at 3 s and 1.5 s), switched with the BOOT button. It uses the column mapping.
- **Hardware test:** uploaded and run on the ESP32-WROOM-32 board. Program 1 logged green, yellow, red, yellow on serial over 12 s, and BOOT stepping was checked by hand. Not checked: orange by eye, and the arrow direction.

## 2026-12-14 (later): README leads with the real panel, arrow mirroring diagnosed

Project state: unchanged. Simulation, plus one desk test of the light panel. The two pods are not built.

- **Correction:** the entry below says the arrow test showed this panel's rows run in a snake pattern. My phone video of the desk test shows the arrows mirrored across the diagonal (the sketch's up, right, down, left appear as left, down, right, up), so the panel most likely snakes column by column. A column mapping is written but not committed or re-tested. Only comments in `wroom_arrow_test.ino` changed; no logic and no tuned values.
- **Images:** short loops of the real panel (red to green, and the arrow drill), a still of the colour drill and an animation of the planned sprint gate, all cut from my phone video and edit. Timing error budget chart (computed). Progress strip now marks the desk test.
- **Docs:** README reordered: real panel first, a status table by basis (real, simulated, computed, compiled, not built), then design, error budget, evidence and limits. System diagram moved to `docs/hardware.md` as a top-down chart, with a desk-test section.

## 2026-12-14: first hardware test added to the README

Project state: simulation, plus one desk test of the light panel on real hardware. The two pods are not built.

- **Hardware test (2026-12-11):** an 8×8 WS2812B panel ran the colour drill and the arrow drill on an ESP32-WROOM-32 dev board from USB power. Seen by eye, serial logs saved. Lights only: no beam, no sensors, no timing.
- **Firmware:** two test sketches, `firmware/wroom_colour_test/` and `firmware/wroom_arrow_test/`, with their serial logs and wiring pictures. The arrow test showed that this panel's rows run in a snake pattern. Compiled with arduino-cli on my PC; not in the GitHub Actions check.
- **Docs:** README status, results, evidence and roadmap updated, with a photo of the lit panel. No pod firmware and no tuned values changed.

## 2026-12-07: battery-monitor default, constant check, docs layout

Project state: simulation only. The firmware change below has not been compiled or run in Wokwi.

- **Compile check:** the GitHub Actions runs of 2026-11-30 passed for all three builds. The ESP32 core (4.0.0) and library versions (Adafruit NeoPixel 1.15.6, VL53L0X 1.3.1) are now pinned to the ones those runs installed.
- **Pod A firmware, battery:** the low-battery sleep only runs if `BATT_MONITOR` is set to true. The first build runs Pod A from a USB power bank with no divider on GPIO0, and a floating pin could have put the pod to sleep. Comments added for the motion sensor scale and the 64-character input limit. No tuned values changed.
- **Tests:** a second test fails if `BEAM_GAP_MS` or `BURST_US` in the Python model drift from the sketches.
- **Docs:** histogram of the beam-break delay from the Python model (simulated) and the script that draws it. Test sheet for the real build, loop-rate assumptions and the known differences from the 2026-11-27 PDFs added to the requirements page. Wiring, drawings and build steps moved from the README to `docs/hardware.md`.
- **Images:** two build-notes pages cropped to the drawing, and the Wokwi circuit screenshot reduced in size. Stale date removed from the progress strip.

## 2026-11-30: fixes from a code read, not run yet

Project state: simulation only. The firmware changes below have not been compiled or run in Wokwi. The 8 serial tests passed on commit 3dd7df8 and must be re-run on this version.

- **Pod A firmware, beam cue:** a beam cue started even with no beam (Pod B off or not aimed), then reported a break about 6 ms later (Python model, simulated) as if it were a real run. It now answers `{"err":"beam"}` and does not start.
- **Pod A firmware, rejected cue:** a bad `cue` command could change the trigger settings of a cue already running. The checks now happen before anything changes. Starting a drill or typing `clear` now also turns off the beam stand-in LED.
- **Pod A firmware, motion sensor:** the two bytes of each reading are read into named variables, so the order no longer depends on the compiler.
- **Pod A firmware, layout:** the beam gap and drill timings moved into the tuning block at the top, values unchanged. `SIM` can be set from the build command.
- **Tests:** Python model of the beam-gap rule and the cue beam check (`tests/`). It models the firmware logic, it is not the firmware.
- **Compile check:** GitHub Actions workflow for Pod A (simulator and hardware builds) and Pod B. Not run yet.
- **Docs:** requirements page with the timing and power budgets. README infrared LED current corrected for the 18650 cell (49 to 66 mA peak, computed). Panel supply test now has an upper limit of 4.7 V.

## 2026-11-27: first public version

Project state: simulation only. No hardware is built.

- **Pod A firmware:** one sketch now holds the three training drills and the burst-beam logic. Before this they lived in two separate copies.
- **Fixed:** a beam cue could report a break the instant it started, because the "last time the beam was seen" timestamp was stale. The timestamp is now refreshed when the cue starts and on every loop. Found by reading the code. Checked with a small logic model and in the Wokwi simulator, not on hardware.
- **Brightness:** full in the simulator (which draws the panel dim), 40 of 255 on the real build. The hardware value is unchanged.
- **Pod B firmware:** beam sender added as written. Not compiled yet.
- **Simulator check:** all 8 serial tests and the three drills passed in Wokwi on this version.
- **Licence:** MIT.
- **Docs:** README, progress graphic, simulator recording, circuit and layout drawings, build guide and build notes.
