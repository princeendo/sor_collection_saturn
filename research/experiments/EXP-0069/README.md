# EXP-0069 — Four cuts: translator gaps, Low WRAM layout, the `$1FF6` walk, a scroll native

2026-11-28, parent revision `d70d029` (EXP-0068). After the whole-game
profile, every stage of the second game ran at 82–100% speed in Mednafen
with full cache emulation, but no window met the gate's 3,400-tick mean.
The remaining cost is spread over several layers (EXP-0068's sampled
Stage 2 stretch: bus and VDP 19%, dispatch about 15%, translated code
23%, interpreter 13%, conversion 9%). This experiment makes four separate
cuts. Each is checked for correctness on its own and timed on the Stage 1
route and the three whole-game routes.

## Finding the work

- **Untranslated instructions.** A host trace of a heavy Stage 2 stretch
  (`brawl` frames 31,600–34,200), checked against the translated set, gave
  about 23 untranslated instructions a frame. They fall into three groups:
  natives that decline and run their original code (`$003162`, `$00B4CC`,
  `$0052B4`, `$001DAE`, `$00DD8A`, `$008188`: the translator never started
  a block at a native entry); instructions it could not translate (`ORI`/
  `ANDI #,CCR`, `SBCD -(A1),-(A0)` in the score code); and the interrupt
  code's SR writes and `RTE`. In this stretch `exec_one` and its helpers
  cost about 600–1,000 SH-2 cycles an instruction, plus the dispatch around
  each step.
- **The sampler's "interpreter" class is not the interpreter.** It holds
  `m68k_aot_run` (4.0%) and `m68k_bulk_budget` (1.5%), dispatch glue named
  `m68k_*`. The interpreter proper (`exec_*`, `ea_*`, `m68k_step`,
  exceptions) is about 6.8%.
- **Host traces must link the transfer test points.** A trace runner built
  without the test point table leaves the route: transfer timing takes
  interrupts at test points. Built with it, the `air` route ends with its
  real work RAM (`A26E02BF`, 946,300,539 instructions). EXP-0068's profile
  traces had lacked it; `profile.sh` now links the table.
- **The worst window.** A sampled stretch of `air` (frames 140,000–146,000,
  3,863 step ticks a frame) charged about 10% to one translated region and
  its memory helpers. Traced faithfully, those frames run about 1,740 busy
  68000 instructions, 862 of them in the loop at `$003466` (144 iterations)
  and about 210 more in a constant fill after it. That code is `$003162`'s
  line-scroll handler at `$003448` (stage `$04`, sections `$0C`–`$10`;
  the `brawl`/`air`/`grapple` windows the bot labels Stages 3, 4, 6, 7
  and 8 pass through it). It was the heaviest 68000 code in the whole-game
  profile (`$003466`: 28.7 million weighted instructions of 462 million).

## Changes

