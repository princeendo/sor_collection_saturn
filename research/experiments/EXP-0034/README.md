# EXP-0034 — First console run of the port

PORT-001, 2026-11-26. Prepared; awaiting Colin's Satiator run.

## Images

Built from commit `65eb246` and packaged in the ignored folder
`build/hardware-port-65eb246/`. Both carry the cartridge image, so they stay
out of version control.

| Image | Folder | CUE SHA-256 | BIN SHA-256 |
| --- | --- | --- | --- |
| Playable | `sor1-play/` | `4a097f6e…3d6712` | `3d3d704e7d8ed895d13034a5ca0a00c5c25202ddec6b58e693c82a324323c27a` |
| Route benchmark | `sor1-bench/` | `93e3a277…0694b9f` | `ebbb003aace4014d9a7e8370634b98e10bcb60bac0ded4afa4fe8e70fc3cda67` |

- **Playable.** This is the same build as EXP-0033's: its BIN hash matches.
- **Route benchmark.** It is built with `PORT_BENCH=1 BENCH_PACED=1
  BENCH_COMBAT=1` and **without `BENCH_DUMP`**, because the dump writes over
  the console's internal backup RAM.
  - In Mednafen (raw `local/mdrt/hw1/raw/nodump.84S8qX`) it finished with
    the reference digests (`20D29C91`, `61F5428E`, 0 bad tiles).
  - Every window had as many VBlanks as frames, with the same step times as
    EXP-0033.
  - Backup RAM was untouched: only the BIOS format header was present.

## What to record

Besides the [hardware acceptance](../../../docs/hardware_acceptance.md)
fields (model, region, Satiator firmware, cartridge):

**Route benchmark.** It runs by itself, about 45 s after boot. Photograph
the final table.
- Did it reach the table?
  - **WRAM `20D29C91`, VDP2 `61F5428E`, tiles bad 0:** the emulated game
    ran identically on the console.
  - **The VB column against FRAMES (360, 740, 820, 660):** equal means 100%
    speed. A higher VB count means slowdown.
  - **STEP/F and MAX:** the console's emulation cost, against Mednafen's
    1,354 / 1,475 / 1,500 / 1,655.
- Listen during the run:
  - Music present?
  - Drums present and in time?
  - Any crackles, stutters or dropouts, above all in the final combat
    section?

**Playable.**
- **Opening narration:** music starts about 18 s after power-on in Mednafen.
- **Title, then Stage 1, played for a minute or two with port 1:**
  - Does movement feel smooth or slow?
  - Is the picture right?
- **Sound:**
  - music tempo and pitch;
  - drums in time with the bass;
  - effects (punches, pickups);
  - any noise, hanging notes or silence.

## What it tests

- The emulation and frame pacing on real SH-2 timing.
- The sound CPU's sequencer:
  - its clock (slot 29 at OCT 7 with LEA `0xFFFF`, read from the slot
    monitor);
  - its load: up to 40% of the 68000 on mdrt's core, with no wait states.
- Sound RAM traffic from both processors over the B-bus.
- Silence or a wrong tempo would point to the clock or the sound CPU
  start-up. Crackling drums under load would point to the 68000 falling
  behind.

## Result

Pending.
