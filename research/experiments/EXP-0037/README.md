# EXP-0037 — Music driver census

- **Date** 2026-11-26
- **Task** Host track H2 (card plan "Host tracks, alongside")
- **Evidence** Host tier throughout. Labels are given with each claim.
- **Host** Apple M4 Pro, macOS 26.7.3 (25G342), Apple clang 21.0.0
  (clang-2100.3.34.2), Python 3.13.13
- **Input** World cartridge, SHA-256
  `dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0`, unchanged
- **Runtime** mdrt interpreter at `0fdfe3b` plus this record's commit, exact
  timing, `ntsc-u`

## Question and prediction

The game's music driver runs on the 68000 once per frame. Could it run on
the Saturn's second CPU, in parallel with the game? That needs its share of
the frame's work and the memory it shares with the rest of the game.

Hypothesis: the driver is one routine, called once per frame from the
vertical interrupt handler at `0x19D16`. Every YM2612 and PSG write happens
inside that call. The game and the driver share only a small request area.

Prediction: all YM2612 and PSG writes in the combat window fall inside the
calls. Outside the stack, only a few work RAM bytes are both written on one
side and read or written on the other.

## Method

A `-DMDRT_TRACE_HOOK` build of `run_mdrt` takes a new option,
`--access-log FILE FIRST LAST`. For frames `FIRST..LAST` it writes 9-byte
little-endian records `{u32 pc, u32 addr, u8 kind}`:

| kind | Record | `addr` |
| --- | --- | --- |
| 0 | instruction start | low 32 bits of the 68000 cycle count |
| 1, 2 | data read, write at or above `$A00000` (work RAM, Z80 area, I/O, VDP) | bits 0–23 address, bits 24–31 size in bytes |
| 3 | frame start (`pc` = frame) | 0 |

The brief asked for work RAM accesses. The log also keeps the other
accesses at or above `$A00000`, so the YM2612 and PSG writes can be counted.
It adds the cycle count and the frame mark, so per-frame cycle shares can be
computed. To see every work RAM access, the option sends them through the
bus callbacks instead of the CPU's inline path. ROM reads are not logged.

[`tools/mdrt/access_census.py`](../../../tools/mdrt/access_census.py) reads
the log. A call to the entry starts at an instruction at the entry whose
previous instruction wrote memory (the pushed return address). It ends after
the first later instruction that reads that stack slot (the `RTS`), so nested
calls stay inside. An instruction's cycles run from its start to the next
instruction's start. They include interrupt acknowledges and bus waits.

The combat route is `tools/mdrt/route_parity.sh --combat`: 2,580 frames,
1-based. The combat window is frames 1921–2580.

```sh
O=local/mdrt/exp37
rom=local/inputs/streets-of-rage-world.gen
srcs="tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c src/mdrt/md_render.c src/mdrt/md_dac.c"
route="360:- 12:S 90:- 12:S 90:- 12:S 90:- 12:S 420:- 60:R 60:- 12:S 420:- 60:R 60:- 90:R 60:- 180:R 120:RB 30:R 30:RB 30:R 30:RB 30:R 30:RB 30:R 30:RB 30:R 30:RB 30:R 30:RB"
clang -std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt -DMDRT_TRACE_HOOK $srcs -o $O/run_trace
clang -std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt $srcs -o $O/run_plain
$O/run_plain --cpu-trace ntsc-u $rom $O/r_plain $route > $O/plain.out 2> $O/plain.cpu
$O/run_trace --cpu-trace ntsc-u $rom $O/r_trace $route > $O/trace.out 2> $O/trace.cpu
$O/run_trace --access-log $O/access.bin 1921 2580 --cpu-trace ntsc-u $rom $O/r_acc $route \
  > $O/acc.out 2> $O/acc.cpu
./invenv.sh python -m tools.mdrt.access_census $O/access.bin --entry 72914 \
  --stack FFFE00-FFFEFF --idle 1050C,10510,1051E,10522 > $O/census.txt
```

For a view outside combat, the same two commands ran for frames 1–640,
641–1280 and 1281–1920. Each wrote `access-FIRST-LAST.bin` and
`census-FIRST-LAST.txt`.

