# EXP-0049 — Native sound driver entries: top level, PSG, sample and FM channels

Native rewrite, task 8 (after [EXP-0045](../EXP-0045/README.md),
[EXP-0046](../EXP-0046/README.md) and [EXP-0048](../EXP-0048/README.md)),
2026-11-27 (stages A-C), stage D (the FM channels) the same day.
**Confirmed, Host** for the replay, whole-route and soak results on this
route and these request lists; **Hypothesis** for every Saturn cost figure
(sizes only, and the stage D estimate).

## Question

The second game's music driver (68000 code at `$040000`-`$04291A`, run from
the vertical interrupt by `JSR $40000` and `JSR $40004`) costs about 970
interpreted instructions a frame. Can its two per-frame entries run as
native C that is exact in work RAM, stack, bus write sequence and time,
and how much of the driver can be covered that way in stages?

## Setup

- **Host** Apple M4 Pro, macOS 26.7.3, Apple clang 21.0.0, Python 3.13.13.
  SH-2: `sh2eb-elf-gcc` 11.2.0 in `docker.io/ijacquez/yaul@sha256:68f7dc6f…285e9104`
  (`--platform linux/amd64`, compiler under `/opt/tool-chains/sh2eb-elf/bin`).
- **Base** commit `22db41c` (22 native entries, none in the driver).
- **Inputs**: the second game's USA cartridge (SHA-256 `4a314edb…1369b1`),
  EXP-0042's 9,300-frame route `R` (as in `native_parity.sh`), EXP-0042's
  executed-address counts `sor2-pcs.txt`.

## What was built

### Stages and commits

| Stage | Commit | What is native |
| --- | --- | --- |
| A | `f998a4a` | the soak and sound-log tools; both entries' top level (frame, interrupt mask, saved registers, the Z80 part of `$040000`); every channel routine as 68000 code through `nat_call` |
| B | `620e347` | PSG channels `$042030` and their subroutines (`sor2_snd_psg.c`); the shared commands and modulation (`sor2_snd_cmd.c`) |
| C | `67cb8d6` | the sample (DAC) channel `$04262E` (`sor2_snd_dac.c`) and the FM/sample command handlers it shares |
| D | see "Stage D" | FM channels `$040E46` and their subroutines and commands (`sor2_snd_fm.c`); D0 and D7 carried between channels |

### Tools (`tools/mdrt/run_mdrt.c`, `native_parity.sh`, `replay.sh`)

- `--snd-inject FIRST EVERY COUNT`: before frames FIRST, FIRST + EVERY, …
  the runner calls the driver's request entry `$040008` through `m68k_call`
  with D0 = 0, 1, … (`--snd-base N`: from N; `--snd-list FILE`: the hex
  numbers listed). D0 is put back afterwards; `$040008` saves and restores
  every other register and SR.
- `--bus-log FILE`: every 68000 write to the Z80 area (`$A00000`-`$A0FFFF`),
  the Z80 bus request and reset registers and the PSG, per frame: the count
  and FNV-1a 64 hashes of the (address, size, value) sequence, of the
  sequence with each write's 68000 cycle time, and with the time from the
  frame's first such write. `--bus-log-frames FIRST LAST` lists those
  frames' writes.
- `--no-refresh`: exact timing without the bus refresh delays.
- `--pc-cover FILE` (`-DMDRT_TRACE_HOOK` builds): executed instruction
  addresses, including the injected requests' (seen through a stand-in
  translated runner during the `m68k_call`).
- `native_parity.sh`: compares the sound logs (count and sequence must be
  equal every frame; timed hashes counted, or required with `TIMED=1`) and
  takes `SND_INJECT`, `NO_REFRESH=1` and `BASE_NATIVES=DIR` (the reference
  run is a native run with an earlier commit's routines). `replay.sh` takes
  `REPLAY_RUN_OPTS` for the capture run (the soak's injection).

### Why the timed comparison needs refresh off, and a native reference

On main, before any driver change, a plain run and a native run (the 22
routines) already write the same sound sequence in every frame but at
different times in 9,141 of 9,300 frames (and with the frame-relative time in
most of them): a native routine charges the bus refreshes due inside it
after it returns (`m68k.h`), so the run's phase moves by a few cycles and
YM2612 status polls spin a different number of times (each spin about 20
cycles). With `--no-refresh` the plain and 22-native runs are cycle-equal
over the route except in 8 frames (6 with the frame-relative time): the
vertical interrupt delayed by an atomic native routine (1656-1657, EXP-0045's
settling frames) and request writes from the game's main loop (`$040008`
called by the game) 18 cycles early after a native routine, at 2328, 2420,
2953, 3250, 3300 and 3573. These are outside the driver and unchanged by
this task. So the strict check is **the new natives against main's natives,
both without refresh**: every frame's work RAM, picture, cycle totals and
the timed sound sequence equal (`NO_REFRESH=1 TIMED=1 BASE_NATIVES=…`).

A related observation, not changed here: a native routine's device accesses
are early by its call instruction's time, because the hook and the
translated direct call charge the call instruction after the routine. The
driver's entries pass the `JSR abs.l` time (20 cycles, the only call to
either entry) to the bus at entry and return 20 less, so their accesses
come at the original's bus time. The pad routines' port writes (`$0019DC`)
are 18 cycles early this way (seen in the bus log before the filter was
narrowed to sound devices).

