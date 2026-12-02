# EXP-0097 — Picture checks and a VDP census: the baseline for the Saturn renderer

2026-12-02, phase 0 of the SoR2 Saturn-native renderer
(`docs/superpowers/specs/2026-12-02-sor2-saturn-renderer-design.md`, plan
`docs/superpowers/plans/2026-12-02-sor2-renderer-phases-0-1.md`), on the
tree tagged `emulated-video-final` plus this experiment's tools.

**Result: the port's picture today matches the Genesis, drawn by the host
runtime with every sprite shown, pixel for pixel at 11 of 17 checkpoints
of the `air` route. The other six differ in scroll effects the conversion
does not draw: the sway fight's column-scrolled band (3 checkpoints) and
one region each in areas `0004/000C`, `000E` and `0010`. SoR2 never reads
VRAM, VSRAM or CRAM back, never turns on horizontal interrupts and never
places a sprite at x = 0 on the three whole-game routes, so the renderer
needs none of that state.**

## Tools

- `md_render_frame_opts(vdp, rgb, line_limit)` and `run_mdrt
  --ppm-all-sprites`: host pictures without the 20-per-line sprite limit,
  since the Saturn port shows every sprite (Colin, 2026-12-02).
- `md_vdp_t.census` and `run_mdrt --vdp-census FILE` (`census.sh`,
  `census.py`).
- `BENCH_STOP_FRAME=N`: the bench holds guest frame N on the display.
- `capture.sh FRAME LABEL [RENDER]`: an image with the hold runs muted and
  unthrottled to it, Mednafen resumes from the autosave with a 4-second
  capture, the last frame is kept at the Saturn's 320 × 240.
- `host_frame.sh FRAME...`: the host's pictures of the same frames.
- `tools/saturn/picture_compare.py`: 5-bit comparison at an offset (the
  picture is at 0,8 in the capture), diff images.
- `compare_assets.py`: the images and data of the comparison page
  (https://claude.ai/artifact/MuSTT9Ss77eH19aD2ygRWr, private).
- `stretch_fit.py`: fits x′ = a·x + b, y′ = c·y + d between two pictures.

## Capturing Mednafen's Saturn picture (Confirmed)

Mednafen's video capture of the port is 10,560 × 480. In the port's
320-dot mode the line is 330 dots of 32 units: the picture and a 5-dot
border each side. Scaled as 320 dots (33 units) the picture was squeezed
about 3% and every checkpoint differed by 28–50% of its pixels. Colin
spotted it in the comparison page ("the middle column set is pretty well
aligned and they stretch out from there"); `stretch_fit.py` found
x′ = 0.968·x + 5 at three checkpoints, dropping mismatches to 4–11%. With
`scale=330:240`, a crop of 5 each side, frame 8,489 matched exactly, and
so did 10 more.

Frame alignment (Confirmed): host frames 8,479–8,499 against the capture of
8,489 — fewest mismatches at 8,489 (before the scale fix, so a check of
frame numbering only).

## Census (Confirmed, host)

`census.sh` on `air`, `brawl`, `grapple` (174,180, 165,960, 171,180
frames): VRAM, VSRAM and CRAM reads 0; register 0 writes with bit 4 set 0;
frames with an on-screen sprite at x = 0 in the link order 0. `md_vdp.c`
does not model the sprite collision or overflow status bits, so nothing in
the game can depend on them.

## Baseline (Confirmed, Saturn emulator)

`air`, image of `2682f4d` (emulated video), checks from
`local/exp93/prep-runners`; host frames with every sprite:

| Frame | Area | Pixels that differ (of 71,680) |
| ---: | --- | ---: |
| 8,489 | `0000/0006` | 0 |
| 29,725 | `0002/0004` | 0 |
| 39,894 | `0002/0008` | 0 |
| 53,606 | `0002/000C` | 0 |
| 69,069 | `0004/0002` | 0 |
| 80,514 | `0004/0004` | 0 |
| 88,986 | `0004/0006` | 0 |
| 95,439 | `0004/0008` | 0 |
| 96,000 | `0004/0008` | 4,340 |
| 97,500 | `0004/0008` | 8,791 |
| 99,000 | `0004/0008` | 6,019 |
| 106,987 | `0004/000A` | 0 |
| 118,784 | `0004/000C` | 10,923 |
| 127,586 | `0004/000E` | 9,759 |
| 135,953 | `0004/0010` | 9,602 |
| 160,902 | `0006/0000` | 0 |
| 168,086 | `0006/0002` | 0 |

The sway fight's differences are a horizontal band of the background
where the game scrolls it in columns (VSRAM per 2-cell column); the
conversion applies only `vsram[0]` and `vsram[1]`. At 118,784 the floor
strip differs. The three later areas are not yet explained
(`docs/known_unknowns.md`).

## Reproduction

```sh
e=research/experiments/EXP-0097
$e/census.sh && ./invenv.sh python $e/census.py local/exp97/census-*.csv
$e/host_frame.sh 8489 29725 39894 53606 69069 80514 88986 95439 96000 97500 99000 106987 118784 127586 135953 160902 168086
for f in 8489 29725 ...; do $e/capture.sh $f base emulated; done   # four at a time
./invenv.sh python -m tools.saturn.picture_compare local/exp97/pic/host-F.ppm local/exp97/pic/base-F.ppm --offset 0,8 --diff OUT.png
./invenv.sh python $e/stretch_fit.py HOST.ppm SATURN.ppm
./invenv.sh python $e/compare_assets.py local/exp97/pic OUT_DIR local/exp93/stages-runners.txt
```
