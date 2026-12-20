import asyncio
from bleak import BleakScanner
async def main():
    devs = await BleakScanner.discover(timeout=15, return_adv=True)
    for addr, (d, adv) in devs.items():
        uuids = adv.service_uuids or []
        hit = any("e2e5e5" in u for u in uuids) or (d.name and "stack" in d.name.lower())
        if hit or d.name:
            print(("** " if hit else "   ") + f"{d.name!r:30} {addr} rssi={adv.rssi} {uuids}")
asyncio.run(main())
