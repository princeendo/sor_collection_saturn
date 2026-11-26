# EXP-0034 — First console run of the port

PORT-001, 2026-11-26. Route benchmark run on the console by Colin
(Satiator); playable run in progress.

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

## Result: route benchmark on the console

Colin's photo of the final table (untracked copy:
`local/mdrt/exp34/photos/bench-console.jpg`), against Mednafen:

| Window | Step/F console | Step/F Mednafen | Max | Conv/F | VB / frames |
| --- | ---: | ---: | ---: | ---: | --- |
| boot | 1,836 | 1,354 | 9,630 | 93 | 359 / 360 |
| title | 2,237 | 1,475 | 8,540 | 124 | **747 / 740** |
| stage1 | 2,185 | 1,500 | 11,479 | 103 | 820 / 820 |
| combat | 2,526 | 1,655 | 5,926 | 161 | 660 / 660 |

| Total | Console | Mednafen and host |
| --- | --- | --- |
| Instructions | **30,183,287** | 29,947,588 |
| Cycles | 330,144,578 | 330,144,588 |
| Work RAM digest | **`36489A04`** | `20D29C91` |
| VDP2 map digest | `61F5428E` | `61F5428E` |
| Tile store mismatches | 0 | 0 |

- **It ran to the end.** Boot, Stage 1 and combat kept one refresh per
  frame. Title took 747 refreshes for 740 frames (99%).
- **The master SH-2 is slower than Mednafen's model:** 36–53% more ticks per
  frame. Combat still fits the 3,507-tick budget.
- **The emulation diverged.** It ran the same emulated cycles, but 235,699
  more 68000 instructions (+0.8%) and ended with a different work RAM
  digest. The final frame's VDP2 maps and the tile store matched.
  - The game took a different path somewhere, perhaps more idle-loop
    iterations.
  - Something on the console fed the emulation an input that Mednafen's
    run did not.
- **Ruled out so far:**
  - **Uninitialized RAM.** Yaul's crt0 zeroes `.bss`; `md_system_init`
    clears work RAM, the system state and the VRAM copy in Low WRAM.
  - **A damaged cartridge image.** The 16-bit ROM checksum passed, or the
    port would have stopped at a magenta screen.
- **Still open:**
  - The region the port read from pad 1's L button at boot (Japanese mode
    changes the region register).
  - Cache or DMA behaviour that Mednafen does not reproduce.

## Diagnostic images

`BENCH_CHECK=1` adds a checksum of the work RAM every 10 frames (258
checks), compared with the host route's (`tools/saturn/bench_check.py` on
`run_mdrt --wram-trace`; the host's last frame gives `20D29C91`). The final
screen adds the region register, the number of checks, and either `ALL OK`
or the count of bad checks with the first bad frame and both checksums.

Packaged in `build/hardware-check/`:

| Folder | Build | BIN SHA-256 | Mednafen |
| --- | --- | --- | --- |
| `SOR1-CHECK` | paced, as the route benchmark | `b28d12201963156d0f758b941073567559e73c326aa38546fa073af68e316342` | region A0, 258 checks, all OK |
| `SOR1-CHECK-FREE` | unpaced: frames run back to back | `4e2f596369112b0524d313d85e4e9be7f43096265685fcdc21fb3ea2322a7acd` | region A0, 258 checks, all OK (before the screen layout change) |

- **Bad at frame 10:** the divergence starts at boot, for example from the
  region.
- **First bad check later:** it brackets the divergence to 10 frames.
- **Paced bad, unpaced good:** the divergence depends on timing.
