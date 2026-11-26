# EXP-0033 — The Z80 DAC samples decoded on the sound CPU

PORT-001, 2026-11-26. Confirmed in the Saturn emulator (Mednafen 1.32.1,
quiet profile, `-sound.volume 0`, audio analysed offline) and on the host.
Not checked on hardware.

## Goal

Take the Z80 DAC driver model (md_dac, about 340 ticks per combat frame)
and the remaining per-sample DAC path (about 98 ticks) off the master SH-2,
by decoding the samples on the Saturn's sound CPU.

## Change

1. **Requests, not samples.** When the 68000 posts a sample request at Z80
   RAM `$1FFF`, the bus now also reports it through `sound_write` as
   `MD_SOUND_DAC_REQUEST`. `md_dac_sample` parses the driver's sample table,
   shared with `md_dac_request`. `run_mdrt --sound-log` ignores the new port,
   so its logs are unchanged.
   - The port no longer drains md_dac. `saturn_sound.c` passes each request
     to `ym_scsp_dac_play` with its master-clock time in the frame.
   - Changed sample bytes go to an 8 KiB image of Z80 RAM in sound RAM at
     `0x14000`, checked against a copy of what was sent.
   - The request is queued for the sound CPU at its 16.16 time on the DAC
     ring's timeline.
2. **DAC queue of 16-byte entries** at `0x13000`. Each frame's flush queues
   a release: decode and fill up to the frame's end. Pacing queues timeline
   shifts. `ym_scsp_dac` (the standalone player, tests) queues values.
3. **Sample player on the 68000** (`tools/audio/scsp_seq68k.py`, 1,272
   bytes). It reproduces md_dac's decoding:
   - 4-bit deltas through a 16-entry table, and repeats on a zero nibble.
   - Timing: Z80 T-states per write by the previous and next code path,
     plus 13 per unit of delay, converted to 16.16 ring samples per play.
   - The start 1,060 T-states after a request, or after the write in
     progress.

   A release keeps the player's state in registers. It is an unrolled loop
   over four steps: a high nibble, its repeats, the low nibble, and its
   repeats. It takes at most 32 writes between clock polls. Writes may run
   past the ring's end into a 4 KiB spill area; at the end of each pass
   they are copied to the ring's start. The ring moved to `0x16000` for
   that, with the slot's upper address bits in its control word.
4. **DAC on/off on the SCSP.** Register `$2B` now sets the DAC slot's send
   level, instead of zeroing the ring.
5. **Generator.** It adds pc-relative operands. A first version measured a
   16-bit pc-relative displacement from the wrong word; the 68000 test
   caught it.

## Checks

- **The player reproduces md_dac** (`test_player_matches_md_dac`):
  - A C reference of the 68000 player, on the same sound RAM state, was
    run against md_dac on synthetic samples. The run included plays cut
    short by later requests, a stop and an unsupported request.
  - In 5 plays and 8,036 writes, every value matched. Every write was
    within two ring samples of its master-clock time, 453 of them at two.
  - Play lengths may differ by one write where a request cuts a play. md_dac
    emits up to each frame's end in master clocks; the player emits up to
    the ring sample, which can fall up to two samples earlier.
- **The 68000 matches the reference**: on mdrt's 68000 core, its ring and
  state are byte-identical to the C reference. The run covers interrupting
  plays, DAC off and on, and pacing shifts.
- **Speed on the 68000**: a realistic busy sample (delay 1, repeats of 4,
  about 288 writes per frame) takes about 75,000 68000 cycles per frame, 40%
  of the sound CPU, about 260 cycles per write. Earlier versions with the
  state in memory took about 450 per write; the very first took 750.
- Host route parity: `PARITY OK`. 105 Python tests pass.
- **Paced bench route** (raw `player.lE81T5`):
  - `wram 20D29C91`, `vdp2 61F5428E`, 0 tile mismatches.
  - Every window at 100%.
  - Bench High WRAM end is `0x060F5010`; the 8 KiB copy of the Z80 RAM sent
    to the sound CPU is most of the growth.

| Window | No sound (EXP-0027) | EXP-0030 | EXP-0032 | EXP-0033 | Frames shown |
| --- | ---: | ---: | ---: | ---: | --- |
| boot | 1,327 | 1,400 | 1,358 | 1,357 | 353 / 360 |
| title | 1,412 | 1,680 | 1,609 | **1,477** | 730 / 740 |
| stage1 | 1,432 | 1,793 | 1,703 | **1,501** | 809 / 820 |
| combat | 1,553 | 2,316 | 2,168 | **1,656** | 657 / 660 (no sound: 658) |

Mean 68000-step ticks per frame. Sound now costs the master SH-2 about 100
ticks per frame in combat, against 763 in EXP-0030.

- **Sound** (route seconds 11–43, `10-sound-cpu-drums-route-saturn.wav`):
  - Band levels within 0.1 dB of EXP-0032.
  - Loudness r against the reference, realigned every 4 s, is 0.74–0.996
    (EXP-0032: 0.75–0.995).
  - Drums and bass agree within 1 ms through combat.
  - Colin listened to it against the reference and confirmed that it sounds
    right.
- **Playable image** (raw `playable.ufMCls`, High WRAM end `0x060F4810`):
  boots with the same loudness envelope as before.
- The standalone player builds.

Bench BIN SHA-256
`5788bd3a5aa0a9ec69ff9cc44a983591c1b5da9c3963f5477640560c79ef7e88`; playable
BIN `3d3d704e7d8ed895d13034a5ca0a00c5c25202ddec6b58e693c82a324323c27a`.

## Open

- **Hardware.** On hardware, check the sound CPU's load: 40% of its time on
  mdrt's core for the busiest samples, with no wait states. Mednafen keeps
  up.
- **Banked samples.** Requests `$8A`+ (banked ROM samples) still stop
  playback, as in md_dac.
- **The 8 KiB copy** of the Z80 RAM in High WRAM could shrink to the
  sample area.