## Checks

- **The log does not change the run (Confirmed, Host).** The per-frame CPU
  trace from the plain build, the trace build, and the trace build with the
  access log were identical (SHA-256 `2924ca8a…0daf`). All three ended with
  29,947,588 instructions and 330,144,588 cycles.
- **The log has every instruction (Confirmed, Host).** It holds 7,490,995
  instruction records for the window. The CPU trace gives the same count
  between frames 1920 and 2580.
- **The log repeats (Confirmed, Host).** A second run gave a byte-identical
  log.

| File (under `local/mdrt/exp37/`) | Records or lines | SHA-256 |
| --- | ---: | --- |
| `access.bin` (frames 1921–2580) | 11,224,333 | `326161d0d7f549731b7fe42bafe820883cacda178bc786b44b61aa8a7ae848ea` |
| `census.txt` | 91 | `88f67c1ab4786125c48b1e64b842e90c6db07fa44dda76a2a8bdd35948bdcba5` |
| `access-1-640.bin` | | `6f586930a3aba7298e86bae35ed8148e887a0988861eacf732bd657d71feda0f` |
| `access-641-1280.bin` | | `6937bc5c5b2e18d34c356225be88848047e968aa436f8834a52043a56a4f2c8a` |
| `access-1281-1920.bin` | | `96eff025231b1880dee6766dc0372e64b220357d54a50408614ff07f5e4c3772` |

## The driver's entry

**The driver's entry is `0x072914` (Confirmed, Host, frames 1–2580).** The
vertical interrupt handler at `0x19D16` ends like this:

```
01A07C  JSR    $0000810C          ; pads
01A082  JSR    $00008510
01A088  BTST   #6,$FF44.w
01A08E  BEQ.S  $01A0A8
01A090  LEA    $FA19.w,A1         ; counter 0..5
01A094  MOVEQ  #0,D6
01A096  MOVEQ  #5,D7
01A098  JSR    $00010690
01A09E  TST.B  D0
01A0A0  BNE.S  $01A0A8
01A0A2  JSR    $00072914          ; extra driver call
01A0A8  JSR    $00072914          ; the per-frame driver call
01A0AE  MOVEM.L (SP)+,D0-D7/A0-A6
01A0B2  RTE
```

In the combat window:

- The census found 660 calls, all from `0x01A0A8`, one in every frame.
- All 8,186 sound writes were inside the calls. None were outside.
  - YM2612 port 0: 3,083 address and 3,083 data writes (PCs `0x073212`,
    `0x073224`).
  - YM2612 port 1: 674 and 674 (`0x07324A`, `0x07325E`).
  - PSG: 672 (`0x073A2E`, `0x073A4E`, `0x073A5A`).

Over frames 1–1920 the calls again came only from `0x01A0A8`, at most one per
frame (516, 617 and 587 calls in the three parts). Before the driver starts,
and in some later frames, there was no call: 124, 23 and 53 frames. Outside
the calls, the only sound writes were 4 PSG writes at `0x000290`, in boot
code, in frames 1–640.

**The extra call at `0x01A0A2` did not run on this route (Confirmed, Host).**
It needs bit 6 of `$FF44` set. Then it runs once every six frames, through a
counter at `$FA19`. **This is a 50 Hz tempo correction for PAL consoles
(Hypothesis).** It was not tested.

## Share of the frame

Combat window, 659 frames. The last frame is left out because its last
instruction has no end time. "Busy" leaves out the two wait-for-VBlank loops
(`0x01050C`/`0x010510` and `0x01051E`/`0x010522`, a `TST.B $FA00.w` and
`BNE.S` pair). They took 5,826,626 of the window's 7,490,995 instructions.

| Per frame | Mean | Min | Max |
| --- | ---: | ---: | ---: |
| Driver instructions | 540.9 | 278 | 3,539 |
| Driver 68000 cycles | 6,337 | 3,574 | 37,062 |
| Share of all instructions | 4.77% | 2.41% | 32.18% |
| Share of all cycles (≈128,006 per frame) | 4.95% | 2.79% | 28.95% |
| Share of busy instructions | 20.80% | 9.32% | 67.37% |
| Share of busy cycles | 20.87% | 11.03% | 58.94% |

