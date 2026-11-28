# EXP-0057 — A deterministic SoR2 route to Jack and the cost of his encounter

2026-11-27, parent revision `cafbce8`. [EXP-0053](../EXP-0053/README.md)
saw severe slowdown by Jack on a physical Saturn, and
[EXP-0056](../EXP-0056/README.md) stopped in the alley before him. This
experiment builds a pad-1 replay from cold boot that reaches Jack, measures
the walk there and his first 600 frames in Mednafen, and checks whether
the same profile-coverage fix as EXP-0056 recovers speed. The two images
differ only in the AOT profile.

## Finding Jack

**Confirmed, Host.** Jack is a named enemy type, not a boss. The name
table at ROM `$1EFC56` (8 bytes per name) has `JACK` in slot 85. Stage 1's
spawn records start at `$1F0DB4`, `$18` bytes each: byte 0 is the enemy
type (`$0C` Jack, `$08` Galsia, `$0A` Donovan, `$12` Signal, `$0E` Barbon),
byte 1 the stage section, word `+$0A` the X position and long `+$12` the
name. Jack's record is `$1F0F34` (section 6, X `$0AF0`), six records
before Barbon's. Work RAM state used below:

| Address | Meaning (from use on this route) |
| --- | --- |
| `$FFFCD2` | long: the current spawn record |
| `$FFFC44` | word: the stage section |
| `$FFEF00` | player 1 object; `+$02` X, `+$80` life, `+$82` lives left (−1 at game over) |
| `$FFF100`–`$FFF600` | enemy objects; Jack's `+$0A & $07FF` is `$0550` (as Barbon's) |

EXP-0056's exploration routes (mashing right, up to 18,440 frames) never
reached him: the replay at frame 16,800 was one record short (`$1F0F1C`),
with the player losing every life and continuing.

## The route

`route_search.py` searches for 60-frame input chunks after EXP-0056's
9,600 frames. Each candidate replays the whole route from boot in the host
runner (`--wram-final`, added to `tools/mdrt/run_mdrt.c` for this) and is
scored from work RAM: spawn record, lives, life, X, enemy life left, and
Jack's life once he is on screen. Beam width 8, 15 chunk types (walks,
punch combos, jump kicks, mashes both ways, a special). Start is left out:
the first search paused the game with it and then stalled. A host run of
14,160 frames takes about 0.2 s, so the search took about 15 minutes.

The result, [route.txt](route.txt) (chunk names in
[route-chunks.txt](route-chunks.txt)), is 14,160 frames: EXP-0056's 9,600
and 76 chunks. After frame 9,600 Axel's life never drops below its 72
of 104 at frame 9,601 and is full from frame 10,012 on; a life is gained
by score. Jack first appears at frame 13,556 (object `$FFF100`);
the HUD names him at 13,920 and he jumps and swings his knife; the route
ends with his life at 44 of 104. Pictures of the encounter are under the
ignored `local/mdrt/exp57/`.

## Inputs and reproduction

- SoR2 USA, ROM SHA-256
  `4a314edbfee92282850fe95c4c764921916efd9d3c2277fdec2581279b1369b1`.
  Cold NTSC-U boot; frames start at 1.
- Host tools: Apple Clang 21.0.0 (`clang-2100.3.34.2`), Python 3.13.13
  through `invenv.sh`. Saturn: [Yaul 1.0.0 and GCC 11.2.0](../../../docs/saturn-build.md).
- Saturn measurement: stock arm64 Mednafen 1.32.1 (Homebrew `1.32.1_1`),
  quiet profile, NA NTSC, 4 MiB cartridge, full SH-2 cache, master only,
  `FAST=1` (host sound off, unthrottled; the port's SCSP processing
  stays on). Budget 3,507 FRT/128 ticks per frame.

From the repository root (the search is optional; `route.txt` is its
output):

