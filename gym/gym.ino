// Stack-chan "day in the life" pixel scenes (gym, bus 378, ...). Lives in the spare OTA slot (ota_0).
// Scenes play one after another. Tap = skip, double-tap = sleep, hold = fast-forward 4x, hold 10 s = back to Stack-chan.
// Phone remote over Bluetooth LE (android/ app): next, back, pick a scene, fast, sleep/wake; it mirrors the scene and
// shows the battery. Only a phone paired with the 6-digit code shown on this screen can send commands. No Wi-Fi.
// Idle mode: no touch for 40 min -> 8:00-22:59 Sydney time the "office" scene (him coding) loops; 23:00-7:59 the
// "night" scene (him asleep) loops, screen dimmed. It switches over at 23:00 / 8:00, and the next touch wakes it.
// Time comes from the PCF8563 clock chip (UTC, set by the stock firmware over the internet). No valid time -> night.
// The night scene is never picked by the shuffle; it only plays while idle.
// All drawing lives in scenes.h, shared with the Mac preview (host/preview_host.cpp + render_preview.py).
#include <M5Unified.h>
#include <esp_ota_ops.h>
#include <esp_rom_sys.h>
#include "scenes.h"
#include <time.h>
#include <sys/time.h>
#include "hw.h"
#include "cam.h"

#include <string.h>
#include <BLE.h>

#ifndef GYM_ROTATION
#define GYM_ROTATION 0  // Stack-chan's screen: rotation 0 = 320x240 the right way up
#endif

static M5Canvas canvas(&M5.Display);

struct CanvasGfx : Gfx {
  void setF(Font f) {
    switch (f) {
      case F_SMALL: canvas.setFont(&fonts::Font0); canvas.setTextSize(1); break;
      case F_TINY: canvas.setFont(&fonts::TomThumb); canvas.setTextSize(1); break;
      case F_BIG: canvas.setFont(&fonts::Font8x8C64); canvas.setTextSize(2); break;
      case F_HINT: canvas.setFont(&fonts::Font8x8C64); canvas.setTextSize(1); break;
    }
  }
  void fillRect(int x, int y, int w, int h, uint16_t c) override { canvas.fillRect(x, y, w, h, c); }
  void text(const char* s, int x, int y, uint16_t c, Font f) override {
    setF(f);
    canvas.setTextColor(c);
    canvas.setTextDatum(top_left);
    canvas.drawString(s, x, y);
  }
  int textWidth(const char* s, Font f) override { setF(f); return canvas.textWidth(s); }
};
static CanvasGfx gfx;

static void backToStackchan() {
  canvas.fillScreen(TFT_BLACK);
  gfx.text("Back to Stack-chan...", 24, 112, C_TEXT, F_BIG);
  canvas.pushSprite(0, 0);
  const esp_partition_t* running = esp_ota_get_running_partition();
  const esp_partition_t* other = esp_ota_get_next_update_partition(running);
  if (other && esp_ota_set_boot_partition(other) == ESP_OK) {
    delay(800);
    esp_restart();
  }
  gfx.text("switch failed :(", 24, 140, C_TEXT, F_BIG);
  canvas.pushSprite(0, 0);
  delay(2000);
}

static const uint32_t IDLE_MS = 40UL * 60UL * 1000UL;   // no touch for this long -> sleep
static uint8_t BRIGHT = 150; static const uint8_t BRIGHT_SLEEP = 115;   // backlight while awake / asleep (the night scene is already dark)
static int sleepScene = -1;                              // index of "night" in SCENES[], found in setup()
static int codeScene = -1;                               // index of "office": what idle shows in the daytime
static bool clockOK = false;                             // the RTC had a sane time at boot

