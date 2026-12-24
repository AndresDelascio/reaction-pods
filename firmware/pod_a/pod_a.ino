// Reaction Pods: Pod A firmware v0 (lights + clock), ESP32-C3 SuperMini
// SIM 1 = Wokwi (pot stands in for VL53L0X, slide switch for IR receiver, no battery)
// SIM 0 = real hardware (Pololu VL53L0X lib; battery divider on GPIO0 and 3.4 V cutoff only if BATT_MONITOR)
// Serial commands (115200, newline-terminated):
//   test | show <glyph> r g b | cue <glyph> r g b <t|i|b combo> <timeout_ms>
//   ir on|off | status | clear        glyph = up/down/left/right or 0-99
//   1 | 2 | 3 = training drills, p = pause   (see "Training drills" below)
// Events are one JSON line each — the same payload the pod will later send over ESP-NOW.

#ifndef SIM        // the build command can set this (-DSIM=0) without editing the file
#define SIM 1
#endif

#include <Wire.h>
#include <Adafruit_NeoPixel.h>
#if !SIM
#include <VL53L0X.h>
VL53L0X tof;
#endif

// ---- Pins (match the wiring table in docs/hardware.md) ----
const int PIN_LED = 10, PIN_SDA = 6, PIN_SCL = 7, PIN_IMU_INT = 5;
const int PIN_BEAM = 4, PIN_IR = 3, PIN_BATT = 0, PIN_TOF_SIM = 1;

// ---- Calibration knobs (tune on the real build) ----
const uint8_t BRIGHTNESS = SIM ? 255 : 40;  // full in Wokwi (sim renders dim); real build capped ~0.6 A worst case
const bool SERPENTINE = false;      // set true if your 8x8 panel snakes row-to-row
const int TOF_TRIGGER_MM = 300;     // hand closer than this = hit
const float IMPACT_G = SIM ? 2.0 : 3.5;  // |a| above this = hit (Wokwi sliders cap at ±2 g)
const int BATT_CUTOFF_MV = 3400;    // DW01 cuts at ~2.4 V, too low for matrix/regulator
const float BATT_DIVIDER = 2.0;     // R4=R5=100k
const bool BATT_MONITOR = false;    // true only if the GPIO0 divider is fitted. The first build runs Pod A from a
                                    // USB power bank with no divider, and a floating GPIO0 could trigger the sleep.
const unsigned long BEAM_GAP_MS = 5;   // beam counts as broken after this long without a burst; raise to 8-10 if you get false breaks

// ---- Drill timing knobs (all in milliseconds) ----
const unsigned long ARROW_MS     = 3000;   // drill 1: how long each arrow is shown
const unsigned long COLOR_ON_MS  = 3000;   // drill 2: how long each colour is shown
const unsigned long COLOR_OFF_MS = 1000;   // drill 2: blank pause between colours
const unsigned long GO_MIN_MS    = 2000;   // drill 3: shortest random red -> green delay
const unsigned long GO_MAX_MS    = 4000;   // drill 3: longest random red -> green delay
const unsigned long GO_HOLD_MS   = 2000;   // drill 3: how long green stays before the next round
// Drill 2 colours as 0xRRGGBB (same format px.Color() returns). Yellow: tune on real LEDs, they skew green.
const uint32_t COLORS[4]      = {0xFF0000, 0x00FF00, 0xFFFF00, 0x0000FF};
const char    *COLOR_NAMES[4] = {"red", "green", "yellow", "blue"};

Adafruit_NeoPixel px(64, PIN_LED, NEO_GRB + NEO_KHZ800);
const uint8_t MPU = 0x68;

// ---- Glyphs ----
const uint8_t ARROW_UP[8]    = {0x18,0x3C,0x7E,0xFF,0x18,0x18,0x18,0x18};
const uint8_t ARROW_DOWN[8]  = {0x18,0x18,0x18,0x18,0xFF,0x7E,0x3C,0x18};
const uint8_t ARROW_LEFT[8]  = {0x10,0x30,0x70,0xFF,0xFF,0x70,0x30,0x10};
const uint8_t ARROW_RIGHT[8] = {0x08,0x0C,0x0E,0xFF,0xFF,0x0E,0x0C,0x08};
// 3x5 digits, each row 3 bits (MSB = left)
const uint8_t DIGITS[10][5] = {
  {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},
  {7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},{7,5,7,5,7},{7,5,7,1,7}};

