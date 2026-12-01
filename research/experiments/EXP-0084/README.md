# EXP-0084 — Is Yaul holding the port back? Its share of the frame, and the slave's bus state

2026-11-30, on `0d48150` (EXP-0082 closed). After EXP-0082 showed that a
running slave SH-2 costs the master 13% on the console, the question was
whether the SDK, Yaul 1.0.0, is the cause or holds the port back elsewhere.

**Result so far:** Yaul does not start or configure anything that explains
the slave penalty, and it has no code in the frame's hot path. Its
interrupt handlers cost about 31 FRT/128 ticks a frame on the Stage 1
route in Mednafen, 1.2% of the step and conversion and 0.9% of the
3,507-tick budget. `HW-BSC` is built and checked in
Mednafen; its console run decides whether the penalty is fixed by the
hardware or set by the slave's bus state controller.

## 1. What Yaul does to the slave (Confirmed, SDK disassembly)

`libyaul.a` from the pinned SDK image (`ijacquez/yaul@sha256:68f7dc6f…`),
objects `cpu_dual.o` and `cpu_dual_entries.o`, disassembled with
`sh2eb-elf-objdump -dr`:

- `cpu_dual_comm_mode_set` stops the slave (SMPC `SSHOFF`, command 3),
  registers its entry through the BIOS call at `0x06000310`, and starts it
  again (`SSHON`, command 2). The BIOS boots the slave.
- The slave's entry (`__slave_polling_entry` through its trampoline, which
  sets the stack) calls `_slave_init`, then loops reading its own FRT
  `FTCSR` (`0xFFFFFE11`, on chip) until the master's notify sets the input
  capture flag, clears it and calls the registered function.
- `_slave_init` calls `__cpu_divu_init`, `cpu_frt_init(0)`,
  `cpu_wdt_init(0)` and `__cpu_dmac_init`, clears the interrupt mask, and
  purges the cache.

Nothing writes the slave's bus state controller (`0xFFFFFFE0`–`0xFFFFFFF8`),
so the slave's bus settings are the BIOS's, as they would be under any SDK
that starts the slave through the BIOS. EXP-0082's penalty was measured with
the slave running this repository's loops (adding in its cache, polling) or
asleep, not Yaul code, except in its first column.

## 2. Yaul's share of a frame (Confirmed, Saturn emulator)

The port calls Yaul in its frame only for interrupt handling and the VDP
register commit at VBlank (`saturn/port/main.c`, `saturn_video.c`); the
68000 step, the bus and VDP emulation and the video conversion are this
repository's code. Yaul's per-frame work therefore runs inside the SCU
interrupt handlers, which the sampling profiler (EXP-0035) cannot see: its
FRT interrupt is held while a higher-priority handler runs.

`BENCH_IRQ_TIME=1` (`saturn/port/main.c`, `Makefile`, `build.sh`) times
every SCU interrupt handler in the port's existing wrapper (`scu_ihr_call`,
EXP-0034) with the FRT/128 counter, and separately the port's own VBlank-in
work (`saturn_video_vblank_in`). A nested interrupt counts in both
handlers. The BIOS's interrupt stub around the wrapper is not timed.

One run: the EXP-0081 Stage 1 route, paced, slave stopped
(`research/experiments/EXP-0081/build.sh irq-s1 s1 paced PORT_SSHOFF=1
BENCH_IRQ_TIME=1`, image `build/saturn-sor2-bench.quhBSl`, BIN
`391ce0cba4842694…`), Mednafen 1.32.1 full cache with the 4 MiB cartridge,
`FAST=1`; report `local/exp84/raw/irq-s1.2V44LI/report.png`:

| Handler (SCU vector) | Calls | Ticks | Ticks a call | Ticks a frame |
| --- | ---: | ---: | ---: | ---: |
| VBlank-in (`0x40`), Yaul's part | 22,159 | 181,472 | 8.2 | 8.6 |
| … the port's `saturn_video_vblank_in` inside it | | 324,535 | 14.6 | 15.3 |
| VBlank-out (`0x41`): Yaul, and the port's INTBACK issue | 22,159 | 301,374 | 13.6 | 14.2 |
| System manager (`0x47`): Yaul's SMPC handler | 42,954 | 116,647 | 2.7 | 5.5 |
| Others (`0x49`, `0x4B`, `0x4D`: DMA ends, sprite draw end) | 60,396 | 50,010 | 0.8 | 2.4 |
| **Yaul's handlers in all** | | 649,503 | | **30.7** |

Per frame: 21,180 guest frames. The route's step averages 2,372.2 ticks a
frame and the conversion 187.2 (the timing adds a few FRT reads a call),
21,459 VBlanks; the same guest run as `SOR2-S1-A` (`INSNS 118256233`,
`WRAM 09530CF6 DONE`). `VDP2 MAPS 31299693` and `VFIN 4FE16BAD` differ from
A's `71299693` and `0FE16BAD` only in their top bits, the timing-dependent
difference recorded open since EXP-0066 (EXP-0081, EXP-0083). The three
added report rows push the `REGION`/`CHECKS` row below the captured screen;
the instruction count and work RAM digest equal A's.