### Routines (`src/native/sor2/sor2_snd*.c`)

- `sor2_snd.c`: `$040000` (`sor2_040000_sound_frame`) and `$040004`
  (`sor2_040004_sound_effects`): MOVE SR / ORI #$700 / MOVEM.L D0-D7/A0-A6
  written to the stack as the original writes them; channel routines with
  the registers the top level sets (A3, A4, A5, A6, D7); the Z80 part (bus
  request, poll, `$A01FF6`, `SF $19(A6)`, release); every register and SR
  put back. Hands itself back (`nat_decline`) when A7 is not in work RAM.
- `sor2_snd_psg.c`: `$042030` with `$0422B4` (silence), `$0422C4`
  (attenuation), `$042388` (volume), `$042376` (release), `$0422F8`
  (envelope), `$0425A0` (sequence end), the fade, the tone, and the PSG-only
  commands `$F0`, `$F1`, `$F2`, `$F7`, `$F8`, `$FB`.
- `sor2_snd_dac.c`: `$04262E` with its fade, panning to YM register `$B6`,
  the sample request to Z80 RAM `$1FFF`, `$04289A`, and command `$FA` (a YM
  register write with the Z80 bus held).
- `sor2_snd_cmd.c`: `$040DE4`/`$040E08` (modulation) and the commands the
  tables share: `$041BF4`, `$041C02`, `$041C5E`, `$041C66`, `$041DC0`,
  `$041DEC`, `$041E0C`, `$041E50`, `$041E78` (and its sub-commands),
  `$041B94`.
- `sor2_snd_fm.c` (stage D): `$040E46`, see "Stage D".

The channel routines are C functions called with C arguments; they keep no
scratch registers. Device accesses (YM2612 status and data, Z80 bus request
and its poll, Z80 RAM, PSG) are made through the bus accessors in the
original order, each after `nat_spend` of the instruction time before it
(`sor2_snd.h`), so poll counts and Z80-area wait states come from the bus
model. Stack data the original pushes is written where it pushes it:
`MOVEM.L D2-D3,-(A7)` before the PSG volume (`$04210A`) and `MOVE.L
A2,-(A7)` in the loop command `$041E0C`.

### Registers a channel routine reads from an earlier one

Checked with a register liveness pass over the translator's C for every
instruction reachable from `$040E46`, `$042030` and `$04262E` (calls and the
six `JSR (PC,Dn)` command tables followed, callee summaries with must-write
sets, byte/word/long parts of data registers tracked separately; a
throwaway script, not kept). Registers a routine may read before writing:
`$042030`: A3, A5, A6, D7 and D0 bits 8-15; `$04262E`: A3, A4, A5, A6, D7;
`$040E46`: A3, A4, A5, A6, D7, D0 bits 0-15 and D2 bits 8-15. The D0 bits
8-15 of the PSG are a false positive (`LSL.W #8,D0` in `$042408` shifts
them out); the FM exposures are resolved in stage D (D0: real, carried; D2:
a false positive). Nothing in the driver reads the X flag. All PSG and sample command handlers read only A0, A3, A5, A6, D7 (and
D0 bits 8-15 as above).

### Paths that never ran in any test

"Ran" means the instruction executed on the route or on a soak (instruction
coverage; individual edges between instructions that ran were not checked
separately). Nothing that never ran is written as C: it goes to the 68000
code with the stack and the registers it reads as the original has them.

| Where | Never ran | How |
| --- | --- | --- |
| PSG dispatch | commands `$F9`, `$FA`, `$FC`, `$FD`; `$F4` sub-commands 2, 5, 7+; `$FF` sub-commands other than `$F3` and `$F5 00`; `$F0` with bit 7 of +$01; `$F1` clamping to 0; `$F7` other than operand 8 unless an effect channel with header +$13 zero; `$F8` above `$16`; `$FB` clamping | handler as 68000 code at the dispatch (`snd_ch_call68k`), decided before it changes anything |
| `$042030` | `$042076`, `$04213E`, `$0421AA`, `$0421CE` | rest of the routine from there (`snd_ch_resume`) |
| `$0422F8`, `$042388`, `$0425A0` | `$042364`, `$04236E`, `$0423AA`, `$0425DC`, `$04260E` | rest from there, with the subroutine's return address (`$0421A0`, `$042112`, `$042098`, `$0420BE`) written at its slot |
| sample dispatch | `$F2`, `$F7`, `$F9`, `$FC`, `$FD`, `$FF`; `$F4` as above; `$FA` with the port masked; `$FB` clamping | handler as 68000 code |
| `$04262E` | `$04263A` (channel off), `$04269A`, `$0426D4`, `$0427F4` (Z80 busy), `$042854` | rest from there |
| `$04289A`, `$0428B6` | `$0428AE`, `$0428DE` (Z80 busy) | rest from there (return address `$042670`, `$042844`) |