1. **Translator** (`tools/m68k/aot_recomp.py`, `src/mdrt/m68k_aot.h`):
   `ORI`/`ANDI`/`EORI #imm,CCR` (20 cycles) and `ABCD`/`SBCD` (6 register,
   18 memory; `aot_bcd_add`/`aot_bcd_sub` copy the interpreter's). The flag
   liveness table now says the CCR immediates read and write every flag
   and the BCD pair reads X and Z. Before, it said `ORI #,CCR` wrote only
   NZVC, which would have let dead-flag elimination drop a flag still
   needed once they sat inside blocks. Blocks may now start at native
   entries. Both the interpreter and translated code call a native at the
   call instruction, so its entry is reached only after a decline or by a
   jump, where the code runs as written. In the Stage 2 stretch the
   untranslated instructions fall from 23 to 8.8 a frame; the rest are SR
   writes and `RTE` (test points that fall through, which the block
   structure does not support yet).
2. **Low WRAM layout** (`saturn/port/main.c`, `saturn_video.h`, `build.sh`,
   `Makefile`): `VRAM_HIGH`, the default for the second game, puts the
   guest VRAM in a 16-byte-aligned High WRAM buffer. On the console a Low
   WRAM read miss costs 15.71 cycles a long word against 3.29, and a store
   14.3 against 3.8 (D-059). Every DMA writes the buffer, and the sprite
   table sync and the conversion read it. The video mirror moves to
   `0x00200000`, and cold translated code gets `0x00229000`–`0x00300000`
   (860 KiB, above the sampler's area; 512 KiB before) with 3,000
   instructions hot (4,000 before). `COLD.BIN` is read after the cartridge
   has been staged through `0x00280000`, so the two may share it.
3. **`$1FF6` voice timeline** (`src/mdrt/md_dac.c`, `md_dac.h`; done in a
   separate worktree and merged as `ab2dfdb`): a cartridge sample's write
   schedule is learned once at delay 0 (period = path cost + 13 T-states a
   delay count) with 32 checkpoints. A play then ends in one comparison,
   and a request in mid-sample walks at most one stride from a checkpoint.
   Z80 RAM samples keep the walk. On the `brawl` whole-game route, decode
   steps fall from 10,883,824 to 310,612 (65.6 to 1.9 a frame). `md_dac_t`
   grows from 436 to 9,704 bytes. A randomized comparison against the old
   code (`tests/c/test_md_dac_flag.c`, 8 seeds × 150,000 steps) passes, and
   catches all 16 deliberate one-line bugs tried.
4. **Scroll native** (`src/native/sor2/sor2_003162.c`): the existing native
   also runs the `$003448` handler: background Y = camera Y, D1 = camera X,
   D3 = D1 >> 1 (ASR); from `$FFEBB0` down, 144 line pairs (D1, then the
   word at `$2098` + D5.W plus D3, the low byte of D5 stepping by 2),
   `ADDQ.B #2,$FFFC73`, then 14 × 8 (D1, D3) pairs; registers, flags (X
   from the `ADDQ.B`) and 9,052 cycles as the original. It hands the
   routine back on an odd phase (an address error in the original) or a
   table outside the cartridge.

## Correctness (Confirmed, Host)

- Translator: `NATIVES=1 AOT_MAX_INSNS=9000 tools/mdrt/sor2_parity.sh`
  gives `PARITY OK` in exact, bulk and transfer timing (exact also `NATIVE
  PARITY OK`, 17 excused frames as before), and over each whole-game route
  in transfer timing (`ROUTE_FILE`, `HOLD_LIFE=1`, `PPM_EVERY=600`).
- Scroll native: `tools/mdrt/replay.sh 3162` with `REPLAY_POKE="FC42=0004
  FC44=00xx"` for sections `$0C`, `$0E` and `$10` (256 captures each from
  frames 2,006–3,803 of the `air` route): every capture matches the
  original in registers, SR, work RAM, bus writes and cycles. The first
  version wrote 7 constant pairs a group instead of 8, and the replay
  reported every capture 224 cycles short. All six parity gates pass
  again, and re-prepared whole-game routes give unchanged final work RAM
  and check tables.
- Layout: Saturn images only. Every Mednafen run below ends with the
  host's final work RAM. pytest 296 passed.

## Results (Confirmed, Saturn emulator)

Mednafen 1.32.1, `-ss.dbg_cem full -ss.cart extram4`, `BENCH_FRAMES=1`.

Stage 1 `brawl` route (mean step + conversion ticks a frame):

| Frames | EXP-0068 | + translator | + layout | + `$1FF6` | + native |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1,861–3,300 | 3,158 | 3,068 | 3,035 | 2,930 | 2,941 |
| 3,301–5,220 | 3,387 | 3,297 | 3,259 | 3,175 | 3,178 |
| 5,221–6,600 | 3,376 | 3,289 | 3,272 | 3,115 | 3,119 |
| 6,601–11,940 | 3,153 | 3,067 | 3,051 | 2,946 | 2,956 |
| 11,941–14,160 | 3,310 | 3,211 | 3,189 | 3,054 | 3,061 |
| 14,161–18,540 | 3,122 | 3,012 | 3,002 | 2,914 | 2,919 |
| 18,541–21,180 | 3,292 | 3,093 | 3,073 | 2,950 | 2,954 |

Refreshes lost in slowdown episodes on that route: 2,332 → 2,044 →
2,045 → 1,836 → 1,842. The VRAM move alone, measured first on the old
layout, gave 37–51 ticks a window.

Whole game, speed and mean ticks (EXP-0068 → translator and layout →
`$1FF6` → native):

| Window | `brawl` | `air` | `grapple` |
| --- | ---: | ---: | ---: |
| Boot + Stage 1 | 98.4% (3,155 → 3,039 → 2,937 → 2,947) | 98.6% (3,146 → 3,025 → 2,926 → 2,935) | 98.4% (3,130 → 3,009 → 2,890 → 2,901) |
| Stage 2 | 94.7% (3,746 → 3,504 → 3,383 → 3,395) | 99.5% (3,318 → 3,132 → 3,020 → 3,032) | 95.5% (3,651 → 3,415 → 3,286 → 3,300) |
| Stage 3 | 94.8% (3,780 → 3,552 → 3,442 → 3,286) | 96.1% (3,729 → 3,497 → 3,412 → 3,424) | 95.9% (3,769 → 3,544 → 3,462 → 3,230) |
| Stage 4 | 98.5% (3,409 → 3,182 → 3,055 → 3,070) | 99.4% (3,366 → 3,173 → 3,112 → 3,123) | 99.0% (4,065 → 3,787 → 3,746 → 3,346) |
| Stage 5 | 96.4% (3,596 → 3,351 → 3,243 → 3,254) | 95.3% (3,154 → 2,977 → 2,905 → 2,914) | 99.1% (3,485 → 3,261 → 3,180 → 3,167) |
| Stage 6 | 95.5% (3,655 → 3,442 → 3,317 → 3,328) | 97.5% (3,716 → 3,518 → 3,419 → 3,331) | 98.6% (3,490 → 3,289 → 3,204 → 3,223) |
| Stage 7 | 95.9% (3,631 → 3,436 → 3,317 → 3,332) | 95.9% (4,228 → 3,974 → 3,912 → 3,512) | 99.7% (3,187 → 2,973 → 2,895 → 2,910) |
| Stage 8 + ending | 97.9% (3,448 → 3,203 → 3,089 → 3,101) | 99.3% (3,582 → 3,379 → 3,309 → 3,177) | 100.0% (3,124 → 2,930 → 2,856 → 2,872) |

(The speed column is the final image's.) Refreshes for the routes:
`brawl` 180,368 → 171,701 (165,960 frames), `air` 189,042 → 178,662
(174,180), `grapple` 183,643 → 174,204 (171,180). Refreshes lost in
slowdown: 22,797 / 22,834 / 21,082 → 15,195 / 14,979 / 13,701.

**22 of the 24 whole-game windows now meet the gate's 3,400-tick mean**
(none did after EXP-0068). The two that miss are `air`'s Stage 7 (3,512)
and Stage 3 (3,424). No window runs one refresh a frame yet: the slow
frames are spread out (frames/refreshes 94.7–100%), so the gate's second
condition needs the per-frame peaks cut, not only the means. Windows the
native does not touch moved by up to +14 ticks between the last two
images (code placement).

High WRAM end: whole-game images `0x060E1440`–`0x060E3440`, Stage 1
`0x060D5440`, default benchmark `0x060D2440`, free play `0x060D03F0`
(limit `0x060F8000`).

## Reproduction

```sh
e=local/mdrt/exp69
for t in exact bulk transfer; do NATIVES=1 TIMING=$t AOT_MAX_INSNS=9000 tools/mdrt/sor2_parity.sh "$e/p-$t"; done
NATIVES=1 TIMING=transfer AOT_MAX_INSNS=9000 HOLD_LIFE=1 PPM_EVERY=600 \
    ROUTE_FILE=research/experiments/EXP-0068/route-all-air.txt tools/mdrt/sor2_parity.sh "$e/p-all-air"
ROM=local/inputs/streets-of-rage-2-usa.md CANDIDATES=native REPLAY_FIRST_FRAME=2000 REPLAY_EVERY=7 \
    REPLAY_RANDOM=1 REPLAY_MAX=256 REPLAY_POKE="FC42=0004 FC44=000E" REPLAY_RUN_OPTS=--hold-life \
    ROUTE="$(head -c 6000 research/experiments/EXP-0068/route-all-air.txt | sed 's/ [^ ]*$//')" \
    tools/mdrt/replay.sh 3162 "$e/replay"
# images and runs as EXP-0067's Reproduction; defaults now give VRAM_HIGH=1 and 3,000 hot
```

## Remaining uncertainty

- The host trace that counted untranslated instructions in the Stage 2
  stretch was made before the test point fix, so its counts (23 → 8.8 a
  frame) come from a run near, not on, the route.
- The `$1FF6` cache holds 32 samples; the routes play 27 distinct ones.
- The translator change was timed with the old layout and the layout with
  the translator change, so their separate shares on the whole game are
  not split.
