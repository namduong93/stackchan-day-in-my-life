"""Control Stack-chan's head / LED / face over Bluetooth (same protocol as the official app).

The robot only advertises while the Dance app is open on it.

Usage:
  stackchan_ble.py head YAW PITCH [SPEED]   yaw -128..128 (neg = robot's left), pitch 0..90 (up), speed 100..1000
  stackchan_ble.py led '#RRGGBB'
  stackchan_ble.py face neutral|happy|sad|sleepy|surprised|wink
  stackchan_ble.py faces                     cycle through every face (3 s each)
  stackchan_ble.py demo
"""
import asyncio, json, sys
from bleak import BleakClient, BleakScanner

B = "-1234-5678-1234-56789abcdef0"
SERVICE = "e2e5e5e0" + B
MOTION, AVATAR, RGB = "e2e5e5e1" + B, "e2e5e5e2" + B, "e2e5e5e4" + B


def clamp(v, lo, hi):
    return max(lo, min(hi, int(v)))


def motion(yaw, pitch, speed=300):
    speed = clamp(speed, 100, 1000)
    return {"type": "bleMotion",
            # BLE angles are tenths of a degree (official app clamps to -1280..1280 / 0..900)
            "pitchServo": {"angle": clamp(pitch * 10, 0, 900), "speed": speed},
            "yawServo": {"angle": clamp(yaw * 10, -1280, 1280), "speed": speed}}


def eye(weight=100, rotation=0, x=0, y=0, size=0):
    return {"x": x, "y": y, "rotation": rotation, "weight": clamp(weight, 0, 100), "size": size}


# weight = how open (0..100); eye rotation in tenths of a degree (app uses +-2150 for ^ ^ eyes)
FACES = {
    "neutral":   (eye(100), eye(100), eye(0)),
    "happy":     (eye(65, -2150), eye(65, 2150), eye(100)),
    "sad":       (eye(60, 450), eye(60, -450), eye(0)),
    "sleepy":    (eye(15), eye(15), eye(0)),
    "surprised": (eye(100), eye(100), eye(100)),
    "wink":      (eye(0), eye(100), eye(60)),
}


def face(name):
    l, r, m = FACES[name]
    return {"type": "bleAvatar", "leftEye": l, "rightEye": r, "mouth": m}


def frames(data: bytes, chunk: int):
    """Split like the official app: header AA 55 C3 01 + idx, total, length (big-endian u16)."""
    if len(data) <= chunk:
        return [data]
    body = chunk - 10
    parts = [data[i:i + body] for i in range(0, len(data), body)]
    hdr = lambda i: bytes([0xAA, 0x55, 0xC3, 0x01]) + i.to_bytes(2, "big") + len(parts).to_bytes(2, "big") + len(data).to_bytes(2, "big")
    return [hdr(i) + p for i, p in enumerate(parts)]


async def find():
    dev = await BleakScanner.find_device_by_filter(
        lambda d, adv: SERVICE in (adv.service_uuids or []) or (d.name or "") == "StackChan", timeout=15)
    if not dev:
        sys.exit("StackChan not found - is the Dance app open on the robot?")
    return dev


async def send(client, char, obj):
    data = json.dumps(obj, separators=(",", ":")).encode()
    for f in frames(data, max(20, client.mtu_size - 3)):
        await client.write_gatt_char(char, f, response=True)


async def main(argv):
    cmd = argv[0] if argv else "demo"
    async with BleakClient(await find(), timeout=15) as c:
        if cmd == "head":
            await send(c, MOTION, motion(float(argv[1]), float(argv[2]), float(argv[3]) if len(argv) > 3 else 300))
        elif cmd == "led":
            col = argv[1]
            await send(c, RGB, {"leftRgbColor": col, "leftRgbDuration": 0.0, "rightRgbColor": col, "rightRgbDuration": 0.0})
        elif cmd == "face":
            await send(c, AVATAR, face(argv[1]))
        elif cmd == "faces":
            for name in FACES:
                print(name, flush=True)
                await send(c, AVATAR, face(name))
                await asyncio.sleep(3)
        elif cmd == "demo":
            for yaw, pitch in [(25, 0), (-25, 0), (0, 0)]:
                await send(c, MOTION, motion(yaw, pitch))
                await asyncio.sleep(1.5)
        else:
            sys.exit(__doc__)
        await asyncio.sleep(0.5)


if __name__ == "__main__":
    asyncio.run(main(sys.argv[1:]))
