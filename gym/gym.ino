// Stack-chan "day in the life" pixel scenes (gym, bus 378, ...). Lives in the spare OTA slot (ota_0).
// Scenes play one after another. Tap = skip to the next scene. Hold 5 s = reboot back to Stack-chan.
// Idle mode: no touch for 20 min -> the "night" scene (him asleep) loops, screen dimmed, until the next touch.
// The night scene is never picked by the shuffle; it only plays while idle.
// All drawing lives in scenes.h, shared with the Mac preview (host/preview_host.cpp + render_preview.py).
#include <M5Unified.h>
#include <esp_ota_ops.h>
#include <esp_rom_sys.h>
#include "scenes.h"

#include <string.h>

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

static const uint32_t IDLE_MS = 20UL * 60UL * 1000UL;   // no touch for this long -> sleep
static const uint8_t BRIGHT = 160, BRIGHT_SLEEP = 50;    // backlight while awake / asleep
static int sleepScene = -1;                              // index of "night" in SCENES[], found in setup()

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

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setRotation(GYM_ROTATION);
  M5.Display.setBrightness(BRIGHT);
  for (int i = 0; i < NUM_SCENES; i++) if (strcmp(SCENES[i].name, "night") == 0) sleepScene = i;
  canvas.setPsram(true);
  canvas.setColorDepth(16);
  canvas.createSprite(320, 240);
  esp_rom_printf("GYM scenes=%d sleep=%d rot=%d w=%d h=%d\n", NUM_SCENES, sleepScene, GYM_ROTATION,
                 (int)M5.Display.width(), (int)M5.Display.height());
}

void loop() {
  static int scene = nextScene(-1);
  static const uint32_t HOLD_MS = 5000;  // long press to boot stock Stack-chan
  static uint32_t sceneStart = millis(), pressStart = 0, lastTouch = millis();
  static bool pressing = false, longFired = false, sleeping = false;
  const uint32_t now = millis();
  bool skip = false;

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
    if (!longFired && now - pressStart < 600) skip = true;  // tap = next scene
  }

  const bool done = SCENES[scene].draw(gfx, now - sceneStart);
  if (now < 8000) gfx.text("tap: next   hold 5s: Stack-chan", 8, 228, C_TEXT, F_HINT);
  if (holdPct > 0) canvas.fillRect(0, 236, 320 * holdPct / 100, 4, C_SIGNTXT);
  canvas.pushSprite(0, 0);

  if (sleeping && skip) {                                  // touched while asleep: wake up, back to the shuffle
    sleeping = false;
    M5.Display.setBrightness(BRIGHT);
    scene = nextScene(scene);
    sceneStart = millis();
    esp_rom_printf("GYM wake -> %s\n", SCENES[scene].name);
  } else if (sleeping && done) {                           // keep sleeping: loop from after the lights went down
    sceneStart = millis() - night::T_LIGHTS - 1000;
  } else if (!sleeping && sleepScene >= 0 && now - lastTouch >= IDLE_MS) {
    sleeping = true;                                       // idle: go to sleep until the next touch
    M5.Display.setBrightness(BRIGHT_SLEEP);
    scene = sleepScene;
    sceneStart = millis();
    esp_rom_printf("GYM idle -> sleep\n");
  } else if (done || skip) {
    scene = nextScene(scene);
    sceneStart = millis();
    esp_rom_printf("GYM scene -> %s\n", SCENES[scene].name);
  }
  delay(16);
}
