# EXP-0103 — The streamed music comes back after a read that brings nothing

- **Date** 2026-12-27
- **Task** M3.3-stream (Colin: "On SoR2, the audio cut out in the first level", with a 4.5 s video)
- **Evidence** Hardware for the symptom (one console, one clip); Host tests and Emulator for the repair. **The cause on the console is not known.**

## Symptom (tier: Hardware)

Kit most likely `SOR1-M33D` (`d435c235`), 4 MiB cartridge, *SoR2* on HARD with 5 players' lives, first level. In the clip the timer goes from 88 to 87, the score is 2,190 and an
R. SIGNAL is on the meter. Picture and play go on, there is no music.

Measured in the clip: a faint pattern repeats every 128.01 ms. The `Streamed` ring is 4,096 samples at 31,998.3 Hz, 128.007 ms; the `Synthesized` DAC ring would
be 92.9 ms. So (Inference) the sound was `Streamed`, and the slots went round a ring that nobody filled any more.

## What the code did (Confirmed: Host tests on the old code)

The model drive of `tests/c/test_sat_audio_stream.c` over the code of `50fcce1a`, 4,000 frames after each fault:

| Fault, once | Old code |
|---|---|
| the play at the loop's rejoin refused | no music from 1,007 frames on, to the end of the run |
| the drive silent in mid-song | no music from 481 frames on, to the end |
| a play that ends short | no music from 1,027 frames on, to the end |
| the play after a pack read refused | no music from 365 frames on, to the end |
| the first play of a song refused | the song is not started |
| silent within the song's first 17 sectors | the start is given up after 5 s |
| silent just after them | the start hangs: neither music nor an error |

Each of the first four gives what the clip shows: the 68000 found its FIFO empty and wrote nothing, so the slots repeated the last 128 ms. A sound CPU that stops gives the same.

## Which of them it was: open

What speaks for or against each, for the first level with the cartridge in:

- **A play after a pack read: unlikely.** With the cartridge every pack is copied to it at the start (22 files), and in Stage 1 the CD gets nothing but the music (the list below). It
  would need a pack that failed its check at the start; the clip cannot show that.
- **The rejoin: unlikely, not excluded.** The first level's song (`S2_00`) is 150.7 s to its loop, and the CD is asked to play again 144 s after the song's start. The timer goes down once in 100 ticks and
  starts again at 99 in each part of the level. In `hard.txt` it shows 88 first 24 s after the song's start, with a score of 880, and in the second part 110 s after it, with 3,230. Colin's 2,190 fits either part.
  In the first the rejoin is far away; in the second it needs a first part of more than about two minutes, which the timer (165 s) allows.
- **The drive falls silent or stops in mid-song: open.** One case is special. The drive reads faster than the music needs. In Mednafen the block's 200 sectors were full about 3 s
  after a song's start (measured on the title's song), and from then on the drive paused and went on by itself hundreds of times (579 pauses in 16,000 ticks, about two a second). The
  game does nothing for that; the block must start the drive again each time. If a console's block or a Satiator does not do so once, the music ends about 19 s later (200 sectors, the ring and the FIFO).
  Mednafen has no such fault, and no measurement on the console exists.
- **The start of the song: unlikely.** Then no music would have sounded at all in the level.
- **The 68000 stopped: open.** Nothing in the clip tells it from an empty FIFO.

The new pause line tells these apart if it happens again (below).

## Every play that the CD gets (Emulator, `-DSAT_CD_LOG=200`)

*SoR2*, `hard.txt` (one player, HARD, 5, 16,000 ticks), 4 MiB cartridge; VBlanks since the program's start:

| VBlank | Play |
|---:|---|
| 3 to 936 | the directories and all packs, `SFX.PAK` in parts |
| 1,317 | `S2_0A.ADP`, the title, 4,823 sectors |
| 3,254 | `S2_18.ADP`, the players' select |
| 3,519 | `S2_00.ADP`, Stage 1, 2,355 sectors |
| 12,144 | `S2_00.ADP` again from sector 968, the rejoin |

