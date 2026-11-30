# EXP-0082 — Console images for master/slave SH-2 costs

2026-11-29, after [EXP-0081](../EXP-0081/README.md). **Emulator results
recorded; console Unknown until the run below.**

## Question

EXP-0081 found that in Mednafen any running slave costs the master about
11% (EXP-0055, EXP-0074) and that Emir charges nothing, so neither can say
whether moving work to the slave can pay on a Saturn. What does the slave
cost the master on the console, idle and working, and what does a handoff
cost?

## Images

**HW-DUAL** (`HWCOST_SLAVE_MODES=2 saturn/hwcost/build.sh`, source
`saturn/hwcost/dual.c`): EXP-0035's 24 HW-COST rows on the master in seven
slave states, then the same rows timed by the slave, and 1,024 timed
handoffs. No cartridge needed; runs by itself; screens advance every 5 s
or on any pad 1 button.

| Screen | Contents |
| --- | --- |
| 1 | master rows, slave in Yaul's idle loop as booted (its cache off) |
| 2 | slave polling with its cache on (EXP-0081 modes B and C idle) |
| 3 | slave adding in its cache (no bus access) |
| 4 | slave reading High WRAM through the cache-through address flat out |
| 5 | slave storing 32-bit words to High WRAM flat out |
| 6 | slave in `SLEEP`, cache on |
| 7 | slave stopped (`SSHOFF`): EXP-0035's console baseline |
| 8 | the slave's own rows, master waiting on an on-chip flag |
| 9 | state line, `SLAVE SIG` (20903 57345), `HANDOFF` cycles per round trip, raw ticks, loop counts of the working slave (screens 3–5) |

A handoff is: the master writes a request word through the cache-through
address and notifies the slave (`MINIT`); the slave's polling loop calls
its entry, which writes its signature and the word back; the master sees
it. The slave's FRT counts /8 like the master's.

**SOR2-S1-A/B/C/E**: the EXP-0081 Stage 1 brawl route, paced, one
executable (`SLAVE_SPRITES=1`, BIN of mode A `d36a9aed…`), four discs that
differ in the `MODE.BIN` byte only: A slave stopped, B slave idle, C slave
builds the VDP1 sprite list, E empty handoffs (diagnostic). The report's
slave row is one line now (`SLV`): `SLV <mode><S if the slave signed>
J<jobs>/<lists rebuilt> W<master ticks waiting>`, and for E `SLV ES
R<empty>/<timed> T<ticks>/<ticks>`. Needs the 4 MiB RAM cartridge; about
6½ minutes each.

| Folder | BIN SHA-256 | CUE SHA-256 |
| --- | --- | --- |
| `HW-DUAL` | `2de66cd1…598a80` | `230b1f7e…449fee` |
| `SOR2-S1-A` | `d36a9aed…4eac7e` | `f41d5b86…927ab1` |
| `SOR2-S1-B` | `d9917530…6a7d` | same |
| `SOR2-S1-C` | `99afdf0b…f94b` | same |
| `SOR2-S1-E` | `793e8c1e…435a` | same |

The full hashes are in each folder's `SHA256SUMS` under
`build/hardware-sor2-<commit>/`.

## Console procedure

1. Cold boot `HW-DUAL` (cartridge optional). The results appear in under a
   minute (30 s in Mednafen); photograph all nine screens (pad 1 advances).
2. With the 4 MiB cartridge, cold boot `SOR2-S1-A`, wait for the report
   (about 6½ minutes; no input), photograph it. Repeat with B, C and E.
3. Record console model and region, Satiator firmware and the cartridge.

## Emulator results (Confirmed, Saturn emulator)

Mednafen 1.32.1 full cache (`saturn/hwcost/run_cemfull.sh`, frames every
5 s), SH-2 cycles per unit:

| Row | Yaul idle | Polling | Adds | Reads CT | Stores | `SLEEP` | Off | Slave's own |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `CAL LOOP` | 4.00 | 4.00 | 4.00 | 4.00 | 4.00 | 4.00 | 4.00 | 4.00 |
| `CODE HOT` | 1.00 | 1.00 | 1.00 | 1.00 | 1.00 | 1.00 | 1.00 | 1.00 |
| `CODE HI` | 1.99 | 2.06 | 2.07 | 2.86 | 2.39 | 2.04 | 1.88 | 2.25 |
| `CODE HI CT` | 5.17 | 5.17 | 5.20 | 11.09 | 9.50 | 5.20 | 4.50 | 6.00 |
| `CODE LO` | 8.19 | 8.19 | 8.21 | 9.10 | 8.55 | 8.22 | 8.00 | 8.38 |
| `CODE LO CT` | 8.87 | 8.86 | 9.19 | 14.77 | 13.00 | 8.86 | 8.00 | 9.51 |
| `RD HI SEQ` | 3.27 | 3.28 | 3.28 | 5.69 | 4.81 | 3.28 | 3.01 | 3.76 |
| `RD HI HOT` | 1.50 | 1.50 | 1.50 | 1.50 | 1.50 | 1.50 | 1.50 | 1.50 |
| `RD LO SEQ` | 15.85 | 15.85 | 15.86 | 17.74 | 17.23 | 15.85 | 15.26 | 16.01 |
| `RD LO HOT` | 1.50 | 1.50 | 1.50 | 1.50 | 1.50 | 1.50 | 1.50 | 1.50 |
| `RD HI CT` | 8.84 | 8.84 | 8.85 | 14.80 | 12.70 | 8.85 | 8.00 | 10.50 |
| `RD LO CT` | 16.68 | 16.71 | 16.72 | 22.13 | 19.69 | 16.71 | 15.00 | 17.50 |
| `WR32 HI SEQ` | 4.24 | 4.24 | 4.23 | 8.20 | 8.14 | 4.24 | 3.75 | 5.75 |
| `WR32 HI HOT` | 4.93 | 4.24 | 4.24 | 9.96 | 8.13 | 4.24 | 3.75 | 5.75 |
| `WR32 LO SEQ` | 15.20 | 15.81 | 15.83 | 21.77 | 19.65 | 15.82 | 13.69 | 15.69 |
| `WR32 LO HOT` | 15.78 | 15.78 | 15.80 | 21.74 | 19.65 | 15.78 | 13.66 | 15.66 |
| `WR8 HI SEQ` | 4.59 | 4.35 | 4.25 | 9.28 | 7.94 | 4.48 | 3.75 | 5.75 |
| `WR8 LO SEQ` | 7.98 | 8.08 | 8.40 | 14.84 | 12.69 | 8.01 | 6.69 | 8.69 |
| `WR VDP2` | 5.16 | 5.16 | 5.17 | 10.38 | 7.90 | 5.16 | 4.69 | 4.75 |
| `WR VDP1` | 10.94 | 10.83 | 10.83 | 13.16 | 11.95 | 10.85 | 10.69 | 10.69 |
| `WR SND` | 18.68 | 18.68 | 18.68 | 19.36 | 18.69 | 18.68 | 18.68 | 18.68 |
| `MIX NORM` | 2.11 | 2.11 | 2.11 | 2.90 | 2.67 | 2.11 | 1.94 | 2.32 |
| `MIX OD` | 2.73 | 2.71 | 2.63 | 4.23 | 3.57 | 2.74 | 2.38 | 2.94 |
| `MIX ID` | 5.46 | 5.46 | 5.62 | 11.57 | 9.50 | 5.48 | 4.56 | 6.06 |

Screen 9: `SLAVE SIG 20903 57345`, `HANDOFF 284.90` cycles (36,467 FRT/8
ticks for 1,024), loop counts add 520, read 98, store 119; state line as
EXP-0035 (`SN 07 SS 03`). The off column equals EXP-0035's Mednafen
full-cache column; the Yaul-idle and `SLEEP` columns equal EXP-0074's.

- Mednafen charges the same idle penalty whatever the slave does in its
  cache (polling, adding or sleeping), and a further 1–6 cycles an access
  when the slave keeps the bus busy.
- The slave's own accesses cost more than the master's with the slave off
  (`WR32 HI` 5.75 against 3.75, `RD HI CT` 10.50 against 8.00): Mednafen's
  `SlavePenalty` (EXP-0074).
- A handoff costs 285 cycles (about 36 FRT/128 ticks), as EXP-0081's mode
  E measured in the game (32.9 ticks).

Emir 0.4.0 (no cartridge): every row 1.00–4.00 and identical in all eight
columns (as EXP-0081's HW-COST check); `HANDOFF 155.27`; loop counts 189,
164, 164. Emir models no contention.

Stage 1 discs in Mednafen full cache (report screens; per-frame records in
the states): all four `WRAM 09530CF6 DONE`, `VFIN 0FE16BAD`, `TILES BAD 0`,
`CHECKS 2118 ALL OK`; `SLV A- J0/14469 W0`, `SLV BS J0/14339 W0`, `SLV CS
J14476/14476 W3433405`, `SLV ES R7224/7223 T235469/2173787` (empty
handoff 32.6 ticks; a job of 256 slave ticks 300.9).

## What the console decides

- **Screens 2 and 6 against 7:** whether an idle slave costs the master
  anything. Mednafen: +5–15% on external accesses; Emir: nothing.
- **Screens 4 and 5 against 7:** the real price of slave bus traffic, which
  bounds any offload that streams data.
- **Screen 3 against 7:** whether a slave that works in its cache is free.
- **Screen 8 against 7:** whether the slave's own accesses are slower.
- **Screen 9:** the handoff cost.
- **S1-A/B/C/E reports:** the same comparison on the game, against
  EXP-0081's Mednafen B − A (+271.9 step ticks a frame on Stage 1).

If the idle and in-cache columns match the off column on the console,
Mednafen's dual-CPU penalty is an emulator artifact, and offloads should be
judged on the console (EXP-0081's pipelined conversion is the first
candidate).

## Reproduction

```sh
HWCOST_SLAVE_MODES=2 saturn/hwcost/build.sh
FRAME_TIMES="$(seq -s ' ' 30 5 200)" saturn/hwcost/run_cemfull.sh build/saturn-hwcost.XXXXXX local/exp82/raw dual-med 205
research/experiments/EXP-0081/build.sh hw-s1 s1 paced SLAVE_SPRITES=1
./invenv.sh python -m tools.saturn.slave_mode build/saturn-sor2-bench.XXXXXX C build/hw-s1-C   # B, C, E
FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full -autosave 1' \
  tools/saturn/run_bench.sh build/hw-s1-C local/exp82/raw s1-C 480
```

`HWCOST_SLAVE_MODES=1` still builds EXP-0074's ISO (`0baf5380…28de63e8`,
rebuilt and compared).
