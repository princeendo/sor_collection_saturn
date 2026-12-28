# EXP-0103 — The streamed music comes back after a read that brings nothing

- **Date** 2026-12-27
- **Task** M3.3-stream (Colin: "On SoR2, the audio cut out in the first level", with a 4.5 s video)
- **Evidence** Hardware for the symptom (one console, one clip); Host tests and Emulator for the repair. **The cause on the console is not known.**

## Symptom (tier: Hardware)

Kit most likely `SOR1-M33D` (`d435c235`), 4 MiB cartridge, *SoR2*, first level; HARD and a setting of 5 lives are Colin's word. In the clip the timer goes from 88 to 87 about 1.1 s after its start, the score is 2,190, an
R. SIGNAL is on the meter, and the lives show as `x6`. A setting of 5 shows as `x5` in `hard.txt`; where the sixth comes from is not known. Picture and play go on, there is no music from the first frame on.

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
- **The rejoin: excluded, unless a life was lost.** The first level's song (`S2_00`) is 149.6 s to its loop, and the CD is asked to play again 144 s after the song's first play. By the timer the clip begins about 23 s after
  that play (next section). Only a timer that started again within the first part puts the clip later: a lost life does that, and the song goes on over it.
- **The block does not start the drive again after a full buffer: open, and the best lead for the next kit.** The drive reads faster than the music needs. In Mednafen the block's 200 sectors were full 3.0 s
  after the play of `S2_00`, and from then on the drive paused and went on by itself hundreds of times (579 pauses in 16,000 ticks, about two a second). The game does nothing for that; the block must start the drive again each time.
  If a console's block or a Satiator does not do so at the first of these pauses, the music ends about 22.0 s after the play, 1 s before the clip begins; at the second or third, about 22.5 or 23 s. So the time fits (Inference). It proves nothing: see the next section.
  Mednafen has no such fault, and no measurement on the console exists. **The final code should mend this case** (Inference) if the block then says "paused", as Mednafen's does: when the 200 sectors are taken, the play counts as lost after 0.5 s and the song is played again from there, while the ring and the FIFO
  still hold about 6 s. The nearest fault run is "the drive paused after 1,000 sectors" (below): seen after 30 VBlanks, played 3 later, no gap. There the pause is a command, not the block's own. A block that says something else is given up after 5 s; then the music has a gap if the new play needs more than about 1 s.
- **The drive falls silent or stops for another reason: open.** That can happen at any time, so the clip's time says nothing for or against it.
- **The start of the song: unlikely.** Then no music would have sounded at all in the level.
- **The 68000 stopped: open.** Nothing in the clip tells it from an empty FIFO.

### Where in the level the clip is

The clip against pictures of `hard.txt` and of variants of it from the cartridge's own code (Host, `run_mdrt`; a picture every 100 ticks, around the timer's steps every tick):

- **The first part.** The clip shows the hedge and fence, the red `CLAP` sign, and the WEAVEN and DUNK shops. Only the first part has the hedge; the second is a brick alley. The timer starts again at 99 at the end of the first part, with the hedge still in the picture, but the view then
  moves on by itself, and the hedge is gone within 100 ticks, long before the timer is at 88 again. The clip's view also stands further left than the place where the first part ends.
