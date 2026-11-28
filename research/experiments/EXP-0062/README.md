# EXP-0062 — Coverage bot: Stage 1 played three ways, checked and timed

2026-11-28, parent revision `1f1037a`. Part A of the
[speed and quality plan](../../../docs/superpowers/specs/2026-11-28-sor2-speed-and-quality-plan.md):
find faults, divergence and slow play automatically instead of by console
playtesting.

## Tools

- `tools/mdrt/bot_server.c`: one runtime kept in memory, driven by line
  commands; `try` forks a child that runs a continuation from the current
  state and writes its work RAM and fault status. `--hold-life` (host-only)
  sets player 1's life (`$FFEF80`) back to 104 after each frame while the
  object is in use and the life is 1–103. Replaying EXP-0057's 14,160-frame
  route through it (no hold) gives work RAM identical to `run_mdrt`.
- `tools/mdrt/sor2_bot.py`: from the current state it tries every
  two-chunk continuation of a play style's 60-frame chunks (16 chunks, 256
  forks a step), ranks the results by stage, section, spawn record, then X,
  enemy life (boss bars included) and the player's life and lives, runs the
  best first chunk, and breaks ties at random after eight steps without
  progress. Faulting candidates are saved as reproducer routes. Styles:
  `brawl` (combos, mashes, jump kicks, specials, Grand Upper), `air` (jump
  attacks, back attack), `grapple` (grabs, throws, forward special); all
  also walk in every direction and wait. About 0.17 s a step on this Mac.
- `tools/saturn/sor2_route_prep.py`: a bot route as a Saturn benchmark:
  the route include (with `#define BENCH_HOLD_LIFE`, which
  `saturn/port/main.c` now honours in the benchmark loop at the same point
  as `run_mdrt --hold-life`), one window per stage section (at most eight),
  and work RAM checks from the translated host run.
- `run_mdrt --hold-life`; `native_parity.sh` `HOLD_LIFE=1`;
  `replay.sh` `REPLAY_FIRST_FRAME=N` (capture only from frame N on).
- Fault reports name the native routine a fault happened in: `cpu->
  fault_native` (the innermost native called by the hook, translated code or
  `nat_jsr`), printed by `run_mdrt`, the bot server and the free-play fault
  screen (`NATIVE`).

## Stage 1

**Confirmed, Host.** All three styles cleared Stage 1 into Stage 2 with
seed 1 and life held: `brawl` in 21,180 frames, `air` 23,820, `grapple`
18,660 ([route-brawl.txt](route-brawl.txt), [route-air.txt](route-air.txt),
[route-grapple.txt](route-grapple.txt)). No candidate faulted in about
80,000 forked tries per style, so the EXP-0059 and EXP-0060 fixes hold
wherever the bot went.

`native_parity.sh` (exact timing, `HOLD_LIFE=1`): `grapple` passes
(`NATIVE PARITY OK`, 67 excused frames). `brawl` and `air` diverge for good
at frames 3,783 and 4,119: the sound write sequence first, then work RAM
(sprite buffer X off by one; object frame timers `+$17`, effect sprite
counters `+$6C/+$6D` and positions one tick apart). In `brawl` this is right
after a Grand Upper and a special. Every native call in frames 3,780–3,783
replays exactly against the original (all calls of 24 natives captured with
`REPLAY_FIRST_FRAME=3780`; all calls of the runners, player, object pass and
sound driver up to frame 3,783), and both runs take one interrupt a frame.
**Hypothesis:** a time-dependent read (a Z80 status flag or YM status) made
by native code at a different emulated time than the original's; the
`$A01FF6` work of EXP-0061 changes the same reads, so the diagnosis resumes
after it.

## Saturn timing

**Confirmed, Saturn emulator** (Mednafen 1.32.1, quiet profile, NA NTSC,
4 MiB cartridge, full SH-2 cache, master only, `FAST=1`, default profile).
Each image ran its whole route with all checks passing (`brawl` 2,118,
`air` 2,382, `grapple` 1,866; `TILES BAD 0`, `CACHE BAD 0`). Step +
conversion ticks per frame and speed (frames / refreshes) per window after
boot:

| `brawl` frames | ticks | speed | `air` frames | ticks | speed | `grapple` frames | ticks | speed |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1,440 | 2,887 | 99.2% | 3,540 | 3,290 | 94.5% | 1,260 | 2,880 | 100% |
| 1,920 | 3,391 | 93.8% | 1,800 | 3,158 | 97.1% | 1,740 | 3,362 | 96.5% |
| 1,380 | 3,133 | 99.4% | 6,780 | 2,897 | 99.9% | 1,560 | 3,203 | 98.4% |
| 5,340 | 2,979 | 99.8% | 3,060 | 3,204 | 94.6% | 3,600 | 2,989 | 99.3% |
| 2,220 | 3,177 | 98.3% | 3,240 | 3,386 | 94.0% | 2,880 | 3,033 | 97.3% |
| 4,380 | 3,143 | 96.9% | 3,480 | 3,032 | 97.5% | 2,880 | 3,219 | 93.3% |
| 2,640 | 3,028 | 95.8% | 60 | 1,396 | 100% | 2,880 | 2,902 | 97.7% |

The bot fights more enemies at once than the scripted routes did, and
under that play Stage 1 runs at 93–100% in Mednafen. With the console's
2% slower step and 1.3–1.6 times slower conversion (EXP-0058, EXP-0059),
several windows would be below full speed on the console. This is the
baseline for Part B.

| Image | High WRAM end | MODE1/2352 BIN SHA-256 |
| --- | --- | --- |
| `brawl` | `0x060F46F0` | `09141ffe790ffd97c2a5daa1414f9fb245edeb1906ddedf1ecd807d0a53ae208` |
| `air` | `0x060F46F0` | `4e32b6ce598dc330a299e22e141dbf9d873550f0447f99e2dbef94cf66bd4259` |
| `grapple` | `0x060F36F0` | `de24e4b0503db1543fb211e7d728817b85e415e8fa5feb1229036a4fe768d556` |

## Reproduction

```sh
e=local/mdrt/exp62
clang -std=c11 -Wall -Wextra -Werror -O2 -D_POSIX_C_SOURCE=200809L -Isrc/mdrt -DMDRT_NATIVE_SOR2 \
    tools/mdrt/bot_server.c src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c \
    src/mdrt/md_dac.c src/native/sor2/*.c -o "$e/bot_server"
for s in brawl air grapple; do
    ./invenv.sh python -m tools.mdrt.sor2_bot "$e/bot_server" local/inputs/streets-of-rage-2-usa.md \
        "$e/s1-$s" --style "$s" --seed 1 --frames 60000 --stages 1
    ./invenv.sh python -m tools.saturn.sor2_route_prep "$e/s1-$s" "$e/prep-$s"
    HOLD_LIFE=1 ROUTE="$(cat "$e/s1-$s/route.txt")" tools/mdrt/native_parity.sh "$e/np-$s"
done
```

Saturn images: `saturn/port/build.sh` with `GAME=sor2 PORT_BENCH=1
BENCH_PACED=1 BENCH_CHECK=1 TIMING=transfer PORT_SSHOFF=1 NATIVES=1`,
`BENCH_ROUTE_INC` and `BENCH_CHECK_INC` from the prep folder; run with
`FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full'
tools/saturn/run_bench.sh BUILD RAW LABEL 460`. Gates for the core change
(`fault_native`): SoR2 parity in exact, transfer and bulk; default check
table unchanged; pytest 278.
