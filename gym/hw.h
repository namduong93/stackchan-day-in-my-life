// Stack-chan body hardware for the scenes firmware (robot only, not the Mac preview).
// Register map and wiring from M5Stack's MIT-licensed StackChan-BSP (github.com/m5stack/StackChan-BSP):
//  - PY32 I/O expander, I2C 0x6F on the internal bus: pin 0 = servo power (VM EN), pin 13 = 12 RGB LEDs
//    (LED count 0x24, RGB565 little-endian from 0x30 + 2*i, bit 6 of 0x24 = show)
//  - SCS0009 servos on UART1 1 Mbps, TX 6 / RX 7: id 1 yaw, id 2 pitch, 1 step = 0.3125 deg
//  - Si12T head touch, I2C 0x68: 3 zones, 2 bits each in register 0x10
#pragma once
#include <M5Unified.h>
#include <Preferences.h>
#include "src/ftservo/SCSCL.h"

namespace hw {
static const uint8_t PY32 = 0x6F, SI12T = 0x68;
static const uint32_t I2C_HZ = 100000;
static bool py32 = false, touchOk = false, servoOk = false;
static SCSCL bus;
static int zero[3] = {0, 375, 729};       // per-unit zero positions (stock firmware keeps them in NVS "servo")

static uint8_t rd(uint8_t a, uint8_t r) { return M5.In_I2C.readRegister8(a, r, I2C_HZ); }
static void wr(uint8_t a, uint8_t r, uint8_t v) { M5.In_I2C.writeRegister8(a, r, v, I2C_HZ); }
static void setBit(uint8_t r, uint8_t b, bool on) { const uint8_t v = rd(PY32, r); wr(PY32, r, on ? (v | (1 << b)) : (v & ~(1 << b))); }
static void pinOut(uint8_t pin, bool pushPull) {   // output with pull-up (pins 0-7 in the _L registers, 8-13 in _H)
  const uint8_t o = pin < 8 ? 0 : 1, b = pin & 7;
  setBit(0x0B + o, b, false); setBit(0x09 + o, b, true); setBit(0x03 + o, b, true);
  if (pushPull) setBit(0x13 + o, b, false);
}
static void pinWrite(uint8_t pin, bool v) { setBit(pin < 8 ? 0x05 : 0x06, pin & 7, v); }

// ---------------------------------------------------------------- LEDs (kept dim: it's an office)
static void leds(uint8_t r, uint8_t g, uint8_t b) {
  if (!py32) return;
  const uint16_t c = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
  uint8_t d[24];
  for (int i = 0; i < 12; i++) { d[i * 2] = c & 0xFF; d[i * 2 + 1] = c >> 8; }
  M5.In_I2C.writeRegister(PY32, 0x30, d, 24, I2C_HZ);
  wr(PY32, 0x24, rd(PY32, 0x24) | 0x40);
}

// ---------------------------------------------------------------- head
// Angles in degrees. Yaw: + = robot's right. Pitch: 0 = level-ish, + = up. Kept inside a safe range.
static int curYaw = 0, curPitch = 10;
static uint32_t lastMove = 0;
static bool torqueOn = false;
static bool vmOn = false;                         // servo power (PY32 pin 0): only on while the head moves
static void servoPower(bool on) {                 // off when still: powered idle servos whine ("reeee"), worst on USB
  if (!py32 || on == vmOn) return;
  pinWrite(0, on); vmOn = on;
  if (on) delay(250);                             // let the servos boot before the first command
}
struct Key { int8_t yaw, pitch; uint16_t ms; };
static Key keys[16];
static int nKeys = 0, keyAt = 0;
static uint32_t keyStart = 0;

static void servoTo(int yaw, int pitch, int ms) {
  if (!servoOk) return;
  servoPower(true);
  yaw = yaw < -80 ? -80 : (yaw > 80 ? 80 : yaw);
  pitch = pitch < 0 ? 0 : (pitch > 45 ? 45 : pitch);
  auto pos = [](int id, int deg) { int p = zero[id] + deg * 16 / 5; return p < 0 ? 0 : (p > 1000 ? 1000 : p); };
  bus.WritePos(1, pos(1, yaw), ms, 0);
  bus.WritePos(2, pos(2, pitch), ms, 0);
  curYaw = yaw; curPitch = pitch; lastMove = millis(); torqueOn = true;
}
static void look(int yaw, int pitch, int ms = 300) { nKeys = 0; servoTo(yaw, pitch, ms); }
static void play(const Key* k, int n) {           // a gesture: keyframes played one after another
  nKeys = n > 16 ? 16 : n; for (int i = 0; i < nKeys; i++) keys[i] = k[i];
  keyAt = 0; keyStart = millis(); servoTo(keys[0].yaw, keys[0].pitch, keys[0].ms);
}
enum Gesture { G_CENTER, G_NOD, G_SHAKE, G_LOOKAROUND, G_TILT, G_DROOP, G_ASIDE, G_JOLT, G_BOUNCE };
static void gesture(int g) {
  static const Key center[] = {{0, 10, 400}};
  static const Key nod[] = {{0, 28, 220}, {0, 6, 220}, {0, 26, 200}, {0, 10, 250}};
  static const Key shake[] = {{-22, 12, 160}, {22, 12, 200}, {-18, 12, 200}, {14, 12, 180}, {0, 10, 200}};
  static const Key around[] = {{-35, 14, 600}, {-35, 14, 500}, {35, 18, 900}, {35, 18, 500}, {0, 10, 600}};
  static const Key tilt[] = {{18, 22, 350}, {18, 22, 900}, {0, 10, 400}};
  static const Key droop[] = {{0, 3, 1400}, {0, 0, 1200}, {0, 22, 150}, {0, 10, 500}};
  static const Key aside[] = {{-30, 6, 700}, {-30, 6, 1800}, {0, 10, 700}};
  static const Key jolt[] = {{14, 4, 120}, {-6, 16, 200}, {0, 10, 400}};
  static const Key bounce[] = {{0, 24, 180}, {0, 10, 180}, {0, 24, 180}, {0, 10, 180}, {0, 24, 180}, {0, 10, 200}};
  switch (g) {
    case G_NOD: play(nod, 4); break;
    case G_SHAKE: play(shake, 5); break;
    case G_LOOKAROUND: play(around, 5); break;
    case G_TILT: play(tilt, 3); break;
    case G_DROOP: play(droop, 4); break;
    case G_ASIDE: play(aside, 3); break;
    case G_JOLT: play(jolt, 3); break;
    case G_BOUNCE: play(bounce, 6); break;
    default: play(center, 1);
  }
}
static void headUpdate() {
  const uint32_t now = millis();
  if (nKeys && now - keyStart >= keys[keyAt].ms) {
    if (++keyAt < nKeys) { keyStart = now; servoTo(keys[keyAt].yaw, keys[keyAt].pitch, keys[keyAt].ms); }
    else nKeys = 0;
  }
  if (servoOk && torqueOn && !nKeys && now - lastMove > 1500) {   // let go when still: quiet, no buzzing
    bus.EnableTorque(1, 0); bus.EnableTorque(2, 0); torqueOn = false;
    servoPower(false);
  }
}

// ---------------------------------------------------------------- head touch
static bool touched() {
  if (!touchOk) return false;
  return (rd(SI12T, 0x10) & 0x3F) != 0;
}

static void begin() {
  for (uint32_t t0 = millis(); millis() - t0 < 1500; delay(150)) {   // the PY32 boots slowly
    const uint8_t v = rd(PY32, 0x02);
    if (v != 0 && v != 0xFF) { py32 = true; break; }
  }
  if (py32) {
    pinOut(0, false); pinWrite(0, false);          // servo power off until the head moves
    pinOut(13, true);                              // LED data pin
    wr(PY32, 0x24, 12);
    delay(50); leds(0, 0, 0);
  }
  Preferences p;                                   // the calibrated zero, if the stock firmware saved one
  if (p.begin("servo", true)) {
    const int z1 = p.getInt("zero_pos_1", -1), z2 = p.getInt("zero_pos_2", -1);
    if (z1 >= 0 && z1 <= 1000) zero[1] = z1;
    if (z2 >= 0 && z2 <= 1000) zero[2] = z2;
    p.end();
  }
  if (py32) {
    delay(200);
    servoOk = bus.begin(UART_NUM_1, 1000000, 6, 7);
  }
  // Si12T: all zones on, reset + calibrate, then sensitivity (low type, level 3)
  const uint8_t v = rd(SI12T, 0x09);
  (void)v;
  for (uint8_t r = 0x0A; r <= 0x0F; r++) wr(SI12T, r, 0x00);
  wr(SI12T, 0x09, 0x0F); wr(SI12T, 0x09, 0x07);
  wr(SI12T, 0x08, 0x22);
  for (uint8_t r = 0x02; r <= 0x07; r++) wr(SI12T, r, 0x33);
  wr(SI12T, 0x09, 0x03);                           // awake
  touchOk = rd(SI12T, 0x08) == 0x22;
  esp_rom_printf("GYM hw py32=%d servo=%d touch=%d zero=%d/%d\n", py32, servoOk, touchOk, zero[1], zero[2]);
}
}  // namespace hw
