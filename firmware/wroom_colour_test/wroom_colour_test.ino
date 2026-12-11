// Desk test: Pod A's colour drill on an ESP32-WROOM-32 DevKit + one 8x8 WS2812B panel.
// pod_a.ino is wired for the ESP32-C3 (its GPIO6/7 are flash pins on the WROOM), so this
// sketch keeps only the LED part.
// Wiring: GPIO13 (D13) -> panel DIN (330 ohm in series optional; add it if LEDs flicker); VIN -> panel 5V; GND -> panel GND.
// Tested 2026-12-11 on an ESP32-WROOM-32 from USB power. Upload at 115200 baud (921600 failed on this CP2102).
#include <Adafruit_NeoPixel.h>

const int PIN_LED = 13;          // D13 on the DevKit
const int NUM_PX = 64;
const uint8_t BRIGHTNESS = 40;   // of 255; yellow on all 64 LEDs ~0.4 A (computed: 64 x 2 x 20 mA x 40/255)

// Same timing and colours as firmware/pod_a/pod_a.ino, drill 2
const unsigned long COLOR_ON_MS = 3000, COLOR_OFF_MS = 1000;
const uint32_t COLORS[4] = {0xFF0000, 0x00FF00, 0xFFFF00, 0x0000FF};
const char *COLOR_NAMES[4] = {"red", "green", "yellow", "blue"};

Adafruit_NeoPixel px(NUM_PX, PIN_LED, NEO_GRB + NEO_KHZ800);

void fill(uint32_t c) { px.fill(c); px.show(); }

void setup() {
  Serial.begin(115200);
  px.begin();
  px.setBrightness(BRIGHTNESS);
  fill(0);
  // Wiring check: light LEDs 0..63 one at a time. If it stops early, the chain is broken there.
  for (int i = 0; i < NUM_PX; i++) { px.setPixelColor(i, 0x00FF00); px.show(); delay(30); }
  delay(500);
  fill(0);
  Serial.println("colour drill: red, green, yellow, blue");
}

void loop() {
  for (int i = 0; i < 4; i++) {
    fill(COLORS[i]);
    Serial.printf("{\"event\":\"color\",\"color\":\"%s\"}\n", COLOR_NAMES[i]);
    delay(COLOR_ON_MS);
    fill(0);
    delay(COLOR_OFF_MS);
  }
}
