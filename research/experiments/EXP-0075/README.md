# EXP-0075 — The Z80 bus request without a call when the DAC model has nothing due

2026-11-29, parent revision `0d253d0` (EXP-0073 and EXP-0074). After
EXP-0073 the largest sound item left was the DAC model's hook on the Z80 bus
request (`md_system_set_busreq` → `md_dac_bus` → `flag_sync`), about 3.4%
of `air` Stage 7 with `cursor_peek`. **Result: every whole-game window
62–87 ticks faster; emulation unchanged.**

## What the hook does (Confirmed, Host)

A copy of `md_dac.c` with counters, linked into `run_mdrt` and played over
the whole `air` route (`--natives sor2 --hold-life --timing transfer`, no
test point table, so its totals differ slightly from the parity runs'):

| Event | Total | A frame |
| --- | ---: | ---: |
| bus requests (take) | 3,519,632 | 20.2 |
| `flag_sync` calls | 3,701,650 | 21.3 |
| … that walk a voice | 37,687 | 0.2 |
| writes walked (`cursor_take`) | 365,860 | 2.1 |
| takes with nothing due | 3,473,066 | 19.9 (98.7%) |
| releases with no flag change pending and no voice | 2,057,407 | 11.8 (58%) |
| sample plays from Z80 RAM | 0 | |
| plays from the cartridge (with a span) | 3,692 (3,626) | |

Since EXP-0069 a cartridge play ends in one step, so the walk itself is
gone: almost every take finds nothing due by its time, and a release only
moves pending times on. What remains is the calls: the bus's decode,
`md_system_set_busreq`, `md_dac_bus` and `flag_sync`, each with 64-bit
time arithmetic, about 40 times a frame.

## Change

- `src/mdrt/md_dac.h`: `md_dac_bus_quick` does `md_dac_bus`'s work in
  place when it needs no call: a release (the pending flag change and the
  voice's times move on by the time held), or a take when no flag change is
  pending at or before `now` and there is no voice to walk or end (exactly
  the cases where `flag_sync` changes nothing). Otherwise it returns false
  with nothing changed. `md_dac_bus` uses it, then `flag_sync` for a take
  that has work due.
- `src/mdrt/md_bus.h`: `md_system_set_busreq_quick`, inline, the same for
  the bus request (`MD_SYSTEM_FRAME_MCLK`, checked against `md_bus.c`'s
  frame length by a static assertion). `md_system_set_busreq_at` uses it.
- `src/native/sor2/sor2_snd.h`: `snd_bus_hold` and `snd_bus_release` call
  `md_system_set_busreq_quick` with the frame time they already have and go
  through the bus's handler only when it returns false. Being inline, it
  keeps the natives linkable without `md_bus.c` (replay and natbench tools).

## Correctness (Confirmed, Host)

As EXP-0073: `tools/mdrt/sor2_parity.sh` in transfer timing with natives on
EXP-0042's route and the three whole-game routes, each against EXP-0072's
digests: `PARITY OK`, every digest file identical. pytest: 299 passed.

## Results (Confirmed, Saturn emulator)

Mednafen 1.32.1, full cache, the four route images. Every route ends with
the host's final work RAM (`09530CF6`, `9D3173AD`, `A26E02BF`,
`168EDD63`). Whole-game window means against EXP-0073:

| Window | `brawl` | `air` | `grapple` |
| --- | ---: | ---: | ---: |
| Boot + Stage 1 | 2,713 → 2,646 | 2,704 → 2,636 | 2,671 → 2,609 |
| Stage 2 | 3,123 → 3,036 | 2,781 → 2,700 | 3,032 → 2,949 |
| Stage 3 | 2,979 → 2,906 | 3,153 → 3,066 | 2,927 → 2,854 |
| Stage 4 | 2,796 → 2,720 | 2,881 → 2,809 | 2,956 → 2,881 |
| Stage 5 | 2,962 → 2,894 | 2,653 → 2,586 | 2,878 → 2,805 |
| Stage 6 | 3,059 → 2,977 | 3,053 → 2,983 | 2,913 → 2,837 |
| Stage 7 | 3,052 → 2,969 | 3,154 → 3,072 | 2,664 → 2,591 |
| Stage 8 + ending | 2,833 → 2,760 | 2,873 → 2,794 | 2,623 → 2,550 |

Refreshes lost in slowdown: 10,939 / 11,274 / 9,911 → 9,808 / 9,935 /
8,676. Stage 1 route, the seven windows after boot: 2,718 2,938 2,874
2,718 2,822 2,673 2,709 → 2,648 2,867 2,796 2,640 2,742 2,593 2,636
(1,567 refreshes lost). The worst whole-game window is `air` Stage 7 at
3,072; six of the 24 run at 100% or more.

The gain (about 2.6%) is close to the hook's sampled share. A sample of the
new image over the same Stage 7 frames (`BENCH_SAMPLE_FROM=135000
BENCH_SAMPLE_TO=145000`) has 868,646 busy samples against EXP-0072's
920,258 (EXP-0073 and this change together), and `flag_sync` and
`cursor_peek` no longer appear among the top functions;
`md_system_set_busreq` (the game's own bus requests through the bus) is
0.67%.

## Reproduction

```sh
e=local/mdrt/exp75
NATIVES=1 TIMING=transfer AOT_MAX_INSNS=9000 AOT_HOT_INSNS=3000 \
    tools/mdrt/sor2_parity.sh $e/p-transfer local/mdrt/exp72/parity/transfer/digests.txt
# images, runs and window ends as EXP-0073's Reproduction
```
