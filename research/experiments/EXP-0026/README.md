# EXP-0026 — Accelerating the cold-boot route

PORT-001, 2026-11-25. Confirmed on host and Saturn emulator. Source,
SDK, host, NA BIOS, cold reset, 1,920-frame USA route, and the meaning
of the timing fields are as in [EXP-0025](../EXP-0025/README.md).
One refresh is 3,507 FRT/128 ticks.

## ROM checksum

Hypothesis: processing sixteen iterations of a ROM word sum together
will bring the checksum inside one refresh. The translator recognizes
ADD.W postincrement / CMP.L / BCC back. It checks the actual ROM and
loop bounds, retains the carry from the last addition in X, and looks
up the exact fetch refresh schedule for the batch. The scalar path
handles the tail, other address spaces, tracing and short CPU slices.

Repeated the previous paced benchmark from its Satiator image and then
rebuilt and ran the candidate, one muted Mednafen 1.32.1 instance at a
time. From the repository root:

```sh
raw=research/experiments/EXP-0026/raw
tools/saturn/run_bench.sh build/saturn-sor1-bench.jgdIDm "$raw" baseline 80
tools/mdrt/route_parity.sh local/mdrt/exp26/checksum local/mdrt/exp25/baseline-digests.txt
PORT_BENCH=1 BENCH_DUMP=1 BENCH_PACED=1 ./saturn/port/build.sh
tools/saturn/run_bench.sh build/saturn-sor1-bench.Rg1XGt "$raw" checksum 70
./invenv.sh python -m tools.saturn.bench_dump summary "$raw"/checksum.*/sav/*.bkr
```

Frame 20 took 1,013 CPU ticks (8,476 before), now one refresh.
Boot/opening speed rose from 64.2% to 73.6%. The title and Stage 1
windows remained about 92%. Both Saturn runs matched the reference
instruction, cycle, WRAM and map totals and had zero tile mismatches.
The host per-frame CPU and work RAM traces and 17 pictures matched
the previous digests. Candidate ISO SHA-256
`74cab164f1f8287acdc1594419a09e20a4f4350b9ed6e0e8fc5f79e52cfca281`.

## Decompression and blank-screen transfers

The stage load spends most of its instructions decoding nibble runs,
literal bytes and overlapping back-references. Hypothesis: compute one
run at a time directly from the live input and retain the fetch schedule
for that path. The translator checks a SHA-256 signature for the entire
instruction range before installing each substitution. At runtime it checks
the address space, remaining CPU slice, and supported operands. Refill
boundaries, short slices and other operands still execute the original
instructions. No input script or precomputed game state enters the port.

The VDP also fills sequential 32-byte tiles together outside the sprite
table. An unchanged tile stays clean. The sprite table and partial tiles
keep individual byte writes, including the paired-byte reversal.

| Paced build | Boot | Title | Stage 1 | Load 1304–1357 | Busy frames shown |
| --- | ---: | ---: | ---: | ---: | ---: |
| Previous baseline | 64.2% | 92.0% | 91.8% | 42.9% | 95/116 |
| Checksum + tile fill + nibble runs | 79.4% | 94.7% | 93.1% | 47.8% | 114/116 |
| + literal and back-reference paths | 88.2% | 96.2% | 95.6% | 60.0% | 114/116 |

Repeat the build, parity and read commands above with labels `symbol` and
`token` (65 and 63 seconds). The BIN SHA-256s are respectively
`d98b72834166b4f59ad6101d77c78d0487f07e6558a156c1a8bfc27e09d7f1f7`
and `ae1998f8129e411aec8a2b73e3e813bd489f390078dc14420c9f44d745049a1f`.
Both matched host parity and Saturn totals with zero tile mismatches.
The next host parity gate (`bus`) also passed with batched Z80 RAM
upload and DMA-busy polling. The latter preserves the final status read
at its actual emulated time; the upload excludes the DAC mailbox.

## Streaming, extended AOT coverage, and transfer kernels

