# An option that plays every *SoR2* sound effect (study, 2026-12-26)

Colin, 2026-12-26: "Keep the original for now but investigate. I like the idea of this version having the ability to preserve all the sounds."
Nothing is built. The default stays the cartridge's behaviour (D-156).

## What is lost today (Host, `1p-brawl` to tick 15,490, 16 kinds of effect)

| FM and PSG effects that may sound at once | Start | Cut an earlier one | Refused | Same effect twice in a tick |
| --- | ---: | ---: | ---: | ---: |
| 1 | 442 | 271 | 61 | 12 |
| 2 | 500 | 123 | 3 | 12 |
| 3 | 503 | 16 | 0 | 12 |
| 4 | 503 | 0 | 0 | 12 |

A simple model, **not** the driver: one pool for all 515 requests, priority as in the driver, and each effect as long as the driver wrote for it (5 kinds, seen alone in the run) or 30 ticks (the other 11, assumed).
So its first row is not D-156's count, and "4 are enough" holds for this route and these lengths only.
Of 299 voices, 182 come within 30 ticks of the one before and may cut it; 51 of these are in the same tick.

## What would fit (Modelled)

- **Streamed only.** The stream has slots 0 and 1, the PSG 28 to 31. FM channels 3 to 6 would take slots 2-5, 8-11, 14-17 and 20-23: four effects at once.
  Slots 6, 7, 12, 13, 18, 19 and 24 to 27 stay free for voices. In Synthesized the music uses all six FM channels: no room.
- **The driver** has one FM block for effects, in the game's work RAM. The option needs three more, kept outside it, so that the default's work RAM stays equal to the cartridge's.
- **Channel 3's special mode** (38 of the 50 FM effects) gives each operator its own frequency. `ym_scsp` has it for that channel alone; the other three would need it too.
- **Time.** With one effect channel the sound step took 155 ticks of a frame's 3,507 on average and 375 at most in the last 512 frames of a whole Streamed `2p-ab-brawl` (code of `bb53e484`); an earlier slice's costliest effect frame spent 382 ([m2.3-audio.md](m2.3-audio.md)). Four channels were not measured.
- **Level.** Effects and voices add up over the music and may clip; they would have to be turned down or measured.

## To decide before building

1. Whether voices may overlap too, or only hits. Two shouts of one player at once may sound wrong.
2. The time in the busiest frames (gate: no new late frame on `2p-ab-brawl`).
3. *SoR1* and *SoR3* have other drivers and would need their own study.
