# EXP-0054 — The second game's DAC samples: banked ROM samples, the Z80's own YM writes, and two writers over the cache

2026-11-27, after [EXP-0053](../EXP-0053/README.md), where the console playtest
of `SOR2-PLAY` had no drums, voices or death cries. **Confirmed, Host** for
the driver layout, the model and the Saturn sound path on the real request
stream; **Confirmed, Saturn emulator (Mednafen 1.32.1)** that the samples
sound and the cache holds the ROM's bytes at the end of the route;
**Unknown** on hardware.

## Root causes (Confirmed, Host)

Inputs: `local/inputs/streets-of-rage-2-usa.md` (SHA-256 `4a314edb…b1369b1`),
the first game's World cartridge for the regression check, host runner built
from `tools/mdrt/run_mdrt.c` at `989fb48` with a scratch patch that prints
each `$A01FFF` request with Z80 RAM `$1FF8`–`$1FFB` (the patch is described
here; it is not committed). Route: `tools/mdrt/sor2_parity.sh`'s 9,300 frames.

1. **Table and banks.** The second game uploads its Z80 driver from ROM
   `$0559C2` (`$040DA2`). Disassembled with `tools/z80/disasm.py`, its request
   code equals the first game's apart from addresses: `LD IY,$01BF` (first
   game `$019B`), delta table copied to `$0014` (`$001E`), last delta at
   `$0024` (`$002E`). Index = request − `$81`. Indices 0–4 read the table in
   Z80 RAM; 5–8 read it with the ROM window mapped; 9 and up read a table at
   `($1FF8)` in the window, with pointers relative to `($1FF8)`. The second
   game adds a loop (`LD HL,($1FFA); LD IX,$0010; CP (IX+0)` …) that steps
   the window 32 KiB on for each bank's sample count in `$0010`–`$0014`
   (20, 12, 11, 32, 4). At run time the 68000 sets `$1FF8 = $8000` and
   `$1FFA = $0006`: banks start at ROM `$060000`. The bank register takes A15
   from H bit 7 and A16–A23 from L (`$01B0`).
   `md_dac` looked up `$019B` for every game, so every request of the second
   game failed: 0 DAC writes on the route.
2. **The DAC was never on.** The driver writes YM `$2B = $80` for every
   request from `$81` (`$003A`), and `$B6 = $C0` (channel 6 to both outputs)
   for indices 5 and up (`$0098`). The first game's 68000 also writes
   `$2B = $80` itself (10 times on its route); the second game's writes `$2B`
   once, with `$00`. With no Z80, `ym_scsp` kept the DAC slot's send at 0, so
   the table fix alone would have stayed silent.
3. **Pan registers.** `ym_scsp` reset `$B4`–`$B6` to 0 (no output); ymfm
   resets them to `$C0` (`ymfm_opn.cpp` lines 67–68). The second game never
   writes channel 6's `$B6` from the 68000. The DAC also ignored channel 6's
   panning, which the YM2612 applies to it.

Timing: the second game's sample loop has the first game's structure, so the
EXP-0020 periods hold (repeat 219 T-states, H→L 194, L→H 238, plus 13 per
delay). Reads from the ROM window cost the real Z80 68000-bus waits that the
model leaves out (about 1% of a period; not measured).

## Changes

- `src/mdrt/md_dac.[ch]`: `md_dac_lookup` finds the table base and the
  bank-count loop in the driver's code (`FD 21 nn nn FE 05`;
  `2A FA 1F DD 21 nn nn DD BE 00`), follows the driver's paths and bank
  steps, and returns the sample in Z80 RAM or in the 32 KiB ROM bank, with
  the `$B6` flag. `md_dac_request` takes the ROM; `md_dac_run` reads where
  the request found the sample. Without the driver's code (synthetic tests)
  it falls back to `$019B`.
- `src/audio/ym_scsp.[ch]`: banked samples are cached in sound RAM, eight
  32 KiB images from `0x20000`, sent in 256-byte chunks the first time a
  sample uses them. A play entry carries the sound RAM address its offsets
  count from. `ym_scsp_reg` writes a register without moving the 68000's
  address latch. `$B4`–`$B6` reset to `$C0`; the DAC slot takes channel 6's
  panning. `ym_scsp_init` clears the DSP program (see below).
- `tools/audio/scsp_seq68k.py` (regenerated `scsp_seq68k.inc`): the player
  keeps that base (`BASE`, state offset 120) and adds offsets zero-extended,
  so a banked sample may end at its bank's end (offset `$8000`).
- `saturn/port/saturn_sound.c`: requests use `md_dac_lookup` with the
  cartridge and apply the driver's `$2B`/`$B6` writes. The bench report's
  report adds `CACHE BAD n AT x`: cached bytes that differ from the ROM at
  the end of the route (see the horn, below).

