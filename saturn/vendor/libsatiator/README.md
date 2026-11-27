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
`dca44bd0a0da943c7b3e9d77650bcb063a19869f8ecae7d67170e792c0c6751e`; the diff
between the two commits is the local change below.

## Local change: a bound on every wait

**Reason.** The original `exec_cmd` and `buffer_xfer` poll CD block status flags
(`CMOK`, the command's flag, `DRDY`) in loops with no time limit, with
interrupts masked at level 15. On a console without a Satiator, or in an
emulator whose CD block never sets the flag, `s_mode(s_api)` would never return.
Task 12 requires an error instead.

**What changed** (all in `satiator.c`; `satiator.h` and every call's signature
are as before):

1. `SAT_WAIT_POLLS` (default `0x40000000`, overridable with `-DSAT_WAIT_POLLS=n`)
   and `SAT_ERR_TIMEOUT` (100) are defined at the top, with a static flag
   `sat_timed_out`.
2. `exec_cmd`: each of its two wait loops counts polls and, on expiry, sets the
   flag and leaves the loop. The interrupt mask is then restored as before. If
   the flag is already set, `exec_cmd` returns at once without touching the
   hardware, so one expiry never costs a second wait.
3. `buffer_xfer`: the wait for `DRDY` is bounded the same way and returns -1
   (its existing error value) on expiry.
4. `get_check_stat`: after `get_stat()`, if the flag is set it clears it and
   returns `-SAT_ERR_TIMEOUT` (-100) from the calling function. Every call made
   with `simplecall` (`s_open`, `s_write`, `s_close`, `s_seek`, `s_sync`,
   `s_get_fw_version`, ...) therefore returns -100 after any expired wait,
   including one inside its `buffer_write`, whose own return value the original
   ignores. -100 cannot be a FatFs-style code (they run 1 to 19).
5. `s_mode`: after each command, a set flag is cleared and the call returns -1
   ("Satiator not detected"), the value it already used for a missing card.
   The first call's switch back to CD mode (`s_mode(s_cdrom)`) clears the flag
   after it returns, so that its outcome never decides the result; the switch to
   API mode does.

Nothing else is edited: no reformatting, no renamed symbols, no other
behaviour. On success the sequence of register accesses is the original's.

**Arithmetic for the bound.** A poll is one A-bus read of a CD block register
plus a test and a branch. Take at least 6 SH-2 cycles per poll, which is below
any real value (the bus read alone is slower than a cached access). On a
28.4 MHz SH-2 (PAL; NTSC is 28.64 MHz) that is at most 4.7 million polls per
second.

- `0x40000000` = 1,073,741,824 polls: at least 227 s at the fastest possible
  poll rate. At a more realistic 16 cycles per poll, about 600 s.
- The slowest case on record is a first transfer of about 90 s
  ([Save Game Copier README L107](https://github.com/slinga-homebrew/Save-Game-Copier/blob/59e80b5617982b40ba48e422a448596439475708/README.md#L106-L107)).
  90 s is at most 426 million polls, so the bound is at least 2.5 times that,
  even at the fastest poll rate.
- One value serves every wait. The mode-switch waits could use a smaller bound,
  but no evidence says how long the firmware takes to enter API mode, and a
  wrong guess would report "no card" for a present one. The cost of the large
  value is time only, and only where the original would have hung for ever:
  a console with no Satiator reports "no card" after at least 227 s, and an
  emulator after the same number of emulated polls.
- Each wait has its own count, so a card that answers some commands and then
  stops can take the bound once per command. That is still finite.

**Not verified.** The change has been read and compiled for syntax only
(`clang -fsyntax-only` on the host). It has not been built for the SH-2 or run.
