"""EXP-0093: frames where $FFFC42 (stage word) or $FFFC44 (section) change, from a
run_mdrt --wram-trace stream (one 64 KiB work RAM image a frame).

    python research/experiments/EXP-0093/stages.py TRACE OUT
"""
import sys

with open(sys.argv[1], "rb") as f, open(sys.argv[2], "w") as out:
    last, n = None, 0
    while True:
        b = f.read(0x10000)
        if len(b) < 0x10000:
            break
        n += 1
        key = (b[0xFC42] << 8 | b[0xFC43], b[0xFC44] << 8 | b[0xFC45])
        if key != last:
            out.write(f"{n} {key[0]:04X} {key[1]:04X}\n")
            last = key