// RTC (UTC) -> system clock, then Sydney local time with daylight saving.
static void clockBegin() {
  const auto dt = M5.Rtc.getDateTime();
  if (dt.date.year >= 2025 && dt.date.year < 2100) {
    struct tm tm = {};
    tm.tm_year = dt.date.year - 1900; tm.tm_mon = dt.date.month - 1; tm.tm_mday = dt.date.date;
    tm.tm_hour = dt.time.hours; tm.tm_min = dt.time.minutes; tm.tm_sec = dt.time.seconds;
    setenv("TZ", "UTC0", 1); tzset();
    struct timeval tv = {mktime(&tm), 0};
    settimeofday(&tv, nullptr);
    clockOK = true;
  }
  setenv("TZ", "AEST-10AEDT,M10.1.0,M4.1.0/3", 1); tzset();
  time_t now = time(nullptr); struct tm lt; localtime_r(&now, &lt);
  esp_rom_printf("GYM clock ok=%d local %04d-%02d-%02d %02d:%02d\n", clockOK, lt.tm_year + 1900, lt.tm_mon + 1,
                 lt.tm_mday, lt.tm_hour, lt.tm_min);
}

// What idle should show right now: coding 8:00-22:59, asleep otherwise (or when the time is unknown).
static int idleScene() {
  if (!clockOK || codeScene < 0) return sleepScene;
  time_t now = time(nullptr); struct tm lt; localtime_r(&now, &lt);
  return (lt.tm_hour >= 8 && lt.tm_hour < 23) ? codeScene : sleepScene;
}

// Smart shuffle: a scene that just played sits out for the next NUM_SCENES/2 picks, and among the rest the
// ones that haven't shown for longest are more likely (weight = rounds since last shown, squared). Random, no
// quick repeats, and nothing gets forgotten. The sleep scene is never picked here.
static int nextScene(int current) {
  static uint32_t round = 0;
  static uint32_t lastShown[NUM_SCENES];
  static bool init = false;
  if (!init) { for (int i = 0; i < NUM_SCENES; i++) lastShown[i] = 0; init = true; round = NUM_SCENES; }
  if (current >= 0) lastShown[current] = round;
  round++;
  const uint32_t rest = NUM_SCENES / 2;
  uint32_t w[NUM_SCENES], total = 0;
  for (int i = 0; i < NUM_SCENES; i++) {
    const uint32_t age = round - lastShown[i];
    w[i] = (i == current || i == sleepScene || age <= rest) ? 0 : age * age;
    total += w[i];
  }
  if (total == 0) {
    int n = (current + 1) % NUM_SCENES;
    if (n == sleepScene) n = (n + 1) % NUM_SCENES;
    return n;
  }
  uint32_t r = esp_random() % total;
  for (int i = 0; i < NUM_SCENES; i++) { if (r < w[i]) return i; r -= w[i]; }
  return 0;
}

// ---------------------------------------------------------------- phone remote (Bluetooth LE, no Wi-Fi)
// One service, two characteristics, both need an authenticated (passkey) bond:
//   CMD   (write)        'n' next, 'b' back, 'p' i play, 'f'/'F' fast on/off, 's' sleep, 'w' wake, 'r' i reaction,
//                        'h' yaw pitch (int8 deg) look, 'g' i head gesture, 'l' r g b LEDs, 'B' v brightness, 'm' text message,
//                        'c' 1/0 camera on/off
//   CAM   (notify)       JPEG frames in chunks: frame id, chunk index, chunk count, 0, data
//   STATE (read/notify)  ver 2, scene, flags (1 fast, 2 sleeping, 4 charging), battery %, ms (u32), len (u32),
//                        reaction (255 none; then ms/len are the reaction's), head pats (counter), brightness, 0
static const BLEUUID SVC_UUID("eafec97c-c93d-4653-9b71-50fdc9fa6287");
static const BLEUUID CMD_UUID("bdd6ec4d-25a7-48a6-978e-a886588a8caf");
static const BLEUUID STATE_UUID("7bf82a51-669a-429d-a2ab-7e478ed2d183");
static const BLEUUID CAM_UUID("a9c1b616-15fd-4ef6-9113-761c344fccbf");   // camera JPEG chunks (notify)
static BLECharacteristic stateChr, camChr;
static volatile uint16_t bleMtu = 23;
struct Cmd { uint8_t n; uint8_t d[63]; };
static QueueHandle_t cmdQ;                    // BLE task -> loop()
static volatile uint32_t pairCode = 0;        // non-zero while a phone is pairing: shown on screen
static volatile bool phoneOn = false;

