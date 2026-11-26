# EXP-0032 — DAC ring filled by the sound CPU; cheaper DAC path on the SH-2

PORT-001, 2026-11-26. Confirmed in the Saturn emulator (Mednafen 1.32.1,
quiet profile, `-sound.volume 0`, audio analysed offline) and on the host.
Not checked on hardware.

## Goal

Cut the master SH-2's share of game sound after EXP-0031. In combat, sound
cost about 765 ticks per frame. About 340 of that is the Z80 DAC model, and
EXP-0030 attributed most of the other 420 to DAC ring writes.

## Change

1. **The sound CPU fills the DAC ring.** The SH-2 queues one 2-byte run per
   change of DAC value in a 512-entry queue at sound RAM `0x0800`. A run is
   a count of samples to repeat the held value for, then the new value.
   Count `0xFF` moves the filled address back instead.
   - The 68000 sequencer (`tools/audio/scsp_seq68k.py`, now 268 bytes)
     takes up to 32 runs between clock polls. It keeps the ring address in
     `a6` and splits a run at the ring's end.
   - The SH-2 keeps its own model of the filled position for pacing. It
     writes one 16-bit word per run instead of the held bytes.
   - A first version took 4-byte events, and one event per pass. It needed
     about 107,000 68000 cycles for a combat frame on mdrt's core. In
     Mednafen it fell behind, and the SH-2 waited for queue space: combat
     ran at 79% speed. The 2-byte runs need about 59,000 cycles, 31% of a
     frame.
2. **Bench dump in Low WRAM.** The bench image's 20 KiB per-frame dump moved
   to Low WRAM `0x00210000`, between the guest VRAM copy and the cartridge
   image. The bench image was within one 1 KiB alignment step of the High
   WRAM limit: Yaul's linker script aligns `.bss` to 1 KiB, so 44 bytes of
   new code cost 2 KiB of image. Bench High WRAM end is now `0x060F3290`.
3. **Batch DAC call.** `ym_scsp_dacs` takes a frame's DAC samples in
   batches of 32 and queues them from a loop with its state in registers.
   It falls back to `ym_scsp_dac` for a sample whose run is longer than 254,
   when the DAC is off, or when the queue lacks room.
4. **Multiply instead of divide.** `saturn_sound.c` converts master clocks
   to YM samples with a multiply and high-word shift (`dmulu.l`). It equals
   `mclk / 1008` exactly below four frames, checked exhaustively.

## Where the SH-2 time went

Mean 68000-step ticks per frame on the paced route, including sound. Every
run matched the reference (`20D29C91`, `61F5428E`, 0 tile mismatches) at
exactly one VBlank per frame:

| Build | boot | title | stage1 | combat |
| --- | ---: | ---: | ---: | ---: |
| EXP-0031 (raw `EXP-0031/raw/steer.JjDrRT`) | 1,399 | 1,683 | 1,796 | 2,318 |
| Ring filled by the sound CPU (`runs.tHXe0c`) | 1,356 | 1,638 | 1,749 | 2,285 |
| + multiply (`mul.A0Lbxj`) | 1,356 | 1,635 | 1,745 | 2,277 |
| + batch call (`batch.KcALCS`) | **1,358** | **1,609** | **1,703** | **2,168** |
| Probe: no sound-RAM store (`nostore`) | 1,356 | 1,633 | 1,741 | 2,265 |
| Probe: DAC samples ignored (`nodac`) | 1,355 | 1,584 | 1,666 | 2,070 |

The probes were throwaway builds of the multiply version. They show that
the SH-2's cost per DAC sample was the C call chain, about 1 tick each in
combat: about 207 runs per frame. The store to sound RAM was only about 12
ticks of that. Moving the ring fill saved 33–47 ticks; the batch call saved
another 26–109. Combat now shows 649 of 660 frames, against 644. The DAC path
left on the SH-2 costs about 98 ticks in combat, on top of the Z80 DAC
model's 340.

## Checks

- **Host C tests** (`tests/c/test_ym_scsp.c`):
  - The C reference drain applies DAC runs.
  - On mdrt's 68000 core, the ring the 68000 fills matches a C replay of
    the queued runs byte for byte. A combat-like frame of 220 runs drains
    in under a third of a frame.
  - Per-sample and batched calls produce the same ring and queue over 120
    frames. Those include DAC on/off switches, sparse frames with long runs
    and repeated values; 19,260 samples took the fast path.
- The generator rejects duplicate labels. A duplicate `next` label first
  sent the register sequencer's busy-wait into the DAC loop.
- 105 Python tests pass.
- **Sound** (route seconds 11–43, `9-sound-cpu-dac-route-saturn.wav`):
  - Loudness r against the reference, realigned every 4 s, is 0.75–0.995
    (EXP-0031: 0.69–0.995).
  - Wherever the low band locks on the right beat, drums and bass agree
    within 1 ms.
  - The recording runs about 70 ms earlier against the reference than
    EXP-0031's, throughout, so the change is in where the route starts in
    the recording. Within the run, the drift is unchanged.
- **Playable image** (raw `playable.nHy7Xw`, High WRAM end `0x060F2A90`):
  boots with the same loudness envelope as EXP-0031.
- The standalone player builds.

Bench BIN SHA-256
`a4912a2be75939964f3130d13609cee5becebd8d1d332fb41a3b2b8f18b67df4`; playable
BIN `cb143d1fd5dd1e5b5be7accd15a9f953bf96199cd003d4af2f9b4bd16fdcc266`.

## Open

- **The Z80 DAC model still costs about 340 ticks per combat frame on the
  SH-2.** Decoding the DPCM samples on the sound CPU from play requests
  would remove it and the remaining 98 ticks. That needs the player's
  timing on the 68000.
- On hardware, the sound CPU's sound RAM traffic now includes the ring
  fill, about 31% of its time in combat on mdrt's core. Mednafen keeps up.
