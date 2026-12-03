"""EXP-0098: the video digest every 1,000 frames from BENCH_VERIFY states.
Usage: marks.py STATE_A STATE_B  -> the first marks where they differ."""
import struct, sys
from pathlib import Path
sys.path.insert(0, ".")
from tools.saturn.bench_vseq import bus_order
from tools.saturn.frame_records import read_state

def marks(path):
    mem = bus_order(read_state(Path(path))["MAIN"]["WorkRAMH"])
    at = mem.find(struct.pack(">II", 0x56534551, 0x4D41524B))
    return list(struct.unpack_from(">1000I", mem, at + 8))

A, B = marks(sys.argv[1]), marks(sys.argv[2])
for k, name in enumerate(("sprite commands", "colors", "maps and line scroll", "scroll registers")):
    pa, pb = A[200 + k::4], B[200 + k::4]
    diff = [i for i, (x, y) in enumerate(zip(pa, pb)) if x != y]
    print(f"{name}: {len(diff)} of {sum(1 for x in pa if x)} marks differ, first at frames {[i * 1000 for i in diff[:8]]}")
a, b = A[:200], B[:200]
shown = 0
for i, (x, y) in enumerate(zip(a, b)):
    if x != y and shown < 12:
        print(f"frame {i * 1000}: {x:08X} {y:08X} xor {x ^ y:08X}")
        shown += 1
print("differing marks:", sum(1 for x, y in zip(a, b) if x != y), "of", sum(1 for x in a if x))