static void startRemote() {
  cmdQ = xQueueCreate(16, sizeof(Cmd));
  if (!BLE.begin("Stack-chan Day")) { esp_rom_printf("GYM ble init failed\n"); return; }
  BLESecurity sec = BLE.getSecurity();
  sec.setIOCapability(BLEIOCapability::DisplayOnly);   // we show a code, the phone types it
  sec.setAuthenticationMode(true, true, true);          // bond, MITM, LE Secure Connections
  sec.setRandomPassKey();
  sec.regenPassKeyOnConnect(true);                      // a new code for every pairing
  sec.setForceAuthentication(true);
  sec.onPassKeyDisplay([](const BLEConnInfo&, uint32_t key) { pairCode = key ? key : 1; });
  sec.onAuthenticationComplete([](const BLEConnInfo&, bool ok) { pairCode = 0; esp_rom_printf("GYM pair %s\n", ok ? "ok" : "failed"); });

  BLEServer server = BLE.createServer();
  server.onConnect([](BLEServer, const BLEConnInfo&) { phoneOn = true; });
  server.onMtuChanged([](BLEServer&, const BLEConnInfo&, uint16_t mtu) { bleMtu = mtu; });
  server.onDisconnect([](BLEServer, const BLEConnInfo&, uint8_t) {
    phoneOn = false; pairCode = 0;
    Cmd c = {1, {'F'}}; xQueueSend(cmdQ, &c, 0);       // fast-forward and camera off when the phone goes away
    Cmd c2 = {2, {'c', 0}}; xQueueSend(cmdQ, &c2, 0);
    bleMtu = 23;
    BLE.startAdvertising();
  });
  BLEService svc = server.createService(SVC_UUID);
  BLECharacteristic cmd = svc.createCharacteristic(CMD_UUID, BLEProperty::Write | BLEProperty::WriteNR,
                                                   BLEPermission::WriteAuthenticated);
  cmd.onWrite([](BLECharacteristic& chr, const BLEConnInfo& conn) {
    if (!conn.isAuthenticated()) return;                // belt and braces: paired phones only
    size_t n = 0;
    const uint8_t* d = chr.getValue(&n);
    if (!d || n == 0) return;
    Cmd c; c.n = n > sizeof c.d ? sizeof c.d : n; memcpy(c.d, d, c.n);
    xQueueSend(cmdQ, &c, 0);
  });
  stateChr = svc.createCharacteristic(STATE_UUID, BLEProperty::Read | BLEProperty::Notify, BLEPermission::ReadAuthenticated);
  camChr = svc.createCharacteristic(CAM_UUID, BLEProperty::Notify, BLEPermission::ReadAuthenticated);
  server.start();
  BLEAdvertising adv = BLE.getAdvertising();
  adv.addServiceUUID(SVC_UUID);
  adv.start();
  esp_rom_printf("GYM ble ready\n");
}

struct __attribute__((packed)) RemoteState { uint8_t ver, scene, flags, battery; uint32_t ms, len; uint8_t react, pats, bright, pad; };

