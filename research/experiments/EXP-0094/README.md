# EXP-0094 — Fixed memory addresses for natives; sprite command words from a table

2026-12-02, on `d32f90b` (EXP-0093). A fresh profile of the sway fight
(stage word `$0004`, section `$0008`) after the hand-off work of
EXP-0092/0093, to choose the next step.

**Result: the fight's cost is spread thin, but two things stood out. The
natives' memory helpers (`nat_r16`, `nat_r8`, `nat_put16` and the rest,
inlined) were about 12% of the fight, and the sprite conversion built its
command words through a struct copy and four setters per sprite. On the
Saturn, natives now address work RAM and the cartridge image at link-time
constant addresses (no pointer loads through the CPU, no null tests, no
wrap test for word accesses), and the sprite command words 0–1 come from a
32-entry table made once with the same setters. The game run is identical
(work RAM `100CB2FD` at the end, as the host). On `air`: hitches in play
11.7 → 10.2 → 9.1 → 8.2 a minute; mean step + conversion 2,592 → 2,525
ticks; the sway fight 3,189 → 3,113 ticks a frame, 320 → 211 lost
refreshes.**

## Profile (Confirmed, Saturn emulator)

`sample.sh sway 95000 105000 2600` (DEBUG_INFO, checks from
`local/exp93/prep-runners`). `sample_profile.py` classes: natives and the
rest ("other") 38.1%, bus and VDP 13.2%, video 12.6%, translated-code
helpers 8.7%, regions 7.4%, interpreter 6.3% (timing bookkeeping: EXP-0088
found about 2.5 interpreted instructions a frame here), main 3.6%, sound
2.0%. Top functions: `saturn_video_present` 12.2%, `vdp_start_dma` 4.4%,
the sprite builder native 3.8%, `main` 3.6%, `m68k_aot_run` 3.3%,
`md_run_to` 3.3%.

By innermost inlined function (`line_profile.py`): `build_vdp1_sprites`
4.9% (the struct copy and setters per sprite at `saturn_video.c:1354` the
top line), then `nat_r16` 3.2%, `nat_spend` 1.9%, `nat_r8` 1.2%,
`nat_put16` 1.1%, `nat_with_w`, `nat_be16`, `nat_w32`, `nat_be32`,
`nat_w16`, `nat_r32`: about 12% in the natives' memory and register
helpers. Each work RAM access loaded `cpu->bus.fast_wram`, tested it for
null and tested the offset for wrapping; a store through a byte pointer
may alias the CPU structure, so the next access loaded the pointer again.
Translated code keeps the pointer in a local per region and was not
affected. The VDP DMA copies (`vdp_copy_words`, `vdp_sync_sat_range`,
`vdp_run_dma_68k`, about 5%) and `upload_tiles` (2.8%, its copies to VDP1
memory) were already tightened (EXP-0077) and left alone.

## Changes

