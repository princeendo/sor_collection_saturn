# EXP-0038 — A heavier route

PORT-001, host track H3, 2026-11-26. **Confirmed, Host.**

- **Host** Apple M4 Pro, macOS 26.7.3, Apple clang 21.0.0, Python 3.13.13.
- **Input** World cartridge, SHA-256
  `dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0`,
  unchanged. `run_mdrt ntsc-u`, cold start, exact timing (the default).
- **Runtime** `src/mdrt` and `tools/mdrt/run_mdrt.c` as of commit
  `0fdfe3b`, unchanged.

## Question

The 2,580-frame combat route ([EXP-0026](../EXP-0026/README.md)) ends with a
light fight: one or two enemies, no special. On the console, real play was
heavier and slowed down ([EXP-0034](../EXP-0034/README.md)). Can a scripted
route reach a 660-frame stretch of Stage 1 at least 20% heavier than the
combat window (frames 1921–2580), with enemies on screen, the police
special called, and Axel alive?

**Hypothesis.** Fighting several enemies at the L'Devo bar, then calling
the special, raises the mean non-idle instructions per frame above
1.2 × 2,524.4 = 3,029.3.

## Tool

`tools/mdrt/route_load.py` reads a `run_mdrt --frame-stats` CSV (a
`-DMDRT_PROFILE` build; columns as in [EXP-0025](../EXP-0025/README.md)).
Non-idle instructions per frame are `insns - idle_insns`. Frames are
1-based.

- `busiest_window(per_frame, length)` gives the first frame and mean of the
  earliest window with the highest mean.
- `spans_to_c(spans)` turns `FRAMES:BUTTONS` spans into
  `{ frames, mask },` entries, letters as `run_mdrt.c`'s `parse_span`.
- `python -m tools.mdrt.route_load STATS --window 660 [--from F] [--at F]`
  prints the busiest window (searched from frame `F`), the windows asked
  for with `--at`, and the means of consecutive 660-frame blocks.

`tests/unit/test_route_load.py` uses synthetic data only.

## Route

The first 2,580 frames are the combat route's spans, unchanged. Then, with
`mash` an 80-frame unit that turns left, presses B three times, turns right
and presses B three times:

```sh
combat="360:- 12:S 90:- 12:S 90:- 12:S 90:- 12:S 420:- 60:R 60:- 12:S 420:- 60:R 60:- 90:R 60:- 180:R 120:RB 30:R 30:RB 30:R 30:RB 30:R 30:RB 30:R 30:RB 30:R 30:RB 30:R 30:RB"
mash="4:L 6:B 6:- 6:B 6:- 6:B 6:- 4:R 6:B 6:- 6:B 6:- 6:B 6:-"
rep() { i=0; while [ "$i" -lt "$1" ]; do printf '%s ' "$mash"; i=$((i + 1)); done; }
route="$combat $(rep 5)240:R $(rep 18)12:A 48:- $(rep 12)"
```

| Frames | Spans | Play |
| --- | --- | --- |
| 1–2580 | combat route | unchanged |
| 2581–2980 | `mash` × 5 | clears the first group of enemies |
| 2981–3220 | `240:R` | walks to the L'Devo bar, where the screen stops scrolling |
| 3221–4660 | `mash` × 18 | fights waves of two or three punks |
| 4661–4672 | `12:A` | police special, three enemies on screen |
| 4673–4720 | `48:-` | |
| 4721–5680 | `mash` × 12 | the special plays out; fighting resumes |

The route is 5,680 frames and 524 spans. With `echo $route` (single spaces,
no newline) its SHA-256 is
`15768eca5bf0890510f1b3d6eb2b6e0bcba6280c508f3207bf828c35f4bb4726`.

C table form (`spans_to_c`), in the style of `saturn/port/main.c`:

```c
#define MASH { 4, MD_BTN_LEFT }, { 6, MD_BTN_B }, { 6, 0 }, { 6, MD_BTN_B }, { 6, 0 }, \
    { 6, MD_BTN_B }, { 6, 0 }, { 4, MD_BTN_RIGHT }, { 6, MD_BTN_B }, { 6, 0 },          \
    { 6, MD_BTN_B }, { 6, 0 }, { 6, MD_BTN_B }, { 6, 0 },
/* after the 2,580-frame combat spans: */
    MASH MASH MASH MASH MASH
    { 240, MD_BTN_RIGHT },
    MASH MASH MASH MASH MASH MASH MASH MASH MASH
    MASH MASH MASH MASH MASH MASH MASH MASH MASH
    { 12, MD_BTN_A }, { 48, 0 },
    MASH MASH MASH MASH MASH MASH MASH MASH MASH MASH MASH MASH
```