**(Confirmed, Host, combat window.)** Total: 4,176,111 of 84,355,920 cycles
in the window (4.95%). The busy cycles were 19,359,350.

The costliest calls were in frames 2354 (37,062 cycles), 2375 (32,961) and
2494 (29,431). In frame 2354 the most time went to the YM2612 write and
busy-wait routines (`0x07320C`–`0x07326C`).

Outside combat the peak was higher: 89,801 cycles (70% of the frame) in
frame 289. Most of that call's time again went to the YM2612 write and
busy-wait routines. Over frames 1–1920 the mean shares of all cycles were
1.46%, 5.41% and 3.41% in the three parts.

## Memory it touches

**Work RAM (Confirmed, Host, frames 1–2580).** Outside the stack, the driver
read only `FFF000`–`FFF340` and wrote only `FFF000`–`FFF26F`. On the
stack it used `FFFE98`–`FFFEB9`, below the interrupt handler's saved
registers. It reads `FFF2B0`, `FFF2E0` and `FFF340`, which it never writes.
Only the game's RAM clears write them.

**Other addresses (Confirmed, Host, combat window).**

| Side | Reads | Writes |
| --- | --- | --- |
| Driver | `A01FF6`, `A01FFD` (Z80 RAM), `A04000` (YM2612 status), `A11100` (Z80 bus) | `A01FFF` (Z80 DAC request), `A04000`–`A04003`, `A11100`–`A11101`, `C00011` |

The driver reads music data from ROM too. The log does not hold ROM reads.

## Overlap with the rest of the game

The three overlap lists in the combat window, with the PCs on each side:

| List | Work RAM outside the stack | Outside work RAM |
| --- | --- | --- |
| driver writes / game reads | `FFF00A`–`FFF00C`: driver `072D3E`; game `0106A8`, `0106B6` | none |
| game writes / driver reads | `FFF00A`–`FFF00B`: game `0106C2`; driver `072D22` | `A11100`: game `00810C`, `008132`, `019D58`, `019D7E`, `01A02A`, `01A05A`, `01A0FA`, `01A11C`, `01A13A`, `01A15C`; driver `0732A0` |
| both write | `FFF00A`–`FFF00B`: driver `072D3E`; game `0106C2` | `A11100`–`A11101`: driver `072A88` … `0736D2` (10 PCs); game as above |

**In combat the two sides share 3 work RAM bytes outside the stack:
`FFF00A`–`FFF00C` (Confirmed, Host).** The game's sound request routine at
`0x0106A6` searches those three slots for a free one (`0x0106A8`,
`0x0106B6`) and writes the request at `0x0106C2`. The driver reads a slot at
`0x072D22` and clears it at `0x072D3E`. **It is a three-entry request queue
(Supported, Host).** The code agrees, but the meaning of each value was not
traced.

The stack overlaps are 20, 24 and 20 bytes in the three lists, all within
`FFFEA2`–`FFFEB9`. They come from both sides using the same stack at
different times. No value passes between the two sides there, apart from
the `JSR`/`RTS` return address and the interrupt frame. **(Supported, Host;
the values were not compared.)**

Frames 1–1920 add:

- **RAM clears (Confirmed, Host).** Boot code at `0x000266` and an unrolled
  `MOVE.L D1,(A1)+` run at `0x0103D0`–`0x01040E` write the whole driver
  area (`FFF000`–`FFF26F`, and `FFF2B0`, `FFF2E0`, `FFF340`). This shows as
  624 "both write" bytes in frames 1–640 and 1281–1920. The "game writes /
  driver reads" list grows to 181 and 242 bytes there. Its only game-side
  writers are the clears and the request writers below.
- **A second request writer (Confirmed, Host).** `0x011B2A` writes `FFF00A`
  directly (`MOVE.B` from a table), in frames 1281–1920.
- **A status byte (Confirmed, Host).** Game code at `0x010D2E` reads
  `FFF002` (`TST.B $F002.w`), which the driver writes at `0x072FD0`, in frames
  1281–1920.

