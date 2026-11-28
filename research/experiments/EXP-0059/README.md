# EXP-0059 — The lounge hang: a native hand-back that waited for a frame

2026-11-27, parent revision `48651f1`. Colin's console play of
`SOR2-PLAY` ([EXP-0058](../EXP-0058/README.md)) hung about a minute into
the lounge after Jack. This experiment extends the deterministic route
into the lounge, reproduces the hang on the host and in Mednafen, and
fixes it.

## Route

`route_search.py` (in [EXP-0057](../EXP-0057/route_search.py)) gained a
`--goal lounge` mode: no Jack bonus or early stop, a plain walk-left chunk,
and enemy life scored as bars × 104 + life. Jack keeps a second bar in
`+$82` (1 → 0 when his `+$80` runs out), as the player keeps lives; the
first lounge search read his refilled `+$80` as a loss and stalled with
him at the area limit, out of reach until the player backs off. The
search also reports candidate runs that fail.

[route.txt](route.txt) ([route-chunks.txt](route-chunks.txt)) is 22,320
frames: EXP-0057's 14,160, then 136 chunks that defeat Jack, clear the
lounge (stage section 8, frames 16,270–22,268), walk on to section 10
(Barbon's area, from frame 22,268) and press A at frame 22,261 (a
special). Host pictures show the lounge and its "GO" arrow.

## Cause

**Confirmed, Host.** Candidate runs that pressed A there stopped the CPU
at frame 22,272 with PC `$001A52` (the wait for vertical blank) and opcode
0. A scratch build of the core showed the stop came from 68000 code run
inside a native call: `$00DE6A`, called from the native `$00DD8A`'s C,
handed itself back because the stage section had changed (`$FFFC44` ≠
`$FFFCCE`). Called from C, a hand-back runs the 68000 routine inside the
native call, and the new section's script header waits for the next frame
(`$00F6D0` → `$001A18`), which code inside a native call cannot do; after
`M68K_CALL_MAX_INSNS` the call faults. The play build then froze (it only
set the backdrop red). The two section changes on earlier routes did not
wait, so nothing caught it.

## Changes

- `sor2_00dd8a.c`: `$00DD8A` hands itself back at its entry when `$00DE6A`
  would (scripts not paused, section changed). It changes nothing before
  calling `$00DE6A`, so the original then runs the whole frame as a real
  call. `sor2_00de6a.c`'s comment updated.
- `saturn/port/main.c`: in free play a guest CPU fault now shows
  `GUEST CPU FAULT`, the PC, opcode, SR, frame count and A7 on a red
  screen instead of freezing silently. Checked in Mednafen with a
  temporary forced fault at frame 600 (not committed).

## Host verification

**Confirmed, Host.**
- The reproducer runs all 22,320 frames without a fault.
- Replay harness on the lounge route: `$00DD8A` 1,827 captures and
  `$00DE6A` 1,828, native and forced, all exact (31 `$00DD8A` captures
  handed back at entry). `$020BDC`, `$01101A` and `$020D0E` (EXP-0058's
  object pass), 3,098–3,200 captures each spread over frames to 21,999,
  all exact.
- `NATIVES=1 tools/mdrt/sor2_parity.sh`: `PARITY OK` in exact (with
  `NATIVE PARITY OK`), transfer and bulk timing; default check table
  unchanged; pytest 278 passed.
- `native_parity.sh` on the lounge route fails at two late frames, 18,452
  and 20,612. In each, the plain run ends the frame inside the object pass
  (PC `$020D8E`, `$020C9C`) while the native pass, one step, has finished;
  on the next frame both are in the wait loop but differ in the sprite
  buffer (2 bytes of sprite X at `$FFEDF7`/`$FFEDFF` and `$FFFC6C` after
  frame 18,453; only `$FFFC6C` after 20,613), and they are equal from the
  frame after. The game state never differs, the pictures were equal at
  every frame, and the final VDP digest and sound writes match. The same
  two failures appear at `48651f1`, before the fix, on the route cut at
  frame 22,000. **Observed:** in a late frame where the original's object
  pass straddles the vertical blank, the atomic native pass changes one
  frame's sprite buffer. The settle rule allows only `$FFFC6C`.

## Saturn emulator

**Confirmed, Saturn emulator** (Mednafen 1.32.1, quiet profile, NA NTSC,
4 MiB cartridge, full SH-2 cache, master only, `FAST=1`; default profile).
Step / max / conversion / refreshes:

| Frames | Before the fix (`48651f1`) | Fixed |
| --- | --- | --- |
| 1–2,400 | 2117 / 21381 / 80 / 2648 | 2118 / 21369 / 80 / 2648 |
| 2,401–9,000 | 2315 / 7226 / 154 / 6600 | 2314 / 7293 / 153 / 6600 |
| 9,001–9,600 | 2585 / 4631 / 233 / 600 | 2586 / 4650 / 232 / 600 |
| 9,601–13,560 (to Jack) | 2838 / 8226 / 228 / 3960 | 2839 / 8303 / 227 / 3960 |
| 13,561–14,160 (Jack) | 3114 / 6635 / 238 / 618 | 3119 / 6663 / 239 / 619 |
| 14,161–16,270 (rest of Jack) | 3125 / 17912 / 180 / 2133 | 3130 / 18361 / 180 / 2133 |
| 16,271–22,268 (lounge) | 2548 / 14618 / 136 / 6012 | 2548 / 14621 / 134 / 6012 |
| 22,269–22,320 (section 10) | 4 frames: 1897466 / 7584363 / 90 / 0, `FAULT` | 2806 / 4847 / 302 / 53 |

