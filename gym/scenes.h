// "Day in the life" pixel scenes for Stack-chan's 320x240 screen.
// Pure C++ (no Arduino): the robot draws through M5Canvas, the Mac preview (host/preview_host.cpp)
// draws into a framebuffer, so both run exactly this code.
#pragma once
#include <stdint.h>
#include <stdio.h>

static inline constexpr uint16_t RGB(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

enum Font { F_SMALL = 0, F_TINY = 1, F_BIG = 2, F_HINT = 3 };  // Font0 6x8, TomThumb, Font8x8 x2, Font8x8 x1

struct Gfx {
  virtual void fillRect(int x, int y, int w, int h, uint16_t c) = 0;
  virtual void text(const char* s, int x, int y, uint16_t c, Font f) = 0;  // top-left anchored
  virtual int textWidth(const char* s, Font f) = 0;
  virtual ~Gfx() {}
};

// ---------------------------------------------------------------- palette
static constexpr uint16_t C_OUT = RGB(10, 10, 14), C_BODY = RGB(240, 240, 236), C_EYE = RGB(16, 16, 20),
    C_HAIR = RGB(28, 26, 30), C_PHONE = RGB(52, 52, 60), C_PHONE2 = RGB(96, 96, 108), C_BLUSH = RGB(255, 140, 150),
    C_SWEAT = RGB(110, 200, 255), C_TEXT = RGB(250, 250, 250), C_SHOE = RGB(246, 246, 246), C_SHOE2 = RGB(40, 110, 230),
    C_CLOUD = RGB(232, 240, 250), C_CLOUD2 = RGB(170, 185, 205),
    // gym
    C_WALL = RGB(28, 32, 58), C_WALL2 = RGB(36, 42, 74), C_FLOOR = RGB(112, 114, 120), C_FLOOR2 = RGB(88, 90, 96),
    C_SHADE = RGB(190, 192, 200), C_TEE_BLK = RGB(36, 36, 42), C_TEE_BLK2 = RGB(62, 62, 72), C_BAR = RGB(170, 175, 185),
    C_PLATE = RGB(40, 40, 48), C_PLATE2 = RGB(220, 60, 60), C_SIGN = RGB(250, 250, 250), C_SIGN2 = RGB(214, 28, 44),
    C_SIGNTXT = RGB(214, 28, 44), C_SIGNDK = RGB(58, 58, 64), C_SIGNGR = RGB(150, 150, 156),
    // bus
    C_SKY = RGB(168, 212, 242), C_SKY2 = RGB(204, 230, 248), C_CITY = RGB(128, 150, 176), C_CITY2 = RGB(150, 172, 196),
    C_CITYWIN = RGB(196, 214, 232), C_ROAD = RGB(74, 76, 82), C_LANE = RGB(236, 236, 236), C_KERB = RGB(196, 196, 200),
    C_PATH = RGB(138, 138, 144), C_PATH2 = RGB(118, 118, 124), C_TEE_BRN = RGB(128, 88, 58), C_TEE_BRN2 = RGB(150, 108, 74),
    C_KHAKI = RGB(246, 238, 196), C_KHAKI2 = RGB(226, 216, 170), C_PACK = RGB(46, 56, 78), C_PACK2 = RGB(30, 36, 52),
    C_CANYON = RGB(236, 154, 128), C_CANYONRIM = RGB(184, 128, 72),  // Pixel 11 Pro XL "Canyon": peach back, copper-gold frame
    C_BUS = RGB(244, 246, 248), C_BUSBLUE = RGB(0, 118, 200), C_GLASS = RGB(52, 74, 96),
    C_GLASS2 = RGB(90, 120, 148), C_INSIDE = RGB(40, 44, 50), C_LED = RGB(255, 150, 30), C_TYRE = RGB(24, 24, 28),
    C_HUB = RGB(150, 150, 158), C_SHELTER = RGB(176, 206, 224), C_POLE = RGB(120, 124, 132), C_STOPSIGN = RGB(0, 92, 170),
    C_GREEN = RGB(60, 230, 90), C_READER = RGB(30, 30, 34),
    C_OPALW = RGB(236, 236, 232), C_OPALO = RGB(244, 124, 32), C_OPALG = RGB(30, 120, 60),
    C_CLAWDTEE = RGB(236, 116, 52),
    C_BUSBODY = RGB(36, 128, 206), C_BUSSTRIPE = RGB(240, 244, 248), C_BUSSKIRT = RGB(18, 78, 150);

// ---------------------------------------------------------------- grid helpers
struct Grid {
  Gfx& g;
  int s, ox = 0, oy = 0;          // scale (screen px per logical px) and logical offset
  int clipX0 = -10000, clipX1 = 10000;  // only draw logical columns [clipX0, clipX1)
  Grid(Gfx& g_, int s_) : g(g_), s(s_) {}
  void px(int x, int y, int w, int h, uint16_t c) {
    if (x < clipX0) { w -= clipX0 - x; x = clipX0; }
    if (x + w > clipX1) w = clipX1 - x;
    if (w <= 0 || h <= 0) return;
    g.fillRect((x + ox) * s, (y + oy) * s, w * s, h * s, c);
  }
  void box(int x, int y, int w, int h, uint16_t fill) { px(x, y, w, h, C_OUT); px(x + 1, y + 1, w - 2, h - 2, fill); }
  void frame(int x, int y, int w, int h, uint16_t c) {
    px(x, y, w, 1, c); px(x, y + h - 1, w, 1, c); px(x, y, 1, h, c); px(x + w - 1, y, 1, h, c);
  }
  void blob(int x, int y, int w, int h, uint16_t fill, uint16_t edge) {  // rounded rect
    px(x + 1, y, w - 2, h, edge); px(x, y + 1, w, h - 2, edge); px(x + 1, y + 1, w - 2, h - 2, fill);
  }
  int sx(int x) const { return (x + ox) * s; }  // logical -> screen
  int sy(int y) const { return (y + oy) * s; }
};

static const char* LOGO[10] = {"......XX..", "......XX..", ".....XX...", ".....XX...", "XXXXX.....",
                               "XXXXX.XXXX", "......XXXX", "...XX.....", "...XX.....", "..XX......"};
static void drawLogo(Gfx& g, int x, int y) {  // tiny white mark, screen-pixel resolution
  for (int r = 0; r < 10; r++)
    for (int c = 0; c < 10; c++)
      if (LOGO[r][c] == 'X') g.fillRect(x + c, y + r, 1, 1, C_TEXT);
}

// his phone: Pixel 11 Pro XL in Canyon (peach body, copper-gold rim instead of a black outline)
static inline void canyonPhone(Grid& G, int x, int y, int w, int h) {
  G.px(x, y, w, h, C_CANYONRIM);
  G.px(x + 1, y + 1, w - 2, h - 2, C_CANYON);
}

static inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline int lerpi(int a, int b, int t, int T) { t = clampi(t, 0, T); return a + (int)((int64_t)(b - a) * t / T); }
static inline int easeOut(int a, int b, int t, int T) {  // fast start, slow stop
  t = clampi(t, 0, T); int64_t u = (int64_t)t * 1000 / T; int64_t e = 1000 - (1000 - u) * (1000 - u) / 1000;
  return a + (int)((int64_t)(b - a) * e / 1000);
}
static inline int easeIn(int a, int b, int t, int T) {  // slow start, fast end
  t = clampi(t, 0, T); int64_t u = (int64_t)t * 1000 / T; return a + (int)((int64_t)(b - a) * (u * u / 1000) / 1000);
}

// Shared head: white Stack-chan head, black hair, over-ear headphones, glasses.
// (x,y) = head top-left, 20x13. look: -1 left, 0 ahead, 1 right; down: eyes lowered (looking at phone).
static inline void drawHead(Grid& G, int x, int y, int look, bool down) {
  G.box(x, y, 20, 13, C_BODY);
  G.px(x + 1, y + 1, 18, 2, C_HAIR);
  G.px(x + 1, y - 2, 18, 1, C_PHONE);
  G.px(x - 1, y - 1, 2, 1, C_PHONE); G.px(x + 19, y - 1, 2, 1, C_PHONE);
  G.px(x - 2, y, 1, 4, C_PHONE);     G.px(x + 21, y, 1, 4, C_PHONE);
  G.box(x - 3, y + 4, 4, 7, C_PHONE); G.px(x - 2, y + 5, 1, 5, C_PHONE2);
  G.box(x + 19, y + 4, 4, 7, C_PHONE); G.px(x + 21, y + 5, 1, 5, C_PHONE2);
  const int ey = y + 6;
  G.frame(x + 2, ey - 2, 6, 5, C_OUT);
  G.frame(x + 12, ey - 2, 6, 5, C_OUT);
  G.px(x + 8, ey - 1, 4, 1, C_OUT);
  const int ex = look, eyy = down ? 1 : 0;
  G.px(x + 4 + ex, ey - 1 + eyy + (down ? 0 : 1), 2, 2, C_EYE);
  G.px(x + 14 + ex, ey - 1 + eyy + (down ? 0 : 1), 2, 2, C_EYE);
  G.px(x + 8, ey + 4, 4, 1, C_EYE);  // calm mouth
  G.px(x + 2, ey + 3, 2, 1, C_BLUSH); G.px(x + 16, ey + 3, 2, 1, C_BLUSH);
}

// Every scene's floor starts at screen row 200 (FLOOR_Y) so the ground doesn't jump between scenes.
// Colours may differ per scene. sharedFloor() is the footpath version.
static const int FLOOR_Y = 200;
static inline void sharedFloor(Gfx& g) {
  g.fillRect(0, FLOOR_Y, 320, 240 - FLOOR_Y, C_PATH);
  g.fillRect(0, FLOOR_Y + 12, 320, 2, C_PATH2);
  for (int x = 0; x < 320; x += 24) g.fillRect(x, FLOOR_Y, 2, 240 - FLOOR_Y, C_PATH2);
}

// =================================================================== slow stretches
// Calm parts of a scene (waiting, coding, eating, chatting) play slower so the screen isn't always busy.
// The story clock t runs k10/10 times slower inside each Slow window; RT is the real time since the scene
// started, used for little repeating motions (typing hands, legs, blinks, phone feed) so those keep their speed.
static uint32_t RT = 0;
struct Slow { uint32_t a, b, k10; };   // story time [a, b) takes (b - a) * k10 / 10 ms
template <size_t N> static uint32_t storyT(uint32_t rt, const Slow (&s)[N]) {
  uint32_t off = 0;                    // extra real time used by the windows already passed
  for (size_t i = 0; i < N; i++) {
    if (rt < s[i].a + off) break;
    const uint32_t len = (s[i].b - s[i].a) * s[i].k10 / 10;
    if (rt < s[i].a + off + len) return s[i].a + (rt - s[i].a - off) * 10 / s[i].k10;
    off += len - (s[i].b - s[i].a);
  }
  return rt - off;
}
template <size_t N> static constexpr uint32_t slowLen(uint32_t len, const Slow (&s)[N]) {
  uint32_t l = len;
  for (size_t i = 0; i < N; i++) l += (s[i].b - s[i].a) * s[i].k10 / 10 - (s[i].b - s[i].a);
  return l;
}

// =================================================================== GYM (80x60 grid, 4 px)
// 6 slow reps of overhead press, then a short hold. 15 s.
// Every scene is exactly SCENE_MS long, so they all feel the same length.
static const uint32_t SCENE_MS = 15000;
static const uint32_t GYM_FRAME_MS = 400, GYM_REPS = 6, GYM_END_HOLD_MS = SCENE_MS - GYM_REPS * 6 * GYM_FRAME_MS;  // 14.4 s of reps + 0.6 s
static const uint32_t GYM_LEN_MS = GYM_REPS * 6 * GYM_FRAME_MS + GYM_END_HOLD_MS;

static void gymRoom(Grid& G) {
  Gfx& g = G.g;
  G.px(0, 0, 80, 50, C_WALL);
  for (int x = 0; x < 80; x += 10) G.px(x, 0, 1, 50, C_WALL2);
  // gym floor: own colours, same height as every scene's floor (screen rows 200..239)
  G.px(0, 50, 80, 10, C_FLOOR);
  for (int x = 0; x < 80; x += 8) G.px(x + ((x / 8) % 2) * 4, 52, 3, 1, C_FLOOR2);
  for (int x = 2; x < 80; x += 8) G.px(x, 56, 3, 1, C_FLOOR2);
  G.box(58, 40, 22, 10, C_SHADE);
  for (int i = 0; i < 4; i++) { G.px(60 + i * 5, 42, 2, 3, C_PLATE2); G.px(60 + i * 5, 46, 2, 3, C_PLATE2); }
  G.px(58, 34, 22, 6, C_SIGN2);
  G.px(59, 35, 20, 4, C_SIGN);
  const int x0 = 276 - g.textWidth("SNAP FITNESS", F_SMALL) / 2, xf = x0 + g.textWidth("SNAP ", F_SMALL);
  for (int dx = 0; dx <= 1; dx++) {  // bold
    g.text("SNAP", x0 + dx, 141, C_SIGNTXT, F_SMALL);
    g.text("FITNESS", xf + dx, 141, C_SIGNDK, F_SMALL);
  }
  const int x1 = 276 - g.textWidth("24/7", F_TINY) / 2;
  g.text("24", x1, 150, C_SIGNDK, F_TINY);
  g.text("/", x1 + g.textWidth("24", F_TINY), 150, C_SIGNGR, F_TINY);
  g.text("7", x1 + g.textWidth("24/", F_TINY), 150, C_SIGNDK, F_TINY);
}

// pose: 0 = bar at chest (straining), 1 = in front of mouth, 2 = top at forehead (tired); puff = breath cloud.
// buddy = my mini gym buddy (from a photo the user shared), drawn the same way but smaller and doing dumbbell curls
// instead: short black hair (less than mine), tiny black in-ear earbuds, thick dark glasses, black Gymshark tee (small white
// logo), black shorts, grey sneakers.
static void gymLifter(Grid& G, int pose, int tick, bool puff, bool buddy = false) {
  constexpr uint16_t B_SHOE = RGB(120, 122, 132);
  const uint16_t tee = C_TEE_BLK, tee2 = C_TEE_BLK2, shoe = buddy ? B_SHOE : C_SHOE;
  const int dip = (pose == 0) ? 2 : (pose == 1 ? 1 : 0);
  const int feetY = 50, bodyTop = 30 + dip, bodyH = 10, hips = bodyTop + bodyH - 1, headTop = bodyTop - 12;
  const int shoulderY = bodyTop + 2;
  const int barY = (pose == 0) ? bodyTop + 1 : (pose == 1 ? headTop + 9 : headTop + 1);

  G.box(34, hips, 4, feetY - hips, C_BODY);
  G.box(42, hips, 4, feetY - hips, C_BODY);
  G.box(33, hips - 1, 14, 6, C_TEE_BLK);         // black shorts
  G.px(40, hips + 1, 1, 4, C_OUT);
  G.box(33, feetY - 4, 6, 4, shoe);
  G.box(41, feetY - 4, 6, 4, shoe);
  if (!buddy) {
    G.g.fillRect(G.sx(36), G.sy(feetY - 3) + 1, 3, 3, C_SHOE2);
    G.g.fillRect(G.sx(44), G.sy(feetY - 3) + 1, 3, 3, C_SHOE2);
  }

  G.box(32, bodyTop, 16, bodyH, tee);
  G.px(34, bodyTop + 1, 12, 1, tee2);
  if (!buddy) drawLogo(G.g, G.sx(43), G.sy(bodyTop) + 10);  // on HIS left chest
  else {                                          // small white Gymshark-style mark on his left chest
    G.px(42, bodyTop + 3, 3, 1, C_TEXT); G.px(44, bodyTop + 4, 1, 1, C_TEXT); G.px(42, bodyTop + 4, 1, 2, C_TEXT);
  }

  G.box(30, headTop, 20, 13, C_BODY);
  G.px(31, headTop + 1, 18, buddy ? 1 : 2, C_HAIR);
  if (buddy) {                                    // less hair than me (one row + a short fringe), tiny black earbuds
    G.px(31, headTop + 2, 4, 1, C_HAIR); G.px(42, headTop + 2, 3, 1, C_HAIR);
    G.px(30, headTop + 6, 2, 2, C_EYE); G.px(48, headTop + 6, 2, 2, C_EYE);
  } else {
    G.px(31, headTop - 2, 18, 1, C_PHONE);
    G.px(29, headTop - 1, 2, 1, C_PHONE); G.px(49, headTop - 1, 2, 1, C_PHONE);
    G.px(28, headTop, 1, 4, C_PHONE);     G.px(51, headTop, 1, 4, C_PHONE);
    G.box(27, headTop + 4, 4, 7, C_PHONE); G.px(28, headTop + 5, 1, 5, C_PHONE2);
    G.box(49, headTop + 4, 4, 7, C_PHONE); G.px(51, headTop + 5, 1, 5, C_PHONE2);
  }
  const int ey = headTop + 6;
  G.frame(32, ey - 2, 6, 5, C_OUT);
  G.frame(42, ey - 2, 6, 5, C_OUT);
  if (buddy) { G.px(32, ey - 2, 6, 1, C_HAIR); G.px(42, ey - 2, 6, 1, C_HAIR); }   // thick dark tops
  G.px(38, ey - 1, 4, 1, C_OUT);
  if (pose == 0) {
    G.px(34, ey - 1, 1, 1, C_EYE); G.px(35, ey, 1, 1, C_EYE); G.px(34, ey + 1, 1, 1, C_EYE);
    G.px(45, ey - 1, 1, 1, C_EYE); G.px(44, ey, 1, 1, C_EYE); G.px(45, ey + 1, 1, 1, C_EYE);
    G.px(37, ey + 4, 6, 1, C_EYE);
  } else if (pose == 1) {
    G.px(34, ey, 2, 2, C_EYE); G.px(44, ey, 2, 2, C_EYE);
    G.px(38, ey + 4, 4, 1, C_EYE);
  } else {
    G.px(34, ey, 3, 1, C_EYE); G.px(43, ey, 3, 1, C_EYE);
    G.px(39, ey + 3, 2, 2, C_EYE);
  }
  G.px(32, ey + 3, 2, 1, C_BLUSH); G.px(46, ey + 3, 2, 1, C_BLUSH);
  const int drip = (tick / 3) % 3;
  G.px(40, headTop + 3, 1, 1, C_SWEAT);
  G.px(45, ey + 3 + drip % 2, 1, 2, C_SWEAT);

  if (buddy) {                                    // dumbbell curls: hands go hip -> chest -> shoulder with my press
    const int handY = pose == 0 ? hips + 1 : (pose == 1 ? bodyTop + 4 : shoulderY - 2);
    for (int ax = 26; ax <= 50; ax += 24) {
      const int top = handY < shoulderY ? handY : shoulderY, bot = handY + 3 > shoulderY + 6 ? handY + 3 : shoulderY + 6;
      G.box(ax, top, 4, bot - top, C_BODY);
      G.px(ax - 2, handY + 1, 8, 1, C_BAR);       // dumbbell: handle through the fist, a plate each side
      G.box(ax - 4, handY - 1, 3, 5, C_PLATE); G.box(ax + 5, handY - 1, 3, 5, C_PLATE);
      G.box(ax, handY, 4, 3, C_BODY);
    }
    G.box(28, shoulderY - 1, 5, 4, tee);
    G.box(47, shoulderY - 1, 5, 4, tee);
    if (puff) G.blob(56, ey + 2, 6, 5, C_CLOUD, C_CLOUD2);
    return;
  }
  G.box(26, barY, 4, shoulderY - barY + 3, C_BODY);
  G.box(50, barY, 4, shoulderY - barY + 3, C_BODY);
  G.box(28, shoulderY - 1, 5, 4, tee);
  G.box(47, shoulderY - 1, 5, 4, tee);
  G.px(22, barY, 36, 2, C_BAR);
  G.box(20, barY - 4, 3, 10, C_PLATE);
  G.box(17, barY - 3, 3, 8, C_PLATE2);
  G.box(57, barY - 4, 3, 10, C_PLATE);
  G.box(60, barY - 3, 3, 8, C_PLATE2);
  G.px(16, barY, 1, 2, C_BAR); G.px(63, barY, 1, 2, C_BAR);
  G.box(26, barY - 1, 4, 4, C_BODY);
  G.box(50, barY - 1, 4, 4, C_BODY);
  if (puff) G.blob(56, ey + 2, 6, 5, C_CLOUD, C_CLOUD2);
}

// Draws at a fractional scale (num/den screen px per unit) plus an offset: used for the mini gym buddy (1.5 px).
struct ScaleGfx : Gfx {
  Gfx& g; int num, den, ox, oy;
  ScaleGfx(Gfx& g_, int n, int d, int x, int y) : g(g_), num(n), den(d), ox(x), oy(y) {}
  void fillRect(int x, int y, int w, int h, uint16_t c) override {
    const int x0 = x * num / den, x1 = (x + w) * num / den, y0 = y * num / den, y1 = (y + h) * num / den;
    if (x1 > x0 && y1 > y0) g.fillRect(ox + x0, oy + y0, x1 - x0, y1 - y0, c);
  }
  void text(const char* s, int x, int y, uint16_t c, Font f) override { g.text(s, ox + x * num / den, oy + y * num / den, c, f); }
  int textWidth(const char* s, Font f) override { return g.textWidth(s, f); }
};

// returns true when the scene is finished
static bool sceneGym(Gfx& g, uint32_t ms) {
  RT = ms;
  static const int seq[] = {0, 0, 1, 2, 2, 1};
  Grid G(g, 4);
  const uint32_t maxFrame = GYM_REPS * 6;  // after this: rack the bar and hold
  uint32_t f = ms / GYM_FRAME_MS;
  const bool finished = f >= maxFrame;
  if (finished) f = maxFrame;
  const int step = finished ? 0 : (int)(f % 6);
  const int reps = clampi((int)((f + 3) / 6), 0, GYM_REPS);
  gymRoom(G);
  ScaleGfx mg(g, 3, 2, -22, 124);                 // mini gym buddy: 1.5 px per unit (3/8 my size), on my left,
  Grid M(mg, 1);                                  // behind me, feet on the floor line, same press in sync
  gymLifter(M, seq[step], (int)f, !finished && step == 3, true);
  G.ox = -6;
  gymLifter(G, seq[step], (int)f, !finished && step == 3);
  G.ox = 0;
  char buf[16];
  snprintf(buf, sizeof buf, "REPS %d", reps);
  g.text(buf, 6, 6, C_TEXT, F_BIG);
  return ms >= GYM_LEN_MS;
}

// =================================================================== BUS 378 (160x120 grid, 2 px)
// Seen from his right: he waits side-on, the 378 pulls in, doors open, he turns around, steps up,
// turns left inside the door and taps the Opal reader with his phone (Canyon), walks in, doors close,
// bus leaves. ~15 s.
namespace bus {
static const int FEET = 101, STOP_X = 59, L = 120, TOP = 31, BOT = 81;  // wheels end on the road (y 89), he stands by the kerb
static const int DOOR_DX = 12, DOOR_W = 20, DOOR_TOP = TOP + 13, DOOR_FLOOR = BOT - 1;
static const uint32_t T_ARRIVE = 3600, T_STOPPED = 6200, T_DOOR_OPEN = 6800, T_TURN = 7300, T_UP = 8600,
                      T_LOOK_LEFT = 9000, T_BEEP = 9500, T_TAP_END = 10300, T_GONE = 11000, T_DOOR_SHUT = 11600,
                      T_LEAVE_END = 14200, T_END = SCENE_MS;
static const int WAIT_X = 80;   // middle of the screen; the bus door stops right behind him
static const int DOOR_CX = STOP_X + DOOR_DX + DOOR_W / 2;  // door centre when the bus is stopped

static void scenery(Grid& G) {
  G.px(0, 0, 160, 30, C_SKY2);
  G.px(0, 30, 160, 28, C_SKY);
  const int bx[] = {0, 18, 30, 52, 70, 92, 108, 130, 146};
  const int bw[] = {16, 11, 20, 16, 20, 14, 20, 14, 14};
  const int bh[] = {26, 38, 20, 32, 24, 40, 28, 22, 34};
  for (int i = 0; i < 9; i++) {
    G.px(bx[i], 58 - bh[i], bw[i], bh[i], (i % 2) ? C_CITY2 : C_CITY);
    for (int wy = 58 - bh[i] + 3; wy < 55; wy += 5)
      for (int wx = bx[i] + 2; wx < bx[i] + bw[i] - 2; wx += 4) G.px(wx, wy, 2, 2, C_CITYWIN);
  }
  G.px(0, 58, 160, 34, C_ROAD);
  for (int x = 4; x < 160; x += 16) G.px(x, 74, 8, 1, C_LANE);
  G.px(0, 92, 160, 2, C_KERB);
  G.px(0, 94, 160, 6, C_PATH);
  for (int x = 0; x < 160; x += 12) G.px(x, 94, 1, 6, C_PATH2);
  sharedFloor(G.g);
}

// shelter + stop sign stand on the footpath, in FRONT of the bus
static void stopFront(Grid& G) {
  Gfx& g = G.g;
  // left to right: him, the stop sign, then the shelter tucked into the far right corner
  G.px(138, 66, 24, 3, C_POLE);
  G.px(139, 69, 2, 33, C_POLE);
  G.px(141, 70, 20, 26, C_SHELTER);
  G.px(143, 72, 5, 22, C_SKY2);
  G.px(142, 96, 18, 2, C_POLE);
  G.px(128, 54, 2, 50, C_POLE);
  // blue bus-stop sign with a white ring and a white "B"
  G.blob(123, 44, 12, 12, C_STOPSIGN, C_OUT);
  const int ccx = G.sx(129), ccy = G.sy(50);
  for (int yy = -8; yy <= 8; yy++)
    for (int xx = -8; xx <= 8; xx++) {
      const int d2 = xx * xx + yy * yy;
      if (d2 >= 36 && d2 <= 56) g.fillRect(ccx + xx, ccy + yy, 1, 1, C_TEXT);
    }
  static const char* BGLYPH[7] = {"XXXX.", "X...X", "X...X", "XXXX.", "X...X", "X...X", "XXXX."};
  for (int r = 0; r < 7; r++)  // pixel "B", exactly centred in the ring
    for (int c = 0; c < 5; c++)
      if (BGLYPH[r][c] == 'X') g.fillRect(ccx - 2 + c, ccy - 3 + r, 1, 1, C_TEXT);
  G.box(124, 57, 10, 6, C_TEXT);
  g.text("378", G.sx(125) + 1, G.sy(58) + 1, C_OUT, F_SMALL);
}

// Bus, front (left end) at x. door 0..100 open. Opal reader is INSIDE the doorway, on the left wall.
static void drawBus(Grid& G, int x, int door, bool beep) {
  Gfx& g = G.g;
  G.box(x, TOP, L, BOT - TOP, C_BUSBODY);
  G.px(x + 1, TOP + 1, L - 2, 2, C_GLASS2);
  G.px(x + 1, TOP + 4, 6, 26, C_GLASS);
  G.px(x + 2, TOP + 5, 2, 10, C_GLASS2);
  const int tw = g.textWidth("Bus:378", F_SMALL);       // black sign sized to the text
  G.px(x + 9, TOP + 3, (tw + 1) / 2 + 2, 7, C_OUT);
  if (G.clipX0 < -1000) g.text("Bus:378", G.sx(x + 10) + 1, G.sy(TOP + 4) + 1, C_LED, F_SMALL);
  for (int wx = x + 34; wx < x + L - 8; wx += 14) {
    G.px(wx, TOP + 12, 12, 16, C_GLASS);
    G.px(wx + 1, TOP + 13, 3, 6, C_GLASS2);
  }
  G.px(x + 1, TOP + 34, L - 2, 3, C_BUSSTRIPE);
  G.px(x + 1, BOT - 5, L - 2, 4, C_BUSSKIRT);
  const int dx = x + DOOR_DX;
  G.px(dx, DOOR_TOP, DOOR_W, DOOR_FLOOR - DOOR_TOP, C_INSIDE);
  G.px(dx, DOOR_FLOOR - 2, DOOR_W, 2, C_HUB);                      // step
  // Opal reader inside, left wall: white body, orange Opal band, green screen (bright on tap)
  G.box(dx + 1, DOOR_TOP + 8, 4, 9, C_OPALW);
  G.px(dx + 2, DOOR_TOP + 9, 2, 1, C_OPALO);
  G.px(dx + 2, DOOR_TOP + 11, 2, 3, beep ? C_GREEN : C_OPALG);
  const int panel = (DOOR_W / 2) * (100 - door) / 100;
  if (panel > 0) {
    G.px(dx, DOOR_TOP, panel, DOOR_FLOOR - DOOR_TOP, C_GLASS);
    G.px(dx + DOOR_W - panel, DOOR_TOP, panel, DOOR_FLOOR - DOOR_TOP, C_GLASS);
    G.px(dx + panel - 1, DOOR_TOP, 1, DOOR_FLOOR - DOOR_TOP, C_OUT);
    G.px(dx + DOOR_W - panel, DOOR_TOP, 1, DOOR_FLOOR - DOOR_TOP, C_OUT);
  }
  G.frame(dx - 1, DOOR_TOP - 1, DOOR_W + 2, DOOR_FLOOR - DOOR_TOP + 1, C_OUT);
  const int wheels[2] = {x + 34, x + 96};
  for (int wx : wheels) {
    G.px(wx + 1, BOT - 4, 12, 12, C_TYRE);
    G.px(wx, BOT - 3, 14, 10, C_TYRE);
    G.px(wx + 4, BOT, 6, 4, C_HUB);
  }
  G.px(x + 1, TOP + 31, 3, 3, RGB(255, 236, 150));
}

// head in profile: hair on top + back, one headphone cup, one glasses lens. dir +1 faces right.
static void sideHead(Grid& G, int cx, int headTop, int dir, bool down, bool phones = true) {
  auto FX = [&](int dx, int w) { return dir > 0 ? cx + dx : cx - dx - w; };
  G.box(FX(-8, 16), headTop, 16, 13, C_BODY);
  G.px(FX(-7, 14), headTop + 1, 14, 2, C_HAIR);
  G.px(FX(-7, 4), headTop + 1, 4, 7, C_HAIR);
  if (phones) {
    // headphones in profile: band over the crown, running straight down into a big round ear cup
    G.px(FX(-6, 8), headTop - 1, 8, 1, C_PHONE);    // band over the top of the head
    G.px(FX(-4, 2), headTop, 2, 4, C_PHONE);          // ONE leg, straight down into the cup
    G.blob(FX(-7, 7), headTop + 3, 7, 8, C_PHONE, C_OUT);
    G.px(FX(-5, 3), headTop + 5, 3, 4, C_PHONE2);
  } else {
    G.blob(FX(-4, 4), headTop + 5, 4, 5, C_BODY, C_OUT);  // ear: plain, outlined
  }
  const int ey = headTop + 6;
  G.frame(FX(2, 5), ey - 2, 5, 5, C_OUT);
  G.px(FX(0, 2), ey - 1, 2, 1, C_OUT);
  G.px(FX(4, 2), ey - 1 + (down ? 2 : 1), 2, 2, C_EYE);
  G.px(FX(5, 2), ey + 4, 2, 1, C_EYE);
  G.px(FX(2, 2), ey + 3, 2, 1, C_BLUSH);
}

// --- him, side view. dir = +1 facing right, -1 facing left. pose: 0 stand, 1/2 walk, 3 phone check, 4 tap
static void drawMeSide(Grid& G, int cx, int feet, int dir, int pose, bool beep, uint16_t tee = C_TEE_BRN,
                       uint16_t pants = C_KHAKI, uint16_t pants2 = C_KHAKI2, bool shorts = false) {
  auto FX = [&](int dx, int w) { return dir > 0 ? cx + dx : cx - dx - w; };
  const int shirtTop = feet - 22, hips = shirtTop + 9, headTop = shirtTop - 12;
  // legs: back leg darker; walking swings them
  // standing side-on the legs line up = one leg; walking splits them into two
  const bool walking = pose == 1 || pose == 2;
  int front = -2, back = -2;
  if (pose == 1) { front = 1; back = -5; }
  if (pose == 2) { front = -4; back = 0; }
  if (walking) {
    G.box(FX(back, 4), hips, 4, feet - 2 - hips, pants2);
    if (shorts) G.box(FX(back, 4), hips + 5, 4, feet - 2 - hips - 5, C_BODY);
    G.box(FX(back - 1, 6), feet - 3, 6, 3, C_SHOE);
  }
  G.box(FX(front, 4), hips, 4, feet - 2 - hips, pants);
  if (shorts) G.box(FX(front, 4), hips + 5, 4, feet - 2 - hips - 5, C_BODY);
  G.box(FX(front - 1, 6), feet - 3, 6, 3, C_SHOE);
  G.g.fillRect(G.sx(FX(front + 2, 1)), G.sy(feet - 2), 2, 2, C_SHOE2);
  // backpack on his back, brown tee
  G.box(FX(-10, 6), shirtTop, 6, 10, C_PACK);
  G.px(FX(-9, 2), shirtTop + 4, 2, 4, C_PACK2);
  G.box(FX(-5, 10), shirtTop, 10, 10, tee);
  G.px(FX(-3, 2), shirtTop + 1, 2, 7, C_PACK2);  // strap
  sideHead(G, cx, headTop, dir, pose == 3);
  // arm
  if (pose == 3) {         // phone check: forearm forward, phone (Canyon)
    G.box(FX(-2, 4), shirtTop + 1, 4, 4, tee);
    G.box(FX(0, 7), shirtTop + 4, 7, 3, C_BODY);
    canyonPhone(G, FX(5, 3), shirtTop, 3, 6);
  } else if (pose == 4) {  // tap: arm straight forward, phone (Canyon) on the reader
    G.box(FX(-2, 4), shirtTop + 1, 4, 4, tee);
    G.box(FX(1, 6), shirtTop + 1, 6, 3, C_BODY);
    canyonPhone(G, FX(6, 3), shirtTop - 2, 3, 6);
    if (beep) { G.px(FX(10, 1), shirtTop - 3, 1, 1, C_GREEN); G.px(FX(10, 2), shirtTop, 2, 1, C_GREEN);
                G.px(FX(10, 1), shirtTop + 3, 1, 1, C_GREEN); }
  } else {
    const int swing = (pose == 1) ? 1 : (pose == 2 ? -1 : 0);
    G.box(FX(-2 + swing, 4), shirtTop + 1, 4, 4, tee);
    G.box(FX(-2 + swing, 4), shirtTop + 4, 4, 5, C_BODY);
  }
}

// --- him from behind (walking to the door): hair, headphones, big backpack
static void drawMeBack(Grid& G, int cx, int feet, int phase, bool tapLeft = false, bool beep = false) {
  const int shirtTop = feet - 22, hips = shirtTop + 9, headTop = shirtTop - 12;
  const int la = phase == 1 ? 1 : 0, lb = phase == 2 ? 1 : 0;
  G.box(cx - 6, hips, 5, feet - 2 - hips - la, C_KHAKI);
  G.box(cx + 1, hips, 5, feet - 2 - hips - lb, C_KHAKI);
  G.box(cx - 7, feet - 3 - la, 6, 3, C_SHOE);
  G.box(cx + 1, feet - 3 - lb, 6, 3, C_SHOE);
  G.box(cx - 8, shirtTop, 16, 10, C_TEE_BRN);
  G.box(cx - 10, shirtTop + 1, 4, 5, C_TEE_BRN); G.box(cx + 6, shirtTop + 1, 4, 5, C_TEE_BRN);
  if (tapLeft) {  // left arm reaches out to the reader, small phone (Canyon)
    G.box(cx - 13, shirtTop + 1, 5, 3, C_BODY);
    canyonPhone(G, cx - 15, shirtTop - 2, 3, 6);
    if (beep) { G.px(cx - 18, shirtTop - 3, 1, 1, C_GREEN); G.px(cx - 19, shirtTop, 2, 1, C_GREEN);
                G.px(cx - 18, shirtTop + 3, 1, 1, C_GREEN); }
  } else {
    G.box(cx - 10, shirtTop + 5, 4, 6 - lb, C_BODY);
  }
  G.box(cx + 6, shirtTop + 5, 4, 6 - la, C_BODY);
  G.box(cx - 7, shirtTop - 1, 14, 12, C_PACK);        // backpack
  G.px(cx - 4, shirtTop + 5, 8, 4, C_PACK2);           // front pocket
  G.px(cx - 2, shirtTop - 2, 4, 1, C_PACK2);           // handle
  if (tapLeft) { sideHead(G, cx, headTop, -1, false); return; }  // only the head turns left
  G.box(cx - 10, headTop, 20, 13, C_BODY);
  G.px(cx - 9, headTop + 1, 18, 9, C_HAIR);            // back of the head = hair
  G.px(cx - 9, headTop - 2, 18, 1, C_PHONE);
  G.px(cx - 11, headTop - 1, 2, 1, C_PHONE); G.px(cx + 9, headTop - 1, 2, 1, C_PHONE);
  G.px(cx - 12, headTop, 1, 4, C_PHONE);     G.px(cx + 11, headTop, 1, 4, C_PHONE);  // band down to the cups
  G.blob(cx - 14, headTop + 3, 5, 8, C_PHONE, C_OUT); G.blob(cx + 9, headTop + 3, 5, 8, C_PHONE, C_OUT);
}
}  // namespace bus

static const uint32_t BUS_LEN_MS = bus::T_END;

static constexpr Slow BUS_SLOW[] = {{0, 3600, 41}};   // waiting at the stop
static bool sceneBus(Gfx& g, uint32_t rt) {
  RT = rt;
  const uint32_t t = storyT(rt, BUS_SLOW);
  using namespace bus;
  Grid G(g, 2);
  scenery(G);

  int busX = 200, door = 0;
  if (t >= T_ARRIVE && t < T_STOPPED) busX = easeOut(172, STOP_X, t - T_ARRIVE, T_STOPPED - T_ARRIVE);
  else if (t >= T_STOPPED && t < T_DOOR_SHUT) busX = STOP_X;
  else if (t >= T_DOOR_SHUT) busX = easeIn(STOP_X, -140, t - T_DOOR_SHUT, T_LEAVE_END - T_DOOR_SHUT);
  if (t >= T_STOPPED && t < T_DOOR_OPEN) door = lerpi(0, 100, t - T_STOPPED, T_DOOR_OPEN - T_STOPPED);
  else if (t >= T_DOOR_OPEN && t < T_GONE) door = 100;
  else if (t >= T_GONE && t < T_DOOR_SHUT) door = lerpi(100, 0, t - T_GONE, T_DOOR_SHUT - T_GONE);
  const bool beep = t >= T_BEEP && t < T_GONE;

  if (busX < 165) drawBus(G, busX, door, beep);
  stopFront(G);

  // him
  if (t < T_TURN) {                                         // side-on, facing right where the bus comes from
    int pose = 0;
    const uint32_t c = RT % 3600;
    if (t < T_ARRIVE && c >= 1200 && c < 2600) pose = 3;   // checking the phone (Canyon)
    else if (t < T_ARRIVE) pose = ((RT / 500) % 4 == 0) ? 1 : 0;
    drawMeSide(G, WAIT_X, FEET, +1, pose, false);
  } else if (t < T_UP) {                                    // turned around: walk to the door and step up
    const int cx = lerpi(WAIT_X, DOOR_CX, t - T_TURN, T_UP - T_TURN);
    const int feet = lerpi(FEET, DOOR_FLOOR, t - T_TURN, T_UP - T_TURN);
    drawMeBack(G, cx, feet, 1 + (int)((t / 220) % 2));
  } else if (t < T_GONE) {                                  // in the doorway: turn head left, tap, walk right
    const bool tapping = t >= T_LOOK_LEFT && t < T_TAP_END;
    if (t < T_TAP_END) {
      drawMeBack(G, DOOR_CX + 1, DOOR_FLOOR, 0, tapping, beep);
    } else {  // done tapping: turn right and walk down the bus
      const int cx = lerpi(DOOR_CX + 1, DOOR_CX + 28, t - T_TAP_END, T_GONE - T_TAP_END);
      drawMeSide(G, cx, DOOR_FLOOR, +1, 1 + (int)((t / 180) % 2), false);
    }
    // redraw the bus around the doorway so he is inside it (and disappears as he walks in)
    G.clipX1 = busX + DOOR_DX - 1;
    drawBus(G, busX, door, beep);
    G.clipX0 = busX + DOOR_DX + DOOR_W + 1; G.clipX1 = 10000;
    drawBus(G, busX, door, beep);
    G.clipX0 = -10000;
    stopFront(G);
  }
  return t >= T_END;
}

// =================================================================== OFFICE (160x120 grid, 2 px)
// Side view: he codes on his MacBook, hits Enter, Claude (the little orange crab) runs around while he
// scrolls his phone, Claude finishes, he goes back to coding. 20 s.
namespace office {
static constexpr uint16_t C_OWALL = RGB(178, 182, 190), C_OWALL2 = RGB(160, 164, 172), C_CARPET = RGB(84, 92, 110),
    C_CARPET2 = RGB(72, 80, 96), C_MON = RGB(40, 42, 50), C_SCR = RGB(22, 26, 36),
    C_K1 = RGB(198, 120, 221), C_K2 = RGB(97, 175, 239), C_K3 = RGB(152, 195, 121), C_K4 = RGB(171, 178, 191),
    C_MAC = RGB(200, 204, 212), C_MAC2 = RGB(150, 154, 164), C_CHAIR = RGB(52, 56, 66),
    C_PANTS = RGB(128, 130, 138), C_SHIRTY = RGB(255, 244, 172), C_SHIRTY2 = RGB(234, 218, 140),
    C_CLAWD = RGB(236, 116, 52), C_GLASSTOP = RGB(186, 222, 234), C_GLASSHI = RGB(236, 248, 252),
    C_GLASSED = RGB(118, 164, 184), C_LEG = RGB(64, 68, 78), C_DESKY = RGB(244, 204, 92), C_DESKY2 = RGB(204, 160, 56),
    C_NEON = RGB(255, 92, 188), C_NEONHI = RGB(255, 210, 240), C_NEONGLOW = RGB(206, 150, 186),
    C_PROMPTBG = RGB(40, 46, 60),
    C_VIOLET = RGB(170, 96, 255), C_LILAC = RGB(176, 130, 245), C_LILAC2 = RGB(150, 100, 230),
    C_CAB = RGB(222, 224, 228), C_CAB2 = RGB(190, 192, 198), C_DESKLEG = RGB(26, 26, 30),
    C_MUSBG = RGB(20, 20, 22), C_MUSSIDE = RGB(10, 10, 12), C_MUSROW = RGB(44, 44, 48), C_MUSGRN = RGB(40, 200, 100),
    C_MUSTXT = RGB(200, 200, 204), C_MUSDIM = RGB(110, 110, 116);

static const int CX = 50, SEAT = 85, FLOOR = 100;   // his position; seat top; floor line (screen row 200)
static const int DESK_X0 = 58, DESK_X1 = 114, DESK_Y = 76;          // yellow desk top
static const int RISER_X0 = 82, RISER_X1 = 112, RISER_Y = 70;      // glass monitor stand on the desk
static const int MB_X = 70, MA_X = 102, M_Y = 37, M_W = 30, M_H = 22;  // dual monitors on one arm: music left, code right
// Longer than the other scenes on purpose: he prompts, Claude works, he says "continue", Claude works more.
static const uint32_t OFFICE_MS = 20000;
// three rounds: he types, hits Enter, Claude replies (crab runs) while he's on his phone
static const uint32_t T_P1_END = 2500, T_ENTER1 = 2800, B1_START = 2900, B1_END = 6900,   // long prompt
                      T_P2_START = 7300, T_P2_END = 8500, T_ENTER2 = 8800, B2_START = 8900, B2_END = 12900,  // 2 lines
                      T_P3_START = 13300, T_P3_END = 14300, T_ENTER3 = 14600, B3_START = 14700, B3_END = 18700;
static bool working(uint32_t t) {
  return (t >= B1_START && t < B1_END) || (t >= B2_START && t < B2_END) || (t >= B3_START && t < B3_END);
}
static uint32_t workMs(uint32_t t) {  // total running time so far (keeps the crab's position continuous)
  auto seg = [&](uint32_t a, uint32_t b) { return t <= a ? 0 : (t < b ? t - a : b - a); };
  return seg(B1_START, B1_END) + seg(B2_START, B2_END) + seg(B3_START, B3_END);
}

static void bigWindow(Grid& G, int x, int y, int w, int h) {
  G.px(x, y, w, h, C_OUT);
  G.px(x + 1, y + 1, w - 2, h - 2, C_SKY);
  G.px(x + 1, y + 1, w - 2, h / 2, C_SKY2);
  for (int bx = x + 1, i = 0; bx < x + w - 1; i++) {     // city skyline
    const int bw = 5 + (i * 3) % 5, bh = 8 + (i * 7) % 14;
    const int ww = bx + bw > x + w - 1 ? x + w - 1 - bx : bw;
    G.px(bx, y + h - 1 - bh, ww, bh, (i % 2) ? C_CITY2 : C_CITY);
    for (int wy = y + h - bh + 1; wy < y + h - 2; wy += 4)
      for (int wx = bx + 1; wx < bx + ww - 1; wx += 3) G.px(wx, wy, 1, 2, C_CITYWIN);
    bx += bw + 1;
  }
  G.px(x + w / 2, y, 1, h, C_OUT);                       // panes
  G.px(x, y + h / 2, w, 1, C_OUT);
}

static void room(Grid& G) {
  G.px(0, 0, 160, FLOOR, C_OWALL);
  for (int x = 0; x < 160; x += 20) G.px(x, 0, 1, FLOOR - 2, C_OWALL2);
  bigWindow(G, 4, 6, 86, 60);                       // one big window on the left, plain wall on the right
  G.px(0, FLOOR - 2, 160, 2, C_OWALL2);              // skirting
  G.px(0, FLOOR, 160, 20, C_CARPET);                 // same floor height as every scene
  for (int x = 0; x < 160; x += 6) G.px(x + ((x / 6) % 2) * 3, FLOOR + 5, 2, 1, C_CARPET2);
  for (int x = 3; x < 160; x += 6) G.px(x, FLOOR + 13, 2, 1, C_CARPET2);
}

// pink neon "Amplify" on the right wall, above the desk. Hand-drawn pixel letters (same on robot and
// preview): row 0 ascender, 1-5 x-height, 6-7 descender. Each letter pixel = 3x3 screen px; the bright
// core runs continuously through connected pixels like a bent glass tube.
static const char* NEON_GLYPHS[7][8] = {
    {".XX.", "X..X", "X..X", "XXXX", "X..X", "X..X", "....", "...."},        // A
    {".....", "XXXX.", "X.X.X", "X.X.X", "X.X.X", "X.X.X", ".....", "....."},  // m
    {"....", "XXX.", "X..X", "X..X", "X..X", "XXX.", "X...", "X..."},        // p
    {"X", "X", "X", "X", "X", "X", ".", "."},                                // l
    {"X", ".", "X", "X", "X", "X", ".", "."},                                // i
    {".XX", "X..", "XX.", "X..", "X..", "X..", "...", "..."},                // f
    {"....", "X..X", "X..X", "X..X", "X..X", ".XXX", "...X", "XXX."},        // y
};
static void neonSign(Grid& G, uint32_t t) {
  Gfx& g = G.g;
  const int P = 3, X0 = 210, Y0 = 22;
  // the tube path: every lit cell, letter by letter, column by column (snaking down/up), so a light
  // pulse can travel through the letters from A to y
  static int16_t cx_[160], cy_[160];
  static int N = 0;
  if (!N) {
    int x = X0, snake = 0;
    for (int k = 0; k < 7; k++) {
      int w = 0;
      while (NEON_GLYPHS[k][0][w]) w++;
      for (int c = 0; c < w; c++, snake ^= 1)
        for (int i = 0; i < 8; i++) {
          const int r = snake ? 7 - i : i;
          if (NEON_GLYPHS[k][r][c] == 'X') { cx_[N] = (int16_t)(x + c * P); cy_[N] = (int16_t)(Y0 + r * P); N++; }
        }
      x += (w + 1) * P;
    }
  }
  const int head = (int)((RT / 28) % (uint32_t)(N + 20));   // pulse runs through, short rest, again
  for (int pass = 0; pass < 3; pass++)                    // 0 glow, 1 tube, 2 bright core
    for (int i = 0; i < N; i++) {
      const int qx = cx_[i], qy = cy_[i], d = head - i;     // d: how far behind the pulse head
      const bool hot = d >= 0 && d < 3, warm = d >= 3 && d < 9;
      if (pass == 0) g.fillRect(qx - 2, qy - 2, P + 4, P + 4, C_NEONGLOW);
      else if (pass == 1) g.fillRect(qx, qy, P, P, hot ? C_LILAC : (warm ? C_LILAC2 : C_NEON));  // light purple pulse
      else if (!hot) g.fillRect(qx + 1, qy + 1, 1, 1, C_NEONHI);
    }
  // keep the tube looking continuous: core lines between neighbouring cells of the same letter
  int x = X0;
  for (int k = 0; k < 7; k++) {
    int w = 0;
    while (NEON_GLYPHS[k][0][w]) w++;
    for (int r = 0; r < 8; r++)
      for (int c = 0; c < w; c++) {
        if (NEON_GLYPHS[k][r][c] != 'X') continue;
        const int qx = x + c * P, qy = Y0 + r * P;
        if (c + 1 < w && NEON_GLYPHS[k][r][c + 1] == 'X') g.fillRect(qx + 2, qy + 1, P - 1, 1, C_NEONHI);
        if (r + 1 < 8 && NEON_GLYPHS[k][r + 1][c] == 'X') g.fillRect(qx + 1, qy + 2, 1, P - 1, C_NEONHI);
      }
    x += (w + 1) * P;
  }
}

// one transcript line: kind 0 = his prompt, 1 = Claude (first line, bullet), 2 = Claude continued, 3 = old,
// 4 = welcome box (ids 0-2 are its three rows), 5 = second line of a two-line prompt
struct ChatLine { int kind, id, shown; };
static int chatWidth(int kind, int id) {
  if (kind == 0) return id == 2 ? 20 : 12 + (id * 5) % 6;       // id 2 = the two-line follow-up (line 1)
  if (kind == 5) return 9;                                      // its second line
  return 6 + (id * 37 + 11) % 15;
}
static int buildChat(uint32_t t, ChatLine* L) {
  int n = 0;
  auto typed = [&](int id, uint32_t a, uint32_t b) {               // a prompt he types between a and b
    const int w = chatWidth(0, id);
    L[n++] = {0, id, t >= b ? -1 : (int)((t - a) * w / (b - a))};
  };
  auto reply = [&](int base, uint32_t a, uint32_t b) {             // Claude streams 6 lines between a and b
    const uint32_t per = (b - a) / 6, u = (t < b ? t : b) - a;
    const int k = (int)(u / per);
    for (int i = 0; i < 6 && i <= k; i++) {
      const int id = base + i, w = chatWidth(1, id);
      const int shown = (i < k || t >= b) ? -1 : (int)((u % per) * w / per);
      L[n++] = {i == 0 ? 1 : 2, id, shown};
    }
  };
  L[n++] = {4, 0, -1}; L[n++] = {4, 1, -1}; L[n++] = {4, 2, -1};    // welcome box (3 rows tall)
  typed(1, 0, T_P1_END);
  if (t >= B1_START) reply(10, B1_START, B1_END);
  if (t >= T_P2_START) {                                          // two-line follow-up: line 1 then line 2
    const uint32_t mid = T_P2_START + (T_P2_END - T_P2_START) * 2 / 3;
    if (t < mid) { const int w = chatWidth(0, 2); L[n++] = {0, 2, (int)((t - T_P2_START) * w / (mid - T_P2_START))}; }
    else {
      L[n++] = {0, 2, -1};
      const int w = chatWidth(5, 2);
      L[n++] = {5, 2, t >= T_P2_END ? -1 : (int)((t - mid) * w / (T_P2_END - mid))};
    }
  }
  if (t >= B2_START) reply(20, B2_START, B2_END);
  if (t >= T_P3_START) typed(3, T_P3_START, T_P3_END);
  if (t >= B3_START) reply(30, B3_START, B3_END);
  return n;
}
// session welcome box: orange frame, tiny Claude sprite, welcome text. Clipped to the screen as it scrolls.
static void welcomeBox(Grid& G, int bx, int by) {
  const int top = M_Y + 2, bot = M_Y + M_H - 2;
  auto P = [&](int x, int y, int w, int h, uint16_t c) {
    const int y0 = y < top ? top : y, y1 = (y + h > bot) ? bot : y + h;
    if (y1 > y0) G.px(x, y0, w, y1 - y0, c);
  };
  const int W = M_W - 4, H = 9;
  P(bx, by, W, 1, C_CLAWD); P(bx, by + H - 1, W, 1, C_CLAWD);
  P(bx, by, 1, H, C_CLAWD); P(bx + W - 1, by, 1, H, C_CLAWD);
  // tiny Claude (compact 12x8 px version), centred in the box
  const int sx = G.sx(bx + 2) + 1, sy = G.sy(by + 1) + 3, st = G.sy(top), sb = G.sy(bot);
  auto S = [&](int x, int y, int w, int h, uint16_t c) {
    const int y0 = y < st ? st : y, y1 = (y + h > sb) ? sb : y + h;
    if (y1 > y0) G.g.fillRect(x, y0, w, y1 - y0, c);
  };
  S(sx + 1, sy, 10, 6, C_CLAWD);
  S(sx, sy + 3, 1, 2, C_CLAWD); S(sx + 11, sy + 3, 1, 2, C_CLAWD);
  S(sx + 3, sy + 1, 1, 2, C_EYE); S(sx + 8, sy + 1, 1, 2, C_EYE);
  S(sx + 2, sy + 6, 1, 2, C_CLAWD); S(sx + 4, sy + 6, 1, 2, C_CLAWD);
  S(sx + 7, sy + 6, 1, 2, C_CLAWD); S(sx + 9, sy + 6, 1, 2, C_CLAWD);
  P(bx + 10, by + 3, 12, 1, C_TEXT);                             // "Welcome to Claude Code"
  P(bx + 10, by + 5, 9, 1, C_MUSDIM);
}

static void chat(Grid& G, uint32_t t) {
  ChatLine L[40];  // worst case: 3 welcome + 4 prompt lines + 3 replies x 6 = 25
  const int n = buildChat(t, L), rows = 6, first = n > rows ? n - rows : 0;
  const int x = MA_X + 3;
  for (int i = first; i < n; i++) {
    const ChatLine& c = L[i];
    const int y = M_Y + 3 + 3 * (i - first), w = chatWidth(c.kind, c.id);
    const int ww = c.shown < 0 ? w : clampi(c.shown, 0, w);
    if (c.kind == 0 || c.kind == 5) {                            // his prompt: ">" + light text on a bar
      G.px(x - 1, y - 1, M_W - 4, 3, C_PROMPTBG);
      if (c.kind == 0) G.px(x, y, 1, 1, C_K4);
      G.px(x + 2, y, ww, 1, C_TEXT);
      if (c.shown >= 0 && (RT / 250) % 2) G.px(x + 2 + ww, y - 1, 1, 3, C_TEXT);  // cursor while typing
    } else if (c.kind == 4) {
      if (c.id == 0 || i == first) welcomeBox(G, x - 1, y - 1 - 3 * c.id);
    } else if (c.kind == 3) {
      G.px(x + 2, y, w, 1, C_MUSDIM);
    } else {                                                     // Claude: orange bullet + reply text
      if (c.kind == 1) G.px(x, y, 1, 1, C_CLAWD);
      const int k = ww < 4 ? ww : 4;
      G.px(x + 2, y, k, 1, (c.id % 3 == 1) ? C_K3 : C_K4);
      if (ww > 5) G.px(x + 7, y, ww - 5, 1, (c.id % 4 == 2) ? C_K2 : C_K4);
    }
  }
}

// glass standing desk, monitor arm + dual monitors (A: code + Claude Code panel, B: music list), MacBook
static void desk(Grid& G, uint32_t t, bool enterFlash) {
  // yellow desk (side-on: front leg + back leg), cabinet and his backpack underneath
  G.px(DESK_X0 + 1, DESK_Y + 3, 3, FLOOR - DESK_Y - 3, C_DESKLEG);   // black legs
  G.px(DESK_X1 - 4, DESK_Y + 3, 3, FLOOR - DESK_Y - 3, C_DESKLEG);
  const int cabTop = DESK_Y + 5;                                 // drawer cabinet, almost up to the desk
  G.box(64, cabTop, 18, FLOOR - cabTop, C_CAB);
  for (int r = 1; r < 3; r++) G.px(65, cabTop + r * (FLOOR - cabTop) / 3, 16, 1, C_CAB2);
  for (int r = 0; r < 3; r++) G.px(64, cabTop + 2 + r * (FLOOR - cabTop) / 3, 1, 2, C_LEG);
  G.blob(75, FLOOR - 12, 13, 12, C_PACK, C_OUT);                // backpack on the floor, leaning on the cabinet
  G.px(77, FLOOR - 7, 9, 4, C_PACK2);
  G.px(79, FLOOR - 13, 4, 1, C_OUT);
  G.px(DESK_X0, DESK_Y, DESK_X1 - DESK_X0, 3, C_DESKY);
  G.px(DESK_X0, DESK_Y + 2, DESK_X1 - DESK_X0, 1, C_DESKY2);
  // glass monitor stand
  G.px(RISER_X0, RISER_Y, RISER_X1 - RISER_X0, 2, C_GLASSTOP);
  G.px(RISER_X0, RISER_Y, RISER_X1 - RISER_X0, 1, C_GLASSHI);
  G.px(RISER_X0, RISER_Y + 2, 2, DESK_Y - RISER_Y - 2, C_GLASSED);
  G.px(RISER_X1 - 2, RISER_Y + 2, 2, DESK_Y - RISER_Y - 2, C_GLASSED);
  // short monitor arm clamped to the stand, both screens on it
  G.px(103, RISER_Y - 3, 4, 3, C_LEG);
  G.px(104, M_Y + 8, 2, RISER_Y - 3 - (M_Y + 8), C_LEG);
  G.px(MB_X + M_W - 2, M_Y + 9, MA_X - (MB_X + M_W) + 4, 2, C_LEG);

  // right monitor: Claude Code chat. His prompts (with ">"), Claude's replies (orange bullet), scrolling.
  G.box(MA_X, M_Y, M_W, M_H, C_MON); G.px(MA_X + 2, M_Y + 2, M_W - 4, M_H - 4, C_SCR);
  chat(G, t);

  // left monitor: music app (no logo) - sidebar, track list with one playing, progress bar
  G.box(MB_X, M_Y, M_W, M_H, C_MON); G.px(MB_X + 2, M_Y + 2, M_W - 4, M_H - 4, C_MUSBG);
  G.px(MB_X + 2, M_Y + 2, 5, M_H - 4, C_MUSSIDE);
  for (int r = 0; r < 4; r++) G.px(MB_X + 3, M_Y + 4 + 3 * r, 3, 1, C_MUSDIM);
  static const uint16_t art[] = {RGB(220, 90, 120), RGB(90, 140, 230), RGB(240, 190, 70), RGB(120, 200, 170)};
  for (int r = 0; r < 4; r++) {
    const int y = M_Y + 3 + 3 * r;
    if (r == 1) G.px(MB_X + 8, y - 1, M_W - 11, 3, C_MUSROW);
    G.px(MB_X + 9, y, 2, 1, art[r]);
    G.px(MB_X + 12, y, 6 + (r * 5) % 7, 1, r == 1 ? C_MUSGRN : C_MUSTXT);
    G.px(MB_X + 22, y, 3, 1, C_MUSDIM);
  }
  const int pw = M_W - 12, pf = pw * 2 / 5;           // paused: bar stays still
  G.px(MB_X + 8, M_Y + M_H - 5, pw, 1, C_MUSDIM);
  G.px(MB_X + 8, M_Y + M_H - 5, pf, 1, C_MUSGRN);
  G.px(MB_X + 8 + pf, M_Y + M_H - 6, 1, 3, C_TEXT);

  // MacBook in side view, lid open facing him
  G.px(62, DESK_Y - 2, 16, 2, C_MAC); G.px(62, DESK_Y - 1, 16, 1, C_MAC2);
  G.px(77, DESK_Y - 14, 2, 13, C_MAC); G.px(78, DESK_Y - 15, 2, 2, C_MAC);
  G.px(77, DESK_Y - 14, 1, 13, C_MAC2);
  if (enterFlash) { G.px(66, DESK_Y - 3, 3, 1, C_TEXT); G.px(65, DESK_Y - 6, 1, 1, C_LED); G.px(69, DESK_Y - 6, 1, 1, C_LED); }
}

static void chair(Grid& G) {
  G.px(CX - 10, SEAT - 13, 4, 15, C_CHAIR);
  G.px(CX - 8, SEAT, 15, 3, C_CHAIR);
  G.px(CX - 1, SEAT + 3, 2, FLOOR - SEAT - 6, C_CHAIR);
  G.px(CX - 8, FLOOR - 4, 16, 1, C_CHAIR);
  G.px(CX - 9, FLOOR - 3, 3, 3, C_OUT); G.px(CX + 6, FLOOR - 3, 3, 3, C_OUT);
}

// arms: 0 typing, 1 Enter raised, 2 Enter down, 3 phone, 4 rest
static void me(Grid& G, int arms, uint32_t t) {
  const int cx = CX + ((arms == 3) ? -1 : 0);
  // one leg (side-on): thigh forward, shin down, white shoe with a blue dot
  G.box(CX - 3, SEAT - 5, 13, 5, C_PANTS);
  G.box(CX + 5, SEAT - 1, 5, FLOOR - 2 - SEAT + 1, C_PANTS);
  G.box(CX + 4, FLOOR - 3, 8, 3, C_SHOE);
  G.g.fillRect(G.sx(CX + 8), G.sy(FLOOR - 2), 2, 2, C_SHOE2);
  // light yellow tee
  const int shirtTop = SEAT - 15, headTop = shirtTop - 12;
  G.box(cx - 5, shirtTop, 10, 12, C_SHIRTY);
  G.px(cx - 4, shirtTop + 9, 8, 2, C_SHIRTY2);
  bus::sideHead(G, cx, headTop, +1, arms != 4 && arms != 1);
  // arm: short sleeve, upper arm, forearm to the MacBook keyboard
  G.box(cx - 1, shirtTop + 2, 5, 4, C_SHIRTY);
  if (arms == 3) {                                         // folded up holding the phone (Canyon)
    G.box(cx + 3, shirtTop + 4, 5, 3, C_BODY);             // upper arm
    G.box(cx + 5, shirtTop, 3, 7, C_BODY);                 // forearm up
    canyonPhone(G, cx + 9, shirtTop - 6, 4, 8);            // phone, held out in front of his face
    G.px(cx + 10, shirtTop - 5 + (int)((RT / 140) % 5), 2, 1, C_TEXT);  // scrolling feed
    G.box(cx + 6, shirtTop - 2, 4, 4, C_BODY);             // hand gripping the side of the phone
  } else {
    G.box(cx + 3, shirtTop + 4, 6, 3, C_BODY);             // upper arm to the elbow
    if (arms == 1) {                                       // hand up, about to smash Enter
      G.box(cx + 8, DESK_Y - 11, 3, 8, C_BODY);
      G.box(cx + 9, DESK_Y - 12, 4, 3, C_BODY);
    } else {
      const int hy = DESK_Y - 5 + (arms == 0 ? (int)((RT / 110) % 2) : 1);
      G.box(cx + 8, hy, 8, 3, C_BODY);                     // forearm + hand on the keys
    }
  }
}

// Claude crab, matching the reference sprite cell for cell (1 cell = 1 grid px): 12x8 body, 2x2 arms,
// 1x2 eyes, four 1x2 legs in two pairs. Bottom-centre at (x, y). look = eyes up-right at the code screen.
static void clawd(Grid& G, int x, int y, int dir, int step, bool look) {
  G.px(x - 6, y - 10, 12, 8, C_CLAWD);                     // body
  G.px(x - 8, y - 6, 2, 2, C_CLAWD); G.px(x + 6, y - 6, 2, 2, C_CLAWD);   // arms
  const int e = look ? +1 : dir, ey = look ? y - 9 : y - 8;  // looking: up and right, at the Claude screen
  G.px(x - 4 + e, ey, 1, 2, C_EYE); G.px(x + 3 + e, ey, 1, 2, C_EYE);   // eyes
  const int lx[] = {-5, -3, 2, 4};
  for (int i = 0; i < 4; i++) G.px(x + lx[i], y - 2, 1, ((i + step) % 2) ? 1 : 2, C_CLAWD);
}
}  // namespace office

static constexpr Slow OFFICE_SLOW[] = {{0, 2500, 15}, {2900, 6900, 21}, {7300, 8500, 15}, {8900, 12900, 21}, {13300, 14300, 15}, {14700, 18700, 21}};   // typing prompts, Claude working
static bool sceneOffice(Gfx& g, uint32_t rt) {
  RT = rt;
  const uint32_t t = storyT(rt, OFFICE_SLOW);
  using namespace office;
  Grid G(g, 2);
  room(G);
  neonSign(G, t);
  chair(G);

  const bool flash = (t >= T_ENTER1 && t < T_ENTER1 + 300) || (t >= T_ENTER2 && t < T_ENTER2 + 300) ||
                     (t >= T_ENTER3 && t < T_ENTER3 + 300);
  desk(G, t, flash);

  // 0 typing, 1 hand up for Enter, 2 Enter down, 3 phone, 4 rest
  int arms = 0;
  if (t < T_P1_END) arms = 0;
  else if (t < T_ENTER1) arms = 1;
  else if (t < T_ENTER1 + 500) arms = 2;
  else if (t < B1_END + 200) arms = 3;
  else if (t < T_P2_START) arms = 4;
  else if (t < T_P2_END) arms = 0;
  else if (t < T_ENTER2) arms = 1;
  else if (t < T_ENTER2 + 500) arms = 2;
  else if (t < B2_END + 200) arms = 3;
  else if (t < T_P3_START) arms = 4;
  else if (t < T_P3_END) arms = 0;
  else if (t < T_ENTER3) arms = 1;
  else if (t < T_ENTER3 + 500) arms = 2;
  else if (t < B3_END + 200) arms = 3;
  else arms = 4;
  me(G, arms, t);

  // Claude lives on the desk: runs while its screen is moving, stops and looks up at it when it pauses
  const int X0 = 91, X1 = 103, span = X1 - X0;
  const uint32_t w = workMs(t);
  const int lap = (int)(w / 30) % (2 * span);             // back and forth along the desk
  const int x = lap < span ? X0 + lap : X1 - (lap - span);
  const bool run = working(t);
  office::clawd(G, x, RISER_Y, lap < span ? +1 : -1, run ? (int)((RT / 90) % 2) : 0, !run);
  return t >= OFFICE_MS;
}

// =================================================================== LUNCH at SIG-CAFE (160x120 grid, 2 px)
// He walks in, orders xoi from the girl at the counter, carries the bowl out to the steel tables and eats. 20 s.
namespace lunch {
// lunch outfit: light khaki trousers, light blue shirt with rolled-up sleeves, no headphones
static constexpr uint16_t C_TROUSER = C_KHAKI, C_TROUSER2 = C_KHAKI2,  // light khaki, same as the bus outfit
    C_TEEG = RGB(166, 206, 240), C_TEEG2 = RGB(138, 180, 222), C_CUFF = RGB(206, 230, 252), C_CAFEWALL = RGB(240, 226, 200), C_CAFEWALL2 = RGB(226, 208, 178),
    C_CAFEFLOOR = RGB(176, 140, 104), C_CAFEFLOOR2 = RGB(156, 120, 88), C_FASCIA = RGB(34, 96, 64), C_FASCIA2 = RGB(24, 70, 46),
    C_SIGNCREAM = RGB(250, 240, 210), C_COUNTER = RGB(150, 100, 64), C_COUNTER2 = RGB(120, 78, 48),
    C_MENU = RGB(40, 44, 40), C_STEELP = RGB(200, 206, 214), C_STEELP2 = RGB(150, 156, 166),
    C_BOWL = RGB(206, 160, 112), C_BOWLRIM = RGB(232, 196, 150), C_BOWL2 = RGB(176, 132, 90),
    C_CHALK = RGB(40, 104, 66), C_CHALK2 = RGB(28, 80, 50), C_WOOD = RGB(160, 110, 66),
    C_RICE = RGB(250, 246, 226), C_VEG = RGB(90, 176, 70), C_ONION = RGB(214, 160, 70), C_PORK = RGB(138, 78, 48),
    C_YOLK = RGB(250, 196, 50), C_FLOSS = RGB(204, 156, 104),
    C_GIRLTOP = RGB(250, 214, 226), C_HAIRTIE = RGB(230, 70, 110), C_APRON = RGB(40, 110, 72), C_GIRLHAIR = RGB(70, 44, 34),
    C_STEAM = RGB(236, 240, 244), C_LAMP = RGB(250, 220, 140);

static const int FLOOR = 100, CAFE_R = 56, COUNTER_Y = 76, TABLE_Y = 78, SEAT = 86;
static const int ORDER_X = 46, MY_SEAT_X = 89;  // where he stands to order; where he sits
static const uint32_t LUNCH_MS = 20000, T_DOOR = 3200, T_COUNTER = 4200, T_ORDER = 4400, T_OK = 5600,
                      T_PREP = 6400, T_SCOOP = 6900, T_BACK = 7500, T_ONCOUNTER = 8000, T_TAKE = 8500,
                      T_OUT = 8700, T_SIT = 11300, T_DOWN = 11700, T_EAT = 12000, T_DONE = 19000;

// "SIG-CAFE" in hand-drawn block capitals (same pixels on robot and preview), 3 px per letter pixel
static const char* SIGN_GLYPHS[8][5] = {
    {"XXXX", "X...", "XXXX", "...X", "XXXX"}, {"XXX", ".X.", ".X.", ".X.", "XXX"},
    {"XXXX", "X...", "X.XX", "X..X", "XXXX"}, {"...", "...", "XXX", "...", "..."},
    {"XXXX", "X...", "X...", "X...", "XXXX"}, {".XX.", "X..X", "XXXX", "X..X", "X..X"},
    {"XXXX", "X...", "XXX.", "X...", "X..."}, {"XXXX", "X...", "XXX.", "X...", "XXXX"}};
static void cafeSign(Grid& G) {
  Gfx& g = G.g;
  G.px(0, 12, CAFE_R + 6, 18, C_FASCIA2);
  G.px(0, 13, CAFE_R + 6, 16, C_FASCIA);
  int total = 0;
  for (int k = 0; k < 8; k++) { int w = 0; while (SIGN_GLYPHS[k][0][w]) w++; total += (w + 1) * 3; }
  int x = G.sx((CAFE_R + 6) / 2) - (total - 3) / 2;
  const int y = G.sy(21) - 7;
  for (int k = 0; k < 8; k++) {
    int w = 0;
    while (SIGN_GLYPHS[k][0][w]) w++;
    for (int r = 0; r < 5; r++)
      for (int c = 0; c < w; c++)
        if (SIGN_GLYPHS[k][r][c] == 'X') { g.fillRect(x + c * 3 + 1, y + r * 3 + 1, 3, 3, C_FASCIA2); g.fillRect(x + c * 3, y + r * 3, 3, 3, C_SIGNCREAM); }
    x += (w + 1) * 3;
  }
}

// light brown bowl (contents not shown), top-left at (x, y): 7 wide, 4 tall
static void bowl(Grid& G, int x, int y) {
  G.px(x - 1, y, 9, 1, C_OUT);
  G.px(x, y, 7, 1, C_BOWLRIM);
  G.px(x - 1, y + 1, 1, 1, C_OUT); G.px(x + 7, y + 1, 1, 1, C_OUT);
  G.px(x, y + 1, 7, 1, C_BOWL);
  G.px(x, y + 2, 1, 1, C_OUT); G.px(x + 6, y + 2, 1, 1, C_OUT);
  G.px(x + 1, y + 2, 5, 1, C_BOWL2);
  G.px(x + 1, y + 3, 5, 1, C_OUT);
}

static void bubble(Grid& G, int x, int y, int w, int h, bool tailLeft) {
  G.blob(x, y, w, h, C_TEXT, C_OUT);
  const int tx = tailLeft ? x + 2 : x + w - 4;
  G.px(tx, y + h - 1, 2, 2, C_TEXT); G.px(tx + (tailLeft ? -1 : 2), y + h + 1, 1, 1, C_OUT);
  G.px(tx, y + h + 1, 2, 1, C_OUT);
}

// green A-frame chalk board by the door: "XOI", a xoi picture with its toppings, chalk lines
static void aBoard(Grid& G) {
  Gfx& g = G.g;
  const int bx = 66, top = 76, H = 22;
  for (int r = 0; r < H; r++) {                         // slightly wider at the bottom, like an A-frame
    const int inset = (H - r) / 6;
    G.px(bx + inset, top + r, 15 - 2 * inset, 1, C_WOOD);
    if (r > 0 && r < H - 1) G.px(bx + inset + 1, top + r, 13 - 2 * inset, 1, C_CHALK);
  }
  G.px(bx, top + H, 1, 2, C_WOOD); G.px(bx + 14, top + H, 1, 2, C_WOOD);
  const int cx = G.sx(bx) + 15, ty = G.sy(top) + 4;
  g.text("XOI", cx - 8, ty, C_TEXT, F_SMALL);
  // the xoi picture (screen px): bowl, rice dome, toppings
  const int py = ty + 14;
  g.fillRect(cx - 7, py + 4, 14, 3, C_BOWL); g.fillRect(cx - 5, py + 7, 10, 2, C_BOWL2);
  g.fillRect(cx - 7, py + 4, 14, 1, C_BOWLRIM);
  g.fillRect(cx - 6, py, 12, 4, C_RICE); g.fillRect(cx - 4, py - 1, 8, 1, C_RICE);
  g.fillRect(cx - 5, py + 1, 2, 1, C_VEG); g.fillRect(cx + 3, py, 2, 1, C_VEG);          // veggie
  g.fillRect(cx - 2, py - 1, 1, 1, C_ONION); g.fillRect(cx + 1, py + 2, 1, 1, C_ONION);
  g.fillRect(cx + 4, py + 2, 1, 1, C_ONION);                                             // fried onion
  g.fillRect(cx - 3, py + 2, 2, 2, C_PORK); g.fillRect(cx + 2, py + 1, 2, 1, C_PORK);    // braised pork
  g.fillRect(cx - 1, py, 3, 2, C_RICE); g.fillRect(cx, py, 1, 1, C_YOLK);               // egg
  g.fillRect(cx - 6, py + 3, 3, 1, C_FLOSS); g.fillRect(cx + 4, py + 3, 2, 1, C_FLOSS);  // pork floss
  // chalk "deal" text lines
  g.fillRect(cx - 9, py + 13, 18, 1, C_TEXT);
  g.fillRect(cx - 7, py + 17, 14, 1, C_SIGNCREAM);
  g.fillRect(cx - 5, py + 21, 10, 1, C_TEXT);
}

static void steelChair(Grid& G, int x, bool faceRight) {  // x = seat left edge, seat 9 wide
  const int bk = faceRight ? x - 2 : x + 8;
  G.box(bk, SEAT - 13, 3, 15, C_STEELP);                 // backrest
  G.px(bk + 1, SEAT - 10, 1, 1, C_STEELP2); G.px(bk + 1, SEAT - 6, 1, 1, C_STEELP2);
  G.px(x + 1, SEAT + 2, 2, FLOOR - SEAT - 2, C_OUT);       // legs
  G.px(x + 6, SEAT + 2, 2, FLOOR - SEAT - 2, C_OUT);
  G.px(x + 1, SEAT + 2, 1, FLOOR - SEAT - 3, C_STEELP2);
  G.px(x + 6, SEAT + 2, 1, FLOOR - SEAT - 3, C_STEELP2);
  G.box(x, SEAT, 9, 3, C_STEELP);                          // seat
}
static void steelTable(Grid& G, int x) {                 // top 13 wide
  G.box(x + 5, TABLE_Y + 2, 3, FLOOR - TABLE_Y - 4, C_STEELP2);
  G.box(x + 2, FLOOR - 3, 9, 3, C_STEELP);
  G.box(x, TABLE_Y, 13, 3, C_STEELP);
  G.px(x + 1, TABLE_Y + 1, 11, 1, C_TEXT);
}

static void scenery(Grid& G, uint32_t t) {
  // street outside (right)
  G.px(CAFE_R, 0, 160 - CAFE_R, 30, C_SKY2);
  G.px(CAFE_R, 30, 160 - CAFE_R, 32, C_SKY);
  const int bx[] = {64, 80, 92, 110, 124, 140, 152}, bw[] = {14, 10, 16, 12, 14, 10, 10}, bh[] = {26, 36, 20, 30, 24, 34, 18};
  for (int i = 0; i < 7; i++) {
    G.px(bx[i], 62 - bh[i], bw[i], bh[i], (i % 2) ? C_CITY2 : C_CITY);
    for (int wy = 62 - bh[i] + 3; wy < 59; wy += 5)
      for (int wx = bx[i] + 2; wx < bx[i] + bw[i] - 2; wx += 4) G.px(wx, wy, 2, 2, C_CITYWIN);
  }
  G.px(CAFE_R, 62, 160 - CAFE_R, 18, C_ROAD);
  for (int x = CAFE_R + 4; x < 160; x += 16) G.px(x, 70, 8, 1, C_LANE);
  G.px(CAFE_R, 80, 160 - CAFE_R, 2, C_KERB);
  G.px(CAFE_R, 82, 160 - CAFE_R, 18, C_PATH);
  G.px(CAFE_R, FLOOR, 160 - CAFE_R, 20, C_PATH);         // floor strip starts at screen row 200 like every scene
  for (int x = CAFE_R; x < 160; x += 12) G.px(x, FLOOR, 1, 20, C_PATH2);
  G.px(CAFE_R, FLOOR + 6, 160 - CAFE_R, 1, C_PATH2);
  // cafe: building above, green sign, cut-away interior
  G.px(0, 0, CAFE_R + 6, 12, C_CAFEWALL2);
  for (int x = 4; x < CAFE_R; x += 12) G.px(x, 3, 6, 6, C_GLASS2);
  cafeSign(G);
  G.px(0, 30, CAFE_R, FLOOR - 30, C_CAFEWALL);
  G.px(0, 30, CAFE_R, 2, C_CAFEWALL2);
  G.px(0, FLOOR, CAFE_R, 20, C_CAFEFLOOR);
  for (int x = 0; x < CAFE_R; x += 8) G.px(x, FLOOR, 1, 20, C_CAFEFLOOR2);
  G.px(0, FLOOR + 8, CAFE_R, 1, C_CAFEFLOOR2);
  // menu board + pendant lamps
  G.box(26, 36, 24, 13, C_MENU);
  for (int r = 0; r < 3; r++) { G.px(29, 39 + 3 * r, 8 + (r * 3) % 5, 1, C_SIGNCREAM); G.px(42, 39 + 3 * r, 4, 1, C_YOLK); }
  const int lamps[] = {14, 40};
  for (int lx : lamps) { G.px(lx, 32, 1, 6, C_OUT); G.px(lx - 3, 38, 7, 2, C_FASCIA); G.px(lx - 1, 40, 3, 1, C_LAMP); }
  // back bench with the rice steamer, a little steam
  G.px(0, 70, 12, FLOOR - 70, C_COUNTER2);
  G.box(2, 60, 9, 10, C_STEELP);
  G.px(1, 59, 11, 2, C_STEELP2);
  const int s = (int)((RT / 300) % 3);
  G.px(4 + s, 55 - s, 2, 2, C_STEAM); G.px(7 - s, 52 - s, 2, 2, C_STEAM);
  // side wall with the door (open glass door)
  G.px(CAFE_R, 30, 6, 30, C_CAFEWALL2);
  G.px(CAFE_R, 30, 1, FLOOR - 30, C_OUT);
  G.px(CAFE_R + 6, 60, 2, FLOOR - 60, C_OUT);
  G.px(CAFE_R + 6, 61, 2, FLOOR - 62, C_SHELTER);
}

static void counter(Grid& G) {
  G.px(4, COUNTER_Y, 36, 2, C_COUNTER2);
  G.px(6, COUNTER_Y + 2, 32, FLOOR - COUNTER_Y - 2, C_COUNTER);
  for (int x = 10; x < 38; x += 7) G.px(x, COUNTER_Y + 4, 1, FLOOR - COUNTER_Y - 6, C_COUNTER2);
  G.box(8, COUNTER_Y - 6, 7, 6, C_PHONE);                  // till
  G.px(9, COUNTER_Y - 5, 5, 2, C_GREEN);
}

// the girl behind the counter (lower half hidden by the counter)
static void girl(Grid& G, int cx, int dir, bool holdingBowl, bool scoop, uint32_t t) {
  auto FX = [&](int dx, int w) { return dir > 0 ? cx + dx : cx - dx - w; };
  const int top = 64, headTop = 52;
  G.box(FX(-5, 10), top, 10, 16, C_GIRLTOP);
  G.px(FX(1, 4), top + 2, 4, 14, C_APRON);
  G.box(FX(-8, 16), headTop, 16, 13, C_BODY);
  // hair pulled back into a tied ponytail
  G.px(FX(-7, 14), headTop + 1, 14, 3, C_GIRLHAIR);
  G.px(FX(-8, 5), headTop + 1, 5, 6, C_GIRLHAIR);
  G.px(FX(-10, 2), headTop + 3, 2, 3, C_HAIRTIE);          // hair tie
  G.px(FX(-13, 4), headTop + 3, 4, 4, C_GIRLHAIR);         // tail: hangs from the tie, tapering
  G.px(FX(-13, 3), headTop + 7, 3, 4, C_GIRLHAIR);
  G.px(FX(-12, 2), headTop + 11, 2, 3, C_GIRLHAIR);
  G.px(FX(4, 2), headTop + 6, 2, 2, C_EYE);
  G.px(FX(2, 2), headTop + 9, 2, 1, C_BLUSH);
  G.px(FX(5, 2), headTop + 10, 2, 1, C_EYE);
  if (holdingBowl) {
    G.box(FX(1, 7), top + 5, 7, 3, C_BODY);
    bowl(G, FX(6, 7), top + 1);
  } else if (scoop) {
    const int up = (int)((RT / 200) % 2);
    G.box(FX(1, 7), top + 3 - up * 2, 7, 3, C_BODY);
  } else {
    G.box(FX(-2, 4), top + 2, 4, 9, C_GIRLTOP);
  }
}

// him walking side-on in the office outfit; bowl = carrying the xoi in front of him
static void walker(Grid& G, int cx, int dir, int pose, bool carry) {
  auto FX = [&](int dx, int w) { return dir > 0 ? cx + dx : cx - dx - w; };
  const int feet = FLOOR, shirtTop = feet - 22, hips = shirtTop + 9, headTop = shirtTop - 12;
  const bool walking = pose == 1 || pose == 2;
  int front = -2, back = -2;
  if (pose == 1) { front = 1; back = -5; }
  if (pose == 2) { front = -4; back = 0; }
  if (walking) {
    G.box(FX(back, 4), hips, 4, feet - 2 - hips, C_TROUSER2);
    G.box(FX(back - 1, 6), feet - 3, 6, 3, C_SHOE);
  }
  G.box(FX(front, 4), hips, 4, feet - 2 - hips, C_TROUSER);
  G.box(FX(front - 1, 6), feet - 3, 6, 3, C_SHOE);
  G.g.fillRect(G.sx(FX(front + 2, 1)), G.sy(feet - 2), 2, 2, C_SHOE2);
  G.box(FX(-5, 10), shirtTop, 10, 10, C_TEEG);
  G.px(FX(-4, 8), shirtTop + 7, 8, 2, C_TEEG2);
  bus::sideHead(G, cx, headTop, dir, carry, false);
  if (carry) {
    G.box(FX(-2, 4), shirtTop + 1, 4, 3, C_TEEG); G.px(FX(-1, 2), shirtTop + 2, 2, 1, C_CUFF);  // rolled sleeve
    G.box(FX(1, 6), shirtTop + 4, 6, 3, C_BODY);
    bowl(G, FX(5, 7), shirtTop + 1);
  } else {
    const int swing = (pose == 1) ? 1 : (pose == 2 ? -1 : 0);
    G.box(FX(-2 + swing, 4), shirtTop + 3, 4, 6, C_BODY);                     // bare forearm
    G.box(FX(-2 + swing, 4), shirtTop + 1, 4, 3, C_TEEG);                     // rolled-up sleeve
    G.px(FX(-1 + swing, 2), shirtTop + 2, 2, 1, C_CUFF);
  }
}

// him seated on the steel chair facing the table. mode 0 scoop (hand at bowl), 1 spoon at mouth,
// 2 chewing (hand down), 3 holding the bowl over the table, 4 relaxed
static void sitter(Grid& G, int cx, int mode, uint32_t t) {
  G.box(cx - 3, SEAT - 5, 13, 5, C_TROUSER);
  G.box(cx + 5, SEAT - 1, 5, FLOOR - 2 - SEAT + 1, C_TROUSER);
  G.box(cx + 4, FLOOR - 3, 8, 3, C_SHOE);
  G.g.fillRect(G.sx(cx + 8), G.sy(FLOOR - 2), 2, 2, C_SHOE2);
  const int shirtTop = SEAT - 15, bob = (mode == 2) ? (int)((RT / 160) % 2) : 0, headTop = shirtTop - 12 + bob;
  G.box(cx - 5, shirtTop, 10, 12, C_TEEG);
  G.px(cx - 4, shirtTop + 9, 8, 2, C_TEEG2);
  bus::sideHead(G, cx, headTop, +1, mode == 0 || mode == 3, false);
  G.box(cx - 1, shirtTop + 2, 5, 3, C_TEEG);              // rolled-up sleeve
  G.px(cx, shirtTop + 3, 3, 1, C_CUFF);
  if (mode == 1) {                                         // spoon up to his mouth
    G.box(cx + 3, shirtTop + 4, 5, 3, C_BODY);
    G.box(cx + 6, shirtTop - 2, 3, 9, C_BODY);
    G.px(cx + 8, headTop + 9, 3, 1, C_STEELP2);
  } else if (mode == 3) {
    G.box(cx + 3, shirtTop + 4, 9, 3, C_BODY);
    bowl(G, cx + 10, TABLE_Y - 6);
  } else {
    const int hx = mode == 0 ? cx + 11 : cx + 8;
    G.box(cx + 3, shirtTop + 4, 6, 3, C_BODY);
    G.box(cx + 8, TABLE_Y - 4, hx - cx - 5, 3, C_BODY);
    if (mode == 0) G.px(hx + 2, TABLE_Y - 5, 2, 1, C_STEELP2);  // spoon in the bowl
  }
}
}  // namespace lunch

static constexpr Slow LUNCH_SLOW[] = {{12000, 19000, 24}};   // eating
static bool sceneLunch(Gfx& g, uint32_t rt) {
  RT = rt;
  const uint32_t t = storyT(rt, LUNCH_SLOW);
  using namespace lunch;
  Grid G(g, 2);
  scenery(G, t);

  // the girl: waits, then goes to the steamer, scoops, brings the bowl back
  int gx = 24, gdir = +1;
  bool gBowl = false, gScoop = false;
  if (t >= T_PREP && t < T_SCOOP) { gx = lerpi(24, 14, t - T_PREP, T_SCOOP - T_PREP); gdir = -1; }
  else if (t >= T_SCOOP && t < T_BACK) { gx = 14; gdir = -1; gScoop = true; }
  else if (t >= T_BACK && t < T_ONCOUNTER) { gx = lerpi(14, 24, t - T_BACK, T_ONCOUNTER - T_BACK); gBowl = true; }
  girl(G, gx, gdir, gBowl, gScoop, t);
  counter(G);
  if (t >= T_ONCOUNTER && t < T_TAKE) bowl(G, 33, COUNTER_Y - 4);

  // outdoor furniture: two steel tables, four chairs
  steelChair(G, MY_SEAT_X - 4, true);  steelTable(G, 97);  steelChair(G, 112, false);
  steelChair(G, 125, true);            steelTable(G, 136); steelChair(G, 151, false);
  aBoard(G);

  // him
  const int step = 1 + (int)((t / 160) % 2);
  if (t < T_DOOR) {
    walker(G, lerpi(172, CAFE_R + 3, t, T_DOOR), -1, step, false);
  } else if (t < T_COUNTER) {
    walker(G, lerpi(CAFE_R + 3, ORDER_X, t - T_DOOR, T_COUNTER - T_DOOR), -1, step, false);
  } else if (t < T_TAKE) {
    walker(G, ORDER_X, -1, 0, false);
  } else if (t < T_OUT) {
    walker(G, ORDER_X, -1, 0, true);                       // picks up the bowl
  } else if (t < T_SIT) {
    walker(G, lerpi(ORDER_X, MY_SEAT_X, t - T_OUT, T_SIT - T_OUT), +1, step, true);
  } else {
    int mode = 4;
    if (t < T_DOWN) mode = 3;
    else if (t >= T_EAT && t < T_DONE) {
      const uint32_t c = (t - T_EAT) % 1400;
      mode = c < 500 ? 0 : (c < 900 ? 1 : 2);
    }
    if (mode != 3) bowl(G, MY_SEAT_X + 11, TABLE_Y - 4);
    sitter(G, MY_SEAT_X, mode, t);
  }

  // speech: he orders xoi, she says ok
  if (t >= T_ORDER && t < T_OK + 200) {
    bubble(G, ORDER_X - 7, 50, 15, 11, false);
    bowl(G, ORDER_X - 4, 54);
  }
  if (t >= T_OK && t < T_PREP) {
    bubble(G, 26, 40, 11, 10, true);
    G.px(28, 45, 2, 2, C_GREEN); G.px(30, 47, 2, 1, C_GREEN); G.px(32, 45, 1, 2, C_GREEN); G.px(33, 43, 1, 2, C_GREEN);
  }
  return t >= LUNCH_MS;
}

// =================================================================== COFFEE at QUICK BROWN FOX (160x120, 2 px)
// Coffee run with two (taller) colleagues: order, everyone tries to pay, chit-chat on the bench, pick up, back
// to the office. 20 s.
namespace coffee {
static constexpr uint16_t C_QBF = RGB(126, 84, 54), C_QBF2 = RGB(100, 64, 40), C_QBFSIGN = RGB(64, 40, 26),
    C_CREAM = RGB(246, 236, 210), C_FOX = RGB(232, 120, 44), C_AWN = RGB(196, 140, 96),
    C_GREYHAIR = RGB(200, 200, 206), C_GREYHAIR2 = RGB(130, 130, 138), C_CLAUDETEE = RGB(244, 238, 222),
    C_NAVY = RGB(36, 44, 78), C_NAVY2 = RGB(28, 34, 62), C_DARKPANT = RGB(60, 62, 70), C_BEIGE = RGB(214, 196, 160),
    C_BEIGE2 = RGB(190, 172, 136), C_SHOEDK = RGB(40, 40, 44), C_TEEGREY = RGB(142, 146, 156),
    C_TEEGREY2 = RGB(120, 124, 134), C_CUFFG = RGB(176, 180, 190), C_BLACKCOF = RGB(30, 18, 12),
    C_CREMA = RGB(150, 98, 56), C_MOCHA = RGB(140, 88, 56), C_FOAM = RGB(240, 230, 214), C_CUPGLASS = RGB(214, 230, 238),
    C_PLANET1 = RGB(246, 92, 170), C_PLANET2 = RGB(150, 80, 230), C_PLANET3 = RGB(80, 120, 240),
    C_PIXGREEN = RGB(198, 228, 184), C_PIXGREEN2 = RGB(150, 178, 142),
    C_SHOPA = RGB(240, 228, 200), C_SHOPB = RGB(40, 96, 72), C_SHOPC = RGB(140, 50, 56), C_UPPER = RGB(170, 150, 136),
    C_UPPER2 = RGB(150, 160, 176), C_WARM = RGB(250, 214, 140), C_YOLKISH = RGB(244, 196, 70),
    C_TRUNK = RGB(110, 76, 50), C_TRUNK2 = RGB(84, 56, 36), C_LEAF = RGB(76, 150, 76), C_LEAF2 = RGB(48, 110, 56),
    C_LEAFHI = RGB(120, 190, 104),
    C_SALMON = RGB(244, 150, 128), C_SALMON2 = RGB(222, 126, 106), C_SLATE = RGB(78, 84, 100), C_SLATE2 = RGB(60, 64, 78),
    C_CROP = RGB(150, 130, 104), C_CROP2 = RGB(176, 166, 150), C_STUBBLE = RGB(196, 178, 160),
    C_SHAVE = RGB(96, 96, 104), C_CAP = RGB(30, 30, 36),
    C_SHORTW = RGB(246, 246, 242), C_SHORTW2 = RGB(214, 214, 208),
    C_SLICK = RGB(178, 174, 168), C_SLICK2 = RGB(140, 136, 130), C_WAVY = RGB(86, 60, 40), C_WAVY2 = RGB(64, 44, 30);

static const int FLOOR = 100, LEDGE_Y = 80;
enum { HAIR_ME = 0, HAIR_GREY = 1, HAIR_DARK = 2, HAIR_CROP = 3, HAIR_LONG = 4, HAIR_FRINGE = 5, HAIR_TWOBLOCK = 6,
       HAIR_CAP = 7, HAIR_SLICK = 8, HAIR_WAVY = 9 };
enum { CUP_MOCHA = 0, CUP_LONGBLACK = 1, CUP_ESPRESSO = 2 };
struct Person {
  int legs, torso, bodyW, hair; bool glasses; int logo, cup, phone; bool watch;  // phone 0 Canyon, 1 black, 2 light green
  uint16_t shirt, shirt2, pants, pants2, shoe;
  bool shorts;
};
// me: normal height; the colleagues are ~1.5x taller
static const Person ME   = {13, 10, 10, HAIR_ME, true, 0, CUP_MOCHA, 0, false,
                            C_TEEGREY, C_TEEGREY2, C_KHAKI, C_KHAKI2, C_SHOE};
static const Person GREY = {21, 15, 12, HAIR_GREY, false, 1, CUP_LONGBLACK, 2, false,
                            C_SALMON, C_SALMON2, C_DARKPANT, C_SHOEDK, C_SHOEDK};
static const Person DARK = {21, 15, 12, HAIR_DARK, true, 2, CUP_ESPRESSO, 1, true,
                            C_BEIGE, C_BEIGE2, C_SHORTW, C_SHORTW2, C_SHOEDK, true};

static const uint32_t COFFEE_MS = 20000, T_ARRIVE = 3500, T_ORD1 = 3600, T_ORD2 = 4300, T_REPLY = 5000,
                      T_PAY = 5800, T_BEEP = 6900, T_TOBENCH = 7400, T_SIT = 8200, T_CALL = 14400, T_UP = 15200, T_PICK = 16000, T_GOT = 16200,
                      T_LEAVE = 17600;
static const int QX[3] = {40, 54, 67};      // queue spots at the hatch: me, grey, dark (dark at the front)
static const int BX[3] = {20, 34, 48};       // waiting under the tree: me, grey (middle), dark

// "QUICK BROWN FOX", hand-drawn block capitals at 2 px per pixel
static const char* QBF_GLYPHS[15][5] = {
    {".XX.", "X..X", "X..X", "X.X.", ".X.X"}, {"X..X", "X..X", "X..X", "X..X", ".XX."},
    {"XXX", ".X.", ".X.", ".X.", "XXX"},      {".XXX", "X...", "X...", "X...", ".XXX"},
    {"X..X", "X.X.", "XX..", "X.X.", "X..X"}, {".", ".", ".", ".", "."},
    {"XXX.", "X..X", "XXX.", "X..X", "XXX."}, {"XXX.", "X..X", "XXX.", "X.X.", "X..X"},
    {".XX.", "X..X", "X..X", "X..X", ".XX."}, {"X...X", "X...X", "X.X.X", "X.X.X", ".X.X."},
    {"X..X", "XX.X", "X.XX", "X..X", "X..X"}, {".", ".", ".", ".", "."},
    {"XXXX", "X...", "XXX.", "X...", "X..."}, {".XX.", "X..X", "X..X", "X..X", ".XX."},
    {"X..X", "X..X", ".XX.", "X..X", "X..X"}};
static void sign(Grid& G) {
  Gfx& g = G.g;
  G.px(70, 20, 70, 14, C_QBFSIGN);
  int total = 0;
  for (int k = 0; k < 15; k++) { int w = 0; while (QBF_GLYPHS[k][0][w]) w++; total += (w + 1) * 2; }
  int x = G.sx(105) - (total - 2) / 2;
  const int y = G.sy(27) - 5;
  for (int k = 0; k < 15; k++) {
    int w = 0;
    while (QBF_GLYPHS[k][0][w]) w++;
    for (int r = 0; r < 5; r++)
      for (int c = 0; c < w; c++)
        if (QBF_GLYPHS[k][r][c] == 'X') g.fillRect(x + c * 2, y + r * 2, 2, 2, C_CREAM);
    x += (w + 1) * 2;
  }
}

// clear cup, bottom-left at (x, bottom). Long black tall, mocha medium with foam, espresso tiny.
static void cup(Grid& G, int x, int bottom, int type) {
  const int h = type == CUP_LONGBLACK ? 9 : (type == CUP_MOCHA ? 7 : 3), w = type == CUP_ESPRESSO ? 3 : 4;
  const int top = bottom - h;
  G.px(x - 1, top, w + 2, h + 1, C_OUT);
  G.px(x, top, w, h, C_CUPGLASS);
  if (type == CUP_LONGBLACK) { G.px(x, top + 2, w, h - 2, C_BLACKCOF); G.px(x, top + 2, w, 1, C_CREMA); }
  else if (type == CUP_MOCHA) { G.px(x, top + 2, w, h - 2, C_MOCHA); G.px(x, top + 1, w, 2, C_FOAM); }
  else { G.px(x, top + 1, w, h - 1, C_BLACKCOF); G.px(x + w, top + 1, 1, 1, C_OUT); }
}

static void scenery(Grid& G, uint32_t t) {
  // street (left)
  G.px(0, 0, 160, 30, C_SKY2); G.px(0, 30, 160, 32, C_SKY);
  const int bx[] = {0, 14, 26, 44, 56, 144, 152}, bw[] = {12, 10, 16, 10, 12, 8, 8}, bh[] = {28, 36, 22, 32, 26, 18, 26};
  for (int i = 0; i < 7; i++) {
    G.px(bx[i], 62 - bh[i], bw[i], bh[i], (i % 2) ? C_CITY2 : C_CITY);
    for (int wy = 62 - bh[i] + 3; wy < 59; wy += 5)
      for (int wx = bx[i] + 2; wx < bx[i] + bw[i] - 2; wx += 4) G.px(wx, wy, 2, 2, C_CITYWIN);
  }
  G.px(0, 62, 160, 18, C_ROAD);
  for (int x = 4; x < 160; x += 16) G.px(x, 70, 8, 1, C_LANE);
  G.px(0, 80, 160, 2, C_KERB);
  G.px(0, 82, 160, 18, C_PATH);
  // one other restaurant next door, kept plain
  G.px(0, 14, 70, 40, C_UPPER);
  for (int wx = 6; wx < 66; wx += 12) for (int wy = 20; wy < 48; wy += 12) G.px(wx, wy, 5, 7, C_GLASS2);
  G.px(0, 54, 70, 28, C_SHOPA);
  G.px(0, 54, 70, 5, C_SHOPB);
  G.box(8, 63, 54, 14, C_WARM);
  G.px(9, 75, 52, 1, C_QBF2);
  // the corner: the cross street cuts through the footpath, zebra crossing
  G.px(146, 80, 14, 20, C_ROAD);
  for (int y = 82; y < 99; y += 3) G.px(147, y, 13, 2, C_LANE);
  G.px(144, 80, 2, 20, C_KERB);
  G.px(0, FLOOR, 160, 20, C_PATH);                         // floor strip at screen row 200
  for (int x = 0; x < 160; x += 12) G.px(x, FLOOR, 1, 20, C_PATH2);
  G.px(0, FLOOR + 6, 160, 1, C_PATH2);
  // Quick Brown Fox: brown shopfront on the corner
  G.px(70, 0, 70, 82, C_QBF);
  for (int x = 72; x < 138; x += 6) G.px(x, 36, 1, 46, C_QBF2);
  G.px(70, 0, 70, 20, C_QBF2);
  for (int x = 74; x < 136; x += 12) G.px(x, 5, 7, 8, C_GLASS2);
  G.px(136, 0, 4, 82, C_QBFSIGN);                          // corner pillar
  G.px(136, 0, 1, 82, C_QBF2);
  sign(G);
  // little fox above the door (door by the corner)
  G.px(119, 44, 2, 2, C_FOX); G.px(125, 44, 2, 2, C_FOX);
  G.px(119, 46, 8, 4, C_FOX); G.px(120, 50, 6, 2, C_FOX); G.px(122, 49, 2, 3, C_TEXT);
  {                                                        // the fox naps; wakes when the barista calls, watches us at the hatch
    const bool watch = (t >= 2600 && t < T_TOBENCH + 600) || (t >= T_UP && t < T_LEAVE + 700);
    const bool awake = watch || (t >= T_CALL && t < T_UP);
    const bool blink = awake && (RT % 2400) < 140;
    if (!awake || blink) {
      G.px(120, 48, 2, 1, C_EYE); G.px(124, 48, 2, 1, C_EYE);
      if (!awake) {                                           // little "z" drifting up
        static const char* Z[5] = {"XXXXX", "...X.", "..X..", ".X...", "XXXXX"};
        const int ph = (int)((t / 120) % 12), zx = G.sx(128) + ph / 3, zy = G.sy(45) - ph;
        for (int r = 0; r < 5; r++) for (int c = 0; c < 5; c++) if (Z[r][c] == 'X') G.g.fillRect(zx + c, zy + r, 1, 1, C_CREAM);
      }
    } else {
      const int lx = watch ? -1 : 0;                         // eyes slide left to look at us
      G.px(121 + lx, 47, 1, 2, C_EYE); G.px(124 + lx, 47, 1, 2, C_EYE);
    }
  }
  G.px(122, 51, 2, 1, C_EYE);
  // glass door
  G.box(116, 54, 14, 28, C_QBF2); G.px(118, 56, 10, 24, C_GLASS); G.px(119, 57, 2, 10, C_GLASS2);
  G.px(126, 67, 1, 4, C_CREAM);
  // takeaway hatch with awning (left side of the shop)
  for (int x = 72; x < 98; x += 4) { G.px(x, 50, 2, 5, C_CREAM); G.px(x + 2, 50, 2, 5, C_AWN); }
  G.box(74, 55, 22, 26, C_QBF2);
  G.px(76, 57, 18, 23, C_INSIDE);
  for (int r = 0; r < 3; r++) G.px(86, 59 + r * 3, 6, 1, C_QBF);
  // traffic light + street sign on the corner
  G.px(142, 40, 2, 60, C_POLE);
  G.box(139, 46, 8, 14, C_OUT);
  G.px(141, 48, 4, 4, ((t / 2500) % 2) ? C_GREEN : C_PLATE2);
  G.px(141, 53, 4, 4, C_INSIDE);
  G.px(140, 36, 18, 5, C_OPALG); G.px(141, 38, 16, 1, C_TEXT);    // street-name sign
}

static void barista(Grid& G) {   // in the hatch, facing left
  const int cx = 86, headTop = 60;
  G.box(cx - 6, 72, 12, 10, C_CREAM);
  G.px(cx - 4, 73, 5, 8, C_QBF);                     // apron
  G.box(cx - 8, headTop, 16, 13, C_BODY);
  G.px(cx - 8, headTop - 1, 16, 3, C_QBF2);          // cap
  G.px(cx - 11, headTop + 1, 4, 1, C_QBF2);           // brim
  G.px(cx + 3, headTop + 3, 4, 6, C_HAIR);
  G.px(cx - 5, headTop + 5, 2, 2, C_EYE);
  G.px(cx - 6, headTop + 9, 2, 1, C_EYE);
}
static void ledge(Grid& G, bool beep) {
  G.px(72, LEDGE_Y, 26, 2, C_QBF2);
  G.box(75, LEDGE_Y - 5, 4, 5, C_READER);
  G.px(76, LEDGE_Y - 4, 2, 2, beep ? C_GREEN : C_OPALG);
}

// tiny chest logos (screen pixels)
static void logo(Grid& G, int x, int y, int which) {
  Gfx& g = G.g;
  if (which == 1) {                                        // the little Claude crab
    g.fillRect(x + 1, y, 8, 5, C_CLAWDTEE);
    g.fillRect(x, y + 2, 1, 2, C_CLAWDTEE); g.fillRect(x + 9, y + 2, 1, 2, C_CLAWDTEE);
    g.fillRect(x + 3, y + 1, 1, 1, C_EYE); g.fillRect(x + 6, y + 1, 1, 1, C_EYE);
    g.fillRect(x + 2, y + 5, 1, 2, C_CLAWDTEE); g.fillRect(x + 4, y + 5, 1, 2, C_CLAWDTEE);
    g.fillRect(x + 5, y + 5, 1, 2, C_CLAWDTEE); g.fillRect(x + 7, y + 5, 1, 2, C_CLAWDTEE);
  } else if (which == 3) {                                 // small white "dominoes" print
    g.fillRect(x, y + 3, 4, 1, C_TEXT); g.fillRect(x + 4, y, 2, 4, C_TEXT); g.fillRect(x + 6, y + 1, 2, 3, C_TEXT);
    g.fillRect(x + 4, y + 1, 1, 1, C_PLANET3); g.fillRect(x + 7, y + 2, 1, 1, C_PLATE2);
    g.fillRect(x, y + 5, 8, 1, C_TEXT);
  } else if (which == 2) {                                 // Creatorverse planet: gradient ball + ring
    g.fillRect(x + 2, y, 4, 1, C_PLANET1);
    g.fillRect(x + 1, y + 1, 6, 2, C_PLANET1); g.fillRect(x + 5, y + 1, 2, 2, C_PLANET2);
    g.fillRect(x + 1, y + 3, 6, 2, C_PLANET2); g.fillRect(x + 4, y + 4, 3, 1, C_PLANET3);
    g.fillRect(x + 2, y + 5, 4, 1, C_PLANET3);
    g.fillRect(x - 1, y + 4, 3, 1, C_TEXT); g.fillRect(x + 6, y + 1, 3, 1, C_TEXT);  // ring
    g.fillRect(x + 2, y + 3, 4, 1, C_TEXT);
  }
}

// side-view head for each person
static void sideHeadP(Grid& G, const Person& p, int cx, int headTop, int dir, bool down) {
  if (p.hair == HAIR_ME) { bus::sideHead(G, cx, headTop, dir, down, false); return; }
  auto FX = [&](int dx, int w) { return dir > 0 ? cx + dx : cx - dx - w; };
  G.box(FX(-8, 16), headTop, 16, 14, C_BODY);
  if (p.hair == HAIR_GREY) {                          // swept-up silver quiff
    G.px(FX(-7, 15), headTop - 3, 15, 5, C_GREYHAIR);
    G.px(FX(-3, 3), headTop - 2, 3, 2, C_GREYHAIR2); G.px(FX(2, 2), headTop - 3, 2, 2, C_GREYHAIR2);
    G.px(FX(-8, 5), headTop + 1, 5, 7, C_GREYHAIR);
    G.px(FX(-6, 2), headTop + 3, 2, 3, C_GREYHAIR2);
  } else if (p.hair == HAIR_FRINGE) {                 // straight black fringe over the forehead
    G.px(FX(-7, 15), headTop - 1, 15, 4, C_HAIR);
    G.px(FX(2, 6), headTop + 2, 6, 2, C_HAIR);
    G.px(FX(-8, 5), headTop + 1, 5, 7, C_HAIR);
  } else if (p.hair == HAIR_TWOBLOCK) {               // two-block: volume on top, shaved sides
    G.px(FX(-7, 16), headTop - 3, 16, 5, C_HAIR);
    G.px(FX(3, 5), headTop + 1, 5, 2, C_HAIR);
    G.px(FX(-8, 5), headTop + 2, 5, 5, C_SHAVE);
  } else if (p.hair == HAIR_SLICK) {                  // grey hair slicked straight back, clean-shaven
    G.px(FX(-7, 14), headTop - 2, 14, 4, C_SLICK);
    G.px(FX(-8, 5), headTop + 1, 5, 6, C_SLICK);
    G.px(FX(-5, 9), headTop - 1, 9, 1, C_SLICK2);
  } else if (p.hair == HAIR_WAVY) {                   // brown wavy hair over the ears, moustache + stubble
    G.px(FX(-8, 16), headTop - 2, 16, 5, C_WAVY);
    G.px(FX(-9, 7), headTop + 1, 7, 10, C_WAVY);
    G.px(FX(3, 5), headTop + 2, 5, 2, C_WAVY);
    G.px(FX(-7, 2), headTop + 9, 2, 3, C_WAVY2);
    G.px(FX(1, 7), headTop + 10, 7, 3, C_STUBBLE);
    G.px(FX(3, 5), headTop + 10, 5, 1, C_WAVY2);
  } else if (p.hair == HAIR_CAP) {                    // black cap, brim forward
    G.px(FX(-8, 16), headTop - 2, 16, 5, C_CAP);
    G.px(FX(7, 6), headTop + 2, 6, 1, C_CAP);
    G.px(FX(-8, 4), headTop + 3, 4, 4, C_HAIR);
  } else if (p.hair == HAIR_LONG) {                   // long black hair down the back
    G.px(FX(-7, 14), headTop - 1, 14, 4, C_HAIR);
    G.px(FX(-9, 6), headTop + 1, 6, 17, C_HAIR);
  } else if (p.hair == HAIR_CROP) {                   // short cropped light brown-grey hair + stubble
    G.px(FX(-7, 14), headTop - 1, 14, 3, C_CROP);
    G.px(FX(-8, 5), headTop + 1, 5, 6, C_CROP);
    G.px(FX(-6, 3), headTop, 3, 1, C_CROP2);
    G.px(FX(1, 7), headTop + 10, 7, 3, C_STUBBLE);
    G.px(FX(-3, 4), headTop + 11, 4, 2, C_STUBBLE);
  } else {                                            // short spiky dark hair
    G.px(FX(-7, 14), headTop, 14, 3, C_HAIR);
    for (int i = 0; i < 5; i++) G.px(FX(-6 + i * 3, 1), headTop - 2 - (i % 2), 1, 2 + (i % 2), C_HAIR);
    G.px(FX(-8, 4), headTop + 1, 4, 5, C_HAIR);
  }
  G.blob(FX(-4, 4), headTop + 6, 4, 5, C_BODY, C_OUT);   // ear
  const int ey = headTop + 7;
  if (p.glasses && p.hair == HAIR_SLICK) {                // white-rimmed glasses, light grey edge
    Gfx& g = G.g;
    const int X0 = G.sx(FX(2, 5)), Y0 = G.sy(ey - 2), T = G.sx(FX(0, 2));
    g.fillRect(X0, Y0, 10, 10, C_SHADE); g.fillRect(X0 + 1, Y0 + 1, 8, 8, C_TEXT); g.fillRect(X0 + 3, Y0 + 3, 4, 4, C_BODY);
    g.fillRect(T, Y0 + 2, 4, 3, C_SHADE); g.fillRect(T, Y0 + 3, 4, 1, C_TEXT);
  } else if (p.glasses) { G.frame(FX(2, 5), ey - 2, 5, 5, C_OUT); G.px(FX(0, 2), ey - 1, 2, 1, C_OUT); }
  G.px(FX(4, 2), ey - 1 + (down ? 2 : 1), 2, 2, C_EYE);
  G.px(FX(5, 2), ey + 5, 2, 1, C_EYE);
}

// hold: 0 nothing, 1 phone held out to pay, 2 their coffee
static void walker(Grid& G, const Person& p, int cx, int dir, int pose, int hold) {
  auto FX = [&](int dx, int w) { return dir > 0 ? cx + dx : cx - dx - w; };
  const int feet = FLOOR, hips = feet - p.legs, shirtTop = hips - p.torso + 1;
  const int headTop = shirtTop - (p.hair == HAIR_ME ? 12 : 13);
  const bool walking = pose == 1 || pose == 2;
  const int lw = p.hair == HAIR_ME ? 4 : 5;
  int front = -2, back = -2;
  if (pose == 1) { front = 1; back = -5; }
  if (pose == 2) { front = -4; back = 0; }
  if (walking) {
    G.box(FX(back, lw), hips, lw, feet - 2 - hips, p.pants2);
    if (p.shorts) { G.box(FX(back, lw), hips + 8, lw, feet - 2 - hips - 8, C_BODY);
                  G.px(FX(back + 1, lw - 2), hips + 6, lw - 2, 2, C_SHORTW2); }
    G.box(FX(back - 1, lw + 2), feet - 3, lw + 2, 3, p.shoe);
  }
  G.box(FX(front, lw), hips, lw, feet - 2 - hips, p.pants);
  if (p.shorts) { G.box(FX(front, lw), hips + 8, lw, feet - 2 - hips - 8, C_BODY);
                  G.px(FX(front + 1, lw - 2), hips + 6, lw - 2, 2, C_SHORTW2); }   // white shorts, bare shins
  G.box(FX(front - 1, lw + 2), feet - 3, lw + 2, 3, p.shoe);
  if (p.shoe == C_SHOE) G.g.fillRect(G.sx(FX(front + 2, 1)), G.sy(feet - 2), 2, 2, C_SHOE2);
  const int bw = p.bodyW;
  G.box(FX(-bw / 2, bw), shirtTop, bw, p.torso, p.shirt);
  G.px(FX(-bw / 2 + 1, bw - 2), shirtTop + p.torso - 3, bw - 2, 2, p.shirt2);
  if (p.logo == 4) {                                       // patterned shirt: little dark marks all over
    for (int yy = G.sy(shirtTop + 1) + 2; yy < G.sy(shirtTop + p.torso - 1); yy += 4)
      for (int xx = G.sx(FX(-bw / 2, bw)) + 3 + (yy / 4) % 2 * 2; xx < G.sx(FX(-bw / 2, bw) + bw) - 2; xx += 4)
        G.g.fillRect(xx, yy, 1, 2, C_OUT);
  } else if (p.logo == 5) {                                // lanyard round the neck with an access card
    const int nx = G.sx(FX(1, 1)), ny = G.sy(shirtTop);
    G.g.fillRect(nx, ny, 2, 12, C_BUSBLUE);
    const int cx0 = G.sx(FX(1, 4)), cy0 = ny + 12;
    G.g.fillRect(cx0 - 1, cy0 - 1, 9, 12, C_OUT); G.g.fillRect(cx0, cy0, 7, 10, C_TEXT);
    G.g.fillRect(cx0, cy0, 7, 3, C_BUSBLUE); G.g.fillRect(cx0 + 2, cy0 + 5, 3, 3, C_TEE_BRN);
  } else if (p.logo) logo(G, G.sx(FX(0, 5)), G.sy(shirtTop + 4), p.logo);   // logo on the chest, side-on
  if (hold == 3 || hold == 4) {                            // "yayyy": both arms pumped up above his head, in a V
    const int up = hold == 4 ? 3 : 0;
    G.box(FX(-9, 4), headTop - 8 - up, 4, shirtTop + 5 - (headTop - 8 - up), C_BODY);   // far arm, leaning back
    G.box(FX(-10, 6), headTop - 12 - up, 6, 5, C_BODY);
    G.box(FX(2, 4), headTop - 9 - up, 4, shirtTop + 5 - (headTop - 9 - up), C_BODY);    // near arm, leaning forward
    G.box(FX(1, 6), headTop - 13 - up, 6, 5, C_BODY);
    if (p.watch) G.px(FX(2, 4), headTop - 7 - up, 4, 1, C_OUT);
  }
  sideHeadP(G, p, cx, headTop, dir, hold == 2);
  const int armL = p.torso - 4;
  if (hold == 1) {                                         // phone held out to the reader
    G.box(FX(-2, 4), shirtTop + 1, 4, 4, p.shirt);
    G.box(FX(1, 8), shirtTop + 3, 8, 3, C_BODY);
    if (p.phone == 0) canyonPhone(G, FX(8, 3), shirtTop - 1, 3, 6);
    else if (p.phone == 2) { G.px(FX(8, 3), shirtTop - 1, 3, 6, C_PIXGREEN2); G.px(FX(9, 1), shirtTop, 1, 4, C_PIXGREEN); }
    else G.box(FX(8, 3), shirtTop - 1, 3, 6, C_OUT);
  } else if (hold == 3 || hold == 4) {                     // arm already drawn up behind the head: just the sleeve
    G.box(FX(-3, 6), shirtTop + 1, 6, 4, p.shirt);
  } else if (hold == 2) {                                  // coffee in hand
    G.box(FX(-2, 4), shirtTop + 1, 4, 4, p.shirt);
    G.box(FX(1, 6), shirtTop + 5, 6, 3, C_BODY);
    cup(G, FX(5, 4), shirtTop + 6, p.cup);
  } else {
    const int swing = (pose == 1) ? 1 : (pose == 2 ? -1 : 0);
    G.box(FX(-2 + swing, 4), shirtTop + 3, 4, armL, C_BODY);
    G.box(FX(-2 + swing, 4), shirtTop + 1, 4, 3, p.shirt);
    if (p.hair == HAIR_ME) G.px(FX(-1 + swing, 2), shirtTop + 2, 2, 1, C_CUFFG);
    if (p.watch) G.px(FX(-2 + swing, 4), shirtTop + armL, 4, 1, C_OUT);
  }
}


// street tree on the footpath: trunk + layered canopy
static void tree(Grid& G) {
  G.px(10, 40, 4, 60, C_TRUNK); G.px(11, 40, 1, 60, C_TRUNK2);
  G.px(6, 96, 12, 4, C_TRUNK2);
  G.blob(-8, 16, 48, 18, C_LEAF, C_LEAF2);
  G.blob(0, 8, 28, 14, C_LEAF, C_LEAF2);
  G.blob(-10, 26, 26, 14, C_LEAF, C_LEAF2);
  G.blob(18, 26, 30, 14, C_LEAF, C_LEAF2);
  G.px(4, 12, 4, 2, C_LEAFHI); G.px(-2, 22, 5, 2, C_LEAFHI); G.px(26, 20, 4, 2, C_LEAFHI); G.px(14, 30, 4, 2, C_LEAFHI);
}

// speech bubble with "..." (dots appear one by one)
static void dots(Grid& G, int x, int y, uint32_t t);
static void bubble(Grid& G, int x, int y, int w, int h) {
  G.blob(x, y, w, h, C_TEXT, C_OUT);
  G.px(x + 3, y + h - 1, 2, 2, C_TEXT); G.px(x + 3, y + h + 1, 2, 1, C_OUT);
}
// round thought cloud (puffs + two trailing dots toward the head) with the coffee centred inside
static void disc(Grid& G, int cx, int cy, int r, uint16_t c) {
  for (int dy = -r; dy <= r; dy++) {
    int h = 0;
    while ((h + 1) * (h + 1) + dy * dy <= r * r + r) h++;
    G.px(cx - h, cy + dy, 2 * h + 1, 1, c);
  }
}
static void coffeeCloud(Grid& G, int cx, int cy, int type) {
  static const int P[5][3] = {{-3, 1, 4}, {3, 1, 4}, {0, -2, 5}, {-1, 3, 4}, {2, 3, 4}};
  for (int pass = 0; pass < 2; pass++)
    for (int k = 0; k < 5; k++) disc(G, cx + P[k][0], cy + P[k][1], P[k][2] + (pass ? 0 : 1), pass ? C_TEXT : C_OUT);
  disc(G, cx - 3, cy + 10, 2, C_OUT); disc(G, cx - 3, cy + 10, 1, C_TEXT);
  G.px(cx - 6, cy + 13, 2, 2, C_OUT);
  const int h = type == CUP_LONGBLACK ? 9 : (type == CUP_MOCHA ? 7 : 3), w = type == CUP_ESPRESSO ? 3 : 4;
  cup(G, cx - w / 2, cy + 1 + (h + 1) / 2, type);
}
static void dots(Grid& G, int x, int y, uint32_t t) {
  bubble(G, x, y, 13, 8);
  for (int d = 0; d < 3; d++) if ((int)((t / 220) % 4) > d) G.px(x + 3 + d * 3, y + 3, 2, 2, C_OUT);
}
}  // namespace coffee

static constexpr Slow COFFEE_SLOW[] = {{3600, 5800, 15}, {8200, 14400, 24}};   // ordering, chatting on the bench
static bool sceneCoffee(Gfx& g, uint32_t rt) {
  RT = rt;
  const uint32_t t = storyT(rt, COFFEE_SLOW);
  using namespace coffee;
  Grid G(g, 2);
  scenery(G, t);
  barista(G);
  const bool cupsReady = t >= T_CALL && t < T_GOT;
  if (cupsReady) { cup(G, 81, LEDGE_Y, CUP_MOCHA); cup(G, 86, LEDGE_Y, CUP_LONGBLACK); cup(G, 91, LEDGE_Y, CUP_ESPRESSO); }
  ledge(G, t >= T_BEEP && t < T_BEEP + 600);

  tree(G);

  const Person* P[3] = {&ME, &GREY, &DARK};
  const int step = 1 + (int)((t / 170) % 2);
  if (t < T_TOBENCH) {                                       // arrive in a line, order, everyone tries to pay
    for (int i = 2; i >= 0; i--) {
      const int x0 = QX[i] - 130;
      const int x = t < T_ARRIVE ? lerpi(x0, QX[i], t, T_ARRIVE) : QX[i];
      const int hold = (t >= T_PAY) ? 1 : 0;
      walker(G, *P[i], x, +1, t < T_ARRIVE ? step : 0, hold);
    }
    // the front guy orders for all three, the barista answers, then everyone taps their phone together
    if ((t >= T_ORD1 && t < T_ORD2 - 150) || (t >= T_ORD2 && t < T_REPLY - 150))   // Creatorverse guy: two lines
      dots(G, QX[2] - 4, 38, t - (t >= T_ORD2 ? T_ORD2 : T_ORD1));
    if (t >= T_REPLY && t < T_PAY) dots(G, 80, 42, t);
  } else if (t < T_SIT) {                                    // walk over to the tree
    for (int i = 0; i < 3; i++) walker(G, *P[i], lerpi(QX[i], BX[i], t - T_TOBENCH, T_SIT - T_TOBENCH), -1, step, 0);
  } else if (t < T_UP) {                                     // standing under the tree, chatting while we wait
    const bool called = t >= T_CALL;
    for (int i = 0; i < 3; i++) {
      const int dir = called ? +1 : (i == 0 ? +1 : -1);      // facing each other; all turn when called
      walker(G, *P[i], BX[i], dir, 0, 0);
    }
    if (t >= T_SIT + 600 && t < T_CALL - 1200) dots(G, BX[1] - 4, 30, t);   // one bubble: the chat
    if (called) dots(G, 80, 42, t);                                           // barista calls
  } else if (t < T_LEAVE) {                                  // go up to the hatch, grab the coffees
    for (int i = 2; i >= 0; i--) {
      const int x = t < T_PICK ? lerpi(BX[i], QX[i], t - T_UP, T_PICK - T_UP) : QX[i];
      walker(G, *P[i], x, +1, t < T_PICK ? step : 0, 0);   // hands free while the clouds show
    }
    if (t >= T_GOT)                                          // got it: a bubble over each head shows their coffee
      for (int i = 0; i < 3; i++) {
        const int cy = i == 0 ? 47 : (i == 1 ? 21 : 31);   // grey's cloud higher so the two tall ones don't clash
        coffeeCloud(G, QX[i] + 3, cy, P[i]->cup);
      }
  } else {                                                   // back to the office, coffees in hand
    for (int i = 0; i < 3; i++) walker(G, *P[i], QX[i] - lerpi(0, 160, t - T_LEAVE, COFFEE_MS - T_LEAVE), -1, step, 2);
  }
  return t >= COFFEE_MS;
}

// =================================================================== LIGHT RAIL home (160x120, 2 px)
// Waiting for the 378, a colleague walks by, skip the bus and walk with him around the lake to the light rail.
// Both get on; at Moore Park I hop off, he rides on, I walk home. 19.5 s.
namespace lightrail {
using coffee::Person; using coffee::C_LEAF2;
static constexpr uint16_t C_TRAM = RGB(214, 30, 40), C_TRAM2 = RGB(170, 20, 30), C_TRAMW = RGB(244, 244, 244),
    C_TRAMW2 = RGB(200, 204, 210), C_SKIRT = RGB(40, 40, 46), C_LAKE = RGB(76, 146, 196), C_LAKE2 = RGB(120, 184, 224),
    C_LAKE3 = RGB(58, 120, 170), C_FARTREE = RGB(70, 130, 84), C_GRASS = RGB(96, 168, 88), C_WIRE = RGB(60, 60, 66),
    C_TACTILE = RGB(244, 200, 40), C_PLAT = RGB(150, 150, 156), C_PLAT2 = RGB(128, 128, 134), C_DUCK = RGB(250, 250, 246),
    C_GREENTEE = RGB(36, 74, 56), C_GREENTEE2 = RGB(28, 58, 44), C_JEANS = RGB(60, 74, 104), C_JEANS2 = RGB(46, 58, 84),
    C_TRUNKLR = RGB(110, 76, 50), C_MYTEE = RGB(36, 56, 110), C_MYSHORT = RGB(30, 30, 34), C_MYSHORT2 = RGB(20, 20, 24),
    C_HISBAG = RGB(64, 64, 70), C_HARB = RGB(34, 96, 138), C_HARB2 = RGB(84, 148, 186), C_HARB3 = RGB(24, 74, 112),
    C_TOWERG = RGB(96, 130, 160), C_SANDST = RGB(204, 180, 136), C_SANDST2 = RGB(226, 206, 166), C_RAIL = RGB(70, 74, 80),
    C_PAVE = RGB(196, 190, 180), C_PAVE2 = RGB(176, 170, 160), C_PALM = RGB(70, 128, 70), C_PALM2 = RGB(44, 96, 52),
    C_TRUNK2LR = RGB(140, 104, 70), C_GRASS2 = RGB(84, 128, 80), C_UPPERLR = RGB(170, 150, 136), C_HISBAG2 = RGB(44, 44, 50), C_LEAFLR = RGB(76, 150, 76), C_WARMLR = RGB(250, 214, 140),
    C_PMSKY = RGB(150, 190, 218), C_PMSKY2 = RGB(192, 210, 226);  // afternoon: a touch dimmer and warmer than the morning sky
static const Person HIM = {16, 12, 11, coffee::HAIR_CROP, false, 3, 0, 1, false,
                           C_GREENTEE, C_GREENTEE2, C_JEANS, C_JEANS2, coffee::C_SHOEDK, false};
static const int FLOOR = 100;
static const uint32_t LR_MS = 29500, A_END = 3600, B_END = 19000, C_END = 23600;   // lake walk 15.4 s

// me: dark blue tee + black shorts (backpack, headphones as usual)
static void me(Grid& G, int x, int dir, int pose) {
  bus::drawMeSide(G, x, FLOOR, dir, pose, false, C_MYTEE, C_MYSHORT, C_MYSHORT2, true);
}
static void him(Grid& G, int x, int dir, int pose) {          // with his bag on his back
  auto FX = [&](int dx, int w) { return dir > 0 ? x + dx : x - dx - w; };
  const int shirtTop = FLOOR - HIM.legs - HIM.torso + 1;
  G.box(FX(-11, 7), shirtTop, 7, 12, C_HISBAG); G.px(FX(-10, 2), shirtTop + 5, 2, 5, C_HISBAG2);
  coffee::walker(G, HIM, x, dir, pose, 0);
  G.px(FX(-3, 1), shirtTop + 1, 1, 9, C_HISBAG2);           // strap
}
static int walkStep(uint32_t t) { return 1 + (int)((t / 170) % 2); }

static void skyCity(Grid& G, int par) {
  G.px(0, 0, 160, 30, C_PMSKY2); G.px(0, 30, 160, 32, C_PMSKY);
  for (int i = 0; i < 12; i++) {
    const int w = 10 + (i * 7) % 8, h = 18 + (i * 13) % 18, x = ((i * 19 - par) % 228 + 228) % 228 - 34;
    G.px(x, 62 - h, w, h, (i % 2) ? C_CITY2 : C_CITY);
    for (int wy = 62 - h + 3; wy < 59; wy += 5)
      for (int wx = x + 2; wx < x + w - 2; wx += 4) G.px(wx, wy, 2, 2, C_CITYWIN);
  }
}
static void floorStrip(Grid& G, int scroll) {
  G.px(0, FLOOR, 160, 20, C_PATH);
  for (int x = -(scroll % 12); x < 160; x += 12) G.px(x, FLOOR, 1, 20, C_PATH2);
  G.px(0, FLOOR + 6, 160, 1, C_PATH2);
}

// ---- A: the 378 stop
static void shotStop(Grid& G, uint32_t t) {
  skyCity(G, 0);
  G.px(0, 62, 160, 18, C_ROAD);
  for (int x = 4; x < 160; x += 16) G.px(x, 70, 8, 1, C_LANE);
  G.px(0, 80, 160, 2, C_KERB); G.px(0, 82, 160, 18, C_PATH);
  floorStrip(G, 0);
  // blue bus-stop sign with a white B
  G.px(121, 52, 2, 48, C_POLE);
  coffee::disc(G, 122, 46, 7, C_OUT); coffee::disc(G, 122, 46, 6, C_STOPSIGN); coffee::disc(G, 122, 46, 5, C_TEXT);
  coffee::disc(G, 122, 46, 4, C_STOPSIGN);
  static const char* B[5] = {"XXX.", "X..X", "XXX.", "X..X", "XXX."};
  for (int r = 0; r < 5; r++) for (int c = 0; c < 4; c++) if (B[r][c] == 'X') G.px(120 + c, 44 + r - 1, 1, 1, C_TEXT);
  // he walks straight past without stopping; I look up, skip the 378 and catch up with him
  const int hx = lerpi(-20, 200, t, A_END);
  him(G, hx, +1, walkStep(t));
  if (t < 1300) me(G, 112, -1, 3);                  // phone check, waiting for the 378
  else if (t < 2500) me(G, 112, hx < 118 ? -1 : +1, 0);   // look up, watch him go past
  else me(G, lerpi(112, 190, t - 2500, A_END - 2500), +1, walkStep(t));   // only then follow him
  if (t >= 1600 && t < 2300) coffee::dots(G, 106, 52, t - 1600);
}

// ---- B: along the harbour (Darling Harbour look, no names): scrolling
static void palm(Grid& G, int x) {
  for (int k = 0; k < 7; k++) G.px(x + (k > 4 ? 1 : 0), 40 + k * 6, 3, 6, (k % 2) ? C_TRUNKLR : C_TRUNK2LR);
  G.blob(x - 10, 36, 12, 4, C_PALM, C_PALM2); G.blob(x + 2, 36, 12, 4, C_PALM, C_PALM2);
  G.blob(x - 8, 32, 9, 4, C_PALM, C_PALM2); G.blob(x + 3, 31, 10, 4, C_PALM, C_PALM2);
  G.px(x - 1, 34, 5, 4, C_PALM2);
}
static void shotLake(Grid& G, uint32_t u) {
  const int sc = (int)(u / 25);
  G.px(0, 0, 160, 26, C_PMSKY2); G.px(0, 26, 160, 24, C_PMSKY);
  for (int i = 0; i < 14; i++) {                    // CBD towers across the water, slow
    const int w = 8 + (i * 5) % 7, h = 14 + (i * 11) % 26, x = ((i * 15 - sc / 5) % 210 + 210) % 210 - 24;
    G.px(x, 50 - h, w, h, (i % 3 == 0) ? C_TOWERG : ((i % 2) ? C_CITY2 : C_CITY));
    for (int wy = 50 - h + 2; wy < 48; wy += 4) G.px(x + 1, wy, w - 2, 1, C_CITYWIN);
  }
  G.px(0, 50, 160, 30, C_HARB);
  for (int i = 0; i < 20; i++) {                    // ripples + tower reflections
    const int x = ((i * 23 - sc / 2 + (int)((u / 400) % 3)) % 184 + 184) % 184 - 12, y = 53 + (i * 7) % 24;
    G.px(x, y, 6 + (i % 3) * 2, 1, (i % 2) ? C_HARB2 : C_HARB3);
  }
  {                                                 // a moored boat
    const int x = ((110 - sc / 2) % 220 + 220) % 220 - 30;
    G.px(x, 66, 22, 4, C_TEXT); G.px(x + 2, 70, 18, 2, C_TRAMW2); G.px(x + 6, 61, 10, 5, C_TEXT);
    G.px(x + 7, 62, 8, 2, C_GLASS);
  }
  // sandstone sea wall + harbour railing, then the paved promenade
  G.px(0, 78, 160, 6, C_SANDST); G.px(0, 78, 160, 1, C_SANDST2);
  for (int x = -(sc % 10); x < 160; x += 10) G.px(x, 70, 1, 8, C_RAIL);
  G.px(0, 70, 160, 1, C_RAIL); G.px(0, 74, 160, 1, C_RAIL);
  G.px(0, 84, 160, 16, C_PAVE);
  for (int x = -(sc % 8); x < 160; x += 8) G.px(x, 84, 1, 16, C_PAVE2);
  for (int i = 0; i < 4; i++) {                     // palms + lamp posts along the promenade
    const int x = ((i * 52 - sc) % 208 + 208) % 208 - 24;
    if (i % 2 == 0) palm(G, x + 10);
    else { G.px(x + 10, 48, 2, 36, C_POLE); G.px(x + 7, 46, 8, 3, C_POLE); G.px(x + 8, 49, 6, 1, C_WARMLR); }
  }
  floorStrip(G, sc);
  him(G, 88, +1, walkStep(u));                      // walking side by side, no talking
  me(G, 70, +1, walkStep(u + 85));
}

// ---- the tram: mainly red with white; x = nose (left end), it runs leftwards
static void tram(Grid& G, int x, int door, bool hisHead) {
  const int L = 150, top = 40;
  G.px(x + 10, 22, 60, 1, C_WIRE);                  // pantograph to the wire
  G.px(x + 56, 23, 1, 10, C_WIRE); G.px(x + 50, 33, 14, 1, C_WIRE); G.px(x + 52, 34, 10, 4, C_TRAMW2);
  G.blob(x, top, L, 50, C_TRAM, C_OUT);
  G.px(x + 4, top + 1, L - 8, 4, C_TRAMW);          // white roof line
  G.px(x + 2, top + 6, 10, 20, C_GLASS);            // windscreen
  G.px(x + 3, top + 7, 3, 8, C_GLASS2);
  for (int wx = x + 18; wx < x + L - 8; wx += 16) { G.px(wx, top + 8, 12, 16, C_GLASS); G.px(wx + 1, top + 9, 2, 6, C_GLASS2); }
  if (hisHead) coffee::sideHeadP(G, HIM, x + 84, top + 10, -1, false);
  G.px(x + 1, top + 26, L - 2, 3, C_TRAMW);         // white band
  G.px(x + 2, top + 30, 5, 3, C_TRAMW);             // headlight
  G.px(x + 1, top + 44, L - 2, 5, C_SKIRT);
  for (int wx = x + 24; wx < x + L; wx += 40) G.px(wx, top + 46, 10, 4, C_OUT);
  const int doors[2] = {38, 102};
  for (int k = 0; k < 2; k++) {                     // double doors, white with glass; slide open
    const int dx = x + doors[k], gap = door * 6 / 100;
    G.px(dx - 1, top + 7, 16, 38, C_OUT);
    G.px(dx, top + 8, 14, 36, C_INSIDE);
    G.px(dx - gap, top + 8, 7, 36, C_TRAMW); G.px(dx - gap + 1, top + 10, 5, 18, C_GLASS);
    G.px(dx + 7 + gap, top + 8, 7, 36, C_TRAMW); G.px(dx + 8 + gap, top + 10, 5, 18, C_GLASS);
    G.px(dx - 1, top + 7, 1, 38, C_OUT); G.px(dx + 14, top + 7, 1, 38, C_OUT);
  }
}

static const char* glyph(char ch, int r) {
  static const char* A[5] = {".XX.", "X..X", "XXXX", "X..X", "X..X"}, *E[5] = {"XXX", "X..", "XX.", "X..", "XXX"},
      *H[5] = {"X..X", "X..X", "XXXX", "X..X", "X..X"}, *K[5] = {"X..X", "X.X.", "XX..", "X.X.", "X..X"},
      *L[5] = {"X..", "X..", "X..", "X..", "XXX"}, *M[5] = {"X...X", "XX.XX", "X.X.X", "X...X", "X...X"},
      *N[5] = {"X..X", "XX.X", "X.XX", "X..X", "X..X"}, *O[5] = {".XX.", "X..X", "X..X", "X..X", ".XX."},
      *P[5] = {"XXX.", "X..X", "XXX.", "X...", "X..."}, *R[5] = {"XXX.", "X..X", "XXX.", "X.X.", "X..X"},
      *T[5] = {"XXX", ".X.", ".X.", ".X.", ".X."}, *W[5] = {"X...X", "X...X", "X.X.X", "X.X.X", ".X.X."},
      *C[5] = {".XX", "X..", "X..", "X..", ".XX"}, *I[5] = {"X", "X", "X", "X", "X"},
      *SP[5] = {"..", "..", "..", "..", ".."};
  switch (ch) {
    case 'A': return A[r]; case 'E': return E[r]; case 'H': return H[r]; case 'K': return K[r]; case 'L': return L[r];
    case 'M': return M[r]; case 'N': return N[r]; case 'O': return O[r]; case 'P': return P[r]; case 'R': return R[r];
    case 'C': return C[r]; case 'I': return I[r];
    case 'T': return T[r]; case 'W': return W[r]; default: return SP[r];
  }
}
static void stopBoard(Grid& G, const char* text) {
  int total = 0;
  for (const char* c = text; *c; c++) { int w = 0; while (glyph(*c, 0)[w]) w++; total += w + 1; }
  total -= 1;                                        // in screen px (1 px per glyph cell, scaled x2 below)
  const int bw = total + 6, bx = 158 - bw, by = 22;   // grid units: text drawn at 2 screen px per cell
  G.px(bx, by, bw, 11, C_OUT); G.px(bx + 1, by + 1, bw - 2, 9, C_TEXT);
  int x = G.sx(bx + 3);
  const int y = G.sy(by + 3) - 1;
  for (const char* c = text; *c; c++) {
    int w = 0; while (glyph(*c, 0)[w]) w++;
    for (int r = 0; r < 5; r++) for (int k = 0; k < w; k++)
      if (glyph(*c, r)[k] == 'X') G.g.fillRect(x + k * 2, y + r * 2, 2, 2, C_OUT);
    x += (w + 1) * 2;
  }
}
static void platform(Grid& G, bool moore) {
  skyCity(G, 40);
  G.px(0, 22, 160, 1, C_WIRE);
  if (moore) {                                       // park side: muted green
    G.px(0, 62, 160, 24, C_GRASS2);
    for (int gx = 2; gx < 160; gx += 7) G.px(gx, 64 + (gx % 3) * 3, 2, 1, C_LEAF2);
  } else {                                           // George St: pedestrian paving, shopfronts behind
    G.px(0, 50, 160, 20, C_UPPERLR);
    for (int sx = 0; sx < 160; sx += 26) { G.px(sx + 3, 54, 20, 12, C_WARMLR); G.px(sx + 2, 52, 22, 2, C_TRAM2); G.px(sx + 25, 50, 1, 20, C_OUT); }
    G.px(0, 70, 160, 16, C_PAVE);
    for (int sx = 0; sx < 160; sx += 8) G.px(sx, 70, 1, 16, C_PAVE2);
  }
  for (int sx = 0; sx < 160; sx += 6) G.px(sx, 82, 4, 2, C_PLAT2);   // sleepers
  G.px(0, 81, 160, 1, C_POLE); G.px(0, 84, 160, 1, C_POLE);         // rails
  G.px(0, 86, 160, 4, C_SKIRT);                     // track bed
  G.px(0, 90, 160, 10, C_PLAT); G.px(0, 91, 160, 2, C_TACTILE); G.px(0, 99, 160, 1, C_PLAT2);
  floorStrip(G, 0);
  // stop board: white with a black border, black capitals (TOWN HALL / MOORE PARK)
  G.px(146, 34, 2, 56, C_POLE);
  stopBoard(G, moore ? "MOORE PARK" : "CHINATOWN");
}

// ---- C: the light rail stop, a chat when it rolls in, both get on
static void shotBoard(Grid& G, uint32_t u) {
  platform(G, false);
  int tx = 170, door = 0;
  if (u >= 600 && u < 2200) { const int k = (int)(u - 600), K = 1600; tx = 10 + (160 * (K - k) / K) * (K - k) / K; }
  else if (u >= 2200) tx = 10;
  if (u >= 2400 && u < 3800) door = u < 2700 ? lerpi(0, 100, u - 2400, 300) : (u < 3500 ? 100 : lerpi(100, 0, u - 3500, 300));
  if (u >= 4000) { const int k = (int)(u - 4000); tx = 10 - k * k / 2000; }
  tram(G, tx, door, false);
  // walk in, stop, chat (1-2 bubbles), then step into the first door
  int hx = lerpi(-12, 44, u, 1500), mx = lerpi(-28, 28, u, 1500);
  const bool board = u >= 3000;
  if (board) { hx = lerpi(44, 56, u - 3000, 400); mx = lerpi(28, 56, u - 3000, 600); }
  const bool walking = u < 1500 || board;
  if (!(board && hx >= 56)) him(G, hx, +1, walking ? walkStep(u) : 0);
  if (!(board && mx >= 52)) me(G, mx, +1, walking ? walkStep(u + 85) : 0);
  if (u >= 1700 && u < 2400) coffee::dots(G, 40, 46, u - 1700);
  if (u >= 2400 && u < 3000) coffee::dots(G, 24, 56, u - 2400);
}

// ---- D: Moore Park, I hop off, he rides on
static void shotOff(Grid& G, uint32_t v) {
  platform(G, true);
  int tx = 170, door = 0;
  if (v < 1400) { const int K = 1400, k = (int)v; tx = 10 + (160 * (K - k) / K) * (K - k) / K; }
  else tx = 10;
  if (v >= 1500 && v < 2900) door = v < 1800 ? lerpi(0, 100, v - 1500, 300) : (v < 2600 ? 100 : lerpi(100, 0, v - 2600, 300));
  if (v >= 3000) { const int k = (int)(v - 3000); tx = 10 - k * k / 2000; }
  tram(G, tx, door, true);
  if (v >= 1800) {                                  // step off, turn to see him off, then walk home
    int mx; int dir = -1, pose = walkStep(v);
    if (v < 2400) mx = lerpi(52, 36, v - 1800, 600);
    else if (v < 3900) { mx = 36; dir = +1; pose = 0; }
    else { mx = lerpi(36, -20, v - 3900, (int)(LR_MS - C_END) - 3900); }
    me(G, mx, dir, pose);
  }
}
}  // namespace lightrail

static bool sceneLightRail(Gfx& g, uint32_t t) {
  RT = t;
  using namespace lightrail;
  Grid G(g, 2);
  if (t < A_END) shotStop(G, t);
  else if (t < B_END) shotLake(G, t - A_END);
  else if (t < C_END) shotBoard(G, t - B_END);
  else shotOff(G, t - C_END);
  return t >= LR_MS;
}

// =================================================================== KOREAN BBQ night (160x120, 2 px)
// Round table with the grill in the middle under the steel hood. I arrive first, three mates drop in, order,
// grill the meat, beers up: kampai! 20 s.
namespace kbbq {
using coffee::Person;
static constexpr uint16_t C_KWALL = RGB(92, 58, 42), C_KWALL2 = RGB(76, 46, 34), C_KTABLE = RGB(150, 100, 60),
    C_KTABLE2 = RGB(120, 78, 46), C_KFLOOR = RGB(60, 40, 30), C_KFLOOR2 = RGB(48, 32, 24), C_STEEL = RGB(196, 200, 206),
    C_STEEL2 = RGB(150, 154, 162), C_STEEL3 = RGB(232, 234, 238), C_COAL = RGB(230, 80, 30), C_COAL2 = RGB(255, 170, 40),
    C_RAW = RGB(232, 120, 130), C_RAW2 = RGB(246, 200, 200), C_COOK = RGB(140, 70, 40), C_COOK2 = RGB(200, 140, 100),
    C_BEER = RGB(244, 180, 40), C_BEER2 = RGB(220, 150, 20), C_FOAMK = RGB(252, 250, 240), C_MUG = RGB(210, 230, 236),
    C_SOJU = RGB(70, 170, 90), C_SMOKE = RGB(200, 200, 206), C_SMOKE2 = RGB(170, 170, 178), C_LAMP = RGB(255, 206, 120),
    C_NIGHT = RGB(24, 30, 54), C_MENU = RGB(244, 232, 200), C_MENU2 = RGB(200, 60, 50), C_PLATEK = RGB(240, 240, 236),
    C_NAVYK = RGB(40, 52, 96), C_NAVYK2 = RGB(30, 40, 76), C_OLIVE = RGB(110, 120, 70), C_OLIVE2 = RGB(90, 100, 56),
    C_BLACKT = RGB(44, 44, 50), C_BLACKT2 = RGB(34, 34, 40), C_APRON = RGB(40, 40, 46), C_KDENIM = RGB(64, 80, 116),
    C_KDENIM2 = RGB(50, 64, 96), C_STOOL = RGB(110, 72, 44),
    C_NIGHTTOP = RGB(14, 18, 40), C_NIGHT2 = RGB(36, 42, 72), C_NIGHTWIN = RGB(176, 146, 76), C_WINFRAME = RGB(60, 36, 26);
// round table centred under the hood
static const int GX = 80, TOP_Y = 76, FLOOR = 100, HEAD_Y = 49;
// seats: 0 me (left, side-on facing right), 1 + 2 behind the table (front view), 3 right (side-on facing left)
static const int SX[4] = {28, 63, 97, 132};
static const Person P[4] = {
    {13, 10, 10, coffee::HAIR_ME, true, 0, 0, 0, false, coffee::C_TEEGREY, coffee::C_TEEGREY2, C_KDENIM, C_KDENIM2, C_SHOE, false},
    {13, 10, 10, coffee::HAIR_FRINGE, false, 0, 0, 1, false, C_NAVYK, C_NAVYK2, C_KHAKI, C_KHAKI2, C_SHOE, false},
    {13, 10, 10, coffee::HAIR_TWOBLOCK, true, 0, 0, 1, false, C_OLIVE, C_OLIVE2, C_BLACKT, C_BLACKT2, C_SHOE, false},
    {13, 10, 10, coffee::HAIR_CAP, false, 0, 0, 1, false, C_BLACKT, C_BLACKT2, C_KDENIM, C_KDENIM2, C_SHOE, false}};
static const Person WAITER = {13, 10, 10, coffee::HAIR_CAP, false, 0, 0, 1, false, C_APRON, C_APRON, C_APRON, C_APRON,
                              coffee::C_SHOEDK, false};
static const uint32_t KBBQ_MS = 20000, ARRIVE[4] = {0, 3700, 3000, 4300}, T_ORDER = 6100, T_WAIT_IN = 6900,
                      T_SERVE = 7800, T_WAIT_OUT = 8400, T_GRILL = 8900, T_COOKED = 12600, T_CHEERS = 13800,
                      T_CLINK = 14500, T_DRINK = 16000;
static uint32_t walkMs(int i) { return (uint32_t)(SX[i] + 18) * 22; }
static bool seated(int i, uint32_t t) { return t >= ARRIVE[i] + walkMs(i); }
static int faceDir(int i) { return i == 0 ? +1 : -1; }

static void room(Grid& G, uint32_t t) {
  G.px(0, 0, 160, 100, C_KWALL);
  for (int x = 0; x < 160; x += 10) G.px(x, 0, 1, 100, C_KWALL2);
  G.px(0, 0, 160, 4, C_KWALL2);
  // windows all along the back wall, dark outside: night sky, city blocks with a few lit windows
  const int WT = 13, WB = 72;
  G.px(0, WT, 160, WB - WT, C_NIGHT);
  G.px(0, WT, 160, 12, C_NIGHTTOP);
  for (int bx = 0, i = 0; bx < 160; i++) {
    const int bw = 7 + (i * 5) % 6, bh = 14 + (i * 11) % 18;
    G.px(bx, WB - bh, bw, bh, (i % 2) ? C_NIGHT2 : C_NAVYK2);
    for (int wy = WB - bh + 2, r = 0; wy < WB - 2; wy += 4, r++)
      for (int wx = bx + 1, c = 0; wx < bx + bw - 1; wx += 3, c++)
        if ((i * 3 + r * 5 + c * 7) % 5 == 0) G.px(wx, wy, 1, 2, C_NIGHTWIN);
    bx += bw + 1;
  }
  for (int x = 0; x < 160; x += 32) { G.px(x + 6, WT + 4, 1, 6, C_GLASS2); G.px(x + 8, WT + 3, 1, 3, C_GLASS2); }  // glass shine
  G.px(0, WT - 3, 160, 3, C_WINFRAME); G.px(0, WT - 1, 160, 1, C_OUT);          // header (top of the windows)
  G.px(0, WB, 160, 3, C_WINFRAME); G.px(0, WB, 160, 1, C_OUT);                  // sill
  for (int x = 0; x <= 160; x += 32) { G.px(x - 1, WT, 3, WB - WT, C_WINFRAME); G.px(x, WT, 1, WB - WT, C_OUT); }  // mullions
  for (int x = 22; x < 160; x += 9) {                                                     // warm string lights
    G.px(x, 6 + ((x / 9) % 2), 1, 1, C_OUT);
    G.px(x - 1, 7 + ((x / 9) % 2), 3, 3, ((t / 500 + x) % 7) ? C_LAMP : C_COAL2);
  }
  G.px(0, FLOOR, 160, 20, C_KFLOOR);
  for (int x = 0; x < 160; x += 16) G.px(x, FLOOR, 1, 20, C_KFLOOR2);
  G.px(0, FLOOR + 8, 160, 1, C_KFLOOR2);
}

static void hood(Grid& G) {
  G.px(GX - 6, 0, 12, 34, C_STEEL); G.px(GX - 6, 0, 1, 34, C_STEEL2); G.px(GX + 5, 0, 1, 34, C_STEEL2);
  G.px(GX - 3, 0, 2, 34, C_STEEL3);
  for (int y = 8; y < 34; y += 9) G.px(GX - 6, y, 12, 1, C_STEEL2);
  for (int k = 0; k < 8; k++) G.px(GX - 7 - k, 34 + k, 14 + 2 * k, 1, k == 7 ? C_STEEL2 : C_STEEL);
  G.px(GX - 14, 42, 28, 1, C_OUT);
}

static void mug(Grid& G, int x, int y, bool handleRight, int level = 100) {
  G.px(x - 1, y - 1, 8, 10, C_OUT);
  G.px(x, y, 6, 8, C_MUG);
  const int bh = 7 * level / 100;
  G.px(x, y + 8 - bh, 6, bh, C_BEER); G.px(x + 1, y + 8 - bh, 1, bh, C_BEER2);
  if (level > 20) G.px(x, y + 8 - bh - 1, 6, 2, C_FOAMK);
  const int hx = handleRight ? x + 7 : x - 3;
  G.px(hx, y + 1, 3, 1, C_OUT); G.px(hx + (handleRight ? 2 : 0), y + 1, 1, 5, C_OUT); G.px(hx, y + 5, 3, 1, C_OUT);
}

static void frontHead(Grid& G, const Person& p, int cx, int ht, int look, bool closed) {
  G.box(cx - 8, ht, 16, 14, C_BODY);
  switch (p.hair) {
    case coffee::HAIR_FRINGE:
      G.px(cx - 8, ht - 1, 16, 4, C_HAIR); G.px(cx - 7, ht + 3, 14, 1, C_HAIR);
      G.px(cx - 8, ht + 1, 2, 6, C_HAIR); G.px(cx + 6, ht + 1, 2, 6, C_HAIR); break;
    case coffee::HAIR_TWOBLOCK:
      G.px(cx - 7, ht - 3, 14, 5, C_HAIR); G.px(cx - 3, ht + 2, 6, 1, C_HAIR);
      G.px(cx - 8, ht + 1, 2, 5, coffee::C_SHAVE); G.px(cx + 6, ht + 1, 2, 5, coffee::C_SHAVE); break;
    case coffee::HAIR_CAP:
      G.px(cx - 8, ht - 2, 16, 5, coffee::C_CAP); G.px(cx - 9, ht + 2, 18, 1, coffee::C_CAP);
      G.px(cx - 8, ht + 3, 2, 3, C_HAIR); G.px(cx + 6, ht + 3, 2, 3, C_HAIR); break;
    default:
      G.px(cx - 7, ht + 1, 14, 3, C_HAIR); G.px(cx - 7, ht + 1, 2, 6, C_HAIR); G.px(cx + 5, ht + 1, 2, 6, C_HAIR);
  }
  const int ey = ht + 6;
  if (closed) { G.px(cx - 5 + look, ey + 1, 3, 1, C_EYE); G.px(cx + 2 + look, ey + 1, 3, 1, C_EYE); }
  else { G.px(cx - 4 + look, ey, 2, 2, C_EYE); G.px(cx + 2 + look, ey, 2, 2, C_EYE); }
  if (p.glasses) { G.frame(cx - 6, ey - 2, 6, 5, C_OUT); G.frame(cx + 1, ey - 2, 6, 5, C_OUT); G.px(cx, ey - 1, 1, 1, C_OUT); }
  G.px(cx - 1, ht + 10, 2, 1, C_EYE);
}

// ---- the two behind the table (front view); the table hides their lower half
static void backBody(Grid& G, const Person& p, int cx, int look, bool closed) {
  G.box(cx - 7, 62, 14, 16, p.shirt);
  G.px(cx - 6, 63, 12, 1, p.shirt2);
  frontHead(G, p, cx, HEAD_Y, look, closed);
}
// state: 0 rest, 1 tongs, 2 mug up (cheers), 3 drinking
static void backHands(Grid& G, const Person& p, int cx, int state, uint32_t t) {
  const int in = cx < GX ? +1 : -1, nx = in > 0 ? cx + 5 : cx - 9, ox = in > 0 ? cx - 9 : cx + 5;
  G.box(ox, 63, 4, 9, p.shirt); G.box(ox, 71, 4, 5, C_BODY);
  if (state == 2) {
    const int lift = t >= T_CLINK - 300 && t < T_CLINK + 200 ? 2 : 0;
    G.box(nx, 56, 4, 8, p.shirt); G.box(nx, 52, 4, 5, C_BODY);
    mug(G, in > 0 ? nx + 3 + lift : nx - 7 - lift, 44, in < 0);
  } else if (state == 3) {
    G.box(nx, 60, 4, 6, p.shirt); G.box(nx + (in > 0 ? -2 : 2), 58, 4, 4, C_BODY);
    mug(G, cx - 3, 56, in > 0, 50);
  } else {
    G.box(nx, 63, 4, 9, p.shirt); G.box(nx, 71, 4, 5, C_BODY);
  }
}

// ---- the two at the sides: side-on on a stool, facing the grill
static void sideBody(Grid& G, const Person& p, int cx, int dir, bool closed) {
  auto FX = [&](int dx, int w) { return dir > 0 ? cx + dx : cx - dx - w; };
  G.px(FX(-6, 12), 84, 12, 2, C_STOOL); G.px(FX(-1, 3), 86, 3, 14, C_STOOL);              // stool
  G.box(FX(-4, 13), 78, 13, 5, p.pants);                                                   // thigh toward the table
  G.box(FX(5, 4), 82, 4, 16, p.pants);                                                     // shin
  G.box(FX(4, 7), 97, 7, 3, p.shoe);
  G.box(FX(-5, 10), 63, 10, 16, p.shirt);
  coffee::sideHeadP(G, p, cx, HEAD_Y + 1, dir, false);
  if (closed && p.hair != coffee::HAIR_ME) {
    const int ey = HEAD_Y + 1 + 7;
    G.px(FX(4, 2), ey - 1, 2, 3, C_BODY); G.px(FX(3, 3), ey, 3, 1, C_EYE);
  }
}
static void sideHands(Grid& G, const Person& p, int cx, int dir, int state, uint32_t t) {
  auto FX = [&](int dx, int w) { return dir > 0 ? cx + dx : cx - dx - w; };
  if (state == 1) {                                                // tongs reaching the grill
    G.box(FX(-2, 4), 64, 4, 5, p.shirt); G.box(FX(1, 10), 68, 10, 3, C_BODY);
    const int jig = (int)((RT / 200) % 2);
    G.px(FX(10, 22), 68 + jig, 22, 1, C_STEEL2); G.px(FX(10, 22), 70 + jig, 22, 1, C_STEEL);
  } else if (state == 2) {                                         // mug up toward the middle
    const int lift = t >= T_CLINK - 300 && t < T_CLINK + 200 ? 2 : 0;
    G.box(FX(-2, 4), 63, 4, 4, p.shirt); G.box(FX(1, 10), 64, 10, 3, C_BODY);   // arm out past the face, then up
    G.box(FX(9, 3), 54, 3, 12, C_BODY);
    mug(G, FX(10 + lift, 6), 46, dir < 0);
  } else if (state == 3) {                                         // drinking
    G.box(FX(-2, 4), 64, 4, 4, p.shirt); G.box(FX(1, 5), 62, 5, 3, C_BODY);
    mug(G, FX(4, 6), HEAD_Y + 8, dir < 0, 50);
  } else {                                                         // forearm resting on the table
    G.box(FX(-2, 4), 64, 4, 5, p.shirt); G.box(FX(1, 10), 70, 10, 3, C_BODY);
  }
}

static void table(Grid& G) {
  G.px(GX - 6, TOP_Y + 4, 12, FLOOR - TOP_Y - 6, C_KTABLE2);                  // pedestal
  G.px(GX - 16, FLOOR - 3, 32, 3, C_KTABLE2); G.px(GX - 14, FLOOR - 4, 28, 1, C_KTABLE);
  for (int dy = -6; dy <= 6; dy++) {                                         // round top, seen from the front
    int h = 0;
    while ((h + 1) * (h + 1) * 36 + dy * dy * 44 * 44 <= 44 * 44 * 36) h++;
    G.px(GX - h, TOP_Y + dy, 2 * h, 1, dy >= 4 ? C_KTABLE2 : C_KTABLE);
  }
  G.px(GX - 43, TOP_Y, 1, 1, C_KTABLE2); G.px(GX + 42, TOP_Y, 1, 1, C_KTABLE2);
}

static void grill(Grid& G, uint32_t t) {
  const bool on = t >= T_GRILL - 600;
  G.px(GX - 15, 72, 30, 6, C_OUT);
  G.px(GX - 14, 73, 28, 4, on ? (((RT / 160) % 2) ? C_COAL : C_COAL2) : C_STEEL2);
  for (int x = GX - 13; x < GX + 13; x += 3) G.px(x, 73, 1, 4, C_OUT);
  G.px(GX - 16, 71, 32, 2, C_STEEL); G.px(GX - 16, 78, 32, 1, C_STEEL2);
  if (t >= T_GRILL && t < T_DRINK + 1600) {
    const int k = clampi((int)(t - T_GRILL) * 100 / (int)(T_COOKED - T_GRILL), 0, 100);
    const bool flip = ((t - T_GRILL) / 1200) % 2;
    for (int i = 0; i < 4; i++) {
      const int mx = GX - 13 + i * 7, my = 69 - (flip && ((RT / 120) % 4 == i) ? 1 : 0);
      G.px(mx, my, 6, 3, k < 50 ? C_RAW : C_COOK2);
      G.px(mx, my + (flip ? 2 : 0), 6, 1, k < 80 ? C_RAW2 : C_COOK);
      if (k > 30) G.px(mx + 1 + i % 2, my + 1, 1, 1, C_COOK);
    }
    for (int s2 = 0; s2 < 4; s2++) {
      const int ph = (int)((t / 70 + s2 * 9) % 36);
      G.px(GX - 6 + s2 * 4 + ((ph / 6) % 2), 66 - ph / 2, 3 - ph / 18, 2, (s2 % 2) ? C_SMOKE : C_SMOKE2);
    }
    if ((RT / 90) % 3 == 0) G.px(GX - 10 + (int)(RT % 20), 68, 1, 1, C_COAL2);
  }
}

static void tableItems(Grid& G, uint32_t t, const int* state) {
  if (t < T_SERVE) return;
  G.px(48, 72, 7, 3, C_PLATEK); G.px(49, 71, 5, 1, C_SOJU);          // banchan
  G.px(105, 72, 7, 3, C_PLATEK); G.px(106, 71, 5, 1, C_MENU2);
  G.px(98, 78, 10, 3, C_PLATEK);
  if (t < T_GRILL) for (int i = 0; i < 3; i++) G.px(99 + i * 3, 77, 2, 2, C_RAW);
  G.px(56, 66, 3, 10, C_SOJU); G.px(56, 64, 3, 2, C_OUT);           // green bottle
  static const int MX[4] = {38, 66, 88, 116}, MY[4] = {70, 70, 70, 70};
  for (int i = 0; i < 4; i++) if (state[i] < 2) mug(G, MX[i], MY[i], i >= 2);
}

static void burst(Grid& G, int cx, int cy) {
  static const int D[8][2] = {{0, -1}, {1, -1}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}};
  for (int k = 0; k < 8; k++) {
    G.px(cx + D[k][0] * 4, cy + D[k][1] * 4, 1, 1, C_LAMP); G.px(cx + D[k][0] * 6, cy + D[k][1] * 6, 1, 1, C_FOAMK);
  }
}
}  // namespace kbbq

