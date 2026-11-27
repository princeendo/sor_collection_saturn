# libsatiator (vendored)

The Saturn-side client of the Satiator's file API, used by `saturn/card/` to
write the benchmark's results to the SD card ([EXP-0040](../../../research/experiments/EXP-0040/README.md)).

- **Source:** <https://github.com/satiator/libsatiator>, files `satiator.c` and
  `satiator.h`, fetched from
  `https://raw.githubusercontent.com/satiator/libsatiator/36199689204cf5cf3c53344888be606d05828789/<file>`.
- **Revision:** `36199689204cf5cf3c53344888be606d05828789` (2021-04-04, `master`
  head when read).
- **License:** public domain. Each file's header says "This file is in the
  public domain" (Copyright 2020 James Wah). The repository has no license file.
  Colin approved including the code.

## Original files

| File | SHA-256 (as fetched, unchanged) | Lines |
| --- | --- | --- |
| `satiator.c` | `7676e0b651592e6162cf380e58dc3240526523eff79bc7d6566c60d517d35138` | 428 |
| `satiator.h` | `23bfb70e8fe3de0a844845b33599894a437aca2723e4382b9d1355e29d4a951e` | 138 |

The first commit that added them holds these bytes. `satiator.h` is still
unchanged. `satiator.c` as committed now has SHA-256
`4c504fa2a38327ed64b7e024f62366087c5f382d05e53ad6f22e98604524d0bf`; the diff
between the two commits is the local change below.

## Local change: a bound on every wait

