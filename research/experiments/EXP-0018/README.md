# EXP-0018 — Per-frame RAM divergence and 68000 timing against Genesis Plus GX

- **Date** 2026-11-25
- **Task** PORT-001, checkpoint 10
- **Evidence** Confirmed, Host and Source emulator (per-frame RAM and register
  comparison); Confirmed, Saturn emulator (boot only)
- **Host** Apple M4 Pro, macOS 26.7.3 (25G342), Apple clang 21.0.0
  (`clang-2100.3.34.2`), Python 3.13.13
- **Reference** Genesis Plus GX v1.7.4 at
  `2499cd3e3d1d8b7d0130d8b2825adb4cc608b2c0`, driven by
  [`step_core`](../../../tools/genesis/step_core.c) as in
  [EXP-0004](../EXP-0004/README.md)
- **Input** `local/inputs/streets-of-rage-world.gen`, SHA-256
  `dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0`,
  unchanged after all runs

## Question and prediction

[EXP-0009](../EXP-0009/README.md) compared mdrt with the reference only at
17 screenshots and saw frame-phase offsets. Where does mdrt first diverge,
frame by frame, and why? Predict that comparing 68000 work RAM after every
frame finds an earlier divergence than screenshots and that its cause is
68000 timing, since both runtimes start from the same reset state.

## Method

Both drivers gained `--wram-trace FILE`, which appends the 64 KiB work RAM
after every frame in big-endian bus order. The reference stores each word
in host order on little-endian hosts, so `step_core` swaps byte pairs.
`run_mdrt --cpu-trace` prints the 68000 registers per frame. Reference
registers came from `--dump-state` savestates, where D0–D7/A0–A7 start at
offset `0x23414` followed by PC and SR (located by searching for D0 =
`0x0007FFFF` during the ROM checksum).
[`tools/mdrt/wram_trace.py`](../../../tools/mdrt/wram_trace.py) reports the
first differing frame, aligns frames with exact matches within a window,
and lists differing address ranges.

```sh
core_dir="$PWD/local/retroarch/genesis/core-src"
rom="$PWD/local/inputs/streets-of-rage-world.gen"
route=(360:- 12:S 90:- 12:S 90:- 12:S 90:- 12:S 420:- 60:R 60:- \
       12:S 420:- 60:R 60:- 90:R 60:-)
clang -std=c11 -Wall -Wextra -Werror -O2 \
  -I "$core_dir/libretro/libretro-common/include" tools/genesis/step_core.c \
  "$core_dir/genesis_plus_gx_libretro.dylib" -o local/genesis/step_core
clang -std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt tools/mdrt/run_mdrt.c \
  src/mdrt/m68k.c src/mdrt/md_vdp.c src/mdrt/md_bus.c src/mdrt/md_render.c \
  -o local/mdrt/run_mdrt
out=research/experiments/EXP-0018/raw/usa && mkdir -p "$out"
DYLD_LIBRARY_PATH="$core_dir" ./local/genesis/step_core \
  --wram-trace "$out/gpgx.bin" ntsc-u "$rom" "$out/gpgx" "${route[@]}"
./local/mdrt/run_mdrt --wram-trace "$out/mdrt.bin" ntsc-u "$rom" "$out/mdrt" "${route[@]}"
./invenv.sh python -m tools.mdrt.wram_trace compare "$out/mdrt.bin" "$out/gpgx.bin"
```

The reference still reproduced all 17 [EXP-0004](../EXP-0004/README.md)
checkpoint hashes with the trace option enabled. Its 1,920-frame trace has
SHA-256 `1dbb85d2118c393f87abb3bbd60afa9ca5ee438ccb26cf1d52ee5f21c43056a3`.

## Results

The first comparison (EXP-0011 runtime) diverged at **frame 45**: mdrt had
already finished the boot ROM checksum loop at `0x00033A`
(`ADD.W (A0)+,D2; CMP.L A0,D0; BCC.S`). Its interpreter charged no
effective-address time, so this loop cost 18 cycles per word instead of 24.
Each step below tested one cause and was kept when it moved the first
divergence later or brought the registers into step.

| Step | Change | First differing frame |
| --- | --- | ---: |
| 0 | EXP-0011 runtime | 45 |
| 1 | M68000 User's Manual Section 8 instruction and EA timing, exact MULU/MULS/DIVU/DIVS times | 53 |
| 2 | Bus refresh, power-on frame position, exact 3,420-clock lines, VInt 788 clocks into line 224, H-Int at line start | 54 (one frame behind) |
| 3 | Only 68000-to-VDP DMA halts the 68000 (fill and copy do not) | 56 |
| 4 | DMA progress per line, DMA-busy status flag for fill and copy | 57 |

Step 1 alone brought the checksum to within a frame. Savestates then showed
that the reference completed about 5,251 checksum iterations per frame where
128,006 cycles predict 5,333, a 1.5% shortfall. The reference delays the
68000 by 2 cycles at the first instruction fetch on or after each 128-cycle
refresh deadline. DIVU/DIVS, register-count shifts and MOVEM.L skip one
refresh when their variable part reaches the deadline. With that model, the
per-frame advance of A0 matched the reference exactly (`0x2906` bytes).