static constexpr Slow KBBQ_SLOW[] = {{9300, 12600, 26}, {16000, 20000, 20}};   // grilling, drinking
static bool sceneKbbq(Gfx& g, uint32_t rt) {
  RT = rt;
  const uint32_t t = storyT(rt, KBBQ_SLOW);
  using namespace kbbq;
  Grid G(g, 2);
  room(G, t);
  int state[4] = {0, 0, 0, 0};
  for (int i = 0; i < 4; i++) {
    if (t >= T_GRILL && t < T_CHEERS && i == 0) state[i] = 1;   // I'm on the tongs
    if (t >= T_CHEERS && t < T_DRINK) state[i] = 2;
    if (t >= T_DRINK && ((t - T_DRINK) / 900 + i) % 3 == 0) state[i] = 3;
  }
  const bool cheers = t >= T_CLINK - 200 && t < T_CLINK + 900;
  for (int i = 1; i <= 2; i++) {
    if (!seated(i, t)) continue;
    int look = 0;
    if (t >= T_WAIT_IN && t < T_WAIT_OUT + 400) look = +1;
    else if (t >= T_GRILL && t < T_CHEERS) look = i == 1 ? +1 : -1;
    backBody(G, P[i], SX[i], look, cheers || state[i] == 3);
  }
  for (int i = 0; i < 4; i += 3) if (seated(i, t)) sideBody(G, P[i], SX[i], faceDir(i), cheers || state[i] == 3);
  table(G);
  grill(G, t);
  tableItems(G, t, state);
  for (int i = 1; i <= 2; i++) if (seated(i, t)) backHands(G, P[i], SX[i], state[i], t);
  for (int i = 0; i < 4; i += 3) if (seated(i, t)) sideHands(G, P[i], SX[i], faceDir(i), state[i], t);
  if (t >= T_CLINK - 100 && t < T_CLINK + 900) { burst(G, 46, 46); burst(G, 114, 46); burst(G, 80, 50); }
  for (int i = 0; i < 4; i++)                                   // still walking in from the door
    if (t >= ARRIVE[i] && !seated(i, t))
      coffee::walker(G, P[i], lerpi(-14, SX[i], (int)(t - ARRIVE[i]), (int)walkMs(i)), +1, 1 + (int)((t / 170) % 2), 0);
  hood(G);
  if (t >= T_ORDER && t < T_WAIT_IN) coffee::dots(G, SX[2] - 6, 34, t - T_ORDER);
  if (t >= T_WAIT_IN && t < T_WAIT_OUT + 900) {                // server with the tray
    int wx; int dir = -1;
    if (t < T_SERVE) wx = lerpi(176, 112, (int)(t - T_WAIT_IN), (int)(T_SERVE - T_WAIT_IN));
    else if (t < T_WAIT_OUT) wx = 112;
    else { wx = lerpi(112, 180, (int)(t - T_WAIT_OUT), 900); dir = +1; }
    const bool walking = t < T_SERVE || t >= T_WAIT_OUT;
    coffee::walker(G, WAITER, wx, dir, walking ? 1 + (int)((t / 170) % 2) : 0, 0);
    if (t < T_SERVE) { G.px(wx - 20, 70, 14, 2, C_STEEL); for (int k = 0; k < 2; k++) mug(G, wx - 19 + k * 7, 61, false); }
  }
  return t >= KBBQ_MS;
}

