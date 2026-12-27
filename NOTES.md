# Stack-chan (M5Stack CoreS3) notes

## Device (checked 20 Dec 2026 via boot log)
- Official M5Stack Stack-chan, SKU m5stack-stack-chan, ESP32-S3 rev v0.2
- Firmware: project "stack-chan" v1.5.1 (xiaozhi-based), ESP-IDF v5.5.4, launcher Mooncake 2.3.3
- 16MB flash (ota_0 / ota_1 / assets 4MB), 8MB PSRAM
- USB port on Mac: /dev/cu.usbmodem1101 (Espressif USB JTAG/serial)
- All hardware OK: ILI9342C screen, FT6336 touch, GC0308 camera, Si12T head touch,
  BMI270 IMU, PCF8563 RTC (AEST-10), SCS servos id1 zero=375 / id2 zero=729, AXP2101 power
- Power save: sleep 300 s, shutdown 600 s (not when charging)

## Apps
AI Agent, Avatar, Dance, ESP-NOW Remote, App Center, EZData, Setup

## Built-in MCP tools (AI can call)
self.robot.get_head_angles / set_head_angles / set_led_color /
create_reminder / get_reminders / stop_reminder

## Tools
- Python venv: `python3 -m venv .venv && .venv/bin/pip install esptool pyserial`
- Boot log (reboots device, reads 15 s serial):
  `.venv/bin/python -I tools/boot_log.py /dev/cu.usbmodem1101 logs/boot.txt`

## Next steps
1. On device: Setup -> Wi-Fi (user types Wi-Fi password themselves)
2. AI Agent -> shows a 6-digit code -> link at https://xiaozhi.me (user signs in)
3. Configure model / voice / personality on xiaozhi.me
4. Ideas: Claude Code hook -> Stack-chan reactions; custom MCP tools

## Session 20 Dec 2026 (2)
- .venv created: esptool 5.7.0, pyserial 3.5
- Opening the serial port reboots the device, even with DTR/RTS held low first.
  Don't open it while doing Wi-Fi setup or xiaozhi.me linking.
- No serial command console: "help" over USB gets no reply. The Mac can't drive
  head/LED over USB; a Claude Code hook needs another route (not chosen yet).
- Hook work paused at user's request; waiting for their next request.
- Plan to move head from Mac: BLE, like the official StackChan phone app
  (github.com/m5stack/StackChan app/lib/util/blue_util.dart). Motion char
  e2e5e5e1-1234-5678-1234-56789abcdef0, JSON
  {"type":"bleMotion","pitchServo":{"angle":..,"speed":500},"yawServo":{...}};
  LED char ...e2e5e5e4; avatar char ...e2e5e5e2. Writes over 20 B are fragmented
  (header AA 55 C3 01, idx, total, len).
- bleak installed; tools/ble_scan.py. Mac BLE works, but Stack-chan was NOT
  advertising (on launcher, or during "Wi-Fi scanning"). Retry after Wi-Fi setup.
- Device ID / MAC: <device MAC, see NOTES.private.md> (setup hotspot "Xiaozhi-XXXX", config http://192.168.4.1)
- Wi-Fi configured via hotspot, but AI Agent shows "Connect to server failed",
  no 6-digit code yet. Next: check internet on that Wi-Fi / try phone hotspot,
  or read serial log (reboots device) to see exact error.
- ROOT CAUSE (log: logs/boot-agent.clean.txt): opening AI Agent -> "[HAL] start xiaozhi"
  -> crash: assert failed: tcpip_send_msg_wait_sem lwip tcpip.c:454 (Invalid mbox)
  -> reboot. Happens every time (5x in 2 min), before any Wi-Fi activity. Firmware bug
  in v1.5.1 or bad saved settings. GitHub m5stack/StackChan has no releases; update via M5Burner.
  Plan: back up 16MB flash with esptool first, then try Setup Wi-Fi reset / firmware update.
- xiaozhi.me: user signed in (Chrome); console has 0 agents, waiting for 6-digit code.

## Backup (20 Dec 2026)
- backup/stackchan-v1.5.1-full-16MB.bin (chmod 600; contains saved Wi-Fi password, never share)
  sha256 80065c18a34e6a7b799e62f52c3760a82959c8a87d4a0b7888a41c2af4c5797c
- Restore: .venv/bin/esptool --port /dev/cu.usbmodem1101 write-flash 0 backup/stackchan-v1.5.1-full-16MB.bin

## Security review of firmware strings (v1.5.1, all in app partition ota_0)
- wss://api.tenclass.net/xiaozhi/v1/ + /xiaozhi/ota/ : xiaozhi AI backend (China). Gets mic audio
  (and camera images if the AI uses the camera).
- http://47.113.125.164:12800 : StackChan app/relay server, Aliyun (Alibaba Cloud) IP,
  plain HTTP (no TLS). /stackChan/device/info, /stackChan/apps (app list + firmware/download URLs).
- https://ezdata2.m5stack.com/api/v2/device/registerMac : EZData app registers device MAC.
- a public ntfy.sh topic (name kept private) : "AlertSignal" module, hardcoded PUBLIC ntfy
  topic (same on every unit). Anyone can publish to it. Nearby strings: "shake head",
  "launching app from url". Topic was empty when polled. Don't publish to it (hits other people's robots).
