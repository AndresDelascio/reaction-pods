# Hardware: wiring and planned build

Nothing on this page is built yet. The drawings are plans, not photos. Back to the [README](../README.md).

## Wiring

**Pod A (lights and clock) on the real build**

| Part | Pin | Note |
|---|---|---|
| Light panel data in | GPIO10 | Through a 330 Ω resistor |
| Light panel power | 5 V pin | Through a 1N4007 diode, with a 470 µF or larger capacitor across the panel |
| Infrared receiver output | GPIO4 | Receiver powered from 3.3 V, never 5 V |
| Touch pad (TTP223) | GPIO5 | Planned. The firmware does not read it yet, and the simulator uses this pin for the motion sensor |
| Power | USB-C | 5 V USB power bank. No battery divider on GPIO0, so the firmware's low-battery sleep is off (`BATT_MONITOR = false`) |

**Pod B (beam sender)**

| Part | Pin | Note |
|---|---|---|
| Transistor (PN2222) base | GPIO3 | Through a 1 kΩ resistor |
| Infrared LED (TSAL6200) | 5 V pin to transistor | In series with four 10 Ω resistors |
| Power | 5 V pin | 18650 cell → TP4056 → slide switch |

![Planned Pod A breadboard: 1N4007 and 470 µF on the panel supply, GPIO10 through 330 Ω to the panel data line, receiver output on GPIO4](images/breadboard-pod-a.png)

![Planned Pod B breadboard: GPIO3 through 1 kΩ to the PN2222 base, IR LED and four 10 Ω resistors from the 5 V pin](images/breadboard-pod-b.png)

*Planned layouts from the wiring tables above, not photos of built boards. The Pod B drawing does not show the 18650 cell, TP4056 board and slide switch.*

## Inside the Pod Shell

![Both Pod Shells in cutaway: Pod A with panel and touch pad on the lid, receiver in the side wall and a power bank; Pod B with the IR LED in the side wall, 18650 cell and USB-C charger](images/inside-pod-shell.png)

*Drawing of the planned layout, not to scale. The Pod Shell is a 115 × 90 × 55 mm ABS box with a clear lid. The "2–3 m" in the drawing is the beam span across the lane between the two pods. The 10 m sprint distance runs along the lane and is separate.*

![Side view: the beam is set at about 1 m so the torso, not a leg, breaks it](images/on-the-field.png)

*Side view. The beam is planned at about 1 m so a torso, not a leg, breaks it. The height is to be tested at 0.9, 1.0 and 1.2 m ([test sheet](requirements.md#test-sheet)). The 1.45 m player height in the drawing is assumed.*

## Build it (planned)

These steps are written but not carried out yet. The full guides are in this folder:

- [Build guide (PDF)](reaction-pods-v1-build-guide.pdf): parts list, wiring and bench tests
- [Build notes (PDF)](reaction-pods-build-notes.pdf): the reasoning and the calculations

The PDFs date from 2026-11-27. Where they differ from [requirements.md](requirements.md) or the firmware, those are right; the known differences are listed at the top of requirements.md.

Parts cost is an estimate: about $244 to $366 CAD with tax for both pods.

Toolchain the CI build uses (compiles only, never run on a board): ESP32 Arduino core 4.0.0, Adafruit NeoPixel 1.15.6, VL53L0X (Pololu) 1.3.1, board ESP32C3 Dev Module with USB CDC On Boot enabled.

1. Install **Arduino IDE 2**. In **Boards Manager** install **esp32 by Espressif**.
2. In **Library Manager** install **Adafruit NeoPixel** and **VL53L0X by Pololu**.
3. Pick the board **ESP32C3 Dev Module** and set **USB CDC On Boot** to **Enabled**.
4. Pod A: open `firmware/pod_a/pod_a.ino`, change `#define SIM 1` to `#define SIM 0`, and upload. Lines with `"err":"imu"` and `"err":"tof"` are expected, because those two sensors are not part of the first build. Leave `BATT_MONITOR` false: Pod A runs from a power bank with no battery divider.
5. Pod B: open `firmware/pod_b/pod_b.ino` and upload. Never plug USB into Pod B with its power switch on.
6. Bench test: with the pods facing each other, `status` should show `"beam":0` when clear and `"beam":1` when blocked.