// a message from the phone: speech bubble across the top of the screen
static char message[64] = "";
static uint32_t messageUntil = 0;
static void drawMessage() {
  if (!message[0] || millis() > messageUntil) return;
  char line[3][20] = {"", "", ""};
  int ln = 0, col = 0;
  for (const char* w = message; *w && ln < 3;) {            // word wrap, 18 chars a line
    while (*w == ' ') w++;
    int len = 0; while (w[len] && w[len] != ' ') len++;
    if (len > 18) len = 18;
    if (col && col + 1 + len > 18) { ln++; col = 0; if (ln >= 3) break; }
    if (col) line[ln][col++] = ' ';
    memcpy(line[ln] + col, w, len); col += len; line[ln][col] = 0; w += len;
  }
  const int rows = (col || ln == 0) ? ln + 1 : ln, h = 14 + rows * 20;
  canvas.fillRoundRect(8, 8, 304, h, 10, TFT_WHITE);
  canvas.drawRoundRect(8, 8, 304, h, 10, TFT_BLACK);
  canvas.fillTriangle(40, 8 + h - 1, 56, 8 + h - 1, 38, 8 + h + 12, TFT_WHITE);
  for (int i = 0; i < rows && i < 3; i++) gfx.text(line[i], 18, 16 + i * 20, C_OUT, F_BIG);
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  // Speaker off. These scenes are silent, but the AW88298 amp can be left on by the stock firmware with no sound
  // going in, and then it buzzes ("re re re"), loudest on the charger. Power it down and hold it in reset (AW9523 P0_2).
  { const uint8_t pd[2] = {0x40, 0x01}; M5.In_I2C.writeRegister(0x36, 0x04, pd, 2, 400000); }   // PWDN=1
  M5.In_I2C.bitOff(0x58, 0x02, 0x04, 400000);
  M5.Display.setRotation(GYM_ROTATION);
  M5.Display.setBrightness(BRIGHT);
  for (int i = 0; i < NUM_SCENES; i++) {
    if (strcmp(SCENES[i].name, "night") == 0) sleepScene = i;
    if (strcmp(SCENES[i].name, "office") == 0) codeScene = i;
  }
  clockBegin();
  canvas.setPsram(true);
  canvas.setColorDepth(16);
  canvas.createSprite(320, 240);
  esp_rom_printf("GYM scenes=%d sleep=%d rot=%d w=%d h=%d\n", NUM_SCENES, sleepScene, GYM_ROTATION,
                 (int)M5.Display.width(), (int)M5.Display.height());
  hw::begin();                            // the head only moves when the phone's Head tab asks
  startRemote();
}

