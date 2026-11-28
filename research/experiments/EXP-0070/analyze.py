"""EXP-0070: compare the second and third games' per-frame work from measure.sh.

Reads OUT/<run>.csv (--frame-stats) and OUT/<run>.extra (--frame-extra) and
prints Markdown tables: per-frame distributions of busy 68000 work, VDP writes
and DMA bytes in gameplay frames, the heaviest stretches, the VDP register
values used, sound writes, and the Saturn cost model of EXP-0068 applied to
the counts.

    ./invenv.sh python research/experiments/EXP-0070/analyze.py OUT
"""

from __future__ import annotations

import csv
import sys
from collections import Counter
from pathlib import Path

# Both games' frame waits are TST.B abs.w (12 cycles) + BNE.S taken (10).
IDLE_CYCLES_PER_INSN = 11
TICK = 128  # SH-2 cycles per FRT/128 tick
BUDGET = 3507  # ticks a frame
TARGET = 3400  # mean step + conversion goal
# EXP-0068 per-event SH-2 cycles (fitted on the second game's whole-game routes).
C_AOT = 20
C_INTERP = 2000
C_VDP = 380
C_DMA = 18.5
C_NATIVE = 380
C_CALL_INTERP = 900
# Second game's whole-game translation coverage at 9,000 instructions (EXP-0068).
COVERAGE = 0.986


def load(out: Path, name: str, labels: list[str]) -> list[dict]:
    rows = []
    with (out / f"{name}.csv").open() as f:
        for r in csv.DictReader(f):
            rows.append({k: int(v) for k, v in r.items()})
    with (out / f"{name}.extra").open() as f:
        for row, line in zip(rows, f):
            p = line.split()
            assert int(p[0]) == row["frame"]
            row["regs"] = bytes.fromhex(p[1])
            row["ym"], row["psg"], row["zw"] = int(p[2]), int(p[3]), int(p[4])
            for key, value in zip(labels, p[5:]):
                row[key] = int(value, 16)
    for r in rows:
        nested = r["call_interp_insns"] + r["call_aot_insns"]
        r["busy"] = r["insns"] - r["idle_insns"]
        r["outer"] = r["busy"] - nested  # outside natives
        r["busy_cyc"] = r["cycles"] - IDLE_CYCLES_PER_INSN * r["idle_insns"]
    return rows


def pct(values: list[float], q: float) -> float:
    s = sorted(values)
    return s[min(len(s) - 1, int(q * len(s)))]


def model(r: dict, coverage: float = COVERAGE) -> float:
    """EXP-0068's per-frame SH-2 cost of the 68000 and VDP work, in ticks."""
    cyc = (r["outer"] * (coverage * C_AOT + (1 - coverage) * C_INTERP)
           + r["native_calls"] * C_NATIVE + r["call_interp_insns"] * C_CALL_INTERP
           + r["vdp_data"] * C_VDP + r["dma_bytes"] * C_DMA)
    return cyc / TICK


def segments(rows: list[dict], key: str, gap: int = 30) -> list[tuple[int, int]]:
    """Runs of gameplay frames (rows[i][key] != 0), joined across short gaps."""
    segs: list[list[int]] = []
    for r in rows:
        if r[key]:
            if segs and r["frame"] - segs[-1][1] <= gap:
                segs[-1][1] = r["frame"]
            else:
                segs.append([r["frame"], r["frame"]])
    return [(a, b) for a, b in segs if b - a >= 120]


def dist_row(label: str, rows: list[dict]) -> str:
    def stat(key: str, scale: float = 1.0) -> str:
        v = [r[key] / scale for r in rows]
        return f"{sum(v) / len(v):,.0f} / {pct(v, 0.95):,.0f} / {max(v):,.0f}"

    return (f"| {label} | {len(rows):,} | {stat('busy')} | {stat('busy_cyc')} | {stat('vdp_data')} | "
            f"{stat('vdp_ctrl')} | {stat('dma_bytes')} |")


def model_row(label: str, rows: list[dict], coverages: list[float]) -> str:
    cells = []
    for c in coverages:
        m = [model(r, c) for r in rows]
        over = sum(1 for x in m if x > BUDGET) / len(m)
        cells.append(f"{sum(m) / len(m):,.0f} / {pct(m, 0.95):,.0f} / {max(m):,.0f} ({100 * over:.1f}%)")
    vd = sum(r["vdp_data"] * C_VDP + r["dma_bytes"] * C_DMA for r in rows) / len(rows) / TICK
    return f"| {label} | {vd:,.0f} | " + " | ".join(cells) + " |"


