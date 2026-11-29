# EXP-0074 — What a sleeping slave SH-2 slows in Mednafen

2026-11-29, after [EXP-0073](../EXP-0073/README.md). **Confirmed, Saturn
emulator (Mednafen 1.32.1, full cache)** for the costs below; **Unknown**
for the mechanism and on hardware.

## Question

[EXP-0055](../EXP-0055/README.md) found that any running slave SH-2,
even one parked in `SLEEP` with its cache on, costs the port's master 11%
in Mednafen with full cache emulation. Mednafen is the full-speed gate, so
moving work to the slave can only pay if that penalty can be avoided. Which
master accesses does a sleeping slave slow?

## Image

The EXP-0035 `HW-COST` image (`saturn/hwcost/`), built with the new
`HWCOST_SLAVE_MODES=1`, runs every row three times in one BIN, so no
address shift separates the configurations:

1. the slave in Yaul's idle loop, as booted;
2. the slave parked: the master hands it `slave_park`
   (`cpu_dual_slave_set` + `cpu_dual_slave_notify`), which writes
   `0x51A7E000 | cpu_dual_executor_get()` to a cache-through word, turns its
   cache on and runs `SLEEP` for good (EXP-0055's `PORT_SLAVE_SLEEP`);
3. the slave stopped by `SSHOFF`, the default image's state.

Interrupts are masked during each mode's rows, as in the default image.
Screens 1–3 show each mode's cycles per unit; screen 4 shows the last
mode's raw ticks, the state line and `SLAVE RAN 20903 57345` (`0x51A7`,
`0xE001`: the slave ran `slave_park`). Without the option the source
builds the EXP-0035 BIN unchanged (ISO SHA-256 `9b02a79f…de89a628`,
checked); the option's ISO is `0baf5380…28de63e8`.

## Results (SH-2 cycles per unit)

`HWCOST_SLAVE_MODES=1 saturn/hwcost/build.sh`, then
`FRAME_TIMES="30 35 40 45" saturn/hwcost/run_cemfull.sh BUILD RAW
hwcost-modes 70`. The state line read `TV 0000 0000 ED 0000 0000 SN 07
SS 03`, as in EXP-0035.

| Row | Idle loop | `SLEEP` | Off | `SLEEP` − off |
| --- | ---: | ---: | ---: | ---: |
| `CAL LOOP` | 4.00 | 4.00 | 4.00 | 0 |
| `CODE HOT` | 1.00 | 1.00 | 1.00 | 0 |
| `CODE HI` | 1.98 | 2.02 | 1.88 | +0.14 |
| `CODE HI CT` | 5.19 | 5.20 | 4.50 | +0.70 |
| `CODE LO` | 8.19 | 8.22 | 8.00 | +0.22 |
| `CODE LO CT` | 8.86 | 8.87 | 8.00 | +0.87 |
| `RD HI SEQ` | 3.28 | 3.28 | 3.01 | +0.27 |
| `RD HI HOT` | 1.50 | 1.50 | 1.50 | 0 |
| `RD LO SEQ` | 15.85 | 15.85 | 15.26 | +0.59 |
| `RD LO HOT` | 1.50 | 1.50 | 1.50 | 0 |
| `RD HI CT` | 9.00 | 8.85 | 8.00 | +0.85 |
| `RD LO CT` | 16.50 | 16.72 | 15.00 | +1.72 |
| `WR32 HI SEQ` | 4.24 | 4.24 | 3.75 | +0.49 |
| `WR32 HI HOT` | 5.42 | 4.89 | 3.75 | +1.14 |
| `WR32 LO SEQ` | 14.86 | 15.22 | 13.69 | +1.53 |
| `WR32 LO HOT` | 15.78 | 15.78 | 13.66 | +2.12 |
| `WR8 HI SEQ` | 4.59 | 4.59 | 3.75 | +0.84 |
| `WR8 LO SEQ` | 7.97 | 8.01 | 6.69 | +1.32 |
| `WR VDP2` | 5.16 | 5.16 | 4.69 | +0.47 |
| `WR VDP1` | 10.97 | 10.95 | 10.68 | +0.27 |
| `WR SND` | 18.68 | 18.68 | 18.68 | 0 |
| `MIX NORM` | 2.11 | 2.11 | 1.94 | +0.17 |
| `MIX OD` | 2.73 | 2.74 | 2.38 | +0.36 |
| `MIX ID` | 5.47 | 5.48 | 4.56 | +0.92 |

The off column is EXP-0035's Mednafen full-cache column to the hundredth.

- Cache hits cost the same with or without the slave: `CAL LOOP`,
  `CODE HOT` and the `HOT` reads.
- Every master access that leaves the cache costs more when the slave
  runs: cache line fills (code and data), cache-through reads, and every
  store (the SH-2 cache is write-through). The extra is about 0.5–1 cycle
  per access to High WRAM and VDP2, and 1.3–2.1 per access to Low WRAM.
  Per 16-byte line fill (four reads) it is about 1 cycle (`RD HI SEQ`
  +0.27 a read; `CODE HI` +0.14 an instruction, eight to a line).
- Sound RAM stores (`WR SND`), dominated by the B-bus wait, do not change.
- The slave parked in `SLEEP` costs the same as the slave running Yaul's
  idle loop, as EXP-0055 found for the port.

## Mechanism (Unknown)

Mednafen's source (1.32.1, read in a sibling repository's vendored copy,
`src/ss/sh7095.inc`, `src/ss/ss.cpp`) adds a bus arbitration penalty
(`SlavePenalty`: 1–2 cycles before and 1 after each external access) only
to the slave's own accesses, which a slave in `SLEEP` (`timestamp += 3`,
no fetch) does not make. Full cache mode steps the slave after every master
instruction and from inside the master's external accesses
(`RunSlaveUntil`), and the two CPUs share `SH7095_mem_timestamp`. Which of
these adds master time per access was not found.

## Consequence

- In Mednafen the penalty scales with the master's external bus traffic,
  not with what the slave does. The port's master stores often (CPU state,
  work RAM, VDP tables) and misses often (a frame's code is far larger than
  the 4 KiB cache), which is why EXP-0055 saw 11% everywhere.
- Nothing the slave does avoids it: only fewer master stores and misses
  shrink it. An offload pays in Mednafen only if it removes more master time
  than about 11% of what is left, before counting the slave's own bus
  accesses, which share the bus with the master's.
- Video conversion (about 8%) and the sound path (about 10% of Stage 7
  before EXP-0073, less after) together come to roughly the penalty. Moving
  them is not worth doing for the Mednafen gate.
- On the console the penalty is unmeasured. The images EXP-0055 built for
  that comparison are still the measurement to make once console runs
  resume.

## Reproduction

```sh
HWCOST_SLAVE_MODES=1 saturn/hwcost/build.sh
FRAME_TIMES="30 35 40 45" saturn/hwcost/run_cemfull.sh build/saturn-hwcost.XXXXXX \
    local/mdrt/exp73/raw hwcost-modes 70
# frame-30: screen 4/4 (raw, state, SLAVE RAN); 35, 40, 45: screens 1-3
```

The screens are kept in `local/mdrt/exp73/hwcost/` (not tracked).
