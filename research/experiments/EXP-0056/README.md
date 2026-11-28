# EXP-0056 — Profile coverage for off-route SoR2 alley combat

2026-11-27, parent revision `9dbc5d1`. [EXP-0053](../EXP-0053/README.md)
observed severe slowdown by Jack on physical Saturn. This experiment isolates
profile coverage in an alley fight before Jack. Increasing coverage at the
same 6,000-instruction budget should reduce interpreter work and lower
Saturn step time. The two builds differ only in the selected profile.

## Inputs and reproduction

- SoR2 USA, ROM SHA-256
  `4a314edbfee92282850fe95c4c764921916efd9d3c2277fdec2581279b1369b1`.
  Cold NTSC-U boot, pad 1 set before stepping the first guest frame of each
  span. Frames start at 1. The first 9,000 frames replay EXP-0048. Frames
  9,001–9,600 add left and vertical movement, diagonals, an A special,
  jumps and mixed attacks. Host checkpoint pictures show Axel in the alley
  with several enemies and confirm the special and a jump. The route
  ends in that fight before Jack.
- Host tools use Apple Clang 21.0.0 (`clang-2100.3.34.2`) and Python 3.13.13
  through `invenv.sh`. The pinned Saturn toolchain is
  [Yaul 1.0.0 and GCC 11.2.0](../../../docs/saturn-build.md).
- Saturn measurement uses stock arm64 Mednafen 1.32.1 (Homebrew
  `1.32.1_1`, SHA-256
  `bd425e50439cfd332ab30d06a440957828806668e3306f287c13c52926f2d73e`),
  quiet profile, NA NTSC, 4 MiB cartridge, full SH-2 cache, master only,
  `FAST=1` with host sound off and throttling disabled. The port's SCSP
  processing remains enabled. FRT /128 budget is 3,507 ticks/frame.

Run from the repository root.

```sh
exp=local/mdrt/exp56
mkdir -p "$exp"
git show 9dbc5d1:saturn/port/sor2_aot_profile_natives.txt > "$exp/baseline.profile"
research/experiments/EXP-0056/prepare.sh "$exp/replay" "$exp/baseline.profile"

for label in base candidate; do
    profile=$exp/baseline.profile
    if [ "$label" = candidate ]; then
        profile=$exp/replay/candidate.profile
    fi
    GAME=sor2 PORT_BENCH=1 BENCH_PACED=1 BENCH_CHECK=1 TIMING=transfer \
        PORT_SSHOFF=1 NATIVES=1 AOT_MAX_INSNS=6000 AOT_PROFILE="$profile" \
        BENCH_ROUTE_INC="$exp/replay/route.inc" \
        BENCH_CHECK_INC="$exp/replay/base-check.inc" \
        saturn/port/build.sh > "$exp/$label.build" 2>&1
    build=$(sed -n '1s/^Build directory: //p' "$exp/$label.build")
    FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full' \
        tools/saturn/run_bench.sh "$build" "$exp/raw" "$label" 210
done
```

`prepare.sh` traces frames 9,001–9,600 in the native-enabled interpreter.
It adds entry weights to the baseline, keeps its zero-weight fallback
entries, then sorts by combined weight and address. Each profile also
supplies its build's transfer-mode test points. The host runs use the
same generated pad spans as the Saturn builds. Final screens and logs
are under the ignored `local/mdrt/exp56/`.

## Host results

**Confirmed, Host.** The tail trace exposed 47 entries absent from the base
profile. At 6,000 translated instructions, the selected blocks went from
1,717 to 1,742. Interpreter instructions per guest frame averaged
29.27 → 20.00 in the main loop and 9.01 → 4.46 in calls from native code
during the new 600-frame window. Native declines totaled 1,512 on each
run. The first 9,000 frames differed by 28 main-loop interpreter
instructions in total, with equal counts within calls from native code.

The full per-frame WRAM traces matched (SHA-256
`b04085adfe6144663cd5ce3a730be3789a9a63de6b2f5d8ff6d4a288c942e45a`).
Both runs ended without a fault, with 59,927,149 guest instructions,
1,228,747,939 guest cycles, and VDP-memory digest `B2F699AB`. A repeat
with the checked-in preparation command reproduced the profile, check
table and frame-stat files. The ordinary host suite passed all 278 tests.
`NATIVES=1 tools/mdrt/sor2_parity.sh` passed on the standard 9,300-frame
route in exact, bulk and transfer timing with the expanded profile.
Building the default 9,000-frame benchmark through the same build script
with the base profile reproduced the `9dbc5d1` BIN byte for byte (SHA-256
`87b6cb835182e95d5d6cc971d17be35c0bfa18021e235932b48c447e68d7716e`).

## Saturn timing

**Confirmed, Saturn emulator.** Both images completed 9,600 frames and
reported `CHECKS 960 ALL OK`, WRAM `C4EE6C7A`, VDP2 maps `4F7EADB3`,
`TILES BAD 0`, and `CACHE BAD 0`. The guest instruction and cycle totals
matched the host. Two full runs per image produced pixel-identical reports.

| Guest frames | Base step / max / convert / VBlanks | Expanded step / max / convert / VBlanks |
| --- | ---: | ---: |
| 1–2,400 | 2119 / 21418 / 81 / 2648 | 2122 / 21420 / 80 / 2649 |
| 2,401–3,000 | 2623 / 5734 / 296 / 600 | 2625 / 5718 / 294 / 600 |
| 3,001–6,600 | 2220 / 7081 / 116 / 3600 | 2222 / 7049 / 115 / 3599 |
| 6,601–8,400 | 2331 / 7306 / 165 / 1800 | 2338 / 7271 / 164 / 1799 |
| 8,401–9,000 | 2542 / 4305 / 200 / 600 | 2542 / 4298 / 198 / 601 |
| 9,001–9,600 | 2753 / 5125 / 236 / 600 | 2587 / 4643 / 231 / 600 |

The added alley fight saved 166 step ticks/frame (6.0%) and 482 peak step
ticks (9.4%). Both profiles already met the 600-VBlank target on this window.
The largest mean step cost increase on the existing benchmark was 7
ticks/frame (0.3%). The expanded build adds 4 KiB to the High WRAM end
and fits the existing limit.

| Image | `.text` bytes | High WRAM end | MODE1/2352 BIN SHA-256 |
| --- | ---: | --- | --- |
| Base | 638,576 | `0x060DF050` | `2bffc3dbf0c93bd1e27b2fee101b423bba77405d182299c832c64a10911fb800` |
| Expanded | 642,288 | `0x060E0050` | `ff819fbd8ecf9d141cded9d03fd66a022b90baef4f6ff42b00b383d0195a3357` |

The expanded profile is the new `NATIVES=1` default for SoR2. Rebuilding the
extended route through that default reproduced the expanded BIN byte for
byte. The benchmark isolates some player hand-backs during alley combat.
The speed of Jack's encounter and the gain on physical Saturn remain open.