## Commands

From the worktree root, with `local/` linked to the main checkout's:

```sh
./invenv.sh pytest -q tests/unit/test_route_load.py
clang -std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt -DMDRT_PROFILE \
    tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c \
    src/mdrt/md_render.c src/mdrt/md_dac.c -o local/mdrt/exp38/run_mdrt_prof
cd local/mdrt/exp38
for run in run1 run2; do
    ./run_mdrt_prof --frame-stats $run.csv --wram-trace $run.wram ntsc-u \
        ../../inputs/streets-of-rage-world.gen $run $route > $run.out
done
cd ../../..
./invenv.sh python -m tools.mdrt.route_load local/mdrt/exp38/run1.csv \
    --window 660 --from 1921 --at 1921
```

The images came from a third run of the same route with the spans that
contain frames 4741, 5071 and 5400 each split in two at that frame, so a
checkpoint is written there. Splitting a span does not change the input.

The busiest window before the special and the 60-frame blocks came from
the same CSV, in Python: `busiest_window(v[2580:4660], 660)` (first frame
plus 2580), and mean and max of `v[a - 1:a + 59]`, with
`v = non_idle_per_frame(Path("local/mdrt/exp38/run1.csv"))`.

## Results

Summary line, identical in all three runs:

```text
mdrt ntsc-u, 5680 frames, 65310152 insns, 726963261 cycles, 4294713 DMA B, zram_r=20011 zram_w=32060 ym_w=81374 psg_w=4492, vdp=A67C7A0C, faulted=0
```

| Window | First–last frame | Mean non-idle insns/frame | Max | Frames > 5,000 |
| --- | --- | ---: | ---: | ---: |
| Combat route | 1921–2580 | 2,524.4 | 5,383 | 2 |
| **Heavy (busiest from 1921)** | **4741–5400** | **4,069.6** (+61%) | **9,870** | 213 |
| Busiest before the special | 3246–3905 | 3,169.3 (+26%) | 6,462 | — |

The heavy window, in 60-frame blocks:

| Frames | Mean | Max | Play |
| --- | ---: | ---: | --- |
| 4741–4800 | 5,671 | 8,503 | camera pans right to the police car |
| 4801–4860 | 2,781 | 4,760 | the police car drives in |
| 4861–4920 | 2,893 | 4,805 | an officer stands on the car with a bazooka |
| 4921–4980 | 5,191 | 9,870 | camera pans back left |
| 4981–5040 | 5,154 | 9,089 | camera returns to the bar; Axel and punks there |
| 5041–5100 | 2,538 | 5,352 | punks down |
| 5101–5160 | 3,071 | 6,633 | fire across the street |
| 5161–5220 | 4,284 | 7,930 | fire, punks burn |
| 5221–5280 | 3,322 | 6,820 | a punk lies on the ground |
| 5281–5340 | 2,584 | 5,571 | Axel alone |
| 5341–5400 | 7,276 | 8,960 | Axel alone; score 2,600; see below |

Frames 5341–5400 average 141 VDP data writes and 1,004 DMA bytes per frame,
against 62 and 583 in the 60 frames before, with no visible change on
screen. The next punk walks in at about frame 5440. Loading that enemy's
graphics would explain it (**Hypothesis**, not checked).

### Repeatability

| Digest (SHA-256) | run1 | run2 | image run |
| --- | --- | --- | --- |
| Work RAM trace, 5,680 frames | `14c0c60f…5ee6f0de` | same | same |
| Frame stats CSV | `85cc0da4…0a23ac0e` | same | — |
| Checkpoint PPMs, concatenated | `2aaf28fc…e18381cc` | same | — |

Full work RAM digest
`14c0c60f6db973bc6207201656c8e470d71b41f84c16c79be962037d5ee6f0de`. The
first 2,580 frames of run1's work RAM trace hash to
`7cfb73de8fccaad4e55d4bdd2bc9936529deb1a9a9fa503df08ab349ab3c2d6b`, the
same as the 2,580-frame combat route's whole trace: the start of the route
is unchanged. That run also ends with EXP-0026's `vdp=0CC2B1CC` and
29,947,588 instructions.