// =================================================================== NIGHT: bedtime (160x120 grid, 2 px)
// His bedroom at night, side view. Moonlight through a big window, the room is very dim. He sits on the edge of his
// wooden queen bed in pyjamas, yawns, takes his glasses off and puts them on the black/red desk, the dual monitors
// go to sleep, the light drops a bit more, he lies down, the white blanket comes up and he sleeps (Z z z). 18 s.
namespace night {
static constexpr uint16_t C_NWALL = RGB(84, 90, 128), C_NWALL2 = RGB(72, 78, 114), C_NFLOOR = RGB(120, 88, 66),
    C_NFLOOR2 = RGB(98, 70, 52), C_MOONFLOOR = RGB(150, 130, 124),
    C_NSKY = RGB(18, 26, 64), C_NSKY2 = RGB(34, 44, 98), C_NCITY = RGB(30, 34, 58), C_NCITY2 = RGB(40, 44, 72),
    C_WFRAME = RGB(64, 66, 80),
    C_WOOD = RGB(176, 118, 70), C_WOOD2 = RGB(140, 90, 52), C_WOOD3 = RGB(204, 150, 100),
    C_MATT = RGB(236, 236, 230), C_MATT2 = RGB(200, 200, 196), C_SHEET = RGB(206, 36, 48), C_SHEET2 = RGB(160, 24, 36),
    C_PILLOW = RGB(64, 112, 214), C_PILLOW2 = RGB(44, 84, 176), C_BLANKET = RGB(248, 248, 244), C_BLANKET2 = RGB(208, 212, 220),
    C_PJ = RGB(150, 164, 204), C_PJ2 = RGB(112, 124, 166),
    C_DTOP = RGB(22, 22, 26), C_DRED = RGB(210, 30, 42), C_DLEG = RGB(18, 18, 22), C_MONN = RGB(36, 38, 44),
    C_SCROFF = RGB(10, 10, 14), C_SCRREF = RGB(40, 44, 58),
    C_WARD = RGB(214, 200, 176), C_WARD2 = RGB(180, 166, 142), C_YCAB = RGB(244, 204, 92), C_YCAB2 = RGB(204, 160, 56),
    C_NCHAIR = RGB(40, 42, 50), C_BRASS = RGB(176, 136, 64), C_BRASS2 = RGB(130, 96, 40),
    C_SHADE = RGB(240, 226, 206), C_SHADE2 = RGB(206, 176, 160),
    C_ROOF = RGB(178, 52, 40), C_ROOF2 = RGB(132, 34, 28), C_ROOF3 = RGB(206, 84, 64), C_NTREE = RGB(40, 74, 52),
    C_NTREE2 = RGB(28, 56, 40);
// glow colours, drawn without the room dimmer
static constexpr uint16_t G_MOON = RGB(236, 232, 196), G_STAR = RGB(220, 226, 255), G_STAR2 = RGB(110, 120, 160),
    G_WIN = RGB(120, 96, 52), G_SCR = RGB(22, 32, 64), G_SCR2 = RGB(36, 52, 96), G_SCR3 = RGB(70, 90, 140),
    G_LEDON = RGB(50, 70, 130), G_BULB = RGB(210, 160, 90), G_BULB2 = RGB(150, 110, 60), G_LEDAMB = RGB(150, 90, 20), G_Z = RGB(200, 214, 255), G_Z2 = RGB(110, 120, 160);

// Side view. Bed and desk both stand against the left wall: the bed at the back (headboard at the wall), the desk in
// front of it (drawn lower = closer, over the bed but below his face) with the monitors on the wall and the office chair.
// He lies on his side facing us, smiling in his sleep, head a little away from the wall. Big window on the back wall;
// tall wardrobe side-on at the right with the small yellow cabinet (1/3 its height) and his backpack next to it.
static const int FLOOR = 100, DESK_DY = 10;                       // the desk stands 10 rows further forward
static const int WX = 46, WY = 25, WW = 68, WH = 40;  // centred, below the chandelier               // big window on the back wall
static const int BED_X0 = 0, BED_X1 = 92;                         // headboard against the left wall
static const int HX = 14, HY = 60;                                // his head on the pillow (front view turned 90°: 13x20)
static const int DESK_X0 = 0, DESK_X1 = 52, DESK_Y = 70;         // black top, red edge (side view), against the wall
static const int MON_X = 8, M_Y = 38, M_H = 20;                   // monitors in profile against the wall, screens facing right
static const int CHX = 80;                                        // chandelier over the bed
static const int GLX = 38, GLY = DESK_Y - 3;                      // his glasses, folded on the desk
// He's asleep the whole time (glasses already off on the sill). The monitors go to sleep a few seconds in.
static const uint32_t NIGHT_MS = 18000, T_MONOFF = 4500, T_LIGHTS = 5000, T_SHOOT = 11600;

// Room dimmer: scales every colour down and leans it a little blue (moonlight).
struct Dim : Gfx {
  Gfx& g; int k;
  Dim(Gfx& g_, int k_) : g(g_), k(k_) {}
  uint16_t f(uint16_t c) const {
    const int kb = k + 18 > 100 ? 100 : k + 18;
    const int r = ((c >> 11) & 31) * k / 100, gg = ((c >> 5) & 63) * k / 100, b = (c & 31) * kb / 100;
    return (uint16_t)((r << 11) | (gg << 5) | b);
  }
  void fillRect(int x, int y, int w, int h, uint16_t c) override { g.fillRect(x, y, w, h, f(c)); }
  void text(const char* s, int x, int y, uint16_t c, Font fo) override { g.text(s, x, y, f(c), fo); }
  int textWidth(const char* s, Font fo) override { return g.textWidth(s, fo); }
};

static void room(Grid& G) {
  G.px(0, 0, 160, FLOOR, C_NWALL);
  G.px(0, FLOOR - 2, 160, 2, C_NWALL2);                       // skirting
  G.px(0, FLOOR, 160, 20, C_NFLOOR);                          // wooden floor
  for (int y = FLOOR + 5; y < 120; y += 5) G.px(0, y, 160, 1, C_NFLOOR2);
  for (int r = 0; r < 4; r++)
    for (int x = (r * 13) % 31; x < 160; x += 31) G.px(x, FLOOR + r * 5, 1, 5, C_NFLOOR2);
  for (int y = FLOOR + 1; y < 120; y++) G.px(56 + (y - FLOOR) * 2 / 3, y, 50, 1, C_MOONFLOOR);  // moonlight
}

static void window(Grid& G, Grid& R, const Dim& D, uint32_t t) {
  G.px(WX - 2, WY - 2, WW + 4, WH + 4, C_WFRAME);
  G.px(WX, WY, WW, WH / 2, C_NSKY);
  G.px(WX, WY + WH / 2, WW, WH - WH / 2, C_NSKY2);
  static const int SX[] = {5, 16, 28, 11, 38, 45, 20, 33, 58, 62, 3, 52};
  static const int SY[] = {4, 13, 3, 22, 6, 15, 19, 11, 24, 18, 26, 25};
  for (int i = 0; i < 12; i++) {                              // twinkling stars
    const bool tw = ((t / 350) + i * 3) % 7 == 0;
    R.px(WX + SX[i], WY + SY[i], 1, 1, tw ? G_STAR2 : G_STAR);
  }
  if (t >= T_SHOOT && t < T_SHOOT + 600) {                    // shooting star
    const int u = (int)(t - T_SHOOT), x = WX + 6 + u / 25, y = WY + 3 + u / 70;
    R.px(x, y, 1, 1, G_STAR);
    for (int k = 1; k <= 3; k++) R.px(x - k * 2, y - k / 2, 2, 1, G_STAR2);
  }
  const int mx = WX + 20, my = WY + 9;                        // crescent moon
  coffee::disc(R, mx, my, 5, G_MOON);
  coffee::disc(R, mx - 3, my - 2, 4, D.f(C_NSKY));
  // a tree on the right, behind the neighbour's roof
  G.px(WX + 56, WY + 26, 3, 10, C_WOOD2);
  coffee::disc(G, WX + 57, WY + 20, 8, C_NTREE);
  coffee::disc(G, WX + 51, WY + 24, 6, C_NTREE);
  coffee::disc(G, WX + 63, WY + 25, 6, C_NTREE2);
  coffee::disc(G, WX + 55, WY + 16, 3, C_NTREE2);
  // the neighbour's red tiled roof across the bottom of the window
  const int H = 14, y0 = WY + WH - H;
  for (int r = 0; r < H; r++) {
    const int l = clampi(WX + WW - 18 - 2 * r, WX, WX + WW), rr = clampi(WX + WW + 6 + 2 * r, WX, WX + WW);  // right end cut off by the frame
    G.px(l, y0 + r, rr - l, 1, (r % 3 == 2) ? C_ROOF2 : C_ROOF);
    if (r % 3 != 2) for (int x = l + ((r / 3) % 2) * 2; x < rr; x += 4) G.px(x, y0 + r, 1, 1, C_ROOF2);  // tile joints
  }
  G.px(WX + WW - 19, y0 - 1, 19, 1, C_ROOF3);                 // ridge cap (runs on behind the frame)
  G.px(WX + WW - 10, y0 - 5, 4, 5, C_ROOF2); G.px(WX + WW - 11, y0 - 6, 6, 1, C_ROOF3);   // chimney
  G.px(WX + WW / 2, WY, 1, WH, C_WFRAME);                     // panes
  G.px(WX, WY + WH / 2, WW, 1, C_WFRAME);
  G.px(WX - 3, WY + WH + 2, WW + 6, 2, C_WFRAME);             // sill
}

static void wardrobe(Grid& G) {                                // tall wardrobe seen from the side
  G.box(137, 22, 23, FLOOR - 22, C_WARD);
  G.px(136, 20, 24, 3, C_WARD2); G.px(136, 20, 24, 1, C_OUT);  // top cornice
  G.px(138, FLOOR - 4, 21, 3, C_WARD2);                         // plinth
  G.px(138, 24, 1, FLOOR - 29, C_WARD2);                        // door edge
}

static void cabinet(Grid& G) {                                 // yellow cabinet built into the wardrobe, seen from the side
  const int top = FLOOR - 40, x = 142, w = 18;                  // pushed back to the wall: white shows in front of it
  G.box(x, top, w, FLOOR - top, C_YCAB);                         // side panel
  G.px(x + 1, top + 1, 2, FLOOR - top - 2, C_YCAB2);             // drawer fronts, edge-on (facing into the room)
  for (int r = 1; r < 3; r++) G.px(x + 1, top + r * (FLOOR - top) / 3, 2, 1, C_OUT);
  for (int r = 0; r < 3; r++) G.px(x - 1, top + 5 + r * (FLOOR - top) / 3, 1, 3, C_OUT);   // handles sticking out
  G.px(x + 3, FLOOR - 4, w - 4, 3, C_YCAB2);                     // plinth
}

static void bed(Grid& G) {
  G.px(BED_X0 + 3, 94, 3, 6, C_WOOD2); G.px(BED_X1 - 6, 94, 3, 6, C_WOOD2);  // legs
  G.box(BED_X0, 56, 7, 38, C_WOOD);                           // tall wooden headboard against the wall
  G.px(BED_X0 + 1, 55, 5, 1, C_OUT);
  G.px(BED_X0 + 2, 58, 1, 34, C_WOOD3); G.px(BED_X0 + 4, 60, 1, 30, C_WOOD2);
  G.box(BED_X0 + 7, 81, BED_X1 - BED_X0 - 9, 7, C_MATT);     // white mattress
  for (int x = BED_X0 + 10; x < BED_X1 - 3; x += 6) G.px(x, 83, 1, 3, C_MATT2);
  G.box(BED_X0 + 7, 79, BED_X1 - BED_X0 - 9, 4, C_SHEET);    // red bed sheet on top
  G.px(BED_X0 + 8, 81, BED_X1 - BED_X0 - 11, 1, C_SHEET2);
  G.px(BED_X1 - 4, 82, 3, 3, C_SHEET);                        // sheet corner over the foot end
  G.box(BED_X0, 87, BED_X1 - BED_X0, 7, C_WOOD);              // wooden frame
  G.px(BED_X0 + 1, 88, BED_X1 - BED_X0 - 2, 1, C_WOOD3); G.px(BED_X0 + 1, 91, BED_X1 - BED_X0 - 2, 1, C_WOOD2);
  G.blob(BED_X0 + 8, 73, 22, 7, C_PILLOW, C_OUT);             // blue pillow
  G.px(BED_X0 + 10, 77, 18, 1, C_PILLOW2);
}

static void desk(Grid& G, Grid& R, uint32_t t) {
  G.px(DESK_X0 + 1, DESK_Y + 4, 3, FLOOR - DESK_Y - 4, C_DLEG);  // black legs
  G.px(DESK_X1 - 4, DESK_Y + 4, 3, FLOOR - DESK_Y - 4, C_DLEG);
  G.blob(22, FLOOR - 12, 13, 12, C_PACK, C_OUT);                // his backpack under the desk
  G.px(24, FLOOR - 7, 9, 4, C_PACK2);
  G.px(26, FLOOR - 13, 4, 1, C_OUT);
  G.px(DESK_X0, DESK_Y, DESK_X1 - DESK_X0, 2, C_DTOP);           // black top
  G.px(DESK_X0, DESK_Y + 2, DESK_X1 - DESK_X0, 2, C_DRED);       // red edge
  G.px(DESK_X1 - 1, DESK_Y, 1, 4, C_DRED);
  // monitor arm at the wall (clamp, pole, arm), two monitors in profile with the screens facing into the room
  G.px(0, DESK_Y - 2, 5, 2, C_DLEG);
  G.px(1, M_Y + 6, 2, DESK_Y - 2 - (M_Y + 6), C_DLEG);
  G.px(1, M_Y + 7, MON_X - 1, 2, C_DLEG);
  G.box(MON_X - 5, M_Y - 2, 4, M_H, C_MONN);                     // the second one, a little further back
  G.box(MON_X, M_Y, 4, M_H, C_MONN);
  if (t < T_MONOFF) {                                            // dim screen light on the side facing the room
    R.px(MON_X + 4, M_Y + 1, 1, M_H - 2, G_SCR3);
    R.px(MON_X + 5, M_Y + 3, 2, M_H - 6, G_SCR);
  } else if (t < T_MONOFF + 250) {
    R.px(MON_X + 4, M_Y + M_H / 2 - 1, 1, 2, G_SCR3);
  }
  const bool led = t < T_MONOFF || ((t / 1500) % 2) == 0;
  if (led) R.px(MON_X + 2, M_Y + M_H - 2, 1, 1, t < T_MONOFF ? G_LEDON : G_LEDAMB);
}

static void chair(Grid& G) {                                     // office chair with wheels, facing the desk (left)
  const int cx = 50, seat = 84;
  G.px(cx + 6, seat - 15, 4, 17, C_NCHAIR);                      // backrest
  G.px(cx + 8, seat - 14, 1, 14, C_DRED);
  G.px(cx - 7, seat, 15, 3, C_NCHAIR);                           // seat
  G.px(cx - 1, seat + 3, 2, FLOOR - seat - 6, C_NCHAIR);         // gas lift
  G.px(cx - 8, FLOOR - 4, 16, 1, C_NCHAIR);                      // base
  G.px(cx - 9, FLOOR - 3, 3, 3, C_OUT); G.px(cx - 1, FLOOR - 3, 3, 3, C_OUT); G.px(cx + 6, FLOOR - 3, 3, 3, C_OUT);
}

// lying on his side facing us: the front-view head turned 90° to the left (top of the head towards the wall),
// eyes shut, smiling in his sleep, no glasses. P() maps the upright 20x13 head (u across, v down) onto the turned one.
static void lyingHead(Grid& G) {
  auto P = [&](int u, int v, int w, int h, uint16_t c) { G.px(HX + v, HY + 19 - (u + w - 1), h, w, c); };
  G.box(HX, HY, 13, 20, C_BODY);
  P(1, 1, 18, 2, C_HAIR);
  P(1, 3, 3, 1, C_HAIR); P(12, 3, 2, 1, C_HAIR);
  const int ey = 7;
  P(4, ey, 3, 1, C_EYE); P(3, ey - 1, 1, 1, C_EYE); P(7, ey - 1, 1, 1, C_EYE);       // closed eyes
  P(13, ey, 3, 1, C_EYE); P(12, ey - 1, 1, 1, C_EYE); P(16, ey - 1, 1, 1, C_EYE);
  P(8, ey + 3, 4, 1, C_EYE); P(7, ey + 2, 1, 1, C_EYE); P(12, ey + 2, 1, 1, C_EYE);  // smile
  P(2, ey + 2, 2, 1, C_BLUSH); P(16, ey + 2, 2, 1, C_BLUSH);
}

// old-fashioned chandelier: chain, brass arms, three flower-shaped glass shades opening upwards
static void tulip(Grid& G, Grid& R, int cx, int top, bool lit) {
  G.px(cx - 2, top, 5, 1, C_SHADE2);                           // petal tips
  G.px(cx - 3, top + 1, 7, 2, C_SHADE);
  G.px(cx - 2, top + 3, 5, 1, C_SHADE);
  G.px(cx - 1, top + 4, 3, 1, C_SHADE2);
  for (int i = -3; i <= 3; i += 2) G.px(cx + i, top - 1, 1, 1, C_SHADE);   // scalloped rim
  if (lit) { R.px(cx - 1, top - 2, 3, 2, G_BULB); R.px(cx - 2, top + 1, 5, 1, G_BULB2); }
}

static void chandelier(Grid& G, Grid& R, bool lit) {
  G.px(CHX, 0, 1, 9, C_BRASS2);                                // chain
  G.px(CHX - 1, 0, 3, 1, C_BRASS);                             // ceiling cup
  G.px(CHX - 1, 9, 3, 6, C_BRASS);                             // stem
  G.px(CHX - 2, 15, 5, 2, C_BRASS2);
  G.px(CHX - 9, 17, 19, 1, C_BRASS);                           // arms
  G.px(CHX - 9, 14, 1, 3, C_BRASS); G.px(CHX + 9, 14, 1, 3, C_BRASS);
  G.px(CHX - 8, 17, 1, 1, C_BRASS2); G.px(CHX + 8, 17, 1, 1, C_BRASS2);
  G.px(CHX, 17, 1, 1, C_BRASS2);
  G.px(CHX - 1, 18, 3, 2, C_BRASS2);                           // finial
  tulip(G, R, CHX - 9, 10, lit);
  tulip(G, R, CHX + 9, 10, lit);
  tulip(G, R, CHX, 5, lit);
}

static void deskGlasses(Grid& G, Grid& R, uint32_t t) {         // folded on the desk
  G.frame(GLX, GLY, 4, 3, C_OUT); G.frame(GLX + 5, GLY, 4, 3, C_OUT); G.px(GLX + 4, GLY, 1, 1, C_OUT);
  if (t >= T_LIGHTS && (t / 2200) % 3 == 0) R.px(GLX + 6, GLY, 1, 1, G_STAR2);  // moonlight glint
}

// white blanket tucked up to his chin: highest over his shoulder, then sloping down towards his feet
static void sleeper(Grid& G, int rise) {
  const int x0 = HX + 12, x1 = BED_X1 - 3, bot = 86, n = x1 - x0;
  for (int x = x0; x <= x1; x++) {
    const int u = x - x0;
    int top = 66 + u * 10 / n;                                // shoulder high, then down to the feet
    if (u < 3) top += 3 - u;                                  // rounded over the shoulder
    if (u > n * 2 / 5 && u < n * 3 / 5) top -= 1;             // a little bump at the hip
    if (u < n / 2) top -= rise;                               // breathing lifts the upper body
    const bool edge = x == x0 || x == x1;
    G.px(x, top, 1, bot - top, edge ? C_OUT : C_BLANKET);
    G.px(x, top, 1, 1, C_OUT);
    if (!edge && u <= 4) G.px(x, top + 1, 1, bot - top - 2, C_BLANKET2);   // turned-down edge at his chin
  }
  G.px(x0, bot - 1, n + 1, 1, C_OUT);
  G.px(x0 + 14, 74, 8, 1, C_BLANKET2); G.px(x0 + 30, 77, 9, 1, C_BLANKET2); G.px(x0 + 46, 80, 8, 1, C_BLANKET2);
}

static void zee(Grid& R, int x, int y, int n, uint16_t c) {
  R.px(x, y, n, 1, c); R.px(x, y + n - 1, n, 1, c);
  for (int i = 1; i < n - 1; i++) R.px(x + n - 1 - i, y + i, 1, 1, c);
}
}  // namespace night

