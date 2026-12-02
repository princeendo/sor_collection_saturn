# EXP-0095 — Flag bits by unsigned shifts: no libgcc shift calls in natives or plane names

2026-12-02, on `09f054f` (EXP-0094). A profile of the sway fight on
EXP-0094's tree (`EXP-0094/sample.sh sway2 95000 105000 2600`,
`local/exp94/profile-sway2.txt`) put the libgcc bucket at
`___ashiftrt_r4_14` at 1.16% of busy time, with `___udivdi3` 0.43% and
`___ashlsi3_r0` 0.44%. The SH-2 shifts by 1, 2, 8 or 16 only; an
arithmetic right shift by any other count is a call into a run of
one-bit `shar` instructions.

**Result: the callers were the natives' condition-code helpers and the
plane name conversion. GCC turned tests like `(r & 0x8000u) ? NAT_N : 0u`
into a sign extension and an arithmetic shift right by 12, and the V flag
into one by 14, so every inlined `nat_ccr_cmp16` made two such calls; the
plane name builder's flip bools did the same with shifts by 11 and 12.
Written as unsigned shifts, they are inline. Game run identical (work RAM
`100CB2FD`). On `air`: hitches in play 8.2 → 7.4 → 7.1 a minute; mean step
+ conversion 2,525 → 2,494 → 2,492 ticks; the sway fight 3,113 → 3,082
ticks a frame, 211 → 190 lost refreshes.**

## The calls (Confirmed, image disassembly)

`shift_refs.py DIS` lists functions whose literal pools hold
the address of a shift helper (`sh2eb-elf-objdump -d` of the image's ELF).
On EXP-0094's image: `nat_ccr_cmp16` (out-of-line copy) loads
`___ashiftrt_r4_12` and `___ashiftrt_r4_14`, its code `exts.w` then
`jsr` for N and V; inlined copies in `enemy_walk` (`$013DAA`, 5),
`enemy_walk2` (`$0165B2`), `enemy_script` (`$00DF6E`),
`background_scroll`, `scroll_camera`, `run_group` (`$00DD8A`), the life
bar and others; `put_plane_entry`, `rebuild_planes` and
`saturn_video_present` load `___ashiftrt_r4_11` and `_12`.

After the change the natives keep two plain shifts (`find_touching` by 6,
`find_grab` by 7) and the video code none. What is left is the
interpreter (`exec_one`, rarely run here), the port loop, the DMA and pad
code, sound (`snd_psg_channel`, `fm_command`, `snd_cmd_modulation`) and
`aot_asr_w` (a real ASR).

## Changes

- `src/native/native.h`: `NAT_BIT(v, from, to)`, bit `from` of v as the
  flag at bit `to` by an unsigned shift; `nat_ccr_nz8/16/32`,
  `nat_ccr_cmp16/32`, `nat_ccr_sub8`, `nat_ccr_add16` use it, and
  `nat_ccr_sub16` makes X from C by a shift.
- The natives' own copies: `sor2_000800.c`, `sor2_0019dc.c`,
  `sor2_00df6e.c`, `sor2_00e21a.c`, `sor2_01101a.c`, `sor2_020d0e.c` (the
  sprite builder's LSL X flag, bit 13), `sor2_020df4.c`.
- `saturn/port/saturn_video.c`: `pnd_2word` takes the Mega Drive entry and
  moves its flips (bits 12, 11) to the PND's bits 31, 30 by
  `(entry & 0x1800u) << 19`, the same word as the SDK macro's two bools.

## Checks

- Host (Confirmed): parity `PARITY OK` exact (`NATIVE PARITY OK`), bulk,
  transfer and the three whole-game routes (`parity.sh`); pytest 323.
- Saturn emulator (Confirmed): both images ran the whole `air` route with
  work RAM checks every 60 frames, final work RAM `100CB2FD`.
- Picture (Confirmed, Saturn emulator): an 80 s capture of the final image
  (`2ba283be…`), frames at 60 s and 75 s: backgrounds with mirrored tiles
  (fence posts, lamp post, building edges, signs) the right way round, the
  75 s scene as EXP-0094's (`local/exp95/raw/pic.*`).

## Runs (Confirmed, Saturn emulator)

Mednafen 1.32.1 full cache, `air`, checks every 60 frames from
`local/exp93/prep-runners` (`measure.sh`):

| Image | BIN | Refreshes | Mean step + conv | Repeated in play | Hitches a minute |
| --- | --- | ---: | ---: | ---: | ---: |
| EXP-0094 | `9eb06d0a…` | 174,989 | 2,525 | 396 | 8.2 |
| flag helpers | `10bccb47…` | 174,950 | 2,494 | 357 | 7.4 |
| + plane names | `2ba283be…` | 174,932 | 2,492 | 343 | 7.1 |

By stage area (`local/exp95/areas.txt`): the sway fight `0004/0008` 3,113,
211 → 3,082, 190 → 3,082, 190; `0004/000A` 2,395, 28 → 2,360, 22 → 2,360,
20; `0004/0002` 2,501, 37 → 2,459, 37 → 2,454, 32. The flag helpers make
every large area 25–40 ticks a frame cheaper; the plane names 0–5.

## What full speed needs (Inferred, model)

`pace_model.py` replays step-ahead pacing on EXP-0094's frame
costs: a frame starts when the one before it is ready, but not more than
one refresh ahead of that frame's slot. With costs scaled by 1.025 it
gives the measured losses (334 refreshes in play, 219 in the sway fight).
Scaling all costs down, losses fall to about half at 93% of that, to about
11 on the whole route at 88%, and to about 6 at 80% (single frames over
6,000 ticks). So about 12% less time per frame, spread evenly, removes
nearly all lost refreshes; less if the saving is in the crowded stretches.
In the sway fight nearly all losses are in frames 95,400–99,600, whose
600-frame means are 3,415–3,583 ticks; the rest of the fight averages
about 2,850.

## Reproduction

```sh
e=research/experiments/EXP-0095
python3 $e/shift_refs.py local/exp95/flags.dis   # objdump -d of the kept ELF
python3 $e/pace_model.py                           # after frame_records csv of the EXP-0094 rom run to local/exp95/rom.csv
$e/measure.sh flags    # native.h and natives only
$e/measure.sh planes   # + saturn_video.c (this commit)
$e/parity.sh
S() { ls $1/mcs/*.mca; }
./invenv.sh python research/experiments/EXP-0091/scoreboard.py "planes=$(S local/exp95/raw/planes.*)"
./invenv.sh python research/experiments/EXP-0092/areas.py local/exp93/stages-runners.txt "planes=$(S local/exp95/raw/planes.*)"
```
