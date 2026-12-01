# EXP-0082 — Console images for master/slave SH-2 costs

2026-11-29, after [EXP-0081](../EXP-0081/README.md). **`HW-DUAL` run on
the console 2026-11-30 (Confirmed, Saturn hardware): a running slave costs
the master at least as much as Mednafen charges, idle or asleep, and the
slave's own memory accesses are slower still. `SOR2-S1-A` (slave stopped)
run on the console: the same results as Mednafen, 2.1% slower.
`SOR2-S1-B` (slave idle) run: B − A +317.4 step ticks a frame (+13.2%;
Mednafen +272.7, +11.5%). C and E not needed.**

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

## Console results (Confirmed, Saturn hardware)

`HW-DUAL` (BIN `2de66cd1…598a80`) cold booted from the Satiator,
2026-11-30; nine photographs in
`build/hardware-sor2-f2d3ec0/photos/HW-DUAL.pdf` (SHA-256
`3cd23e8f…a71f39fc`, untracked). Console model, region, Satiator firmware
and cartridge not yet recorded. State line `TV 0000 0000 ED 0000 0000 SN 07
SS 03`, as EXP-0035.

SH-2 cycles per unit, read from the photographs (the top rows under glare
checked at 400 dpi):

| Row | Yaul idle | Polling | Adds | Reads CT | Stores | `SLEEP` | Off | Slave's own |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `CAL LOOP` | 4.00 | 4.00 | 4.00 | 4.00 | 4.00 | 4.00 | 4.00 | 4.00 |
| `CODE HOT` | 1.00 | 1.00 | 1.00 | 1.00 | 1.00 | 1.00 | 1.00 | 1.00 |
| `CODE HI` | 2.06 | 2.15 | 2.06 | 2.92 | 2.77 | 2.11 | 1.93 | 2.58 |
| `CODE HI CT` | 5.41 | 5.41 | 7.00 | 10.96 | 11.63 | 5.41 | 4.60 | 10.12 |
| `CODE LO` | 8.63 | 8.63 | 8.57 | 9.55 | 9.40 | 8.62 | 8.01 | 9.61 |
| `CODE LO CT` | 9.44 | 9.44 | 10.91 | 15.26 | 14.77 | 9.42 | 8.27 | 12.34 |
| `RD HI SEQ` | 3.69 | 3.65 | 3.64 | 5.81 | 5.35 | 3.65 | 3.29 | 4.77 |
| `RD HI HOT` | 1.50 | 1.50 | 1.50 | 1.50 | 1.50 | 1.50 | 1.50 | 1.50 |
| `RD LO SEQ` | 16.55 | 16.94 | 16.84 | 18.79 | 18.48 | 16.73 | 15.70 | 18.21 |
| `RD LO HOT` | 1.50 | 1.50 | 1.50 | 1.50 | 1.50 | 1.50 | 1.50 | 1.50 |
| `RD HI CT` | 10.90 | 9.39 | 9.38 | 15.66 | 15.13 | 10.86 | 8.16 | 11.26 |
| `RD LO CT` | 17.07 | 18.02 | 18.02 | 23.10 | 22.56 | 17.02 | 15.45 | 20.37 |
| `WR32 HI SEQ` | 6.36 | 4.55 | 4.53 | 9.19 | 8.84 | 6.23 | 3.81 | 6.71 |
| `WR32 HI HOT` | 4.56 | 5.65 | 4.55 | 8.84 | 8.85 | 4.52 | 3.80 | 6.70 |
| `WR32 LO SEQ` | 15.93 | 15.72 | 16.34 | 19.77 | 19.37 | 15.51 | 14.39 | 20.34 |
| `WR32 LO HOT` | 15.49 | 16.30 | 16.31 | 19.73 | 19.45 | 15.48 | 14.29 | 20.31 |
| `WR8 HI SEQ` | 5.00 | 5.00 | 4.54 | 9.03 | 8.84 | 4.99 | 3.80 | 6.70 |
| `WR8 LO SEQ` | 8.32 | 8.31 | 8.66 | 12.67 | 12.29 | 8.33 | 7.01 | 10.90 |
| `WR VDP2` | 7.17 | 5.87 | 5.85 | 9.82 | 9.47 | 7.33 | 5.15 | 9.81 |
| `WR VDP1` | 10.82 | 10.82 | 10.81 | 10.98 | 10.82 | 10.82 | 10.82 | 10.90 |
| `WR SND` | 18.72 | 18.72 | 18.72 | 18.72 | 18.72 | 18.72 | 18.72 | 18.72 |
| `MIX NORM` | 2.13 | 2.16 | 2.17 | 2.91 | 2.78 | 2.08 | 1.95 | 2.58 |
| `MIX OD` | 2.74 | 2.83 | 2.83 | 4.27 | 4.21 | 2.83 | 2.40 | 3.80 |
| `MIX ID` | 5.94 | 5.94 | 5.73 | 11.27 | 10.87 | 5.94 | 4.67 | 10.13 |

