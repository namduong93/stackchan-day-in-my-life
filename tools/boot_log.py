import serial, time, sys
p = serial.Serial(sys.argv[1], 115200, timeout=0.2)
p.dtr = False; p.rts = True; time.sleep(0.2); p.rts = False  # hard reset
end = time.time() + 15; buf = b""
while time.time() < end:
    try: buf += p.read(4096)
    except Exception: time.sleep(0.5)
open(sys.argv[2], "wb").write(buf)