The hand-overs are proven on paths that run with the `forced` candidate
(`SOR2_FORCE_INTERPRETER`): every PSG and sample command through
`snd_ch_call68k`, the PSG routine from `$042098`, the sample routine from
`$04264C`, and `$042388` from `$0423B0` (nested, in all three of its
calling contexts). A check of the check: resuming at `$0420A0` instead of
`$042098` makes the forced replay fail.

## Commands

From the worktree root, with `R` the route of `native_parity.sh` (12 blocks;
`B100`, `B345`: the same with 100 and 345 blocks) and `local/inputs` a link
to the main checkout's inputs:

```sh
./invenv.sh python -m pytest -q
# Replay, each entry, route and soaks (CANDIDATES native and forced):
ROM=local/inputs/streets-of-rage-2-usa.md ROUTE="$R" REPLAY_RANDOM=1 REPLAY_MAX=5000 \
  REPLAY_EVERY=4 CANDIDATES="native forced" tools/mdrt/replay.sh 40000 OUT/rp
#   ... 40004; soak: ROUTE="$B100" REPLAY_EVERY=28 REPLAY_RUN_OPTS="--snd-inject 2401 240 256";
#   extended soak: ROUTE="$B345" REPLAY_EVERY=95 REPLAY_RUN_OPTS="--snd-inject 2401 240 896 --snd-list LIST"
# Whole route and soaks, three ways:
tools/mdrt/native_parity.sh OUT/plain
NO_REFRESH=1 TIMED=1 BASE_NATIVES=MAIN/src/native/sor2 tools/mdrt/native_parity.sh OUT/base-nr
NO_REFRESH=1 tools/mdrt/native_parity.sh OUT/plain-nr
#   ... each again with ROUTE="$B100" SND_INJECT="2401 240 256"
#   and ROUTE="$B345" SND_INJECT="2401 240 896 --snd-list LIST"
#   (MAIN: git archive 22db41c src/native in a scratch folder;
#    LIST: $0100-$017F, $0200-$027F, ..., $0700-$077F, one per line)
COUNTS=.../sor2-pcs.txt NATIVES=1 TIMING=exact tools/mdrt/sor2_parity.sh OUT/aot-exact
#   ... TIMING=transfer, TIMING=bulk
# Per-number effect: --snd-inject 2401 1 1 --snd-base N on 3,100 frames of R,
#   frames 2401-2640 of --bus-log against a run without the request
# Stage D: the replays again with REPLAY_Z80_FREE=1 (the Z80's busy flag read
#   as clear, as at run time); D0 carried, by pokes (replay_run.c REPLAY_POKE,
#   "d0=1234 A014=00 A015=C1 ..."; the cases are under "Stage D")
# Coverage: -DMDRT_TRACE_HOOK run_mdrt with --pc-cover, route and soaks
# Load: as EXP-0043 (-DMDRT_PROFILE, --frame-stats, route_load --window 600
#   --at 2401 --at 6001 --at 8401) for plain, 22db41c's natives and stages A-C
# SH-2, in the image above, each new file:
sh2eb-elf-gcc -std=c11 -Wall -Wextra -Werror -O2 -m2 -mb -specs=yaul.specs -Isrc/mdrt -c FILE
```

## Results

### Replay (Confirmed, Host)

Every register, SR, work RAM outside the reference's return address slots,
the sequence of bus writes and device reads, and cycles compared;
`NAT_CHECK_ALIGN` on. Candidates `native` and `forced` gave the same counts.

| Captures from | Entry | Captured | Frames | Unsupported | Different | Cycle mismatches | 68000 code |
| --- | --- | ---: | --- | ---: | ---: | ---: | ---: |
| route, stage C | `$040000` | 2,300 | 159-9298 (314 in 2400-3600, 224 in 8400-9300) | 0 | 0 | 0 | 2,151 |
| route, stage C | `$040004` | 2,300 | 159-9298 | 0 | 0 | 0 | 2,300 |
| soak (256 numbers) | `$040000` | 2,260 | 183-63850 | 0 | 0 | 0 | 64 |
| soak | `$040004` | 2,260 | 183-63850 | 0 | 0 | 0 | 2,260 |
| extended soak | `$040000` | 2,279 | 250-215697 | 0 | 0 | 0 | 2,273 |
| extended soak | `$040004` | 2,279 | 250-215697 | 0 | 0 | 0 | 2,279 |

Stages A and B passed the same route replays (2,300 each, native and
forced) and stage B the soak replay. "68000 code" is the FM channels (and
in `forced` runs the hand-overs). In the 256-number soak the music is
stopped from request `$00E0` on for most of the run (`$040000` mean 808
cycles), hence the extended soak.

### Soaks (Confirmed, Host)

- **Requested soak**: `--snd-inject 2401 240 256` (D0 = `$0000`-`$00FF`),
  route of 100 blocks, 63,860 frames. No fault. But in this driver D0's
  high byte selects the request kind (`$01xx`-`$07xx` start music and
  effects, `$00xx` are commands: 1-6 and `$E0`-`$E7`); a single request of
  each `$00xx` changes the sound writes of the next 240 frames for only 10
  numbers (`$0000`-`$0004`, `$00E0`-`$00E2`, `$00E6`, `$00E7`).