Screen 9: `SLAVE SIG 20903 57345`, `HANDOFF 325.63` cycles (`HANDOFF TK
41681`, valid), `SLAVE ROWS 1`, loop counts add 526, read 83, store 133,
`ROWS 24 7`.

The off column repeats EXP-0035's console column (EXP-0034's console) to
±0.01 in every row, so the reading and the method hold.

- **An idle slave is not free on the console.** Polling in its cache, the
  slave adds about what Mednafen adds, and more on most rows: `CODE HI CT`
  +0.81 (Mednafen +0.67), `RD HI CT` +1.23 (+0.84), `RD LO CT` +2.57
  (+1.71), `WR32 HI SEQ` +0.74 (+0.49), `WR VDP2` +0.72 (+0.47), `MIX NORM`
  +0.21 (+0.17), `MIX ID` +1.27 (+0.90). A slave adding in its cache costs
  the same. Only cache hits and sound RAM stores are unaffected.
- **`SLEEP` does not help.** The slave asleep costs as much as Yaul's idle
  loop, and more than polling on several store rows (`WR32 HI SEQ` 6.23,
  `WR VDP2` 7.33 against 4.55 and 5.87). Only `SSHOFF` gives the master
  its full speed.
- **A slave streaming over the bus** costs the master 1–6 cycles more an
  access, as in Mednafen (`RD HI CT` 15.66 against Mednafen's 14.80,
  `WR32 HI SEQ` 9.19 against 8.20, `MIX NORM` 2.91 against 2.90).
- **The slave's own external accesses are slow,** much slower than
  Mednafen's `SlavePenalty`: against the master with the slave off,
  `WR32 HI` 6.71 for 3.81 (Mednafen 5.75), `WR32 LO` 20.3 for 14.3
  (15.7), `CODE HI CT` 10.12 for 4.60 (6.00), `WR VDP2` 9.81 for 5.15
  (4.75), `MIX NORM` 2.58 for 1.95 (+32%; Mednafen +20%), `MIX ID` 10.13 for
  4.67. Its cache hits are as fast as the master's.
- **A handoff costs 326 cycles** (about 41 FRT/128 ticks), 14% more than
  Mednafen's 285 and twice Emir's 155.

### Stage 1, slave stopped (`SOR2-S1-A`)

One cold boot with the 4 MiB RAM cartridge, 2026-11-30; photograph
`build/hardware-sor2-f2d3ec0/photos/SOR2-S1-A.jpg` (SHA-256
`15f9736b…4e9f920257`, untracked). Against the same disc in Mednafen full
cache (`local/exp82/raw/s1-A.jJavDJ/report.png`):

| Window frames | Console step / max / conv / VB | Mednafen step / max / conv / VB |
| ---: | --- | --- |
| 1,860 | 2,219 / 21,548 / 72 / 2,127 | 2,182 / 21,844 / 68 / 2,120 |
| 1,440 | 2,402 / 5,092 / 196 / 1,447 | 2,354 / 4,922 / 188 / 1,441 |
| 1,920 | 2,575 / 4,735 / 241 / 1,920 | 2,519 / 4,639 / 240 / 1,918 |
| 1,380 | 2,519 / 4,899 / 231 / 1,380 | 2,465 / 4,784 / 228 / 1,380 |
| 5,340 | 2,406 / 5,051 / 192 / 5,338 | 2,354 / 4,915 / 189 / 5,340 |
| 2,220 | 2,489 / 13,962 / 205 / 2,224 | 2,439 / 13,993 / 200 / 2,222 |
| 4,380 | 2,366 / 5,035 / 181 / 4,380 | 2,317 / 4,993 / 179 / 4,380 |
| 2,640 | 2,400 / 23,045 / 196 / 2,644 | 2,347 / 23,034 / 186 / 2,643 |

- Same guest run: `INSNS 118256233 CYC 2711060901`, `WRAM 09530CF6
  DONE`, `VDP2 MAPS 71299693`, `TILES BAD 0`, `VFIN 0FE16BAD`, `CHECKS
  2118 ALL OK`, `SLV A- J0/14386 W0` (Mednafen 14,469 lists rebuilt; the
  count follows frame timing).
- Step 2,411.7 ticks a frame against 2,361.5 (+2.1%, every window
  +1.7–2.3%), conversion 188.3 against 184.2; 21,460 VBlanks against
  21,444 (+16, 0.07%). EXP-0035 found the same 2% between the console and
  Mednafen full cache (1,965 against 1,925).