int idx(int x, int y) { return y * 8 + ((SERPENTINE && (y & 1)) ? 7 - x : x); }

void drawBitmap(const uint8_t *rows, uint32_t c) {
  px.clear();
  for (int y = 0; y < 8; y++)
    for (int x = 0; x < 8; x++)
      if (rows[y] & (0x80 >> x)) px.setPixelColor(idx(x, y), c);
  px.show();
}

void drawDigit(int d, int x0, uint32_t c) {
  for (int y = 0; y < 5; y++)
    for (int x = 0; x < 3; x++)
      if (DIGITS[d][y] & (4 >> x)) px.setPixelColor(idx(x0 + x, y + 1), c);
}

void drawNumber(int n, uint32_t c) {
  px.clear();
  if (n < 10) drawDigit(n, 2, c);
  else { drawDigit(n / 10, 0, c); drawDigit(n % 10, 4, c); }
  px.show();
}

void fill(uint32_t c) { px.fill(c); px.show(); }

// Returns false for an invalid glyph (e.g. "123", "foo")
bool drawGlyph(const String &g, uint32_t c) {
  if (g == "up") drawBitmap(ARROW_UP, c);
  else if (g == "down") drawBitmap(ARROW_DOWN, c);
  else if (g == "left") drawBitmap(ARROW_LEFT, c);
  else if (g == "right") drawBitmap(ARROW_RIGHT, c);
  else {
    if (g.length() < 1 || g.length() > 2) return false;
    for (char ch : g) if (!isDigit(ch)) return false;
    drawNumber(g.toInt(), c);
  }
  return true;
}

// ---- IR emitter: 38 kHz carrier, 50% duty ----
// Sim stand-in only (the red LED in Wokwi). On the real build the beam comes from Pod B
// (firmware/pod_b), which sends it in 600 us bursts so the TSOP38238 doesn't tune it out.
bool irOn = false;
void setIR(bool on) {
  irOn = on;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_IR, on ? 128 : 0);
#else
  ledcWrite(0, on ? 128 : 0);
#endif
}

// ---- Sensors ----
int readTofMm() {
#if SIM
  return map(analogRead(PIN_TOF_SIM), 0, 4095, 0, 2000);
#else
  static int last = 8190;
  // non-blocking: only read when a new continuous measurement is ready
  if (tof.readReg(VL53L0X::RESULT_INTERRUPT_STATUS) & 0x07) last = tof.readRangeContinuousMillimeters();
  return last;
#endif
}

// Read once per loop (rate not measured). If short impacts get missed, use the MPU6050 motion interrupt on PIN_IMU_INT instead.
float readG() {
  Wire.beginTransmission(MPU);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return -1;
  Wire.requestFrom(MPU, (uint8_t)6);
  if (Wire.available() < 6) return -1;
  float a[3];
  for (int i = 0; i < 3; i++) {
    uint8_t hi = Wire.read();   // high byte arrives first; read into names so the order is fixed
    uint8_t lo = Wire.read();
    a[i] = (int16_t)(hi << 8 | lo) / 2048.0;  // ±16 g range (AFS_SEL=3): 2048 LSB per g (MPU6050 datasheet)
  }
  return sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
}

// Pod B sends bursts, so the receiver output flickers; only a gap longer than BEAM_GAP_MS counts as broken.
unsigned long lastBeamSeen = 0;
bool beamBroken() {
  if (digitalRead(PIN_BEAM) == LOW) lastBeamSeen = millis();   // LOW = receiver sees the beam
  return millis() - lastBeamSeen > BEAM_GAP_MS;
}

