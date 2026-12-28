# EXP-0102 — Why the collection could not read MANIFEST.BIN on the console

- **Date** 2026-12-26
- **Task** M3.3-hardware (Colin: "SOR1-M33 doesn't work on the Saturn", with a photo)
- **Evidence** Hardware for the symptom; Host test and Emulator for the change. Since then Hardware: `SOR1-M33B` with this change reads the disc on the same console and plays (one console; its fault counts were not shown)

## Symptom (tier: Hardware)

`SOR1-M33` (`sor-collection.bin` `ee428f93…e9bd`), 4 MiB cartridge. The program starts and shows its emergency screen:
`DISC PROBLEM: MANIFEST.BIN unreadable`, `boots 1`, `SNDON tries 1`, `cart 5C RAM 4 MiB`, `BUP 0 blk 500/512`.

So on the console these work: the boot, video, text, the sound CPU's start, the cartridge, Backup RAM, and the reads of the disc's
volume descriptor and root directory. The five folders are not shown to have been read: the old listing was not told of a failed read, and
libyaul's walk would then have gone over the root's sector again (by its disassembly), with the same message at the end.
That is further than the kit of 2026-12-11, which stayed black, so EXP-0101's CD block reset is consistent with having helped (H1); no run compares the two.
The read of the first file fails, with an error and not an endless wait. The photo does not show how long it took.

## What was ruled out

The staged image is well formed: 95,517 sectors, `MANIFEST.BIN` at LBA 91,803, 4,184 bytes, as its directory says. It boots in Mednafen.

## Differences between the reads that worked and the one that failed

| | Root directory (works) | MANIFEST.BIN (fails) |
|---|---|---|
| Before the read | filter 0 set to pass everything | filter 0's range, then its mode (D-128) |
| Reader | `cd_block_sector_read`: one sector, sets the sector length first | `cd_block_sectors_read`: three sectors |
| Place | LBA 16 and 18 | LBA 91,803 |

## Possible causes (from libyaul's disassembly; none proven on the console)

1. **A command sent too early.** A filter or buffer command goes on working after its answer; the ESEL flag says when it took effect.
   libyaul's `cd_block_cmd_filter_range_set`, `cd_block_cmd_filter_mode_set` and `cd_block_cmd_selector_reset` wait for ESEL but do not clear it
   first, so they return at once on the flag an earlier command left set. If the block is still at work it answers the next command WAIT (status
   bit `0x80`), libyaul returns -1, and `cd_block_sectors_read` gives up.
   Against it: the listing also sent three such commands in a row (the mode, the sector length, the emptying of the buffer), and the root was read. So
   it needs a block that takes longer over the range, or over a mode with the range on, which only the file's read uses. Mednafen's block is busy
   after its answer too, but it holds the next command and carries it out later, without a WAIT; Ymir's default block is not busy at all. If the
   real one does as Mednafen's, this is not the cause.
2. **The repeat count** (H6 of EXP-0101). libyaul takes a command that was carried out for failed (-6 to -10) when the low four bits of the
   answer's first word are not 0. `cd_block_sectors_read` gives up on that at the emptying, the connection, the play and the taking of a sector. The root was
   read through some of the same commands, so the count was 0 then.
3. **The range itself**: a block, or a replacement for the disc drive, that does not accept it as sent.
4. **The place on the disc**: the drive or its replacement does not deliver it. That is outside the commands.
5. Any other refused command: libyaul sends none again, and takes a failed `cd_block_cmd_sector_number_get` for ready sectors.

The change covers 1, 2, 3 and 5, and its error text tells 4 from the others.

## Change

`src/common/sat_cd.c` sends the CD block's commands itself, and all reads of the four programs on the disc go through it (files, directories, the music). `sound_player`,
`natbench` and `audio_bench`, which are not on it, still use libyaul's:

- the flag of a filter or buffer command is cleared before it and waited for after it, at most 50 ms: a flag that never comes is counted, not a
  fault. A command answered WAIT or refused is sent again, for half a second, or for about 5 ms when the music or a pack under
  music takes a sector; the answer to a command that was sent is waited for half a second in every case;
- of the answer only WAIT and the refusal count, not the repeat count;
- a whole read (`sat_cd_read`: files, directories) that fails, or gets no sector for 5 seconds, resets the block's filters and goes on from the first missing sector, at most 4 plays in all.
  The last two go without the filter's range, which no read that had worked on the console used when this was written, and in that kit paused the drive first instead; since `M3.3-stream` every play
  pauses it first ([EXP-0103](../EXP-0103/README.md)). If they work, that program's later plays go without the range too. So a disc that gives nothing takes about 20 seconds a read before the error shows;
