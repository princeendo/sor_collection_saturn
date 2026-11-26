# EXP-0030 — Game sound in the Saturn port

PORT-001, 2026-11-26. Confirmed in the Saturn emulator (Mednafen 1.32.1,
quiet profile, `-sound.volume 0`, audio analysed offline) and on the host.
Not checked on hardware.

## Change

1. **Sound callback.** `md_system_t` gains a `sound_write` callback. The bus
   calls it for every YM2612 port write (ports 0–3) and SN76489 write (port
   `MD_SOUND_PSG`). So does the native YM2612 write kernel of EXP-0027, which
   first publishes the instruction's time in `io_cycles`. The callback is
   `NULL` by default. It replaces EXP-0028's compile-time `MDRT_SOUND_LOG`
   hook, so `run_mdrt --sound-log` now works in every build.
2. **Port glue.** `saturn/port/saturn_sound.c` stops the sound CPU and starts
   `src/audio/ym_scsp.c` after `md_system_init`. After every emulated frame,
   shown or not, it drains the Z80 DAC model's writes for the frame (EXP-0021),
   converts their times to YM samples in 32 bits, and flushes the translator.
   It runs inside the frame's step time, so benchmarks count its cost.
   `PORT_SOUND=0` (`SOUND=0` to `build.sh`) builds without it.

## Checks

- The host sound log of the 2,580-frame route is byte-identical through the
  callback in both builds. In the interpreter build it matches the EXP-0028
  log. The translated build, with the YM kernel reporting writes, gives the
  identical log, timestamps included. That also confirms the kernel's
  per-write timing.
- Host parity on the combat route: `PARITY OK`. 103 tests pass.
- The first Saturn run ended with the right instruction and cycle counts
  but a different work RAM digest (`C17E5BB9`) and map digest. The DAC drain
  buffer (128 × 16 bytes) was on the master SH-2 stack and overflowed it.
  With the buffer static (32 entries), the run matches the reference
  (`20D29C91`, `61F5428E`, 0 tile mismatches). **Keep large arrays off the
  master stack.** The bench image's High WRAM end is `0x060F7A10`, 1.5 KiB
  under the build limit. The profiled build no longer fits.

## Speed and cost (paced 2,580-frame route, raw `sound2.AhjcDI`)

Every window still used exactly one VBlank per frame (100%). Mean 68000-step
ticks per frame, including sound:

| Window | No sound (EXP-0027 `ym`) | DAC drain only (`drain-only`) | Full sound | Frames shown |
| --- | ---: | ---: | ---: | --- |
| boot | 1,327 | 1,327 | 1,400 (+73) | 353 / 360 |
| title | 1,412 | 1,505 | 1,680 (+268) | 729 / 740 |
| stage1 | 1,432 | 1,568 | 1,793 (+361) | 802 / 820 (was 808) |
| combat | 1,553 | 1,890 | 2,316 (+763) | 644 / 660 (was 658) |

In combat, the DAC model's drain costs about 340 ticks per frame for about
220 samples. Translation costs about 420. Most of that is the DAC: about
735 single-byte sound RAM writes per frame over the B-bus, plus per-event
calls. The FM part is about 7 SCSP register writes and 12 YM writes per frame.
EXP-0029's player measured 0.12 refresh. That did not include the DAC model,
and it ran outside the game.

Bench ISO SHA-256
`c793ee06d537dfb20210ba0fe2a4d564ef0af316404912c9e5913ffa8c212148`, BIN
`9ceaf622ab61bd2efcca633fa4bf88ca8b3af69e53275ab0f9480176c08e0653`.

## Sound

Mednafen's recording of the benchmark route was compared with Genesis Plus
GX's for the same route. Route frame 1 lies about 14.0 s into the Saturn
recording, after the BIOS boot sounds. Over the whole route, loudness
r = 0.974 and brightness r = 0.693.

The best alignment drifts from +260 ms to +370 ms over 28 s. Pacing runs one
game frame per Saturn refresh (about 59.83 Hz NTSC), against the Mega Drive's
59.92 Hz. Music therefore plays about 0.16% slower, with the pitch unchanged.
That accounts for about 45 ms of the drift. The rest is unexplained.

Realigned every 4 s, loudness r is 0.77–0.99 through the title and Stage 1,
and about 0.42–0.47 in combat. Combat drops and catches up the most frames.
Frames run back to back reach the SCSP together, which jitters FM timing by
up to a frame. The DAC is timed by the SCSP clock and is not affected.

The playable image (High WRAM end `0x060F2170`; ISO
`681d21a0b4f7c72618bd69feb31658c314895d0ee4add06ef9a195979123cc90`, BIN
`008242d4085bcbc4de8ded10b8a0bdc45ab9f1b3ca8411ad12db33c6865422e9`; raw
`playable.8bYOlQ`) boots into the opening narration. Its music plays
continuously from about 18 s into the recording.

Untracked listening copies of route seconds 11–43 are in
`local/mdrt/exp28/listen/`:

- `5-in-game-route-saturn.wav`
- `6-in-game-route-reference.wav`

## Open

- Sound costs up to 0.22 refresh of master SH-2 time per frame in combat. It
  could be made cheaper on the master, by staging the DAC ring in RAM and
  copying words, or moved with the DAC model to the slave SH-2.
- FM timing jitter on caught-up frames.
- Hardware.