static bool sceneNight(Gfx& g, uint32_t t) {
  RT = t;
  using namespace night;
  const int k = t < T_LIGHTS ? 60 : lerpi(60, 42, (int)(t - T_LIGHTS), 500);   // very dim, then dimmer
  Dim dg(g, k);
  Grid G(dg, 2), R(g, 2);
  room(G);
  window(G, R, dg, t);
  wardrobe(G);
  cabinet(G);
  chandelier(G, R, false);                                    // light off: he's asleep
  bed(G);
  lyingHead(G);
  sleeper(G, ((t / 1400) % 2) == 1 ? 1 : 0);                 // blanket up to the chin, slow breathing
  G.oy = R.oy = DESK_DY;                                       // the desk is in front: lower on screen, drawn over the bed
  desk(G, R, t);
  deskGlasses(G, R, t);
  chair(G);
  G.oy = R.oy = 0;
  {                                                            // Z z z drifting up from his head
    const uint32_t u = t;
    for (int i = 0; i < 3; i++) {
      if ((int)u < i * 900) continue;                          // start one at a time
      const uint32_t age = (u - (uint32_t)(i * 900)) % 2700;
      const int n = 3 + (int)(age / 900), x = HX + 14 + (int)(age / 300), y = HY - 2 - (int)(age / 180);
      zee(R, x, y, n, age < 1800 ? G_Z : G_Z2);
    }
  }
  return t >= NIGHT_MS;
}


