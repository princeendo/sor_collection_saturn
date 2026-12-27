# EXP-0101 — Why the collection disc does not load on the console

- **Date** 2026-12-17
- **Task** M2.3-hardware (Colin: "the disc is not loading on Saturn hardware")
- **Evidence** Emulator (Mednafen 1.32.1, full SH-2 cache; Emir 0.4.0) for
  every result below. 2026-12-26: `SOR1-M33`, which has the reset, starts on the
  console ([EXP-0102](../EXP-0102/README.md)); the re-staged kit below was not run and is overtaken
- **Source** the M2.3-hardware candidate `4adc5a13` and this change

## Symptom and what was known

The M2.3-hardware kit (five images from `build_collection.sh`, staged
2026-12-11) does not load on Colin's Saturn with a Satiator. It is the
first collection disc to reach a console: every earlier console image
(`HW-001`, EXP-0034, EXP-0053, EXP-0082, EXP-0084) was a single program
built from `saturn/port`, `saturn/sound_player`, `saturn/hwcost` or
`saturn/diagnostic`. M0.2 lists console
runs as not covered, so the launcher, the executable switch and Backup RAM
never ran on a console.

## The staged image in two emulators (tier: Emulator)

`SOR2-M23/sor-collection.cue` (SHA-256 of the `.bin`
`5dea7cc5…ec76`, as staged) boots to the M0 shelf in Mednafen with the
USA BIOS (`mpr-17933`) and the Japanese BIOS (`sega_101`), full cache
emulation, and in Emir (EXP-0015 frame-step frontend, 2,552 frames). So
the image and its IP.BIN pass a normal BIOS boot. The fault is in what only
the console has: the state the Satiator menu leaves, real Backup RAM and
cartridge contents, and RAM that survives a reset.

## Differences from the console-proven images

| | Console-proven images (`saturn/port`, `sound_player`, `hwcost`, `diagnostic`) | Collection disc |
|---|---|---|
| CD block at boot | `cd_block_init()` first in `user_init` in the two that read the CD (`saturn/port`, its `main.c` now only at tag `archive/hybrid-exp0100`, and `sound_player`, EXP-0034 `SOUND-CHK`; review round 14); Mednafen-only programs too: `natbench`, `rendbench`, `liftbench`, `card_probe`, `audio_bench`; `hwcost` and `diagnostic` never touch it | never reset, and reads the CD |
| IP.BIN Stack-S | `0x06001E00` | `0x06002000` |
| BIOS Backup RAM library | not used | `BUP_Init` before video init, in every executable |
| State across a reset | none kept | launcher trusts a sealed handoff in Low WRAM |
| CD reads | Yaul `cdfs` and `cd_block_sectors_read` | the same, plus its own filter ranges |

IP.BIN is otherwise identical (security code and area symbols byte for
byte, `JTUE`, 1st-read `0x06004000`, the first file at LBA 33).

## Hypotheses, ranked

1. **H1 — CD block state (most likely).** libyaul's `cd_block_sectors_read`
   (used for MANIFEST.BIN, every executable and pack) resets only
   partition 0, connects the drive to filter 0 and waits, with no time
   limit, for sectors in partition 0. It never sets filter 0's output.
   `cd_block_init` (file abort, Init CD System, end transfer, selector reset
   `0xFC`) is what restores filter *n* → partition *n*. Without it the
   launcher depends on what the BIOS or the Satiator menu (which switches
   the CD block in and out of its API mode with its own commands, see
   `saturn/vendor/libsatiator`) left. A hang there is before the first
   VDP2 commit, so the screen stays black.
2. **H2 — BIOS Backup RAM library.** Never run on a console. M0.2
   saw it fault in the BIOS decompressor in Mednafen (mechanism unknown,
   console not checked) and worked around it by order. It runs before
   any picture, so a hang is also black.
3. **H3 — stale handoff.** The launcher's cold boot leaves a sealed handoff
   with `target == LAUNCHER` in Low WRAM. After a reset or a Satiator image
   swap (the kit has five images) the next launcher took it as a return
   from a game and kept the previous disc's executable FADs, sizes and
   CRCs. Effect: games fail to load (`CRC mismatch`, `CD read failed`) or
   load from the wrong place.