Before the fix the run stopped at frame 22,272 (`WRAM 9D12E0C7 FAULT`)
after one frame of about 7.6 million ticks (two seconds). Fixed, it ran
all 22,320 frames: `CHECKS 2232 ALL OK`, WRAM `0E76AE9E`, VDP2 maps
`8BF674BC`, `TILES BAD 0`, `CACHE BAD 0`, guest totals as the host's.
On this route the lounge runs at 99.8% speed and the rest of Jack's
fight at 98.9%, with single frames up to 4–5 refreshes.

| Image | `.text` bytes | High WRAM end | MODE1/2352 BIN SHA-256 |
| --- | ---: | --- | --- |
| Before | 644,896 | `0x060E2850` | `07382ac3ed6879a2c0c561b66c47710419820f8450eceaa0acc957a46f38f861` |
| Fixed | 645,232 | `0x060E3050` | `b8abc51d607d2bf5d6e0f427a63380accb1b950433235e5d3229c496b4de52c7` |

## Open

- The console slowdown and torn audio Colin saw in the lounge are not
  reproduced on this route, which clears it quickly (99.8% here).
- Cut-short voices and wrong walking tiles (EXP-0058's play report).
- Other native calls that run 68000 code inside the call (`nat_call`,
  `nat_tail`, `nat_decline` from C) could meet a frame wait the same way
  on paths no route has taken.

## Console images

Built at `f5993db` into the ignored `build/hardware-sor2-f5993db/`:

| Folder | Build | MODE1/2352 BIN SHA-256 |
| --- | --- | --- |
| `SOR2-LOUNGE` | this route, as timed above (fixed) | `b8abc51d607d2bf5d6e0f427a63380accb1b950433235e5d3229c496b4de52c7` |
| `SOR2-PLAY3` | free play with the fix and the fault screen | `5bfd84ea2753687131052d2f94698e6ef02ba77ded0c92c36cd61dda80d9e363` |

`SOR2-LOUNGE` plays 22,320 frames (about six minutes) and should end with
`CHECKS 2232 ALL OK`, WRAM `0E76AE9E` and VDP2 maps `8BF674BC`.

## Console results

**Confirmed, Saturn hardware (Colin's run of `SOR2-LOUNGE`, photo kept as
the ignored `local/mdrt/exp59/photos/sor2-lounge-console.webp`).** Satiator
and 4 MiB extended RAM cartridge, image `b8abc51d...`. The first boot
stopped on the magenta screen (cartridge image checksum after loading it
into the RAM cartridge); after a cold restart with the cartridge reseated
it ran. It played all 22,320 frames, past the section change where the
old build stopped: `CHECKS 2232 ALL OK`, WRAM `0E76AE9E`, VDP2 maps
`8BF674BC`, `TILES BAD 0`, `CACHE BAD 0`, `SOUND 5351 TRIES 2`, guest
totals as Mednafen's. Console step / max / conversion / refreshes against
Mednafen's step and conversion:

| Frames | Console | Mednafen | Step ratio | Conversion ratio | Speed |
| --- | --- | --- | ---: | ---: | ---: |
| 1–2,400 | 2150 / 21413 / 110 / 2654 | 2118 / 80 | 1.015 | 1.38 | (boot) |
| 2,401–9,000 | 2355 / 7428 / 226 / 6600 | 2314 / 153 | 1.018 | 1.48 | 100.0% |
| 9,001–9,600 | 2635 / 4759 / 311 / 599 | 2586 / 232 | 1.019 | 1.34 | 100.0% |
| 9,601–13,560 (to Jack) | 2893 / 8457 / 342 / 4003 | 2839 / 227 | 1.019 | 1.51 | 98.9% |
| 13,561–14,160 (Jack) | 3179 / 6824 / 351 / 644 | 3119 / 239 | 1.019 | 1.47 | 93.2% |
| 14,161–16,270 (rest of Jack) | 3191 / 18649 / 286 / 2205 | 3130 / 180 | 1.019 | 1.59 | 95.7% |
| 16,271–22,268 (lounge) | 2594 / 14563 / 197 / 6056 | 2548 / 134 | 1.018 | 1.47 | 99.0% |
| 22,269–22,320 (section 10) | 2862 / 4879 / 487 / 53 | 2806 / 302 | 1.020 | 1.61 | 98.1% |

The lounge ran at 99.0% speed on this route and the rest of Jack's fight
at 95.7%; as before, the console's step time is 1.5–2.0% above Mednafen's
and its conversion 1.3–1.6 times.
