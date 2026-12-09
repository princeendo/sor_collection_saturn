# INV-003 — *SoR2* effects and voices in Streamed mode

**Date:** 2026-12-09. **Tier:** Host (the reference `run_sound` running the
cartridge's own 68000 driver, `ymfm` renders, ROM code reading) and
Modelled (CPU and slot figures). No Saturn emulator or console run.
Contract: [agent_execution_plan.md, INV-003](../docs/agent_execution_plan.md#inv-003-determine-complete-streamed-effects-representation).
Figures: [inv-003-streamed-effects.json](inv-003-streamed-effects.json).

**Result: success, with Approach 2 (live effects); Approach 1 (pre-rendered
PCM) does not fit.** `Q-003` is not triggered: Approach 2 fits the bank and
the slots, and Approach 1 is not a candidate at any rate.

- **Census.** The game makes 4 request classes: control `$0000`–`$0002`,
  music `$01xx`, voices `$02xx` (53, all DAC) and effects `$04xx` (50, all
  FM) plus `$074C`–`$074F` (4, all PSG noise). Classes `$03xx`, `$05xx` and
  `$06xx` are never requested. **Confirmed, Host (ROM scan).**
- **Hardware per class.** Every FM effect plays on YM2612 channel 3, and
  every PSG effect on the noise channel. Every voice is one Z80 sample. So
  at most **one FM channel, one noise voice and one DAC voice** sound as
  effects at a time. **Confirmed, Host** (55 + 55 injected runs, and the 250
  call sites all pass `D1 = 0`).
- **Approach 1 (pre-render FM/PSG to 8-bit mono PCM)** needs **797,121 B**
  at 16 kHz (1,098,558 B at 22.05 kHz) for the 54 game effects, against
  **79,922 B** of headroom. The deficit is 717,199 B, or 684,431 B with the
  unused 32 KiB tail. `$074F` (4.64 s) also exceeds one slot's 65,535
  samples at 16 kHz. **Confirmed, Host.**
- **Approach 2 (the native effect sequencer drives SCSP FM and noise slots
  live)** uses 4 slots for the FM channel, slot 31 for noise and one PCM
  slot for the voice. In Sound RAM it needs a 2,048 B sine table in the
  free part of the PSG waves region, plus the 57,337 B white-noise table in
  the bank. The bank then holds 337,863 B of 360,448 B, leaving **22,585 B**.
  No effect uses LFO, SSG-EG or AMS/PMS; 39 use channel-3 special mode, which
  `ym_scsp.c` models. **Supported, Host (features) and Modelled (fit and
  CPU).**
- **Control requests change the contract.** `$0000` is a **pause**, not a
  stop: the start button in a stage sends it, and `$0002` (unpause, stage
  and Duel) resumes the music at the same note. The current slice stops the
  stream on `$0000` and ignores `$0002`, so after a pause the stage music
  stays silent until the next music request. **Confirmed, Host.**

## Inputs and tools

- ROM `local/inputs/streets-of-rage-2-usa.md`, SHA-256
  `4a314edbfee92282850fe95c4c764921916efd9d3c2277fdec2581279b1369b1`.
- Repository at `a492e843` plus this record's tool. Apple clang 21.0.0
  (`clang-2100.3.34.2`) built `run_sound` and `render_stream` (the
  `render_bgm_streams.tools_dir` recipe). The renders use `ymfm` from
  `local/vendor-src/ymfm`.
- New tool: `tools/audio/sor2_sfx_census.py` with
  `tests/unit/test_sor2_sfx_census.py` (synthetic, 3/3).

```sh
UV_NO_SYNC=1 ./invenv.sh python -m tools.audio.sor2_sfx_census table local/inputs/streets-of-rage-2-usa.md
UV_NO_SYNC=1 ./invenv.sh python -m tools.audio.sor2_sfx_census measure \
    local/inputs/streets-of-rage-2-usa.md build/inv003 build/inv003/census.json
```

`measure` injects each request into the paused Stage 1 of the
`bgm_tables.json` route, which is silent there (frame 2,200, through
`--snd-inject` and `--snd-base`). It logs the driver's writes for 600 frames
and renders them with `ymfm` at 32 kHz and 16 kHz. It then subtracts a
render of request `$0500`, which the driver ignores, so the paused stage's
own constant output (peak 504) is removed. An effect lasts until its last
sample above ±32 (−60 dBFS). It "ends" when the driver stops writing at
least 30 frames before the window closes. The default list is `$0420`–`$0456`
and `$0720`–`$0756`, 110 runs taking about 6 minutes.

## The request decoder ($040008 → $040192)

Read from the listing (`tools.host_ref.m68k.listing`, `$040192`–`$040A80`).
**Confirmed** by the injected runs where they apply.

| Request | Handler | Does | Game uses |
| --- | --- | --- | --- |
| `$0000` | `$040262` | Keys off every YM channel and silences the PSG (`$0409FE`, `$040C16`), then sets bit 0 of `$FFA00C`. While that bit is set, the music entry `$040000` runs no channels. The effects entry `$040004` keeps running. | Pause (`sor2_stage_dispatch.c:98`), title, options (sound test stop) |
| `$0001` | `$040270` | Fade out: `$FFA008` = 2, `$FFA009` = `$7E` | Stage and area ends |
| `$0002` | `$040406` | Clears the pause bit and marks every music channel to resend its registers | Unpause (`sor2_stage_frame.c:229`, `sor2_duel_frame.c:149`) |
| `$0003`–`$0006`, `$00E0`+ | `$040292`… | Faster fade, fade cancel, other flags | Never |
| `$01xx` | `$040488` | Music, sound table entry xx | — (the slice's `.ADP`) |
| `$02xx` | `$0409AC` | Z80 sample `$8A + xx` to `$A01FFF`; sets `$FFA514+$19` (holds the music's drums, D-054). No priority: always replaces. | 30 literals, tables, sound test (`$0200`–`$0234`) |
| `$03xx` | `$0405FA` | Entry xx on both FM effect blocks | Never |
| `$04xx` | `$04068C` | Entry xx, slot `+$12`, on FM effect block `$FFA5B4 + $A0·(D1 xor 1)`. With D1 = 0 that is `$FFA654`, YM channel 3, priority byte `$FFA00E`. The music's channel-3 block is flagged overridden. | 36 literals, tables, sound test |
| `$05xx` | — | Ignored (returns D0 = −1) | Never |
| `$06xx`, `$07xx` | `$040780`, `$0407FA` | Entry xx, slot `+$16`, on PSG effect block `$FFA794`, priority byte `$FFA010` | `$074C`–`$074F` only |

**Priority.** An effect starts only if its header priority (byte +9, 0–10
in `$20`–`$56`) is at least the playing effect's on that channel. The FM
end (`$041D4C`) or PSG end (`$04261E`) clears the byte. **Confirmed (code
reading).**

**D1.** All 250 `JSR`/`JMP $040008` sites set `moveq #0,d1` before the call
(226 `JSR`, 24 `JMP`; ROM scan). The native boundary
`sor2_sound_request(uint16_t)` drops D1 safely: M2.3-audio may fix it at 0.

**The sound table** at `$0429CE` holds 256 longs: entries `$00`–`$1B` are
music, `$20`–`$56` are 55 effects (`$053C92`–`$055908` plus the last entry),
and `$80` and up run into data. An effect header has the priority at +9 and
four 4-byte slots at `+$0A`/`+$0E` (class `$03`), `+$12` (FM) and `+$16`
(PSG). Each slot holds sequence offsets from +9.

## The game's request set

The literal operands of all 250 call sites (`move.l #imm,d0` /
`move.w #imm,d0` / `moveq`) give 238 literals. The other 12 come from
tables and the sound test:

- `$00xx`: `0000 0001 0002`.
- `$02xx`: 30 literals; the tables `$00AE0E`, `$00BC78`, `$00C256` and
  `$00CDAA`; and `$020A + random(2)` at `$00E6E2`.
- `$04xx`: 36 literals, the tables, and `$042E` (items).
- `$07xx`: `074C 074D 074E 074F`.

The options screen's sound test (`sor2_options_screen.c`, `$00FA92` and
`$00FB1A`) plays every effect `$0420 + v` (v = 0–`$31`, skipping
`$044C`–`$044F` and `$0455`) and every voice `$0200`–`$0234`. So:

- **Effects the game can request:** `$0420`–`$044B`, `$0450`–`$0454`,
  `$0456` (50 FM) and `$074C`–`$074F` (4 PSG). Entry `$55` is never
  requested. As `$0455` it loops (still writing at 600 frames, 11 s
  rendered).
- **Voices:** `$0200`–`$0234`, 53 samples (Z80 `$8A`–`$BE`). All of them
  are in today's `SFX.PAK`: 58 entries (`$81`–`$85` drums plus the 53),
  53 unique, **280,526 B**, unchanged (`pack_sor2.sfx_pack`).

The hit sound a move passes in D7 (`$004E58`, `$0050FC`) comes from attack
data. Only the `$02xx` and `$04xx` values in the sets above are known to
reach it. A value outside them would show as a request the table does not
classify. M2.3-audio's request soak should count those (Unknown, none
seen).

## Measurements (Host)

Per request: [inv-003-streamed-effects.json](inv-003-streamed-effects.json).
The 54 game effects:

| | FM (`$04xx`) | PSG (`$074C`–`$074F`) | All |
| --- | --- | --- | --- |
| Effects | 50 | 4 | 54 |
| Hardware | YM channel 3 only | Noise only (modes 0, 4, 5, 6) | |
| Sounding time, sum | 44.627 s | 5.193 s | 49.820 s |
| Longest / median | 4.009 s (`$0448`) / 0.822 s | 4.640 s (`$074F`) / 0.251 s | |
| 8-bit mono at 16 kHz | 714,033 B | 83,088 B | **797,121 B** |
| 8-bit mono at 22.05 kHz | 984,051 B | 114,507 B | 1,098,558 B |
| 8-bit mono at 32 kHz | 1,428,065 B | 166,176 B | 1,594,241 B |

- Every one of the 54 ends by itself, within 10 s.
- Four pan, with left ≠ right: `$0425`, `$0428`, `$044B`, `$0450`. The
  others are mono.
- Peaks run 2,425–8,152 of 32,767.
- A 16 kHz render keeps all but 0–3.1 dB of the 32 kHz energy. Six lose
  more than 1 dB: `$0424` 3.10, `$0434` 2.95, `$042E` 2.78, `$043E` 2.59,
  `$0436` 1.32, `$0421` 1.09.
- Register use after the request, from the 59 logs: 39 FM effects write
  `$27 = $40` (channel 3 special mode) with per-operator frequencies
  (`$A8`–`$AE`). None turns the LFO on (`$22` bit 3), writes SSG-EG
  (`$90`–`$9F` bit 3) or sets AMS/PMS (`$B4`–`$B6`). The PSG effects use
  noise modes 0, 4, 5 and 6, none of which takes tone 3's rate.

### One specimen per class

| Class | Specimen | Host result |
| --- | --- | --- |
| FM | `$0439` (timer warning) | 282 YM writes, channel 3, writes end 26 frames after the request, 0.455 s sounding, peak 4,473 |
| PSG | `$074C` | 33 PSG writes, noise, 0.151 s, peak 2,578 |
| DAC | `$0203`, `$0233` | 4,998 and 2,680 DAC writes logged. The `ymfm` render is silent here (DAC writes go through register `$2A`; not chased). These samples are `SFX.PAK`'s, checked by M2.1b's `dac_ref` gate and D-054. |
| Control | `$0439` then `$0000` 10 frames later | The effect's writes go on after the pause (124 writes in frames 2,211–2,226), as `$040004` keeps running |
| Control | `$0101`, `$0000` at +300, `$0002` at +600 | No key-on while paused. After `$0002`, 290 of 290 frames of key-ons equal the uninterrupted run's frames from the pause point; only 221 equal a restart |
| Control | `$0101`, then `$0001` at +600 | Music writes end 187 frames (3.12 s) after `$0001`; last key-on 183 frames after |

The control runs used `run_sound --snd-inject 2200 N COUNT --snd-list FILE
--sound-log LOG` on the same route. Their logs were deleted after the
counts.

## Approach 1 vs Approach 2

| | Approach 1: pre-rendered PCM | Approach 2: live FM + noise |
| --- | --- | --- |
| Bank bytes added | 797,121 at 16 kHz (8-bit) | 57,337 (white noise) |
| Bank total / limit | 1,077,647 / 360,448: **over by 717,199** | 337,863 / 360,448: **22,585 free** |
| Other Sound RAM | — | 2,048 B sine at `0x01800`–`0x01FFF` and the 16 B periodic noise, both in the PSG waves region (it holds only the 64 B square at `0x01000`) |
| SFX.PAK entries | 58 + 54 = 112 of 128 | 58 (unchanged) |
| Slots | 3 PCM | 4 FM (bases s, s+6, s+12, s+18 with s ∈ 2–9, as `ym_scsp` spaces operator stages) + slot 31 (noise) + 1 PCM voice |
| Master SH-2 per frame | Starting a slot | The native `$040004` effect blocks, plus converting one YM channel and the noise to slot registers. Modelled: below D-034's 420 FRT/128 ticks, which translated every channel plus the DAC ring. Not measured. |
| 68EC000 | Unchanged | Unchanged: the SH-2 writes slot registers once per frame, which is the 68000 driver's own once-per-VBlank cadence. `scsp_drv68k` owns slots 0–1 only. |
| Fidelity | The `ymfm` render | `ym_scsp.c`'s model (no LFO or SSG-EG; no effect needs them) |

Approach 1 also loses at 8 kHz with 4-bit ADPCM: about 200 KB, still above
79,922 B (Modelled). A hybrid that pre-renders the short effects would
still need the live path for the long ones. So the live path is required
either way.

## The contract for M2.3-audio (Streamed mode)

1. **`$02xx`**: play `SFX.PAK` entry 5 + xx (entries 0–4 are the drums
   `$81`–`$85`; `$86`–`$89` are empty and not packed) on one voice slot. A new voice
   always replaces the playing one. No change to `SFX.PAK`.
2. **`$04xx`, `$06xx`, `$07xx`**: run the native effect channels of
   `$040004` (the FM block `$FFA654`, the PSG block `$FFA794`) with the
   header priority rule above. Their YM/PSG writes become slot settings
   through a Streamed variant of `ym_scsp`, applied once per frame:
   - one FM channel on 4 slots in 2–9 + 6k;
   - noise on slot 31, from a white-noise table in the bank (57,337 B) or
     the 16 B periodic table in the PSG waves region;
   - the sine at `0x01800`.
   `$03xx` and `$05xx` may stay ignored: the game never sends them.
3. **`$0000` pauses** the music stream: slots 0–1 off and the CD read held,
   while the effects keep playing. **`$0002` resumes** the stream at the
   paused position. A `$01xx` while paused starts the new music. This
   replaces the slice's stop-on-`$0000`.
4. **`$0001`** fades the stream out over about 187 frames (Host, `$0101`).
   M2.3-audio checks the curve against the host per track.
5. **D1** is 0 at every call site; the boundary may keep dropping it.
6. **Accepted Streamed differences** (inherent to pre-rendered music;
   Synthesized mode keeps them):
   - The original mutes the music's FM channel 3 while an FM effect plays,
     and the music's PSG channel while a PSG effect plays. In Streamed
     mode the stream keeps them, under the effect.
   - A voice holds the music's drums (D-054). The stream cannot hold them.
7. **Layout change** (`sat_audio_layout.h`, M2.3-audio's file):
   - add the sine (`0x01800`–`0x02000`) and the periodic noise inside the
     PSG waves region;
   - add the noise table inside the SFX bank, after `SFX.PAK`'s data, or
     give it a sub-region;
   - mark slots 2–9 + 6k as the FM effect channel.
   With 22,585 B left, the bank is not grown.

## L/R stop offset (580 samples)

**Hypothesis (code reading and arithmetic; not run).** `scsp_drv68k`'s stop
command (`MB_CMD` 2) runs `zero_rings`. That clears the left ring, the
128-word gap and then the right ring, from `0x2000` to `0x6101` in one
`CLR.W (A4)+`/`DBRA` loop, while slots 0 and 1 keep looping their rings. So
the left channel reaches silence one left-ring clear (4,096 words plus the
gap) before the right. 580 samples × 256 cycles is 148,480 68EC000 cycles
for 4,224 words, or 35.2 cycles a word. The loop takes 22 cycles a word
without wait states, so 35 cycles means about 13 cycles of Sound RAM
waits a word. The plan's fix (key off both slots in one step, then clear)
removes the race whatever the wait. The 3.2 s within ±3 before exact zeros
is not explained (Unknown).

## Not done

- No Saturn build or capture: the SH-2 cost of Approach 2 and `ym_scsp`'s
  match to `ymfm` on the 50 FM effects are M2.3-audio's measurements.
- The fade curve was measured on one track.
- The `ymfm` DAC render was not chased (see the specimen table).
- Effect mixing levels against the stream are not set: the peaks above are
  raw `ymfm` output.

Build files: `build/inv003/` (logs, renders, `run_sound`) was deleted after
the figures were copied here.
