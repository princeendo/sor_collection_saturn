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

## Checkpoint at stop

Batching unrolled MOVE.L transfers to RAM and the blanked VDP data port
brought the paced 1,920-frame route to 95.4% at boot, 98.4% in menus,
97.5% across Stage 1, and 75.0% over the stage load. The stream build
matched the host per-frame reference and all Saturn end totals, with zero
tile-store mismatches. Reproduce with the same build options above;
the stream run used build/saturn-sor1-bench.jXJjZW, label stream, 56 s.

BENCH_COMBAT=1 extends that route to 2,580 frames. After frame 1920,
hold Right for 180 frames, Right+B for 120, then alternate Right and
Right+B for 30 frames each six times. The host image at 2580 shows
enemies and a score of 500. The stream build's 660 additional frames
ran at 99.85% of real time in Mednafen, with 623 handed to the display.
The host and Saturn both ended at 29,947,588 instructions and 330,144,588
cycles; the Saturn reported zero tile-store mismatches. The extended
route uses different end totals from the original dump reader reference.
Combat benchmark BIN SHA-256:
`eb5f1dbb730bb618acaad5fbba9d8a2528353396e34a65d369b6200c155bb425`.

Subsequent descriptor refills, map transfers, attribute decoding and
blank-display DMA line merging passed the original route's host parity
gate. The final sixteen-iteration DMA poll batch was added after that
gate and is unverified. The last measured numbers above apply to the
stream build. A final Saturn run and physical console validation remain.