4. **H4 — IP.BIN Stack-S** differs from every proven header (low).
5. **H6 — libyaul's status check (found in review round 6, not
   changed).** `_return_status_check` fails a command that ran if any of
   the low four bits of CR1 (the play repeat count) are set.
   `cd_block_sectors_read` stops at the first failed step (Reset Selector,
   device connection, play), so with a non-zero repeat count every read
   would fail. Mednafen reports 0 after the BIOS's reads; the console's
   value is unknown. Each read fails at once, but the directory read
   never ends: `cdfs_filelist_walk` ignores the failed read, and
   `__dirent_walk` then takes the zeroed sector buffer as a "." entry
   of 0 sectors, so its sector count goes from 0 to `0xFFFFFFFF` and it
   reads sector after sector (disassembly, review round 12; round 11's
   reading, "white, then DISC PROBLEM", was wrong). The trace image
   would stop after mark 6, as any other directory-read hang does, so
   in that image mark 6 is grey instead of blue when CR1's low nibble
   is non-zero: grey means H6, blue a read hang with a zero repeat
   count.
6. Not supported by the evidence: image format (the same `iso_to_bin` path
   made every proven `.bin`), region (both BIOSes boot it), cache coherency
   or DMA in the switch (audit below).

## Changes

- `sat_hw_init` (every executable) calls `cd_block_init()` first (H1),
  then Init CD System with standby 0. libyaul's init sends standby 2
  (disassembled: CR2 = 2, ECC 4, 15 retries); 0 is the drive's default
  spin-down, as Sega's SBL `CDC_CdInit(0, 0, …)`. With a pressed CD a
  short standby would add spin-up time to loads after an idle moment
  (review round 1; the Satiator hides it). The console-proven images ran
  with standby 2.
- If `cd_block_init()` reports failure, `sat_hw_init` still sends File
  Abort, End Data Transfer and Reset Selector `0xFC`, repeated until the
  block takes the reset (review rounds 3, 5, 6, 10 and 11). From the disassembly, libyaul's
  commands fail in two ways, and its init returns at the first failure:
  - **-1, not taken:** `cd_block_cmd_execute` sends nothing while CMOK
    is clear, or the reply times out, or its status byte is REJECT `0xFF`
    or has WAIT `0x80` set.
  - **-6 to -10, done:** after the block ran the command (and, for the
    selector reset, ESEL came back), `_return_status_check` fails it if
    any of the low four bits of CR1 (the play repeat count) are set. With
    a non-zero repeat count left by the BIOS or a menu, `cd_block_init`
    fails on its first command, File Abort, and never sends the selector
    reset: one more way H1 can happen on a console only.

  So the fallback waits for CMOK before each command and sends File
  Abort and End Data Transfer before each selector reset, as libyaul's
  init does (review rounds 10 and 11: the block refuses selector commands
  while a file-system operation or a transfer runs). It repeats the three
  only while the reset returns -1. Init CD System (standby 0)
  then follows on every path, also sent until it is not -1: libyaul's
  ESEL wait after a selector reset does not clear ESEL first, so it can
  return while the reset still runs, and the block answers WAIT (review
  round 8). A block that never takes it
  stays on stage 1 (red) in the trace build. The init never fails in an
  emulator, so the fallback was tested alone: a local patch (not
  committed) skipped `cd_block_init()` and ran only the fallback, on the
  `SAT_CD_DIRTY_TEST` build. It boots to the shelf.
- The launcher clears `bins[]` on every boot and rebuilds them from
  MANIFEST.BIN when the directory read works (H3; review round 10: cleared
  even when it fails, so the shelf lists no game from the last disc).
- `IP_SLAVE_STACK_ADDR` `0x06001E00`, as every proven image (H4).
- Console diagnosis knob `EXTRA_CFLAGS_ALL=-DSAT_BOOT_TRACE`: the VDP2 back
  screen shows the boot stage (1 red … 8 white, `sat_hw.h`), written to the
  registers directly, so a hang leaves its stage's colour on screen. Mark
  6 is grey instead of blue when CR1's low nibble is non-zero (H6, review
  round 12).
- Test knob `EXTRA_CFLAGS_ALL=-DSAT_CD_DIRTY_TEST`: before the reset, filter
  0 feeds partition 1, as a menu might leave it.

