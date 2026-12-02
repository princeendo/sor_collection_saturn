"""EXP-0098: the VDP1 command table and store bookkeeping of two held states.
Usage: cmds_diff.py DIR_A DIR_B  (each with state.mca and image.sym)"""
import struct, sys
from pathlib import Path
sys.path.insert(0, ".")
from tools.saturn.bench_vseq import bus_order
from tools.saturn.frame_records import read_state

NAMES = ("s_cmdts", "s_list_store", "s_v1_store", "s_sprite_cmds", "s_last_cmds", "s_cmdts_rd")

def load(d):
    syms = {}
    for line in (Path(d) / "image.sym").read_text().splitlines():
        parts = line.split()
        if len(parts) == 3:
            name = parts[2].lstrip("_").split(".")[0]
            if name in NAMES and name not in syms:
                syms[name] = int(parts[0], 16)
    mem = bus_order(read_state(Path(d) / "state.mca")["MAIN"]["WorkRAMH"])
    at = lambda a: (a & 0x1FFFFFFF) - 0x06000000
    out = {"syms": syms}
    for n in ("s_list_store", "s_v1_store"):
        out[n] = mem[at(syms[n])] if n in syms else None
    for n in ("s_sprite_cmds", "s_last_cmds"):
        out[n] = struct.unpack_from(">H", mem, at(syms[n]))[0] if n in syms else None
    out["cmds"] = [struct.unpack_from(">16H", mem, at(syms["s_cmdts"]) + 32 * i) for i in range(515)]
    return out

a, b = load(sys.argv[1]), load(sys.argv[2])
for n in ("s_list_store", "s_v1_store", "s_sprite_cmds", "s_last_cmds"):
    print(n, a[n], b[n])
n = min(a["s_last_cmds"] or 0, b["s_last_cmds"] or 0)
shown = 0
for i in range(n):
    if a["cmds"][i] != b["cmds"][i] and shown < 10:
        print(i, " ".join(f"{w:04X}" for w in a["cmds"][i][:8]), "|", " ".join(f"{w:04X}" for w in b["cmds"][i][:8]))
        shown += 1
print("commands differing:", sum(1 for i in range(n) if a["cmds"][i] != b["cmds"][i]), "of", n)
