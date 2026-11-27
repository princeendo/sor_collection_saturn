# EXP-0050 — Where the second game's step goes with 24 native entries

Native rewrite, 2026-11-27, after [EXP-0049](../EXP-0049/README.md).
**Confirmed, Saturn emulator** for the tick figures (one run), **Confirmed,
Host** for the instruction counts.

## Question

With the music driver native, the busy windows still need 1,070–1,330
ticks a frame less. Which code holds the remaining time: the 68000 code
still translated, the native routines themselves, or the VDP path?

## Setup

- Main at `0e1098d` plus this experiment's profile addition. Saturn image
  `SOR2-T2S-NAT24D-NPROF`: `tools/saturn/sor2_bench_image.sh NAME
  TIMING=transfer PORT_SSHOFF=1 NATIVES=1 MDRT_PROFILE=1`, Mednafen 1.32.1,
  muted, unthrottled, full cache mode, 4 MiB RAM cartridge. `CHK 900 OK`.
- Profile addition (`src/mdrt/mdrt_profile.h`, the two native call sites in
  `m68k.c` and `m68k_aot.h`, the benchmark screen): slot `NATIV` is the time
  inside native routines called from 68000 code (interpreter hook and
  translated direct call), and the screen lists the twelve entries with the
  most time. A native routine's time includes the 68000 code it calls
  (`m68k_call`) and any native routine that code reaches, which is then
  counted again under its own entry. FRT/128 ticks, so a call's time is
  quantised to 128 SH-2 cycles.
- Host: a `-DMDRT_TRACE_HOOK -DMDRT_NATIVE_SOR2` build of `run_mdrt.c`
  with a scratch copy of `m68k.c` that also reports instructions run under
  `m68k_call`, counting executed addresses per window;
  `tools.m68k.hot_routines` with the wait loop skipped.

## Results

### Profile, frames 8401–9000 (alley), ticks per frame

| Slot | Ticks | Calls |
| --- | ---: | ---: |
| FRAME | 4,351 | 1 |
| RUN | 4,318 | 6 |
| AOT (translated code, with what it calls) | 3,372 | 38 |
| STEP (interpreter, with what it calls) | 660 | 32 |
| IDLE | 69 | 27 |
| VDPW (VDP port writes and DMA they start) | 765 | 81 |
| SOUND / SNDW | 154 / 38 | 1 / 31 |
| NATIV (native routines, with what they call) | 1,820 | 30 |

The same image without the per-native timing takes 4,221 (EXP-0049): the
addition costs about 130 ticks a frame here.

Native entries by time (ticks per frame): `$00DD8A` 798, `$040000` 356,
`$020BDC` 267, `$00B558` 117, `$00EFA0` 42, `$040004` 42, `$00F342` 33,
`$00F234` 33, `$010F0C` 31, `$0007C8` 30, `$004B18` 30, `$0019CC` 18.

- `$00DD8A` (the loop over the six objects at `$FFF100`) is itself short;
  its 798 ticks are the object handlers it runs as 68000 code through
  `nat_call`, and the native routines those reach.
- The sprite pass `$020BDC`, which stands for about half of the game's
  instructions, costs 267 ticks.
- The music driver costs 398 (EXP-0049 estimated about 340 from step
  differences).
- Outside native routines and VDP writes, translated and interpreted code
  takes roughly 3,372 + 660 − 1,820 − 765 ≈ 1,450 ticks (VDP writes made
  inside native routines are in both subtracted terms, so this is a low
  estimate by at most the 30–60 ticks of `$0007C8`/`$000800`).

### 68000 instructions still run (host, non-idle, per frame)

1,247 in the street (2401–3000) and 1,184 in the alley (8401–9000), over
about 50 routines, none above 18%. Largest, alley (street), instructions a
frame:

| Entry | Alley | Street | Note |
| --- | ---: | ---: | --- |
| `$00B4CC` (to `$00D88E`) | 210 | 186 | 286 distinct instructions; two calls a frame |
| `$010AF0` | 97 | 95 | 28 distinct; one call a frame; left out of EXP-0046 for want of `m68k_call` |
| `$003BE0` | 96 | 151 | 72 distinct |
| `$011BA2` (to `$016956`) | 92 | 111 | 210–249 distinct; reached through `$00DD8A` |
| `$00046A`–`$0007C6` (interrupt and main loop) | 76 | 90 | |
| `$00552C` | 70 | 69 | about 3,000 calls in 600 frames |
| `$00385C` | 56 | 39 | |
| `$0052B4` | 56 | 37 | |
| `$003CCA` | 50 | — | |
| `$00085E`–`$000B30` | 39 | 40 | |
| `$00E508` | 33 | 32 | 9 distinct |
| `$003162` | 27 | 27 | |
| `$00191C` | 26 | 26 | |
| `$00F496`, `$00541A`, `$00DE6A`, `$00DF6E`, `$00F5B2`, `$00F06A`, `$00F520` | 14–21 each | 17–40 each | object helpers, most reached through `$00DD8A` |

## What this shows

- **Confirmed:** the native routines are no longer where the time is,
  except `$00DD8A`, whose time is the 68000 object handlers under it. The
  remaining translated 68000 code costs about 2,200 ticks a frame in the
  alley (about 1,450 outside native routines and about 750 under
  `$00DD8A`) for about 1,180 instructions: roughly 1.9 ticks an
  instruction, higher than the 0.9 measured for the music driver, because
  it includes dispatch, calls into and out of native routines and cold
  code.
- **Confirmed:** VDP port writes cost 765 ticks a frame, 18% of the step.
- **Hypothesis:** the routines in the table above the interrupt handler
  and the object helpers, about 700 instructions a frame, are worth
  roughly 700–1,300 ticks as native code. Not measured.
