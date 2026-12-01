# EXP-0085 — The emulated CPU's state in the SH-2's on-chip RAM (slower, closed)

2026-11-30, on `878f9b4` (EXP-0084). EXP-0084's survey of untried speed
work put this first: cheap, and never measured.

**Question.** The SH-2's two-way cache mode turns ways 0 and 1 of the cache
into 2 KiB of on-chip RAM at `0xC0000000`. Every store to the emulated
68000's state (`m68k_t`: registers, `SR`, PC, cycle counts) now goes through
High WRAM's write-through at about 3.75 cycles (D-059). Kept in on-chip
RAM, those stores take no bus cycles. Does that save more than halving the
cache costs?

**Result: no. The state in on-chip RAM saves 167.5 step ticks a frame, but
the half-size cache costs 398.8, so the port runs 231.3 ticks a frame
(9.8%) slower on the Stage 1 route in Mednafen. Closed.** The two figures
are useful on their own: the 68000 state's stores cost about 170 ticks a
frame (7% of the step), which bounds what keeping 68000 registers in SH-2
registers could save on stores alone; and the port's speed depends heavily
on the 4 KiB cache, so code size and locality matter.

## Change

- `src/mdrt/md_bus.h`: `MD_CPU(sys)` gives the emulated CPU. Without
  `MD_CPU_ADDR` it is `&(sys)->cpu`, as before; with it, `md_system_t` has
  no `cpu` member and `MD_CPU(sys)` is that fixed address (no pointer
  load).
- `src/mdrt/md_bus.c`, `saturn/port/main.c`, `saturn/port/frame_timing.c`:
  every `&sys->cpu` and `sys->cpu.` goes through `MD_CPU`. Translated code,
  natives and the interpreter already took an `m68k_t *`. Host builds and
  tests keep the member (312 tests pass).
- `CPU_ONCHIP=1` (`saturn/port/Makefile`, `build.sh`): `-DPORT_CPU_ONCHIP
  -DMD_CPU_ADDR=0xC0000000UL`; `main` sets two-way mode with interrupts
  masked and purges the cache before anything uses the CPU. `m68k_t` is 416
  bytes (`sizeof`, SH-2 GCC 11.2), checked against 2 KiB at compile time.
  `BENCH_CCR` is refused with it.

**No change by default (Confirmed, build):** the control image built from
this tree and from `878f9b4` are byte-identical (BIN SHA-256
`723488f794bbaa12…`).

## Runs (Confirmed, Saturn emulator)

The EXP-0081 Stage 1 route, paced, slave stopped
(`research/experiments/EXP-0081/build.sh LABEL s1 paced PORT_SSHOFF=1 …`),
Mednafen 1.32.1 full cache with the 4 MiB cartridge, `FAST=1`, the three runs
at once. All three end with the same guest state: `INSNS 118256233 CYC
2711060901`, `WRAM 09530CF6 DONE`, `VDP2 MAPS 31299693`, `TILES BAD 0`,
`CHECKS 2118 ALL OK`.

| Image | BIN | Step a frame | Δ step | Conversion | VBlanks |
| --- | --- | ---: | ---: | ---: | ---: |
| Control | `723488f7…` | 2,369.1 | | 186.3 | 21,447 |
| Two-way cache, RAM unused (`BENCH_CCR=3`) | `02a1563a…` | 2,767.9 | +398.8 (+16.8%) | 188.2 | 21,826 |
| Two-way, CPU state in on-chip RAM (`CPU_ONCHIP=1`) | `1c43f216…` | 2,600.4 | +231.3 (+9.8%) | 207.6 | 21,586 |

Per window (frames 1,860 / 1,440 / 1,920 / 1,380 / 5,340 / 2,220 / 4,380 /
2,640), step ticks a frame:

| Image | | | | | | | | |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Control | 2,195 | 2,363 | 2,530 | 2,472 | 2,359 | 2,444 | 2,323 | 2,358 |
| Two-way | 2,724 | 2,739 | 2,924 | 2,866 | 2,745 | 2,839 | 2,694 | 2,759 |
| On-chip RAM | 2,413 | 2,587 | 2,763 | 2,705 | 2,595 | 2,679 | 2,546 | 2,602 |

On-chip RAM against two-way alone: −148 to −161 ticks a frame in every
window but the first (−311, the boot and title frames). Reports:
`local/exp85/raw/s1-{ctl,tw,ram}.*/report.png`.

## Variants not run

- **The stack in on-chip RAM as well.** The route's stack watermark is
  1,608–1,656 bytes, so the stack and the 416-byte CPU state do not fit
  safely in 2 KiB. And no store traffic that remains could repay the
  231 ticks still lost.
- **Anything with the four-way cache:** there is no on-chip RAM then.

## What this says about other work

- **Keeping 68000 registers in SH-2 registers** (the translator's plan B3)
  would remove most of these stores without giving up cache: up to about
  170 ticks a frame from stores alone on this route, before any saving on
  loads or flag work.
- **Cache capacity is worth about 400 ticks a frame**, so code size and
  locality matter. Smaller translated code, or hot code laid out more
  tightly, could pay; `-Os` across all translated code did not (EXP-0023,
  EXP-0035), and the hot/cold split already helps (EXP-0066).

## Reproduction

```sh
b=research/experiments/EXP-0081/build.sh
$b oc-ctl s1 paced PORT_SSHOFF=1
$b oc-tw  s1 paced PORT_SSHOFF=1 BENCH_CCR=3
$b oc-ram s1 paced PORT_SSHOFF=1 CPU_ONCHIP=1
FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full -autosave 1' \
  tools/saturn/run_bench.sh build/saturn-sor2-bench.XXXXXX local/exp85/raw s1-ctl 480   # each image
```

One build attempt failed with `md_bus.c` cut short at its last function
while the file on disk was whole; the same build run again succeeded. It
was probably a stale read through Docker's file sharing just after an
edit.