- **Extended soak (decided here)**: every `$0000`-`$07FF` was first
  requested alone at frame 2401 (3,100 frames of `R`, frames 2401-2640 of
  the sound log against a run without it): 58 numbers make the plain run
  fault (all with low byte `$80` or more, in kinds 1, 3, 4, 6, 7: their
  tables are shorter); per kind, of the numbers below `$80`, these change
  the sound writes (and add writes): 1: 128 (57), 2: 128 (128), 3: 83 (83),
  4: 83 (83), 5: 0, 6: 83 (1), 7: 83 (83). Requesting every non-faulting
  number in a row still faulted the plain run (a song with a high number
  runs into bad data later), so the extended soak requests `$0100`-`$017F`,
  `$0200`-`$027F`, …, `$0700`-`$077F` (896 numbers) every 240 frames: 345
  blocks, 215,760 frames, no fault.

Whole-route tool on the soaks (stage C):

| Run | Reference | Frames | Work RAM / picture | Cycles | Sound sequence | Timed (relative) |
| --- | --- | ---: | --- | --- | --- | --- |
| soak, refresh on | plain | 63,860 | OK (36 excused, 5 settling) | 8,174,366,910 / …918 | equal every frame | 63,702 (63,700) differ: refresh |
| soak, no refresh | main's natives | 63,860 | OK (0 excused) | equal | equal | **0 (0)** |
| soak, no refresh | plain | 63,860 | OK (1 excused) | equal | equal | 38 (36): as main |
| extended, refresh on | plain | 215,760 | OK (61 excused, 4 settling) | 27,618,507,910 / …897 | equal (3 straddles) | 215,596 differ: refresh |
| extended, no refresh | main's natives | 215,760 | OK (2 excused) | …084 / …085 | equal (2 straddles) | 212,876 (**0**) |
| extended, no refresh | plain | 215,760 | **FAIL** at 3841-3842 (as main) | …079 / …085 | equal (2 straddles) | 212,882 (192, as main) |

Straddles: in frames 2881 and 5041 (and 3841 with refresh) the plain run's
frame ends inside the driver (PC `$0418B4`, `$042266`): after some music
requests the driver's work exceeds what is left of the frame. The 68000 code
is cut by the frame's end, the native entry is one step, so writes move to
the next frame and the run's phase moves by a cycle afterwards (hence the
absolute time differences after 2881). `native_parity.sh` now accepts a
frame whose sequence differs when the run's whole sequence so far is equal
again within two frames (a cumulative hash in `--bus-log`), lists it, and
with `TIMED=1` requires the frame-relative times equal elsewhere.

The extended soak's failure without refresh against plain (work RAM at
frame 3842, both runs in the wait loop) and its 192 relative-time
differences are main's: plain against main's 22 natives (`22db41c`'s
sources with this task's runner and script) fails the same way at the same
frame with the same 192; against main's natives this task's entries are
equal there. Not investigated (outside the driver; frame 3841 ends at
`$00B518`, in the text and prompt code).

Sound write totals are equal in every run (route: `zram_w=8636 ym_w=193470
psg_w=48384`; soak: `8389 / 243626 / 7259`).

**Finding (fixed, stage C)**: the first run of the soak against main's
natives without refresh found the sample channel's panning path (which ran
only in the soak) 28 cycles long: after the panning the original's `BRA.W`
returns to the `NOP` after the panning test, the C went back to the test.
No replay capture had taken that path.

### Whole route (Confirmed, Host)

Stage C (and A and B the same):

- `native_parity.sh`: `NATIVE PARITY OK`; plain 1,190,347,262 cycles,
  native 1,190,347,268; 36 excused frames (19 on main; the new ones are
  menu frames before 1800 whose plain run ends in the busy loop at
  `$0030FA`-`$003140`), 5 settling frames as on main; pictures equal.
- `NO_REFRESH=1 TIMED=1 BASE_NATIVES=main`: `NATIVE PARITY OK`, 0 excused,
  cycles equal (1,190,346,604), sound log equal in every frame including
  absolute times.
- `NO_REFRESH=1` against plain: `NATIVE PARITY OK`, cycles equal, timed
  differences in the 8 frames main's natives already give.
- `NATIVES=1 sor2_parity.sh` (translated code calling the natives):
  **exact: `PARITY OK`** (and its `native_parity.sh` step `NATIVE PARITY
  OK`, 1,190,347,268 cycles). **transfer and bulk: MISMATCH** — see below.

### Translated code in relaxed timing: not passing (fixed in `93a0db3`)

With stage A's natives already (top level native, FM, PSG and sample
channels as 68000 code through `nat_call`), the interpreter and translated
runs with natives part at frame 485 in transfer timing (2 cycles, 11
instructions: a status poll spinning differently) and stay apart (cycles
1,190,347,277 against …273, pictures equal); bulk likewise. Main passes
(checked from an export of `22db41c`). Removing the entries' 20-cycle call
lead does not change it. The cause is in running device-polling 68000 code
through `m68k_call` in a relaxed mode, where the interpreter and the
translated runner settle bus time at different points (`m68k.c`
`run_from_native`); not investigated further or fixed here. Until it is,
these entries should not be enabled in a relaxed-timing build, or the FM
channels must become native too (stage D) so that no polling 68000 code runs
inside the call.

