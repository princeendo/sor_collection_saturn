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
