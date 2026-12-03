# EXP-0099 — Renderer phase 2: the renderer module, column scroll, native by default

2026-12-02, phase 2 of the SoR2 Saturn-native renderer
(`docs/superpowers/specs/2026-12-02-sor2-saturn-renderer-design.md`, plan
`docs/superpowers/plans/2026-12-02-sor2-renderer-phase-2.md`).

**Result: SoR2's sprites, line scroll and palette are drawn by
`saturn/port/sor2_render.c` from the port's own copies of the tables, and
the sway fight's column scroll is drawn through the VDP2's vertical cell
scroll. Same game run (work RAM `100CB2FD`) and, outside the column-scroll
stretch, the same video output as the emulated path at every frame (VSEQ
`ED5B4A19` both). `air`: 4.3 → 3.2 hitches a minute in play (emulated, same
tree: 6.2); the sway fight 2,912 → 2,836 ticks a frame, 52 → 30 lost
refreshes; its crowded stretch's conversion 343 → 268 ticks a frame.
`RENDER=native` is SoR2's default.**

## Changes

- `saturn/port/sor2_render.[ch]` (was `sor2_tables`): the tables as
  host-order words (a `memcpy` on the SH-2), a claim window that follows
  registers 5, 12 and 13 (a move writes the old table back to the guest
  VRAM with the new `md_vdp_store_vram` and loads the new one), all of
  CRAM with changed bits, the VDP1 sprite command builder and the line
  scroll conversion. 18 host tests (`tests/c/test_sor2_render.c`).
- `src/mdrt/md_vdp.[ch]`: `MD_VDP_TAKE_CRAM` (a work RAM DMA wrapping
  neither its source nor CRAM is offered whole, otherwise word by word;
  data port CRAM words too); `md_vdp_store_vram`. Four tests.
- `saturn/port/saturn_video.c` under `RENDER=native`: the builder, the line
  scroll conversion and the colors from `sor2_render`; column scroll
  (register 11 bit 2) through a vertical cell scroll table, two copies in
  VDP2 bank A0 read at A0 T4/T5, NBG0/NBG1 screen vertical scroll 0 while
  it is on.
- `saturn/port/render_default.sh`, `build.sh`, `Makefile`: `RENDER`
  defaults to `native` for SoR2 and `emulated` for the other games; any
  other value, or `native` for another game, stops the build
  (`tests/unit/test_build_render_switch.py`).
- `tools/mdrt/run_mdrt.c --vdp-final FILE`, `state_at.sh`/`state_at.py`:
  the host's VDP state at a frame, decoded, with a capture's differing rows.

## A regression found by measuring (Confirmed, Saturn emulator)

The first paced runs of Tasks 1–5 gave 4.6 hitches a minute, worse than
EXP-0098's 4.3: the crowded stretch's conversion 343 → 377 ticks, the game
step unchanged. The line profile (`local/exp99/lines-crowd-native.txt`)
showed `memcpy` at 4.1% of the stretch (1.2% before): the line scroll
conversion's 4-byte `memcpy` of a line pair had become a libc call copying
byte by byte, 224 a frame, plus 1.8% in the pair reader itself; and the
claim check was an out-of-line call on every take (0.6%). The new sprite
builder itself cost 4.5% against 6.9% for the old builder and its word
readers. A `__may_alias__` 32-bit load (alignment asserted) and an inline
register check fixed both (commit `7051bcf`).

## Pictures (Confirmed, Saturn emulator)

The video digest equals the emulated path's at every frame, and the scroll
registers at every 1,000-frame mark except the 10 from 96,000 to 105,000
(the sway fight's column-scroll stretch), so EXP-0097's captures stand for
the other 14 checkpoints. Native captures of the three in the stretch:

| Frame | EXP-0097 | Phase 2 |
| ---: | ---: | ---: |
| 96,000 | 4,340 | 666 |
| 97,500 | 8,791 | 2,725 |
| 99,000 | 6,019 | 1,827 |

The ship, the rail and the sprites now match; what remains is in the
background texture at column edges, where plane A also scrolls per line.
Plausible cause (not tested apart): Mednafen's VDP2 applies the cell scroll
per plane cell, so its column edges move with the line scroll, while the
Genesis keeps 16-pixel screen columns; and plane A's high-priority cells,
on NBG2, get no column scroll. Comparison page:
https://claude.ai/artifact/MuSTT9Ss77eH19aD2ygRWr (private).

The other three differences (Confirmed, host state and capture rows,
`state_at.sh`): at 118,784, 127,586 and 135,953 plane A scrolls per line
below line 112 (a wavy floor; horizontal scroll mode 3) and every
differing pixel is in rows 114–223. Plane A's high-priority cells are on
NBG2, which the VDP2 cannot line-scroll; the conversion gives NBG2 line
0's value. That is the plane layout, phase 3 work: plane A on NBG0 alone
with per-character priority 2/3, as plane B on NBG1 since EXP-0083.

### Accepted differences, for Colin's review

1. The sway fight's column-scroll residual above (diff images
   `local/exp99/diff-p2-{96000,97500,99000}.png`, and on the page).