Batching unrolled `MOVE.L` transfers to RAM and the blanked VDP data port
(`stream`) brought the paced 1,920-frame route to 95.4% at boot, 98.4% in menus,
97.5% across Stage 1, and 75.0% over the stage load, with exact host parity and
zero Saturn tile-store mismatches (build `build/saturn-sor1-bench.jXJjZW`,
label `stream`, 56 s).

`BENCH_COMBAT=1` extends that route to 2,580 frames. After frame 1920, hold
Right for 180 frames, Right+B for 120, then alternate Right and Right+B for 30
frames each six times. The host image at 2580 shows enemies and a score of 500.
The `stream` combat BIN SHA-256 is
`eb5f1dbb730bb618acaad5fbba9d8a2528353396e34a65d369b6200c155bb425`; both host
and Saturn end at 29,947,588 instructions and 330,144,588 cycles with zero
tile-store mismatches.

Three further emulator-verified checkpoints completed `EXP-0026`:

1. **`dmalines` (`1bc3c2d`)**: descriptor refills, map transfers, `aot_pow2`
   attribute decoding, blank-display DMA line merging, and 16-iteration DMA
   poll batching (`tools/saturn/bench_dump.py` combat window + `load`/`busy`
   sub-windows; build `build/saturn-sor1-bench.1eoHIe`, ISO
   `549a260988d0536665aac7ce8425ceb6fc4600bcfa74046fb3790939428ba8e2`, BIN
   `2b617d566b216a7b7f9c70eff06248340a37eebe30f4094d9406c9942b88f171`).
2. **`coverage` (`85721aa`)**: lowered `_stream` threshold (8 -> 4), split AOT
   `BasicBlock`s at kernel `NEXT()` targets so `build_regions()` keeps them
   in-region, expanded `saturn/port/sor1_aot_profile.txt` to 2,567 entry points
   across `boot`, `stage1`, and `combat` traces, and translated `DIVU.W`/`DIVS.W`
   with exact `divu_time`/`divs_time` timing (build
   `build/saturn-sor1-bench.GHVq7D`, ISO
   `628ca6ca299d20b2da1d55a381ab202565b8ccc0e6daa7aa1241bf37ca877847`, BIN
   `9f30f3a39a80d626bc6f2e4f45c3393981a058358ecb14c284d88951f3471919`; combat
   `step > 3507` fell 33 -> 3).
3. **`vdp_loops` (`22508d9`)**: added general YM2612 busy-poll fast-forward
   (`BTST.B #7,(An); BNE.S -6` at `0xA04000` with Z80 bus wait before
   `ym_busy_mclk`), paired 32-bit VRAM transfer helpers, plane-strip kernels
   (`0x19808`, `0x1982A`), and the column metatile expander (`0x1955A`; build
   `build/saturn-sor1-bench.8YlvLR`, ISO
   `b53111fbd4ef5690cedec28c5a5088812ca4e682d2fa4d2e842526bd4ef94ac5`, BIN
   `97979852cfeb8b79ecb12ff57c061f7cd2a3746a87b9e05a6851f8202e409668`).

## VDP2 conversion optimization and negative shadow result

Hypothesis: deduplicating VDP2 nametable writes in a 64 KiB Low WRAM shadow
(`0x00240000`) plus adding extra `VDP2_VRAM_CYCP_CPU_RW` slots would cut map
conversion ticks. Result: **rejected**. Title conversion improved (`99.3% -> 99.6%`),
but boot speed regressed (`99.1% -> 98.6%`, frame 80 `conv` `7975 -> 12731`) and
combat conversion slowed (`104 -> 113` mean, `1319 -> 1585` max) because the SH-2
data cache is write-through, so shadow writes stall on the 16-bit Low WRAM bus.
Extra `CPU_RW` slots were also reverted to preserve Sega's single-`CPU_RW`-slot
hardware rule in `docs/architecture.md`.

