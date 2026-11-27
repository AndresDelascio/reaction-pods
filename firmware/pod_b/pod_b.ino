// Pod B: IR beam sender (ESP32-C3 SuperMini)
// Sends 38 kHz infrared in 600 us bursts with 600 us gaps.
// Bursts (not a steady carrier) keep the TSOP38238 receiver from tuning the beam out.
// Wiring: GPIO3 -> 1 kOhm -> PN2222 base. IR LED + 4 x 10 Ohm from the 5V pin to the collector.

const int PIN_IR = 3;
const int PIN_LED = 8;          // SuperMini onboard blue LED (on when LOW)
const int BURST_US = 600;       // calibration knob: try 400-1000 if the beam is unreliable

void irOn(bool on) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_IR, on ? 128 : 0);
#else
  ledcWrite(0, on ? 128 : 0);
#endif
}

void setup() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_IR, 38000, 8);
#else
  ledcSetup(0, 38000, 8);
  ledcAttachPin(PIN_IR, 0);
#endif
  pinMode(PIN_LED, OUTPUT);
}

void loop() {
  irOn(true);  delayMicroseconds(BURST_US);
  irOn(false); delayMicroseconds(BURST_US);
  digitalWrite(PIN_LED, (millis() / 1000) % 2);   // slow blink = beam pod is running
}
