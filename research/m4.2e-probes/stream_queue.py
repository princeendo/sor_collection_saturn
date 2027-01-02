"""Who fills the queue of Nemesis streams ($FFF490), and what can change the code table
($FFF800-$FFF9FF) while a stream of it runs. By the call graph (sor3_code.py), for each
cartridge: constant addresses only, and "nobody" is code that the walk from modes, kinds
and sections does not reach (the interrupt's is such).

    UV_NO_SYNC=1 ./invenv.sh python research/m4.2e-probes/stream_queue.py
"""

from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))

from tools.pack import pack_sor3, sor3_code  # noqa: E402

WEST = (0x1452, 0x1464, 0x1540), 0x1710
JAPAN = (0x2424, 0x2436, 0x2512), 0x26E2
LAYOUT = json.loads(pack_sor3.LAYOUT.read_text())

for name, rom in pack_sor3.cartridges(ROOT / "local/inputs").items():
    code = sor3_code.read(rom)
    unpack, fill = JAPAN if name == "jp" else WEST

    def users(pc: int, code: sor3_code.Code = code) -> str:
        groups = {"mode ": code.modes, "kind ": code.kinds}
        out = [f"{w}{k:X}" for w, g in groups.items() for k, x in g.items() if pc in x]
        out += [f"section {k}" for k, x in code.sections.items() if pc in x]
        return ", ".join(out if len(out) < 20 else [f"{len(out)} users"]) or "nobody"

    def names(pc: int, first: int, end: int, code: sor3_code.Code = code) -> bool:
        """An absolute address in the range; a number (a speed, $FFF80000) is none."""
        found = code.insns[pc].addresses
        return any(w == "abs" and first <= a & 0xFFFFFF < end for w, a in found)

    print(f"{name}\n  name the queue, or call the routine that fills it from a list")
    for pc in sorted(code.insns):
        if names(pc, 0xFFF490, 0xFFF4C0) or code.insns[pc].target == fill:
            print(f"    {pc:06X}: {users(pc)}")
    touch = {
        pc
        for pc, x in code.insns.items()
        if names(pc, 0xFFF800, 0xFFFA00) or x.target in unpack
    }
    place = LAYOUT["editions"][name]["places"]["5.0"]
    here = {int(k, 16) for kinds in place["kinds"] for k in kinds.split()}
    every = {k for k, x in code.kinds.items() if x & touch}
    print("  kinds that touch the block or unpack:", *(f"{k:X}" for k in sorted(every)))
    print("  of them in 5.0:", *(f"{k:X}" for k in sorted(every & here)))
    print("  other code that does")
    for pc in sorted(touch - set().union(*code.kinds.values())):
        print(f"    {pc:06X}: {users(pc)}")
