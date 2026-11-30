# EXP-0083 — Stage 8's floor: plane B's priority bit

2026-11-29, measured on `8c8ea70` (EXP-0081 on `main`), rebased onto
`f2d3ec0` (EXP-0082, whose port change is report text under
`SLAVE_SPRITES` only): `fix-air` and `fix-v` rebuilt on the rebased tree are
byte-identical to the images measured. Worktree
`gifted-cartwright-595f4d`, branch `claude/gifted-cartwright-595f4d`.

**Result: the conversion ignored plane B's per-cell priority bit. It put
all of plane B on NBG1 below plane A, so where the game draws its playfield
on high-priority plane B over a low-priority plane A backdrop (all of Stage
8), plane A's backdrop covered it. NBG1 now takes its priority number's
lowest bit from each cell (per-character special priority), giving the
Mega Drive order. Stage 8 draws its floor, walls and props in Emir and
Mednafen, and the high-priority plane B cells of Stages 2–7 (bridge truss,
ship railing, Stage 7's ribbed wall) now also draw in front as on the host.
The conversion is otherwise unchanged (Stage 1 digest with the bit masked
equals `main`'s); timing unchanged.** Evidence tier: Saturn emulator
(Mednafen 1.32.1, Emir 0.4.0) against the host runtime; console Unknown.

## Inputs

| Item | Identity |
| --- | --- |
| ROM | `streets-of-rage-2-usa.md` SHA-256 `4a314edb…` |
| BIOS | `mpr-17933.bin`, Mednafen quiet profile (copied into this worktree's `local/`) |
| SDK | `ijacquez/yaul@sha256:68f7dc6f…9104` |
| Mednafen | 1.32.1, `-ss.cart extram4 -ss.dbg_cem full`, sound off (`FAST=1`) |
| Emir | 0.4.0 `ymir_libretro.dylib` `7ca07722…`, EXP-0081's `step_emir.c` (copied here), `EMIR_CART=dram_32mbit EMIR_EVERY=300` |
| Air route | `local/mdrt/exp71/prep-air` (`route.inc` `4accccdc…`), 174,180 frames, Stage 8 from guest frame 151,441 |
| Stage 1 route | `local/exp66/prep-brawl` (`route.inc` `0be35500…`), 21,180 frames |
| Host runtime | `tools/mdrt/run_mdrt.c` and `src/mdrt` at `8c8ea70`, interpreter with `src/native/sor2` and test points, `--hold-life --natives sor2 --timing transfer`; scratch copy only adds a register/VRAM dump next to each picture and a best-match search (not committed) |

Images (`build.sh LABEL ROUTE KIND`, all `GAME=sor2 PORT_BENCH=1
BENCH_CHECK=1 BENCH_FRAMES=1 TIMING=transfer NATIVES=1`, serial path):

| Label | Code | Kind | BIN SHA-256 |
| --- | --- | --- | --- |
| `base-air` | `main` (`8c8ea70`) | air, paced | `e345cd7b…a911` |
| `fix-air` | fix | air, paced | `e0381384…2252` |
| `base-s1` | `main` | Stage 1, paced | `603aab4c…73f6` |
| `fix-s1` | fix | Stage 1, paced | `36f1c00a…e9c6` |
| `fix-v` | fix | Stage 1, `BENCH_VERIFY=1` | `4634d844…44d9` |
| `mask-v` | fix with `plane_b_priority` returning 0 | Stage 1, `BENCH_VERIFY=1` | `a7743c54…7619` |

## Reproduction of the fault (Confirmed, Saturn emulator)

- **Emir, `base-air`:** every capture from refresh 162,300 (after the
  "STAGE 8" card) to the end of the run (177,352) shows the sky band with
  the castle and fireworks and the sprites over black: 47 Stage 8 captures
  above `ppm_tools dark`'s 0.6 threshold (0.89–0.98 dark), as in EXP-0081.
- **Mednafen, `base-air`:** see [Mednafen](#mednafen-confirmed-saturn-emulator).
- **Host (`run_mdrt`):** the same guest frames draw fully (trees, fence,
  bench, paved floor; `raw/keep/host-160200.png`). Run summary identical to
  `prep-air/host.out` (174,180 frames, 903,709,179 instructions, `vdp=BAE9685D`).

## Cause (Confirmed, host data and Saturn emulator)

Guest VDP registers at the end of each 600th frame (host dump): Stage 8
sets the same layout as Stages 1–7 — 64×32 planes (reg 16 `01`), plane A
`$C000`, B `$E000`, window `$D000` (off: regs 17/18 `00`), scroll table
`$D800`, horizontal scroll mode 0 or 3, VSRAM 0. Plane size, scroll mode,
window and map bases are not the difference.

The plane maps are. At guest frame 160,200:

| Plane | Cells with priority set | Content |
| --- | ---: | --- |
| A | 0 of 2,048 | rows 0–4 empty (tile 0), rows 5–31 the far backdrop (castle, lights, then opaque dark) |
| B | 2,048 of 2,048 | the playfield (trees, fence, bench, floor) |

In Stage 7 (frame 140,400) the roles are the usual ones: A all
high-priority, B 617 high-priority cells. High-priority plane B cells occur
in every stage (host frames with any: Stage 1 5 of 37, Stage 2 21 of 21,
Stage 5 42 of 46, Stages 6–8 all).

The Mega Drive draws, back to front: plane B low, plane A low, sprites
low, plane B high, plane A high, sprites high. The conversion
(`rebuild_planes`, `put_plane_entry`) split plane A by priority into NBG0
(2) and NBG2 (5) but wrote every plane B cell to NBG1 at priority 1, below
plane A low. In Stage 8 the low-priority plane A backdrop is opaque below
its top rows, so it hid the whole high-priority plane B playfield; only the
top band, where plane A is empty, showed plane B.

## Fix (`saturn/port/saturn_video.c`)

- Plane B's priority bit (entry bit 15) goes into its NBG1 entry's special
  priority bit (PND bit 29), in `rebuild_planes` and `put_plane_entry`.
- `reset_state` sets SFPRMD's NBG1 field to 1 (per-character): NBG1's
  priority number takes its lowest bit from that PND bit.
- Priorities: NBG1 2 (so plane B low 2, high 3), NBG0 2, sprites low 2,
  NBG2 5, sprites high 6, NBG3 (window) 7 as before. At equal priority the
  VDP2 draws sprites over NBG0 over NBG1 (Mednafen's `vdp2_render.cpp`
  lists the layers NBG3, NBG2, NBG1, NBG0, RBG0, sprite from back to front
  at equal priority and ORs the PND bit into the priority's lowest bit in
  per-character mode), so B low < A low < sprites low < B high (3) < A high
  < sprites high. No fifth screen and no extra plane conversion is needed.

Cost: one AND and shift per plane B entry converted.

## Verification

### Stage 1 picture and gameplay (Confirmed, Saturn emulator)

Unpaced `BENCH_VERIFY=1` Stage 1 route, Mednafen, `run.sh … 5400`,
`tools.saturn.bench_vseq STATE 21180 09530CF6`:

| Image | `VSEQ` | Work RAM |
| --- | --- | --- |
| `main` (EXP-0081) | `D3B6AC3D` | `09530CF6` |
| `mask-v` (fix, bit masked) | `D3B6AC3D` | `09530CF6` |
| `fix-v` | `13B6AC3D` | `09530CF6` |

`VSEQ` digests the converted maps, so it changes with the new bit wherever
plane B has high-priority cells; with the bit masked it equals `main`'s, so
nothing else in the conversion changed. **`13B6AC3D` is the new Stage 1
reference.** Emir's Stage 1 captures (refreshes 300–25,500) are byte
identical between `base-air` and `fix-air`.

### Pictures, whole air route (Confirmed, Saturn emulator against host)

Emir, `emir.sh DISC LABEL 176500 300`, 604 captures each (22.9 min wall):

- **Stage 8 draws.** `fix-air` has no dark capture from refresh 162,300 on
  (dark share 0.24–0.26 where `base-air` had 0.89–0.98). Its remaining 16
  dark captures are the same title, intro and stage-card frames as in
  `base-air`.
- **451 of 604 captures differ**, all from Stage 2 on, a few thousand
  pixels each outside Stage 8 (median 1,771–5,019 of 71,680 by window), so
  not a pacing shift. Five, one per stage window, matched against every
  host frame in the 12,000 before (pixels compared on each channel's top 3
  bits, as the Saturn's 5-bit and the host's 3-bit levels differ):

| Emir refresh | Best host frame | Differing pixels, fix / base | What changed |
| ---: | ---: | ---: | --- |
| 30,000 (Stage 2) | 28,212 | 1,875 / 6,281 | bridge truss now in front of the skyline, as on the host |
| 63,000 (Stage 4) | 61,011 | 2,397 / 2,827 | foreground grating |
| 100,200 (Stage 5) | 98,280 | 3,006 / 3,006 | ship railing now in front of the players' legs, as on the host |
| 140,100 (Stage 7) | 138,301 | 13,278 / 13,424 | creature now behind the ribbed wall, as on the host |
| 170,100 (Stage 8) | 168,090 | 19,107 / — (base matches no frame) | floor, fence, bench, tree, building |

The remaining differences against the host are frames the paced port did
not show at the same instant (timer and animation phase) and the
color levels. Images: `raw/keep/emir-base-fix-*.png` (base left, fix
right) and `raw/keep/host-match-*.png`.

### Mednafen (Confirmed, Saturn emulator)

A whole-route video capture is too large (two `-qtrecord` runs reached
about 42 GB each before Stage 8 and filled the disk; deleted). Instead:
each paced air image ran uncaptured with `-autosave 1` (`run_bench.sh`,
`NO_CAPTURE=1 FAST=1 FAST_DIV=2`, 600 wall seconds), then `step.sh`
resumed it from its autosave state in steps (75, 60, 60 wall seconds, no
capture), each followed by a 2-second capture whose last frame is kept:

- **`base-air`, Stage 8 opening (score 189,920, time 95):** sky band with
  castle and fireworks, sprites, black below (`raw/keep/mednafen-base-stage8.png`).
  The fault reproduces in Mednafen.
- **`fix-air`, same point (score 189,870, time 99):** trees, fence, the
  Sega Stadium sign, bench, hedge and paved floor
  (`raw/keep/mednafen-fix-stage8.png`), the same picture as the host's
  guest frame 160,200 (`raw/keep/host-160200.png`, score 189,870, time 99).
- Stage 7 (`raw/keep/mednafen-fix-stage7.png`): Axel walks behind the
  right-hand pillar, a high-priority plane B column, as on the Mega Drive.

The two images reach the stage a few frames apart (pacing), hence the
different score and timer.

### Timing (Confirmed, Saturn emulator)

Paced Stage 1 route, Mednafen, `run.sh … 400`, `tools.saturn.frame_compare`:

| Image | Frames | Refreshes | Lost | Step | Conv | p95 | p99 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `base-s1` | 21,180 | 21,572 | 1,839 | 2,651.6 | 223.0 | 4,105 | 6,543 |
| `fix-s1` | 21,180 | 21,570 | 1,842 | 2,650.4 | 222.7 | 4,106 | 6,636 |

Both end with work RAM `09530CF6`.

Paced air route, Mednafen, `NO_CAPTURE=1 FAST=1 FAST_DIV=1` with
`-autosave 1`, 3,300 s, stage windows from `prep-air`'s `k_window_end`.
Both images are built like `main`'s default (no `PORT_SSHOFF`), so their
absolute figures sit near EXP-0081's idle-slave column (B), not its
`PORT_SSHOFF=1` control; the comparison is between identical flags.

| Window (frames) | Refreshes base / fix | Lost base / fix | Conv base / fix |
| --- | ---: | ---: | ---: |
| Route (174,180) | 177,167 / 177,164 | 14,193 / 14,183 | 246.8 / 246.7 |
| Stage 1 (1–23,820) | 24,153 / 24,155 | 1,764 / 1,744 | 220.1 / 220.0 |
| Stage 2 | 12,597 / 12,599 | 849 / 858 | 213.5 / 213.3 |
| Stage 3 | 21,007 / 21,005 | 2,157 / 2,143 | 279.4 / 279.3 |
| Stage 4 | 24,271 / 24,269 | 1,778 / 1,774 | 234.5 / 234.3 |
| Stage 5 | 28,950 / 28,948 | 1,730 / 1,729 | 190.2 / 190.2 |
| Stage 6 | 16,475 / 16,470 | 1,539 / 1,517 | 263.8 / 263.8 |
| Stage 7 | 26,942 / 26,943 | 2,781 / 2,824 | 327.8 / 327.6 |
| Stage 8 + ending (151,441–174,180) | 22,772 / 22,775 | 1,595 / 1,594 | 245.3 / 245.2 |
| 103,081–105,862 | 3,469 / 3,468 | 715 / 713 | 431.7 / 431.9 |
| 152,348–153,248 | 906 / 906 | 87 / 82 | 364.7 / 363.6 |

Step per frame 2,827.0 / 2,827.2; both end with work RAM `A26E02BF`, 2,903
checks OK, `VDP2 MAPS C82D94F3`, `TILES BAD 0`. **No window got slower:**
refreshes differ by −5 to +3 per window and −3 over the route; conversion
is within 0.2 ticks a frame everywhere (1.1 faster in Stage 8's opening
range). Stage 7 loses 43 more refreshes in slow frames but shows 57 fewer
frames and uses one more refresh in all; the binary's changed timing moves
which frames are skipped. `VFIN` (the last
frame's output digest) is `24E1E509` on `base-air` and `04E1E509` on
`fix-air`: the same top-bit-only difference the open `VFIN` question
records between timings (EXP-0066, EXP-0081), so it is not evidence either
way here.

## Reproduction

```sh
# from the checkout root, with local/inputs, local/mednafen,
# local/mdrt/exp71/prep-air and local/exp66/prep-brawl present
mkdir -p local/stage8
e=research/experiments/EXP-0083
$e/build.sh fix-air air paced                       # base-air: same on main
$e/build.sh fix-v s1 verify
$e/build.sh fix-s1 s1 paced
$e/run.sh BUILD_DIR fix-v 5400
./invenv.sh python -m tools.saturn.bench_vseq STATE 21180 09530CF6
$e/run.sh BUILD_DIR t-fix-s1 400
./invenv.sh python -m tools.saturn.frame_compare STATE_BASE STATE_FIX --ranges 1-21180
# Emir: build raw/step_emir with EXP-0015's clang line and this folder's step_emir.c
$e/emir.sh BUILD_DIR fix-air 176500 300
./invenv.sh python -m tools.saturn.ppm_tools dark $e/raw/emir-fix-air
# Mednafen picture at Stage 8: run uncaptured with an autosave, then step
NO_CAPTURE=1 FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full -autosave 1' \
  tools/saturn/run_bench.sh BUILD_DIR local/stage8/raw s8-fix 1200
$e/step.sh RUN_DIR BUILD_ID 75 0 b; $e/step.sh RUN_DIR BUILD_ID 2 1 b   # repeat until Stage 8
```

Host reference: `run_mdrt` built as `tools/mdrt/sor2_parity.sh` builds its
interpreter (`NATIVES=1`, `TIMING=transfer`), run with `--hold-life
--natives sor2 --timing transfer --ppm-every 600 ntsc-u ROM RUN SPANS`,
where SPANS is `prep-air/route.inc`'s `k_route` as `COUNT:BUTTONS` words.