Without a cartridge the same, but the packs are read when they are needed: the players' four before `S2_18`, and `COMMON`, `STG1` and `OBJ1` under it, each followed by a play of the song from where it was
(so three plays more). In Stage 1 the first pack after that is `OBJ2`, 87 s into the level in `2p-ab-brawl`; `hard.txt` does not get that far.
*SoR1* reads no pack after its start on either setting: in `2p-good-ending` the plays are `S1_83`, `S1_8A`, `S1_81` (Round 1, 3,172 sectors), then the boss's.

**The block's status** at every take in these runs: paused with sectors in the buffer 891 and 901 times (it was full), paused with **none** never.

## Repair

`sat_audio.c`, `sat_cd.c`, `scsp_drv68k.py`; all games and the Sound Room:

- **One way to play the music's sectors.** A play that is refused, brings nothing or stops is tried again at the sector where it was, for as long as the song should sound, in a start as well as in play.
  Before the next play the block's filters are reset, in a frame of its own; every second try goes without the filter's range, or with it if plays went without.
- **When a play counts as dead:** no sector for 1.5 s, or 0.5 s in which the block always says "paused" with an empty buffer. A full buffer pauses the drive too, but then there are sectors to take. 1.5 s is
  1.5 times the 1.0 s that INV-005 allows a seek (an Estimate). With the 6 s in the ring and the FIFO, or the 2 s after a pack read, one try fits before the music runs dry: 0.5 or 1.5 s, then the seek.
  After a try that brought nothing the limits are 5 s and 1.7 s, and a refused play is sent again every half second, so that a drive that is only slow is not sent off for ever.
- **No long wait in a frame.** A play of the music that the block refuses costs about 5 ms and no longer half a second; a dead block under 16.7 ms.
- **Packs and pauses:** a pack read under the music ends a try that is due; the play after it is that try. Stopping or changing the song ends it.
- **An empty FIFO is silence** now, not the last 128 ms again and again. The decoder keeps its state, so the song goes on with the very next byte.
- **Whole reads** (`sat_cd_read`) try the other way about the range as well when the program's plays already went without it.

## The pause menu's line

Under Return to Shelf, in both games, and only after a fault since the game's start. `R2 S1 8 0100 0041`: the music's play was tried again twice (`R`), the music ran dry once (`S`); the first fault of the
CD: its step (8: no sector came; the numbers are in `sat_cd.h`; `N`: without the range), the block's answer and its flags. `SOUND CPU STOPPED`: the 68000's tick count stood still for half a second.

**A stopped 68000 is shown, not mended.** The SH-2 sees it for one read of Sound RAM a frame. To mend it the whole sound start would have to run in play: the program and the effects loaded again, the slots set up, the song
from its beginning. *SoR1*'s AUDIO row in the pause menu does that by hand; *SoR2* has none. No run has shown such a stop ([open](../../../docs/known_unknowns.md)).

## Tests (Host)

`test_sat_audio_stream.c` checks each byte that the model's sound CPU reads against the song: no fault (3 passes, no try), refused at the rejoin (1 and 4 times), silent in mid-song (once: no gap; three times: a gap, then the next byte), short,
refused after a pack, a pack while a try is due, a long pack, a pause, four faults in a start, a stop and a change of song while a try is due, a stopped sound CPU, the line's text. Over the old code: the table above.
`test_sat_cd.c`: the short play's cost, the reset, both ways about the range, the silences. `test_scsp_drv68k.py`: an empty FIFO is silent and the song goes on where it was; this fails with the old program.

## Emulator (Mednafen 1.32.1, muted, sound recorded)

`fault.py` writes a fault into a disc built with `-DSAT_CD_TEST`. The recording was laid against the song's own decode in steps of half a second.