- `src/native/native.h`: `NAT_FIXED_WRAM` (the work RAM buffer's name)
  and `NAT_FIXED_ROM`, `NAT_FIXED_ROM_SIZE` (the cartridge image's address
  and size). With them the access helpers use constants; word reads and
  writes skip the wrap test (an even offset never straddles the end; a long
  at `$FFFE` still wraps). Undefined on the host: the replay harness and
  the access log give the CPU other buffers or none, and every host build
  is unchanged.
- `saturn/port/main.c`: the work RAM buffer is `port_wram` (global); with
  `NAT_FIXED_ROM` the port halts (magenta) unless the loaded image is at
  that address with that size.
- `saturn/port/Makefile`: `NATIVES=1` defines `NAT_FIXED_WRAM=port_wram`,
  `NAT_FIXED_ROM=0x02400000UL`, `NAT_FIXED_ROM_SIZE=0x200000u` (SoR2's
  cartridge RAM copy, 2 MiB).
- `saturn/port/saturn_video.c` (`build_vdp1_sprites`): command words 0–1
  (control, link, draw mode, color) depend only on priority, palette and
  the two flips. All 32 pairs are made once by the same setters on the same
  base command and looked up by `w2` bits 15–11.

## Checks

- Host (Confirmed): parity `PARITY OK` exact (`NATIVE PARITY OK`), bulk,
  transfer, and the three whole-game routes (`parity.sh`); pytest 323.
- Saturn emulator (Confirmed): each image ran the whole `air` route with
  work RAM checks every 60 frames against the host prep, all 174,180
  frames, final work RAM `100CB2FD` (the host's).
- Picture (Confirmed, Saturn emulator): a 114 s capture of the final image
  (`9eb06d0a…`), frames at 75 s and the last: sprites with each
  character's own palette, facing both ways, HUD portraits right
  (`local/exp94/raw/pic.*`).

## Runs (Confirmed, Saturn emulator)

Mednafen 1.32.1 full cache, `air`, checks every 60 frames from
`local/exp93/prep-runners` (`measure.sh`):

| Image | BIN | Refreshes | Mean step + conv | Repeated in play | Hitches a minute |
| --- | --- | ---: | ---: | ---: | ---: |
| EXP-0093 | `6297e2c8…` | 175,167 | 2,592 | 568 | 11.7 |
| fixed work RAM | `c61eadf0…` | 175,090 | 2,554 | 494 | 10.2 |
| + sprite table | `f6552c50…` | 175,039 | 2,537 | 440 | 9.1 |
| + fixed ROM | `9eb06d0a…` | 174,989 | 2,525 | 396 | 8.2 |

(EXP-0093 recorded 2,591; recomputed here from the same records as the
others, 2,592.) By stage area (mean step + conversion, lost refreshes;
`local/exp94/areas.txt`):

| Area | EXP-0093 | work RAM | + sprites | + ROM |
| --- | --- | --- | --- | --- |
| `0004/0008` (sway fight) | 3,189, 320 | 3,146, 270 | 3,126, 236 | 3,113, 211 |
| `0004/0010` | 2,604, 16 | 2,567, 15 | 2,553, 14 | 2,545, 12 |
| `0004/000A` | 2,454, 31 | 2,419, 30 | 2,406, 29 | 2,395, 28 |
| `0004/0002` | 2,566, 41 | 2,528, 39 | 2,511, 38 | 2,501, 37 |
| `0002/000C` | 2,852, 24 | 2,816, 18 | 2,795, 16 | 2,782, 13 |

Every large area is cheaper at each step: about 38 ticks a frame from work
RAM, 15 from the sprite table, 10 from ROM.

## Remaining

- The sway fight still averages 3,113 ticks a frame and holds about half of
  what is left (211 of 396 repeated refreshes).
- `nat_spend` (1.9%) adds 64-bit cycle counts through the CPU structure at
  each device access and nested call.
- The VDP DMA path and tile upload are memory-bound copies; the line view
  still lists `vdp_copy_words` first among single lines.

## Reproduction

```sh
e=research/experiments/EXP-0094
$e/sample.sh sway 95000 105000 2600   # on d32f90b
M=$(ls local/exp94/raw/sway.*/mcs/*.mca)
./invenv.sh python -m tools.saturn.sample_profile $M BUILD/build/saturn-sor2-bench.sym --top 45
./invenv.sh python research/experiments/EXP-0091/line_profile.py $M BUILD/build/saturn-sor2-bench.elf --top 60
$e/measure.sh fixed     # native.h, main.c, Makefile work RAM change only
$e/measure.sh sprites   # + saturn_video.c
$e/measure.sh rom       # this commit
$e/parity.sh
S() { ls $1/mcs/*.mca; }
./invenv.sh python research/experiments/EXP-0091/scoreboard.py "rom=$(S local/exp94/raw/rom.*)"
./invenv.sh python research/experiments/EXP-0092/areas.py local/exp93/stages-runners.txt "rom=$(S local/exp94/raw/rom.*)"
```
