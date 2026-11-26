# EXP-0040 — Writing a file to the Satiator's card

Host track H5, 2026-11-26. A source-reading study. No code, no build, no run.

## Question

Today the console returns results only as a photo of the final screen. Can
the route benchmark, booted from a disc image on the Satiator, write a small
text file to the Satiator's SD card at its end?

## Method

I read published sources on GitHub through the web (GitHub's contents API and
pages). I cloned nothing, downloaded no archive or binary and built nothing.
The Satiator firmware is closed source
([satiator-menu `README.md` L10–L14][menu-readme]), so its behaviour is known
only from the code that talks to it.

Every finding below comes from reading source. Its evidence label is at most
**Supported**, at the **Host** tier (reading on the development machine). No
run on a Satiator stands behind any of it.

## Sources read

| Repository | Revision | What it is | License |
| --- | --- | --- | --- |
| [satiator/libsatiator][lib] | `36199689204cf5cf3c53344888be606d05828789` (2021-04-04, branch `master` head) | The Saturn-side client of the Satiator API: `satiator.c`, `satiator.h`. | Public domain, stated in each file's header ([`satiator.c` L1–L4][lib-c-lic], [`satiator.h` L1–L4][lib-h-lic]). The repository has no license file; GitHub reports none. |
| [satiator/satiator-menu][menu] | `75bf6e58cb801baeba9cf0159f6c7c73a8e0edb0` (2025-03-03, "CHANGELOG: v71") | The Satiator menu. It pins libsatiator at `08efdf1826127ed0b9b08a6285b4e54ccde1168e`. | MPL-2.0 (`COPYING`). Read only. |
| [slinga-homebrew/Save-Game-Copier][sgc] | `59e80b5617982b40ba48e422a448596439475708` (branch `master` head) | A homebrew program booted from a disc image that reads and writes saves on the Satiator's card. | GPL-3.0. Read only. |
| [satiator/satiator-yabause][yab] | `3b75bfed39b79c340140211e633735eccda9a179` (branch `master` head) | A Yabause fork that emulates the Satiator's command side. | `satisfier.c`: GPL-2.0-or-later. `satisfier/cdb_command_impl.c`: may not be incorporated in other software without the author's written permission ([L1–L7][yab-impl-lic]). Read only. |

The menu's pinned libsatiator differs from `36199689` in one commit only. It
adds 8 lines to `s_reset_to_satiator`, which this study does not use
(GitHub compare `08efdf18...36199689`).

I could not reach `satiator.net`: the page fetch returned HTTP 403. A web
search found no published developer documentation for the API. The
firmware's release notes were not read.

## Findings

### 1. Switching the card to file operations

- **Supported.** A program switches the card with
  `s_mode(s_api)` ([`satiator.c` L313–L345][lib-mode]). The modes are
  `s_cdrom = 0` and `s_api` ([`satiator.h` L101–L105][lib-h-mode]).
  - It sends the CD block command `E000 0000 00C1 05E7` and waits for the
    `EFLS` interrupt flag (L331–L333).
  - It then checks for the Satiator: it sends command `0100` and expects the
    value 2 in the low byte of `CR3`. A real MPEG card reports 1
    ([L303–L310][lib-present]). Without it, `s_mode` returns −1 (L335–L337).
  - Last, it sends `0400 0001 0000 040F`, commented "stop CD drive"
    (L339–L341).
  - On the first call it first sends the switch back to CD mode
    (`9300 0001 0000 0000`), because the current mode is unknown
    (L320–L323, L328–L330).
- **Supported.** The Yabause fork's model calls the two first commands
  "knock" sequences. `E000 0000 00C1 05E7` makes the API active and sets
  `CMOK` and `EFLS`; `9300 0001 0000 0000` makes it inactive
  ([`satisfier.c` L65–L88][yab-knock]). This is an emulator's model, not the
  firmware.
- **Supported: a program booted from a disc image can do this.** Save Game
  Copier is distributed as a disc image
  ([`README.md` L2][sgc-readme-top]). Its Satiator backend calls
  `s_mode(s_api)` and then `s_chdir("/SATSAVES")`
  ([`backends/satiator.c` L290–L303][sgc-enter]). It writes files with
  `s_open`, `s_write`, `s_sync` and `s_close`
  ([L186–L254][sgc-write]). Its README tells Satiator users to install the
  latest firmware and create the `SATSAVES` folder
  ([`README.md` L54–L58][sgc-readme-sat]).
  - Its credits thank one person for testing on a Satiator
    ([L134][sgc-readme-credits]). Its issues section says the developer also
    tested with the Satiator Yabause fork ([L106][sgc-readme-issues]). No
    test record is published with it.