- Likely crash link: log shows "[AlertSignal] start" immediately before the lwip
  "Invalid mbox" assert, i.e. AlertSignal may make an HTTP call before the network stack is up. (inference)
- Advice: put Stack-chan on a guest/IoT Wi-Fi network, not the main LAN.

## Setup menu (from firmware strings)
Change Wi-Fi | Device: Brightness, Volume, Timezone | AI.Agent: General (idle movement, start on boot),
Power Saving | Hardware Test: Microphone, RGB Strip | Unbind & Reset ("Unbind and factory reset")
| Firmware: V1.5.1 + "Check for Updates" (built-in OTA).
- Dance app logs "Starting BLE server..." -> BLE (for Mac head control) is probably only on inside Dance.
- Fix order: Firmware -> Check for Updates, then Unbind & Reset if still crashing.
- 21 Dec 2026: Setup -> Check for Updates found a newer firmware; OTA installed OK (version TBD). Backup above is of v1.5.1.
- Firmware now V1.6.2 (OTA). AI Agent no longer crashes; shows face and answers speech
  ("could you say it again more clearly") -> connected to an AI backend WITHOUT xiaozhi.me linking
  (console still 0 agents). Backend/account path for 1.6.2 not yet confirmed.
- Robot is bound to the user's own M5Stack account (shown in Setup). AI settings live in the
  M5Stack side (StackChan World app / my.m5stack.com), NOT xiaozhi.me -> 0 agents there is expected.
  xiaozhi.me linking not needed.

## Mac -> Stack-chan control over Bluetooth: WORKING (21 Dec 2026, fw 1.6.2)
- Open the Dance app on the robot (BLE only runs there). It advertises as 'StackChan',
  service e2e5e5e0-1234-5678-1234-56789abcdef0, mfr data = MAC. MTU 512. Battery service 0x180F.
- tools/stackchan_ble.py:
    .venv/bin/python -I tools/stackchan_ble.py head YAW PITCH [SPEED]   # yaw -128..128 (neg=robot's left), pitch 0..90, speed 100..1000
    .venv/bin/python -I tools/stackchan_ble.py led '#RRGGBB'
    .venv/bin/python -I tools/stackchan_ble.py demo                      # left/right/center (confirmed moves)
- Angles are degrees (from firmware MCP tool text). LED confirmed working. Face char e2e5e5e2 not tried yet.
- Next: Claude Code hook (Stop / Notification) calling this script.
- CORRECTION: BLE motion angles are TENTHS of a degree (app clamps yaw -1280..1280, pitch 0..900).
  First demo moved only 2.5 deg. Script now takes degrees and multiplies by 10.
- Face (char e2e5e5e2): {"type":"bleAvatar","leftEye":{x,y,rotation,weight,size},"rightEye":..,"mouth":..}
  weight = openness 0..100 (eyes default 100, mouth 0); eye rotation tenths of deg (app happy: -2150/+2150).
  Presets in script: neutral happy sad sleepy surprised wink; `faces` cycles them. Sent OK; visual result TBD.
- Source of formats: app/lib/view/util/stack_chan_face_view.dart, app/lib/model/dance_list.dart (m5stack/StackChan).

