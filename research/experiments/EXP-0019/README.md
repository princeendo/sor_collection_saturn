# EXP-0019 — Instruction-level timing parity: interrupts, Z80 bus and YM2612 busy

- **Date** 2026-11-25
- **Task** PORT-001, checkpoint 11
- **Evidence** Confirmed, Host and Source emulator (per-instruction and
  per-frame comparison); Confirmed, Saturn emulator (boot only)
- **Host** Apple M4 Pro, macOS 26.7.3 (25G342), Apple clang 21.0.0, Python 3.13.13
- **Reference** Genesis Plus GX v1.7.4 at
  `2499cd3e3d1d8b7d0130d8b2825adb4cc608b2c0`; trace build made from a scratch
  export with [`instrument_gpgx.py`](instrument_gpgx.py)
- **Input** World cartridge, SHA-256
  `dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0`, unchanged

## Question and prediction

[EXP-0018](../EXP-0018/README.md) matched work RAM through frame 56 and left
a one-frame lag from frame 82. Its leading hypothesis was the VDP write
FIFO. Predict that modelling the FIFO removes the lag.

## Method

Per-frame RAM comparison could not show which instruction first differed.
Both runtimes now write a per-instruction trace of `PC` and the frame master
clock at each instruction start, in the same format:

- mdrt: build with `-DMDRT_TRACE_HOOK`; translated blocks report through
  `AOT_TRACE`, which compiles to nothing in normal builds.
- reference: export the pinned core source to a scratch folder, apply
  [`instrument_gpgx.py`](instrument_gpgx.py), build with
  `make -f Makefile.libretro`, and load it with `DYLD_LIBRARY_PATH`. The
  pinned core binary is not modified.

```sh
S=/path/to/scratch
rom="$PWD/local/inputs/streets-of-rage-world.gen"
git -C local/retroarch/genesis/core-src archive HEAD | tar -x -C "$S/gpgx"
./invenv.sh python research/experiments/EXP-0019/instrument_gpgx.py "$S/gpgx"
(cd "$S/gpgx" && make -f Makefile.libretro -j8)
clang -std=c11 -Wall -Wextra -Werror -O2 -DMDRT_TRACE_HOOK -Isrc/mdrt \
  tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_vdp.c src/mdrt/md_bus.c \
  src/mdrt/md_render.c -o "$S/run_trace"
MDRT_TRACE_FILE="$S/m.trace" MDRT_TRACE_FIRST=1 MDRT_TRACE_LAST=1215 \
  "$S/run_trace" ntsc-u "$rom" "$S/mt" 360:- 12:S 90:- 12:S 90:- 12:S 90:- \
  12:S 420:- 60:R 60:- 12:S
MDRT_TRACE_FILE="$S/g.trace" MDRT_TRACE_FIRST=1 MDRT_TRACE_LAST=1215 \
  DYLD_LIBRARY_PATH="$S/gpgx" ./local/genesis/step_core ntsc-u "$rom" "$S/gt" \
  360:- 12:S 90:- 12:S 90:- 12:S 90:- 12:S 420:- 60:R 60:- 12:S
cmp "$S/m.trace" "$S/g.trace"
```

The per-frame RAM comparison uses the EXP-0018 commands and reference trace.

## Results

**The FIFO hypothesis was disproven for this route.** With a FIFO model in
place, every counter and the RAM trace were unchanged: the display is off
during the decompression where the lag began, and the FIFO only applies to
active display. The model stays because it mirrors the reference.

Instruction traces then found four causes in turn. Each fix was kept only
when it moved the first difference later.

