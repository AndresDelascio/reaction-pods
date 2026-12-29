// Six drill programs on one 8x8 WS2812B panel (ESP32-WROOM-32 DevKit). Press the BOOT button to go to the next program.
//   1: colours every 3 s     2: colours every 1.5 s
//   3: arrows every 3 s      4: arrows every 1.5 s
//   5: colours and the numbers 1-3 mixed, every 3 s (scanning drill: the player calls out what they see)
//   6: same as 5, every 1.5 s
// Every cue is picked at random and never repeats the one before it, so the panel always visibly changes.
// After a press the program number shows in magenta for 1 s, then the drill starts. The EN button only resets the board (back to program 1).
// Wiring: GPIO13 (D13) -> DIN, VIN -> 5V, GND -> GND. Upload at 115200 baud. Don't hold BOOT while plugging in: that enters upload mode.
#include <Adafruit_NeoPixel.h>

const int PIN_LED = 13;
const int PIN_BUTTON = 0;                 // BOOT button on the DevKit, reads LOW when pressed
const uint8_t BRIGHTNESS = 40;            // of 255, same as the desk tests
const unsigned long SLOW_MS = 3000, FAST_MS = 1500;
const unsigned long SHOW_PROGRAM_MS = 1000;  // how long the program number stays up after a press
const unsigned long DEBOUNCE_MS = 50;        // a press must stay steady this long to count (contacts bounce)

// Column-snaking map, same as wroom_arrow_test. Arrow direction not yet re-tested on the panel.
int idx(int x, int y) { return x * 8 + ((x & 1) ? 7 - y : y); }

// Orange and green were hard to tell apart from yellow at the facility, so only these four are used.
// White is at 2/3 level: a full white panel then draws about the same current as yellow (about 400 mA, computed) instead of 600 mA.
const int N_COLORS = 4;
const uint32_t COLORS[N_COLORS] = {0xFF0000, 0x0000FF, 0xFFFF00, 0xAAAAAA};
const char *COLOR_NAMES[N_COLORS] = {"red", "blue", "yellow", "white"};
const uint8_t ARROWS[4][8] = {
  {0x18,0x3C,0x7E,0xFF,0x18,0x18,0x18,0x18},   // up
  {0x08,0x0C,0x0E,0xFF,0xFF,0x0E,0x0C,0x08},   // right
  {0x18,0x18,0x18,0x18,0xFF,0x7E,0x3C,0x18},   // down
  {0x10,0x30,0x70,0xFF,0xFF,0x70,0x30,0x10}};  // left
const char *ARROW_NAMES[4] = {"up", "right", "down", "left"};
const uint8_t DIGITS[6][8] = {               // 1-6: numbers for programs 5-6, and the program number after a press
  {0x18,0x38,0x18,0x18,0x18,0x18,0x18,0x3C},
  {0x3C,0x66,0x06,0x0C,0x18,0x30,0x60,0x7E},
  {0x3C,0x66,0x06,0x1C,0x06,0x06,0x66,0x3C},
  {0x0C,0x1C,0x2C,0x4C,0x7E,0x0C,0x0C,0x0C},
  {0x7E,0x60,0x60,0x7C,0x06,0x06,0x66,0x3C},
  {0x3C,0x66,0x60,0x7C,0x66,0x66,0x66,0x3C}};
const uint32_t ARROW_COLOR = 0xFFFFFF, NUMBER_COLOR = 0xFFFFFF, PROGRAM_COLOR = 0xFF00FF;

enum CueSet { COLOURS, ARROWS_SET, MIXED };   // MIXED = the colours + the numbers 1-3
const struct { CueSet set; unsigned long ms; } PROGRAMS[6] = {
  {COLOURS, SLOW_MS}, {COLOURS, FAST_MS}, {ARROWS_SET, SLOW_MS}, {ARROWS_SET, FAST_MS}, {MIXED, SLOW_MS}, {MIXED, FAST_MS}};
const int SET_SIZE[3] = {N_COLORS, 4, N_COLORS + 3};

Adafruit_NeoPixel px(64, PIN_LED, NEO_GRB + NEO_KHZ800);
int program = 0, lastCue = -1;
unsigned long nextCueAt = 0;

void fill(uint32_t c) { px.fill(c); px.show(); }

void drawGlyph(const uint8_t *rows, uint32_t c) {
  px.clear();
  for (int y = 0; y < 8; y++)
    for (int x = 0; x < 8; x++)
      if (rows[y] & (0x80 >> x)) px.setPixelColor(idx(x, y), c);
  px.show();
}

// Random cue from 0..n-1 that differs from the last one. esp_random() is the ESP32's hardware random number generator.
int randomCue(int n, int last) {
  if (last < 0) return esp_random() % n;
  int r = esp_random() % (n - 1);
  return r >= last ? r + 1 : r;
}

void showNextCue() {
  CueSet set = PROGRAMS[program].set;
  lastCue = randomCue(SET_SIZE[set], lastCue);
  if (set == ARROWS_SET) {
    drawGlyph(ARROWS[lastCue], ARROW_COLOR);
    Serial.printf("{\"event\":\"arrow\",\"dir\":\"%s\"}\n", ARROW_NAMES[lastCue]);
  } else if (lastCue < N_COLORS) {
    fill(COLORS[lastCue]);
    Serial.printf("{\"event\":\"color\",\"color\":\"%s\"}\n", COLOR_NAMES[lastCue]);
  } else {
    drawGlyph(DIGITS[lastCue - N_COLORS], NUMBER_COLOR);
    Serial.printf("{\"event\":\"number\",\"value\":%d}\n", lastCue - N_COLORS + 1);
  }
}

void startProgram(unsigned long now) {
  drawGlyph(DIGITS[program], PROGRAM_COLOR);
  Serial.printf("{\"event\":\"program\",\"n\":%d,\"ms\":%lu}\n", program + 1, PROGRAMS[program].ms);
  lastCue = -1;
  nextCueAt = now + SHOW_PROGRAM_MS;
}

// True once per press, after the button has read LOW steadily for DEBOUNCE_MS.
bool buttonPressed(unsigned long now) {
  static int stable = HIGH, lastRead = HIGH;
  static unsigned long changedAt = 0;
  int r = digitalRead(PIN_BUTTON);
  if (r != lastRead) { lastRead = r; changedAt = now; }
  if (now - changedAt >= DEBOUNCE_MS && r != stable) { stable = r; return stable == LOW; }
  return false;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  px.begin();
  px.setBrightness(BRIGHTNESS);
  for (int i = 0; i < 64; i++) { px.setPixelColor(i, 0x00FF00); px.show(); delay(30); }  // wiring check
  delay(500);
  startProgram(millis());
}

void loop() {
  unsigned long now = millis();   // no delay() here, so a press is seen at once
  if (buttonPressed(now)) { program = (program + 1) % 6; startProgram(now); }
  if ((long)(now - nextCueAt) >= 0) { showNextCue(); nextCueAt = now + PROGRAMS[program].ms; }  // subtraction stays right when millis() wraps
}
