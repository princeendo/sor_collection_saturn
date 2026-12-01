# EXP-0086 — Registers held in SH-2 registers: a `restrict` probe, and the ceiling

2026-11-30, on `f9cd4ba` (EXP-0085). The translator keeps every 68000
register in `m68k_t` (`cpu->d[]`, `cpu->a[]`) and computes flags into
`cpu->sr` at once. Plan B3 (`docs/superpowers/specs/2026-11-28-sor2-speed-and-quality-plan.md`)
proposed holding registers in SH-2 registers instead. Before rewriting the
translator, this experiment asks what that could save and whether the
compiler can get part of it for free.

**Result: the free part gives nothing (`restrict`: +7.9 step ticks a frame,
code 3% larger). The whole idea is capped at roughly 170–230 step ticks a
frame on the Stage 1 route (7–10% of the step), of which registers are only
part. Closed as a probe; the full translator change is not started.**

## Why GCC cannot keep registers today (Confirmed, source)

Translated region code (`tools/m68k/aot_recomp.py`, `_emit_region_fn`)
reads and writes `cpu->d[n]`, `cpu->a[n]` and, for word results,
`AOT_DW(n)`. Work RAM goes through `aot_ww16`/`aot_ww32` and the reads
(`src/mdrt/m68k_aot.h`), which use `__may_alias__` types. So every work RAM
store may, for all GCC knows, change the CPU state: values are stored at
once and loaded again after each work RAM store.

## Probe: `restrict` on the region's CPU pointer

`AOT_RESTRICT=1` (`saturn/port/build.sh`) rewrites each region's signature
to `m68k_t *restrict cpu` after translation. Work RAM stores, through
`aot_wram` (a value loaded from the CPU state, not derived from `cpu`),
then cannot alias the CPU state, and GCC may keep values in registers
across them and drop overwritten stores where no call intervenes. Calls in
a region all receive `cpu` (slow paths, natives), so the pointer escapes
and GCC still treats calls as clobbering it.

Stage 1 route, paced, slave stopped, Mednafen 1.32.1 full cache, 4 MiB
cartridge (`research/experiments/EXP-0081/build.sh … AOT_RESTRICT=1`):

| Image | BIN | Step a frame | VBlanks |
| --- | --- | ---: | ---: |
| Control (EXP-0085's, rebuilt identical) | `723488f7…` | 2,369.1 | 21,447 |
| `AOT_RESTRICT=1` | `7e72c61d…` | 2,377.0 (+7.9) | 21,455 |

Every window is 3–17 ticks slower; same guest state (`INSNS 118256233`,
`WRAM 09530CF6 DONE`, `CHECKS 2118 ALL OK`). In the disassembly the code
from the first region function to the end of the text grew from 393,988 to
406,088 instruction lines (+3.1%), with more displacement stores (21,220 →
22,463), as GCC holds more values live and spills them. With the cache
worth about 400 ticks a frame (D-077), the larger code costs more than the
loads it saves (cache hits) were worth.

## The ceiling (Inferred from EXP-0085)

EXP-0085 made every store to `m68k_t` cost one on-chip RAM cycle instead of
High WRAM's write-through (about 3.75, D-059) and saved 167.5 step ticks a
frame. Removing those stores entirely would save at most about
167.5 × 3.75 / 2.75 ≈ 230 ticks a frame. That covers all of the state:
registers, `SR` (flags, written eagerly by helpers such as `aot_nz_w`),
and the cycle and instruction counts and PC stored at region exits. Holding
registers in SH-2 registers removes only part of the register stores: each
region still loads the registers it uses and stores the ones it changes at
every exit and before every call that reads them (natives, slow bus paths),
and that code makes the regions larger. A rough split of the 230 (not
measured): about half registers, about half flags and exit bookkeeping. A
realistic outcome for registers and lazy flags together is therefore a few
percent of the step, for a large change to the translator with new
correctness risk at every region exit.

## Reproduction

```sh
research/experiments/EXP-0081/build.sh rs-s1 s1 paced PORT_SSHOFF=1 AOT_RESTRICT=1
FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full -autosave 1' \
  tools/saturn/run_bench.sh build/saturn-sor2-bench.XXXXXX local/exp86/raw s1-rs 480
```

Report: `local/exp86/raw/s1-rs.ZwsXdi/report.png`.