**Driver code outside its calls (Review Focus 3).** There are two checks.

1. **PC range (Confirmed, Host, frames 1–2580).** Inside the calls the
   driver's code ran from `0x072914` to `0x073A62` (783–924 distinct PCs per
   part). In all four parts, no instruction outside the calls had a PC in that
   range. This check is bound to that range. It cannot see a driver routine
   that lies elsewhere and runs only outside the calls, such as an init
   routine.
2. **Writers (Confirmed, Host, frames 1–2580).** This listing covers every
   instruction outside the calls that wrote the YM2612 (`A04000`–`A04003`),
   the PSG (`C00011`) or the driver's RAM area (`FFF000`–`FFF340`). It found
   36 PCs. They are the boot clear `000266` (209 writes), the boot PSG writes
   at `000290` (4), the stage-load clear `0103D0`–`01040E` (32 PCs, 24–28
   writes each), and the request writers `0106C2` (41) and `011B2A` (1).

   ```sh
   ./invenv.sh python -c "
   import sys
   from collections import Counter
   from pathlib import Path
   from tools.mdrt.access_census import WRITE, address, size, call_spans, load_records, _inside_flags
   tot = Counter()
   for p in sys.argv[1:]:
       recs = list(load_records(Path(p)))
       spans = call_spans(recs, 0x72914)
       for r, f in zip(recs, _inside_flags(recs, spans), strict=True):
           if f or r.kind != WRITE:
               continue
           a = address(r)
           if a in (0xA04000, 0xA04001, 0xA04002, 0xA04003, 0xC00011) or (a + size(r) > 0xFFF000 and a <= 0xFFF340):
               tot[r.pc] += 1
   print(len(tot), 'PCs:', ' '.join(f'{pc:06X}:{n}' for pc, n in sorted(tot.items())))
   " $O/access-1-640.bin $O/access-641-1280.bin $O/access-1281-1920.bin $O/access.bin
   ```

**So no driver-like code ran outside the per-frame calls on this route
(Supported, Host).** Outside the calls, no code wrote the sound ports or the
driver's state except clears, boot PSG writes and requests. A routine that
only reads driver state, or that writes other memory, would pass both
checks. The game reached the driver through the request slots, the status
byte and the RAM clears.

## Interpretation

**Verdict: the driver can run apart from the game, if the port hands across
these (Supported, Host; Modelled for the Saturn side, not built).**

1. **Requests from the game.** Writes to `FFF00A`–`FFF00C` (`0x0106C2`,
   `0x011B2A`).
2. **Slot state back to the game.** The driver clears a slot when it takes
   it. The request routine reads the slots to find a free one, so the game
   must see the clears, or the port must keep the queue on the game's side.
3. **`FFF002` back to the game.** It is read at `0x010D2E`.
4. **Resets.** The boot and stage-load RAM clears wipe the driver's state.
   They must reset a separately kept copy too.
5. **The Z80 bus and DAC mailbox.** Both sides take the Z80 bus at
   `$A11100`. Only the driver writes the DAC request at `$A01FFF` and reads
   `$A01FFD`/`$A01FF6`. The port models the DAC on the host side
   (EXP-0021), so this becomes a message to that model.
6. **Cartridge ROM.** The driver reads its music data from ROM.

Moving the driver would save about 5% of the 68000's frame on average. That
is about 21% of the game's busy work. In the frames where a sound starts, it
would save up to 29% of the frame (combat) or 70% (frame 289). The driver
runs inside the vertical interrupt, before `RTE`. A parallel driver would
take requests up to a frame later than now. **Whether that delay is
audible, and whether game timing depends on the driver's own timing, is
Unknown.** For example, the driver's busy-wait on the YM2612 changes the
68000's cycles.

## Remaining uncertainty

- Only the scripted USA route was observed. Pause, other music, other
  stages, two players and the PAL extra call were not.
- The request queue meanings and the `FFF002` values were not traced.
- Stack overlap was classified by address range, not by comparing values.
- Interrupt stack writes are logged under the interrupted instruction's PC.
- The per-instruction cycle split puts an interrupt's acknowledge time on
  the instruction before it.