def heaviest(rows: list[dict], width: int = 60, top: int = 4) -> list[tuple[float, int, int]]:
    """Non-overlapping windows of `width` consecutive frames with the most busy work."""
    by_frame = {r["frame"]: r for r in rows}
    frames = sorted(by_frame)
    sums = []
    for i in range(0, len(frames) - width):
        if frames[i + width - 1] - frames[i] != width - 1:
            continue
        sums.append((sum(by_frame[f]["busy"] for f in frames[i:i + width]) / width, frames[i]))
    sums.sort(reverse=True)
    picked: list[tuple[float, int, int]] = []
    for mean, start in sums:
        if all(abs(start - s) >= width * 10 for _, s, _ in picked):
            window = [by_frame[f] for f in range(start, start + width)]
            picked.append((mean, start, max(r["busy"] for r in window)))
        if len(picked) == top:
            break
    return picked


def regs_census(rows: list[dict]) -> str:
    out = []
    for reg, what in [(0, "mode 1"), (1, "mode 2"), (11, "mode 3 (scroll)"), (12, "mode 4 (H40, S/H, interlace)"),
                      (16, "plane size"), (17, "window H"), (18, "window V")]:
        c = Counter(r["regs"][reg] for r in rows)
        out.append(f"| {reg} {what} | " + ", ".join(f"${v:02X} {100 * n / len(rows):.1f}%"
                                                   for v, n in c.most_common(4)) + " |")
    return "\n".join(out)