- Other rows: `CONV 19326 DISP 18764 XVB 771` (Mednafen 19,459, 18,949,
  755), `V1 BUSY 1293` (761), `SOUND 5351/2` (5,351/1), `DQ 4E/4E` (13/13),
  `DAC JUMP +233 -37 UNDER 176` (+217, −32, 173).

Mednafen full cache predicts this console to 2% on the game, as on the
HW-COST rows, so its B − A (+271.9 step ticks a frame, +11.5%) is the
expected console figure, or a little more given `HW-DUAL`. The B disc
measures it directly (next section).

### Stage 1, slave idle (`SOR2-S1-B`)

One cold boot with the 4 MiB RAM cartridge, 2026-11-30, after A on the same
console; photograph `build/hardware-sor2-f2d3ec0/photos/SOR2-S1-B.jpg`
(SHA-256 `55da405d…1148a8`, untracked). Against the same disc in Mednafen
full cache (`local/exp82/raw/s1-B.Vh52Q1/report.png`):

| Window frames | Console step / max / conv / VB | Mednafen step / max / conv / VB | Console B − A step |
| ---: | --- | --- | ---: |
| 1,860 | 2,471 / 24,084 / 78 / 2,170 | 2,402 / 23,980 / 72 / 2,156 | +252 |
| 1,440 | 2,721 / 5,593 / 213 / 1,469 | 2,629 / 5,349 / 204 / 1,457 | +319 |
| 1,920 | 2,917 / 5,351 / 266 / 1,939 | 2,809 / 5,157 / 258 / 1,928 | +342 |
| 1,380 | 2,857 / 5,482 / 257 / 1,388 | 2,760 / 5,404 / 255 / 1,380 | +338 |
| 5,340 | 2,722 / 5,660 / 212 / 5,340 | 2,624 / 5,436 / 201 / 5,340 | +316 |
| 2,220 | 2,822 / 15,015 / 229 / 2,234 | 2,719 / 15,150 / 218 / 2,224 | +333 |
| 4,380 | 2,683 / 5,518 / 199 / 4,405 | 2,590 / 5,425 / 192 / 4,386 | +317 |
| 2,640 | 2,724 / 25,656 / 220 / 2,726 | 2,630 / 25,216 / 207 / 2,687 | +324 |

- Same guest run as A and as Mednafen: `INSNS 118256233 CYC 2711060901`,
  `WRAM 09530CF6 DONE`, `VDP2 MAPS 71299693`, `TILES BAD 0`, `VFIN
  0FE16BAD`, `CHECKS 2118 ALL OK`, `SLV BS J0/14336 W0` (Mednafen 14,339).
- Step 2,729.0 ticks a frame against Mednafen's 2,634.2 (+3.6%, every
  window +2.9–3.8%), conversion 208.2 against 199.2; 21,671 VBlanks
  against 21,558.
- **Console B − A: +317.4 step ticks a frame (+13.2%), +19.9 conversion
  (+10.6%), 211 more refreshes lost.** Mednafen on the same discs: +272.7
  (+11.5%), +15.0, 114. The console charges the idle slave 16% more than
  Mednafen, as `HW-DUAL` predicted.
- Other rows: `CONV 19126 DISP 18657 XVB 904` (Mednafen 19,203, 18,736,
  841), `V1 BUSY 2004` (1,075), `SOUND 5351/2` (5,351/1), `DQ 6B/6B`
  (6B/6B), `DAC JUMP +499 -59 UNDER 185` (+370, −50, 180), `STACK 1672`
  (1,648).
- Heard on the console: audio tearing (as in A, the open DAC steering jumps
  of EXP-0065) and some stutter, which fits B's extra lost refreshes; the
  forward DAC jumps roughly double from A (+233 to +499).

### Decision

Mednafen's dual-CPU penalty is not an emulator artifact; if anything it
understates the console. EXP-0081's Mednafen result therefore stands for
hardware: enabling the slave costs the master about 294 step ticks a frame
on the `air` route, more than the whole video conversion (226 ticks a frame)
that the pipelined split would move, and the slave would run that
conversion's stores (VDP2 and High WRAM) at half to two thirds of the
master's speed. No slave job in the current port can pay. A job could pay
only if it saves the master well over 300 ticks a frame and runs almost
entirely from the slave's cache. The Stage 1 discs confirm it on the game:
an idle slave costs the master +317 step ticks a frame on the console
(+13.2%), so that bar is closer to 350. C (the sprite-list split, already
a loss in Mednafen) and E (handoffs, measured by `HW-DUAL`) were not run.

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