| Step | Cause found in the instruction trace | First RAM difference |
| --- | --- | ---: |
| 0 | EXP-0018 runtime | 57 |
| 1 | `MOVE.B (A5)+,(A0)+` to Z80 RAM at `0x00025A` took 13 cycles, not 12: each 68000 access to the Z80 area waits 1 cycle while the 68000 holds the Z80 bus | 73 |
| 2 | At `0x008EAC` the game sets VDP register 1 to enable a pending VInt. The interrupt is taken after the next instruction (`MOVE #$2500,SR`) and its acknowledge took 55 cycles, not 44 | 73, lag removed |
| 3 | `0x0732C4` polls the YM2612 busy flag at `$A04000`; it stays set for 32 FM clocks (32 × 42 master clocks) after a data write | 1224 |

Step 2 adopted the reference's interrupt model. The 68000 samples
interrupts when a run slice starts (each line segment), right after an
instruction writes SR, and one instruction after a VDP register write
unmasks a pending interrupt (at once for `MOVE.L`, whose second word is
still to be written). The autovector acknowledge takes 44 cycles plus an
E-clock wait, 50–59 cycles in total, selected by the frame cycle count
modulo 10. mdrt previously sampled interrupts before every instruction and
charged 44 cycles. The CPU keeps that generic behavior unless
`irq_on_run_only` is set, which the Mega Drive bus does.

Two Z80-bus details changed with step 1: word accesses to the Z80 area
make one 8-bit access (reads mirror the byte, writes keep the high byte),
and Z80 RAM mirrors at `$A02000–$A03FFF`.

**Final state.** Work RAM matched the reference on frames 1–1223 and on 1,830
of 1,920 frames overall (trace SHA-256
`6e4dcce3afca5f2b46efc16b3a074b98e8f45040da9c35000d5e836188da88a3`). All
17 EXP-0004 checkpoints matched within the known color-ramp offset (0
pixels differ by more than 18 per channel), including frame 360, which
had never matched before.

The first instruction-level difference is at frame 665, `0x0732B2`: the
game tests bit 7 of Z80 RAM `$A01FFD`, which the reference's Z80 sound
program sets. mdrt does not run the Z80, so its copy of the flag stays
clear and the 68000 skips a wait loop. This is the limit of 68000-only
parity on this route and an input to the audio work.

## AOT parity

Reads that may reach MMIO return their data and the block's updated
time packed in 64 bits (`AOT_RX`), so Z80-area waits advance the block's
cycle count. A 32-bit MMIO write marks itself as `MOVE.L` for the delayed
interrupt rule. A DMA halt that ends between cycles now ends the block
after that instruction, so the refresh deadline moves before the next
check. Without that change the AOT build drifted by one refresh in frame
1363.

With `--max-insns 6000`, the AOT build matched the interpreter on every
frame's registers, cycle count and instruction count, all 1,920 work RAM
frames and all checkpoint PPMs: 22,456,593 instructions and 245,660,658
cycles. All 75 host tests passed.

## Saturn build

The default AOT size is now 2,600 instructions (885 blocks), ending at
`0x060F5C60` and leaving about 41 KB of High WRAM. At 2,800 instructions
the image ended at `0x060FA460`.

| File | SHA-256 |
| --- | --- |
| `saturn-sor1.iso` | `c392047d78efdee580c007a1ffa37b2510b4b80bd8002628d55886f7394f9640` |
| `satiator/saturn-sor1.bin` | `34a6d6f5aed8a3607e93d0f6462c62605d7ef9ef9f887b206dfb66a6eb1da035` |

A muted cold boot in Mednafen 1.32.1 showed the SEGA logo at `t=25–32 s`,
the Opening cityscape from `t=50 s` and the narration by `t=90 s`, with no
fault screen.

## Remaining uncertainty

- The Z80 sound program is not executed; the reference diverges from mdrt at
  frame 665 through the Z80's RAM flag.
- YM2612 timer flags in the status byte are not modelled.
- Status reads are timestamped at instruction start; the reference adds the
  instruction's table cycles. No route difference was traced to this.
- The FIFO model is not exercised to a measurable effect on this route.
- Z80-area accesses while the 68000 does not hold the Z80 bus still reach
  Z80 RAM in mdrt; the reference treats them as unmapped.