2. Until phase 3: plane A's high-priority cells without line or column
   scroll (118,784, 127,586, 135,953).

## Runs (Confirmed, Saturn emulator)

Mednafen 1.32.1 full cache, `air`, paced, checks from
`local/exp93/prep-runners`:

| Image | Hitches a minute | Mean (step + conv) | Sway fight `0004/0008` | Crowded stretch (conv) |
| --- | ---: | ---: | ---: | ---: |
| EXP-0098 native | 4.3 | 2,470 (2,286 + 184) | 2,912, 52 lost | 3,234 (343) |
| emulated `a5398351…` | 6.2 | 2,512 (2,290 + 222) | 3,085, 153 lost | 3,436 (440) |
| native, Tasks 1–5 `5c6f5d59…` | 4.6 | 2,481 (2,284 + 197) | 2,960, 60 lost | 3,267 (377) |
| native `8b2808d9…` | 3.2 | 2,421 (2,270 + 152) | 2,836, 30 lost | 3,139 (268) |

The last native image is the final code (Tasks 1–6 and the fix; Tasks 7–8
change tools and the build switch only); the emulated image's code is
unchanged since Task 5 (its verify image hash is the same before and after
Task 6).

Crowded stretch profile of the final tree (`sample.sh crowd2 95400 99600`):
video 8.9% (EXP-0098 native 11.4%, EXP-0096 13.3%), bus and VDP 12.0%.
Largest video lines: the sprite builder 4.6%, the line scroll conversion
1.6%, `sync_planes` 1.0%; the take hook (68000 side) 2.1%
(`local/exp99/lines-crowd2.txt`).

## Checks

- Host: `PARITY OK` (exact with `NATIVE PARITY OK`, bulk, transfer, three
  whole-game routes) after Tasks 3 and 4 and the review fix; pytest 332.
- Saturn emulator: `verify.sh` both renders after Tasks 5 and 6, VSEQ
  `ED5B4A19`, work RAM `100CB2FD`; `marks.py`: sprite commands, colors,
  maps and line scroll equal at 174 of 174 marks; scroll registers equal
  except the 10 marks in the column-scroll stretch.
- Final review fix (`55ab5f8`): VRAM stores the hook is not offered (ROM
  and open-bus DMA runs, fills, VRAM copies, display-off bursts) are
  reported as `MD_VDP_TAKE_STORED`, and the renderer refreshes its copies'
  overlap, so a base move never writes a stale table back. After it,
  `verify.sh` on two whole-game routes, both renders: `air` VSEQ
  `ED5B4A19`, work RAM `100CB2FD`; `brawl` (host prep
  `local/exp99/prep-brawl`, 165,960 frames) VSEQ `C45FF074`, work RAM
  `B4642F3A`. Sprite commands, colors, maps and line scroll equal at every
  mark (174 and 165); scroll registers differ only at column-scroll marks
  (`air` 96,000–105,000; `brawl` 42,000 and 43,000, register 11 = $07).
- Game builds (`GAME=sor2 NATIVES=1 TIMING=transfer`) link for both
  renders; the default `TIMING=exact` build overflows the cold code area
  for both (pre-existing, `docs/known_unknowns.md`).

## Reproduction

```sh
e=research/experiments/EXP-0099
$e/verify.sh emulated; $e/verify.sh native
./invenv.sh python research/experiments/EXP-0098/marks.py local/exp99/raw/verify-emulated.*/mcs/*.mca local/exp99/raw/verify-native.*/mcs/*.mca
RENDER=emulated $e/measure.sh emulated; RENDER=native $e/measure.sh native2
S() { ls $1/mcs/*.mca; }
./invenv.sh python research/experiments/EXP-0091/scoreboard.py "emulated=$(S local/exp99/raw/emulated.*)" "native2=$(S local/exp99/raw/native2.*)"
./invenv.sh python research/experiments/EXP-0093/areas.py local/exp93/stages-runners.txt "emulated=$(S local/exp99/raw/emulated.*)" "native2=$(S local/exp99/raw/native2.*)"
RENDER=native $e/sample.sh crowd2 95400 99600 2600
for f in 96000 97500 99000; do research/experiments/EXP-0097/capture.sh $f p2 native; done
$e/state_at.sh 118784 local/exp97/pic/base-118784.ppm
```