```sh
exp=local/mdrt/exp57
mkdir -p "$exp/tmp"
clang -std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt -DMDRT_NATIVE_SOR2 -DNAT_CHECK_ALIGN \
    -DMDRT_PROFILE tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c \
    src/mdrt/md_vdp.c src/mdrt/md_render.c src/mdrt/md_dac.c src/native/sor2/*.c \
    -o "$exp/runner"
cp local/mdrt/exp56/route.txt "$exp/prefix.txt"   # EXP-0056 prepare.sh output
SEARCH_TMP=$PWD/$exp/tmp ./invenv.sh python research/experiments/EXP-0057/route_search.py \
    "$exp/runner" local/inputs/streets-of-rage-2-usa.md "$exp/prefix.txt" "$exp/search.txt" \
    --chunks 150 --beam 8

git show cafbce8:saturn/port/sor2_aot_profile_natives.txt > "$exp/baseline.profile"
research/experiments/EXP-0057/prepare.sh "$exp/replay" "$exp/baseline.profile"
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
        tools/saturn/run_bench.sh "$build" "$exp/raw" "$label" 300
done
```

The profiling image adds `MDRT_PROFILE=1` to the candidate's build line
(run for 320 emulated seconds); its counters cover the last window.

## Host results

**Confirmed, Host.** `prepare.sh` traced frames 9,601–14,160: 503 entry
addresses, 117 of them absent from the base profile. At 6,000 translated
instructions the selected blocks went from 1,742 to 1,789. The full
per-frame work RAM traces and check tables of the two builds matched.
Both ran 82,625,028 guest instructions and 1,812,456,243 cycles, VDP
digest `87D0D938`, no fault, 518,675 native calls and 11,413 declines.

Mean 68000 instructions per frame run outside translated code and natives
(`-DMDRT_PROFILE` frame statistics):

| Frames | Base main loop / calls from natives | Candidate main loop / calls from natives |
| --- | ---: | ---: |
| 1–9,000 (five windows) | 12.5–19.4 / 0.6–3.0 | same |
| 9,001–9,600 (EXP-0056 fight) | 20.0 / 4.5 | 20.0 / 13.5 |
| 9,601–13,560 (to Jack) | 313.4 / 23.8 | 27.4 / 33.4 |
| 13,561–14,160 (Jack) | 203.8 / 36.3 | 29.1 / 41.1 |

The fixed budget moves some blocks out: the EXP-0056 fight's calls from
natives rise from 4.5 to 13.5 interpreted instructions per frame.

With the candidate as the default profile, `NATIVES=1 tools/mdrt/sor2_parity.sh`
passed on the standard 9,300-frame route in exact (`NATIVE PARITY OK`),
transfer and bulk timing, and `NATIVES=1 tools/saturn/sor2_bench_check.sh`
rewrote `bench_check_sor2_transfer_natives.inc` unchanged (final WRAM
`3CE1334A`). Building the route to Jack through the default profile
reproduced the candidate BIN byte for byte.

## Saturn timing

**Confirmed, Saturn emulator.** Both images ran all 14,160 frames:
`CHECKS 1416 ALL OK`, WRAM `73A16D97`, VDP2 maps `204CD674`,
`TILES BAD 0`, `CACHE BAD 0`, and guest totals equal to the host's.
Step ticks per frame (mean / max), conversion ticks per frame, refreshes:

| Frames | Base | Candidate |
| --- | --- | --- |
| 1–2,400 | 2127 / 21439 / 80 / 2648 | 2129 / 22211 / 80 / 2650 |
| 2,401–3,000 | 2631 / 5738 / 294 / 600 | 2631 / 5843 / 294 / 600 |
| 3,001–6,600 | 2228 / 7088 / 115 / 3600 | 2231 / 7258 / 115 / 3600 |
| 6,601–8,400 | 2340 / 7316 / 164 / 1800 | 2343 / 7498 / 165 / 1800 |
| 8,401–9,000 | 2550 / 4319 / 198 / 600 | 2550 / 4389 / 198 / 600 |
| 9,001–9,600 | 2596 / 4652 / 231 / 599 | 2681 / 5052 / 234 / 600 |
| 9,601–13,560 | **6327** / 12652 / 241 / **7725** | **3212** / 8562 / 237 / **4181** |
| 13,561–14,160 | **5258** / 12048 / 244 / **980** | **3380** / 6885 / 242 / **656** |