Instead, `saturn/port/saturn_video.c` keeps direct VDP2 VRAM writes while
preserving `s_map_dirty` across blank-display frames (`s_has_map_dirty`),
computing each unique Mega Drive cell PND once before tiling across 64×64 in
`update_b`/`update_a`, and skipping redundant `update_w` passes when `NBG3` is
already cleared (`s_nbg3_cleared && !has_win && !s_nbg3_has_win`) or updating
only rows `0..27` when already initialized.

## Final verification and paced summary

All checks ran in clean sequential runs on the final tree (`pytest` -> `98
passed`; both 1,920-frame and `--combat` 2,580-frame `tools/mdrt/route_parity.sh`
-> `PARITY OK` matching `local/mdrt/exp25/baseline-digests.txt` with
`vdp=373BEA16` and `local/mdrt/exp26/combat_ref/digests.txt` with `vdp=0CC2B1CC`):

- **Lockstep `BENCH_VERIFY=1`** (`build/saturn-sor1-bench.zHj2Tr`, High WRAM
  end `0x060F0E10`, ISO
  `d0fd64af51678d9b224a42b489fae877883696ae7f93d7fb3dccd2eeaccc308e`, BIN
  `cfe539481c66e1e6cab7a7c83ac0569949b620bcb9a014447949991a8b94272d`, raw
  `verify3.JwUkaI`): `MATCH with the reference route`, `0 tile store mismatches`,
  **frame digest `283C8AA5`** (identical to `SATURN_VIDEO_FULL_SYNC`).
- **Playable `saturn-sor1`** (`build/saturn-sor1.4N3b1P`, High WRAM end
  `0x060EDF00`, ISO
  `9807e9efb4ff9625afc5eada34904510aa9b0362b0df59f422e92d6c8d3ce122`, BIN
  `4396d7d1c9b144c1f14ad65a160fdd438b97f5f8b09619c47ced5d40675462ac`, raw
  `playable.2lnJ4N`): muted Mednafen captures at `t = 20, 32, 44` s and final
  frame verified clean cityscape and opening narration.

| Checkpoint | Boot | Title | Stage 1 | Load 1304–1357 | Busy (116f) | Combat 1921–2580 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `dmalines` (`1eoHIe`) | 98.6% | 99.2% | 98.7% | 84.4% (`step 3553`) | 100.0% (`step 2348`) | 99.4% (`step 2163`, `conv 108`) |
| `coverage` (`GHVq7D`) | 99.6% | 99.3% | 99.4% | 94.7% (`step 2843`) | 100.0% (`step 2296`) | 99.4% (`step 1652`) |
| `vdp_loops` (`8YlvLR`) | 99.1% | 99.3% | 99.8% | 98.2% (`step 2617`) | 100.0% (`step 2301`) | 99.5% (`step 1636`, `conv 104`) |
| **Final 1,920 (`mZlQy1`)** | **99.4%** | **99.7%** | **99.9%** | **98.2%** (`step 2619`) | **100.0%** (`step 2305`) | — |
| **Final 2,580 (`R2gKll`)** | **99.4%** | **99.7%** | **99.9%** | **98.2%** (`step 2617`) | **100.0%** (`step 2300`) | **99.5%** (`step 1636`, `conv 103`) |

Final paced builds (`raw/final1920b.VEwhzH`, `raw/final2580b.PZz3AY`):
1,920-frame ISO
`b384ca5e3c1917261f071a4f002e23f776bf934ec6d7b7508344d54c4da9a88d`, BIN
`591d47c603974b98bcd23744dc0430e5fc9b62099412e48248cc902d0e6b487f` (High WRAM
end `0x060F0EF0`, `boot conv 75`, `title conv 74`, `stage1 conv 63`);
2,580-frame combat ISO
`169cc8bc720d46feb7367ca51d65b64235283aa661a588aef72f87979db8c340`, BIN
`33c5eaf45c13d09d3c1017245845bf6834bcb906661a025c98b1234b5871fb5f` (High WRAM
end `0x060F1EF0`, `combat step>3507 = 1`, `conv max 1327`).
Physical Saturn console validation remains open (`known_unknowns.md`).
