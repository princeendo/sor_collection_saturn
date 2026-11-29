# EXP-0079 — A picture check for conversion changes: unpaced BENCH_VERIFY, read from the save state

2026-11-29, parent revision `454c2fe` (EXP-0078). EXP-0078 found that the
`BENCH_VERIFY` video sequence (`VSEQ`) changed with conversion time alone,
which would make it useless for checking conversion speed-ups. **Result: the
change came from pacing, not from the digest. Unpaced `BENCH_VERIFY` runs
give the same `VSEQ` however long conversion takes. A new tool reads `VSEQ`
from the save state, since an unpaced run's capture is too large to keep.**

## The cause (Confirmed, source)

`saturn_video_frame_digest` reads the shown maps back from VDP2 VRAM.
Map, tile and color writes are queued and committed in the VBlank-in
interrupt. An unpaced run converts each frame with `saturn_video_sync`
(present, then `saturn_video_wait`), so the commit has always happened
before the digest. A paced run uses `pace_present` (saturn/port/main.c):
a frame in time is presented and waited for, but a late frame is handed
over without waiting, and a frame is dropped when the display holds a late
one. Which frames are late depends on timing, so a paced sequence moves
with it. The code already said so: per-frame sequences compare only in
unpaced runs. EXP-0078 built its verify images with `BENCH_PACED=1`.

## Test (Confirmed, Saturn emulator)

Four unpaced Stage 1 route images (`GAME=sor2 PORT_BENCH=1 BENCH_CHECK=1
BENCH_FRAMES=1 BENCH_VERIFY=1 TIMING=transfer PORT_SSHOFF=1 NATIVES=1`,
EXP-0066's route), Mednafen 1.32.1 full cache:

| Image | Change | `VSEQ` |
| --- | --- | --- |
| D | the committed code | `D3B6AC3D` |
| C | D plus a 300-tick busy wait at the start of every conversion | `D3B6AC3D` |
| A | the digest committing pending writes first (tried, not kept) | `D3B6AC3D` |
| B | A plus the same wait | `D3B6AC3D` |

Every run ended with work RAM `09530CF6` after 21,180 frames. The wait
(about 9% of a frame per conversion) leaves the unpaced sequence unchanged,
so the committed digest needs no change. The commit-first digest (A, B)
agrees, as it should when the commit has already happened, and was not
kept.

## Reading `VSEQ` without a capture

Unpaced runs capture every frame: the four captures reached about 19 GB
each and filled the disk, so no report screen survived. The digest is in
the save state Mednafen writes on exit. `tools/saturn/bench_vseq.py STATE
FRAMES WRAM` finds the report's result (`bench_result_t`: frame count, work
RAM digest, video digest) in High WRAM, whose 16-bit words the state keeps
little-endian, and prints the video digest. Tests:
`tests/unit/test_bench_vseq.py`.

## How to check a conversion change

1. Build an unpaced `BENCH_VERIFY=1` image of the route before and after the
   change (no `BENCH_PACED`).
2. Run each with `NO_CAPTURE=1 FAST=1 FAST_DIV=2
   MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full -autosave 1'
   tools/saturn/run_bench.sh`.
3. `./invenv.sh python -m tools.saturn.bench_vseq RUN/mcs/*.mca FRAMES WRAM`
   on both: the digests must match.

The Stage 1 route never uses per-line scroll (EXP-0078), so a change to the
line scroll code needs a route that does, such as the whole `air` route.

## Remaining uncertainty

- Only the Stage 1 route was tested for timing independence.
- `VSEQ` covers the shown maps, the line scroll tables, the colors and the
  sprite command list in High WRAM (normalized to the first tile store), not
  the VDP1 command table in VDP1 VRAM.