// Used before arming a beam cue: watch the receiver for up to BEAM_GAP_MS for one burst from Pod B.
// Returns as soon as a burst is seen, so it waits the full time only when there is no beam.
bool beamPresent() {
  unsigned long t0 = millis();
  while (millis() - t0 <= BEAM_GAP_MS)
    if (digitalRead(PIN_BEAM) == LOW) return true;
  return false;
}

int battMv() {
#if SIM
  return 4000;
#else
  return analogReadMilliVolts(PIN_BATT) * BATT_DIVIDER;
#endif
}

// ---- Cue state ----
bool cueActive = false, useT = false, useI = false, useB = false;
unsigned long cueStart = 0, cueTimeout = 0;
String cueGlyph;

// Stop a running cue without reporting a result (a drill, "test", "pause" or "clear" takes over the matrix).
void cancelCue() {
  if (!cueActive) return;
  cueActive = false;
  setIR(false);
}

void endCue(const char *event, unsigned long rt) {
  cueActive = false;
  Serial.printf("{\"event\":\"%s\",\"glyph\":\"%s\",\"rt_ms\":%lu}\n", event, cueGlyph.c_str(), rt);
  if (useB) setIR(false);
  fill(strcmp(event, "timeout") == 0 ? px.Color(255, 0, 0) : px.Color(0, 255, 0));
  delay(200);
  px.clear(); px.show();
}

// ---- Training drills: type 1, 2 or 3 in the Serial Monitor, p to pause ----
// All drills are non-blocking (millis() timers, no delay()), so the pod keeps reading serial input
// the whole time and you can switch drills or pause instantly.
//   1 = ARROW drill:  shows an arrow (up / right / down / left) and switches to a new random
//                     direction every 3 s — never the same arrow twice in a row, so the player
//                     has to read it every time.
//   2 = COLOUR drill: the whole matrix lights RED for 3 s, goes blank for 1 s, then GREEN 3 s,
//                     blank 1 s, YELLOW 3 s, blank 1 s, BLUE 3 s, blank 1 s, and loops.
//   3 = SPRINT START: matrix goes RED ("set"), waits a RANDOM 2-4 s so the player can't guess
//                     the timing, then flips GREEN ("go"). Green holds 2 s, then a new round
//                     starts on red with a new random delay. Each GO is logged with its delay.
// Every drill runs until you type p (or pause / 0). Typing another number switches drill.

// The drill timings and colours are in the calibration block at the top of this file.

const char *ARROWS[4] = {"up", "right", "down", "left"};

int drillMode = 0;                // 0 = paused, 1 / 2 / 3 = that drill is running
int drillStep = 0;                // where we are inside the drill (which arrow / colour / red-or-green)
unsigned long drillNextAt = 0;    // millis() time of the next change
unsigned long goDelay = 0;        // drill 3: the random delay picked for this round

void startDrill(int m) {
  drillMode = m;
  drillStep = -1;                 // -1 so the first runDrill() call shows step 0
  drillNextAt = millis();         // show the first frame right away
  cancelCue();                    // a drill takes over the matrix, cancel any cue
  Serial.printf("{\"ok\":\"drill\",\"drill\":%d}\n", m);
}

void stopDrill() {
  cancelCue();                    // pause clears the matrix, so a running cue must not report later
  drillMode = 0;
  px.clear(); px.show();
  Serial.println("{\"ok\":\"pause\"}");
}

