"""Export every scene as lossless WebP frames for the phone app (same drawing code as the robot).
usage: make_frames.py OUT_DIR [STEP_MS]   -> OUT_DIR/<scene>/<n>.webp, OUT_DIR/index.json + index.js, OUT_DIR/thumbs/<scene>.webp"""
import hashlib, json, os, subprocess, sys, tempfile
from PIL import Image, ImageDraw, ImageFont
here = os.path.dirname(os.path.abspath(__file__))
ph = os.path.join(here, "..", "gym", "host", "preview_host")
out = sys.argv[1]; step = int(sys.argv[2]) if len(sys.argv) > 2 else 100
FONTS = {0: ImageFont.load_default(size=9), 1: ImageFont.load_default(size=7), 2: ImageFont.load_default(size=16), 3: ImageFont.load_default(size=9)}
THUMB_AT = {"shook": 0.3, "huh": 0.3, "sleepy": 0.5, "bored": 0.6, "grrr": 0.3, "yay": 0.25, "oops": 0.5, "loveit": 0.2, "gym": 0.3, "bus378": 0.45, "office": 0.15, "lunch": 0.6, "coffee": 0.4, "lightrail": 0.3, "kbbq": 0.55, "night": 0.4, "team": 0.53}

def frame(tmp, i):   # same text overlay as gym/render_preview.py
    im = Image.frombytes("RGB", (320, 240), open(f"{tmp}/f{i:04d}.rgb", "rb").read())
    texts, occ = [], []
    for line in open(f"{tmp}/f{i:04d}.txt"):
        kind, rest = line.rstrip("\n").split(" ", 1)
        if kind == "T":
            x, y, col, f, s = rest.split(" ", 4); texts.append((int(x), int(y), col, int(f), s))
        else:
            occ.append(tuple(map(int, rest.split())))
    for ti, (x, y, col, f, s) in enumerate(texts):
        layer = Image.new("RGBA", im.size, (0, 0, 0, 0))
        ImageDraw.Draw(layer).text((x, y - 1), s, fill="#" + col, font=FONTS[f])
        for (ox, oy, w, h, k) in occ:
            if k > ti: layer.paste((0, 0, 0, 0), (ox, oy, ox + w, oy + h))
        im.paste(layer, (0, 0), layer)
    return im

def export(i, kind):
    tmp = tempfile.mkdtemp()
    try:
        name, length, n = subprocess.check_output([ph, str(i), str(step), tmp], text=True, stderr=subprocess.DEVNULL).split()
    except subprocess.CalledProcessError:
        os.rmdir(tmp); return None
    n = int(n); d = f"{out}/{name}"
    stamp = f"{d}/.src"; sig = hashlib.md5(b"".join(open(f"{tmp}/f{k:04d}.rgb", "rb").read() for k in range(0, n, max(1, n // 12)))).hexdigest() + str(n)
    if not (os.path.exists(stamp) and open(stamp).read() == sig):     # unchanged scenes are kept as they are
        os.makedirs(d, exist_ok=True)
        for f in os.listdir(d): os.remove(os.path.join(d, f))
        for k in range(n):
            im = frame(tmp, k)
            im.save(f"{d}/{k}.webp", lossless=True, quality=100, method=4)
            if k == int(THUMB_AT.get(name, 0.4) * (n - 1)): im.save(f"{out}/thumbs/{name}.webp", lossless=True)
        open(stamp, "w").write(sig)
        print(f"{kind} {name}: {n} frames", flush=True)
    for f in os.listdir(tmp): os.remove(os.path.join(tmp, f))
    os.rmdir(tmp)
    return {"name": name, "len": int(length), "frames": n}

os.makedirs(f"{out}/thumbs", exist_ok=True)
scenes, reacts = [], []
i = 0
while (e := export(i, "scene")): scenes.append(e); i += 1
i = 100
while (e := export(i, "reaction")): reacts.append(e); i += 1
data = json.dumps({"step": step, "scenes": scenes, "reactions": reacts})
open(f"{out}/index.json", "w").write(data)
open(f"{out}/index.js", "w").write("window.SCENE_INDEX = " + data + ";\n")   # file:// pages can't fetch JSON