## Host checks (Confirmed, Host)

- First game: the `--dac-log` of a 9,024-frame route is byte-identical to
  the old model's (413,626 writes).
- Second game: 0 → 1,119,111 DAC writes in 396 plays. Each request's decoded
  values average 127–130, as centred DPCM should.
- `tests/c/test_md_dac.c`: second-game layout (local `$01BF`, two banks, a
  window past the ROM). `tests/c/test_ym_scsp.c`: banked plays, one ending at
  the bank's end, match `md_dac` value for value through the C reference
  player and through the 68000 program on the mdrt core; init clears the DSP
  program. `pytest` 278 passed.
- The real request stream through the Saturn path on the host
  (`analysis/replay.c`, `analysis/cpu68.c`, `analysis/mix.c`; they include a
  copy of `tests/c/test_ym_scsp.c` with `g_rom` enlarged to 2 MiB, saved as
  `test_copy.c`): every play in frames 2000–2800 matches `md_dac`; the
  68000 program equals the reference over the first `$8A` (0 of 4,096 ring
  bytes differ); at all 404 requests the DAC is on with send `A000`.
- The sound CPU's cost per frame of the busiest synthetic sample rose from
  at most 76,360 to 76,566 cycles of 188,160.

## Saturn emulator (Mednafen 1.32.1, muted, 4 MiB RAM cartridge)

Image: `GAME=sor2 PORT_BENCH=1 BENCH_PACED=1 BENCH_CHECK=1 TIMING=transfer
PORT_SSHOFF=1 NATIVES=1 saturn/port/build.sh`. Control: the same build of
`989fb48` in a worktree; its BIN SHA-256 `7e486b4e…` equals EXP-0053's
console image. Fixed image (with the DSP clear): BIN `0c035ae0…`, High WRAM
end `0x060DF050`.

Full cache mode (`FAST=1 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full'
tools/saturn/run_bench.sh …`): `INSNS 57501790`, `WRAM 3CE1334A`,
`VDP2 MAPS 9C7EB20B`, `TILES BAD 0`, `CHECKS 900 ALL OK`, `SOUND 5351 TRIES 1`.
Step / conversion ticks per frame against EXP-0052: boot 2120/80 (2117),
street 2618/295 (2610), stage 2256/123 (2244), quieter fight 2019/74 (2007),
stage 2329/164 (2320), alley 2534/198 (2528); V-Blanks 2649/600/2999/600/1800/600.
About 10 ticks a frame more, from the sound CPU's decoding (Hypothesis:
sound RAM contention).

`DSP 0000/100`: the port starts with a 100-step DSP program in the SCSP,
left by the BIOS. Register `0x402` reads 0 in Mednafen.

Audio: `KEEP_AUDIO=1 MEDNAFEN_ARGS='-ss.cart extram4' tools/saturn/run_bench.sh
… 165` (48 kHz) for the control, the fix without the DSP clear and the fix
with it. Analysis in `analysis/` (numpy from the uv cache:
`uv run --offline --no-project --with numpy python …`):

- Waveform match (`probe3.py`, 100 Hz–4 kHz, 150 ms of the model's render
  against each capture near the play's time; `probe.py` maps guest time to
  capture time from the `$95` plays): local drums `$81` 0.61 vs control
  0.28 (fixed ahead on 98% of 81 plays), `$83` 0.52 vs 0.32, `$A5` (voice)
  0.30 vs 0.12, `$95` 0.61 vs 0.06.
- Power over the control while the model's sample sounds (`excess.py`,
  each capture aligned to the first by the shared music around each play),
  without → with the DSP clear: `$81` +2.21 → +1.89, `$83` +0.51 → +0.49,
  `$A5` +1.04 → +1.15, `$94` +0.86 → +0.75, `$95` +0.67 → +0.73, `$8A`
  +0.92 → +1.26, `$8D` +0.18 → +2.44, `$8C` +0.02 → +0.13, `$8B` +0.02 →
  +0.02 (one play).

So drums, voices and cries now sound (Confirmed, Saturn emulator). The
weak results for `$8A`–`$8D` and the change between runs were the cache
being overwritten, found next.

## The horn: two writers over the cache (Confirmed, Host and Saturn emulator)

Colin heard a horn-like sound 2 s into the street clips. It is a 197 Hz
sawtooth (harmonics 393, 590 Hz) where the Genesis Plus GX reference
(`local/genesis/step_core --audio`, rebuilt from `tools/genesis/step_core.c`;
`--dump-state` per frame shows the Z80 playing index `$14` = `$95` at frames
2,328 and 3,408, as the model) has the `$95` sample at about 355 Hz. DPCM
decoded from zero bytes gives such a sawtooth. The first `$95` (frame 2,328)
sounded right on the Saturn; the second did not.

