"""EXP-0096: block entries from an MDRT_STEP_HIST file (kinds 0 and 2:
interpreted because no translated block was found, at top level or inside a
native call). An interpreted PC is an entry unless an interpreted
instruction falls through (or returns from a call) into it; its weight is the instructions counted
in the straight run it starts (as profile_entries weights a trace).
Usage: hist_entries.py ROM HIST PROFILE  -> new entries, "PC WEIGHT", hottest first"""
import sys
from collections import Counter
from pathlib import Path
from tools.m68k.aot_recomp import RomReader, decode_insn

rom = RomReader(Path(sys.argv[1]).read_bytes())
counts = Counter()
for line in open(sys.argv[2]):
    k, pc, n = line.split()
    if k in ("0", "2"):
        counts[int(pc, 16)] += int(n)
known = {int(l.split()[0], 16) for l in open(sys.argv[3]) if l.strip() and not l.startswith("#")}
nxt = {}
for pc in counts:
    insn = decode_insn(rom, pc)
    op = rom.u16(pc)
    # A call returns to the next instruction (a native call does not even
    # end the translated block), so it counts as falling through.
    call = op is not None and ((op & 0xFFC0) == 0x4E80 or (op & 0xFF00) == 0x6100)
    if insn is not None and (insn.fallthrough or call):
        nxt[pc] = pc + insn.length
fed = {t for t in nxt.values() if t in counts}
entries = [pc for pc in counts if pc not in fed]
weights = Counter()
for e in entries:
    pc, seen = e, set()
    while pc in counts and pc not in seen:
        seen.add(pc); weights[e] += counts[pc]
        pc = nxt.get(pc)
        if pc in fed and pc != e and pc not in counts: break
for pc, w in weights.most_common():
    print(f"{pc:06X} {w}{'' if pc not in known else ' known'}")