// Called every loop(). Returns immediately until it's time for the next change.
void runDrill() {
  if (drillMode == 0 || (long)(millis() - drillNextAt) < 0) return;  // overflow-safe time check
  unsigned long now = millis();

  if (drillMode == 1) {                       // ---- ARROW drill ----
    int a;
    do a = random(4); while (a == drillStep); // pick a new direction, never repeat the last one
    drillStep = a;
    drawGlyph(ARROWS[a], px.Color(0, 255, 255));  // cyan: white is invisible in Wokwi
    Serial.printf("{\"event\":\"arrow\",\"dir\":\"%s\"}\n", ARROWS[a]);
    drillNextAt = now + ARROW_MS;
  }
  else if (drillMode == 2) {                  // ---- COLOUR drill ----
    // 8 steps per loop: even steps = colour ON, odd steps = blank gap. Colour index = step / 2.
    drillStep = (drillStep + 1) % 8;
    if (drillStep % 2 == 0) {
      fill(COLORS[drillStep / 2]);
      Serial.printf("{\"event\":\"color\",\"color\":\"%s\"}\n", COLOR_NAMES[drillStep / 2]);
      drillNextAt = now + COLOR_ON_MS;
    } else {
      px.clear(); px.show();
      drillNextAt = now + COLOR_OFF_MS;
    }
  }
  else if (drillMode == 3) {                  // ---- SPRINT START ----
    drillStep = (drillStep + 1) % 2;          // 0 = red (set), 1 = green (go)
    if (drillStep == 0) {
      goDelay = random(GO_MIN_MS, GO_MAX_MS + 1);   // random 2000-4000 ms (ESP32 hardware RNG)
      fill(px.Color(255, 0, 0));
      Serial.println("{\"event\":\"set\"}");
      drillNextAt = now + goDelay;
    } else {
      fill(px.Color(0, 255, 0));
      Serial.printf("{\"event\":\"go\",\"delay_ms\":%lu}\n", goDelay);
      drillNextAt = now + GO_HOLD_MS;
    }
  }
}

// ---- Commands ----
String tok[8];
int split(const String &s) {
  int n = 0, i = 0;
  while (i < (int)s.length() && n < 8) {
    while (i < (int)s.length() && s[i] == ' ') i++;
    int j = s.indexOf(' ', i);
    if (j < 0) j = s.length();
    if (j > i) tok[n++] = s.substring(i, j);
    i = j;
  }
  return n;
}

bool parseRGB(int at, uint32_t &c) {
  int v[3];
  for (int k = 0; k < 3; k++) {
    if (tok[at + k].length() == 0) return false;
    for (char ch : tok[at + k]) if (!isDigit(ch)) return false;
    v[k] = tok[at + k].toInt();
    if (v[k] > 255) return false;
  }
  c = px.Color(v[0], v[1], v[2]);
  return true;
}

void runTest() {
  const char *seq[] = {"up", "right", "down", "left", "7", "42", "99"};
  for (auto g : seq) { drawGlyph(g, px.Color(0, 255, 0)); delay(600); }  // green: white is invisible in Wokwi
  fill(px.Color(0, 0, 255)); delay(600);
  px.clear(); px.show();
  Serial.println("{\"ok\":\"test\"}");
}

