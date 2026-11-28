# EXP-0060 — Native hand-off: the boss-fight hang and every handler that waits

2026-11-27, parent revision `121a0dd`. Colin's console play of
`SOR2-PLAY3` ([EXP-0059](../EXP-0059/README.md)) reached the Stage 1 boss
and stopped on the new fault screen: `GUEST CPU FAULT`, PC `$001A70`,
opcode `0000`, SR `2000`, frame 21,039, A7 `$FFFFFFEE` (photo kept as the
ignored `local/mdrt/exp60/photos/sor2-play3-barbon-fault.jpg`). Opcode 0
at a wait loop is how 68000 code run inside a native call stops when it
waits for a frame (EXP-0059).

## Cause

**Confirmed, Host.** `$001A5E` is the game's second frame wait (D1 + 1
frames, without the object pass); `$001A70` is its loop. Three places call
it, two of them in enemy code: `$00E6A2` (after clearing life, when bit 2
of `+$DE` is set) and `$00E816` (after a hit sound): a one-frame hit-stop.
Enemy handlers are 68000 code that the native group runner `$00DD8A` called
inside its own call (`nat_jsr`), where a wait cannot happen.

`route_search.py --goal lounge` extended EXP-0059's route through section
10 and into the boss fight (section 12), with a runner built from a scratch
copy of the core that names the native whose nested run stopped. Failing
candidates reported `native 00DD8A ran from 00E7E0 ... now pc 001A70 a7
FFFFFFEE`: the PC and A7 of Colin's photo, in the handler that holds the
hit-stop at `$00E816`. [route.txt](route.txt)
([route-chunks.txt](route-chunks.txt)) is 28,740 frames: EXP-0059's
22,320, then 107 chunks; Barbon first appears at frame 22,278, section 12
starts at 26,656, and the last chunk (a punch combo, frames 28,681–28,740)
lands the hit that calls the hit-stop.

## Change: hand-off part way

The same can happen wherever a native routine runs 68000 code inside its
call, and the hit-stop sits in shared enemy code, so an entry-only
hand-back cannot cover it. A native routine called by the interpreter's
hook or translated code's direct call can now hand the rest of itself to
the 68000 code part way:

- `m68k.h`: `native_handoff_pc` (and `native_handoffs_total`). The routine
  leaves the registers, SR, A7 and the stack below its return address slot
  as the original has them at that PC and returns its time so far.
- `m68k.c` (the hook) and `m68k_aot.h` (`aot_native_call` now reports ran,
  declined or handed off; `AOT_NATIVE_HAND_OFF`): write the return address
  into the slot below A7 at the call, charge the call and the routine's time
  (no RTS) and go on at that PC as ordinary 68000 code, which can take
  interrupts and wait.
- `native.h`: `nat_top_level` (read at entry: called by the hook or
  translated code, not from another native's C) and `nat_rest` (hand off
  when top-level, else run inside the call as `nat_resume` did).
- `$00DD8A`, `$010AF0` and `$00B4CC`: a handler that is not native hands
  the rest off at the original's `JSR (A0)` (`$00DDE6`, `$010B1E`,
  `$00B516`), so the handler and the rest of that frame's loop run as
  68000 code; their resume paths use `nat_rest`. Native handlers are still
  called as C. Called from C, all three behave as before.
- `tools/mdrt/replay_run.c`: the native candidate follows a hand-off as the
  hook does and counts them.
- `saturn/port/sor2_aot_profile_natives.txt`: EXP-0056's profile plus this
  route's frames 9,601–28,740 traced with the hand-off
  ([profile.sh](profile.sh); 775 new entries, wait loops skipped).
- `saturn/port/bench_check_sor2_transfer_natives.inc` rewritten: the
  default route's final work RAM differs from before only in one return
  address slot (`$FFFFF1`–`$FFFFF3`), which a hand-off now fills as the
  original does; cycles are equal (1,151,944,203).

## Host verification

**Confirmed, Host.**
- The reproducer runs all 28,740 frames without a fault; its final VDP
  digest and work RAM equal the plain run's except the dead stack.
- Replay harness on this route, native and forced: `$00DD8A` 2,054
  captures exact (1,465 handed off, 24 handed back at entry; one capture
  unsupported: the reference itself did not return), `$010AF0` 2,067
  exact (1,383 handed off), `$00B4CC` 2,400 exact (332 handed off).
- `native_parity.sh`: `NATIVE PARITY OK` on EXP-0057's route; on this route
  only EXP-0059's two pre-existing late frames (18,452 and 20,612, sprite
  buffer for one frame).