A bench report check of every uploaded chunk against the ROM
(`ym_scsp_dac_cache_check`) showed `CACHE BAD 11768 AT 20000`: all of slot 0
(bank `$060000`) wrong, slots 1 and 2 right; uploads read back right at
once; the region first went bad at frame 2,899–3,015 and then held what
sound RAM held before the upload (boot-time BIOS text "DSP - 3 Band
Ana…", or a test pattern written at start). Two causes:

1. **The ring wrap's zero count.** On the host, the sound CPU program run
   over the game's real requests from boot (`analysis/long68.c`, with
   stray-write logging) wrote 114,688 bytes above the ring from SCSP sample
   1,158,533, at `wrap_copy` (PC `$08D6`). When the ring pointer ends a pass
   exactly at the ring's end, the spill count is 0; `subq.w #1` makes it
   `$FFFF` and `dbra` copies 65,536 bytes from `0x17000` down by 4 KiB, over
   `0x16000`–`0x26FFF`. The bug dates from EXP-0033 (before the cache it
   only put about 93 ms of stray data into the ring now and then). Fixed: a
   zero count copies nothing. A separate overrun of the ring fill on long
   idle gaps (9,000–20,000 samples) was also fixed: gaps of 128 samples or
   more go through a fill that wraps (`fill_n`), and `fill_to` uses it. The
   busiest synthetic sample's sound CPU cost is at most 83,184 cycles a
   frame (76,566 before) of 188,160. Tests: `test_wrap_at_ring_end` and
   `test_player_long_gap_stays_in_ring` fail on the old program and pass.
2. **The BIOS DSP program.** With the wrap fixed and the DSP program clear
   removed, `CACHE BAD 2806 AT 36C00` (slot 2); with the clear, `CACHE BAD 0`.
   The program the BIOS leaves (100 steps) writes its ring buffer from about
   `0x30000`. Register `0x402` reads 0 in Mednafen, so its exact range is
   not known. Moving the ring buffer to `0x7C000` changed nothing measurable
   and was dropped.

Final image (BIN `87b6cb83…`): `CACHE BAD 0`, `CHECKS 900 ALL OK`, digests
unchanged, street 2624 + 296 ticks (full cache). At the horn's place the
fixed build has 363–380 Hz (RMS 2,532) where the reference has 343–363 Hz
(RMS 2,663). Banked samples play about 5% high: the reference prefers
0.93–0.96× speed on 11 banked plays, while local samples match at 1.0×
(Supported): the Z80's 68000-bus waits on ROM-window reads, not modelled.
Clips: `local/mdrt/exp54/sor2-fixed2{,-street}.wav`,
`sor2-reference-gpgx-street.wav`.

## YM2612 LFO (Confirmed, Host; Saturn emulator for no regression)

On the route the second game uses pitch LFO only: FMS 4 on channels 1–2
(`$B4`/`$B5` = `$C4`, `$84`, `$44`), FMS 3 on channel 4, AMS always 0, and
`$22` = `$08`, `$0C`, `$0D` (3.98, 6.88, 9.63 Hz). `ym_scsp` now maps it to
each slot's LFO word (slot offset `0x12`): rate to the nearest SCSP step,
pitch depth (FMS) on all four slots of the channel, amplitude depth (AMS)
on operators with AM on (`$60` bit 7), triangle waves. SCSP steps from
MAME's `src/devices/sound/scsp.cpp` (`LFOFreq`, `PSCALE` in cents,
`ASCALE` in dB; read 2026-11-27, no revision shown on the raw page):
YM rates 0–7 → LFOF 18, 20, 20, 20, 21, 22, 28, 30; FMS 1–7 → PLFOS 1, 1,
2, 2, 3, 4, 5; AMS 1–3 → ALFOS 3, 5, 6. The YM2612 has one shared LFO; each
SCSP slot runs its own, so the operators of a channel are not phase-locked
(not modelled). Test: `test_lfo` in `tests/c/test_ym_scsp.c`.

Mednafen, full cache, image BIN `9491565e…`: digests and `CHECKS 900 ALL OK`
unchanged; street 2632 + 296 ticks (14 more than without the LFO: more
queued register writes, `RQ 16A`). Listening clips
`local/mdrt/exp54/sor2-after-lfo{,-street}.wav`. Whether the vibrato depth
and rate sound right is not measured.

## Next

- Listen on the console.
- Model the ROM-window read waits (about 5% on banked samples).
