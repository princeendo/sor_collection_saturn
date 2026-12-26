# EXP-0102 — Why the collection could not read MANIFEST.BIN on the console

- **Date** 2026-12-26
- **Task** M3.3-hardware (Colin: "SOR1-M33 doesn't work on the Saturn", with a photo)
- **Evidence** Hardware for the symptom; Host test and Emulator for the change. The change has not run on the console

## Symptom (tier: Hardware)

`SOR1-M33` (`sor-collection.bin` `ee428f93…e9bd`), 4 MiB cartridge. The program starts and shows its emergency screen:
`DISC PROBLEM: MANIFEST.BIN unreadable`, `boots 1`, `SNDON tries 1`, `cart 5C RAM 4 MiB`, `BUP 0 blk 500/512`.

So on the console these work: the boot, video, text, the sound CPU's start, the cartridge, Backup RAM, and the reads of the disc's
directories (the root and five folders; without them the message is another one). That is further than the kit of 2026-12-11, which
stayed black, so EXP-0101's CD block reset is consistent with having helped (H1); no run compares the two.
The first read of a file fails. It fails with an error, not a wait: libyaul's wait for a sector has no end.

## What was ruled out

The staged image is well formed: 95,517 sectors, `MANIFEST.BIN` at LBA 91,803, 4,184 bytes, as its directory says. It boots in Mednafen.

## Differences between the reads that worked and the one that failed

| | Directories (work) | MANIFEST.BIN (fails) |
|---|---|---|
| Before the read | filter 0 set to pass everything | filter 0's range, then its mode (D-128) |
| Reader | `cd_block_sector_read`: one sector, sets the sector length first | `cd_block_sectors_read`: three sectors |
| Place | LBA 16 to about 25 | LBA 91,803 |

## Leading cause (from libyaul's disassembly; not proven on the console)

A filter or buffer command goes on working after its answer; the ESEL flag says when it took effect. libyaul's `cd_block_cmd_filter_range_set`,
`cd_block_cmd_filter_mode_set` and `cd_block_cmd_selector_reset` wait for ESEL but do not clear it first, so they return at once on the flag
an earlier command left set. The next command then meets a block still at work. The block answers WAIT (status bit `0x80`), libyaul returns -1,
and `cd_block_sectors_read` gives up. `MANIFEST.BIN`'s read is the first place with three such commands in a row.
**Against it:** the directory reads also send two such commands without waiting between them (the sector length, then the emptying of the buffer), and they work;
the cause holds only if the block takes longer over a range or a mode. Neither Mednafen nor Ymir's default
CD block works on after an answer, so no emulator run could show it.

Other steps of the same read could fail too, and the change covers them: `cd_block_cmd_sector_number_get`'s -1 is taken for "sectors are ready",
and any refused command ends the read. A block that does not accept the range at all is covered as well (below). A cause outside the commands (the disc drive or its replacement refusing that place) is not excluded.

## Change

`src/common/sat_cd.c` sends the CD block's commands itself, and every program's reads go through it (files, directories, the music):

- the flag is cleared before a command and waited for after it; a command answered WAIT or refused is sent again, for half a second;
- a read that fails, or gets no sector for 8 seconds, resets the block's filters and goes on from the first missing sector, at most 4 times;
  the last two tries, and that program's later plays, go without the filter's range, which no read that worked on the console has used;
  No read of a file waits for ever any more, but one: a pack read while the music plays (*SoR2*) has no limit if no sector comes;
- the emergency screen shows the step that failed (`cd step`, numbers in `sat_cd.h`), the block's last answer (`cr1`), its flags (`hirq`), the place on the
  disc (`fad`), and the numbers of faults and of commands sent again (`waits`). *SoR1*'s own error screen shows the same.

## Test

`tests/c/test_sat_cd.c`: a model of a block that works on after its answer, answers WAIT meanwhile and leaves ESEL set. The read passes with no command
sent twice. With the clearing of the flag taken out, as in libyaul, the test fails. It also plants a refused sector, a play that brings nothing, a block without ranges, and a dead block.
The model is this record's reading of the block, not a measurement of one.

## Emulator results