void handle(String line) {
  line.trim();
  line.toLowerCase();
  for (auto &t : tok) t = "";
  int n = split(line);
  if (n == 0) return;
  String cmd = tok[0];
  uint32_t c;

  if (cmd == "test") { cancelCue(); drillMode = 0; runTest(); }   // runTest() blocks ~4.8 s, a cue left running would misreport
  else if (cmd == "clear") { cancelCue(); drillMode = 0; px.clear(); px.show(); Serial.println("{\"ok\":\"clear\"}"); }
  else if (cmd == "status")
    Serial.printf("{\"tof_mm\":%d,\"g\":%.2f,\"beam\":%d,\"batt_mv\":%d,\"ir\":%d}\n",
                  readTofMm(), readG(), beamBroken(), battMv(), irOn);
  else if (cmd == "ir" && (tok[1] == "on" || tok[1] == "off")) {
    setIR(tok[1] == "on");
    Serial.printf("{\"ok\":\"ir\",\"ir\":%d}\n", irOn);
  }
  else if (cmd == "show") {
    if (n != 5 || !parseRGB(2, c)) { Serial.println("{\"err\":\"args\"}"); return; }
    if (!drawGlyph(tok[1], c)) { Serial.println("{\"err\":\"glyph\"}"); return; }
    cancelCue(); drillMode = 0;   // the glyph stays up: no old cue result, no next drill step over it
    Serial.println("{\"ok\":\"show\"}");
  }
  else if (cmd == "cue") {
    if (n != 7 || !parseRGB(2, c)) { Serial.println("{\"err\":\"args\"}"); return; }
    // Check everything in local variables first, so a rejected command cannot change a cue that is already running.
    String m = tok[5];
    bool t = m.indexOf('t') >= 0, i = m.indexOf('i') >= 0, b = m.indexOf('b') >= 0;
    long to = tok[6].toInt();
    if (!(t || i || b) || to <= 0) { Serial.println("{\"err\":\"args\"}"); return; }
    // No beam at the start (Pod B off or not aimed) would read as an instant break, so refuse to start.
    if (b && !beamPresent()) { Serial.println("{\"err\":\"beam\"}"); return; }
    if (!drawGlyph(tok[1], c)) { Serial.println("{\"err\":\"glyph\"}"); return; }
    useT = t; useI = i; useB = b;
    cueGlyph = tok[1];
    cueTimeout = to;
    setIR(useB);     // sim stand-in LED: on for a beam cue, off otherwise
    lastBeamSeen = millis();   // start the gap window now; a stale timestamp would read as an instant break
    cueStart = millis();
    cueActive = true;
    drillMode = 0;   // a cue takes over the matrix, stop any drill
    Serial.printf("{\"ok\":\"cue\",\"glyph\":\"%s\"}\n", cueGlyph.c_str());
  }
  else if (cmd == "1" || cmd == "2" || cmd == "3") startDrill(cmd.toInt());
  else if (cmd == "p" || cmd == "pause" || cmd == "0") stopDrill();
  else Serial.println("{\"err\":\"cmd\"}");
}

void setup() {
  Serial.begin(115200);
  delay(300);
  px.begin();
  px.setBrightness(BRIGHTNESS);
  px.clear(); px.show();

  pinMode(PIN_BEAM, INPUT);
  pinMode(PIN_IMU_INT, INPUT);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_IR, 38000, 8);
#else
  ledcSetup(0, 38000, 8);
  ledcAttachPin(PIN_IR, 0);
#endif
  setIR(false);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);
  Wire.beginTransmission(MPU); Wire.write(0x6B); Wire.write(0x00); Wire.endTransmission();  // wake
  Wire.beginTransmission(MPU); Wire.write(0x1C); Wire.write(0x18); Wire.endTransmission();  // ±16 g
  if (readG() < 0) Serial.println("{\"err\":\"imu\"}");

#if !SIM
  tof.setTimeout(100);
  if (!tof.init()) Serial.println("{\"err\":\"tof\"}");
  tof.startContinuous();
#endif

  Serial.println("{\"ok\":\"boot\",\"fw\":\"pod-v0\"}");
}

String buf;
void loop() {
  beamBroken();   // poll every loop so lastBeamSeen stays fresh for "status" between cues

  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\n' || ch == '\r') { if (buf.length()) handle(buf); buf = ""; }
    else if (buf.length() < 64) buf += ch;   // characters past 64 are dropped, so a longer line is truncated
  }

  runDrill();   // advances drill 1 / 2 / 3 when one is running

  if (cueActive) {
    unsigned long rt = millis() - cueStart;
    if (useT && readTofMm() < TOF_TRIGGER_MM) endCue("tof", rt);
    else if (useI && readG() > IMPACT_G) endCue("impact", rt);
    else if (useB && beamBroken()) endCue("beam", rt);
    else if (rt >= cueTimeout) endCue("timeout", rt);
  }

#if !SIM
  static unsigned long lastBatt = 0;
  if (BATT_MONITOR && millis() - lastBatt > 10000) {
    lastBatt = millis();
    int mv = battMv();
    if (mv > 1000 && mv < BATT_CUTOFF_MV) {  // >1 V guard: no cell / USB-only reads ~0
      Serial.printf("{\"event\":\"lowbatt\",\"batt_mv\":%d}\n", mv);
      setIR(false);
      fill(px.Color(255, 0, 0)); delay(1000);
      px.clear(); px.show();
      esp_deep_sleep_start();
    }
  }
#endif
}