// =================================================================== TEAM: the three of us at our desks, seen from behind
// Same people as the coffee run: me (left, dual monitors on an arm), the Creatorverse guy (middle, one
// monitor on the desk), Geoff (right, one monitor, laptop closed in a vertical stand, keyboard + mouse,
// tiny robot planter with ivy).
namespace team {
using namespace office;
using coffee::Person;
static constexpr uint16_t C_TDESK = RGB(244, 204, 92), C_TDESK2 = RGB(204, 160, 56), C_DASH = RGB(30, 26, 44),
    C_IVY = RGB(70, 150, 70), C_IVY2 = RGB(44, 110, 52), C_POD = RGB(236, 238, 242), C_POD2 = RGB(196, 200, 208),
    C_KEYB = RGB(60, 62, 70), C_TWALL = RGB(242, 242, 238), C_TWALL2 = RGB(222, 222, 216),
    C_MRWALL = RGB(252, 247, 218), C_MRWALL2 = RGB(236, 226, 180), C_DOC = RGB(236, 238, 242), C_DOCL = RGB(150, 156, 170);
static const int FLOOR = 100, DESK_Y = 72, SEAT = 86;
static const int ME_X = 34, RU_X = 83, GE_X = 125, DESK_X0 = 6, WALL_X = 154;
// visitors (tall like the other colleagues); Tom has white-rimmed glasses, Ben none
static const Person TOM = {21, 15, 12, coffee::HAIR_SLICK, true, 4, 0, 1, true,
                           RGB(240, 232, 200), RGB(220, 210, 176), RGB(64, 80, 116), RGB(50, 64, 96), RGB(200, 200, 204)};
static const Person BEN = {21, 15, 12, coffee::HAIR_WAVY, false, 5, 0, 1, false,           // plain shirt, shorts, lanyard
                           RGB(226, 232, 214), RGB(196, 206, 184), RGB(150, 140, 118), RGB(126, 116, 96), coffee::C_SHOEDK, true};
// timeline
static const uint32_t
    Q1 = 1500, SC1 = 2600, SC1E = 4600, TK1 = 4700, SC2 = 7900, SC2E = 9900,       // !? -> scoot over, chat, scoot back
    Q2 = 11000, WK1 = 12200, WK1E = 13800, TK2 = 13900, WK2 = 17200, WK2E = 18800,  // his ? -> I walk over, chat, back
    TOM_IN = 20000, TOM_AT = 22400, TK3 = 22500, TOM_OUT = 26200, TOM_GONE = 28800,
    BEN_IN = 29600, BEN_AT = 31800, TK4 = 31900, LEAVE = 35400, LEFT = 39400,
    TEAM_MS = 41500;
static const int LANE_FEET = 110, TALK_X = 106;   // walkers stay in front of the chairs; where they stand by Geoff

static void room(Grid& G) {
  const int H = 40;                                  // the far wall is further back: more office in front of us
  G.px(0, 0, 160, H, C_TWALL);
  for (int x = 0; x < 160; x += 14) G.px(x, 0, 1, H - 2, C_TWALL2);
  G.px(0, H - 2, 160, 2, C_TWALL2);
  G.px(0, H, 160, 120 - H, C_CARPET);
  for (int y = H + 6; y < 120; y += 8)
    for (int x = (y / 8) % 2 * 3; x < 160; x += 6) G.px(x, y, 2, 1, C_CARPET2);
  // both edges lean in towards the middle with distance, so it's wide near us and narrow at the door
  auto aisle = [](int y) { return DESK_X0 + 2 + (FLOOR - y) / 6; };   // right edge
  auto aisleL = [](int y) { return (FLOOR - y) / 3 - 10; };           // left edge (off screen near us)
  // two glass meeting rooms along the far wall
  {
    static const uint16_t C_MRIN = RGB(214, 226, 236), C_MRIN2 = RGB(186, 204, 220), C_MRFR = RGB(90, 96, 108),
        C_MRTBL = RGB(236, 236, 232), C_MRCH = RGB(70, 76, 92), C_MRTV = RGB(40, 44, 56);
    const int CORNER = WALL_X - (DESK_Y - H) / 4, x0 = aisle(H) + 16, gap = 4;
    const int span = CORNER - 2 - x0 - gap, rwL = span * 2 / 3;   // left room keeps its size
    for (int i = 0; i < 2; i++) {                                  // small private rooms: solid walls,
      const int rw = i ? CORNER - (x0 + rwL + 3) : rwL,          // a little white wall between; right one runs to the corner      // right room: smaller, plain wall after it
                rx = i ? x0 + rwL + 3 : x0, top = 4, bot = H - 2;     // you only see in through the glass door
      G.px(rx, top, rw, bot - top, C_MRWALL);
      G.px(rx, top, rw, 2, C_MRFR); G.px(rx, top, 1, bot - top, C_MRFR); G.px(rx + rw - 1, top, 1, bot - top, C_MRFR);
      G.px(rx + 1, bot - 2, rw - 2, 2, C_MRWALL2);                    // skirting
      const int dw = 14, dx = rx + (rw - dw) / 2, dt = top + 7;    // glass door in the middle
      G.px(dx, dt, dw, bot - dt, C_MRIN);
      G.px(dx, bot - 7, dw, 7, C_MRIN2);                           // the room's floor
      G.px(dx + 3, bot - 11, 6, 2, C_MRTBL); G.px(dx + 5, bot - 9, 2, 4, C_MRFR);   // little table
      G.px(dx + 9, bot - 12, 3, 6, C_MRCH);                        // one chair
      if (i == 1) G.px(dx + 1, bot - 12, 2, 6, C_MRCH);            // the other room has two
      G.px(dx + 2, dt + 2, 1, 5, C_GLASSHI);                       // reflection
      G.frame(dx - 1, dt - 1, dw + 2, bot - dt + 1, C_MRFR);
      G.px(dx + dw - 3, dt + 12, 1, 4, C_MRFR);                    // handle
      const int plx = dx - 8 > rx + 2 ? dx - 8 : rx + 2, plw = dx - 3 - plx < 5 ? dx - 3 - plx : 5;
      if (plw > 1) G.px(plx, dt + 4, plw, 3, C_MRTV);              // room name plate by the door
    }
  }
  // the aisle on the left runs all the way back to a doorway into the back room
  static const uint16_t C_AISLE = RGB(96, 104, 122);
  for (int y = H; y < 120; y++) { const int l = aisleL(y) < 0 ? 0 : aisleL(y); G.px(l, y, aisle(y) - l, 1, C_AISLE); }
  // no wall at the end of the aisle: the office opens up into another area further back
  static const uint16_t C_FARWALL = RGB(196, 200, 206), C_FARFLOOR = RGB(104, 112, 130);
  const int OPEN = aisle(H) + 12, H2 = 28;                            // opening width; the far area's horizon
  G.px(0, 0, OPEN, H2, C_FARWALL);
  for (int x = 4; x < OPEN - 2; x += 9) G.px(x, 6, 6, 12, C_SKY2);      // big windows far away
  G.px(0, H2, OPEN, H - H2, C_FARFLOOR);
  for (int y = H2; y < H; y++) { const int r = aisle(H) + (H - y) / 6, l = aisleL(H) + (H - y) / 3;
                                 if (r > l) G.px(l, y, r - l, 1, C_AISLE); }
  G.px(OPEN, 0, 2, H, C_TWALL2);                                     // the end of our wall
  // a couple of rows of other desks further away: just tops, legs and small dark monitors; none in the aisle
  static const uint16_t C_FARDESK = RGB(214, 190, 120), C_FARMON = RGB(70, 74, 86);
  for (int row = 0; row < 2; row++) {
    const int ty = H + 6 + row * 9, mh = 4 + row, mw = 6 + row, x0 = aisle(ty) + 1;
    G.px(x0, ty, 160 - x0, 1 + row, C_FARDESK);
    G.px(x0, ty + 1 + row, 1, 4 + row, C_DESKLEG);
    for (int x = x0 + 22; x < 160; x += 26) G.px(x, ty + 1 + row, 1, 4 + row, C_DESKLEG);
    for (int x = x0 + 4 + row * 9; x < 154; x += 21) G.px(x, ty - mh, mw, mh, C_FARMON);
  }
  // side wall on Geoff's right, coming towards us; the left is open (the aisle)
  const int CORNER = WALL_X - (DESK_Y - H) / 4;              // where it meets the far wall
  for (int y = 0; y < 120; y++) {
    const int x = y <= H ? CORNER : CORNER + (y - H) / 4;    // its foot runs towards us, down and right
    if (x < 160) { G.px(x, y, 160 - x, 1, C_TWALL2); G.px(x, y, 1, 1, y < H ? C_TWALL : C_CARPET2); }
  }
  G.px(CORNER, 0, 1, H, C_CAB2);
}
static void longDesk(Grid& G) {                     // one long yellow desk along the wall
  G.px(DESK_X0, DESK_Y, WALL_X - DESK_X0, 3, C_TDESK); G.px(DESK_X0, DESK_Y + 2, WALL_X - DESK_X0, 1, C_TDESK2);
  for (int x = DESK_X0 + 1; x < WALL_X - 10; x += 50) G.px(x, DESK_Y + 3, 3, FLOOR - 4 - DESK_Y - 3, C_DESKLEG);
  G.px(WALL_X - 4, DESK_Y + 3, 3, FLOOR - 4 - DESK_Y - 3, C_DESKLEG);
}
static void monitor(Grid& G, int x, int y, int w, int h, uint16_t bg) {
  G.box(x, y, w, h, C_MON); G.px(x + 2, y + 2, w - 4, h - 4, bg);
}
static void myStation(Grid& G, uint32_t t, bool busy) {                    // dual monitors on one arm, like the office
  const int Y = 38, W = 25, H = 19;
  G.px(ME_X - 1, Y + 8, 2, DESK_Y - Y - 8, C_LEG);  // arm pole + crossbar
  G.px(ME_X - 6, DESK_Y - 2, 12, 2, C_LEG);
  G.px(ME_X - 20, Y + 8, 40, 2, C_LEG);
  monitor(G, ME_X - 26, Y, W, H, C_MUSBG);           // left: music
  G.px(ME_X - 24, Y + 2, 4, H - 4, C_MUSSIDE);
  static const uint16_t art[] = {RGB(220, 90, 120), RGB(90, 140, 230), RGB(240, 190, 70), RGB(120, 200, 170)};
  for (int r = 0; r < 4; r++) {
    const int y = Y + 4 + 3 * r;
    if (r == 1) G.px(ME_X - 19, y - 1, W - 9, 3, C_MUSROW);
    G.px(ME_X - 18, y, 2, 1, art[r]);
    G.px(ME_X - 15, y, 5 + (r * 5) % 6, 1, r == 1 ? C_MUSGRN : C_MUSTXT);
  }
  monitor(G, ME_X + 1, Y, W, H, C_SCR);              // right: Claude Code chat, like the office screen
  {
    const int x = ME_X + 3, y = Y + 2, w = W - 4;
    G.frame(x, y, w, 7, C_CLAWD);                     // welcome box: orange frame, tiny Claude, title
    const int sx = G.sx(x + 2), sy = G.sy(y + 1) + 2;
    G.g.fillRect(sx + 1, sy, 10, 6, C_CLAWD);
    G.g.fillRect(sx, sy + 3, 1, 2, C_CLAWD); G.g.fillRect(sx + 11, sy + 3, 1, 2, C_CLAWD);
    G.g.fillRect(sx + 3, sy + 1, 1, 2, C_EYE); G.g.fillRect(sx + 8, sy + 1, 1, 2, C_EYE);
    G.g.fillRect(sx + 2, sy + 6, 1, 2, C_CLAWD); G.g.fillRect(sx + 4, sy + 6, 1, 2, C_CLAWD);
    G.g.fillRect(sx + 7, sy + 6, 1, 2, C_CLAWD); G.g.fillRect(sx + 9, sy + 6, 1, 2, C_CLAWD);
    G.px(x + 9, y + 2, 10, 1, C_TEXT); G.px(x + 9, y + 4, 7, 1, C_MUSDIM);
    G.px(x, y + 8, w, 3, C_PROMPTBG);                 // my prompt
    // while I work: type a prompt (2 s), then Claude streams its reply (3 s), and again
    const uint32_t cyc = RT % 5000;
    const bool typing = busy && cyc < 2000, streaming = busy && cyc >= 2000;
    const int pw = typing ? (int)(cyc * 12 / 2000) : 12;
    G.px(x + 1, y + 9, 1, 1, C_K4); if (pw > 0) G.px(x + 3, y + 9, pw, 1, C_TEXT);
    if (typing && (RT / 250) % 2) G.px(x + 3 + pw, y + 8, 1, 3, C_TEXT);
    if (!typing) {
      G.px(x + 1, y + 12, 1, 1, C_CLAWD);             // Claude's reply: orange bullet
      const int n = streaming ? (int)((cyc - 2000) / 100) : 29;
      const int a = n < 14 ? n : 14, b = n < 14 ? 0 : (n - 14 < 13 ? n - 14 : 13);
      if (a > 0) G.px(x + 3, y + 12, a < 4 ? a : 4, 1, C_K3);
      if (a > 5) G.px(x + 8, y + 12, a - 5, 1, C_K4);
      if (b > 0) G.px(x + 3, y + 14, b, 1, C_K2);
    }
    // Claude on the desk, 2/3 the office size: runs back and forth while it generates, looks up at the screen
    // while I type (or when nothing is happening)
    int cxp = ME_X + 25, dir = -1, stepc = 0;
    if (streaming) {                                  // same run as the office crab: 1 px per 30 ms, legs every 90 ms
      const uint32_t w = (RT / 5000) * 3000 + (cyc - 2000);   // running time so far, so it carries on where it stopped
      const int span = 13, lap = (int)(w / 30) % (2 * span);
      cxp = ME_X + 20 + (lap < span ? lap : 2 * span - lap); dir = lap < span ? +1 : -1; stepc = (int)((RT / 90) % 2);
    }
    ScaleGfx sg(G.g, 2, 3, G.sx(cxp) - 2 * 40 * 2 / 3, G.sy(DESK_Y) - 2 * 40 * 2 / 3);
    Grid C(sg, 2);
    office::clawd(C, 40, 40, dir, stepc, !streaming);
  }
}
static void rustyStation(Grid& G, uint32_t t) {                 // one monitor on its own stand, Creatorverse dashboard
  const int W = 28, H = 20, X = RU_X - W / 2, Y = 36;
  G.px(RU_X - 1, Y + H, 2, DESK_Y - Y - H - 1, C_LEG);
  G.px(RU_X - 7, DESK_Y - 2, 14, 2, C_LEG);
  monitor(G, X, Y, W, H, C_DASH);
  G.px(X + 2, Y + 2, W - 4, 3, coffee::C_PLANET2);  // header bar
  G.px(X + 3, Y + 3, 2, 1, coffee::C_PLANET1); G.px(X + 6, Y + 3, 8, 1, C_TEXT);
  static const int hgt[] = {4, 6, 5, 8, 7, 10, 9};   // little bar chart
  for (int i = 0; i < 7; i++) {
    const int h = hgt[i] + (int)((t / 700 + i * 3) % 3) - 1;
    G.px(X + 4 + i * 3, Y + H - 3 - h, 2, h, i % 2 ? coffee::C_PLANET1 : coffee::C_PLANET3);
  }
  G.px(X + 3, Y + H - 3, W - 6, 1, C_MUSDIM);
}
static void geoffStation(Grid& G, uint32_t t) {                 // monitor, laptop standing closed, robot planter with ivy
  const int W = 25, H = 19, X = GE_X - W / 2, Y = 36;
  G.px(X + W / 2 - 1, Y + H, 2, DESK_Y - Y - H - 1, C_LEG);
  G.px(X + W / 2 - 6, DESK_Y - 2, 12, 2, C_LEG);
  monitor(G, X, Y, W, H, C_DOC);                     // a doc / PR page, light theme
  G.px(X + 2, Y + 2, W - 4, 2, C_DOCL);
  const int sc = (int)((RT / 1500) % 5);                // he scrolls now and then
  for (int r = 0; r < 5; r++) G.px(X + 4, Y + 6 + r * 2, 8 + ((r + sc) * 7) % 10, 1, (r + sc) % 5 == 2 ? C_K2 : C_DOCL);
  // laptop closed in a vertical stand, edge-on
  // MacBook open on a raised stand
  const int L0 = X + W + 2, L1 = WALL_X - 2;                    // columns it spans
  G.px(L0 + 2, DESK_Y - 1, L1 - L0 - 3, 1, C_LEG);              // stand foot
  G.px(L0 + 3, DESK_Y - 7, 2, 6, C_LEG); G.px(L1 - 4, DESK_Y - 8, 2, 7, C_LEG);
  for (int x = L0; x < L1; x++) {
    const int top = DESK_Y - 20, bot = DESK_Y - 10;
    G.px(x, top, 1, bot - top, C_MAC);                          // lid (silver bezel)
    if (x > L0 && x < L1 - 1) G.px(x, top + 1, 1, bot - top - 2, C_SCR);
    G.px(x, bot, 1, 2, C_MAC2);                                 // base on the stand
  }
  for (int r = 0; r < 3; r++) G.px(L0 + 2, DESK_Y - 17 + r * 2, 3 + (r * 5) % 6, 1, r == 1 ? C_K3 : (r == 2 ? C_K2 : C_K4));
  G.px(L0 + 2, DESK_Y - 19, L1 - L0 - 4, 1, C_MUSDIM);          // menu bar
  // tiny robot pot with ivy on top, trailing over the sides
  const int PX = X - 9, PB = DESK_Y;
  G.box(PX, PB - 8, 9, 8, C_POD); G.px(PX + 1, PB - 2, 7, 1, C_POD2);
  G.px(PX + 2, PB - 6, 1, 2, C_EYE); G.px(PX + 6, PB - 6, 1, 2, C_EYE);
  G.px(PX + 4, PB - 11, 1, 3, C_LEG); G.px(PX + 3, PB - 12, 3, 1, C_LED);   // little antenna
  G.px(PX + 1, PB - 11, 3, 3, C_IVY); G.px(PX + 5, PB - 10, 4, 2, C_IVY2); G.px(PX - 1, PB - 10, 2, 2, C_IVY);
  const int sw = (int)((RT / 600) % 2);
  G.px(PX - 1, PB - 8, 1, 4, C_IVY2); G.px(PX - 2 - sw, PB - 5, 1, 2, C_IVY);
  G.px(PX + 9, PB - 9, 1, 5, C_IVY2); G.px(PX + 10 + sw, PB - 5, 1, 3, C_IVY);
}
static void chairBack(Grid& G, int cx, int w, int top) {   // office chair from behind
  G.px(cx - 1, SEAT + 2, 2, FLOOR - SEAT - 5, C_CHAIR);
  G.px(cx - 8, FLOOR - 4, 16, 1, C_CHAIR);
  G.px(cx - 9, FLOOR - 3, 3, 3, C_OUT); G.px(cx + 6, FLOOR - 3, 3, 3, C_OUT); G.px(cx - 1, FLOOR - 3, 3, 3, C_OUT);
  G.px(cx - w / 2 - 1, SEAT, w + 2, 3, C_CHAIR);
  G.blob(cx - w / 2, top, w, SEAT - top + 1, C_CHAIR, C_OUT);
  G.px(cx - w / 2 + 2, top + 2, w - 4, 1, C_CARPET);
}
// person from behind, seated. Head + shoulders + arms reaching forward; the chair back hides the rest.
// look: 0 facing the desk, -1 / +1 head turned left / right. kick: feet paddling (scooting on the chair).
static void backPerson(Grid& G, const Person& p, int cx, int look = 0, int kick = -1) {
  const bool me = p.hair == coffee::HAIR_ME;
  const int bw = me ? 16 : 20, torso = me ? 13 : 19, headW = me ? 20 : 18, headH = me ? 13 : 15;
  const int shirtTop = SEAT - torso, headTop = shirtTop - headH + 2;
  const int la = kick == 0 ? 2 : 0, lb = kick == 1 ? 2 : 0;           // feet under the seat
  G.box(cx - 8 - la, FLOOR - 7 - la / 2, 6, 3, p.shoe); G.box(cx + 2 + lb, FLOOR - 7 - lb / 2, 6, 3, p.shoe);
  G.box(cx - bw / 2 - 3, shirtTop + 2, 4, 7, p.shirt);             // sleeves
  G.box(cx + bw / 2 - 1, shirtTop + 2, 4, 7, p.shirt);
  G.box(cx - bw / 2 - 2, shirtTop + 8, 3, 5, C_BODY);              // arms going forward to the desk
  G.box(cx + bw / 2 - 1, shirtTop + 8, 3, 5, C_BODY);
  if (p.watch) G.px(cx - bw / 2 - 2, shirtTop + 11, 3, 1, C_OUT);
  G.box(cx - bw / 2, shirtTop, bw, torso, p.shirt);
  G.px(cx - bw / 2 + 1, shirtTop + 1, bw - 2, 1, p.shirt2);         // collar shade
  const int hx = cx - headW / 2;
  if (look) {                                                       // head turned: side profile
    if (me) bus::sideHead(G, cx, headTop, look, false);
    else coffee::sideHeadP(G, p, cx, headTop + 1, look, false);
    return;
  }
  if (me) {                                                         // same back view as the walk to the door
    G.box(hx, headTop, 20, 13, C_BODY);
    G.px(hx + 1, headTop + 1, 18, 9, C_HAIR);
    G.px(hx + 1, headTop - 2, 18, 1, C_PHONE);
    G.px(hx - 1, headTop - 1, 2, 1, C_PHONE); G.px(hx + 19, headTop - 1, 2, 1, C_PHONE);
    G.px(hx - 2, headTop, 1, 4, C_PHONE); G.px(hx + 21, headTop, 1, 4, C_PHONE);
    G.blob(hx - 4, headTop + 3, 5, 8, C_PHONE, C_OUT); G.blob(hx + 19, headTop + 3, 5, 8, C_PHONE, C_OUT);
    return;
  }
  G.blob(hx - 2, headTop + 6, 3, 5, C_BODY, C_OUT);                 // ears
  G.blob(hx + headW - 1, headTop + 6, 3, 5, C_BODY, C_OUT);
  G.box(hx, headTop, headW, headH, C_BODY);
  if (p.hair == coffee::HAIR_GREY) {                                // silver quiff swept up, short at the nape
    G.px(hx + 1, headTop - 3, headW - 2, 4, coffee::C_GREYHAIR);
    G.px(hx + 3, headTop - 4, headW - 7, 1, coffee::C_GREYHAIR);
    G.px(hx + 1, headTop + 1, headW - 2, headH - 5, coffee::C_GREYHAIR);
    G.px(hx + 4, headTop - 3, 1, 2, coffee::C_GREYHAIR2); G.px(hx + 9, headTop - 4, 1, 2, coffee::C_GREYHAIR2);
    G.px(hx + 13, headTop - 3, 1, 2, coffee::C_GREYHAIR2);
  } else {                                                          // short spiky dark hair
    G.px(hx + 1, headTop + 1, headW - 2, headH - 5, C_HAIR);
    G.px(hx + 1, headTop - 1, headW - 2, 2, C_HAIR);
    for (int i = 0; i < 6; i++) G.px(hx + 2 + i * 3, headTop - 3 - (i % 2), 1, 2 + (i % 2), C_HAIR);
  }
  if (p.glasses) { G.px(hx - 1, headTop + 6, 2, 1, C_OUT); G.px(hx + headW - 1, headTop + 6, 2, 1, C_OUT); }  // temples
}
static void myCabinet(Grid& G) {                   // white drawer cabinet under the desk, on my right (as in the office)
  const int x = ME_X + 11, w = 15, top = DESK_Y + 4, bot = FLOOR - 4;
  G.box(x, top, w, bot - top, C_CAB);
  for (int r = 1; r < 3; r++) G.px(x + 1, top + r * (bot - top) / 3, w - 2, 1, C_CAB2);
  for (int r = 0; r < 3; r++) G.px(x + w / 2 - 2, top + 2 + r * (bot - top) / 3, 4, 1, C_LEG);   // handles
}
static void stackChan(Grid& G, int x, int blink) {  // tiny Stack-chan on my desk, facing us; drawn in screen pixels
  Gfx& g = G.g;
  const int X = G.sx(x), B = G.sy(DESK_Y);           // bottom-left on the desk
  g.fillRect(X + 1, B - 3, 12, 3, C_OUT); g.fillRect(X + 2, B - 2, 10, 1, C_TWALL);      // base
  g.fillRect(X, B - 16, 14, 13, C_OUT); g.fillRect(X + 1, B - 15, 12, 11, C_TWALL);      // shell
  g.fillRect(X + 2, B - 14, 10, 8, C_OUT);                                               // screen face
  if (blink) { g.fillRect(X + 4, B - 11, 2, 1, C_TEXT); g.fillRect(X + 8, B - 11, 2, 1, C_TEXT); }
  else { g.fillRect(X + 4, B - 12, 2, 2, C_TEXT); g.fillRect(X + 8, B - 12, 2, 2, C_TEXT); }
  g.fillRect(X + 6, B - 8, 2, 1, C_TEXT);                                                // mouth
}
static void keyboardMouse(Grid& G, int x0, int x1, int mx) {       // peeking out beside each person
  G.px(x0, DESK_Y - 1, x1 - x0, 1, C_KEYB);
  G.blob(mx, DESK_Y - 2, 4, 2, C_KEYB, C_OUT);
}
// speech bubbles: 0 "...", 1 "?", 2 "!?", 3 fries (Ben: food?)
static void say(Grid& G, int x, int y, int kind, uint32_t t) {
  if (kind == 0) { coffee::dots(G, x, y, t); return; }
  if (kind == 3) {
    coffee::bubble(G, x, y, 13, 13);
    static const int fx[] = {3, 4, 5, 6, 7, 8, 9}, fh[] = {4, 6, 5, 7, 5, 6, 4};
    for (int i = 0; i < 7; i++) G.px(x + fx[i], y + 7 - fh[i] + 2, 1, fh[i], coffee::C_YOLKISH);   // chips
    G.px(x + 3, y + 7, 7, 4, C_SIGN2); G.px(x + 4, y + 11, 5, 1, C_SIGN2);                        // red carton
    G.px(x + 5, y + 8, 3, 2, coffee::C_YOLKISH);                                                   // logo
    return;
  }
  const int w = kind == 1 ? 9 : 11;
  coffee::bubble(G, x, y, w, 10);
  const int gx = x + (w - (kind == 1 ? 3 : 5)) / 2, gy = y + 2;
  const uint16_t c = C_SIGN2;                                                   // red marks
  if (kind == 2) { G.px(gx, gy, 1, 4, c); G.px(gx, gy + 5, 1, 1, c); }         // "!"
  const int qx = kind == 2 ? gx + 2 : gx;                                       // "?"
  G.px(qx, gy, 2, 1, c); G.px(qx + 2, gy + 1, 1, 1, c); G.px(qx + 1, gy + 2, 1, 2, c);
  G.px(qx + 1, gy + 5, 1, 1, c);
}
// a person walking/standing in front of the desks, drawn 7/6 bigger (a bit closer to us). X = their centre.
static void laneWalker(Gfx& g, const Person& p, int X, int dir, int pose, int hold) {
  const int K = 60;                                               // walker drawn at grid x K, feet at grid 100
  ScaleGfx sg(g, 7, 6, 2 * X - 2 * K * 7 / 6, 2 * LANE_FEET - 2 * 100 * 7 / 6);
  Grid W(sg, 2);
  coffee::walker(W, p, K, dir, pose, hold);
}
static int laneHead(const Person& p) {                            // grid y of the top of a lane walker's head
  const int head = 100 - p.legs - p.torso + 1 - (p.hair == coffee::HAIR_ME ? 12 : 13);
  return LANE_FEET - (100 - head) * 7 / 6;
}
static bool in(uint32_t t, uint32_t a, uint32_t b) { return t >= a && t < b; }

static void play(Gfx& g, uint32_t t) {
  Grid G(g, 2);
  const int step = 1 + (int)((t / 170) % 2);
  // ---- where I am: 0 seated at my desk, 1 scooting/seated by Geoff, 2 walking/standing in the lane
  int myX = ME_X, myDy = 0, mode = 0, kick = -1, myDir = +1, myPose = 0;
  if (t >= SC1 && t < SC2E) {                                     // scoot on the chair, feet paddling
    mode = 1;
    const int fx = TALK_X - 4;
    if (t < SC1E) { const uint32_t u = t - SC1; myDy = lerpi(0, 8, (int)u, 500); myX = easeOut(ME_X, fx, (int)u, SC1E - SC1); kick = (int)((t / 150) % 2); }
    else if (t < SC2) { myDy = 8; myX = fx; }
    else { const uint32_t u = t - SC2; myX = easeOut(fx, ME_X, (int)u, SC2E - SC2); myDy = (int)u > (int)(SC2E - SC2) - 500 ? lerpi(8, 0, (int)u - (int)(SC2E - SC2 - 500), 500) : 8; kick = (int)((t / 150) % 2); }
  } else if (t >= WK1 && t < WK2E) {                              // stand up, walk over, stand by Geoff, walk back
    mode = 2;
    if (t < WK1E) { myX = lerpi(ME_X, TALK_X - 2, (int)(t - WK1), WK1E - WK1); myPose = step; }
    else if (t < WK2) myX = TALK_X - 2;
    else { myX = lerpi(TALK_X - 2, ME_X, (int)(t - WK2), WK2E - WK2); myDir = -1; myPose = step; }
  }
  const bool rustyHere = t < LEAVE, geoffHere = t < LEAVE;
  // ---- who looks where
  int myLook = 0, ruLook = 0, geLook = 0;
  if (mode == 1 && t >= SC1E - 200 && t < SC2) { myLook = +1; geLook = -1; }
  if (in(t, TK2 - 400, WK2 + 200)) geLook = -1;
  if (in(t, Q2 + 100, Q2 + 1300)) ruLook = +1;                    // Rusty glances at Geoff's "?", back to work
  if (in(t, Q2 + 200, WK1)) myLook = +1;                           // I look over at him too, then get up
  if (in(t, TOM_AT, TOM_OUT)) geLook = -1;
  if (in(t, TK3 + 300, TK3 + 2600)) { myLook = +1; ruLook = +1; } // we both turn to watch Tom
  if (in(t, BEN_IN + 900, BEN_AT + 300)) myLook = +1;             // I look at Ben coming in, then work
  if (in(t, BEN_AT, LEAVE)) { geLook = -1; ruLook = +1; }
  if (in(t, LEAVE + 300, LEAVE + 2600)) myLook = -1;              // and watch them leave
  // ---- the desks
  team::room(G);
  myStation(G, t, mode == 0 && myLook == 0);
  rustyStation(G, t);
  geoffStation(G, t);
  longDesk(G);
  myCabinet(G);
  stackChan(G, DESK_X0 + 4, (RT % 3000) < 150);
  keyboardMouse(G, ME_X - 12, ME_X + 12, ME_X + 13);
  keyboardMouse(G, RU_X - 14, RU_X + 14, RU_X + 16);
  keyboardMouse(G, GE_X - 14, GE_X + 14, GE_X + 16);
  if (mode == 0) backPerson(G, coffee::ME, ME_X, myLook);
  if (rustyHere) backPerson(G, coffee::DARK, RU_X, ruLook);
  if (geoffHere) backPerson(G, coffee::GREY, GE_X, geLook);
  if (mode != 1) chairBack(G, ME_X, 18, SEAT - 8);
  chairBack(G, RU_X, 20, SEAT - 9);
  chairBack(G, GE_X, 20, SEAT - 9);
  if (mode == 1) {                                                // me on my chair, a bit in front of Rusty's
    G.oy = myDy;
    backPerson(G, coffee::ME, myX, myLook, kick);
    chairBack(G, myX, 18, SEAT - 8);
    G.oy = 0;
  }
  // ---- people in front of the desks
  if (mode == 2) laneWalker(g, coffee::ME, myX, myDir, myPose, 0);
  if (in(t, TOM_IN, TOM_GONE)) {
    const bool wave = in(t, TK3, TK3 + 1200) || in(t, TK3 + 2400, TK3 + 3500);
    const int x = t < TOM_AT ? lerpi(-14, TALK_X, (int)(t - TOM_IN), TOM_AT - TOM_IN)
                : (t < TOM_OUT ? TALK_X : lerpi(TALK_X, -14, (int)(t - TOM_OUT), TOM_GONE - TOM_OUT));
    const bool walking = t < TOM_AT || t >= TOM_OUT;
    laneWalker(g, TOM, x, t >= TOM_OUT ? -1 : +1, walking ? step : 0, wave ? 3 + (int)((RT / 250) % 2) : 0);
  }
  if (in(t, BEN_IN, LEFT)) {
    const int x = t < BEN_AT ? lerpi(-14, TALK_X - 2, (int)(t - BEN_IN), BEN_AT - BEN_IN)
                : (t < LEAVE ? TALK_X - 2 : TALK_X - 2 - lerpi(0, 170, (int)(t - LEAVE), LEFT - LEAVE));
    laneWalker(g, BEN, x, t >= LEAVE ? -1 : +1, (t < BEN_AT || t >= LEAVE) ? step : 0, 0);
  }
  if (t >= LEAVE && t < LEFT) {                                   // the three of them head out in a line
    const int d = lerpi(0, 170, (int)(t - LEAVE), LEFT - LEAVE);
    laneWalker(g, coffee::DARK, RU_X - 12 - d, -1, step, 0);
    laneWalker(g, coffee::GREY, GE_X + 8 - d, -1, step, 0);
  }
  // ---- talk
  const int myHead = mode == 1 ? SEAT - 13 - 13 + 2 + myDy : (mode == 2 ? laneHead(coffee::ME) : SEAT - 24);
  const int geHead = SEAT - 19 - 15 + 2, ruHead = geHead, tall = laneHead(TOM);
  if (in(t, Q1, SC1)) say(G, ME_X - 2, myHead - 13, 2, t);
  if (in(t, TK1, TK1 + 1000) || in(t, TK1 + 2200, TK1 + 3100)) say(G, myX - 6, myHead - 11, 0, t);
  if (in(t, TK1 + 1100, TK1 + 2100)) say(G, GE_X - 2, geHead - 12, 0, t);
  if (in(t, Q2, WK1)) say(G, GE_X - 2, geHead - 13, 1, t);
  if (in(t, TK2, TK2 + 1000) || in(t, TK2 + 2200, TK2 + 3200)) say(G, GE_X - 2, geHead - 12, 0, t);
  if (in(t, TK2 + 1100, TK2 + 2100)) say(G, myX - 8, myHead - 11, 0, t);
  if (in(t, TK3, TK3 + 1200) || in(t, TK3 + 2400, TK3 + 3500)) say(G, TALK_X - 24, tall - 8, 0, t);  // clear of his arm
  if (in(t, TK3 + 1300, TK3 + 2300)) say(G, GE_X - 2, geHead - 12, 0, t);
  if (in(t, BEN_AT + 100, TK4 + 1100)) say(G, TALK_X - 14, tall - 16, 3, t);   // Ben (once he's stopped): fries?
  if (in(t, TK4 + 1100, TK4 + 2100)) say(G, GE_X - 2, geHead - 12, 0, t);
  if (in(t, TK4 + 2200, TK4 + 3200)) say(G, RU_X - 4, ruHead - 12, 0, t);
}
}  // namespace team

