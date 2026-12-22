# A day in my life — on Stack-chan

![Seven pixel-art scenes](docs/hero.png)

Custom firmware for the **M5Stack Stack-chan** (CoreS3, ESP32-S3) that turns its screen into a little
pixel-art diary: nine animated scenes from my day in Sydney, played in a smart shuffle.
Everything is drawn in code (no image files) and it runs on its own: no Wi-Fi, no Bluetooth, just battery or USB power.

Built together with [Claude Code](https://claude.com/claude-code). The full working log is in [NOTES.md](NOTES.md).

## The scenes

| | |
|---|---|
| **Gym** (15 s) — six slow reps at the gym with a mini gym buddy curling dumbbells alongside, sweat drops and a breath puff at lockout<br>![gym](docs/gym.gif) | **Bus 378** (26 s) — waiting by the kerb, the 378 rolls in, tap on and board<br>![bus](docs/bus378.gif) |
| **Office** (35.5 s) — prompting Claude Code on two monitors while the Claude crab runs around the desk<br>![office](docs/office.gif) | **Lunch** (30 s) — xôi from the café counter, eaten at the steel tables outside<br>![lunch](docs/lunch.gif) |
| **Coffee** (30 s) — coffee run with colleagues: order, tap phones, wait under the tree, the shop fox wakes up<br>![coffee](docs/coffee.gif) | **Light rail** (29.5 s) — skip the bus, walk with a colleague past the harbour in the afternoon light, catch the red tram home<br>![lightrail](docs/lightrail.gif) |
| **Korean BBQ** (29 s) — round table with friends by the night windows, grill the meat, kampai!<br>![kbbq](docs/kbbq.gif) | **Night** (18 s) — asleep in the dim moonlit bedroom, Z z z, the monitors go to sleep, a shooting star<br>![night](docs/night.gif) |
| **Team** (59 s) — our desk row from behind: I scoot over to Geoff on my chair, he asks back, Tom drops by (yayyy), Ben comes for fries and they all head out<br>![team](docs/team.gif) | |

## On the robot

- **Tap** the screen to skip to the next scene.
- **Hold 5 s** to go back to the stock Stack-chan firmware (it boots the other OTA slot).
- **Idle 40 min** (no touch): it falls asleep: the Night scene loops with the screen dimmed until the next tap, which
  wakes it back into the shuffle. Night only plays while idle; the shuffle never picks it.
- **Smart shuffle**: a scene that just played sits out the next few picks, and the rest are weighted by how long
  they've waited, so the order stays unpredictable without repeats.

## How it works

- `gym/scenes.h` — every scene, drawn on a 160×120 grid (scaled ×2 to 320×240) through a small `Gfx` interface.
  The same file is compiled for the robot and for the Mac preview, so the GIFs above are exactly what the robot shows.
- `gym/gym.ino` — the Arduino sketch (M5Unified): runs scenes, touch input, shuffle.
- `gym/host/preview_host.cpp` + `gym/render_preview.py` — render any scene to a GIF on a Mac.
- `tools/` — helpers: `stackchan_ble.py` (move the head / LED / face over Bluetooth while the stock Dance app is open),
  `otaslot.py` (build an `otadata` image that boots a given OTA slot), `boot_log.py`, `ble_scan.py`.

## Build and flash

Needs [arduino-cli](https://arduino.github.io/arduino-cli/) with the ESP32 core, M5Unified, and Python with `esptool`, `pyserial`, `Pillow`.

```sh
python3 -m venv .venv && .venv/bin/pip install esptool pyserial pillow bleak

# Mac preview (scene index 0..8 → docs/<name>.gif)
clang++ -std=c++17 -O2 -Wall -o gym/host/preview_host gym/host/preview_host.cpp
.venv/bin/python gym/render_preview.py 6 docs 100

# Build and flash the app only into ota_0 (stock Stack-chan stays in ota_1)
arduino-cli compile --fqbn esp32:esp32:m5stack_cores3:FlashSize=16M,PSRAM=enabled --output-dir gym/build gym
.venv/bin/esptool --port /dev/cu.usbmodem1101 write-flash 0x20000 gym/build/gym.ino.bin
```

> **Back up first.** Before flashing anything, read the whole flash with `esptool read-flash 0 0x1000000 backup.bin`
> and keep it private: it contains your saved Wi-Fi password. The partition layout here (ota_0 at `0x20000`) is from
> my unit on stock firmware 1.6.2; check yours. Making ota_0 the boot slot uses `tools/otaslot.py` (see NOTES.md).

## Notes

- A security look at the stock firmware (what servers it talks to) is in [NOTES.md](NOTES.md).
- The characters are pixel versions of me, my colleagues and friends; places are loosely based on real spots in Sydney.

## License

MIT