- The Satiator menu itself runs in API mode: its start code calls
  `s_mode(s_api)` ([`init.c` L76–L77][menu-init]). It writes a file with
  the same calls: `update_region_txt` writes one byte to `/region.txt`
  ([`main.c` L203–L207][menu-region]). The menu is loaded from the card's
  ROM, not from a disc image ([`init.c` L56–L61][menu-init-start]).

### 2. Creating, writing and closing a file

The API is declared in [`satiator.h` L107–L129][lib-h-api]. The calls the
benchmark needs:

| Call | Source | Behaviour |
| --- | --- | --- |
| `int s_open(const char *filename, int flags)` | [`satiator.c` L167–L171][lib-open] | Sends the name, then command `A0`. Returns a handle, or a negative `FR_` code. |
| `int s_write(int fd, const void *buf, int len)` | [L196–L202][lib-write] | Rejects `len > S_MAXBUF` or `len < 0` with `-FR_INVALID_PARAMETER`. Returns the bytes written. |
| `int s_sync(int fd)` | [L205–L207][lib-sync] | Calls `s_seek(fd, 0, C_SEEK_CUR)`. |
| `int s_close(int fd)` | [L174–L177][lib-close] | Returns 0 or a negative `FR_` code. |

- **Flags.** `FA_WRITE 0x02`, `FA_CREATE_NEW 0x04`, `FA_CREATE_ALWAYS 0x08`,
  `FA_OPEN_ALWAYS 0x10` ([`satiator.h` L47–L56][lib-h-fa]). The menu and
  Save Game Copier both create files with `FA_WRITE|FA_CREATE_ALWAYS`.
- **Errors.** Negative values of the FatFs-style `FRESULT` codes, such as
  `FR_EXIST = 8` and `FR_DENIED = 7`
  ([`satiator.h` L69–L90][lib-h-fr]). A failed status byte becomes the
  negative return through `get_check_stat`
  ([`satiator.c` L144–L160][lib-simplecall]).
- **Block size.** `S_MAXBUF` is 2048 bytes ([`satiator.h` L134][lib-h-max]).
  Larger writes are split by the caller. The menu writes in 2048-byte pieces
  ([`main.c` L336–L348][menu-chunks]); so does its newlib `_write`
  ([`syscall.c` L163–L196][menu-syscall]). A 64 KiB report is 32 calls.
- **Transfer.** Each call passes data through the CD block's data transfer
  register at `0x25818000`, one 32-bit word at a time, with two zero words
  after a write ([`satiator.c` L105–L128][lib-xfer]).
- **Path length.** Unknown for the firmware. The Yabause model rejects names
  over 256 bytes ([`cdb_command_impl.c` L92–L97][yab-name]). Save Game
  Copier's README says the Satiator takes 11.3 names ("14.3" in its
  shorthand) ([`README.md` L27, L58][sgc-readme-names]).
- **Open files.** Unknown for the firmware. The Yabause model allows 16
  ([`cdb_command_impl.c` L10–L32][yab-handles]).
- **File size limit.** Unknown. Nothing read sets one below 64 KiB.
- **Flushing.** In the Yabause model, a seek calls `f_sync`
  ([L154–L174][yab-seek]), which is what `s_sync` relies on. Whether the
  firmware does the same is Unknown.
- **Card filesystem.** The header calls its flags and codes "fatfs bits"
  ([`satiator.h` L47][lib-h-fa]). The Yabause model uses FatFs. Which FAT
  variants (FAT32, exFAT) the firmware mounts is Unknown.

### 3. Drive emulation after the switch

- **Supported: disc access stops.** `s_mode(s_api)` sends "stop CD drive"
  ([`satiator.c` L339–L341][lib-mode]).
- **Supported: switching back is not simple.** The menu reloads a disc
  descriptor with `s_emulate`, waits for the drive to report the disc gone and
  back, and only then calls `s_mode(s_cdrom)`
  ([`main.c` L175–L182][menu-boot]). Save Game Copier's exit function is
  empty. Its comment says switching back "does not appear to work and ends up
  with the ISO no longer being accessible"
  ([`backends/satiator.c` L305–L315][sgc-exit]). Its README reports that
  after the Satiator is used, the disc's own save list can no longer be read
  ([`README.md` L106][sgc-readme-issues]).
- **Supported: the program keeps running from memory.** Save Game Copier
  keeps running its menus after the switch. The menu runs entirely in API
  mode.