static constexpr Slow TEAM_SLOW[] = {{300, 1500, 40}, {4700, 7900, 15}, {10000, 11000, 40}, {13900, 17200, 15}, {18900, 19900, 40}, {22500, 26200, 13}, {28900, 29500, 40}, {31900, 35400, 15}};   // coding, the chats
static bool sceneTeam(Gfx& g, uint32_t rt) {
  RT = rt;
  const uint32_t t = storyT(rt, TEAM_SLOW);
  team::play(g, t);
  return t >= team::TEAM_MS;
}

// ---------------------------------------------------------------- scene table
// =================================================================== REACTIONS (80x60 grid, 4 px)
// Short reaction loops (sent from the phone or a head pat). Each is REACT_MS long.
namespace react {
// Face only, black and white, like a little LED-matrix face on a smart plant pot: white eyes and mouth on black.
// Glasses (white frames) and headphones (white outline) only on some. 80x60 grid, 4 px blocks.
static constexpr uint16_t W = RGB(250, 250, 250), K = RGB(0, 0, 0);
static const uint32_t REACT_MS = 12000;   // one loop; a reaction stays until a tap or another pick
static const int LX = 25, RX = 55, EY = 27, MX = 40, MY = 45;   // eye centres, mouth centre

static void glyph(Grid& G, const char* const* rows, int n, int x, int y, int s = 1) {
  for (int r = 0; r < n; r++) for (int k = 0; rows[r][k]; k++) if (rows[r][k] == 'X') G.px(x + k * s, y + r * s, s, s, W);
}
static const char* Q[] = {".XXX.", "X...X", "....X", "...X.", "..X..", "..X..", ".....", "..X.."};
static const char* EX[] = {"XX", "XX", "XX", "XX", "XX", "..", "XX"};
static const char* HEART[] = {".XX.XX.", "XXXXXXX", "XXXXXXX", ".XXXXX.", "..XXX..", "...X..."};
static const char* ZZ[] = {"XXXX", "..X.", ".X..", "XXXX"};

// ---- eyes
static void eyeOpen(Grid& G, int x, int y, int h = 12) {   // rounded pill; h shrinks to blink
  if (h < 2) h = 2;
  G.px(x - 4, y - h / 2, 8, h, W); if (h > 3) G.px(x - 5, y - h / 2 + 1, 10, h - 2, W);
}
static void eyeLook(Grid& G, int x, int y, int dx, int dy) {  // open eye with a black pupil gap showing direction
  eyeOpen(G, x, y); G.px(x - 1 + dx * 2, y - 2 + dy * 2, 3, 4, K);
}
static void eyeHappy(Grid& G, int x, int y) {               // ^
  G.px(x - 6, y + 2, 3, 2, W); G.px(x - 4, y, 3, 2, W); G.px(x - 2, y - 2, 4, 2, W);
  G.px(x + 1, y, 3, 2, W); G.px(x + 3, y + 2, 3, 2, W);
}
static void eyeLine(Grid& G, int x, int y) { G.px(x - 5, y, 10, 2, W); }
static void eyeHalf(Grid& G, int x, int y, int dx) {        // bored: flat top lid
  G.px(x - 5, y - 1, 10, 1, W); G.px(x - 4, y + 1, 8, 4, W); G.px(x - 1 + dx * 2, y + 1, 3, 2, K);
}
static void eyeWide(Grid& G, int x, int y, int dx = 0) {     // shocked: big ring, tiny pupil
  G.px(x - 6, y - 7, 12, 14, W); G.px(x - 7, y - 6, 14, 12, W);
  G.px(x - 5, y - 5, 10, 10, K); G.px(x - 1 + dx * 2, y - 1, 3, 3, W);
}
static void eyeAngry(Grid& G, int x, int y, bool left) {      // open eye, top slanting down towards the nose
  eyeOpen(G, x, y + 1, 11);
  for (int j = 0; j < 10; j++) { const int h = (left ? j : 9 - j) / 2 + 1; G.px(x - 5 + j, y - 5, 1, h, K); }
  for (int j = 0; j < 10; j++) { const int b = (left ? j : 9 - j) / 2; G.px(x - 5 + j, y - 7 + b, 1, 1, W); }   // brow
}
static void eyeX(Grid& G, int x, int y, bool left) {          // > <
  const int d = left ? 1 : -1;
  G.px(x - 2 * d - 1, y - 4, 2, 2, W); G.px(x - 1, y - 2, 2, 2, W); G.px(x + 2 * d - 1, y, 2, 2, W);
  G.px(x - 1, y + 2, 2, 2, W); G.px(x - 2 * d - 1, y + 4, 2, 2, W);
}
static void eyeHeart(Grid& G, int x, int y) { glyph(G, HEART, 6, x - 7, y - 6, 2); }

// ---- mouths
static void mSmile(Grid& G, int y) { G.px(MX - 6, y - 1, 2, 2, W); G.px(MX - 4, y + 1, 8, 2, W); G.px(MX + 4, y - 1, 2, 2, W); }
static void mFlat(Grid& G, int y) { G.px(MX - 4, y, 8, 2, W); }
static void mO(Grid& G, int y, int s) { G.px(MX - s, y - s, 2 * s, 2 * s, W); if (s > 2) G.px(MX - s + 2, y - s + 2, 2 * s - 4, 2 * s - 4, K); }
static void mGrin(Grid& G, int y) { G.px(MX - 7, y - 2, 14, 2, W); G.px(MX - 6, y, 12, 2, W); G.px(MX - 4, y + 2, 8, 2, W); }
static void mGrit(Grid& G, int y) {
  G.px(MX - 8, y - 3, 16, 7, W); G.px(MX - 7, y, 14, 1, K);
  for (int x = MX - 5; x < MX + 6; x += 3) G.px(x, y - 2, 1, 5, K);
}
static void mWavy(Grid& G, int y) {
  for (int i = 0; i < 4; i++) G.px(MX - 8 + i * 4, y + ((i % 2) ? -1 : 0), 4, 2, W);
}

// ---- accessories
static void glasses(Grid& G, int dy = 0, int tilt = 0) {     // white frames around both eyes
  G.frame(LX - 9, EY - 9 + dy, 18, 18, W);
  G.frame(RX - 9, EY - 9 + dy + tilt, 18, 18, W);
  G.px(LX + 9, EY - 2 + dy + (tilt > 0 ? 1 : 0), RX - LX - 18, 1, W);
  G.px(LX - 13, EY - 3 + dy, 4, 1, W); G.px(RX + 9, EY - 3 + dy + tilt, 4, 1, W);
}
static void headphones(Grid& G) {                            // band over the top, cups at the sides
  G.px(14, 6, 52, 1, W); G.px(10, 7, 4, 1, W); G.px(66, 7, 4, 1, W);
  G.px(8, 8, 2, 12, W); G.px(70, 8, 2, 12, W);
  G.frame(3, 20, 8, 18, W); G.px(5, 23, 4, 12, W);
  G.frame(69, 20, 8, 18, W); G.px(71, 23, 4, 12, W);
}
// calm blink: a quick close every few seconds (a double blink now and then)
static int blinkH(uint32_t t, int open = 12) {
  const uint32_t b = (t + 700) % 4300;
  if (b < 80) return 4; if (b < 160) return 2; if (b < 240) return 6;
  if ((t / 4300) % 3 == 2 && b >= 380 && b < 540) return b < 460 ? 3 : 7;
  return open;
}
static bool blinking(uint32_t t) { return blinkH(t) < 12; }
static uint32_t loopT(uint32_t t) { return t % REACT_MS; }

// shook: wide eyes behind glasses; the glasses hop once a loop, the pupils glance around slowly
static void shook(Gfx& g, uint32_t t) {
  Grid G(g, 4); G.px(0, 0, 80, 60, K);
  const uint32_t c = loopT(t);
  const int hop = c < 200 ? -4 : c < 360 ? -2 : 0;
  const int gl = (int)((t / 2600) % 4), dx = gl == 1 ? -1 : gl == 3 ? 1 : 0;
  if (blinking(t)) { eyeLine(G, LX, EY); eyeLine(G, RX, EY); }
  else { eyeWide(G, LX, EY, dx); eyeWide(G, RX, EY, dx); }
  mO(G, MY + 1, 3);
  glasses(G, hop);
  glyph(G, EX, 7, 64, 3); glyph(G, Q, 8, 68, 2);
}
// huh: one squinty eye, one raised brow; question marks come one by one, then the look drifts the other way
static void huh(Gfx& g, uint32_t t) {
  Grid G(g, 4); G.px(0, 0, 80, 60, K);
  const uint32_t c = loopT(t);
  const int side = c < 6000 ? -1 : 1;
  if (blinking(t)) eyeLine(G, LX, EY + 1); else eyeLook(G, LX, EY + 1, side, -1);
  G.px(RX - 5, EY - 2, 10, 6, W); G.px(RX - 2 + side, EY - 1, 3, 3, K);
  G.px(RX - 6, EY - (c % 6000 < 300 ? 10 : 9), 12, 2, W);   // brow twitches up once in a while
  mWavy(G, MY);
  for (int i = 0; i < 3; i++) if (c % 6000 > 600u + i * 900u) glyph(G, Q, 8, 60 + i * 6, 3 + (i % 2) * 4);
}
// sleepy: headphones on, heavy lids, one slow yawn, then dozing with drifting z's, then lids half open again
static void sleepy(Gfx& g, uint32_t t) {
  Grid G(g, 4); G.px(0, 0, 80, 60, K);
  const uint32_t c = loopT(t);
  if (c < 3500) {
    eyeHalf(G, LX, EY, 0); eyeHalf(G, RX, EY, 0);
    if (c > 1000 && c < 2600) mO(G, MY, c < 1300 || c > 2300 ? 3 : 4); else mFlat(G, MY);
  } else if (c < 10500) {
    const int dy = c < 4500 ? (int)(c - 3500) / 250 : 4;
    eyeLine(G, LX, EY + dy); eyeLine(G, RX, EY + dy); mO(G, MY + 1, 2);
    for (int i = 0; i < 3; i++) {
      const int k = (int)((c - 3500 + i * 1100) % 3300);
      if (c - 3500 < (uint32_t)(i * 1100)) continue;
      glyph(G, ZZ, 4, 58 + i * 4 + k / 500, 20 - k / 200);
    }
  } else { eyeHalf(G, LX, EY, 0); eyeHalf(G, RX, EY, 0); mFlat(G, MY); }
  headphones(G);
}
// bored: glasses and headphones, half lids, pupils wander slowly side to side, one long sigh
static void bored(Gfx& g, uint32_t t) {
  Grid G(g, 4); G.px(0, 0, 80, 60, K);
  const uint32_t c = loopT(t);
  const int dx = c < 4000 ? 1 : c < 5000 ? 0 : c < 9000 ? -1 : 0;
  if (blinking(t)) { eyeLine(G, LX, EY + 2); eyeLine(G, RX, EY + 2); }
  else { eyeHalf(G, LX, EY, dx); eyeHalf(G, RX, EY, dx); }
  mFlat(G, MY);
  glasses(G, 1); headphones(G);
  if (c > 6500 && c < 8500) { const int k = (int)(c - 6500) / 400; G.frame(MX + 8 + k, MY - 3 - k / 2, 4 + k / 2, 3, W); }
}
// grrr: steady glare and gritted teeth; a short shake at the start, slow steam from both sides
static void grrr(Gfx& g, uint32_t t) {
  Grid G(g, 4); G.px(0, 0, 80, 60, K);
  const uint32_t c = loopT(t);
  G.ox = c < 600 ? (((c / 80) % 2) ? 1 : -1) : 0;
  eyeAngry(G, LX, EY, true); eyeAngry(G, RX, EY, false); mGrit(G, MY);
  for (int s = 0; s < 2; s++) {
    const int k = (int)((t + s * 1500) % 3000);
    if (k > 2000) continue;
    const int x = s ? 70 + k / 500 : 6 - k / 500, y = 22 - k / 160;
    G.frame(x, y, 3 + k / 800, 3 + k / 800, W);
  }
  G.ox = 0;
}
// yay: happy ^ ^ eyes and a grin; a little hop every few seconds, confetti drifting down slowly
static void yay(Gfx& g, uint32_t t) {
  Grid G(g, 4); G.px(0, 0, 80, 60, K);
  const uint32_t b = t % 3000;
  G.oy = (b < 200 || (b > 400 && b < 600)) ? -1 : 0;
  eyeHappy(G, LX, EY); eyeHappy(G, RX, EY); mGrin(G, MY);
  headphones(G);
  G.oy = 0;
  for (int i = 0; i < 14; i++) {
    const int x = (i * 37 + 11) % 80, y = (int)((t / 110 + i * 23) % 70) - 6;
    if (x > 14 && x < 66 && y > 12 && y < 52) continue;
    G.px(x, y, 1 + (i % 2), 1, W);
  }
}
// oops: normal for a moment, then > < with the glasses knocked crooked and a sweat drop sliding slowly
static void oops(Gfx& g, uint32_t t) {
  Grid G(g, 4); G.px(0, 0, 80, 60, K);
  const uint32_t c = loopT(t);
  if (c < 1800) { const int h = blinkH(t); eyeOpen(G, LX, EY, h); eyeOpen(G, RX, EY, h); mSmile(G, MY); glasses(G); }
  else {
    eyeX(G, LX, EY, true); eyeX(G, RX, EY, false); mWavy(G, MY);
    glasses(G, 1, 3);
    const int d = (int)((c - 1800) / 900) % 6;
    G.px(68, 10 + d, 2, 1, W); G.px(67, 11 + d, 4, 3, W); G.px(68, 14 + d, 2, 1, W);
  }
}
// love it: heart eyes beating slowly, a soft smile, a few hearts floating up
static void loveit(Gfx& g, uint32_t t) {
  Grid G(g, 4); G.px(0, 0, 80, 60, K);
  const uint32_t b = t % 1400;
  if (b < 150 || (b > 300 && b < 450)) { eyeHeart(G, LX, EY); eyeHeart(G, RX, EY); }
  else { glyph(G, HEART, 6, LX - 6, EY - 5, 2); glyph(G, HEART, 6, RX - 8, EY - 5, 2); }
  mSmile(G, MY);
  for (int i = 0; i < 3; i++) {
    const int k = (int)((t + i * 1600) % 4800);
    glyph(G, HEART, 6, i % 2 ? 66 : 6, 58 - k / 80 - i * 3);
  }
}
}  // namespace react