Step 2 also adopted the reference's hardware-derived start point: on cold
boot the 68000 starts at master clock
`((262 - 192 + 159) * 3420 + 1004) / 7 * 7` into the first frame and
the VDP raises no VInt that frame. Lines are 3,420 master clocks (488 4/7
CPU cycles); mdrt previously used 488 and lost 150 cycles per frame.
VBlank status clears at the start of line 261, where the H-Int counter
reloads. Two runtime defects were removed: a status read cleared the
pending VInt, and line 0 discarded pending interrupts.

After step 2 the CPU stalled for a full frame at boot. mdrt charged a
68000 halt for the 64 KiB VRAM fill at `0x00024A`, which runs in parallel
on hardware. After step 3 the game's DMA-busy poll at `0x007FE4`
(`MOVE.W (A6),D7; ANDI.W #2,D7; BNE`) exited at once, so step 4 models DMA
duration at the reference's per-line rates (H40: 18 active / 204 blanking
bytes for 68000 DMA, halved for VRAM words and copy; 198 for CRAM/VSRAM
with the display off). A 68000 DMA halt can end between CPU cycles; the
frame origin absorbs the remainder and the refresh deadline keeps its
master-clock position.

**Final state.** Work RAM matched the reference on frames 1–56 and on 60,
62–72 and 78–79. Registers at each frame end stayed within about one
instruction through frame 66. During Nemesis decompression (`0x0085AE`,
frames 67–77) mdrt consumed source bytes slightly faster, then reached the
VBlank wait at `0x01050C` one frame late; from frame 82 the best alignment is
mdrt = reference + 1 frame. mdrt has no VDP write FIFO, which stalls the
68000 when it writes the data port faster than the active-display access
slots allow. That is the leading hypothesis for the remaining drift.

Pixels differing by more than the known color-ramp offset of 18 per
channel, against the EXP-0004 checkpoints:

| Frame | EXP-0011 runtime | This runtime |
| ---: | ---: | ---: |
| 360 | 22,107 | 16,595 |
| 474 | 0 | 674 |
| 666 | 0 | 55,727 |
| 678 | 0 | 24,198 |
| 1650 | 3,404 | 4,563 |
| 1710 | 1,201 | 952 |
| 1770 | 4,425 | 0 |
| 1860 | 0 | 3,931 |
| others | 0 | 0 |

The one-frame lag moves the title-menu Start presses at frames 667–678
to different game frames, so screenshot agreement is not yet a useful
measure. Work RAM alignment is.

## AOT translation and parity

The translator emits the same timing: EA tables, the refresh check before
each instruction (with a block-local deadline), refresh skips for MOVEM.L
and register shifts, and dynamic cycles for MULU/MULS, `Scc Dn`, BCHG/BSET/
BCLR on data registers and not-taken `Bcc.W`. Memory helpers take the
block's elapsed cycles so MMIO reads and writes see the instruction start,
as in the interpreter; a write that starts a 68000 DMA returns the halted
time. Stack accesses through A7 are not treated as MMIO. `m68k_run` and the
AOT dispatcher now run to an absolute cycle target so a DMA halt ends the
run on time.

With `--max-insns 6000` (1,671 blocks), the AOT host build matched the
interpreter on all 1,920 frames: identical work RAM traces (SHA-256
`540c723a2a4b3d09950944e0989a74fa9eee8bd1a89cec99eab8447d4814a435`),
identical checkpoint PPMs and identical telemetry (22,470,757
instructions, 245,660,619 cycles, 0 faults). All 75 host tests passed.

## Saturn build

The timing hooks enlarged the generated code. At 4,000 instructions the
image ended at `0x06110C60`, past High WRAM at `0x06100000`. The linker
did not report it. [`build.sh`](../../../saturn/port/build.sh) now fails
on overflow and translates 2,800 instructions by default (965 blocks),
ending at `0x060F6C60`. The generated file disables GCC block reordering,
which duplicated each block's exit path (SH-2 object 370 KB → 338 KB at
4,000 instructions).

| File | SHA-256 |
| --- | --- |
| `saturn-sor1.iso` | `a15c2ced5451264f697af0ef7154f9a23f79312f493bedf82c3659beaebeec94` |
| `satiator/saturn-sor1.bin` | `6d3ee68e12a46ab8ee8dfed6f45cd95f6367567b351630c7b0b319afbc3cdf39` |

A muted cold boot of the Satiator `BIN/CUE` in Mednafen 1.32.1 (quiet
profile, North American BIOS) showed the SEGA logo at `t=24–31 s`, the
Opening cityscape from `t=48 s` and the scrolling narration by `t=85 s`,
with no fault screen. EXP-0011 reached the cityscape at `t=38.5 s`. The
game now runs fewer 68000 instructions per guest frame, the AOT covers
fewer instructions, and each translated instruction checks refresh.

## Remaining uncertainty

- VDP write FIFO timing is unmodelled (hypothesis for the frame-67 drift).
- The reference adds the current instruction's execution time to VDP status
  reads; mdrt timestamps them at instruction start.
- The H counter still uses mdrt's linear approximation.
- Only the USA route was traced. Japan mode was not rerun.
- Moving the cartridge payload out of High WRAM would let the AOT cover more
  code; the current split loses 1,200 translated instructions.