- a pack read while the music plays (*SoR2*) is asked for again at most 3 times (a play that brings nothing before the music must have the CD back
  counts too), or, where the game waits for it, finished as a whole read. While the block does not say how many sectors have come (busy,
  or refusing), the music and these packs take it for "none yet" and ask again in the next frame, about 5 ms a frame at most; 5 seconds of that is a fault
  (the music's 5 seconds become 10 after a try that brought nothing, and a drive that the block calls paused gets less, EXP-0103).
  A sector of the playing music that is refused is asked for again in the next frame as well; since `M3.3-stream` three refusals in a row lose the play. Up to the kit `SOR1-M33D` its play was not
  started again, so a refused play or a drive that fell silent ended the music for the rest of the song, and a song whose first sectors were
  refused or never came was not started. Since `M3.3-stream` the play is tried again in all these cases, for as long as the song should
  sound ([EXP-0103](../EXP-0103/README.md));
- the red screen, "Cannot load LAUNCHER.BIN" and the stop screens of *SoR1* and *SoR2* show the first and the last fault: the step (numbers in
  `sat_cd.h`, `n` = without the range), the block's answer to that command, its flags, the place on the disc; then the counts of faults, of commands
  sent again and of flags that did not come. The drawn shelf has one line for a game that cannot be read, with the first fault since the
  program started. The Sound Room's messages show no fault. "Cannot load LAUNCHER.BIN" was not visible after play in either game
  until the review of `M3.3-console` (the renderer's registers and maps hid the text, in `SOR1-M33` to `SOR1-M33C`); `sat_video_text_again` gives the text layer its registers back.

## Test

`tests/c/test_sat_cd.c`: a model of a block that works on after its answer, answers WAIT meanwhile and leaves ESEL set. The read passes with no command
sent twice. With the clearing of the flag taken out, as in libyaul, the test fails. It also plants a refused sector (for a while; after two good ones, through
several plays; until the reset; for ever), a refused count, a flag that never comes, a slow disc, a play that brings nothing, a block without ranges, that and silence
together, and a dead block, and for the music's takes a block that is busy after a play, one that then refuses for ever, and a late answer (a sector must not be lost). The model is this record's reading of the block, not a measurement of one.
`tests/c/test_sat_pak.c`: a listing whose sector fails ends and says so. `tests/c/test_sat_audio_key.c`: refused sectors of the music and of packs.

## Emulator results

Mednafen 1.32.1. Final code of this change (`eb9a445a`, kit `SOR1-M33B`), but where a row names another.

| Run | Result |
|---|---|
| Boot, no cartridge | the shelf |
| Boot, 4 MiB cartridge | the shelf |
| Boot of a damaged copy (`MANIFEST.BIN`'s directory entry points to LBA 120,000, past the disc's end); code of `baa64847` | after 4 tries the red screen: `cd first 8 0100 0DD7 at 120150`, `cd last 8n 0100 0DD7 at 120150`, `faults 4 waits 0 late 0`; all of it readable |
| `exec_gate` flows `switch` (three games, 6 switches) and `bup-both` (saves of both games over a seeded Backup RAM), each without and with the 4 MiB cartridge | four times `GATE PASS`, no switch failed or was tried again |
| `FAULT_LAUNCHER=1 FAULT_GAME=6`, `m02_fault.pad` (*SoR2*) and `m33u_fault.pad` (*SoR1*) with 1,200 ticks on each retry screen, code of `d435c235` | pictures every 8 seconds: both retry screens readable in both games, then the shelf |
| *SoR1* whole, `2p-good-ending`, 178,465 frames | last picture 0 of 71,680 dots off, 0 bytes of work RAM differ, 42 late frames (20 on the lit screen), 0 sprite lists dropped, 0 stream starves, 0 CD errors |
| Boots, and the flows `switch` and `bup-both`, as above, code of `d435c235` | the shelf twice; four times `GATE PASS`, 6 switches each, no failure or retry |
| *SoR1* whole again, the same route, code of `d435c235` (kit `SOR1-M33D`, with D-155's and D-157's changes; the same figures on `bb53e484`) | last picture 0 of 71,680 dots off, 0 bytes of work RAM differ, 42 late frames (20 on the lit screen), 1 sprite list dropped (frame 916, at a screen change), 0 stream starves, 0 CD errors |
| *SoR2* whole, `2p-ab-brawl`, 141,300 frames, code of `d435c235` (the same figures on `bb53e484`; the run on `eb9a445a` was stopped for it) | last picture 0 of 71,680 dots off, 48 late frames as before, 8 sprite lists dropped (4 the day before; the table below), 0 stream starves, 0 CD errors |
| The same route in Synthesized (`SOR2_SYNTH=1`) and with Display Original (`SOR2_SPRITE_MODE=1`), the same code, `none` | last pictures 0 of 71,680 dots off; 24 and 276 sprite lists dropped (16 and 163 the day before), 47 and 60 late frames |

**Which change drops more of *SoR2*'s sprite lists.** The same route built at each step, `none`, one run each; all last pictures 0 of 71,680 dots off:

| Code | Streamed | Streamed, Display Original |
| --- | ---: | ---: |
| `80f9b5ab`, `main` before the kit's changes | 4 (`M3.3-emulator`'s run) | 163 |
| `5fd5fda2`, the new disc reads | 6 | 192 |
| `ede027a5`, D-155's clearing from row 176 | 8 | 286 |
| `bb53e484`, D-157's cycle pattern | 8 | 286 |
| `d435c235`, the kit | 8 | 276 |
| the kit's code with the clearing from row 184, not kept | 7 | 234 |

Why the kit has 10 fewer than `bb53e484` was not looked into.
