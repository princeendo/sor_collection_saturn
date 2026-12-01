"""EXP-0089: the DAC timeline's pacing counters (ym_scsp_t, EXP-0065) from a Mednafen state.

    python research/experiments/EXP-0089/sound_counts.py STATE NM

NM is `sh2eb-elf-nm -n` of the image (a BENCH_SAMPLE build's sampler.nm);
`s_ym` (saturn_sound.c) is looked up there. Offsets are from the SH-2
compiler (probe of ym_scsp_t at this commit). Mednafen keeps work RAM as
little-endian 16-bit words; a 32-bit SH-2 value is two of them, high first.
"""
import struct, sys
sys.path.insert(0, ".")
from pathlib import Path
from tools.saturn.frame_records import read_state

OFFSETS = {"seq_waits": 0x26C0, "seq_dropped": 0x26C4, "jumps_fwd": 0x26C8,
           "jumps_back": 0x26CC, "underruns": 0x26D0, "frames": 0x26DC}

def main():
    state, nm = sys.argv[1], sys.argv[2]
    addr = None
    for line in Path(nm).read_text().splitlines():
        f = line.split()
        if len(f) == 3 and f[2].split(".")[0] in ("_s_ym", "s_ym"):
            addr = int(f[0], 16)
    if addr is None:
        raise SystemExit("s_ym not in the nm")
    main_ = read_state(Path(state))["MAIN"]
    a = addr & 0x0FFFFFFF
    if 0x06000000 <= a < 0x06100000:
        ram, base = main_["WorkRAMH"], 0x06000000
    else:
        ram, base = main_["WorkRAML"], 0x00200000
    for name, off in OFFSETS.items():
        at = a - base + off
        hi, lo = struct.unpack_from("<2H", ram, at)
        print(f"{name:12s} {hi << 16 | lo}")

main()
