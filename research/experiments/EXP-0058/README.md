# EXP-0058 — Native linked objects and section scroll handlers for the route to Jack

2026-11-27, parent revision `c5afe90`. [EXP-0057](../EXP-0057/README.md)
found two native routines handing back to 68000 code on the route to
Jack: the object pass `$020BDC` whenever an object has bit 0 of byte
`+$32` set (its callee `$01101A`'s linked-object path), and the background
scroll `$003162` in sections 4 and 6. This experiment makes those paths
native and measures the route again. Hypothesis: with them native, the
interpreter work EXP-0057 removed by profile coverage goes away without it.

## Changes

- `src/native/sor2/sor2_01101a.c` (new, entry 54): `$01101A`-`$011120`.
  With the bit set, A0 = the object at `+$34`; its animation set `+$0C`
  becomes the holder's `+$38`; a per-animation-set table at `$011024`
  gives frame records (X, Y, flags bytes) indexed by the holder's `+$0E`
  and `+$18`; the linked object gets the holder's shadow position, its
  offsets, a facing taken from the holder (`+$0F` bit 0) and flag bits 3
  (one unit down) and 4 (turn), then position = offset + shadow and
  `+$1E` bit 4 set. A zero table entry or negative flags hide it (bit 4
  of `+$1E` cleared). Registers, condition codes and cycles per path as
  the original's.
- `sor2_020bdc.c`: step 3 calls the native `$01101A` as C when the bit is
  set; the pass no longer hands itself back for it (a positive `+$1F` in
  step 4 still does). `SOR2_FORCE` keeps the 68000 call.
- `sor2_003162.c`: two more Stage 1 handlers. `$00322C` (sections 4 and 6)
  copies the camera's Y and X to the background's and returns, leaving
  D0.W = the section and A0 = `$00322C`. `$00323A` (sections 8 and 10)
  sets X = camera + camera >> 2 (ASR, D1.W = camera X) and joins the
  common tail.
- `saturn/port/sor2_aot_profile_natives.txt` goes back to its `cafbce8`
  content (EXP-0056's profile); see the timing below.

## Inputs

As EXP-0057: SoR2 USA (SHA-256 `4a314edb...1369b1`), cold NTSC-U boot,
EXP-0057's 14,160-frame [route](../EXP-0057/route.txt); Apple Clang 21.0.0,
Python 3.13.13; Yaul 1.0.0 / GCC 11.2.0; stock arm64 Mednafen 1.32.1, quiet
profile, NA NTSC, 4 MiB cartridge, full SH-2 cache, master only, `FAST=1`.

## Host verification

**Confirmed, Host.** Replay harness (`tools/mdrt/replay.sh`, comparing
registers, SR, all work RAM except return address slots, bus writes and
device reads, and cycles against the original), on EXP-0057's route:

| Entry | Captures | Pokes | Result |
| --- | ---: | --- | --- |
| `$01101A` | 1,024 (native and forced), 9,443 | none | all exact |
| `$01101A` | 2,874 each | holder `+$0C/+$0E/+$18` set to records with negative flags, flag bit 4, bit 3, both | all exact |
| `$020BDC` | 1,993 (native and forced) | none | all exact, 0 handed back |
| `$003162` | 1,759 each (native and forced) | none; section `$FC44` = 4, 8, 10 | all exact, 0 handed back |

On the route about 5% of `$01101A` calls take the placing path; the route
never took the negative-flags or the turn branch, hence the pokes. Two
pokes with animation set `$3C` were invalid (it indexes past the table
into code, at an odd address the 68000 would fault on) and were dropped.

- `native_parity.sh` on EXP-0057's route (plain against native, every
  frame's work RAM except the dead stack and picture): `NATIVE PARITY OK`,
  14,160 frames, 37 excused frames all equal again within the settle rule,
  cycles 1,812,459,249 plain and 1,812,459,251 native, sound writes equal.
  Native calls 298,227 and hand-backs 5,182 (11,413 before).
- `NATIVES=1 tools/mdrt/sor2_parity.sh`: `PARITY OK` in exact (with
  `NATIVE PARITY OK`), transfer and bulk timing.
- `NATIVES=1 tools/saturn/sor2_bench_check.sh`: default check table
  unchanged (final WRAM `3CE1334A`). pytest: 278 passed.
- EXP-0057's `prepare.sh` with the new natives: the base and regenerated
  profiles' WRAM traces matched each other. They differ from EXP-0057's
  traces, as expected, in the dead stack, where the original's JSRs to
  `$01101A` wrote return addresses.

Interpreted 68000 instructions per frame in the main loop (frame stats):

| Frames | EXP-0057, EXP-0056 profile | This, EXP-0056 profile | This, regenerated profile |
| --- | ---: | ---: | ---: |
| 9,601–13,560 | 313.4 | 22.8 | 20.4 |
| 13,561–14,160 | 203.8 | 26.3 | 20.9 |

## Saturn timing

**Confirmed, Saturn emulator.** All three images ran 14,160 frames with
`CHECKS 1416 ALL OK`, WRAM `067715AA`, VDP2 maps `204CD674`, `TILES BAD 0`,
`CACHE BAD 0`, 81,367,561 instructions and 1,812,456,243 cycles (as the
host). Step ticks per frame (mean / max) / conversion / refreshes; first
column EXP-0057's best image for reference:

| Frames | EXP-0057 candidate | EXP-0056 profile | EXP-0057 profile | Regenerated |
| --- | --- | --- | --- | --- |
| 1–2,400 | 2129 / 22211 / 80 / 2650 | 2117 / 21380 / 81 / 2649 | 2120 / 21371 / 81 / 2649 | 2123 / 21581 / 80 / 2649 |
| 2,401–3,000 | 2631 / 5843 / 294 / 600 | 2620 / 5677 / 297 / 600 | 2624 / 5763 / 295 / 600 | 2622 / 5707 / 295 / 600 |
| 3,001–6,600 | 2231 / 7258 / 115 / 3600 | 2217 / 6998 / 116 / 3600 | 2221 / 7121 / 116 / 3600 | 2220 / 7033 / 115 / 3600 |
| 6,601–8,400 | 2343 / 7498 / 165 / 1800 | 2329 / 7223 / 165 / 1800 | 2335 / 7349 / 165 / 1799 | 2332 / 7255 / 164 / 1799 |
| 8,401–9,000 | 2550 / 4389 / 198 / 600 | 2539 / 4272 / 200 / 600 | 2542 / 4330 / 199 / 600 | 2538 / 4286 / 198 / 600 |
| 9,001–9,600 | 2681 / 5052 / 234 / 600 | **2584** / 4628 / 233 / 600 | 2666 / 4950 / 236 / 600 | 2658 / 4923 / 234 / 600 |
| 9,601–13,560 | 3212 / 8562 / 237 / 4181 | **2837** / 8221 / 228 / **3960** | 2882 / 8362 / 229 / 3973 | 2876 / 8236 / 227 / 3969 |
| 13,561–14,160 | 3380 / 6885 / 242 / 656 | 3113 / 6632 / 236 / 618 | 3102 / 6351 / 238 / 618 | **3093** / 6292 / 239 / 618 |

The walk to Jack now runs at full speed (3,960 refreshes for 3,960
frames) and Jack's first 600 frames at 97% (618 refreshes; mean step plus
conversion 3,349 of 3,507 ticks). With the natives, EXP-0056's smaller
profile is the fastest image in every window but Jack's, where it is 20
ticks (0.6%) behind; EXP-0057's added entries mostly covered the 68000 body
of the object pass, which no longer runs, and displaced other blocks. The
default profile is therefore back to EXP-0056's. Building the route
through the default reproduced that image byte for byte.

| Image | `.text` bytes | High WRAM end | MODE1/2352 BIN SHA-256 |
| --- | ---: | --- | --- |
| EXP-0056 profile (default) | 644,896 | `0x060E1050` | `3725790de0a74711253a42f90f5bf20ba811c6fb0bb5f2dcb4593ed021b0576c` |
| EXP-0057 profile | 657,888 | `0x060E5050` | `a5c6d716aa751d07e4d368b645b94b098ec75882e06617f80c88e7faf44bb3b6` |
| Regenerated profile | 653,504 | `0x060E3850` | `6bb393300476184ca5fc6c1c6b930e346ea99d6a120bf99150a44f0103badd73` |
| Default, `MDRT_PROFILE=1` | 646,464 | `0x060E1850` | `ebfbc5e8037e68b2c2d5e4b87e7a992afe663878d39b99c256a8d48c44d4a891` |

### Jack's window profile

**Confirmed, Saturn emulator (profiling image; its counters add about 320
ticks here).** Ticks per frame in frames 13,561–14,160 against EXP-0057's
profiling image: `FRAME` 3238 (3729), `AOT` 2511 (2971), `NATIV` 1756
(1823), `STEP` 453 in 26 calls (453 in 29), `VDPW` 339 (332), `SOUND` 195
(199), `DMA` 228. Translated code outside natives is about 755 ticks
(about 1,150). Natives with the most time: `$010AF0` 322, `$00DD8A` 320,
`$020BDC` 286 (now including `$01101A`), `$00B4CC` 270, `$040000` 235,
`$00191C` 98, `$040004` 97.

## Conclusions

- Both hand-backs were the cause of the off-route interpreter work by
  Jack: with them native, EXP-0056's profile covers the route.
- Jack's window still drops 18 refreshes in 600 frames. What is left is
  spread out: the interpreter slot (453 ticks for about 60 instructions a
  frame, the open EXP-0048 question), the enemy and player natives, and
  translated code. The remaining 5,182 hand-backs on the route are not
  yet located.
- The console needs a run of this route.

## Console images

Built at `a80b98c` into the ignored `build/hardware-sor2-a80b98c/` for a
Satiator with the 4 MiB extended RAM cartridge:

| Folder | Build | MODE1/2352 BIN SHA-256 |
| --- | --- | --- |
| `SOR2-JACK` | the route to Jack, as timed above (`GAME=sor2 PORT_BENCH=1 BENCH_PACED=1 BENCH_CHECK=1 TIMING=transfer PORT_SSHOFF=1 NATIVES=1`, EXP-0057's `route.inc` and this experiment's check table) | `3725790de0a74711253a42f90f5bf20ba811c6fb0bb5f2dcb4593ed021b0576c` |
| `SOR2-PLAY` | free play (`GAME=sor2 TIMING=transfer PORT_SSHOFF=1 NATIVES=1`) | `46a690aba37ed4dc52b07d7e476661fd3630d3b8c6966414df0af9b8365ac4cd` |

`SOR2-JACK` plays 14,160 frames (about four minutes) and should end with
`CHECKS 1416 ALL OK`, WRAM `067715AA`, VDP2 maps `204CD674` and
`TILES BAD 0`; its last two rows are the walk to Jack and Jack's window.

## Console results

**Confirmed, Saturn hardware (Colin's run of `SOR2-JACK`, photo kept as
the ignored `local/mdrt/exp58/photos/sor2-jack-console.webp`).** Satiator
and 4 MiB extended RAM cartridge, image `3725790d...`. The run ended with
`CHECKS 1416 ALL OK`, WRAM `067715AA`, VDP2 maps `204CD674`, `TILES BAD 0`,
`CACHE BAD 0`, `SOUND 5351 TRIES 2`, 81,367,561 instructions and
1,812,456,243 cycles: the same emulation as Mednafen and the host.
Console step / max / conversion / refreshes against Mednafen's step and
conversion (full cache):

| Frames | Console | Mednafen | Step ratio | Conversion ratio | Speed |
| --- | --- | --- | ---: | ---: | ---: |
| 1–2,400 | 2148 / 21422 / 110 / 2655 | 2117 / 81 | 1.015 | 1.36 | (boot) |
| 2,401–3,000 | 2670 / 5790 / 412 / 603 | 2620 / 297 | 1.019 | 1.39 | 99.5% |
| 3,001–6,600 | 2255 / 7127 / 177 / 3597 | 2217 / 116 | 1.017 | 1.53 | 100% |
| 6,601–8,400 | 2370 / 7358 / 246 / 1800 | 2329 / 165 | 1.018 | 1.49 | 100% |
| 8,401–9,000 | 2589 / 4337 / 285 / 601 | 2539 / 200 | 1.020 | 1.43 | 99.8% |
| 9,001–9,600 | 2634 / 4737 / 312 / 599 | 2584 / 233 | 1.019 | 1.34 | 100% |
| 9,601–13,560 | 2892 / 8357 / 344 / 4004 | 2837 / 228 | 1.019 | 1.51 | 98.9% |
| 13,561–14,160 | 3174 / 6794 / 353 / 644 | 3113 / 236 | 1.020 | 1.50 | 93.2% |

As in EXP-0053, the console's step time is 1.5–2.0% above Mednafen's and
its conversion 1.3–1.5 times. The walk to Jack ran at 98.9% of full speed
and Jack's first 600 frames at 93.2% (step plus conversion 3,527 ticks, 20
over budget). EXP-0053's console run of the 9,000-frame route, before
these natives, was much slower off the route.

**Observed, Saturn hardware (Colin's free play of `SOR2-PLAY`, image
`46a690ab...`).**
- Sound clips sometimes end early: the second half of Axel's Grand Upper
  voice, whether or not it hits, and some enemy death cries.
- Axel's walking sprite is sometimes drawn with the wrong tiles.
- Slight slowdown when Jack appears.
- After Jack, in the lounge: clear slowdown and torn audio, then the game
  hung after about a minute.