## Gym pixel-art firmware (in progress, 21 Dec 2026)
- Security: Secure Boot DISABLED, Flash Encryption DISABLED (esptool get-security-info).
- Partitions: nvs 0x9000, otadata 0xd000 (0x2000), ota_0 0x20000, ota_1 0x510000 (each 0x4f0000), assets 0xa00000.
- otadata: seq1->ota_0 (old 1.5.1), seq2->ota_1 = Stack-chan 1.6.2 (running). slot = (seq-1)%2, CRC = crc32(seq, 0xFFFFFFFF).
- gym/gym.ino (M5Unified, arduino-cli, esp32 core 4.0.0, FQBN esp32:esp32:m5stack_cores3:FlashSize=16M,PSRAM=enabled).
  Tap = pause, hold 2 s = esp_ota_set_boot_partition(other slot) -> back to Stack-chan.
  Preview on Mac: .venv/bin/python -I gym/preview.py gym/preview (poses.png, gym.gif).
- Flash plan (app ONLY, never merged.bin): fresh NVS backup, then
  esptool write-flash 0x20000 gym/build/gym.ino.bin 0xd000 <otadata from tools/otaslot.py ... 0>
- Back to Stack-chan manually: tools/otaslot.py <current otadata> 1 out.bin, write at 0xd000.
- Note: a future Stack-chan OTA update will probably overwrite ota_0 (the gym slot).
- 21 Dec 2026: GYM FLASHED to ota_0 (0x20000) and otadata switched (seq3 -> ota_0). Boot log confirms
  "Loaded app from partition at offset 0x20000", no crash. Stack-chan 1.6.2 untouched in ota_1.
  Backups: backup/nvs-fw1.6.2-*.bin (settings), backup/otadata-boot-stackchan-ota1.bin, backup/otadata-boot-gym-ota0.bin.
  Back to Stack-chan: hold screen 2 s in gym; or
    .venv/bin/esptool --port /dev/cu.usbmodem1101 write-flash 0xd000 backup/otadata-boot-stackchan-ota1.bin
  Re-flash gym after edits: arduino-cli compile (FQBN above) then write-flash 0x20000 gym/build/gym.ino.bin
  (+ otadata for ota_0 if it's not the boot slot). Final look: glasses, over-ear headphones, black hair,
  black tee w/ tiny logo on his left chest, black shorts, white shoes w/ blue dot, bar in front, 2 sweat drops,
  one breath puff at lockout, white/red SNAP FITNESS sign on wide building, grey floor, "REPS n" top-left.
- Screen rotation for gym on Stack-chan: setRotation(0) -> 320x240 (M5 board id 27). setRotation(1) showed it turned 90 deg. (GYM_ROTATION define in gym.ino)

## 2026-12-21 — Multi-scene firmware ("day in the life") flashed to ota_0
- `gym/gym.ino` now includes `gym/scenes.h` (shared with the Mac preview). Scenes: `gym` (8 reps, 16 s) and `bus378` (15.2 s). They play in order and loop.
- Controls: **tap = skip to the next scene**, **hold 2 s = back to Stack-chan** (sets boot partition to ota_1 and reboots).
- Build: `arduino-cli compile --fqbn esp32:esp32:m5stack_cores3:FlashSize=16M,PSRAM=enabled --output-dir gym/build gym`
- Flash the app only: `.venv/bin/esptool --port /dev/cu.usbmodem1101 write-flash 0x20000 gym/build/gym.ino.bin` (hash verified; ~543 KB).
- Boot log (logs/boot-gym.txt): `Loaded app from partition at offset 0x20000`, `GYM scenes=2 rot=0 w=320 h=240`, `GYM scene -> bus378`, `GYM scene -> gym`. No crashes.
- Preview on the Mac: `clang++ -std=c++17 -O2 -Wall -o gym/host/preview_host gym/host/preview_host.cpp` then `.venv/bin/python -I gym/render_preview.py <scene index> gym/preview 100`.
- Gotchas:
  - Arduino defines a macro `F(x)`, so don't name helpers `F` in scenes.h (renamed to `FX`).
  - Sometimes esptool can't connect ("No serial data received") even though the USB port shows up. Unplugging and replugging the robot's USB cable fixes it.
- Bus scene: Sydney blue bus with a "Bus:378" destination sign. The stop is on the right: a blue sign with a white ring and "B", and the shelter in the far right corner. He waits mid-screen by the kerb. Boarding: back view, he turns his head left to tap the Opal reader (white, orange band, green screen), then turns right and walks in.
- Next: the office scene (side view, 2 monitors + MacBook, Claude crab running around while he scrolls his phone).
- 2026-12-21: every scene now draws the same bottom floor strip (`sharedFloor()`, screen rows 200–239: light grey tiles in the footpath colour) so the ground doesn't jump between scenes. **New scenes must call `sharedFloor()` and stand characters at about screen y 200.** Reflashed: hash verified, boot log OK.
- 2026-12-21: every scene is exactly `SCENE_MS` = 15 s. Gym is now 6 slow reps (400 ms frames) plus a 0.6 s hold. Floors all start at screen row 200, but each scene keeps its own floor colour: the gym has its original dark floor, the bus a darker footpath (C_PATH 138 grey). Reflashed: hash verified, boot log shows gym ⇄ bus378 switching.
- 2026-12-21: **office scene added** (`sceneOffice`, 20 s; it's longer than the others on purpose). Now 3 scenes play in order: gym → bus378 → office → repeat. Tap skips, hold 2 s goes back to Stack-chan.
  - Office: side view of him at a yellow desk (black legs), a glass monitor stand with two monitors on one arm (left: music list, paused; right: Claude Code chat), the MacBook in side view, a tall cabinet with his backpack on the floor, one big window, and a pink LED "Amplify" sign (hand-drawn pixel letters in a dotted frame: pink and violet light chases, a sweeping shine, letters power on one by one at the start).
  - Story: 3 rounds of him typing a prompt (long / two lines / short) and hitting Enter, then Claude replying for 4 s while the crab runs on the glass stand and he scrolls his phone. In each pause the crab looks up-right at the chat screen.
  - Claude crab sprite matches the reference cell for cell (12x8 body, 2x2 arms, 1x2 eyes, 4 legs).
  - Bug caught in the Mac preview: the chat line buffer was too small (25 lines > 24) and aborted. Raised to 40, and all three scenes were checked frame by frame with AddressSanitizer (`clang++ -fsanitize=address`).
  - Flashed: hash verified; boot log shows `GYM scenes=3`, then bus378 → office → gym with no errors.
- 2026-12-21: the "Amplify" sign is now steady pink neon tube letters straight on the wall (no panel, no frame, no shine). A darker purple light pulse (C_LILAC 176,130,245) runs through the letters A → y, then rests briefly and repeats. Flashed: hash verified; boot log shows all 3 scenes cycling with no errors.
- 2026-12-21: his phone is now a Pixel 11 Pro XL in "Canyon" (peach C_CANYON 236,154,128 with a copper-gold rim, via `canyonPhone()`) in the bus and office scenes. Claude crab/bullet/welcome box made more orange (C_CLAWD 236,116,52). Flashed.
- 2026-12-21: **lunch scene added** (`sceneLunch`, 20 s): SIG-CAFE (green sign with pixel-letter "SIG-CAFE"), the girl at the counter (pink tee, green apron, tied ponytail with a pink hair tie), a rice steamer, a green A-frame "XOI" board with a xoi picture (veggie, fried onion, braised pork + egg, pork floss), 2 steel tables + 4 chairs outside. He walks in, orders (bubble with a bowl, her ✓), she scoops and brings a light brown bowl, he carries it out, sits and eats. Lunch outfit: light blue shirt with rolled-up sleeves, light khaki trousers, no headphones (`sideHead(..., phones=false)` draws an ear). Now 4 scenes in order: gym → bus378 → office → lunch. Flashed; boot log OK.

## 2026-12-21 — coffee scene + random order
- Lunch: plain outlined ear (pink line removed).
- New 5th scene `coffee` (20 s): Quick Brown Fox (brown café on a street corner, door by the corner, hatch on the left),
  two 1.5x-tall colleagues (grey hair, salmon Claude tee, light-green Pixel; spiky hair + glasses, beige Creatorverse
  shirt, white shorts, black phone). Order ("…"x2 + barista "…"), all tap phones together, wait under the tree, barista
  calls, thought clouds show long black / espresso / mocha, then walk back with cups. Shop fox naps (z), wakes on the
  call, looks at us at the hatch.
- Scenes now play in random order (esp_random, never the same twice in a row); tap still skips.
- ASan clean (coffee 20000/401). Flashed app 0x20000, boot log OK: "GYM scenes=5".

## 2026-12-21 — lightrail + kbbq scenes, smart shuffle
- `lightrail` (19.5 s): 378 stop, colleague (green tee, bag, 1.2x) walks past, I follow; Darling Harbour-style
  promenade (no names); red/white tram at CHINATOWN (L2/L3, George St); hop off at MOORE PARK. Boards white/black.
  My outfit there: dark blue tee + black shorts (drawMeSide got optional colour/shorts params).
- `kbbq` (20 s): Korean BBQ, me + 3 friends (placeholder looks), order, server, grill under the steel hood, kampai.
- Smart shuffle in gym.ino (nextScene): last-played scene sits out NUM_SCENES/2 picks; others weighted by
  (rounds since shown)^2. Simulated: min gap 4, avg ~7, even counts.
- 7 scenes total; ASan clean for lightrail (19500/391) and kbbq.

## 2026-12-21 — Public GitHub repo
- https://github.com/namduong93/stackchan-day-in-my-life (public, MIT). README has a cover grid (docs/hero.png) + all 7 GIFs.
- Not in git (.gitignore): backup/, logs/, NOTES.private.md (MAC, hotspot name, ntfy topic), .venv, build output, .env*.
- Commits use the GitHub noreply email (repo-local git config), not the personal one.
- Head servos: the scenes firmware never drives them. SCS0009 on UART 1 Mbps, TX GPIO6 / RX GPIO7, power via IO expander (register unknown).
  To level the head: hold 2 s -> stock Stack-chan -> Dance app -> `tools/stackchan_ble.py head 0 0`.

## 2026-12-21 — New Mac setup + head level
- Set up on a second Mac: .venv (esptool 5.7.0, pyserial 3.5, pillow 13.0.0, bleak 3.1.0), arduino-cli 1.6.1 (Homebrew),
  esp32 core 4.0.0, M5Unified 0.3.1 / M5GFX 0.3.1. Preview and firmware build OK (gym.ino.bin 569 KB). Not flashed from this Mac yet.
- BLE takes one connection at a time: while another Mac is connected, Stack-chan stops advertising ("StackChan not found").
- Head level: pitch 0 still looks tilted up on this unit; `stackchan_ble.py head 0 10` looks level.
- Battery is readable over BLE (standard service 0x180F, char 0x2A19): 96% on 21 Dec.
- Back to the scenes from stock (USB, no app flash): read otadata (0xd000, 0x2000) into backup/, then
  `tools/otaslot.py backup/<otadata>.bin 0 backup/<new>.bin` and write it at 0xd000. Done 21 Dec: seqs [3,4] -> seq 5 boots ota_0
  (ota_0 = the Arduino scenes app, flashed from the other Mac; the new build here was NOT flashed).
- Idea (not started): use the Si12T head-touch sensor in the scenes firmware (e.g. tap head = skip).
- 2026-12-21: hold-to-Stack-chan raised from 2 s to 5 s (`HOLD_MS` in gym.ino) so it isn't triggered by accident away from USB
  (no way back to the scenes without USB). Built OK; NOT flashed yet.

## 2026-12-21 — night scene, afternoon light rail, KBBQ windows, repo private
- New 8th scene `night` (18 s): bedroom at night, very dim (a `Dim` Gfx wrapper scales every colour and leans it blue;
  moon, stars, lit city windows, monitor glow, chandelier bulbs and the Zzz are drawn undimmed). Side view:
  - Bed at the back, long, wooden headboard against the left wall (white mattress, red sheet, blue pillow, white blanket).
    He lies sideways facing us (front head turned 90° left, top of the head towards the wall, a little off it), eyes
    shut, smiling, no glasses; Z z z, slow breathing. Blanket drawn per column: highest over his shoulder, then sloping
    down to his feet (small hip bump). (A pyjama shoulder poking out was tried and rejected: "ugly".)
  - Desk in front of the bed (`DESK_DY` = 10 rows lower, drawn over the bed but below his face), against the left wall:
    black top, red edge, two monitors in profile on a wall arm, glasses folded on it, backpack under it; office chair
    with wheels facing it.
  - Old-style chandelier with 3 flower (tulip) glass shades, centred in the room: switched off the whole time (user). The bulb glow code stays in tulip() in case.
  - Big wide window centred on the back wall, just below the chandelier. View: the neighbour's red tiled roof (with a
    chimney), on the right, about 3/4 of it visible (right end cut off by the frame), a tree on the right behind it, the rest sky with stars + crescent moon (no city); white side-on wardrobe against the right wall with the yellow cabinet
    (~40 rows tall) built into its lower part (narrower, pushed right against the wall so white shows on its left), also side-on: plain side panel, drawer seams + handles on the front edge.
  - Monitors switch off at 4.5 s, lights dim at 5 s, shooting star at ~11.6 s.
- lightrail: own afternoon sky (C_PMSKY/C_PMSKY2), a little dimmer and warmer than the morning sky.
- kbbq: the back wall is now windows all along (framed top, sill, mullions) with the night city outside; door and menu boards removed.
- gym: added a mini gym buddy (from a photo the user shared): `gymLifter(..., buddy=true)` drawn through `ScaleGfx`
  at 1.5 px per unit (3/8 my size), on my left behind me (away from the rack), doing dumbbell curls in time with my
  press (hip -> chest -> shoulder). His look: short black hair (less than mine, not bald), tiny black in-ear earbuds (no band), thick dark glasses,
  black Gymshark tee (small white mark), black shorts, grey sneakers, same effort faces (user: no grin).
- GitHub repo made private.
- ASan clean (lightrail, kbbq, night). Built OK; NOT flashed yet.

## 2026-12-21 — idle sleep mode, flashed
- gym.ino: no touch for 20 min (`IDLE_MS`) -> the `night` scene loops (restarting at T_LIGHTS + 1 s so the monitors
  stay off), backlight 160 -> 50. Any tap wakes it back to the smart shuffle at full brightness. `nextScene()` never
  picks `night` (found by name in setup). Hold 5 s still switches to stock Stack-chan.
- Flashed app only at 0x20000 (hash verified). Boot log: "GYM scenes=8 sleep=7", no crash.
- Repo made public again (user).

## 2026-12-21
- Idle timeout raised from 20 to 40 min (IDLE_MS in gym.ino).
- New scene `team` (index 8, 41.5 s, user OK'd a longer one): the three of us at one long yellow desk, from behind.
  Me (left, aisle side; dual monitors on an arm: music + Claude Code chat, tiny Stack-chan, white drawer cabinet,
  Claude crab that runs while Claude generates and looks up while I type), Rusty/Creatorverse (middle, one monitor),
  Geoff (right, against the side wall; monitor, open MacBook on a raised stand, robot pot with ivy). Far wall pushed back:
  two rows of other desks, aisle running back into an open area, two light-yellow meeting rooms (right one smaller,
  white strip between). Story: my red "!?" -> scoot over on the chair -> chat -> back; Geoff's red "?" (Rusty and I
  glance) -> I walk over -> chat -> back; Tom (slicked grey hair, white-rim glasses, patterned cream shirt, jeans) walks
  in, both arms up "yayyy", Rusty and I watch; Ben (wavy hair, moustache, plain shirt, shorts, lanyard + card) stops
  with a fries bubble, Geoff and Rusty answer, the three walk out in a line. Lane walkers drawn 7/6 size.
- Sleep backlight 50 -> 140: night scene + low backlight looked black on the real screen.
- Flashed app only at 0x20000 (hash verified). Boot log: "GYM scenes=9 sleep=7", no crash.
- 2026-12-22: Office too bright: backlight awake 160 -> 80 -> 150 (user pick), asleep 140 -> 115 (tried 100 and 60; 60 too dark).
  Double-tap = sleep now (a tap that wakes him never counts toward a double-tap).
  Tried a USB-serial "s" = sleep command from the Mac: the robot boots and prints fine but never received the bytes
  (HWCDC Serial.read stayed empty, also with Serial.begin and DTR set; robot is on a Wavlink dock). Removed for now.
- 2026-12-22: Hold = fast-forward 4x (after 0.6 s, until release; 5 s still boots stock). Scene clock is now sceneT, advanced per frame.
- 2026-12-22: Scenes longer (user: "so it doesn't keep blinking"), gym unchanged. New `Slow` windows in scenes.h:
  the story clock runs k10/10 slower in calm parts, little repeating motions (typing, legs, blinks, phone feed,
  steam, crab legs) use the real clock `RT`. Lengths: bus 26.2, office 35.6, lunch 29.8, coffee 29.8,
  light rail 29.5 (lake walk 3.6 -> 19 s window), kbbq 29.3, team 59 s. Exact-loop search found few seamless
  loops (scenes keep progressing), hence the slow-clock approach.
- 2026-12-22: Phone remote. User asked for an Android app (next/back/fast/pick scene, mirror the screen, battery).
  Chose BLE over Wi-Fi/USB with the user; security rule updated: no Wi-Fi, BLE only for our own remote.
  Firmware: ESP32 Arduino core 4.0 `BLE.h` API, name "Stack-chan Day", random 6-digit passkey shown on screen per
  pairing (DisplayOnly, bond + MITM + Secure Connections, force auth), CMD/STATE need authenticated permissions and
  onWrite also checks conn.isAuthenticated(). App: android/ (Java BLE + WebView page, no INTERNET permission, page
  can't navigate away). Mirror = phone plays the same frames (exported from scenes.h, 10 fps WebP) synced to the
  scene time Stack-chan notifies every 300 ms. Hold-to-Stack-chan 5 s -> 10 s. App size grows by ~1/3 (BLE stack).

## 2026-12-22: face-only reactions, head only from the Head tab, camera
- Reactions redone as face-only, black and white (like the ivy pod): eyes, mouth, glasses or headphones on some.
  12 s calm loops that stay on until a tap, Next/Back, a scene pick or sleep. Head pats still show a happy one.
- Reactions and pats no longer move the head or change the LEDs; no head move at boot. The head moves only from the
  phone's Head tab ('h' look, 'g' gesture).
- Camera (gym/cam.h, GC0308): off until the phone asks ('c' 1/0), red dot on screen while on, JPEG chunks over the
  CAM notify characteristic. Off on disconnect. It shares the internal I2C bus (In_I2C released around init).
- App: Reactions / Head / Camera / More tabs (message, LED colour, brightness, pat count). make_frames.py skips unchanged scenes.

## 2026-12-26 — idle shows coding by day, sleeping at night
- Idle (40 min no touch, double-tap, or phone 's'): 8:00-22:59 Sydney time -> `office` scene loops (him coding),
  normal backlight; 23:00-7:59 -> `night` loops, dimmed. While idle it rechecks every 30 s, so at 23:00 the lights go
  off and at 8:00 he starts coding. Picking "night" on the phone forces night until woken.
- Clock: PCF8563 holds UTC (stock firmware syncs it over NTP; boot log "rtc synced to system (UTC)"). `clockBegin()`
  copies it to the system clock and sets TZ "AEST-10AEDT,M10.1.0,M4.1.0/3" (Sydney with DST). If the RTC year is
  not sane, idle always uses night. Boot log prints "GYM clock ok=1 local ...".
- RTC drift is a few s/day; it's only re-synced when the stock firmware runs with Wi-Fi.
- Removed UTF-8 BOMs from gym/src/ftservo files: arduino-cli 1.3.1 on the Mac failed with "'\ufeff' does not name a type".
- 2026-12-27: User hears a high "re re re" buzz when plugging in the charger. Likely the AW88298 speaker amp left on
  (stock firmware turns it on; ours never touched the speaker). setup() now powers it down (reg 0x04 = 0x4001) and holds
  it in reset (AW9523 0x58 reg 0x02 bit 2 off). Not yet confirmed on the robot. If it still buzzes: servo hum or
  charger/dock noise.
- 2026-12-27: User: the buzz is an electronic "reeee" from the robot, also right after it powers on from USB (not the
  speaker). Suspect: hw::begin() switched servo power (PY32 pin 0, VM EN) on at boot and never off. Now servo power is
  off at boot, switched on (250 ms settle) on the first head move, and off again with the torque release 1.5 s after
  the head stops (hw::servoPower). Not yet confirmed on the robot.
