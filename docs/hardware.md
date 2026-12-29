# Hardware: wiring and planned build

The two pods on this page are not built yet. The drawings are plans, not photos. The only hardware run so far is the light panel: the desk tests at the end of this page and the [drills on a stand](../README.md#the-trainer-in-use). Back to the [README](../README.md).

## System at a glance

![Top view of the sprint lane: Pod A and Pod B face each other across the lane at the finish, 10 m from the start line, with the infrared beam between them](images/sprint-gate-lane.png)

*Top view, a drawing of the plan, not a photo. The pods face each other across the lane at the finish. The coach measures the 10 m from the start line to the beam once.*

```mermaid
flowchart TB
  subgraph PB["Pod B: beam sender"]
    B1["ESP32-C3<br/>38 kHz bursts, 600 µs on / 600 µs off"] --> B2["GPIO3 → 1 kΩ → PN2222<br/>TSAL6200 IR LED, 4 × 10 Ω"]
  end
  subgraph PA["Pod A: lights and clock"]
    A1["TSOP38238 receiver, GPIO4"] --> A2["Gap rule: no burst for<br/>more than 5 ms = break"]
    A4["8×8 WS2812B panel, GPIO10<br/>green = start"] --> A3["One millis() clock"]
    A2 -- "stop time" --> A3
    A3 --> A5["USB serial, 115200 baud<br/>one JSON line per event"]
  end
  B2 -. "IR beam across the lane:<br/>the only link, no clock sync" .-> A1
```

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

These steps are written but not carried out yet. More in this folder:

- [Build steps](build-steps.md): parts list, bench tests, box drilling, assembly and troubleshooting
- [Build notes (PDF, 2026-11-27)](reaction-pods-build-notes.pdf): the reasoning and the calculations. Where they differ from [requirements.md](requirements.md) or the firmware, those are right

Parts cost is an estimate: about $244 to $366 CAD with tax for both pods.

Toolchain the CI build uses for the pod sketches (compiled only, never run on a board): ESP32 Arduino core 4.0.0, Adafruit NeoPixel 1.15.6, VL53L0X (Pololu) 1.3.1, board ESP32C3 Dev Module with USB CDC On Boot enabled.

1. Install **Arduino IDE 2**. In **Boards Manager** install **esp32 by Espressif**.
2. In **Library Manager** install **Adafruit NeoPixel** and **VL53L0X by Pololu**.
3. Pick the board **ESP32C3 Dev Module** and set **USB CDC On Boot** to **Enabled**.
4. Pod A: open `firmware/pod_a/pod_a.ino`, change `#define SIM 1` to `#define SIM 0`, and upload. Lines with `"err":"imu"` and `"err":"tof"` are expected, because those two sensors are not part of the first build. Leave `BATT_MONITOR` false: Pod A runs from a power bank with no battery divider.
5. Pod B: open `firmware/pod_b/pod_b.ino` and upload. Never plug USB into Pod B with its power switch on.
6. Bench test: with the pods facing each other, `status` should show `"beam":0` when clear and `"beam":1` when blocked.

## Desk test of the light panel (built, 2026-12-11)

![Photo of the desk test: an ESP32-WROOM-32 dev board on a breadboard, wired to an 8×8 LED panel that is lit green](images/desk-test-panel-green.jpg)

*Real hardware: the 8×8 panel showing green in the colour drill, driven by a spare ESP32-WROOM-32 dev board from USB power. A frame from my phone video.*

Three wires: VIN to the panel's 5 V, GND to GND, and GPIO13 straight to the panel's data input, with no level shifter. Brightness 40 of 255. This is not the planned pod wiring above: a different board and a different data pin. The step-by-step wiring pictures are in [firmware/wroom_colour_test/wiring](../firmware/wroom_colour_test/wiring), and the results are in the README under [Evidence](../README.md#evidence).

On 2026-12-20 the same board, panel and wiring ran [six random drill programs](../firmware/wroom_button_modes/wroom_button_modes.ino), switched with the BOOT button ([how to run them](../README.md#run-it-yourself)). The 2026-12-11 test drew arrows mirrored. Video from 2026-12-28 shows all four the right way round with the column mapping.
