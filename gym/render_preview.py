"""Build the Mac preview of a scene from gym/scenes.h (same code as the robot).
usage: render_preview.py SCENE_INDEX OUT_DIR [STEP_MS] [KEY_MS,KEY_MS,...]
-> OUT_DIR/<name>.gif + <name>_strip.png (+ <name>_keys.png for the given moments)"""
import subprocess, sys, os, glob, tempfile
from PIL import Image, ImageDraw, ImageFont
here = os.path.dirname(os.path.abspath(__file__))
idx, out = sys.argv[1], sys.argv[2]
step = int(sys.argv[3]) if len(sys.argv) > 3 else 100
tmp = tempfile.mkdtemp(dir=out)
name, length, n = subprocess.check_output([os.path.join(here, "host", "preview_host"), idx, str(step), tmp], text=True).split()
FONTS = {0: ImageFont.load_default(size=9), 1: ImageFont.load_default(size=7), 2: ImageFont.load_default(size=16), 3: ImageFont.load_default(size=9)}
frames = []
for i in range(int(n)):
    im = Image.frombytes("RGB", (320, 240), open(f"{tmp}/f{i:04d}.rgb", "rb").read())
    texts, occ = [], []
    for line in open(f"{tmp}/f{i:04d}.txt"):
        kind, rest = line.rstrip("\n").split(" ", 1)
        if kind == "T":
            x, y, col, f, s = rest.split(" ", 4); texts.append((int(x), int(y), col, int(f), s))
        else:
            x, y, w, h, k = map(int, rest.split()); occ.append((x, y, w, h, k))
    base = im.copy()
    for ti, (x, y, col, f, s) in enumerate(texts):
        layer = Image.new("RGBA", im.size, (0, 0, 0, 0))
        ImageDraw.Draw(layer).text((x, y - 1), s, fill="#" + col, font=FONTS[f])
        for (ox, oy, w, h, k) in occ:   # rects drawn after this text cover it
            if k > ti: layer.paste((0, 0, 0, 0), (ox, oy, ox + w, oy + h))
        im.paste(layer, (0, 0), layer)
    frames.append(im)
for f in glob.glob(f"{tmp}/*"): os.remove(f)
os.rmdir(tmp)
big = [f.resize((640, 480), Image.NEAREST) for f in frames]
big[0].save(f"{out}/{name}.gif", save_all=True, append_images=big[1:], duration=step, loop=0)
picks = [frames[int(k * (len(frames) - 1) / 7)] for k in range(8)]
strip = Image.new("RGB", (4 * 330 + 10, 2 * 250 + 10), (10, 10, 10))
for k, f in enumerate(picks): strip.paste(f, (10 + (k % 4) * 330, 10 + (k // 4) * 250))
strip.save(f"{out}/{name}_strip.png")
if len(sys.argv) > 4:
    keys = [frames[min(len(frames) - 1, int(k) // step)] for k in sys.argv[4].split(",")]
    ks = Image.new("RGB", (len(keys) * 330 + 10, 260), (10, 10, 10))
    for k, f in enumerate(keys): ks.paste(f, (10 + k * 330, 10))
    ks.save(f"{out}/{name}_keys.png")
print(f"{name}: {int(length)/1000:.1f} s, {n} frames -> {out}/{name}.gif")
