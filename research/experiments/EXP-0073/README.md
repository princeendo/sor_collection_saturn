# EXP-0073 — The sound driver's YM2612 writes in one call, and the YM conversion's repeated work cut

2026-11-29, parent revision `f7740a7` (EXP-0072, whose code is EXP-0071's).
After EXP-0071 every whole-game window met the gate's 3,400-tick mean, but
the routes still lose refreshes to scattered slow frames, whose profile is
the average frame's. The sound driver path was the largest part of that
profile not yet worked on. **Result: every whole-game window 60–87 ticks
faster; emulation unchanged.**

## Where the sound path's time goes (Confirmed, Saturn emulator)

The `air` Stage 7 sample (EXP-0072's image and settings, frames
135,000–145,000, 920,258 busy samples) credits these sound functions:

| Function | Share | What it is |
| --- | ---: | --- |
| `md_system_set_busreq` | 1.86% | the Z80 bus request (the DAC model's bus hook) |
| `snd_ym_w8` | 1.51% | a YM2612 byte from the native driver |
| `snd_ym_wait` | 1.46% | the YM busy poll before it |
| `snd_fm_channel` | 1.27% | the FM channel routine itself |
| `sound_write` | 1.24% | the Saturn side: a register write into the conversion |
| `flag_sync` | 1.05% | the DAC model's `$1FF6` timeline, at each bus request |
| `snd_bus_hold` | 0.62% | the bus request from the native driver |
| `snd_psg_channel` | 0.61% | the PSG channel routine |
| `ym_write` | 0.59% | the FM routine's register write helper |
| `cursor_peek` | 0.49% | the DAC timeline's walk of a Z80 RAM sample |
| `__udivdi3` | 0.48% | 64-bit division (below) |
| `fm_queued`, `ym_hold` | 0.81% | more FM helpers |

(64-byte buckets credited to each function; about 12% in all.) The
host's whole-game `air` route makes 30.7 YM2612 byte writes and 5.0 PSG
writes a frame (`ym_w=5353608 psg_w=869559` over 174,180 frames). Every
register write is a bus request, the Z80 busy flag's read, a busy poll
and a byte (register), a poll and a byte (value), and a release: six
calls of about 60–80 SH-2 instructions each, about 200 cycles a call in
the sample.

The 64-bit division came from the YM conversion's flush
(`sh2eb-elf-objdump` of the image): `update_psg` turned all four PSG
periods into SCSP pitches with `ratio_pitch`, which divides in 64 bits,
on every frame with any PSG write, whether or not a period changed. FM
pitches already skipped unchanged steps.

## Change

- `src/audio/ym_scsp.c`, `ym_scsp.h`: each PSG slot keeps its last period
  (`psg_units`, 32 × the shift period for noise, 0 when silent) and pitch
  word; an unchanged one skips the conversion. Same register words.
- `saturn/port/saturn_sound.c`: only the frame's first register write
  places the frame's changes (EXP-0031, `ym_scsp_at`), so the others no
  longer compute their time (a call to `md_system_frame_mclk` and a
  multiply each). Sample requests keep theirs.
- `src/native/sor2/sor2_snd.h`: `snd_ym_pair` makes one register write
  (request, busy flag, poll, register byte, poll, value byte, release)
  with the same accesses at the same times as the six calls did, in one
  function (`snd_ym_put_fast` for each byte) when the fast MD system is
  there; otherwise it makes the six calls. `sor2_snd_fm.c` and
  `sor2_snd_dac.c` use it for every register write (`ym_write`, the
  release-rate, carrier-level, instrument and queued-register loops, the
  sample channel's `$FA` command and panning).
- `snd_bus_hold` and `snd_bus_release` write the bus request through the
  bus's write handler (`bus.write16`) instead of `nat_w16`, which first
  tests for work RAM and tries the quick VDP write. A direct call to
  `md_system_set_busreq` would be cheaper, but the replay and natbench
  tools link the natives without `md_bus.c`.

## Correctness (Confirmed, Host)

`NATIVES=1 TIMING=transfer AOT_MAX_INSNS=9000 AOT_HOT_INSNS=3000
tools/mdrt/sor2_parity.sh` on EXP-0042's route and the three whole-game
routes (`HOLD_LIFE=1 PPM_EVERY=600`), each against EXP-0072's digests as
the reference file: `PARITY OK`, and every digest file identical to
EXP-0072's (instructions, cycles, `zram_r`, `ym_w`, `psg_w`, CPU trace,
work RAM, frames). pytest: 299 passed. The C tests of `ym_scsp` pass
unchanged.

## Results (Confirmed, Saturn emulator)

Mednafen 1.32.1, full cache, the four route images (`BENCH_FRAMES=1`).
Every route ends with the host's final work RAM (`09530CF6`, `9D3173AD`,
`A26E02BF`, `168EDD63`). Whole-game window means (step + conversion
ticks) against EXP-0071:

| Window | `brawl` | `air` | `grapple` |
| --- | ---: | ---: | ---: |
| Boot + Stage 1 | 2,778 → 2,713 | 2,766 → 2,704 | 2,731 → 2,671 |
| Stage 2 | 3,208 → 3,123 | 2,858 → 2,781 | 3,114 → 3,032 |
| Stage 3 | 3,057 → 2,979 | 3,236 → 3,153 | 3,006 → 2,927 |
| Stage 4 | 2,872 → 2,796 | 2,950 → 2,881 | 3,024 → 2,956 |
| Stage 5 | 3,039 → 2,962 | 2,722 → 2,653 | 2,957 → 2,878 |
| Stage 6 | 3,133 → 3,059 | 3,124 → 3,053 | 2,992 → 2,913 |
| Stage 7 | 3,127 → 3,052 | 3,241 → 3,154 | 2,727 → 2,664 |
| Stage 8 + ending | 2,900 → 2,833 | 2,948 → 2,873 | 2,687 → 2,623 |

Refreshes lost in slowdown: 12,065 / 12,325 / 10,845 → 10,939 / 11,274 /
9,911 (about 9% fewer on each route). The Stage 1 route's seven windows
after boot: 2,759 2,999 2,939 2,774 2,881 2,731 2,777 → 2,718 2,938 2,874
2,718 2,822 2,673 2,709 (1,666 refreshes lost). The worst whole-game
window is now `air` Stage 7 at 3,154.

The parts were not timed separately: the three changes went into one
image set.

## Remaining in the sound path

- The DAC model's bus hook (`md_system_set_busreq` → `md_dac_bus`, with
  `flag_sync` and `cursor_peek`) still runs at every request and release:
  about 3.4% of the Stage 7 sample before this change. A sample played
  from Z80 RAM is walked write by write, because Z80 RAM may change under
  it (`md_dac.c`).
- The channel routines themselves (`snd_fm_channel`, `snd_psg_channel`).

## Reproduction

```sh
e=local/mdrt/exp73
# parity against EXP-0072's digests (the script's second argument)
NATIVES=1 TIMING=transfer AOT_MAX_INSNS=9000 AOT_HOT_INSNS=3000 \
    tools/mdrt/sor2_parity.sh $e/p-transfer local/mdrt/exp72/parity/transfer/digests.txt
# images and runs as EXP-0071's Reproduction; window means with
./invenv.sh python -m tools.saturn.frame_records summary RUN/mcs/*.mca --top 0 --ends ENDS
```

The window ends are EXP-0067's stage starts (`brawl`
21180,34920,54840,79860,107520,122640,145140,165960; `air`
23820,36360,56820,81060,108960,125040,151440,174180; `grapple`
18660,31620,63240,86280,112320,127980,147660,171180) and, for the Stage 1
route, 1860,3300,5220,6600,11940,14160,18540,21180.