**Yaul costs about 31 ticks a frame**, of which the VBlank-out handler (the
SMPC `INTBACK` command written every VBlank) is half. Removing Yaul's
handlers entirely could not save more than about 1% of the frame; a
different SDK would still need VBlank and SMPC handling. The port's own
VBlank-in work, 15.3 ticks a frame, is larger than any one Yaul handler.

## 3. `HW-BSC`: the slave's bus state controller and standby

`HWCOST_SLAVE_MODES=3 saturn/hwcost/build.sh` builds `HW-BSC` from
`saturn/hwcost/bsc.c`: EXP-0035's 24 rows on the master, as in `HW-DUAL`,
in four slave states, after a screen of both CPUs' bus state controller
registers (`BCR1`, `BCR2`, `WCR`, `MCR`, `RTCSR`, `RTCNT`, `RTCOR`), `SBYCR`
and `CCR`, the slave's read before and after it stops its refresh:

| Screen | Contents |
| --- | --- |
| 1 | registers: master, slave as booted, slave after its refresh is off; the slave's signature, the jobs acknowledged (`ACK 0000000F` = all four), the state line |
| 2 | slave polling in Yaul's loop, cache on (`HW-DUAL` screen 2) |
| 3 | the same after the slave clears `MCR` `RFSH` (bit 3) and `RTCSR` `CKS` and `CMIE` |
| 4 | slave in software standby (`SBYCR` `SBY`, then `SLEEP`): its clock stops |
| 5 | slave stopped (`SSHOFF`) |

A plain `SLEEP` state with the refresh off is not included: a sleeping slave
cannot take another job, and restarting it restores the BIOS's settings.
Register bit layout from Ymir's `sh2_bsc.hpp` (sibling repository, read
only); a first build cleared `MCR` bit 2 (`RMD`) by mistake and was
rebuilt.

Image: `build/saturn-hwcost.LDcvzh`, ISO SHA-256
`443905b1…6891550dd8`. No cartridge needed; screens advance every 5 s or on
any pad 1 button.

### Mednafen 1.32.1, full cache (Confirmed, Saturn emulator)

Registers (hex):

| Register | Master | Slave | Slave, refresh off |
| --- | --- | --- | --- |
| `BCR1` | `03F1` | `83F1` | `83F1` |
| `BCR2` | `00FC` | `00FC` | `00FC` |
| `WCR` | `5555` | `5555` | `5555` |
| `MCR` | `0078` | `0070` | `0070` |
| `RTCSR` | `0008` | `0000` | `0000` |
| `RTCNT` | `0000` | `0000` | `0000` |
| `RTCOR` | `0036` | `0000` | `0000` |
| `SBYCR` | `00` | `00` | `00` |
| `CCR` | `01` | `01` | `01` |

Mednafen runs the real BIOS, and none of the slave's values but `BCR1`'s
`MASTER` bit (15) is a reset value, so the BIOS sets them: the slave's
refresh is already off (`RFSH` 0, refresh clock stopped). If the console
shows the same, refresh is ruled out before the timed screens.

Cycles per unit, selected rows (all 24 recorded in the captures):

| Row | Polling | Refresh off | Standby | Off |
| --- | ---: | ---: | ---: | ---: |
| `CODE HI CT` | 6.39 | 6.38 | 4.50 | 4.50 |
| `RD HI CT` | 10.01 | 10.01 | 8.00 | 8.00 |
| `WR32 HI SEQ` | 4.26 | 4.24 | 3.75 | 3.75 |
| `WR VDP2` | 5.16 | 5.16 | 4.69 | 4.69 |
| `MIX NORM` | 2.10 | 2.10 | 1.94 | 1.94 |
| `MIX ID` | 5.66 | 5.65 | 4.56 | 4.56 |

The off column repeats `HW-DUAL`'s Mednafen off column in every row.
Mednafen charges a slave in standby nothing and a polling slave the same
with or without refresh. The console decides both.

### What the console decides

- **Screen 1:** whether the BIOS leaves the slave's refresh on. If it is
  off, as in Mednafen, refresh is not the cause.
- **Screen 3 against 2:** whether stopping the slave's refresh removes any
  of the penalty.
- **Screen 4 against 5:** whether a slave whose clock is stopped still costs
  the master. If standby equals off, the penalty comes from the running
  slave itself (its bus requests or arbitration while clocked), not from the
  board; if standby still costs, it is fixed by the hardware as soon as the
  slave is out of reset.

Neither outcome makes the slave pay in this port (EXP-0082's decision
stands); this settles whether any setting could lower the bar.

## Reproduction

```sh
HWCOST_SLAVE_MODES=3 saturn/hwcost/build.sh
FRAME_TIMES="20 25 30 35 40" saturn/hwcost/run_cemfull.sh build/saturn-hwcost.XXXXXX local/exp84/raw bsc-med 45
research/experiments/EXP-0081/build.sh irq-s1 s1 paced PORT_SSHOFF=1 BENCH_IRQ_TIME=1
FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full -autosave 1' \
  tools/saturn/run_bench.sh build/saturn-sor2-bench.XXXXXX local/exp84/raw irq-s1 480
```
