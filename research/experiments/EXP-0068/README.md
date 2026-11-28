# EXP-0068 — A whole-game translation profile (Part B2)

2026-11-28, parent revision `ad8ad0b`. EXP-0067 found that the second
game's Stages 2–8 run at 17.5–87% speed in Mednafen because their 68000
code is mostly interpreted: the translation profile came from Stage 1
routes only. This experiment builds the profile from the three whole-game
bot routes and measures the whole game again.

## Hypothesis

Profiling the whole game puts the 9,000-instruction budget on the code the
later stages run, so their interpreted instructions fall to Stage 1's level
and their speed rises to near Stage 1's.

## Profile (Confirmed, Host)

[profile.sh](profile.sh) traces each whole-game route
([route-all-brawl.txt](route-all-brawl.txt),
[route-all-air.txt](route-all-air.txt),
[route-all-grapple.txt](route-all-grapple.txt); EXP-0067, life held) from
the first frame to the last with an `MDRT_TRACE_HOOK` runner and the
natives. `tools.m68k.profile_entries` counts the block entries, skipping
the frame-wait loops. The script sums the three routes and appends the
previous profile's entries that no route reached, at weight 0. 6,940
entries were reached, 4,425 of them new, and 423 old entries are kept at
weight 0. All three traces took 4 minutes 18 s on 12 cores.

Executed 68000 instructions covered by the translated blocks, weighted by
the profile (462,081,399 instructions over the three routes):

| Budget | Old profile | Whole-game profile |
| ---: | ---: | ---: |
| 5,000 | | 97.87% |
| 7,000 | | 98.39% |
| 9,000 | 66.17% | 98.60% |
| 15,000 | | 98.75% |
| every reachable block (25,638) | | 98.76% |

At 9,000 instructions the interpreted remainder falls from 156 million
instructions to 6.4 million, 24 times fewer. Most of what is left never
translates at any budget. It is the original code behind natives that
decline (`$003162` background scroll 3.0 million, the `$00B4CC` handlers,
`$0076DE`, `$010AF0`, the `$0052B4` grab search): B4's work.

## Change

- `saturn/port/sor2_aot_profile_natives.txt`: the whole-game profile.
- `saturn/port/build.sh`: the second game keeps 4,000 instructions hot
  instead of 3,000. With 3,000 the cold 6,000 overflow the 512 KiB at
  `0x00280000` ("cold translated code overflows its Low WRAM"), because the
  later stages' code translates larger. 4,000 and 4,500 both fit. 4,000
  leaves more High WRAM for natives.
- `tools/mdrt/sor2_parity.sh`: `ROUTE_FILE`, `HOLD_LIFE=1`, `AOT_PROFILE` and
  `PPM_EVERY`, so parity covers whole-game routes. At one picture a frame a
  whole-game route would write about 36 GB.
- `tools/saturn/sor2_route_prep.py`: the host check run translates 9,000
  instructions, as the images do, so its `host.stats` match them.

High WRAM end: Stage 1 `brawl` image `0x060D8C40`, whole-game images
`0x060E5440`–`0x060E7440`, default benchmark `0x060D43F0`, free play
`0x060D6440` (limit `0x060F8000`).

## Parity (Confirmed, Host)

`NATIVES=1 AOT_MAX_INSNS=9000` with the whole-game profile:
- EXP-0042's route: `PARITY OK` in exact, bulk and transfer timing, and
  `NATIVE PARITY OK` in exact timing (17 excused frames; 36 with the old
  profile, EXP-0066).
- Each whole-game route, transfer timing, life held, one picture in 600:
  `PARITY OK` (interpreter and translated code give the same CPU trace,
  work RAM trace and pictures; `brawl` 925,961,066 instructions).

The route check tables do not change: a re-prepared route gives the same
`check.inc` and final work RAM digest.

## Results (Confirmed, Saturn emulator)

Mednafen 1.32.1, `-ss.dbg_cem full -ss.cart extram4`, `BENCH_FRAMES=1`
images, 4,000 hot. Every route ends with the host's final work RAM
(`09530CF6` for Stage 1, `9D3173AD`, `A26E02BF`, `168EDD63` for the whole
game).

Speed per stage, EXP-0067's image → this one (mean step + conversion
ticks):