- **About 23 s after the song's play.** The timer goes down once in 100 ticks. In `hard.txt` the song is asked for at frame 2,481, 88 shows from tick 3,832 (22.6 s later) and 87 from 3,932 (24.3 s). The clip begins 1.1 s before 87, so at about 23.1 s.
- **The 22.0 s of the full buffer** (Emulator, final code, 4 MiB): at the first pause 149 sectors were taken and 200 were in the block, 349 in all. 17 of them are the file's header and loop head; the other 332 are 21.2 s of music, which begins to sound about 45 frames (0.75 s) after the play.
- **Against it:** a clip that begins about 1 s after the music ends leaves little time to take up a phone, unless the game was paused in between. A pause stops the timer and the music together, so it does not change the figures above.
- **A lost life would change them.** The timer then starts again at 99 in the same place, and the song goes on (the driver's track pointers are the same with and without three lost lives). The clip would be later by all the time before. `x6` with a setting of 5 speaks against a lost life,
  but not surely, because the sixth is not explained. The score speaks a little for more time: 2,190 against 880 in `hard.txt` at the same timer; another player may simply score faster.

If it happens again, the new pause line (below) tells the CD from the 68000, and a refused command from a drive that brings nothing; not which play it was.

## Every play that the CD gets (Emulator, `-DSAT_CD_LOG=200`)

*SoR2*, `hard.txt` (one player, HARD, 5, 16,000 ticks), 4 MiB cartridge, `5218f518` without a fault (the final code's plays come at the same VBlanks, up to the planted fault at 7,007); VBlanks since the program's start:

| VBlank | Play |
|---:|---|
| 2 to 950 | the directories and all packs, `SFX.PAK` in parts |
| 1,331 | `S2_0A.ADP`, the title, 4,823 sectors |
| 3,268 | `S2_18.ADP`, the players' select |
| 3,533 | `S2_00.ADP`, Stage 1, 2,355 sectors |
| 12,158 | `S2_00.ADP` again from sector 968, the rejoin |

The start before the title is 14 VBlanks (0.23 s) longer than with this change's first version (`83fbe1c9`), and all that comes later is later by as much. It is not the CD: with the end of each read logged too, the reads of the packs take 769
VBlanks there and 766 at `e8143efc` (from where the final code does not differ in this), the work between them 112 and 129. That work is the CRC-32 of each pack's copy in the cartridge (`cache_fill`). Its code and table are the same, but lie at other addresses, so probably they meet
other lines in the SH-2's cache (Inference). It is work before the title, not in a frame of play.

Without a cartridge the same, but the packs are read when they are needed: the players' four before `S2_18`, and `COMMON`, `STG1` and `OBJ1` under it, each followed by a play of the song from where it was
(so three plays more). In Stage 1 the first pack after that is `OBJ2`, 87 s into the level in `2p-ab-brawl`; `hard.txt` does not get that far.
*SoR1* reads no pack after its start on either setting: in `2p-good-ending` the plays are `S1_83`, `S1_8A`, `S1_81` (Round 1, 3,172 sectors), then the boss's.

**The block's status** at every take in these runs: paused with sectors in the buffer 891 and 901 times (it was full), paused with **none** never.

## Repair

`sat_audio.c`, `sat_cd.c`, `scsp_drv68k.py`; all games and the Sound Room:

- **One way to play the music's sectors.** A play that is refused, brings nothing or stops is tried again at the sector where it was, for as long as the song should sound, in a start as well as in play.
  First, in a frame of its own, the block's filters are reset; the play follows in the next frame. The first try goes the same way about
  the filter's range as the play that failed, each later one the other way than the one before.
- **Every play pauses the drive first**, the packs' and the whole reads' too. The filter's range keeps out the sectors of another file, but not those of an old play of the same file that still runs: one that came between the commands
  "connect" and "play" went in as the first sector, and the read reported success. So it could be for a song tried again, a song stopped and started again, a pack asked for again after three refused sectors, and a whole read's second try.
  A play whose pause is refused fails, and is tried again like any other: at `5218f518` it went on, and a block that refused commands for about 6 to 10 ms let the late sector in after all (Host).
- **A play without the range never goes under an old play's range.** The reset before such a try could be refused, and nobody looked; the range of the play before stayed, and could cut off the new one's first sectors, so that a later sector was taken for the first (Host).
  Such a play now sends the reset itself when the last one was not taken, and fails if it is refused again.
- **When a play counts as dead:** no sector for 5 s, as long as before this change; or 0.5 s in which the block always says "paused" with an empty buffer. A command that it does not answer with a status is not "paused". A full buffer
  pauses the drive too, but then there are sectors to take. A new play throws away the seek under way, so a slow drive must not be sent off early: no seek under 5 s is given up, as before, unless the block calls the drive paused all through half a second of it. After a try that brought nothing the 5 s
  become 10, and the 0.5 s grow by 0.5 s with each try, up to 5 s. A try that failed is followed by the next after half a second.
- **A sector that is refused** is asked for again in the next frame, as before; three refusals in a row lose the play.
- **What that means for the ear** (Host, the model drive; the longest seek of the new play without a gap in the music):

| Fault, once | Ring and FIFO full (6 s) | Just after a pack read (2 s) |
|---|---|---|
| the play refused | 120 frames (2.0 s, the longest tried) | 110 frames (1.8 s) |
| the drive paused | 120 frames | 80 frames (1.3 s) |
| nothing comes, and the block does not say "paused" | 60 frames (1.0 s) | always a gap: 3.4 s with a seek of 20 frames, 4.0 s with 60 |

- **What a try costs its frame** (Host, the register model, with a limit of 5 ms for a command that is refused):

| Block | Play with the range | without | Reset |
|---|---|---|---|
| busy, or it refuses everything | 5 ms | 5 ms | 5 ms |
| takes every command but never says that it is done | **20 ms, more than a frame** | 10 ms; 15 ms when the reset before it was refused | 10 ms |
| does not answer at all any more | **500 ms, once**, then 5 ms a command | the same | the same |

  On an emulated block that answers (Emulator, `5218f518`; the final code sends the same commands; SH-2 timer around every play of `hard.txt`: 34 without a fault and without a cartridge, 50 with 4 MiB and the drive paused after 1,000 sectors and in the next four plays) a play takes 26 to 43 ticks of 4.8 us, 0.21 ms at most, of a frame's 3,507 ticks; the pause that is new in it 6 to 12 of them.
  The last two of the table were never seen; the 500 ms wait is older than this change (a command that was sent must not be given up, or a sector is lost).
  This is the music's own play. The play of a pack read over frames still asks half a second for each command, as before this change, so a block that refuses can hold the game that long.
- **A song's start** that is tried again can last. A pause that comes meanwhile holds the song back until the game goes on; a fade runs and ends the start; both hold over a pack read. An asynchronous pack gets the CD between the tries and
  while the game is paused.
- **Packs and pauses:** a pack read under the music ends a try that is due; the play after it is that try. Stopping or changing the song ends it.
- **An empty FIFO is silence** now, not the last 128 ms again and again. The decoder keeps its state, so the song goes on with the very next byte.
- **Whole reads** (`sat_cd_read`) try the other way about the range as well when the program's plays already went without it.

## The pause menu's line

Under Return to Shelf, in both games, and only after a fault since the game's start. `R2 S1 8 0100 0041`: the music's play was tried again twice (`R`), the music ran dry once (`S`); the first fault of the
CD: its step (8: no sector came; 0: the drive's pause before a play was refused; the numbers are in `sat_cd.h`; `N`: without the range), the block's answer and its flags. `SOUND CPU STOPPED`: the 68000's tick count stood still for half a second.

**A stopped 68000 is shown, not mended.** The SH-2 sees it by reading two of its counters in Sound RAM every eighth frame. To mend it the whole sound start would have to run in play: the program and the effects loaded again, the slots set up, the song
from its beginning. *SoR1*'s AUDIO row in the pause menu does that by hand; *SoR2* has none. No run has shown such a stop ([open](../../../docs/known_unknowns.md)).

## Tests (Host)

`test_sat_audio_stream.c` checks each byte that the model's sound CPU reads against the song: no fault (3 passes, no try), refused at the rejoin (1 and 4 times), silent in mid-song (once: no gap; three times: a gap, then the next byte), short,
refused after a pack, a pack while a try is due, a long pack, a pause, four faults in a start, a stop and a change of song while a try is due, a stopped sound CPU, the line's text. Over the old code: the table above.
Also seeks of 88 to 290 frames with three packs one after another (no play given up; up to 115 frames no gap and no line), a drive that needs 7 s or says "paused" for a second, a paused drive that brings nothing four times more, a pack's play refused while the song's still runs, a pause,
a fade and packs while a start is tried again.
`test_sat_cd.c`: the short play's cost, the reset, both ways about the range, the silences, a sector refused once, an answer missing after "paused", and an old play that still runs: its next sector at 140 moments, before a try with and without the range, after a stop, with nothing between (a pack asked for again), and in a whole read's second try; none enters the new play.
A block that refuses commands for 99 lengths of time from the start of a play over a live one: the play fails or finds the drive paused. A reset refused before a try without the range: no old range is left; refused again in the play, there is no play.
Each of these fails when its part of the repair is taken out. `test_scsp_drv68k.py`: an empty FIFO is silent and the song goes on where it was; this fails with the old program.

## Emulator (Mednafen 1.32.1, muted, sound recorded)

`fault.py` writes a fault into a disc built with `-DSAT_CD_TEST`. The recording was laid against the song's own decode in steps of half a second.

*SoR2*, `hard.txt`, 16,000 ticks (one pass and a half of Stage 1's song):

| Fault | Cartridge | Next good play | Music in the recording |
|---|---|---|---|
| none | both | | one place in the song from its first note to the end, over the rejoin |
| the play at the rejoin refused 20 times | both | 576 VBlanks later | 2.6 s of silence, then on from the place where it stopped, to the end; 1 starve |
| the drive paused after 1,000 sectors | 4 MiB | seen after 30 VBlanks of "paused" and empty, played 3 later | the same as without a fault |
| **the same, and in the next four plays at once** | both | 571 VBlanks after the drive stopped was seen | 4.1 s of silence (4.0 without the cartridge; reviewer B measured 4.09 there at `5218f518`), then on from the place where it stopped, to the end; 1 starve |
| no more than 1,000 sectors asked for | none | seen as above, played 3 later | the same as without a fault |
| the play after `OBJ1.PAK` refused | none | 10 VBlanks later | the same |

Late frames are those of the run without a fault in every one: 9 with the cartridge, 10 without, the last at 2,434.

*SoR1*, `2p-good-ending`, 14,400 ticks, the faults on Round 1's song (`S1_81`), on both cart settings:

| Fault | Next good play | Music in the recording |
|---|---|---|
| none | | one place in the song from its first note to the round's end |
| refused 20 times at its start | 572 VBlanks later | the song begins 9.5 s late, from its beginning |
| the drive paused after 1,000 sectors and in the next four plays at once | 568 VBlanks after the drive stopped was seen | 4.0 s of silence, then on from the place where it stopped |

13 late frames in every one, as without a fault.

The four silent plays in a row are the case that reviewer B ran on the first version (3.74 s there). They cost more now because each try waits longer than the one before, for the sake of a drive that is only slow.

**Which figures come from which code.** The change was made in four steps: `83fbe1c9`, `e8143efc` (review round 1), `5218f518` (round 2: every play pauses the drive first) and the final code (round 3: a refused pause fails the play, and no try without the range keeps an old one;
without a fault it sends the block the same commands as `5218f518`). From `e8143efc`: the two tables above. At `5218f518`: the run without a fault (4 MiB). At `5218f518` and on the final code: the fault in bold (4 MiB), with the same result on both: the next good play again 571 VBlanks after the stop was seen, 4.1 s of silence, then on from the place where it stopped, to the end, 1 starve, 9 late frames, the last at 2,434.

**Normal runs** of `e8143efc` against `50fcce1a`: the same machine, script and build options for both sides (below), `Streamed`, no fault planted, one run each. "The same" was checked against the lists of frames. 0 starves and 0 CD errors in all.

| Run | Before | After |
|---|---|---|
| *SoR2* whole, `2p-ab-brawl`, 141,300 ticks, no cartridge | the same 48 frames and the same 8 lists | 48 late frames, 8 sprite lists dropped |
| the same, 4 MiB | the same 49 and the same 9 | 49 late, 9 dropped |
| *SoR1* whole, `2p-good-ending`, 178,465 ticks, no cartridge | the same 42 frames, 20 lit, the same list | 42 late, 20 of them on the lit screen, 1 dropped; last picture and work RAM equal the cartridge's |
| the same, 4 MiB | the same 42 frames, 20 lit, the same list | the same as without |
| `songs_gate.sh`: `S2_13`, `S2_08`, `S1_90`, `S1_84`, three loops and a change of mode each, both cart settings | not run | 8 times PASS |
| `exec_gate` flow `switch`, both cart settings | not run | twice GATE PASS |

**The two last steps**, the same commands, one cart setting for each whole game:

| Run | `5218f518` | Final code |
|---|---|---|
| *SoR2* whole, 4 MiB | 47 late frames: the 49 without 44,167 and 93,827, no other; the same 9 lists dropped; 0 starves, 0 CD errors | 48: the 49 without 93,827, no other; the same 9; 0 and 0 |
| *SoR1* whole, no cartridge | the same 42 late frames, 20 lit, the same list dropped; 0 starves, 0 CD errors; work RAM equal the cartridge's | the same 42, 20 lit, the same list; 0 and 0; work RAM equal |
| `songs_gate.sh`, the same four songs, both cart settings | 8 times PASS | `S2_13` and `S1_90`: 4 times PASS |
| `exec_gate` flow `switch`, both cart settings | twice GATE PASS | 4 MiB: GATE PASS |

Two frames of *SoR2*, 44,167 and 93,827, are late in one build and not in another (93,827 changed with the first version too). Why was not looked for; probably they are so near the limit that the program's layout decides (Inference).
Discs of the final code (`satiator/sor-collection.bin`): *SoR2* `b0de99429df2c2fd3b860fd62531389c67aa115dc9bedc9bb051e19ddd1abdcc`, *SoR1* `57e30f6290e3d7b7381633c7b26fd0144eedc5cb6af415819b42ec32d8b474bb`, `switch` `257992c0f73a46eff25e9b6dbd62358b3bc9e22b84e599b3ee06f2493525dbba`; of `5218f518` (`satiator/sor-collection.bin`): *SoR2* `b0f676beb246876109c481de5927daf09b6e085606b8489f7eee867f955410b3`, *SoR1* `37088cc2cd9a328a2a4d263f5e0ed1f88c4269958c3c253486818100457dc7c8`, `switch` `ed6bdabc3c153fde2b5b90cb8621001c370f9cb411139840851edb78ae2946b0`.

Discs at `e8143efc` (SHA-256 of `satiator/sor-collection.bin`): *SoR2* `e8574b5c43a109d9b8d2d73b9d763d60c4900bd669718510daf4ce59639f371a` before and `abac57e5db374a86b97c3a592d0879a97cdd3e69fa2027e8ab5c1e10a51fe45a` after; *SoR1* `4a6494200bf3267245e77378c138c38fa75a06960fed8dae42c6d76779913ef3` before. *SoR1*'s disc after may have been hashed before it was fully written, so its hash is left out; the same command on the same commit gives a `SOR1.BIN` of the same 349,424 bytes, SHA-256 `ae224771e986eae458411d584d11ef975976107475b405c699879b118e3c9781`; the `switch` disc `0010107a86bf96826d2dbd92687b65a2ecafe6629dd2fd2659147833fdfa5b11`.

The first version of this change read the sound CPU's two counters in every frame, and *SoR1* then had one late frame more (177,302, display off). With a read every eighth frame it has not.

The program ends of a plain build (`AUDIO_DIR=local/m33-audio SOR1_PACKS=1 SOR2_PACKS=1 sh saturn/disc/build_collection.sh NAME`): *SoR2* `0x060F7050` before and `0x060F7850` after (`e8143efc`, `5218f518` and the final code the same), 1,968 B under the limit `0x060F8000`; *SoR1* `0x060C6EB0` and `0x060C76B0`.
The first version ended at `0x060F7050` in that build too; the `0x060F7850` given for it here was from a build with a pad script.

The pause menus with a planted fault showed `R1 S0 5 FF00 0DD7` as the last line in both games (first version; the drawing has not changed since).

## The lid opened in play: not mended, not run

In Mednafen's source (`src/ss/cdb.cpp`, 1.32.1) an open lid takes away the disc's authentication, and after it a data sector that the drive reads is not put into the buffer until a program sends the block the command `0xE0` again. No read of
ours sends it, neither the music's nor a pack's. So (Inference, from that source; no run, no console) after the lid was opened and closed the music's tries go on for ever without a sound, the pause line shows step 8, and the next pack read
ends after its four tries with the disc error. The way out is the console's reset. To mend it the block would have to authenticate the disc again, which takes seconds and belongs to the reads of all programs, not to this change.

## Repeat

```sh
AUDIO_DIR=local/m33-audio SOR1_PACKS=1 SOR2_PACKS=1 EXTRA_CFLAGS_ALL="-DSAT_CD_LOG=200 -DSAT_CD_TEST" \
  PAD_SCRIPT=saturn/disc/gates/m22b_launch.pad SOR2_ROUTE=research/experiments/EXP-0103/hard.txt SOR2_STOP_TICK=16000 \
  SOR2_ROUTE_TICKS=16010 SOR2_HOLD_LIFE=1 SOR2_END_MARK=1 SOR2_P1=0 SOR2_P2=2 sh saturn/disc/build_collection.sh
./invenv.sh python research/experiments/EXP-0103/fault.py BUILD DISC 2 3 1 1000
SS_CART=extram4 tools/saturn/sor2_slice_run.sh DISC RUN 1600   # for sound: -sound 1 -sound.volume 0 -soundrecord FILE
```

The log is `g_sat_cd_log` (VBlank count, place, sectors) in the save state, by the build's `SOR2.sym`.

The first full buffer is `g_sat_cd_full` in the save state (VBlank, sectors ready); the 149 sectors taken before it were counted with a temporary counter that is not in the code.
The pictures: `run_mdrt --lag-free --timing exact --hold-life --ppm-every 100 --script hard.txt ntsc-u ROM OUT` (`tools/host_ref/mdrt`). It writes a picture only where a step of the script ends, so split the steps into single ticks first.
For the lost lives: no input from tick 2,800 on, with and without `--hold-life`, and the longs at `$FFA016`, `$FFA0B6` and so on in `--wram-trace`.

The whole games and the gates, on this change and (the games) on `50fcce1a`:

```sh
export AUDIO_DIR=local/m33-audio SOR1_PACKS=1 SOR2_PACKS=1 FAST_DIV=1
BUILD=$(SOR1_SLICE=0 PAD_SCRIPT=saturn/disc/gates/m22b_launch.pad SOR2_ROUTE=research/m2.2a-routes/2p-ab-brawl.txt SOR2_STOP_TICK=141300 \
  SOR2_HOLD_LIFE=1 SOR2_END_MARK=1 SOR2_P1=0 SOR2_P2=2 sh saturn/disc/build_collection.sh s2 | tail -1)
SS_CART=none sh tools/saturn/sor2_slice_run.sh "$BUILD" RUN 5000          # and extram4
SS_CART=none sh tools/saturn/sor1_slice_check.sh 2p-good-ending 178465 RUN # and extram4
GAME=2 SONGS="S2_13 S2_08" JOBS=2 sh tools/saturn/songs_gate.sh "$PWD/local/m33-audio" RUN   # and GAME=1 SONGS="S1_90 S1_84"
BUILD=$(PAD_SCRIPT=saturn/disc/gates/m02_switch.pad sh saturn/disc/build_collection.sh sw | tail -1)
./invenv.sh python -m tools.saturn.exec_gate run "$BUILD" RUN none --cart none --seconds 90 --flow switch   # and extram4
```

`fault.py` for the table: kind 1, 2 or 3; the play is 7 (no cartridge) or 4 (4 MiB) for the rejoin, 6 or 3 for Stage 1's song, 5 for the play after `OBJ1.PAK`; *SoR1*'s Round 1 song is play 3 on both, and its disc is built with
`PAD_SCRIPT=saturn/disc/gates/m33_launch.pad SOR2_SLICE=0 SOR1_ROUTE=research/m3.1b-routes/2p-good-ending.txt SOR1_ROUTE_TICKS=14410 SOR1_STOP_TICK=14400 SOR1_HOLD_LIFE=1 SOR1_END_MARK=1` and the same `EXTRA_CFLAGS_ALL`.

## Not checked

**Whether a console's block takes the pause.** Every read of the disc (directories, files, packs, music) now begins with that command, and no console run has shown it to work. A block that refuses only the pause would read nothing, and no
game would start (Host: a whole read fails after four tries in 2.1 s, step 0; at `50fcce1a` and `5218f518` it was good). There is no sign of such a block. The next console kit answers it: the games start, or the error screen shows `cd first 0` and `faults 4`
(which screens, and how a block that refuses everything looks: [open question](../../../docs/known_unknowns.md)).
In the register model a pause that is taken stops the old play at once. Whether a real drive can still bring a sector after it, and how much longer a pause before each play makes a real seek or a load, is not known.
A console: neither the fault nor the repair, real times for a seek, for the block's answers and for its own restart after a full buffer. PAL.
*SoR2*'s last picture and work RAM of the whole games were not laid against the cartridge's this time; no game code changed. The planted silence is a pause command, the refusal an answer made up in `sat_cd.c`: a real drive may fail in other ways.