- **For this port this does not matter.** The port reads the disc once, at
  boot: `load_rom()` reads `ROM.BIN` into Low WRAM
  (`saturn/port/main.c` L691–L714, called at L759). The benchmark reads
  nothing from the disc after that. The card would be switched only after
  the report is on screen, and never switched back.

### 4. License of the code we would include

- Only libsatiator's `satiator.c` and `satiator.h` would be needed. Both say
  "This file is in the public domain" (2020, James Wah). There is no
  license file and no fallback license.
- Save Game Copier's copy is an older version under MPL-2.0
  ([its `backends/satiator/satiator.c` L1–L5][sgc-lib]). We would not use it.
- The Yabause fork's command code may not be incorporated anywhere. It was
  read as a model only.

## Fit with the route benchmark

The benchmark ends in `bench_run` (`saturn/port/main.c` L479–L688). It draws
the report with `dbgio_printf` into the `DBGIO_DEV_VDP2_ASYNC` device
(L617), calls `dbgio_flush()` (L683) and loops on `vdp2_sync()` and
`vdp2_sync_wait()` (L684–L687).

Proposed order, behind a build flag such as `BENCH_CARD=1`:

1. Draw and flush the report exactly as today.
2. Run one `vdp2_sync()` / `vdp2_sync_wait()` pass, so the screen holds the
   report before anything touches the CD block.
3. Format the same numbers as text into a static buffer of at most 64 KiB.
   The buffer could also carry what the screen has no room for, such as the
   per-frame timing that `BENCH_DUMP` now puts in backup RAM.
4. Call `s_mode(s_api)`. On −1, print `CARD NONE` on the last line and stop.
5. Open a new name with `FA_WRITE|FA_CREATE_NEW`, for example `SORB0001.TXT`,
   stepping the number while the result is `-FR_EXIST`. Earlier results are
   never overwritten.
6. Write in pieces of 2048 bytes. Stop at the first return that is not the
   piece length. Then `s_sync` and `s_close`.
7. Print one status line: `CARD SORB0001.TXT 12345 OK`, or the failing call
   and its code. Return to the existing loop.

The file should start with the image's build identity (commit and flags), so
a file can be matched to its image.

## Risks

- **A hang with no Satiator.** `exec_cmd` waits for `CMOK`, and for the
  flag it was given, with no time limit, and with interrupts masked at level
  15 ([`satiator.c` L74–L93][lib-exec]). The presence check runs only after
  the `E000` command has completed (L331–L337). How Mednafen's CD block, an
  MPEG card or a plain drive answer `E000 0000 00C1 05E7` is Unknown. A
  console without a Satiator, or an emulator, might wait forever.
  - Mitigation: keep the write out of the images run in Mednafen
    (`BENCH_CARD=0` by default), or use our own copy of the calls with a time
    limit on each wait. With steps 1–2 done first, a hang leaves the report
    on screen, since the loop after it only syncs VDP2. That last point is a
    **Hypothesis** until a run shows it.
- **Firmware versions.** The firmware is closed. Save Game Copier tells
  users to update because of "firmware fixes" ([`README.md` L56][sgc-readme-sat]).
  Which firmware version first supports writes from a disc-booted program is
  Unknown. Record the firmware version with each run; the API can read it
  with `s_get_fw_version` ([`satiator.c` L355–L363][lib-fwver]), so the file
  should carry it.
- **Slow first access.** Save Game Copier's README reports that some users
  saw the first transfer take about 90 seconds ([`README.md` L107][sgc-readme-issues]).
  The image should say on screen that it is writing.
- **The card's filesystem.** FAT variants are Unknown. A full card, or a
  read-only one, returns an `FR_` code; the status line shows it.
- **A failed or partial write.** The report is already on screen before the
  first card command, so a failure cannot hide it. A partial file is
  possible if power is cut before `s_close`. The file's last line should be
  an end marker with a checksum, so a short file is detected on the host.
- **Interrupts.** Each command runs with interrupts masked
  ([L74–L93][lib-exec]). At the end of the benchmark the only interrupt work
  is VBlank counting, which no longer matters. The sound is already stopped
  (`saturn_sound_stop()`, `main.c` L669).
- **Yaul.** No Satiator support was found in the `yaul-org` repositories by
  GitHub code search (default branches only). Whether libsatiator compiles
  unchanged with Yaul 1.0.0's GCC 11.2.0 is Unknown. It uses only
  `<stdint.h>`, `<string.h>` and `stc`/`ldc sr` inline assembly.