*SoR2*, `hard.txt`, 16,000 ticks (one pass and a half of Stage 1's song), each fault on both cart settings unless noted:

| Fault | Next good play | Music in the recording |
|---|---|---|
| none | | one place in the song from its first note to the end, over the rejoin |
| Stage 1's song refused at its start (4 MiB) | 1 VBlank later | the same |
| the play at the rejoin refused once | 5 VBlanks later | the same |
| the play at the rejoin refused 20 times | 575 VBlanks later | 2.6 s of silence, then on from the place where it stopped, to the end; 1 starve |
| the drive paused after 1,000 sectors | seen after 30 VBlanks of "paused" and empty, played 2 later | the same as without a fault |
| no more than 1,000 sectors asked for | the same | the same |
| the play after `STG1.PAK` refused (no cartridge) | with the next pack's end, 26 VBlanks later | the same |

Late frames are those of the run without a fault in every one: 9 with the cartridge, 10 without, the last at 2,434.

*SoR1*, `2p-good-ending`, 14,400 ticks, the faults on Round 1's song (`S1_81`), on both cart settings:

| Fault | Next good play | Music in the recording |
|---|---|---|
| none | | one place in the song from its first note to the round's end |
| refused at its start | 1 VBlank later | the same |
| refused 20 times at its start | 571 VBlanks later | the song begins 9.5 s late, from its beginning |
| the drive paused after 1,000 sectors | seen after 30 VBlanks, played 2 later | the same as without a fault |
| no more than 1,000 sectors asked for | the same | the same |

13 late frames in every one, as without a fault.

**Normal runs**, the code of this change against `50fcce1a`, `Streamed`, no fault planted, 0 starves and 0 CD errors in all:

| Run | Before | After |
|---|---|---|
| *SoR2* whole, `2p-ab-brawl`, 141,300 frames, no cartridge | 48 late frames, 8 sprite lists dropped | the same 48 and the same 8 |
| the same, 4 MiB | 49 late, 9 dropped | 48 late, 10 dropped: frame 93,827 drops its list and is not late any more |
| *SoR1* whole, `2p-good-ending`, 178,465 ticks, no cartridge | 42 late frames, 20 of them on the lit screen, 1 list dropped | 43 late, 20 on the lit screen, 1 list dropped; last picture and work RAM equal the cartridge's |
| the same, 4 MiB | not run to its end | the same as without |
| `songs_gate.sh`: `S2_13`, `S2_08`, `S1_90`, `S1_84`, three loops and a change of mode each, both cart settings | | 8 times PASS |
| `exec_gate` flow `switch`, both cart settings | | twice GATE PASS |

**One late frame more in *SoR1*:** 177,302, in the ending, with the display off at a change of screen; the next one was late before too. That its work was just under a frame's time before is an Inference. The sound step takes 2 ticks of 3,507 more a frame on
average (*SoR1*'s last 512 frames; a tick is 4.76 us), partly for the two reads of the sound CPU's counters.

The pause menus with a planted fault show `R1 S0 5 FF00 0DD7` as the last line, in both games. *SoR2*'s program ends at `0x060F7850` in a playable build, 4 KB further than `50fcce1a`'s and 1,968 B under the limit `0x060F8000`.

## Repeat

```sh
AUDIO_DIR=local/m33-audio SOR1_PACKS=1 SOR2_PACKS=1 EXTRA_CFLAGS_ALL="-DSAT_CD_LOG=200 -DSAT_CD_TEST" \
  PAD_SCRIPT=saturn/disc/gates/m22b_launch.pad SOR2_ROUTE=research/experiments/EXP-0103/hard.txt SOR2_STOP_TICK=16000 \
  SOR2_ROUTE_TICKS=16010 SOR2_HOLD_LIFE=1 SOR2_END_MARK=1 SOR2_P1=0 SOR2_P2=2 sh saturn/disc/build_collection.sh
./invenv.sh python research/experiments/EXP-0103/fault.py BUILD DISC 2 3 1 1000
SS_CART=extram4 tools/saturn/sor2_slice_run.sh DISC RUN 1600   # for sound: -sound 1 -sound.volume 0 -soundrecord FILE
```

The log is `g_sat_cd_log` (VBlank count, place, sectors) in the save state, by the build's `SOR2.sym`.

## Not checked

A console: neither the fault nor the repair, real times for a seek, for the block's answers and for its own restart after a full buffer. The lid opened in play. PAL.
*SoR2*'s last picture and work RAM of the whole games were not laid against the cartridge's this time; no game code changed. The planted silence is a pause command, the refusal an answer made up in `sat_cd.c`: a real drive may fail in other ways.
