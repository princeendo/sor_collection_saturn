"""EXP-0097: summary of run_mdrt --vdp-census files.
Usage: census.py CSV...  (one per route)"""
import csv, sys

for path in sys.argv[1:]:
    rows = list(csv.DictReader(open(path)))
    tot = {k: sum(int(r[k]) for r in rows) for k in ("vram_reads", "vsram_reads", "cram_reads", "hint_on")}
    x0 = [int(r["frame"]) for r in rows if int(r["sat_x0"]) > 0]
    hint = [int(r["frame"]) for r in rows if int(r["hint_on"]) > 0]
    reads = [int(r["frame"]) for r in rows if int(r["vram_reads"]) + int(r["vsram_reads"]) + int(r["cram_reads"]) > 0]
    print(f"{path}: {len(rows)} frames; reads VRAM {tot['vram_reads']} VSRAM {tot['vsram_reads']} "
          f"CRAM {tot['cram_reads']} (frames {len(reads)}, first {reads[:10]}); "
          f"H-int on writes {tot['hint_on']} (frames {len(hint)}, first {hint[:10]}); "
          f"frames with x=0 sprites {len(x0)}, first {x0[:10]}")
