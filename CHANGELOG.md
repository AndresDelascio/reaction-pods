# Changelog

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
