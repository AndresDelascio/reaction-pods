# Changelog

## 2026-11-27: first public version

Project state: simulation only. No hardware is built.

- **Pod A firmware:** one sketch now holds the three training drills and the burst-beam logic. Before this they lived in two separate copies.
- **Fixed:** a beam cue could report a break the instant it started, because the "last time the beam was seen" timestamp was stale. The timestamp is now refreshed when the cue starts and on every loop. Found by reading the code. Checked with a small logic model and in the Wokwi simulator, not on hardware.
- **Brightness:** full in the simulator (which draws the panel dim), 40 of 255 on the real build. The hardware value is unchanged.
- **Pod B firmware:** beam sender added as written. Not compiled yet.
- **Simulator check:** all 8 serial tests and the three drills passed in Wokwi on this version.
- **Licence:** MIT.
- **Docs:** README, progress graphic, simulator recording, circuit and layout drawings, build guide and build notes.