template <void (*D)(Gfx&, uint32_t)> static bool reactScene(Gfx& g, uint32_t t) { RT = t; D(g, t); return false; }   // stays until dismissed

struct Scene { const char* name; bool (*draw)(Gfx&, uint32_t); uint32_t lenMs; };
static const Scene SCENES[] = {
    {"gym", sceneGym, GYM_LEN_MS},
    {"bus378", sceneBus, slowLen(BUS_LEN_MS, BUS_SLOW)},
    {"office", sceneOffice, slowLen(office::OFFICE_MS, OFFICE_SLOW)},
    {"lunch", sceneLunch, slowLen(lunch::LUNCH_MS, LUNCH_SLOW)},
    {"coffee", sceneCoffee, slowLen(coffee::COFFEE_MS, COFFEE_SLOW)},
    {"lightrail", sceneLightRail, lightrail::LR_MS},
    {"kbbq", sceneKbbq, slowLen(kbbq::KBBQ_MS, KBBQ_SLOW)},
    {"night", sceneNight, night::NIGHT_MS},
    {"team", sceneTeam, slowLen(team::TEAM_MS, TEAM_SLOW)},
};
static const int NUM_SCENES = sizeof(SCENES) / sizeof(SCENES[0]);

// reactions: played over the scenes when the phone sends one (or his head is patted)
static const Scene REACTS[] = {
    {"shook", reactScene<react::shook>, react::REACT_MS},   {"huh", reactScene<react::huh>, react::REACT_MS},
    {"sleepy", reactScene<react::sleepy>, react::REACT_MS}, {"bored", reactScene<react::bored>, react::REACT_MS},
    {"grrr", reactScene<react::grrr>, react::REACT_MS},     {"yay", reactScene<react::yay>, react::REACT_MS},
    {"oops", reactScene<react::oops>, react::REACT_MS},     {"loveit", reactScene<react::loveit>, react::REACT_MS},
};
static const int NUM_REACTS = sizeof(REACTS) / sizeof(REACTS[0]);