void loop() {
  static int scene = nextScene(-1);
  static const uint32_t HOLD_MS = 10000;  // long press to boot stock Stack-chan
  static const uint32_t FAST_MS = 600;    // held longer than a tap: fast-forward the scene
  static uint32_t sceneT = 0, lastFrame = millis(), pressStart = 0, lastTouch = millis();  // sceneT: scene clock (runs 4x when fast)
  static bool pressing = false, longFired = false, sleeping = false, phoneFast = false;
  static bool forceNight = false;         // the phone picked "night": stay asleep whatever the time
  static uint32_t lastClock = 0;
  static int history[12], histN = 0;      // scenes played before this one, for "back"
  static uint8_t battery = 0, charging = 0;
  static uint32_t lastBatt = 0, lastNotify = 0;
  static int react = -1;                  // a reaction playing over the scene (scene time waits)
  static uint32_t reactT = 0, lastPat = 0;
  static uint8_t pats = 0, ledR = 0, ledG = 0, ledB = 0;
  static bool wasTouched = false;
  const uint32_t now = millis();
  bool skip = false, sleepNow = false, wakeNow = false, back = false;
  int pick = -1;

  M5.update();
  int holdPct = 0;
  if (M5.Touch.getDetail().isPressed()) {
    lastTouch = now;
    if (!pressing) { pressing = true; pressStart = now; longFired = false; }
    const uint32_t held = now - pressStart;
    holdPct = held >= HOLD_MS ? 100 : (int)(held * 100 / HOLD_MS);
    if (held >= HOLD_MS && !longFired) { longFired = true; backToStackchan(); }
  } else if (pressing) {
    pressing = false;
    if (!longFired && now - pressStart < 600) {             // tap = next scene, double-tap = sleep now
      static uint32_t lastTap = 0;
      if (!sleeping && now - lastTap < 450) sleepNow = true; else skip = true;
      lastTap = sleeping ? 0 : now;                         // a tap that wakes him never counts
    }
  }

  auto startReact = [&](int i) {
    react = i; reactT = 0;                                  // face only: no head move, LEDs stay as they are
    esp_rom_printf("GYM react -> %s\n", REACTS[i].name);
  };
  // head pat: a happy reaction (and the phone hears about it)
  const bool t = (now % 60) < 20 ? hw::touched() : wasTouched;
  if (t && !wasTouched && now - lastPat > 1200) {
    static const int happy[] = {5, 7, 1, 0, 6};
    lastPat = now; pats++; lastTouch = now;
    startReact(happy[esp_random() % 5]);
  }
  wasTouched = t;

  Cmd c;                                                    // commands from the phone
  while (cmdQ && xQueueReceive(cmdQ, &c, 0) == pdTRUE) {
    if (c.n == 0) continue;
    const char k = (char)c.d[0];
    const int a = c.n > 1 ? c.d[1] : -1;
    lastTouch = now;                                        // the phone counts as a touch for the idle timer
    if (k == 'n') { if (react >= 0) react = -1; else if (sleeping) wakeNow = true; else skip = true; }
    else if (k == 'b') { if (react >= 0) react = -1; else if (sleeping) wakeNow = true; else back = true; }
    else if (k == 'p') { if (a >= 0 && a < NUM_SCENES) pick = a; react = -1; }
    else if (k == 'r') { if (a >= 0 && a < NUM_REACTS) startReact(a); }
    else if (k == 'h' && c.n >= 3) hw::look((int8_t)c.d[1], (int8_t)c.d[2], 250);
    else if (k == 'g' && a >= 0) hw::gesture(a);
    else if (k == 'l' && c.n >= 4) { ledR = c.d[1]; ledG = c.d[2]; ledB = c.d[3]; hw::leds(ledR, ledG, ledB); }
    else if (k == 'c') { if (a == 1) cam::start(); else cam::stop(); }
    else if (k == 'B' && a >= 10) { BRIGHT = a; if (!sleeping) M5.Display.setBrightness(BRIGHT); }
    else if (k == 'm') {
      int j = 0;
      for (int i = 1; i < c.n && j < (int)sizeof message - 1; i++) message[j++] = (c.d[i] >= 32 && c.d[i] < 127) ? c.d[i] : '?';
      message[j] = 0; messageUntil = now + 8000;
    }
    else if (k == 'f') phoneFast = true;
    else if (k == 'F') phoneFast = false;
    else if (k == 's') { sleepNow = true; react = -1; }
    else if (k == 'w') wakeNow = sleeping;
  }

  const bool fast = phoneFast || (pressing && now - pressStart >= FAST_MS);   // hold = fast-forward
  const uint32_t realDt = now - lastFrame, dt = realDt * (fast ? 4 : 1);
  lastFrame = now;
  bool done = false;
  if (react >= 0 && skip) { skip = false; react = -1; }   // a tap ends the reaction
  if (react >= 0) {                                        // reaction on top: the scene waits underneath
    reactT += realDt;
    REACTS[react].draw(gfx, reactT);                       // loops until a tap or another pick
  }
  if (react < 0) { sceneT += dt; done = SCENES[scene].draw(gfx, sceneT); }
  hw::headUpdate();
  if (now < 8000) gfx.text("tap: next   hold 10s: Stack-chan", 8, 228, C_TEXT, F_HINT);
  if (holdPct > 0) canvas.fillRect(0, 236, 320 * holdPct / 100, 4, C_SIGNTXT);
  drawMessage();
  if (cam::on) { canvas.fillCircle(306, 14, 6, TFT_RED); canvas.drawCircle(306, 14, 7, TFT_WHITE); }   // camera is on
  if (pairCode) {                                           // a phone is pairing: show the code to type in
    char buf[24];
    snprintf(buf, sizeof buf, "%06lu", (unsigned long)pairCode);
    canvas.fillRect(40, 70, 240, 100, TFT_BLACK);
    canvas.drawRect(40, 70, 240, 100, TFT_WHITE);
    gfx.text("Phone pairing code", 88, 86, C_TEXT, F_HINT);
    canvas.setFont(&fonts::Font8x8C64); canvas.setTextSize(4); canvas.setTextColor(TFT_WHITE);
    canvas.setTextDatum(top_center); canvas.drawString(buf, 160, 110);
  }
  canvas.pushSprite(0, 0);

  auto go = [&](int to, bool remember) {
    if (remember && scene != sleepScene) { if (histN == 12) { memmove(history, history + 1, 11 * sizeof(int)); histN = 11; } history[histN++] = scene; }
    scene = to; sceneT = 0;
    esp_rom_printf("GYM scene -> %s\n", SCENES[scene].name);
  };
  auto wake = [&]() { sleeping = false; forceNight = false; M5.Display.setBrightness(BRIGHT); };
  if (pick >= 0) {                                         // the phone picked a scene (night = sleep)
    if (pick == sleepScene) {
      sleepNow = true; forceNight = true;
      if (sleeping && scene != sleepScene) { scene = sleepScene; sceneT = 0; M5.Display.setBrightness(BRIGHT_SLEEP); }
    }
    else { if (sleeping) wake(); go(pick, true); }
  }
  bool clockSwitch = false;                                // idle: check the clock every 30 s
  if (sleeping && !forceNight && now - lastClock >= 30000) { lastClock = now; clockSwitch = idleScene() != scene; }
  if (pick >= 0 && !sleepNow) {
  } else if (sleeping && (skip || wakeNow)) {              // touched while asleep: wake up, back to the shuffle
    wake();
    go(nextScene(scene), false);
  } else if (back && histN > 0) {
    go(history[--histN], false);
  } else if (sleeping && done) {                           // keep looping: night from after the lights went down
    sceneT = scene == sleepScene ? night::T_LIGHTS + 1000 : 0;
  } else if (clockSwitch) {
    scene = idleScene();                                   // 8:00 -> start coding, 23:00 -> lights off, sleep
    sceneT = 0;
    M5.Display.setBrightness(scene == sleepScene ? BRIGHT_SLEEP : BRIGHT);
    esp_rom_printf("GYM idle -> %s (clock)\n", SCENES[scene].name);
  } else if (!sleeping && sleepScene >= 0 && (sleepNow || now - lastTouch >= IDLE_MS)) {
    sleeping = true;                                       // idle until the next touch: coding by day, asleep at night
    scene = forceNight ? sleepScene : idleScene();
    M5.Display.setBrightness(scene == sleepScene ? BRIGHT_SLEEP : BRIGHT);
    sceneT = 0;
    esp_rom_printf("GYM idle -> %s\n", SCENES[scene].name);
  } else if (done || skip || back) {
    go(nextScene(scene), true);
  }

  if (now - lastBatt > 5000 || lastBatt == 0) {            // battery: read every 5 s
    lastBatt = now;
    const int b = M5.Power.getBatteryLevel();
    battery = b < 0 ? 255 : (uint8_t)b;
    charging = M5.Power.isCharging() == m5::Power_Class::is_charging ? 1 : 0;
  }
  static int lastScene = -1;
  static int lastReact = -1;
  if (phoneOn && stateChr && (now - lastNotify >= 300 || scene != lastScene || react != lastReact)) {   // tell the phone what's on screen
    lastNotify = now; lastScene = scene; lastReact = react;
    RemoteState st = {2, (uint8_t)scene, (uint8_t)((fast ? 1 : 0) | (sleeping ? 2 : 0) | (charging ? 4 : 0)), battery,
                      react >= 0 ? reactT % REACTS[react].lenMs : sceneT, react >= 0 ? REACTS[react].lenMs : SCENES[scene].lenMs,
                      (uint8_t)(react >= 0 ? react : 255), pats, BRIGHT, 0};
    stateChr.setValue((const uint8_t*)&st, sizeof st);
    if (stateChr.getSubscribedCount() > 0) stateChr.notify();
  }
  // camera frames to the phone (only while it asked for them)
  static uint32_t lastCam = 0;
  static uint8_t frameId = 0;
  if (cam::on && phoneOn && camChr && camChr.getSubscribedCount() > 0 && bleMtu > 40 && now - lastCam >= 120) {
    lastCam = now;
    uint8_t* jpg = nullptr; size_t len = 0;
    if (cam::grab(&jpg, &len)) {
      const size_t room = bleMtu - 3 - 4, count = (len + room - 1) / room;
      if (count < 256) {
        uint8_t pkt[520];
        frameId++;
        for (size_t i = 0; i < count; i++) {
          const size_t n = (i + 1) * room > len ? len - i * room : room;
          pkt[0] = frameId; pkt[1] = (uint8_t)i; pkt[2] = (uint8_t)count; pkt[3] = 0;
          memcpy(pkt + 4, jpg + i * room, n);
          for (int tries = 0; tries < 30 && !camChr.notify(pkt, n + 4); tries++) delay(3);   // wait for buffer space
        }
      }
      free(jpg);
    }
  }
  delay(cam::on ? 2 : 16);
}