## Emulator results (Mednafen 1.32.1, `-ss.dbg_cem full`, muted)

| Image | Result |
|---|---|
| fixed, plain (USA and Japanese BIOS) | shelf |
| fixed + `SAT_CD_DIRTY_TEST` | shelf: the reset clears the misrouted filter |
| fallback only (local patch skips `cd_block_init()`, not committed) + `SAT_CD_DIRTY_TEST` | shelf: the fallback alone clears it |
| `SAT_CD_DIRTY_TEST` with the `cd_block_init()` line removed (negative control, local patch, not committed) | **black screen**, still black after 40 s wall (about 120 emulated s): the console symptom |
| fixed + `SAT_BOOT_TRACE` | colours in order, then the shelf: orange (frame 693), green (695), blue (700), magenta (735), white (752), shelf (753); red, yellow and cyan last under a frame |

The rows above were first run before the standby change. Every image was
rebuilt and rerun after the standby change, and again after each change
to the fallback (review rounds 3, 5, 6, 8, 10 and 11), with the same results each time.
On the last build the trace shows orange (694), green (696), blue (701),
magenta (737), white (753) and the shelf (754). Emir (EXP-0015 frontend,
2,552 frames) also boots the last fixed image to the shelf. Changes after
the last build were to comments and records only.

## Gates on the fixed source (`exec_gate.py`, Mednafen, full cache)

| Gate | none | `extram4` |
|---|---|---|
| `switch` (`m02_switch.pad`) | PASS: SOR1/2/3 launched and returned, launcher 4 boots, 6 switches, CRC 0/6 failed, 0 retries | PASS (cart `0x5C`, read/write OK) |
| `bup-foreign` (`BUP_SEED=1` image, then `m23u_bup.pad`: native SoR2 into Stage 1, L+R+Start) | PASS: foreign saves unchanged, `SOR_COLL_01` beside them (23 blocks), the launcher loads what SoR2 wrote | PASS |

Review round 12's grey mark 6 changes only the trace image (the five
play images rebuilt byte-identical). Its trace still shows blue at frame
701 (Mednafen's repeat count is 0); a temporary build with the test
inverted showed grey at frame 701 and then the same colours to the shelf
(source restored, checked with `cmp`).

On two rebuilds, the `extram4` switch gate failed only its "flow reached
its end" check (verdict not yet set at tick 779 or 780) while other
emulators ran at once. Run alone it passed both times, with the verdict
set at tick 780. The recorded 60 s wall-clock window (M2.3-verify) ends
at about that tick, so a busy host can cut it short; not the image.

So re-reading MANIFEST.BIN on each return keeps the switch flow and its
counters, and the CD block reset after each switch keeps SoR2's pack
loads and stream working.

## Console kit

Re-staged in `build/hardware-m23-sor2/` from these builds (same folder
names, plus `SOR2-M23-TRACE`); checksums in
[the sign-off record](../../m2.3-hardware-signoff.md). Each image's
Satiator `.bin` boots to the shelf in Mednafen. Run sheet step 0: if
`SOR2-M23` stays black, boot `SOR2-M23-TRACE` and note the colour.

## Audit notes (not changed here)

- Every CD wait is unbounded (libyaul's sector loops and `_hirq_flag_wait`,
  and `sat_audio_pak_read`): a CD block problem is a silent hang, never
  the shelf's "DISC PROBLEM". A bounded read with retries would turn it
  into a message.
- The VBlank-out INTBACK issue spins on SMPC SF without a limit
  (`sat_hw.c` timed path and Yaul's own); uncertain whether SF can stay set
  long enough to matter.
- `sat_video.c`'s VBlank-in handler reads the FRT as two bytes, which can
  tear a main-code FRT read in progress (rare false timeouts in
  `ack_wait` and the sound handshake).
- Clean: cache coherency of CD data and the switch, DMA stops, SMPC command
  waits, alignment, Low WRAM regions written before read, no region path.
- The CD reset runs before `scu_ihr_guard`. libyaul's CD block code does
  not use MACH/MACL (`objdump` of `cd-block_*.o`: the only `mac.l`
  decodes are literal-pool constants such as CR4 `0x040F`), so a BIOS
  interrupt there cannot corrupt it.
