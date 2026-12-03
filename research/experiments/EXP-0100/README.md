# EXP-0100 — Toward full speed: spikes, the decompressor, the map queue

2026-12-03, after EXP-0099 (renderer phase 2), working toward Colin's goal
of at most 0.5 lost refreshes a minute in play on `air` (EXP-0091's
scoreboard). Paused by Colin at 1.4; adding display latency (an output
queue) is ruled out (Colin, 2026-12-03: "Latency is a non-starter").

**Result: `air` 3.2 → 1.4 hitches a minute in play, the game run unchanged
(work RAM `100CB2FD`, checks every 60 frames byte-identical to EXP-0093's
prep), video output unchanged where it was equal (VSEQ `ED5B4A19`).**

| Change | Commit | Hitches a minute | Mean ticks |
| --- | --- | ---: | ---: |
| EXP-0099 (phase 2) | `57d6944` | 3.2 | 2,421 |
| Decompressor `$0030C0` native | `c61e3ea` | 2.7 | 2,416 |
| Map queue 192 → 640 | `2a3bd70` | 2.0 | 2,415 |
| Claim window, 32-bit compares | `2a3bd70` | 1.7 | 2,393 |
| Stage `$08` line scroll handler `$003596` | `11c6cf3` | 1.7 | 2,392 |
| Resume point for the decompressor | `eea18a2` | 1.4 | 2,392 |

## Findings (Confirmed, Saturn emulator and host)

- The losses are spikes, not the average: the median losing frame was
  4,767 ticks; a uniform 25% speedup would have removed only half.
- Conversion spikes (~5,100 ticks) were whole-map rebuilds when a 768-byte
  map DMA (384 entries, area `0004/0002`) overflowed the 192-entry queue.
  640 fixed them; 1,536 gained nothing more. The rest are display-on
  rebuilds after loads and data port map bursts.
- Game-step spikes ran the LZ decompressor at `$0030C0` (ROM to `$FFA900`,
  about 30 callers) as translated byte loops. Its native stops before the
  run's end (`m68k_t.run_end`, `nat_body_budget`) and hands the rest to
  the 68000 code at the loop's top, so interrupts land where the original
  takes them (run whole, it broke exact native parity). Most calls exceed
  64,000 cycles and span frames; a resume point (`m68k_native_resume_t`,
  `AOT_NATIVE_RESUME`, translated code only, not in exact timing) lets the
  native go on after each interrupt. It counts the 68000 instructions it
  replaces so interpreter and translated runs stay identical.
- The interpreter-only histogram host must build with the transfer test
  points: without them its game drifts from the route the Saturn plays
  (the "sway fight" there was stage `$08`, not the real `$04`), which sent
  the `$003596` handler native to the wrong frames (correct, no gain).
- In translated code, simple store loops (the line scroll fillers) are
  already cheap; flag-heavy byte loops (the decompressor) are not.
- Remaining (resume run): 70 lost refreshes, 52 from game-step spikes, 18
  from conversion; by area the sway fight 22, the intro `0000/0000` 10
  (display-on rebuilds and load steps), the rest 1–9 each across 15 areas.
- The pacing replay model (`pace_replay.py`, scaled by its under-count)
  puts a 4-frame output queue near 0.5; ruled out by Colin.

## Tools

`hist.sh` (68000 PCs outside natives over listed frames,
`MDRT_STEP_HIST_FRAMES`), `replay.sh` / `replay-haze.sh`
(`REPLAY_RUN_CYCLES` for the handoff), `state_at.sh`, `sample-spike.sh`,
`measure.sh`.

## Checks

Parity OK everywhere after each change (exact with `NATIVE PARITY OK`,
bulk, transfer, three whole-game routes); pytest 335; replays of
`$0030C0` (25 boot/load and 20 in-play calls, whole and handed off at
3,000 and 20,000 cycles) and `$003162`'s new handler (5 × 32 poked
captures) exact in registers, SR, work RAM and cycles.
