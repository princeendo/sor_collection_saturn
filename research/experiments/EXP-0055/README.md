# EXP-0055 — What a running slave SH-2 costs the master, before moving video conversion to it

2026-11-27, after [EXP-0054](../EXP-0054/README.md). **Confirmed, Saturn
emulator (Mednafen 1.32.1, full cache)** for the costs below; **Unknown** on
hardware; **Hypothesis** for the mechanism.

## Question

Moving video conversion (296 ticks a frame in the street, 415 on the console
in EXP-0053) to the slave SH-2 only helps if a slave that is running, and
idle between jobs, costs the master less than the conversion.
[EXP-0035](../EXP-0035/benches.md) found that stopping the slave (`SSHOFF`)
was the largest single gain in full cache mode (about 10%).

Hypothesis tested: Yaul's slave runs with its cache off, so its idle loop
fetches over the shared bus; with the cache on, or parked in `SLEEP`, it
would cost nothing.

## Setup

Images from the EXP-0054 tree, `GAME=sor2 PORT_BENCH=1 BENCH_PACED=1
BENCH_CHECK=1 TIMING=transfer NATIVES=1`, plus one of:

- `PORT_SSHOFF=1`: slave stopped (the baseline used since EXP-0035);
- nothing: Yaul's slave running its idle polling loop;
- `PORT_SLAVE_CACHE=1`: the master hands the slave `slave_cache_on`
  (`cpu_dual_slave_set` + `cpu_dual_slave_notify`), which enables its cache;
- `PORT_SLAVE_SLEEP=1`: as above, then `SLEEP` forever. The slave writes
  `0x51A7E000 | cpu_dual_executor_get()` to a cache-through word, shown as
  `SLAVE` on the report.

`FAST=1 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full'
tools/saturn/run_bench.sh`. All runs: `CHECKS 900 ALL OK`, digests unchanged.

## Results (step / conversion ticks per frame)

| Window | Slave stopped | Running (Yaul idle) | Cache on | Cache on, `SLEEP` |
| --- | ---: | ---: | ---: | ---: |
| Boot & menus | 2119 / 80 | 2359 / 85 | 2359 / 85 | 2363 / 86 |
| Street | 2624 / 296 | 2911 / 316 | 2906 / 316 | 2914 / 317 |
| Stage | 2261 / 125 | 2525 / 133 | 2520 / 133 | 2526 / 134 |
| Quieter fight | 2022 / 75 | 2273 / 80 | 2269 / 80 | 2274 / 80 |
| Stage | 2332 / 165 | 2602 / 177 | 2597 / 177 | 2604 / 179 |
| Alley | 2542 / 200 | 2819 / 215 | 2812 / 216 | 2821 / 217 |

The `SLEEP` image reported `SLAVE 51A7E001`: the code ran on the slave.

- Any running slave costs the master 11% in every window (street +290
  ticks), with its cache on or off and when parked in `SLEEP`. The
  hypothesis is disproven for Mednafen.
- Mednafen's source (`src/ss/sh7095_ops.inc`, revision `f0ee9d59`) makes
  `SLEEP` re-dispatch every 3 cycles with no bus access, and full cache mode
  steps the slave after every master step (`ss.cpp` `RunLoop`). The
  mechanism that adds emulated master time is not identified; the source
  calls its master/slave bus sharing "very approximate".

## Consequence

In Mednafen an offload cannot gain: the slave's presence costs about what
the conversion does. Whether the console charges a running slave anything
is the deciding measurement: the same `SLEEP` image and the stopped-slave
image on hardware (`build/hardware-sor2-*`), compared window by window.
