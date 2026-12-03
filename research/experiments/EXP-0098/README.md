# EXP-0098 — Renderer phase 1: the per-frame tables go to snapshots

2026-12-02, phase 1 of the SoR2 Saturn-native renderer
(`docs/superpowers/specs/2026-12-02-sor2-saturn-renderer-design.md`, plan
`docs/superpowers/plans/2026-12-02-sor2-renderer-phases-0-1.md`).

**Result: with `RENDER=native` the emulated VDP hands the sprite table, line
scroll and column scroll transfers to the port's own copies instead of its
memory, and the conversion reads them there. The video output is the same
as the emulated path's on the `air` route (VSEQ `ED5B4A19` both, folding
every frame's sprite commands, colors, maps and line scroll; the scroll
registers equal at all 174 sampled frames), the game run is the same (work RAM `100CB2FD`), and 68000 timing is
untouched. Hitches in play 6.1 → 4.3 a minute; the sway fight 3,076 →
2,909 ticks a frame and 151 → 52 lost refreshes; its crowded stretch 3,430
→ 3,234 ticks a frame, 142 → 46 lost.**

## Changes

- `src/mdrt/md_vdp.[ch]`: the take hook (`md_vdp_t.take`, NULL by
  default): offered each contiguous run of a 68000 DMA from work RAM to
  VRAM, a non-wrapping work RAM DMA to VSRAM, and each data port word to
  VRAM or VSRAM (both data port paths). Taken bytes are not stored;
  registers, addresses and DMA timing end as without the hook. Four tests.
- `saturn/port/sor2_tables.[ch]`: the claimant — sprite table (register 5;
  640 or 512 bytes), line scroll table (register 13; 1 KiB), all of VSRAM,
  by the registers at each call; a run overlapping a claim keeps the
  overlap and is declined. Six host tests (`tests/c/test_sor2_tables.c`).
- `saturn/port/saturn_video.c`, `main.c`, `Makefile`, `build.sh`:
  `RENDER=native|emulated` (default `emulated`); under native the hook is
  set after each system init and the conversion reads `sor2_tables`
  (`sat_word`, `hs_word`, `vs_word`; the sprite and line scroll update
  decisions use the snapshots' changed flags).
- The video digest (`saturn_video_frame_digest`): commands are copied to
  words with `memcpy`. Its store normalization wrote `cmd.cmd_srca` and
  then read the struct through `uint32_t` pointers, a dead store under
  strict aliasing that the compiler dropped: VSEQ depended on which VDP1
  tile store each frame used, in every build since EXP-0079's claim. VSEQ
  values before this experiment do not compare with later ones.
- `BENCH_VERIFY` keeps the running digest and its three parts every 1,000
  frames after a marker (`marks.py` compares two states); `BENCH_STOP_FRAME`
  holds after the frame's digest.

## Why native was digest-different, and is not (Confirmed, Saturn emulator)

First unpaced `BENCH_VERIFY` runs: VSEQ `0D5B4A19` (emulated) and
`8D5B4A19` (native), differing in bit 31 only. The 1,000-frame marks
differed from frame 2,000 on, only in bits 29–31; the parts showed colors
and maps equal everywhere and the sprite commands differing. Both renders
held at frame 2,000 (`hold.sh`, `cmds_diff.py`): the same 22 commands, the
emulated list in tile store 0, the native in store 1 (character address
`0x2948` against `0x4948`), identical once the store is taken out — but
the native image's own digest equalled the list's digest without the
store taken out. The store differs because the claimed tables no longer
mark guest VRAM tiles dirty, so the native path switches VDP1 tile stores
less often. With the digest fixed: VSEQ `ED5B4A19` for both, all 174 marks
of all three parts equal.

## Final review (whole-branch, fresh reviewer)

No critical findings. Two important ones, fixed:

- Vertical scroll was not covered by the digest (`saturn_video_digest`
  has maps and line scroll, not the scroll registers that VSRAM feeds), and
  the VSRAM data port take path had no test. A fourth digest part (kept out
  of VSEQ) records the scroll register values; `test_take_vsram_data_port_word`.
  Rerun: VSEQ `ED5B4A19` both, and every one of the 174 marks equal for
  sprite commands, colors, maps and line scroll, and scroll registers (the
  first three are in VSEQ every frame; the scroll registers are compared at
  the marks, 11 of them in the sway fight).
- `md_vdp_reset` dropped the take hook and census; it keeps them now
  (`test_reset_keeps_take_and_census`, failed first).

Minor findings deferred (the ledger and the phase 2 plan): snapshots do not
reload when register 5 or 13 moves; ROM DMA on the fast path is not
offered; `vs_changed` unused; the census's x = 0 test misses sprites
entering from the top edge and its claims hold for the three routes only;
`--ppm-all-sprites` also changes `--frame-hash`; `RENDER` is not
validated; the hook's per-word cost could be pre-filtered.

## Checks

- Host (Confirmed): `PARITY OK` exact (`NATIVE PARITY OK`), bulk, transfer,
  three whole-game routes, with the hook in `md_vdp.c`; pytest 327.
- Saturn emulator (Confirmed): both renders ran `air` with work RAM checks
  every 60 frames, final `100CB2FD`, unpaced (`verify.sh`) and paced
  (`measure.sh`).
- Pictures: the plan's 17 native captures are replaced by the digest
  equality, which covers every frame's sprite commands, colors, maps and
  line scroll tables (ruling in the plan's ledger); the emulated baseline
  pictures are EXP-0097's.

## Runs (Confirmed, Saturn emulator)

Mednafen 1.32.1 full cache, `air`, paced, checks from
`local/exp93/prep-runners`, both images of the same tree:

| Render | BIN | Refreshes | Mean step + conv | Repeated in play | Hitches a minute |
| --- | --- | ---: | ---: | ---: | ---: |
| emulated | `fc53d65f…` | 174,869 | 2,504 (2,283 + 221) | 295 | 6.1 |
| native | `0c51b3bf…` | 174,818 | 2,470 (2,286 + 184) | 210 | 4.3 |

By area (`local/exp98/areas.txt`): the sway fight `0004/0008` 3,076, 151 →
2,909, 52; its crowded stretch 3,430 (conversion 438) → 3,234 (343), 142 →
46 lost refreshes. Other large areas within ±40 ticks; `0004/0002` and
`0002/000C` gained 2 and 6 lost refreshes.

The emulated image is 26 ticks a frame slower than EXP-0096's last run
(2,478, 5.2 hitches a minute) on the same route; the tree differs by the
take and census pointer tests in the VDP's write paths and the
conversion's word readers. Not yet measured apart (`docs/known_unknowns.md`).

## Reproduction

```sh
e=research/experiments/EXP-0098
$e/verify.sh emulated; $e/verify.sh native        # unpaced BENCH_VERIFY, prints VSEQ
./invenv.sh python $e/marks.py local/exp98/raw/verify-emulated.*/mcs/*.mca local/exp98/raw/verify-native.*/mcs/*.mca
$e/hold.sh emulated 2000; $e/hold.sh native 2000
./invenv.sh python $e/cmds_diff.py local/exp98/hold-emulated-2000 local/exp98/hold-native-2000
RENDER=emulated $e/measure.sh emulated; RENDER=native $e/measure.sh native
S() { ls $1/mcs/*.mca; }
./invenv.sh python research/experiments/EXP-0091/scoreboard.py "emulated=$(S local/exp98/raw/emulated.*)" "native=$(S local/exp98/raw/native.*)"
```