With the profile EXP-0056 promoted, the walk to Jack runs at about half
speed (3,960 frames in 7,725 refreshes) and Jack's window at 61%. This is
the slowdown EXP-0053 saw on the console, reproduced in the emulator. The
candidate brings them to 95% and 91%; the EXP-0056 fight costs 85 ticks
more per frame and still holds 600 refreshes. The other windows moved by
3 ticks or less.

| Image | `.text` bytes | High WRAM end | MODE1/2352 BIN SHA-256 |
| --- | ---: | --- | --- |
| Base | 642,304 | `0x060E0850` | `1ca0d147a8ac96ce8e8a19efd55a44fe64e42977507d6dac393338b447e78204` |
| Candidate | 654,592 | `0x060E4050` | `0b0484c308f2f1b3ee641b84989decef2806254d47f9de7ef8a9af549d872b6e` |
| Candidate, `MDRT_PROFILE=1` | 656,160 | `0x060E4850` | `4d329cbd949a89612536785e4e2df73996cc6301d0c805bda2dcb8c6bf54dc9c` |

## Where Jack's window goes

**Confirmed, Saturn emulator (profile image; its counters add about 550
ticks a frame here: step 3,931 against 3,380).** Ticks per frame in frames
13,561–14,160 with the candidate profile: `FRAME` 3729, `AOT` 2971
(of which `NATIV` 1823), `STEP` 453 (29 calls), `VDPW` 332, `SOUND` 199,
`SNDW` 56, `IDLE` 74, `DMA` 227 (2 calls), `VDPD` 31. Natives with the
most time: `$00B4CC` 360, `$010AF0` 335, `$00DD8A` 284, `$040000` 232,
`$020BDC` 171, `$040004` 98, `$00191C` 97, `$020D0E` 69, `$0007C8` 29.
Translated code outside natives is about 1,150 ticks, against 564 in
EXP-0052's alley profile.

**Confirmed, Host.** 68000 instructions run in the main loop (natives
excluded), traced per 600-frame window and grouped by routine with
`tools.m68k.hot_routines` (wait loop skipped): 243 per frame in the EXP-0056
fight, 563 in frames 12,961–13,560 and 466 in Jack's window. The new work:

- `$020BDC`, the native object pass, hands itself back at entry 237–308
  times per 600 frames and runs as 68000 code (31–33% of the window's
  instructions). It declines when an object has bit 0 of byte `+$32` set,
  which its callee `$01101A` reads; that path never ran on the old route.
  With the bit set, `$01101A` places the object at `+$34` relative to the
  holder from its animation frame data. On this route the bit was set on
  Donovans and on the player at sampled frames; holding a weapon fits,
  but is not proven (Hypothesis).
- `$003162`, the native background scroll, hands back every frame in
  sections 4 and 6: it covers only the handler at `$003218`.
- `$01101A` itself runs about 2,500 times per 600 frames.

## Conclusions

- The off-route slowdown by Jack is profile coverage first: with the old
  profile the walk to him spends about 300 interpreted instructions a
  frame. The widened profile is the new `NATIVES=1` default for SoR2
  (`saturn/port/sor2_aot_profile_natives.txt`). (Superseded by
  [EXP-0058](../EXP-0058/README.md): once the two paths below are native,
  EXP-0056's profile is faster and is the default again.)
- What remains over budget in Jack's window is translated code, mainly
  the object pass running as 68000 code whenever `$01101A`'s linked-object
  path is live, and the background scroll in sections 4 and 6. Making
  those paths native is the next step; the console needs a fresh run.
