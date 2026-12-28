# Build steps for the two pods (planned)

Parts, bench tests, box drilling, assembly and troubleshooting. **None of this has been carried out yet.** Expected readings are computed from datasheets, and prices are my November 2026 estimates. Pin tables, breadboard drawings and firmware upload steps are in [hardware.md](hardware.md). Limits and the field test sheet are in [requirements.md](requirements.md).

Change one thing at a time, and do not start a step until the check before it passes.

## Safety

- **18650 cell:** never let + and − touch each other or loose metal. Charge it only through the protected TP4056 board, and do not leave it unattended or in a closed box on the first charge. If the cell is dented, damaged or hot, stop and recycle it. Buy a name-brand cell from a real battery seller.
- **USB on Pod B:** never plug USB into the ESP32-C3 with the battery switch on. The computer's 5 V would push back into the battery board. Switch off, then upload. Charge through the TP4056's own USB-C port.
- **Tools:** the iron tip is at about 350 °C. Solder and melt plastic in a ventilated room. Wear safety glasses to drill, and clamp the box: a step bit can grab the plastic and spin it.

## Parts

| Part | Qty | Pod | Estimate (CAD) |
|---|---|---|---|
| ESP32-C3 SuperMini, 3-pack | 1 | A, B, spare | $18-25 |
| 8×8 WS2812B panel, 5 V | 1 | A | $15-20 |
| TSOP38238 receiver and TSAL6200 infrared LED, pack | 1 | A, B | $10-15 |
| Electronics kit: 10 Ω (4), 330 Ω, 1 kΩ, PN2222, 1N4007, 470 µF or larger capacitor, jumpers | 1 | A, B | $20-28 |
| TTP223B touch module, momentary (not self-lock), pack | 1 | A | $8-12 |
| 170-point mini breadboards, pack | 1 | A, B | $8-12 |
| SS12D00 slide switches, pack | 1 | B | $8-12 |
| 18650 cell, Molicel P28A or Samsung 30Q | 1 | B | $8-12 |
| TP4056 USB-C charger with DW01 protection (B+, B−, OUT+, OUT− pads), pack | 1 | B | $10-13 |
| Single 18650 holder with leads | 1 | B | $3-8 |
| Clear-lid ABS box, 115 × 90 × 55 mm | 2 | A, B | $24-40 |
| USB-C data cable and a short USB-C cable | 2 | A, bench | $10-16 |
| 5000 mAh power bank, 95 × 65 × 20 mm at most | 1 | A | $15-25 |
| Velcro straps for the poles | 1 | A, B | $15-20 |
| Soldering iron kit with multimeter | 1 | tool | $25-35 |
| Step drill bit, 4-12 mm | 1 | tool | $15-20 |
| Foam tape, file, masking tape, marker, white paper | | A, B | $4-11 |
| **Total before tax** | | | **$216-324** |

With 13% HST that is about $244 to $366. Useful extras: 22 AWG solid wire, black heat-shrink tubing (also used as the receiver shroud), and a 1000 µF 10 V capacitor if the kit has none of 470 µF or more. The drill is borrowed.

## Solder

Check the pin labels printed on each part before wiring. Clone boards can differ from the drawings.

1. Header pins on two SuperMinis. Hold them square in a breadboard while soldering.
2. 15 cm wires on the panel's DIN (input side, follow the arrow), 5V and GND pads.
3. Battery holder to the TP4056: red to B+, black to B−. 10 cm wires on OUT+ and OUT−. Leave the cell out.
4. Slide switch: wires on the middle pin and one outer pin. It goes between OUT+ and the 5 V pin. OUT− goes straight to GND.
5. Heat-shrink on every soldered joint.

**Check:** each panel wire beeps from pad to end on the continuity test, and 5V to GND does not beep.