def main() -> None:
    out = Path(sys.argv[1])
    lab2 = ["EF00", "EF01", "FC43"]
    lab3 = ["DF6D", "E00D", "FF19", "FA6C"]
    runs = {
        "attract2": load(out, "attract2", lab2),
        "attract3": load(out, "attract3", lab3),
        "play2": load(out, "play2", lab2),
        "play3": load(out, "play3", lab3),
        "route2nat": load(out, "route2nat", lab2),
    }
    for rows in runs.values():
        for r in rows:
            # Instructions a native calls back into are inside step_insns.
            assert r["insns"] == r["aot_insns"] + r["idle_insns"] + r["step_insns"], r["frame"]
    for name in ("attract2", "play2", "route2nat"):
        for r in runs[name]:
            r["game"] = (r["EF00"] << 8 | r["EF01"]) != 0
    for name in ("attract3", "play3"):
        for r in runs[name]:
            r["game"] = r["DF6D"] != 0

    print("## Segments\n")
    for name in ("attract2", "attract3"):
        print(name, [(a, b, b - a + 1) for a, b in segments(runs[name], "game")])
        if name == "attract3":
            for a, b in segments(runs[name], "game"):
                mid = next(r for r in runs[name] if r["frame"] == (a + b) // 2)
                print(f"  {a}-{b}: E00D={mid['E00D']:02X} FF19={mid['FF19']:02X} FA6C={mid['FA6C']:02X}")
    first2 = next(r["frame"] for r in runs["play2"] if r["game"])
    first3 = next(r["frame"] for r in runs["play3"] if r["game"])
    print(f"play2 gameplay from {first2}, play3 from {first3}")

    # Windows compared.
    def game(name: str) -> list[dict]:
        return [r for r in runs[name] if r["game"]]

    def first_n(name: str, n: int) -> list[dict]:
        return game(name)[:n]

    def steady(name: str, skip: int = 300) -> list[dict]:
        """Gameplay frames after each segment's first `skip` frames (stage loading)."""
        segs = segments(runs[name], "game")
        return [r for r in game(name) if any(a + skip <= r["frame"] <= b for a, b in segs)]

    windows: dict[str, list[dict]] = {
        "SoR2 attract, Stage 1 demo, steady": steady("attract2"),
        "SoR3 attract, six demo stages, steady": steady("attract3"),
        "SoR2 attract, all gameplay frames": game("attract2"),
        "SoR3 attract, all gameplay frames": game("attract3"),
        "SoR2 scripted play, first 10,000 gameplay frames": first_n("play2", 10000),
        "SoR3 scripted play, first 10,000 gameplay frames": first_n("play3", 10000),
        "SoR2 scripted play, all gameplay": game("play2"),
        "SoR3 scripted play, all gameplay": game("play3"),
    }
    # Per demo stage of the third game (demos 7-9 repeat 1-3), steady part.
    for i, (a, b) in enumerate(segments(runs["attract3"], "game")[:6]):
        windows[f"SoR3 attract demo {i + 1} (frames {a + 300:,}-{b:,})"] = \
            [r for r in runs["attract3"] if a + 300 <= r["frame"] <= b]
    # Second game's whole game with natives, per stage.
    stage_names = {0: "Stage 1", 2: "Stage 2", 4: "Stage 3", 6: "Stage 4", 8: "Stage 5", 10: "Stage 6",
                   12: "Stage 7", 14: "Stage 8", 16: "ending"}
    route = game("route2nat")
    for st, label in stage_names.items():
        sel = [r for r in route if r["FC43"] == st]
        if sel:
            windows[f"SoR2 whole-game route, natives, {label}"] = sel
    windows["SoR2 whole-game route, natives, all gameplay"] = route

    print("\n## Distributions (mean / 95th percentile / maximum per frame)\n")
    print("| Window | Frames | Busy 68000 insns | Busy 68000 cycles | VDP data writes | VDP control writes | DMA bytes |")
    print("| --- | ---: | ---: | ---: | ---: | ---: | ---: |")
    for label, rows in windows.items():
        print(dist_row(label, rows))

    print("\n## Native work (second game route)\n")
    print("| Window | Native calls | Call-interpreted insns | Outer insns |")
    print("| --- | ---: | ---: | ---: |")
    for label, rows in windows.items():
        if "natives" in label:
            n = len(rows)
            print(f"| {label} | {sum(r['native_calls'] for r in rows) / n:,.0f} | "
                  f"{sum(r['call_interp_insns'] for r in rows) / n:,.0f} | {sum(r['outer'] for r in rows) / n:,.0f} |")

    covs = [1.0, COVERAGE, 0.95]
    print("\n## Modelled Saturn ticks (mean / 95th percentile / maximum; share of frames over 3,507)\n")
    print("| Window | VDP+DMA part (mean) | all translated | 98.6% translated | 95% translated |")
    print("| --- | ---: | ---: | ---: | ---: |")
    for label, rows in windows.items():
        print(model_row(label, rows, covs))

    print("\n## Heaviest 60-frame stretches (busy instructions a frame: mean, frame max)\n")
    for name in ("attract2", "attract3"):
        print(name, "steady", [(f"{s:,}", f"{m:,.0f}", f"{x:,}") for m, s, x in heaviest(steady(name))])
    for name in ("attract2", "attract3", "play2", "play3"):
        print(name, [(f"{s:,}", f"{m:,.0f}", f"{x:,}") for m, s, x in heaviest(game(name))])
    print("route2nat", [(f"{s:,}", f"{m:,.0f}", f"{x:,}") for m, s, x in heaviest(route)])

    print("\n## Saturated gameplay frames (busy cycles > 120,000 of about 127,840)\n")
    for name in ("attract2", "attract3", "play2", "play3", "route2nat"):
        rows = game(name)
        segs = segments(runs[name], "game")
        sat = [r for r in rows if r["busy_cyc"] > 120000]
        early = [r for r in sat if any(a <= r["frame"] < a + 300 for a, _ in segs)]
        runs_: list[list[int]] = []
        for r in sat:
            if runs_ and r["frame"] - runs_[-1][1] <= 2:
                runs_[-1][1] = r["frame"]
            else:
                runs_.append([r["frame"], r["frame"]])
        later = [f"{a}-{b}" for a, b in runs_ if not any(s <= a < s + 300 for s, _ in segs)]
        print(f"{name}: {len(sat):,} of {len(rows):,} ({100 * len(sat) / len(rows):.1f}%), "
              f"{len(early):,} in a segment's first 300 frames; later runs: {', '.join(later[:12])}")

    print("\n## VDP registers in gameplay frames\n")
    for name in ("attract2", "attract3", "play2", "play3"):
        print(f"\n{name}\n\n| Register | Values (share of frames) |\n| --- | --- |")
        print(regs_census(game(name)))

    print("\n## Sound writes by the 68000 (per gameplay frame: YM2612, PSG, Z80 RAM)\n")
    for name in ("attract2", "attract3", "play2", "play3", "route2nat"):
        rows = game(name)
        n = len(rows)
        print(f"{name}: ym {sum(r['ym'] for r in rows) / n:.1f}, psg {sum(r['psg'] for r in rows) / n:.1f}, "
              f"z80 ram {sum(r['zw'] for r in rows) / n:.2f}")


if __name__ == "__main__":
    main()