| Window | `brawl` | `air` | `grapple` |
| --- | ---: | ---: | ---: |
| Boot + Stage 1 | 96.2 → 96.5% (3,155) | 96.4 → 97.1% (3,146) | 96.4 → 97.0% (3,130) |
| Stage 2 | 42.9 → 88.6% (3,746) | 86.7 → 97.1% (3,318) | 45.3 → 90.0% (3,651) |
| Stage 3 | 29.8 → 86.4% (3,780) | 37.4 → 91.0% (3,729) | 24.8 → 88.6% (3,769) |
| Stage 4 | 76.2 → 94.6% (3,409) | 58.1 → 97.0% (3,366) | 18.0 → 85.4% (4,065) |
| Stage 5 | 30.4 → 91.8% (3,596) | 54.7 → 93.7% (3,154) | 60.1 → 95.0% (3,485) |
| Stage 6 | 41.8 → 90.1% (3,655) | 43.6 → 91.2% (3,716) | 60.7 → 96.1% (3,490) |
| Stage 7 | 51.0 → 91.8% (3,631) | 17.5 → 82.1% (4,228) | 84.0 → 98.3% (3,187) |
| Stage 8 + ending | 77.8 → 94.7% (3,448) | 38.2 → 92.7% (3,582) | 86.8 → 99.7% (3,124) |

Refreshes used: `brawl` 351,591 → 180,368, `air` 434,436 → 189,042,
`grapple` 422,779 → 183,643. Refreshes lost in slowdown episodes: about
190,000–266,000 → 21,082–22,834 a route. The hypothesis holds. Stage 1's
`brawl` route alone:

| Frames | EXP-0067 | This |
| --- | ---: | ---: |
| 1–1,860 (boot) | 87.7% (2,263) | 87.3% (2,419) |
| 1,861–3,300 | 97.0% (3,188) | 97.3% (3,158) |
| 3,301–5,220 | 95.1% (3,450) | 96.2% (3,387) |
| 5,221–6,600 | 96.0% (3,384) | 96.1% (3,376) |
| 6,601–11,940 | 98.8% (3,208) | 99.3% (3,153) |
| 11,941–14,160 | 95.5% (3,398) | 96.9% (3,310) |
| 14,161–18,540 | 97.0% (3,210) | 97.5% (3,122) |
| 18,541–21,180 | 90.1% (3,332) | 90.3% (3,292) |

Boot is 156 ticks a frame slower: its code now weighs less in the profile.

## What is left: the interpreter's step costs 2,000 cycles (Confirmed, model)

Each whole-game route's Saturn step time, frame by frame (every third
frame after frame 2,000, about 55,000 frames), fitted by least squares to
the host's per-frame counts from the same build (`host.stats`):

| Event | `brawl` | `grapple` |
| --- | ---: | ---: |
| translated instruction | 17 cycles | 21 |
| interpreted instruction | 2,345 cycles | 2,062 |
| native call with its work | 391 | 376 |
| call-interpreted instruction (inside a native) | 922 | 889 |
| VDP data port write | 379 | 380 |
| DMA byte | 16 | 21 |

R² is 0.82 for both routes. The routes now average about 30 interpreted
instructions a frame (about 500 ticks), and the heaviest stretches run
130–150 of them next to 2,000–3,900 translated instructions (`brawl` frame
51,641: 148 interpreted, 3,851 translated, 9,639 step ticks; `grapple`
68,763: 144, 3,918, 10,053). An interpreted instruction costs about 100
times a translated one. That is far more than decoding and executing one
instruction should cost, so most of it must be the dispatch around each
step in transfer timing. B5 is next.

## Reproduction

```sh
e=local/mdrt/exp68
research/experiments/EXP-0068/profile.sh saturn/port/sor2_aot_profile_natives.txt "$e/whole.profile" \
    research/experiments/EXP-0068/route-all-brawl.txt research/experiments/EXP-0068/route-all-air.txt \
    research/experiments/EXP-0068/route-all-grapple.txt   # run on the previous profile
for t in exact bulk transfer; do
    NATIVES=1 TIMING=$t AOT_MAX_INSNS=9000 tools/mdrt/sor2_parity.sh "$e/parity-$t"
done
NATIVES=1 TIMING=transfer AOT_MAX_INSNS=9000 HOLD_LIFE=1 PPM_EVERY=600 \
    ROUTE_FILE=research/experiments/EXP-0068/route-all-brawl.txt tools/mdrt/sor2_parity.sh "$e/parity-all-brawl"
# images and runs as EXP-0067's Reproduction (defaults now give this profile and 4,000 hot)
```

## Remaining uncertainty

- The cost model is linear in the host's counts. It attributes cost, but
  does not show where inside the interpreter step the 2,000 cycles go. A
  sampled Stage 2 stretch is running to show that.
- 4,000 hot was chosen for room, not measured against 4,500.
- Boot slowed by 156 ticks a frame. The boot window is not gameplay, but
  its 21,000-tick logo frame remains.
