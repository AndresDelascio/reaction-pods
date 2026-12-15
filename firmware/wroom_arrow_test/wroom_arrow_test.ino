// Desk test: Pod A's arrow drill on an ESP32-WROOM-32 DevKit + one 8x8 WS2812B panel.
// Same wiring as wroom_colour_test: GPIO13 (D13) -> DIN, VIN -> 5V, GND -> GND. Upload at 115200 baud.
// Run 2026-12-11 on an ESP32-WROOM-32 from USB power; arrows seen by eye, serial output in serial_log.txt.
// Known issue (phone video, 2026-12-14): on this panel the arrows draw mirrored across the diagonal ("up" shows as left,
// "right" as down). The panel most likely snakes column by column, not row by row. Fix not committed or re-tested yet.
// Arrows look scrambled? Send 's' over serial to flip the row order (snaking vs straight panel).
#include <Adafruit_NeoPixel.h>

const int PIN_LED = 13;
const uint8_t BRIGHTNESS = 40;         // of 255, same as the colour test
const unsigned long ARROW_MS = 3000;   // same as pod_a.ino, drill 1
bool serpentine = true;                // row-snaking mapping; draws mirrored on this panel (see known issue above)

// Bitmaps copied from firmware/pod_a/pod_a.ino
const uint8_t ARROWS[4][8] = {
  {0x18,0x3C,0x7E,0xFF,0x18,0x18,0x18,0x18},   // up
  {0x08,0x0C,0x0E,0xFF,0xFF,0x0E,0x0C,0x08},   // right
  {0x18,0x18,0x18,0x18,0xFF,0x7E,0x3C,0x18},   // down
  {0x10,0x30,0x70,0xFF,0xFF,0x70,0x30,0x10}};  // left
const char *NAMES[4] = {"up", "right", "down", "left"};

Adafruit_NeoPixel px(64, PIN_LED, NEO_GRB + NEO_KHZ800);

void draw(const uint8_t *rows) {
  px.clear();
  for (int y = 0; y < 8; y++)
    for (int x = 0; x < 8; x++)
      if (rows[y] & (0x80 >> x))
        px.setPixelColor(y * 8 + ((serpentine && (y & 1)) ? 7 - x : x), 0x00FFFF);
  px.show();
}

void setup() {
  Serial.begin(115200);
  px.begin();
  px.setBrightness(BRIGHTNESS);
}

void loop() {
  for (int a = 0; a < 4; a++) {
    draw(ARROWS[a]);
    Serial.printf("{\"event\":\"arrow\",\"dir\":\"%s\",\"serpentine\":%d}\n", NAMES[a], serpentine);
    for (unsigned long t0 = millis(); millis() - t0 < ARROW_MS; delay(10))
      if (Serial.read() == 's') { serpentine = !serpentine; draw(ARROWS[a]); }
  }
}