### Checkpoint images

Under `local/mdrt/exp38/` (not tracked). The health bar is 72 red pixels
on row 18 at frame 2580; it falls to 68 by frame 4168 and to 64 by frame
4648, and stays 64 to frame 5680. It never refills, so Axel does not die;
the lives counter reads 3 in every checkpoint looked at.

| Frame | PPM SHA-256 | What it shows |
| --- | --- | --- |
| 4741 (start) | `b1cbe108…0b309c1173` | Street without players while the camera pans right, between the ABC shop and the Pine Pot sign. Special 0, score 1,600, time 24, lives 3. |
| 5071 (middle) | `81c9b3bb…0ec16988` | Back at the L'Devo bar. Axel stands; a punk is down at his feet. Score 1,600, time 24. |
| 5400 (end) | `6bc3da3b…50110edbc8` | Axel alone at the bar, punching right. Score 2,600, time 23, special 0, lives 3. |

At frame 4660, just before the special, three punks are on screen: two
beside Axel and one at the right edge. The play descriptions in the table
above come from checkpoints of a run with the same summary line
(the 240-frame walk written as four 60-frame spans).

The plain-fighting window 3246–3905 has its own images. They came from a
fourth run of the same route with the spans that contain frames 3246, 3576
(start + 330) and 3905 each split in two at that frame:

```sh
cd local/mdrt/exp38
./run_mdrt_prof --wram-trace images2.wram ntsc-u \
    ../../inputs/streets-of-rage-world.gen images2 $route_split_3246_3576_3905 > images2.out
for f in 3246 3576 3905; do
    cp "$(printf 'images2/frame-%06u.ppm' $f)" window-$f.ppm
    sips -s format png window-$f.ppm --out window-$f.png
done
```

That run had the same summary line and the same work RAM trace digest
(`14c0c60f…5ee6f0de`) as run1. The health bar is 72 (full) at all three
frames.

| Frame | PPM SHA-256 | What it shows |
| --- | --- | --- |
| 3246 (start) | `200e00fb…6109693c` | L'Devo bar. Axel stands at the right; a punk faces him from the left. Special 1, score 1,600, time 32, lives 3. |
| 3576 (middle) | `4e1a19e0…a95a5fac` | Two punks: one holds Axel from behind, the other stands just left of them. Time 30, lives 3. |
| 3905 (end) | `1ca82582…06c0e698` | Two punks again: one holds Axel, the other stands lower left. Time 28, special 1, lives 3. |

## Interpretation

- **Confirmed (Host):** the busiest 660-frame window from frame 1921 on is
  frames 4741–5400, mean 4,069.6 non-idle instructions per frame, 61% above
  the combat window's 2,524.4. Two runs agree exactly.
- Most of the extra load is the police special: two camera pans of the
  stage (about 5,200–5,700 per frame) and the fire that follows. Plain
  fighting with two or three punks at the bar reaches 3,169.3 at best
  (+26%).
- The heavy window has no enemies or players on screen for about its
  first 240 frames (4741–4980: the camera pans to the police car and
  back). Punks are on screen, standing, down or burning, in about
  4981–5280. The last 120 frames (5281–5400) show Axel alone. A benchmark
  of it measures the special and the scrolling, not a crowd.

## Benchmark candidates

| Window | Mean | Max | What it measures |
| --- | ---: | ---: | --- |
| 4741–5400 | 4,069.6 (+61%) | 9,870 | The police special: its two camera pans, the fire, and the load after it |
| 3246–3905 | 3,169.3 (+26%) | 6,462 | Plain fighting at the L'Devo bar, one or two punks on screen, Axel at full health |

Both clear the 20% bar over the combat window (2,524.4 mean, 5,383 max).

- **To reproduce the reported console slowdown, use 4741–5400.** Colin saw
  slowdown on the console when the police car's bazooka fires
  ([EXP-0034](../EXP-0034/README.md#result-playable-on-the-console)), and
  this window holds that scene.
- **To measure ordinary combat with enemies on screen, use 3246–3905.**
  All three of its images show punks on screen, and no special or scroll
  inflates it.

A benchmark of both covers both cases. If only one is run, I recommend
4741–5400, because it is the case already seen to slow down on the
console.
- Axel lands few hits: the score rises only from the special. Enemies stay
  on other rows, so the stretch at the bar is many enemies alive rather
  than a fast fight.
