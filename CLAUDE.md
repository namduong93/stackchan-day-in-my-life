# Stack-chan "day in my life" firmware

Pixel-art scenes on an M5Stack Stack-chan (CoreS3, ESP32-S3, 320x240 screen). Read README.md, then NOTES.md (full history).

## Layout
- `gym/scenes.h`: all scenes. 160x120 grid scaled x2 via `Gfx`/`Grid` (px, box, frame, blob). Floor starts at grid y 100.
  `SCENES[]` table at the end: gym, bus378, office, lunch, coffee, lightrail, kbbq, night (indices 0..7).
- `gym/gym.ino`: runner. Tap = skip, hold 5 s = boot stock Stack-chan (other OTA slot). Smart shuffle in `nextScene()`
  (never picks `night`). Idle 40 min -> `night` loops dimmed until a tap.
- `gym/host/preview_host.cpp` + `gym/render_preview.py`: Mac preview from the same scenes.h.
- `tools/stackchan_ble.py`: head/LED/face over BLE, only while the stock Dance app is open.

## Workflow (always preview before flashing)
1. Edit scenes.h.
2. `clang++ -std=c++17 -O2 -Wall -o gym/host/preview_host gym/host/preview_host.cpp`
3. `.venv/bin/python -I gym/render_preview.py N docs 100 [KEY_MS,...]`, look at the GIF/keys PNG, get the user's OK.
4. ASan check: `clang++ -std=c++17 -O1 -fsanitize=address -o /tmp/ph gym/host/preview_host.cpp && /tmp/ph N 50 /tmp/out`
5. `arduino-cli compile --fqbn esp32:esp32:m5stack_cores3:FlashSize=16M,PSRAM=enabled --output-dir gym/build gym`
6. Flash app ONLY: `.venv/bin/esptool --port /dev/cu.usbmodem* write-flash 0x20000 gym/build/gym.ino.bin`
   (never a merged bin; stock firmware lives in ota_1 at 0x510000). "No serial data received" -> replug USB.
7. Opening the serial port resets the robot.

## Gotchas
- Arduino defines macro `F`: name lambdas `FX`. Avoid range-for over braced lists.
- Text is hand-drawn pixel glyphs so robot and preview match.
- New scenes: stand characters at screen y ~200, keep length 15-20 s, add to SCENES[].
- Head servos (SCS0009, UART 1 Mbps, GPIO6/7, power via unknown IO-expander register) are NOT driven by this firmware.

## Rules from the user
- Security first: the device and its stock firmware come from China; no Wi-Fi/Bluetooth in this firmware.
- The user types Wi-Fi passwords and does account sign-ins themselves.
- Never commit backups, logs, device IDs, or .env (see .gitignore). Flash backups contain the Wi-Fi password.
- Never publish to the vendor's shared ntfy topic.
- Keep NOTES.md updated with dated entries as you go.
- Paused idea: Claude Code hook that makes Stack-chan react (wait for the user to ask).