**Fixed afterwards (2026-11-27, commit `93a0db3`, Confirmed, Host).** The
cause was as suspected. In bulk and transfer timing `m68k_run` settles the
refresh delay (2 cycles per 128 instruction cycles) after every interpreted
instruction, and translated code settles before every bus access, so both
show a device the same time. `run_from_native` settled only before a
translated run: the interpreter ran a called subroutine with the delay
unsettled, and the FM routine's first YM2612 write of frame 485 came 6
cycles earlier in the interpreter run than in the translated run (bus log:
`$A11100` at 61,848,372 against 61,848,378), after which a status poll
spun differently. `run_from_native` now settles at the start of the call
and after each interpreted instruction. A unit test with synthetic code
(`tests/c/test_native.c`, `test_call_relaxed_settles`) failed before the
change and passes after. With it, `NATIVES=1 tools/mdrt/sor2_parity.sh`
prints `PARITY OK` in exact (with `NATIVE PARITY OK`), transfer and bulk
timing; the translated run's digests did not change, the interpreter's now
equal them. `TIMING=transfer` without natives: `PARITY OK`. pytest: 274
passed. The earlier 22 routines passed before the fix because none of their
called subroutines reads a device whose answer depends on the time.

### Coverage (Confirmed, Host)

Executed instruction addresses in `$040060`-`$04291A` (`--pc-cover`,
the injected requests included): route 2,330 (as `sor2-pcs.txt`), soak
2,431 (22 of the route's not among them), extended soak 2,464; all three
2,587. Native code covers what ran on the route or the 256-number soak;
paths that first ran in the extended soak are still handed over.

### Load (Confirmed, Host)

Non-idle interpreted instructions per frame (mean / max), and the 68000
instructions still run inside the two entries (main's `call_interp_insns`
subtracted; before: the driver interpreted in full).

| Window | Plain | Main (22 natives) | Stage A | Stage B | Stage C | Stage D |
| --- | --- | --- | --- | --- | --- | --- |
| 2401-3000 | 7,179 / 11,303 | 2,221 / 6,517 | 2,151 / 6,496 | 1,825 / 5,455 | 1,802 / 5,299 | 1,250 / 1,835 |
| 6001-6600 | 4,605 / 7,417 | 1,691 / 4,345 | 1,620 / 4,290 | 1,342 / 3,700 | 1,318 / 3,596 | 781 / 902 |
| 8401-9000 | 7,131 / 11,373 | 2,188 / 6,344 | 2,118 / 6,315 | 1,786 / 5,513 | 1,763 / 5,390 | 1,187 / 1,918 |
| in the entries, 2401-3000 | | 971 | 901 | 576 | 552 | 0 |
| in the entries, 6001-6600 | | 909 | 839 | 561 | 537 | 0 |
| in the entries, 8401-9000 | | 1,001 | 931 | 600 | 576 | 0 |

(971 = the 908 + 63 measured before.) What remained in the entries after
stage C was the FM channels. Stage D (measured with stage C again, from an
export of `93a0db3`, which reproduced the stage C column): the 68000
instructions run through `m68k_call` per frame fell from 923.0, 655.2 and
889.0 to 370.9, 118.2 and 312.9, by 552.1, 537.0 and 576.1, the whole of
stage C's figure: on the route nothing in the entries runs as 68000 code (no
hand-over is taken). The rest of `call_interp_insns` is the other natives'
calls, as on main.

### SH-2 size (Hypothesis for cost)

`.text` bytes, each file alone at `-O2`, `-Wall -Wextra -Werror` clean:
`sor2_snd.c` 1,764; `sor2_snd_cmd.c` 3,488; `sor2_snd_psg.c` 7,596;
`sor2_snd_dac.c` 4,352; `sor2_natives.c` 196 (24 entries). Stage D (sum
of the function sections): `sor2_snd_fm.c` 11,256; `sor2_snd.c` 1,680;
`sor2_snd_cmd.c` 3,572 (the D0 stores); the others unchanged.

### What a relaxed version could drop