- `NATIVES=1 tools/mdrt/sor2_parity.sh`: `PARITY OK` in exact (with
  `NATIVE PARITY OK`), transfer and bulk, with the old and the new profile.
  pytest 278 passed.

Interpreted 68000 instructions per frame (main loop) rose with the
hand-off under the old profile, the code after a hand-off having been left
out of the native-aware profile: 22.8 → 120.2 on the walk to Jack, 26.3 →
141.7 in Jack's window, 20.3 → 79.2 in the lounge.

## Saturn emulator

**Confirmed, Saturn emulator** (Mednafen 1.32.1, quiet profile, NA NTSC,
4 MiB cartridge, full SH-2 cache, master only, `FAST=1`). Both images ran
all 28,740 frames: `CHECKS 2874 ALL OK`, WRAM `9C44C93D`, VDP2 maps
`8DE6568E`, `TILES BAD 0`, `CACHE BAD 0`. Step / max / conversion /
refreshes:

| Frames | Hand-off, old profile | Hand-off, new profile |
| --- | --- | --- |
| 1–2,400 | 2337 / 21257 / 81 / 2673 | 2134 / 21509 / 80 / 2645 |
| 2,401–9,600 | 2612 / 5845 / 163 / 7410 | 2403 / 5104 / 160 / 7200 |
| 9,601–13,560 (to Jack) | 3996 / 6623 / 246 / 4945 | 2796 / 5617 / 229 / 3975 |
| 13,561–14,160 (Jack) | 4380 / 7170 / 256 / 817 | 2920 / 5012 / 233 / 605 |
| 14,161–22,268 (Jack, lounge) | 3649 / 19369 / 156 / 9374 | 2707 / 14605 / 146 / 8140 |
| 22,269–26,656 (section 10) | 3996 / 17475 / 196 / 5432 | 2798 / 5639 / 182 / 4438 |
| 26,657–28,680 (boss, section 12) | 4793 / 18310 / 219 / 3000 | 3131 / 10365 / 210 / 2088 |
| 28,681–28,740 (the hit-stop) | 3414 / 6347 / 85 / 62 | 2259 / 4761 / 83 / 60 |

With the new profile the walk to Jack runs at 99.6% speed, Jack's first
600 frames at 99.2% (EXP-0059's build: 3,119 step ticks, 619 refreshes),
the stretch through the lounge at 99.6%, section 10 at 98.9% and the boss
fight at 96.9%. The new profile is the default; building the route through
it reproduced the measured image byte for byte. It is larger: High WRAM
ends 10 KiB below the limit in the benchmark image and 32 KiB below in
free play.

| Image | `.text` bytes | High WRAM end | MODE1/2352 BIN SHA-256 |
| --- | ---: | --- | --- |
| Hand-off, old profile | 651,488 | `0x060E6050` | `2884892f5258d13cf73af07077df8f4975a1724ff96d363e41a0315ebdf40118` |
| Hand-off, new profile (default) | 707,760 | `0x060F56F0` | `9c85eecfb9878a88431a6851db73ad4ae0a270f85802c12f8cfb2fa0c389e93e` |
| Free play, new profile | 705,952 | `0x060EFEF0` | `674efcc3c58be8a4f2e959564416f96132c5b59b8cd84ec8ca6c3af1e579d556` |

The free-play image booted in Mednafen to the opening.

## Open

- Console check of the boss fight in free play.
- High WRAM headroom: the next native batch or profile growth needs space
  (a smaller translation budget, or code moved elsewhere).
- Native routines called from another native's C (enemy walk handlers
  `$013DAA`, `$0165B2`, `$00BD06`, and `nat_tail` paths) still run 68000
  code inside the outer call when they hand back; a frame wait there would
  stop the CPU as before.

## Console images

Built at `6f19af1` into the ignored `build/hardware-sor2-6f19af1/`:

| Folder | Build | MODE1/2352 BIN SHA-256 |
| --- | --- | --- |
| `SOR2-BOSS` | this route, as timed above (new profile) | `9c85eecfb9878a88431a6851db73ad4ae0a270f85802c12f8cfb2fa0c389e93e` |
| `SOR2-PLAY4` | free play with the hand-off and the new profile | `674efcc3c58be8a4f2e959564416f96132c5b59b8cd84ec8ca6c3af1e579d556` |

`SOR2-BOSS` plays 28,740 frames (about eight minutes) and should end with
`CHECKS 2874 ALL OK`, WRAM `9C44C93D` and VDP2 maps `8DE6568E`.