## Proposed test image (not built)

Including libsatiator needs Colin's approval. This is a proposal only.

- **Image:** `saturn/card_probe/`, a separate small program, like the
  diagnostics. It does not include the port or the cartridge, so its image
  could be shared freely.
  - `main.c`: draws a screen, waits one VBlank, then follows steps 4–7 above.
    It writes 40 KiB: a header line with the build ID and firmware version,
    then 20 pieces of 2048 bytes, piece *n* filled with a fixed pattern
    derived from *n*, then an end line with a CRC-32 of everything before
    it. It shows each step on screen as it goes.
  - `Makefile` and a `build.sh` mode, following `saturn/diagnostic/`.
- **Outside code:** libsatiator `satiator.c` and `satiator.h` at
  `36199689204cf5cf3c53344888be606d05828789`, public domain. Recorded in
  `docs/references.md` with any local change (for example, time limits on
  the waits).
- **Host check:** a small script, `tools/saturn/card_probe_check.py`, that
  regenerates the expected bytes and compares a file copied off the card.
- **Pass criterion:** after one run on the console, the card holds
  `SORB0001.TXT` (or the next free number). Its size is 40 KiB plus the
  header and end lines. The host check reports every byte equal and the CRC
  matching. The screen shows `OK`.
- **Also record:** console model and region, Satiator firmware version (from
  the file and the menu), card size and filesystem, time from start to `OK`,
  and whether the screen stayed readable.
- **Second check, same image:** run it from a disc image in Mednafen with the
  quiet profile, to see whether `E000` hangs there. That decides whether the
  benchmark needs `BENCH_CARD=0` for emulator runs or a time limit in the
  calls.

## Result

**Supported** (Host tier, source reading): a program booted from a disc image
on the Satiator can switch the card to its file API with `s_mode(s_api)` and
create, write and close a file in 2048-byte pieces. After the switch the disc
image is no longer readable, which does not affect the benchmark at its end.
The client code is public domain.

Not confirmed on hardware. Firmware version support, path and size limits
on the firmware, the card filesystems mounted and the behaviour without a
Satiator stay **Unknown**.