All device accesses are kept, in order and at the original's bus time. The
bus model grants the Z80 bus at once, so every `BTST #0,$A11100` poll ends
on its first read; a relaxed version could drop those polls, the
`$A01FFD` busy reads with their never-taken retry loops, the YM2612 status
polls (`TST.B (A4); BMI`) if the YM writes are timed some other way, the
`NOP` padding, and the bus request/release pairs around each YM write
(keeping one pair around the frame's writes); the PSG writes have no waits.

## Saturn timing with stages A–C (2026-11-27, Confirmed, Saturn emulator)

Main at `93a0db3` (24 native entries: the 22 of EXP-0048 and the two sound
entries, FM channels still 68000 code inside them). Image `SOR2-T2S-NAT24`
(and `-PROF`), built and run as EXP-0048's `SOR2-T2S-NAT22C`:
`NATIVES=1 tools/saturn/sor2_bench_check.sh`, then
`tools/saturn/sor2_bench_image.sh NAME TIMING=transfer PORT_SSHOFF=1
NATIVES=1` (`MDRT_PROFILE=1` for the second), Mednafen 1.32.1, muted,
unthrottled, 4 MiB RAM cartridge. BIN SHA-256 `4ec94273…b2e93c3d`, `.text`
542,720, High WRAM end `0x060C6EF0`, work RAM `CED0318D`, 67,066,371
instructions, `CHECKS 900`, `ALL OK`, sound `TRIES 1`.

Full cache mode, step + conversion ticks per frame (a frame is 3,507),
VBlanks per 600 frames:

| Window | 22 entries (EXP-0048) | 24 entries | Change in step | Share and speed with 24 |
| --- | ---: | ---: | ---: | --- |
| 2401–3000 | 5013 + 698, 1,003 | 4631 + 695, 937 | −382 (−7.6%) | 152%, 64.0% |
| 6001–6600 | 3586 + 142, 664 | 3237 + 136, 605 | −349 (−9.7%) | 96%, 99.2% |
| 8401–9000 | 4958 + 504, 959 | 4581 + 500, 895 | −377 (−7.6%) | 145%, 67.0% |

Profile slots, 8401–9000, full mode (calls per frame), 22 → 24 entries:
FRAME 5090 → 4688, AOT 4033 (46) → 3725 (38), STEP 712 (36) → 643 (32),
VDPW 758 → 740 (81), IDLE 77 → 70, SOUND 154 → 155, SNDW 46 → 43.

The PSG and sample channels and the top level took 419 68000 instructions a
frame out of the translated code in the street (971 → 552, host) and 382
ticks out of the step: about 0.9 tick (117 SH-2 cycles) per instruction
removed, net of the native code that replaced them. The quiet window now
fits a frame on average. **Hypothesis:** at the same rate the FM stage
(552 instructions) is worth about 500 ticks more, which would leave the
street near 138% and the alley near 131%; not measured. One run of each
image; final screens in `local/mdrt/exp48/SOR2-T2S-NAT24*` (not tracked).

## Stage D: the FM channels (2026-11-27, Confirmed, Host)

Base: main at `323e237` (stages A-C and the relaxed-timing fix `93a0db3`).

### What was built

- `sor2_snd_fm.c`: `$040E46` and everything it reaches as C: the gate
  (key off `$040E84`; the carriers at the release volume, `$040EE0`), the
  sequence (`$040F06`-`$041050`: commands through the table at `$041B74`,
  the zero byte `$041CA4`, rests, notes with the frequency table at
  `$04293E`), the modulation step and the music fade (`$041060`), the
  instrument (`$0416B0` with `$041646`, release rates to `$FF`, and the 25
  instrument bytes), the panning (`$041A14`), the carrier levels (`$041A9A`),
  the registers queued by `$FA` (`$041996`), the frequency (`$04111C`, with
  channel 3's four operator frequencies `$041154`), register `$27` and the
  key off and on (`$041500`). FM-only commands: `$F2` (`$041C3C` with
  `$041F00`), `$F7` (`$042002`), `$FA` (`$041C74`), `$FC` (`$041F0E`); the
  others through `sor2_snd_cmd.c`. Every YM2612 write is made as the
  original makes it (bus request and poll, the Z80's busy flag, the status
  poll before each byte, the five NOPs, the release; 30 write sites, one
  helper).
- `sor2_snd.c`: the seven `nat_call`s to `$040E46` replaced by
  `snd_fm_channel` (`snd_call68k` removed, unused).
- `sor2_snd_cmd.c`: the shared routines (`$040E08` and the shared commands)
  now leave D0 in the CPU as the original does (below). The PSG and sample
  channels do not read it; their results are unchanged.
- `tools/mdrt/replay_run.c` (and `replay.sh`'s notes): `REPLAY_Z80_FREE=1`
  answers reads of `$A01FFD` with bit 7 clear in both runs, and
  `REPLAY_POKE` takes `dN=VALUE` (a data register) besides work RAM.

### The registers EXP-0049 left open

- **D0 bits 0-15: real, carried.** At `$041984`, after an instrument request
  (bit 0 of +$01) with bit 7 of +$01 set, `MOVE.W D0,8(A6)` stores D0.W as
  the last frequency written (+$08), which the frequency test at `$041128`
  compares with the new frequency. When the instrument is loaded, `$041646`
  has just left D0 = `$FFFF`; but when an effect has the port (bit 6 of
  +$01) the load is skipped and D0.W is whatever the channel routine was
  given: what the previous FM channel left, through any channel that
  returned early (off, `$040E52`; turned off by a command, `$041B72`), back
  to the entry's caller (the code the vertical interrupt stopped). The C
  therefore keeps D0 in the CPU exactly as the original at every point where
  the original writes it (in `sor2_snd_fm.c`, and in `sor2_snd_cmd.c` for
  `$040E08` and the shared commands); the top level passes the caller's D0
  in untouched, and each channel finds what the previous one left. The
  effect is small: +$08 is then overwritten by the frequency unless the two
  are equal, so only the time differs (the store, the port test and a
  branch: 40 cycles). No capture of the route or the soaks takes this path
  with a D0 from outside the call: a mutant that sets D0 to `$12345678` at
  every FM channel's entry passes every replay above. So the carry is
  proved on constructed captures (`REPLAY_Z80_FREE=1`, the 2,300 route
  captures of each entry, `REPLAY_POKE` with header +$0C cleared and the
  block's +$00 = 0, +$01 = `$C1`, +$06 = +$07 = `$10`, +$0A = `$1234`,
  +$20 = +$7C = 0): (A) channel 1 with the caller's D0 = `$1234`; (B)
  channel 1 off, channel 2 with the caller's D0 = `$1234`; (C) channel 1
  masked with frequency `$1234` (it leaves D0.W = `$1234`), the caller's
  D0 = `$5555`, channel 2 as in A; (E) entry `$040004`, effect channel
  `$FFA5B4` as in A. The native routine: 0 differences, cycles exact, in
  all four; the mutant: 2,300 of 2,300 captures differ in each (40 cycles).
- **D2 bits 8-15: a false positive.** Their only read is `AND.W #7,D2` at
  `$041AAE` in `$041A9A`, after `MOVE.B $19(A6),D2`: the AND clears bits
  8-15 whatever they were, and its flags are replaced by the next
  `MOVE.B (PC,D2.W),D2` before any branch. Every other word read of D2 in
  the routine and its commands follows a `MOVEQ #0,D2` or `MOVE.W` in the
  same call (`$040F0A`, `$041158`, `$041B94`, `$04199E`, `$041C84`). The C
  does not keep D2.

Other registers: the routine leaves D7 (the top level goes on from it) and
A0 as the original; the rest are put in the CPU only where 68000 code takes
over and reads them.

### Paths that never ran, hand-overs

Instruction coverage in the FM code (1,241 decoded addresses; tables left
out): 1,055 ran on the route (none more in the soak), 9 first in the
extended soak, 177 never (the Z80-busy retries of the 30 write sites, five
instructions each; the fade in; the dead `MOVEA.L $10(A6),A0` at `$041740`;
`$FF` sub-commands; `$F9`).

| Where | Never ran (or extended soak only) | How |
| --- | --- | --- |
| FM dispatch | `$F9`; `$FD` (extended); `$F2` adding to +$20 (extended); `$F7` with zero offsets on channel 3 (extended); `$FA` with a full queue; the never-ran cases of `$F4`, `$FB`, `$FF` as before | handler as 68000 code at the dispatch (`snd_ch_call68k`), decided before it changes anything |
| `$040E46` | `$040F7A` (gate not below the length; extended), `$041068` (fade in), `$041A0A` (queued registers while masked; extended) | rest of the routine from there (`snd_ch_resume`) |
| every YM2612 write | Z80 busy (`$A01FFD` bit 7): release, retry | rest from the release, with the registers the retry reads; inside `$041A9A`, `$041646`, `$041CA4` and `$FC` with their return addresses written (two levels: `$041646` inside `$041CA4`) |

Decided here: the paths that ran only in the extended soak stay handed over
(not written as C); the extended-soak replay captured one of them (`$F2`
adding, 4 captures, through `snd_ch_call68k`).

The hand-overs are proven with the `forced` candidate: every command
through `snd_ch_call68k`; the routine from `$040EF8` (odd D7.B) or
`$041500` (even); `$041A9A` from `$041AA4` in both of its contexts (return
`$040EF8`, `$041A96`); `$041646` from `$04164E` in both (return `$041728`,
and `$041D36` inside `$041CA4` with `$040F1E` above it). A check of the
check: resuming at `$040EFC` instead of `$040EF8` makes the forced route
replay of `$040000` differ in 2,150 of 2,300 captures. The busy hand-overs
run in the ordinary replays: the replay answers device reads with random
values, so the reference retries about every other YM write and the native
routine hands over there (route, `$040000`: 68000 code in 2,087 of 2,300
captures, through 15 different retry sites, all equal). With
`REPLAY_Z80_FREE=1` the native routine runs no 68000 code in the route and
soak captures (extended soak: the sample channel's `$04263A` and the 4 `$F2`
captures), so its long paths (an instrument is 22 held writes) are replayed
natively too.

### Results

Replay (every register, SR, work RAM outside return address slots, bus
write and read sequence, cycles; `NAT_CHECK_ALIGN`), candidates `native`
and `forced`, both entries:

| Captures from | `$040000` | `$040004` | With `REPLAY_Z80_FREE=1` |
| --- | --- | --- | --- |
| route (2,300 each; 314 in 2400-3600, 224 in 8400-9300) | 0 different, cycles exact | 0, exact | 0, exact; native: no 68000 code |
| soak (2,260 each) | 0, exact | 0, exact | 0, exact; native: no 68000 code |
| extended soak (2,279 each) | 0, exact | 0, exact | 0, exact |

Unsupported captures: 0 everywhere. **Finding (fixed):** the first route
replay of `$040000` differed in 104 captures (cycles and the bus sequence):
the carrier test in `$041A9A` is `BTST #0,D2`, written first as bit 1.

Whole route and soaks (`native_parity.sh`), the three ways:

| Run | Reference | Result |
| --- | --- | --- |
| route, refresh on | plain | `NATIVE PARITY OK`; 1,190,347,262 / 1,190,347,268 cycles; 36 excused, 5 settling (as stage C) |
| route, no refresh | `93a0db3`'s natives, `TIMED=1` | OK; cycles equal (1,190,346,604); 0 excused; sound log equal in every frame, absolute times included |
| route, no refresh | plain | OK; cycles equal; timed differences in main's 8 frames |
| soak, refresh on | plain | OK; 8,174,366,910 / …918; 36 excused, 5 settling |
| soak, no refresh | `93a0db3`'s natives, `TIMED=1` | OK; cycles equal (8,174,366,317); 0 excused; 0 timed differences |
| soak, no refresh | plain | OK; 38 (36) timed differences, as main |
| extended, refresh on | plain | OK; 27,618,507,910 / …897; 61 excused, 4 settling; 3 straddles |
| extended, no refresh | `93a0db3`'s natives, `TIMED=1` | OK; cycles equal (27,618,503,085); 0 excused; **0 straddles, 0 timed differences** |
| extended, no refresh | plain | FAIL at 3841-3842 and 192 relative-time differences, as main and stage C |

Sound write totals are equal in every run. Against stage C's natives the FM
channels change nothing at all, not even the frame-end straddles, since
both entries were already one step. `NATIVES=1 tools/mdrt/sor2_parity.sh`:
`PARITY OK` in exact (with `NATIVE PARITY OK`, 1,190,347,268 cycles),
transfer and bulk timing. `./invenv.sh python -m pytest -q`: 274 passed
(the first run found the name `ym_free` in the new file: the portability
test forbids the token `free`; renamed `ym_release`).

Load: the stage D column under "Load" above. Sizes: under "SH-2 size".

**Hypothesis (not measured):** at the Saturn rate measured for stages A-C
(about 0.9 tick per 68000 instruction removed) the FM stage's 552
instructions are worth about 500 ticks a frame in the street. Something
that may eat into it: the translator still translates `$040E46` (it is
called from C, not through a native table entry), so its blocks are dead
weight in the 6,000-instruction budget of `saturn/port/sor2_aot_profile.txt`;
the profile is not changed here.

## Saturn timing with the whole driver native (2026-11-27, Confirmed, Saturn emulator)

Main at `0e1098d` (stage D merged; 24 native entries, no 68000 code left
inside the two sound entries on the route). On main after the merge:
`NATIVES=1 tools/mdrt/sor2_parity.sh` `PARITY OK` in exact (with `NATIVE
PARITY OK`), transfer and bulk timing; pytest 274 passed. Image
`SOR2-T2S-NAT24D` (and `-PROF`), built and run as `SOR2-T2S-NAT24` above.
BIN SHA-256 `d72a927e…8b29e73845`, `.text` 554,464, High WRAM end
`0x060C9EF0`, work RAM `BC8544EB`, 62,566,850 instructions, `CHECKS 900`,
`ALL OK`, sound `TRIES 1`.

Full cache mode, step + conversion ticks per frame (a frame is 3,507),
VBlanks per 600 frames:

| Window | 22 entries (EXP-0048) | Stages A–C | Whole driver native | Share and speed |
| --- | ---: | ---: | ---: | --- |
| 2401–3000 | 5013 + 698, 1,003 | 4631 + 695, 937 | 4149 + 689, 853 | 138%, 70.3% |
| 6001–6600 | 3586 + 142, 664 | 3237 + 136, 605 | 2765 + 131, 600 | 83%, 100% |
| 8401–9000 | 4958 + 504, 959 | 4581 + 500, 895 | 4082 + 494, 808 | 130%, 74.3% |

Profile slots, 8401–9000, full mode (calls per frame): FRAME 4221, RUN
4189, AOT 3241 (38), IDLE 73 (27), STEP 654 (32), IRQ 8, VDPW 740 (81),
SOUND 154, SNDW 36.

The native driver took 864, 821 and 876 ticks a frame out of the step
against the 22-entry image, of the 1,136–1,238 the 68000 driver cost there
(EXP-0048's spans): about 340 ticks remain for the native driver, which
still makes every device access of the original (bus requests, polls,
status reads). The quiet window runs at full speed; the busy windows still
need 1,331 and 1,069 ticks a frame less. Stage D's gain (482, 472, 499)
matched the projection made from stages A–C (about 500). One run of each
image; final screens in `local/mdrt/exp48/SOR2-T2S-NAT24D*` (not tracked).

## What this shows and does not show

- **Confirmed (Host):** the two entries' top level, the PSG channels and
  the sample channel are exact against the 68000 code on 2,300 route
  captures of each entry and 2,260 and 2,279 soak captures, and over the
  route, the 63,860-frame soak and the 215,760-frame extended soak against
  main's natives without refresh: work RAM, pictures, cycles and the timed
  sound sequence.
- **Confirmed (Host), stage D:** the FM channels too, the same ways; against
  stage C's natives every frame of the route and both soaks is equal,
  absolute sound-write times included; the D0 carried between FM channels
  is proven on constructed captures. On the route no 68000 code runs inside
  the entries.
- **Fixed afterwards:** `sor2_parity.sh` with natives in transfer and bulk
  timing did not pass with these commits alone; `93a0db3` fixes it (above).
- **Not shown:** the never-ran paths as C (none written); the edges between
  instructions that ran individually; Saturn timing with stage D.

Run folders, captures and binaries were in a scratch directory and are
deleted.
