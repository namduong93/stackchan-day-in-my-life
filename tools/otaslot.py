"""Build an otadata image that boots a given OTA slot, from the device's current otadata.
Usage: otaslot.py CURRENT_OTADATA.bin {0|1} OUT.bin
Writes a new entry with seq = max(seq)+k (slot = (seq-1)%2) into the entry holding the lower seq,
so the other entry stays as fallback. Format/CRC as ESP-IDF otatool."""
import struct, binascii, sys
cur, slot, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]
d = bytearray(open(cur, "rb").read()); assert len(d) == 0x2000
def entry(i):
    seq, = struct.unpack("<I", d[i*0x1000:i*0x1000+4]); state, crc = struct.unpack("<II", d[i*0x1000+24:i*0x1000+32])
    ok = seq not in (0, 0xFFFFFFFF) and crc == binascii.crc32(struct.pack("<I", seq), 0xFFFFFFFF) & 0xFFFFFFFF
    return seq if ok else 0
seqs = [entry(0), entry(1)]
new = max(seqs) + 1
while (new - 1) % 2 != slot: new += 1
tgt = 0 if seqs[0] <= seqs[1] else 1
e = struct.pack("<I", new) + b"\xff" * 20 + struct.pack("<II", 2, binascii.crc32(struct.pack("<I", new), 0xFFFFFFFF) & 0xFFFFFFFF)
d[tgt*0x1000:(tgt+1)*0x1000] = e + b"\xff" * (0x1000 - len(e))
open(out, "wb").write(d)
print(f"seqs={seqs} -> entry{tgt} seq={new} boots ota_{slot}")