[menu-readme]: https://github.com/satiator/satiator-menu/blob/75bf6e58cb801baeba9cf0159f6c7c73a8e0edb0/README.md#L10-L14
[lib]: https://github.com/satiator/libsatiator/tree/36199689204cf5cf3c53344888be606d05828789
[lib-c-lic]: https://github.com/satiator/libsatiator/blob/36199689204cf5cf3c53344888be606d05828789/satiator.c#L1-L4
[lib-h-lic]: https://github.com/satiator/libsatiator/blob/36199689204cf5cf3c53344888be606d05828789/satiator.h#L1-L4
[menu]: https://github.com/satiator/satiator-menu/tree/75bf6e58cb801baeba9cf0159f6c7c73a8e0edb0
[sgc]: https://github.com/slinga-homebrew/Save-Game-Copier/tree/59e80b5617982b40ba48e422a448596439475708
[yab]: https://github.com/satiator/satiator-yabause/tree/3b75bfed39b79c340140211e633735eccda9a179
[yab-impl-lic]: https://github.com/satiator/satiator-yabause/blob/3b75bfed39b79c340140211e633735eccda9a179/yabause/src/satisfier/cdb_command_impl.c#L1-L7
[lib-mode]: https://github.com/satiator/libsatiator/blob/36199689204cf5cf3c53344888be606d05828789/satiator.c#L313-L345
[lib-h-mode]: https://github.com/satiator/libsatiator/blob/36199689204cf5cf3c53344888be606d05828789/satiator.h#L101-L105
[lib-present]: https://github.com/satiator/libsatiator/blob/36199689204cf5cf3c53344888be606d05828789/satiator.c#L303-L310
[yab-knock]: https://github.com/satiator/satiator-yabause/blob/3b75bfed39b79c340140211e633735eccda9a179/yabause/src/satisfier.c#L65-L88
[sgc-readme-top]: https://github.com/slinga-homebrew/Save-Game-Copier/blob/59e80b5617982b40ba48e422a448596439475708/README.md#L2
[sgc-enter]: https://github.com/slinga-homebrew/Save-Game-Copier/blob/59e80b5617982b40ba48e422a448596439475708/backends/satiator.c#L290-L303
[sgc-write]: https://github.com/slinga-homebrew/Save-Game-Copier/blob/59e80b5617982b40ba48e422a448596439475708/backends/satiator.c#L186-L254
[sgc-readme-sat]: https://github.com/slinga-homebrew/Save-Game-Copier/blob/59e80b5617982b40ba48e422a448596439475708/README.md#L54-L58
[sgc-readme-credits]: https://github.com/slinga-homebrew/Save-Game-Copier/blob/59e80b5617982b40ba48e422a448596439475708/README.md#L134
[sgc-readme-issues]: https://github.com/slinga-homebrew/Save-Game-Copier/blob/59e80b5617982b40ba48e422a448596439475708/README.md#L106-L107
[sgc-readme-names]: https://github.com/slinga-homebrew/Save-Game-Copier/blob/59e80b5617982b40ba48e422a448596439475708/README.md#L27
[menu-init]: https://github.com/satiator/satiator-menu/blob/75bf6e58cb801baeba9cf0159f6c7c73a8e0edb0/init.c#L76-L77
[menu-init-start]: https://github.com/satiator/satiator-menu/blob/75bf6e58cb801baeba9cf0159f6c7c73a8e0edb0/init.c#L56-L61
[menu-region]: https://github.com/satiator/satiator-menu/blob/75bf6e58cb801baeba9cf0159f6c7c73a8e0edb0/main.c#L203-L207
[lib-h-api]: https://github.com/satiator/libsatiator/blob/36199689204cf5cf3c53344888be606d05828789/satiator.h#L107-L129
[lib-open]: https://github.com/satiator/libsatiator/blob/36199689204cf5cf3c53344888be606d05828789/satiator.c#L167-L171
[lib-write]: https://github.com/satiator/libsatiator/blob/36199689204cf5cf3c53344888be606d05828789/satiator.c#L196-L202
[lib-sync]: https://github.com/satiator/libsatiator/blob/36199689204cf5cf3c53344888be606d05828789/satiator.c#L205-L207
[lib-close]: https://github.com/satiator/libsatiator/blob/36199689204cf5cf3c53344888be606d05828789/satiator.c#L174-L177
[lib-h-fa]: https://github.com/satiator/libsatiator/blob/36199689204cf5cf3c53344888be606d05828789/satiator.h#L47-L56
[lib-h-fr]: https://github.com/satiator/libsatiator/blob/36199689204cf5cf3c53344888be606d05828789/satiator.h#L69-L90
[lib-simplecall]: https://github.com/satiator/libsatiator/blob/36199689204cf5cf3c53344888be606d05828789/satiator.c#L144-L160
[lib-h-max]: https://github.com/satiator/libsatiator/blob/36199689204cf5cf3c53344888be606d05828789/satiator.h#L134
[menu-chunks]: https://github.com/satiator/satiator-menu/blob/75bf6e58cb801baeba9cf0159f6c7c73a8e0edb0/main.c#L336-L348
[menu-syscall]: https://github.com/satiator/satiator-menu/blob/75bf6e58cb801baeba9cf0159f6c7c73a8e0edb0/syscall.c#L163-L196
[lib-xfer]: https://github.com/satiator/libsatiator/blob/36199689204cf5cf3c53344888be606d05828789/satiator.c#L105-L128
[yab-name]: https://github.com/satiator/satiator-yabause/blob/3b75bfed39b79c340140211e633735eccda9a179/yabause/src/satisfier/cdb_command_impl.c#L92-L97
[yab-handles]: https://github.com/satiator/satiator-yabause/blob/3b75bfed39b79c340140211e633735eccda9a179/yabause/src/satisfier/cdb_command_impl.c#L10-L32
[yab-seek]: https://github.com/satiator/satiator-yabause/blob/3b75bfed39b79c340140211e633735eccda9a179/yabause/src/satisfier/cdb_command_impl.c#L154-L174
[menu-boot]: https://github.com/satiator/satiator-menu/blob/75bf6e58cb801baeba9cf0159f6c7c73a8e0edb0/main.c#L175-L182
[sgc-exit]: https://github.com/slinga-homebrew/Save-Game-Copier/blob/59e80b5617982b40ba48e422a448596439475708/backends/satiator.c#L305-L315
[sgc-lib]: https://github.com/slinga-homebrew/Save-Game-Copier/blob/59e80b5617982b40ba48e422a448596439475708/backends/satiator/satiator.c#L1-L5
[lib-exec]: https://github.com/satiator/libsatiator/blob/36199689204cf5cf3c53344888be606d05828789/satiator.c#L74-L93
[lib-fwver]: https://github.com/satiator/libsatiator/blob/36199689204cf5cf3c53344888be606d05828789/satiator.c#L355-L363
