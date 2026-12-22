// Mac preview: runs gym/scenes.h into a 320x240 framebuffer.
// Writes OUT/fNNNN.rgb (RGB888) + OUT/fNNNN.txt (text draw calls: x y rrggbb font text) per frame.
// usage: preview_host SCENE_INDEX STEP_MS OUT_DIR   (prints scene name + length)
#include "../scenes.h"
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

struct HostGfx : Gfx {
  uint16_t fb[320 * 240];
  FILE* txt = nullptr;
  int ntext = 0;  // texts drawn so far this frame; later rects are logged as occluders ("R x y w h k")
  void fillRect(int x, int y, int w, int h, uint16_t c) override {
    if (ntext) fprintf(txt, "R %d %d %d %d %d\n", x, y, w, h, ntext);
    for (int j = y; j < y + h; j++)
      for (int i = x; i < x + w; i++)
        if (i >= 0 && i < 320 && j >= 0 && j < 240) fb[j * 320 + i] = c;
  }
  void text(const char* s, int x, int y, uint16_t c, Font f) override {
    int r = (c >> 11) << 3, g = ((c >> 5) & 63) << 2, b = (c & 31) << 3;
    fprintf(txt, "T %d %d %02x%02x%02x %d %s\n", x, y, r, g, b, (int)f, s);
    ntext++;
  }
  int textWidth(const char* s, Font f) override {
    static const int adv[] = {6, 4, 16, 8};
    return (int)strlen(s) * adv[f];
  }
};

int main(int argc, char** argv) {
  if (argc < 4) { fprintf(stderr, "usage: %s SCENE STEP_MS OUT\n", argv[0]); return 1; }
  const int idx = atoi(argv[1]), step = atoi(argv[2]);
  const bool re = idx >= 100;                     // 100+ = reactions
  if (idx < 0 || (re ? idx - 100 >= NUM_REACTS : idx >= NUM_SCENES) || step <= 0) { fprintf(stderr, "no scene %d\n", idx); return 2; }
  const std::string out = argv[3];
  const Scene& sc = re ? REACTS[idx - 100] : SCENES[idx];
  static HostGfx g;
  int n = 0;
  for (uint32_t t = 0;; t += step, n++) {
    char p[512];
    snprintf(p, sizeof p, "%s/f%04d.txt", out.c_str(), n);
    g.txt = fopen(p, "w");
    g.ntext = 0;
    for (auto& px : g.fb) px = 0;
    bool done = sc.draw(g, t) || t >= sc.lenMs;   // reactions loop forever: one loop is enough
    fclose(g.txt);
    snprintf(p, sizeof p, "%s/f%04d.rgb", out.c_str(), n);
    FILE* f = fopen(p, "wb");
    for (uint16_t c : g.fb) { unsigned char rgb[3] = {(unsigned char)((c >> 11) << 3), (unsigned char)(((c >> 5) & 63) << 2), (unsigned char)((c & 31) << 3)}; fwrite(rgb, 1, 3, f); }
    fclose(f);
    if (done) break;
  }
  printf("%s %u %d\n", sc.name, sc.lenMs, n + 1);
  return 0;
}