**Reason.** The original `exec_cmd` and `buffer_xfer` poll CD block status flags
(`CMOK`, the command's flag, `DRDY`) in loops with no time limit, with
interrupts masked at level 15. On a console without a Satiator, or in an
emulator whose CD block never sets the flag, `s_mode(s_api)` would never return.
Task 12 requires an error instead.

**What changed** (all in `satiator.c`; `satiator.h` and every call's signature
are as before):

1. Two bounds, both overridable with `-D`: `SAT_WAIT_POLLS` (default
   `0x40000000`) for every wait, and `SAT_WAIT_POLLS_PRESENCE` (default
   `0x02D00000`) for the commands of `s_mode`. `SAT_ERR_TIMEOUT` (100) and a
   static flag `sat_timed_out` are defined with them, and a static
   `sat_wait_polls` holds the bound in force (initially `SAT_WAIT_POLLS`).
   `exec_cmd` and `buffer_xfer` read it, so no call signature changes.
   `s_mode` sets it to the presence bound around its commands (the switch to CD
   mode, and the switch to API mode with the presence check and the stop-drive
   command) and back to the long bound after them, on every path out.
2. `exec_cmd`: each of its two wait loops counts polls and, on expiry, sets the
   flag and leaves the loop. The interrupt mask is then restored as before. If
   the flag is already set, `exec_cmd` returns at once without touching the
   hardware, so one expiry never costs a second wait.
3. `buffer_xfer`: the wait for `DRDY` is bounded the same way and returns -1
   (its existing error value) on expiry. It also returns -1 at once, before that
   wait, if the command it just sent timed out (so a timeout costs one wait, and
   no data is pushed with no transfer set up).
4. `get_check_stat`: after `get_stat()`, if the flag is set it clears it and
   returns `-SAT_ERR_TIMEOUT` (-100) from the calling function. Every call made
   with `simplecall` (`s_open`, `s_write`, `s_close`, `s_seek`, `s_sync`,
   `s_get_fw_version`, ...) therefore returns -100 after any expired wait,
   including one inside its `buffer_write`, whose own return value the original
   ignores. -100 cannot be a FatFs-style code (they run 1 to 19).
5. `s_mode` (bounds as in 1): in the switch to API mode, after each command, a
   set flag is cleared and the call returns -1 ("Satiator not detected"), the
   value it already used for a missing card. The first call's switch back to CD
   mode (`s_mode(s_cdrom)`) clears the flag after it returns, so that its
   outcome never decides the result; the switch to API mode does.

**What the flag does, case by case.** `sat_timed_out` is set by any expired wait
and cleared only where listed:

- Calls made with `simplecall` (item 4) clear it and return -100.
- `s_mode` clears it in the switch to API mode and after the first call's
  switch to CD mode (item 5).
- Not cleared, and the call does not report it: a bounded `buffer_read` that
  expires after its command succeeded (`s_read`, `s_stat`, `s_getcwd`,
  `s_get_fw_version`, `s_get_bootloader_version`, `s_get_serial_number`,
  `s_get_sd_latency`). The call returns as the original does (a length or 0)
  with its output buffer unread, and the flag stays set.
- Not cleared: `s_mode(s_cdrom)` called by the program after the first call.
  Its command may expire; the call returns 0 and the flag stays set.
- While the flag is set, `exec_cmd` and `buffer_xfer` do nothing, so the next
  library call returns -100 (or -1 from `s_mode(s_api)`) without touching the
  hardware, and clears the flag. The wrapper in `saturn/card/` therefore
  zeroes its output buffer before a read and treats a negative or implausible
  length as "unknown"; it makes no library call after the version read.

Nothing else is edited: no reformatting, no renamed symbols, no other
behaviour. On success the sequence of register accesses is the original's.

**Arithmetic for the bound.** A poll is one A-bus read of a CD block register
plus a test and a branch. Take at least 6 SH-2 cycles per poll, which is below
any real value (the bus read alone is slower than a cached access). On a
28.64 MHz SH-2 (NTSC; PAL's 28.44 MHz is slower, so every time below only
gets longer) that is at most 4.77 million polls per second.

- `SAT_WAIT_POLLS` = `0x40000000` = 1,073,741,824 polls, for every wait outside `s_mode`: at least 225 s at the fastest possible
  poll rate (6 cycles per poll). At a more realistic 16 cycles per poll, about
  600 s.
- The slowest case on record is a first transfer of about 90 s
  ([Save Game Copier README L107](https://github.com/slinga-homebrew/Save-Game-Copier/blob/59e80b5617982b40ba48e422a448596439475708/README.md#L106-L107)).
  90 s is at most 430 million polls, so the bound is at least 2.5 times that,
  even at the fastest poll rate.
- `SAT_WAIT_POLLS_PRESENCE` = `0x02D00000` = 47,185,920 polls: about 9.9 s at
  the fastest possible poll rate (6 cycles per poll), and about 26 s at 16
  cycles per poll. It
  applies to each wait in `s_mode`. The first call sends the switch back to CD
  mode (result ignored) and then the switch to API mode. Once a wait expires,
  the flag makes the rest of that command skip its waits, so each of the two
  switches costs one bound in the expected case (a later command in the API
  switch could in principle cost another). On a console or emulator without a
  Satiator, "no card" is therefore reported after at most about 20 s at the
  fastest poll rate (about 53 s at 16 cycles per poll). An emulator whose CD
  block never answers takes the same number of emulated polls.
- **Assumption, unverified until a console run.** A present Satiator answers
  the mode-switch commands promptly (well inside 10 s). The slow first transfer
  of about 90 s that EXP-0040 cites is a later file operation (SD card access),
  which keeps the long bound. No evidence was found on how long the firmware
  takes to enter API mode. If a console run with a Satiator present reports "no
  card" (`s_mode` returning -1), look here first and raise
  `SAT_WAIT_POLLS_PRESENCE`.
- Each wait has its own count, so a card that answers some commands and then
  stops can take the bound once per command. That is still finite.

**Not verified on a Satiator.** The change was first read and compiled for
syntax only (`clang -fsyntax-only` on the host).

**Task 12b: built for the SH-2 with no further change.** The images build it
with Yaul 1.0.0's GCC 11.2.0 through `saturn/card/satiator_os.c`, which
`#include`s this `satiator.c` unchanged under `#pragma GCC optimize ("Os")`
(the benchmark's High WRAM is tight). At `-O2` it compiled with one warning,
`-Warray-bounds` at line 144 (`buffer_xfer` reading the 2-byte literal `"."`
of `s_getcwd` as a 32-bit word); `s_getcwd` is not called. In Mednafen 1.32.1,
with no Satiator, `s_mode(s_api)` returns -1 after about 42 emulated seconds
(default cache mode; about 44 s in full cache mode), so each expired presence
wait costs about 21 s there, about 2.2 million polls per second
([EXP-0035 card.md](../../../research/experiments/EXP-0035/card.md)).
Nothing has run on a Satiator.