Then wire both breadboards from the [drawings](hardware.md#wiring), hole by hole.

## Bench test, pods 30 cm apart

Upload both sketches first ([steps](hardware.md#build-it-planned)). Open the Serial Monitor at 115200 baud with line ending Newline.

1. Pod A prints `{"ok":"boot","fw":"pod-v0"}`. Type `test`: arrows, numbers, then a blue panel.
2. Pod B's blue LED blinks slowly. Look at the infrared LED through a phone camera: it should glow faint purple. Some phone cameras filter infrared, so try the front camera too.
3. Point the receiver at the infrared LED and type `status`. `"beam":0` means clear, `"beam":1` means blocked.
4. Type `cue up 0 255 0 b 30000` and pass a hand through the beam. Pod A prints a `"event":"beam"` line. Send the cue again before each pass.
5. Type the same cue with `2000` at the end and touch nothing. It ends in a `"event":"timeout"` line after 2 s.

**Check:** 20 hand passes, 20 beam events, and no false one while the beam is clear.

### Readings to write down

| Reading | How (DC volts) | Expected (computed) |
|---|---|---|
| Panel supply | Pod A breadboard, black on b2, red on e11. Read it with `show 7 0 255 0`, then with the whole panel lit in drill `2` | 3.6 to 4.7 V, design about 4.1 V |
| Battery | Across OUT+ and OUT− | 3.6 to 4.2 V. Recharge below 3.5 V |
| Infrared LED, average | Pod B breadboard, a9 to a13, across the four 10 Ω resistors | 0.4 to 1.0 V, so 10 to 25 mA average |

The infrared LED is on for about a quarter of the time, so the meter shows about a quarter of the peak current. The peak is 49 to 66 mA on the 18650 cell ([calculation](requirements.md#pod-b-r7-r9)).

For battery life, charge the cell full, leave Pod B on, and note the voltage every few hours until 3.5 V.

## Drill the boxes

Mark on masking tape, measuring from the outside. End walls are the 90 × 55 mm faces.

| Box | Face | Cut |
|---|---|---|
| Pod A | End wall facing Pod B | 6 mm hole for the receiver, centred, 30 mm up from the floor |
| Pod B | End wall facing Pod A | 5 mm hole for the infrared LED, centred, 30 mm up from the floor |
| Pod B | Opposite end wall | 12 × 7 mm slot for USB-C and 10 × 5 mm slot for the switch |
| Pod A | Lid | No holes. The panel sits centred behind it |

Both beam holes are at the same height, so boxes strapped at the same height line up. For a slot, drill two 6 mm holes inside the outline, join them, then file until the plug or switch fits.

## Assemble

**Pod A**

1. Tape white paper inside the lid as a diffuser, then the panel behind it with the LEDs facing out and the input arrow up.
2. Tape the touch pad flat in a free corner of the lid. The firmware does not read it yet, and its pin is still an open question ([wiring table](hardware.md#wiring)).
3. Foam-tape the breadboard and the power bank to the floor. Connect them with the short USB-C cable.
4. Push the receiver into its hole from inside. Slide 15 mm of black heat-shrink over the dome to block side light.
5. Close the lid so the wires fold and do not pull.

**Check:** with the lid closed, every arrow in `test` is clear. The touch pad's own LED lights when you tap the lid. If it does not, move the pad to a thinner spot or to the outside.

**Pod B**

1. Glue the TP4056 with its USB-C port in the slot, and test that a cable fits from outside.
2. Fit the switch in its slot. Foam-tape the holder to the floor, with its wires away from the breadboard pins.
3. Push the infrared LED into its hole from inside.
4. Tape down all spare wire. Nothing metal can be loose in the box.
5. Switch off, insert the cell (+ to +), close the lid.

**Check:** with the switch on, the blue LED blinks and the camera shows the glow through the hole. With USB-C plugged into the slot, the TP4056 shows its red charging light.

## Set up on the field

1. Put two agility poles across the lane, 2 to 3 m apart. Strap a box to each, two straps per box, with the holes at the same height (about 1 m) and facing each other. Pod A's lid faces the start line.
2. Turn on Pod B, then Pod A. For now Pod A stays connected to a laptop for the Serial Monitor.
3. Type `status`. If it shows `"beam":1`, turn Pod B slowly until it shows `"beam":0`.
4. Measure 10 m back from the beam and mark the start line.
5. Send `cue up 0 255 0 b 30000` and walk through, then sprint. For the video check, film from the side at 240 fps with the panel and the beam line both in the picture.

Then run the [test sheet](requirements.md#test-sheet).

## Troubleshooting

These come from the design and the datasheets, not from a built pod.

| Problem | Most likely cause | Try |
|---|---|---|
| Upload fails or no port | Charge-only cable | Use a data cable. Or hold BOOT, tap RST, release BOOT, and upload again |
| Serial Monitor is empty | USB CDC On Boot is off | Enable it and upload again. Check 115200 baud |
| Panel dark or random colours | Wire on DOUT, or no common GND | Check the arrow on the panel, then the supply (3.6 to 4.7 V) |
| `"beam":1` all the time | Pod B off, holes not lined up, or receiver on 5 V | Check the glow with a phone camera and the aim. The receiver runs from 3.3 V |
| Random false breaks | Side light on the receiver | Add the shroud and keep it out of direct sun and lights. If that is not enough, raise `BEAM_GAP_MS` to 8-10. This also adds to the detection delay, so redo the [error budget](requirements.md#timing-error-budget-r2) |
| Short beam range | Low LED current or burst timing | Check the LED reading, then try `BURST_US` at 400 or 1000 |
| Pod B dies quickly | Worn or fake cell, or the switch was left on | Measure the cell's capacity |

If you change `BEAM_GAP_MS` or `BURST_US`, change them in [tests/test_beam_logic.py](../tests/test_beam_logic.py) too. A test fails when they do not match.
