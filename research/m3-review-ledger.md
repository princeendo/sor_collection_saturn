# M3 and M4 review ledger

Rounds of the [M3 review gate](../docs/superpowers/plans/2026-12-22-m3-review-gate.md#closing-a-subtask).
Done needs at least three clean rounds in all, with the last two rounds clean.

| Subtask | Round | Commit | Reviewer A (correctness) | Reviewer B (evidence) | Clean | Fixed after |
| --- | ---: | --- | --- | --- | --- | --- |
| `M3.0` | 1 | `01df92cc` | 4 issues: gate weaker than the directive's strict reading; `M3.1b-routes` could pass without whole-game coverage; no dependency on the Sound Room (`M1.3-sound`); stale prerequisite in the `M3.1b` card | None | No | All 4 |
| `M3.0` | 2 (new pair, kept from here on) | `f24f7a3f` | 2 issues: the directive keeps the same two reviewers; the `M3.3-audio` card's blocker line lacked `M1.3-sound` | 1 issue: three Stage 1 *SoR1* routes do exist (`route_parity.sh`) | No | All 3 |
| `M3.0` | 3 | `9e3801d5` | None | None | Yes | |
| `M3.0` | 4 | `9e3801d5` | 1 issue: no subtask made the first native `SOR1.BIN`, which four parallel cards need before they can close | None | No | Added `M3.3-slice` |
| `M3.0` | 5 | `6c21c1b4` | 2 issues: no card adapts the *SoR2*-only coverage gate `M3.2b` needs; later stages' pictures could go unchecked (`M3.3-video` did not need `M3.3-load`) | None | No | Both; `M3.3-user` had the same missing dependency |
| `M3.0` | 6 | `0da2acc5` | None | None | Yes | |
| `M3.0` | 7 | `0da2acc5` | None | 1 issue: the gate page says its subtasks are those of 2026-12-19, but `M3.3-slice` was added since | No | Yes; the page's `M3.1b` paragraph is also dated now |
| `M3.0` | 8 | `bc26597b` | None | None | Yes | |
| `M3.0` | 9 | `bc26597b` | None | None | Yes | Done: clean rounds 3, 6, 8, 9 |
| `M3.1b-ref` | 1 | `ad6e8955` | None | 2 issues in the record: the menu fade ends about 120 frames after Start, not 200; a dead enemy's life can be below `$FFFF` (-1) | No | Both |
| `M3.1b-ref` | 2 | `d2d514f3` | None | None | Yes | |
| `M3.1b-ref` | 3 | `d2d514f3` | None | 1 issue: the record gives no two-player run for the rows it calls Confirmed by one | No | Yes; the author also found `+$3E` described wrongly (it is the last contact, not the target) |
| `M3.1b-ref` | 4 | `c584f74c` | None | 1 issue: a player hit by an enemy has the attacker in `+$7E`, not `+$3E` | No | Yes |
| `M3.1b-ref` | 5 | `822f83ca` | 1 issue: `+$7E` also links a holding pair (`$0045CA`) | 1 issue: `$010222` stores the maker of a new object in `+$3E`, not an object acting on it | No | Both rows now name only the cases read in the code, and list every other writer |
| `M3.1b-ref` | 6 | `39c646e3` | None | None | Yes | |
| `M3.1b-ref` | 7 | `39c646e3` | None | None | Yes | Done: clean rounds 2, 6, 7. Full `pytest`: 603 passed |
| `M3.1b-routes` | 1 | `832f9886` | None | 5 issues: the options route plays no sound; no two-player continue or game over; a boss life figure; `$017CF2` is a shared subroutine; a wrong address in a comment | No | All; the author also found the police special's address wrong |
| `M3.1b-routes` | 2 | `fc231625` | None | 1 issue: the count of hit type `$0A` per whole game depends on how it is sampled | No | The count is removed |
| `M3.1b-routes` | 3 | `ceb956bd` | None | 1 issue: the name entry takes a press on any frame; only the Continue prompt looks every second frame | No | Yes, in the record and the bot's comment |
| `M3.1b-routes` | 4 | `cf8cff12` | None | None | Yes | |
| `M3.1b-routes` | 5 | `cf8cff12` | None | None | Yes | |
| `M3.1b-routes` | 6 | `cf8cff12` | 1 issue: no two-player route has Blaze, so Blaze as a partner never ran, and the record did not say so | None | No | Two routes added: `2p-blaze`, `2p-blaze-partner` |
| `M3.1b-routes` | 7 | `0f399059` | 1 issue: the log still counted twelve routes | 2 issues: `$002290` is a jump-off attack, not a slam; a route missing from the police row | No | Yes; also added: `join` (mid-game join, pause) and four routes on a Japanese console |
| `M3.1b-census` | 1 | `0f399059` | 4 issues: classes of `$92` up, a stage's loading counted as menus, the sound driver in no pack, tables among the players' art | 7 issues: a DMA's part in two lost ticks, the classes again, a residency check that could not fail, 4 wordings | No | Yes; the check against the packer's list then found three streams missing, now packed |
| `M3.1b-routes` | 8 | `c728ccc4` | 1 issue: the demo missing from the player 2 police row | 2 issues: two Japanese routes end before the logo their rows name; where the Japanese bad ending leaves the United States inputs | No | Yes |
| `M3.1b-census` | 2 | `c728ccc4` | 2 issues: `$E9` up can be dropped; "not from a DMA" in the result | 4 issues: four, not three, Japanese streams; which driver data the effects need; reader ranges; the same result line | No | Yes, in the record and comments |
| `M3.1b-routes` | 9 | `2aee7ddb` | 1 issue: two Japanese routes end in the story text, not at a second title | none | No | Yes |
| `M3.1b-census` | 3 | `2aee7ddb` | none | none | Yes | |
| `M3.1b-census` | 4 | `9697c69f` | none | none (and, outside the census: the map of `M3.1b-ref` calls mode `$2A` the select screen) | Yes | `M3.1b-ref` corrected and reopened |
| `M3.1b-ref` | 8 | `6ee077fa` | none | none | Yes | |
| `M3.1b-ref` | 9 | `6ee077fa` | none | 1 issue: `--snd-inject` and `--rom-map` not refused on a cartridge whose addresses they do not know | No | Yes |
| `M3.1c` | 1 | `9697c69f` | 5 issues: `check` accepts a cut or swapped song; packed lengths not compared; the pack gate passes without *SoR1*'s report; `SOR_INPUTS` ignored; stale length in a note | 10 issues: one song streamed on the emulated Saturn, not every looping one; `S2_00` missing from the disc total; `S1_84` at the loop limit by rounding; DAC differences, the DAC comparison, the survey length and the pack rerun not recorded; two wrong figures; packed length of the reference tool; the −16 dB figure | No | Yes |
| `M3.1b-ref` | 10 | `241e40c2` | none | none | Yes | |
| `M3.1b-census` | 5 | `9697c69f` | 1 issue: `$AE` and `$C7` play on FM channel 4, not 5 (the key-on code skips 3) | 1 issue: the one cartridge is two editions (and, outside the census: `D-131` said *SoR1* has no PAL code) | No | Yes, `D-131` too |
| `M3.1b-ref` | 11 | `241e40c2` | none | none | Yes | Done |
| `M3.1b-census` | 6 | `2d8aee23` | none | none | Yes | |
| `M3.1b-census` | 7 | `2d8aee23` | none | none | Yes | Gate passed |
| `M3.1b-routes` | 10 | `9697c69f` | none | none | Yes | |
| `M3.1b-routes` | 11 | `2d8aee23` | none | none | Yes | Done |
| `M3.2a` | 1 | `9697c69f` | 12 issues: `$000200` wrongly not lifted; the object table cut at kind `$96`; jumps through `A3` not in the queue; stale queue row; full sound queue not tested; sweeps see four routes only; capture cache key; two ways a native run hangs or crashes; loose tag pattern; no `@whole-game`; triage reasons | 12 issues: triage classes, counts and reasons; stale queue row; dead routines and commands not written down; `parity.py compare` shows only the first difference | No | Yes |
| `M3.2a` | 2 | `e3f324f9` | 2 issues: five entries inside the unpackers not named; the dropped-entry check misses calls and tables | 3 issues, wording: five entries inside the unpackers not named; callees can share a batch; two causes swapped at `$000200` | No | Yes |
| `M3.2a` | 3 | `e6baf8f2` | none | none | Yes | |
| `M3.2a` | 4 | `e6baf8f2` | 1 issue: six triaged sound driver entries stay open in the coverage gate, so it could never pass | 1 issue: the whole-game harness still compared the queued unpacker's own bytes (`D-141`) | No | Yes |
| `M3.2a` | 5 | `48686998` | none | none | Yes | |
| `M3.2a` | 6 | `48686998` | 2 issues: a route that fails does not stop the trace script, and an old ROM map can stand in; the parity script deletes the log it names | 1 issue: an old native report outlives a failed build | No | Yes |
| `M3.2a` | 7 | `5f27eb53` | none | none | Yes | |
| `M3.2a` | 8 | `5f27eb53` | 1 issue: the guide does not say how to rebuild the queue, that batch numbers then restart, or to leave the unpackers' inner rows for later | none | No | Yes |
| `M3.2a` | 9 | `5f2d5cf4` | none | 1 issue: rows left in the queue hold the unpackers back at every rebuild; no single batch has the unpackers | No | Yes |
| `M3.2a` | 10 | `182ad86b` | none | none | Yes | |
| `M3.2a` | 11 | `182ad86b` | none | none | Yes | gate met: rounds 10 and 11 clean in a row, five clean in all |
| `M3.1c` | 2 | `56cbc753` | 2 issues: the songs gate passes with no song to run; the lost-sample figure disagrees between the record and the code | 2 issues: the same songs gate fault; the card in the execution plan still says Blocked | No | Yes |
| `M3.1c` | 3 | `6f1d9aa0` | none | 1 issue: the master plan still lists the *SoR1* packs first planned | No | Yes, in all four plan texts that had it |
| `M3.1c` | 4 | `422fce9f` | 1 issue: the sample count and stage packs of the first plan in later cards | 3 issues: the same sample count; the `M3.3-load` card plans loads that no longer exist; the architecture page | No | Yes |
| `M3.1c` | 5 | `efd3becc` | 1 issue: the architecture page's new sentence is wrong about `SFX.PAK` | none | No | Yes |
| `M3.1c` | 6 | `bc1477af` | none | 1 issue: one-shot songs stop at a level other than zero, which would click on the Saturn | No | Yes |
| `M3.1c` | 7 | `aa746ec` | 1 issue: every song starts at the chip's resting level, a step from the Saturn's zero | none | No | Yes |
| `M3.1c` | 8 | `e47fcbbe` | 2 issues: the `S1_90` stream row had another run's residual; *SoR2*'s total was the old one | 3 issues: the same two, and the analyser changed three times, not twice | No | Yes |
| `M3.1c` | 9 | `a6b7a1d1` | 1 issue: the research log still says two analyser rules were wrong, not three | none | No | Yes |
| `M3.1c` | 10 | `908afb4a` | none | 1 issue: no unit test fails when the packer's byte-for-byte check is switched off | No | Yes |
| `M3.2a` | 12 | `872555b7` | 2 issues in the faster parity script: a stopped run's objects are linked into the next run in the same folder; Ctrl-C leaves its workers running | 1 issue: the same stale objects | No | Yes |
| `M3.1c` | 11 | `8d5ea540` | 1 issue: the `check_streams` docstring says only *SoR1*'s tracks all have a hash | 1 issue: `local/m22b-slice/audio` holds old *SoR2* songs too, so `sor2_stage1_pictures.sh` would stop on the new hashes; the refusal is not written down | No | Yes |
| `M3.1c` | 12 | `682596d7` | none | none | Yes | |
| `M3.2a` | 13 | `8d5ea540` | none | none | Yes | |
| `M3.1c` | 13 | `682596d7` | none | none | Yes | |
| `M3.1c` | 14 | `682596d7` | 1 issue: the comment on `STREAM_GAIN_DB` names `S2_0E` as the loudest stream; it is `S1_87` | none | No | Yes |
| `M3.1c` | 15 | `c734a0d6` | 1 issue: the renderer's description gives *SoR2*'s paused route as every game's | none | No | Yes; the author also brought its loop rules and usage lines, and the gate's silence figures, up to date |
| `M3.2a` | 14 | `8d5ea540` | none | none | Yes | gate met: rounds 13 and 14 clean in a row, seven clean in all |
| `M3.1c` | 16 | `0cebb601` | 1 issue: the new `STOP_LEVEL` figure is the output's level, and the comment does not say so | none | No | Yes |
| `M3.1c` | 17 | `21981065` | none | none | Yes | |
| `M3.1c` | 18 | `21981065` | none | none | Yes | Done: clean rounds 12, 13, 17, 18. `M3.2a`, whose gate was met at round 14, is Done with it |
| `M3.2b-check` | 1 | `a5a60ff4` | 6 issues: the gate does not check *SoR1*'s tags outside the manifest; `sor1_parity.sh` takes any file ending in a PASS as the native run's report; `$0061AA` recorded as not code; false evidence in two sites rows; three stale headers | 6 issues: the same tags gap; no `__end` or size figure; no COV-001 inventory recorded; the count of 825; two stale headers | No | All but the COV-001 inventory, which is recorded when the row closes. Tags ledger added and required; the report must be of the same source and name every route; the SH-2 size is measured (`saturn/game_size.sh`) and `__end` is `M3.3-slice`'s |
| `M3.2b-base` | 1 | `a5a60ff4` | 1 issue: `$018F5C` and `$018FE8` compare unsigned (`bcs`) where both players are past their lines; the C compared signed, which differs for a player left of the screen | 11 issues: false or stale comments of batches 1 to 29 | No | Yes; four sweeps with a player off the screen reject the old form |
| `M3.2b-play` | 1 | `a5a60ff4` | none (two harmless differences noted) | 5 issues: a bonus with nobody playing, where the original crashes, went on to a stage without players; four false comments | No | Yes; the game ends there (D-143); `$002452` no longer reads work RAM through a null hold |
| `M3.2b-foes` | 1 | `a5a60ff4` | 1 issue: a type `$58` boss that lands does not leave its D2 for the next one's choice of target | 11 issues: ten false comments, wrong names and addresses in two sites rows | No | Yes; the spec of `$00B3B4` now compares that D2 |
| `M3.2b-things` | 1 | `a5a60ff4` | 2 issues: two false comments of batch 61 | 13 issues: twelve false comments (a thirteenth claim did not hold) and lines of six routines that no sweep watched | No | Yes; sweeps and mutants added, but for `$00597C`, where the fault cannot show |
| `M3.2b-check` | 2 | `c3a701b7` | 4 issues: `sor1_parity.sh` refuses every native run report (it never reads `sor1_routes.sh`); the source id leaves out the pack tools; 131 tags rows name a jump as a table; the 68000 symbol check of `game_size.sh` cannot match SH-2 names | 6 issues: the first three of A's; a stale SH-2 size; "825 entries" in the notes; `__end` in the card's scope | No | Yes; the symbol check also in three other build scripts |
| `M3.2b-base` | 2 | `c3a701b7` | 2 issues: two false comments | 2 issues: two false comments of the new sweeps | No | Yes |
| `M3.2b-play` | 2 | `c3a701b7` | 1 issue: D-143 names the wrong reset vector; its native path was run and is sane | none | No | Yes |
| `M3.2b-foes` | 2 | `c3a701b7` | 2 issues: hold value 12 can reach the bosses of batches 46 and 49, which was not recorded; a false comment | 2 issues: two false comments | No | Yes (D-144) |
| `M3.2b-things` | 2 | `c3a701b7` | 4 issues: four false comments | 2 issues: one of A's; a false reason in the notes | No | Yes. After this round every comment of the game code was checked against the listing by four helpers who are not reviewers: about 123 corrected, no code changed |
| `M3.2b-check` | 3 | `8d98e778` | none | none | Yes | the next commit changes nine sites rows (part foes) |
| `M3.2b-base` | 3 | `8d98e778` | none | none | Yes | |
| `M3.2b-play` | 3 | `8d98e778` | none | none | Yes | |
| `M3.2b-foes` | 3 | `8d98e778` | 1 issue: a new comment on a held boss's facing is false for a hold from behind | 1 issue: nine sites rows leave out two stores to a held player's state | No | Yes; D-144 also names the bosses of `$017D10` |
| `M3.2b-things` | 3 | `8d98e778` | none | none | Yes | |
| `M3.2b-base` | 4 | `8d98e778` | none | none | Yes | the next commit changes `sor1_game.h` |
| `M3.2b-play` | 4 | `8d98e778` | none | 1 issue: the list at `sor1_left_d2` leaves out a value of 1 | No | Yes; also the header of `00358C` |
| `M3.2b-things` | 4 | `8d98e778` | 2 issues: a comment of `$012730` names the wrong words; the header of `0062BA` names the wrong state | none | No | Yes |
| `M3.2b-check` | 4 | `55d4df3b` | 1 issue: nine sites rows say that `$00E73E` sets the bit it clears | 1 issue: a sites row and the notes give `$018280` for `$01827E` | No | Yes |
| `M3.2b-base` | 5 | `55d4df3b` | none | none | Yes | |
| `M3.2b-play` | 5 | `55d4df3b` | 1 issue: the comment of `hit()` on a held boss's facing | none | No | No change: the claim does not hold, `$017CC2` clears +9 before the bit is set |
| `M3.2b-foes` | 4 | `55d4df3b` | 2 issues: where a boss held from behind stands; three sites rows' lists of states | 2 issues: a variable named for the wrong side in `boss_58_holds()`; the comment of `touched()` leaves out a second player | No | Yes |
| `M3.2b-things` | 5 | `55d4df3b` | 2 issues: the nine sites rows; `press_down()` makes four parts, not one for each table word | 1 issue: the nine sites rows | No | Yes; the rows belong to foes |
| `M3.2b-check` | 5 | `f1a7c1c5` | none | none | Yes | the next commit changes a sites row (part foes) |
| `M3.2b-base` | 6 | `f1a7c1c5` | none | none | Yes | gate passed: four clean rounds, the last two on the final files |
| `M3.2b-play` | 6 | `f1a7c1c5` | none; withdraws the issue of round 5 | none | Yes | |
| `M3.2b-things` | 6 | `f1a7c1c5` | none | none | Yes | |
| `M3.2b-foes` | 5 | `f1a7c1c5` | 1 issue: the sites row of `$009B80` gives $16, not $17, as the largest state outside the players | none; two incomplete comments mentioned | No | Yes; the two comments also |
| `M3.2b-play` | 7 | `f1a7c1c5` | none | none | Yes | gate passed: rounds 3, 6 and 7 clean, the last two on the final files |
| `M3.2b-things` | 7 | `f1a7c1c5` | none | none | Yes | gate passed: rounds 3, 6 and 7 clean, the last two on the final files |
| `M3.2b-foes` | 6 | `cfa2a893` | none | 2 issues: the sites row of `$009B80` names an operand's address, not the instruction's `$012D5E`; the comment of `is_seized()` | No | Yes; a script then compared all 8,023 cartridge addresses in the C, specs and ledgers with the instruction starts: no other wrong one |
| `M3.2b-check` | 6 | `cfa2a893` | none | 1 issue: the operand's address in the sites row of `$009B80`, as for foes | No | Yes |
| `M3.2b-check` | 7 | `f434ad3a` | none | none | Yes | |
| `M3.2b-foes` | 7 | `f434ad3a` | none | none | Yes | |
| `M3.2b-check` | 8 | `f434ad3a` | none | none | Yes | gate passed: rounds 3, 5, 7 and 8 clean, the last two on the final files |
| `M3.2b-foes` | 8 | `f434ad3a` | none | none | Yes | |
| `M3.2b-foes` | 9 | `f434ad3a` | none | none | Yes | gate passed: rounds 7, 8 and 9 clean, on the final files |
| `M3.1c-songtest` | 1 | `973161e8` | 2 issues: the `S2_0B` comment is wrong (its repeats are silent); one channel can lag the other and still pass | 4 issues: no kept report of the *SoR2* song runs; the `S2_0B` comment; `exec_gate.py` leaves the emulator running when no recording appears, and its wait has no test; `research/m3.1c-sor1-packer.md:88` is out of date | No | A's two (the second is B's too); B's other three are open |
| `M3.1c-songtest` | 2 | `559298d8` | 2 issues: `exec_gate.py` never used the check that both channels have the same time; `S2_17`'s check passes damage in mid-song | 2 issues: the same `S2_17` gap, whose starves, late writes and CD errors are not judged either; a lag of 9 ms passed, not 7 | No | All fixed, and B's two notes (the wraps of `S2_0B`, the script's new name) |
| `M3.1c-songtest` | 3 | `de96d6bf` | 1 issue: one channel lost for seconds passes as an effect | None | No | One rule for every song: as many differences as effects, none over 0.6 s; `S2_17` held to −40 dB too |
| `M3.1c-songtest` | 4 | `617d790b` | 1 issue: sound lost for good after the last seam passes as the song's end | 1 issue: no test that `exec_gate.py` uses the shared rule | No | Silence within 7 s of the last seam fails where the song sounds; the test added |
| `M3.1c-songtest` | 5 | `0cc10868` | none | 1 issue: two unit tests of the emulator's start run on real seconds and fail on a busy machine | No | They run on a clock of their own now; one for the time limit added |
| `M3.1c-songtest` | 6 | `b84d632d` | 1 issue: the test that a silent emulator is ended passes when it is not | 1 issue: the start tests still fail now and then under load | No | The first has a time limit; the fake's shell runs no command that can swallow the interrupt |
| `M3.1c-songtest` | 7 | `dc39a5c9` | none | none | Yes | |
| `M3.1c-songtest` | 8 | `dc39a5c9` | none | none | Yes | gate passed: rounds 7 and 8 clean, on the final files |
| `M3.2c` | 1 | `4e4e14aa` | 2 issues: no random game is cut from a Japanese recording; those without held life leave the recording early | 4 issues: the first of A's; the "not reached" list is not complete; the commands share one folder; the card's idle case is not run | No | `d7447b70` cuts them from the Japanese recordings, adds the idle fault and a coverage option; all runs repeated, the record corrected |
| `M1.1` | 1 | `176cdf32` (branch `m11-gallery`) | 2 issues: a JPEG with a rotation tag stops the build; misplaced files and an absent art folder are ignored | 4 issues: BMP row padding and `spak.build`'s default have no test; the docstring's read recipe fails; the manifest estimate's pack counts | No | All fixed at `c876158a` |
| `M1.1` | 2 | `c876158a` (branch `m11-gallery`) | none | none | Yes | |
| `M1.1` | 3 | `eaaed086` (branch `m11-gallery`) | none | none | Yes | |
| `M1.1` | 4 | `eaaed086` (branch `m11-gallery`) | none | none | Yes | gate passed: rounds 2, 3 and 4 clean, on the final files; to be merged after `M3.2c`, whose reports name the sources it changes |
| `M3.2c` | 2 | `df6f7eae` | 1 issue: the idle-pad fault unplugs the pad, so its rejection does not show that a let-go button is caught | 3 issues in the record's new text: `$0014F2` did run; what `$018A50` and `$018A90` are; what the first line says with `COVERAGE` | No | The fault lets the buttons go; the text corrected and its other rows read again |
| `M3.2c` | 3 | `3df17c62` | none | none | Yes | |
| `M3.2c` | 4 | `3df17c62` | none | none | Yes | |
| `M3.2c` | 5 | `3df17c62` | none | none | Yes | gate passed: rounds 3, 4 and 5 clean, on the final files |
| `M3.3-sounddriver` | 1 | `2d30ec86` (branch `m33-sounddriver`) | none | 5 issues, none in the driver: requests in a fade are lost, not kept; pairs that do not overlap; long songs' late parts never under effects; eight distinct faults, not ten; stale hash and commit | No | |
| `M3.3-sounddriver` | 2 | `6c7cb41d` (branch) | none | none | Yes | |
| `M3.3-sounddriver` | 3 | `6c7cb41d` (branch) | none | none | Yes | |
| `M3.3-slice` | 1 | `621edeeb` (branch `m33-slice`) | 2 issues: an empty port 2 read as a pad; a pause lost while the music starts | 3 issues in the record: the two-player run's late frames, no `V1`/`V6` result, two conditions of the runs not stated | No | All fixed; the 14 checkpoints repeated |
| `M3.3-sounddriver` | 4 | `6c7cb41d` (branch) | none | 1 issue in the record: the code size on the SH-2 cannot be repeated (7,694 bytes, not 7,710) | No | Measured again and corrected at `b9282eef`, with two notes of round 3; no code changed |
| `M3.3-sounddriver` | 5 | `b9282eef` (branch) | none | none | Yes | |
| `M3.3-sounddriver` | 6 | `b9282eef` (branch) | none | none | Yes | gate passed: rounds 2, 3, 5 and 6 clean, 5 and 6 on the final files |
| `M3.3-slice` | 2 | `739557b7` (branch) | none | none | Yes | |
| `M1.2` | 1 | `7c404d72` (branch `m12-shelf`) | 3 issues: the score table swaps Axel and Max; stage 9 for a finished game; a box frozen in its turn after a failed launch | 6 issues: the frame figure leaves out the list's work; gate and model rules no test holds; a commit on no branch; `STAGE 1` does the same as `TITLE`; no `V1`/`V8` result | No | All fixed; the games' programs stay those of `main` |
| `M3.3-slice` | 3 | `739557b7` (branch) | 1 issue: the character profiles in `attract` are cut off (128-cell planes), and the record does not say so | 1 issue: the cause and owner of most late screen-change frames | No | Both in the record; the fault itself is `M3.3-video`'s |
| `M3.3-slice` | 4 | `1e7242af` (branch) | 1 issue: the late-frame table gives the `INTBACK` wait after a late commit (D-111) to other causes | 1 issue, the same table: 79% of a frame unexplained in 11676 | No | Every late frame measured with and without the wait |
| `M3.3-slice` | 5 | `a1d3adc8` (branch) | none | none | Yes | |
| `M3.3-slice` | 6 | `a1d3adc8` (branch) | none | none | Yes | gate passed: rounds 2, 5 and 6 clean, 5 and 6 on the final files |
| `M1.2` | 2 | `76baff04` (branch) | 2: the record said *Bare Knuckle* starts the USA game, and that Europe has Sammy | 3: Europe's Sammy again; no test tied the card's words to their values; the record's base commit was out of date | No | All fixed; no source changed |
| `M1.2` | 3 | `5e757d19` (branch) | none | 2: the record misread the end of *SoR1*'s run; the card was tested almost only for *SoR2* | No | All fixed, with a sweep of 431 breaks over the menu code; no source changed |
| `M1.2` | 4 | `8ccae5ae` (branch) | none | 2: the record called breaks harmless that a player would see; the pack folders' fix had no test | No | All fixed, with a wider sweep (704) read break by break; no source changed |
| `M1.2` | 5 | `3012b9ac` (branch) | none | 1: nothing tested that JUMP and SPECIAL need a button, so the record's sweep claimed too much | No | Fixed; the manifest reader and the playable rules swept too; no source changed |
| `M1.2` | 6 | `32fb7a82` (branch) | none | none | Yes | |
| `M1.2` | 7 | `32fb7a82` (branch) | none | 2: no full suite since the branch moved; a commit name that is not on the branch | No | Fixed: 738 tests pass; a comment's number corrected, all six programs the same files |
| `M1.2` | 8 | `5dd605fb` (branch) | 1: the comment's change was described but not in the commit | 1: the same | No | Committed; built again after the edit, all six programs the same files |
| `M3.3-load` | 1 | `b9b5616d` (branch) | 2: an unreadable `SFX.PAK` or listing is given the wrong reason on the fault screen; the record names a change this task did not make | 5: the record leaves out the late frames' total (426), the tick after each stage start and tick 915; two figures without a source | No | Fixed: right reasons; every late frame of two whole games listed by a check build (433 and 1,097) |
| `M1.2` | 9 | `87f5a55a` (branch) | none | none | Yes | |
| `M1.2` | 10 | `87f5a55a` (branch) | none | none | Yes | gate passed: rounds 6, 9 and 10 clean, 9 and 10 on the final files |
| `M3.3-load` | 2 | `ca3fd0b4` (branch) | 1: the record quotes the wrong text for an unreadable listing | 2: the same; tick 177,228 is late without its logic too | No | Fixed; the late table now also holds its size |
| `M3.3-load` | 3 | `be8c59fd` (branch) | none | 1: the final build has 1,152 late frames with two players, outside the spread the record gives | No | Fixed in the record |
| `M1.3-sound` | 1 | `0df130e2` (branch) | 3: the gate passes with every Synthesized song silent; a song's starves vanish from the totals after `Y`; a damaged `SNDROOM.PAK` and `Y` show a silent song as playing | 4: the same gate; two asserts that prove nothing; the 51-minute figure cannot be repeated; one title's stated evidence is wrong | No | Fixed; the longest frame of 51 minutes is now 1,235, was 1,495 |
| `M3.3-load` | 4 | `81e60843` (branch) | none | none | Yes | |
| `M3.3-load` | 5 | `81e60843` (branch) | none | none | Yes | reviewer B: whole `1p-axel` at the final code, PASS, 440 late |
| `M3.3-load` | 6 | `81e60843` (branch) | 1: the record gives the wrong limit for names in a directory (128; it is 191) | none | No | Fixed in the record |
| `M3.3-load` | 7 | `766ad8e7` (branch) | 1: a sentence on the two-player run with the cart is out of date | none | No | Fixed in the record |
| `M3.3-load` | 8 | `ee2cf043` (branch) | 1: two ticks at the story's end are said to unpack tiles; they clear the planes | none | No | Fixed in the record; the speed-up is on `M3.3-video`'s list |
| `M3.3-load` | 9 | `590f5078` (branch) | none | none | Yes | the whole record compared sentence by sentence |
| `M3.3-load` | 10 | `590f5078` (branch) | none | none | Yes | gate passed: rounds 4, 5, 9 and 10 clean, 9 and 10 on the final files |
| `M1.3-sound` | 2 | `973d3309` (branch) | none | 1: the 51-minute run cannot be built as written (needs `SOR2_SLICE=0`) | No | Fixed; branch moved onto `main` with `M3.3-load` |
| `M1.3-sound` | 3 | `72a54ea9` (branch) | none | 1: the record names commits by hashes that the move onto `main` changed | No | Fixed: named by title |
| `M1.3-sound` | 4 | `f3b9b4b0` (branch) | none | 3: "the third rule" points at another rule; D-147 disagrees with the record; what `M3.3-audio` must add is incomplete | No | Fixed in the documents; a title may have 29 bytes, was 35 |
| `M1.3-sound` | 5 | `95852a11` (branch) | 2: the `room` run does not leave over a playing song; the room also writes its evidence in Low WRAM | 1: no test guards the 29-byte title limit | No | Fixed |
| `M1.3-sound` | 6 | `32f23c7a` (branch) | none | none | Yes | the damaged disc and `room-loop` with its audio repeated by the reviewers |
| `M1.3-sound` | 7 | `32f23c7a` (branch) | none | none | Yes | the search counts and the last four songs of the long run repeated |
| `M1.3-sound` | 8 | `32f23c7a` (branch) | none | 1: no test sees that Stop silences the Synthesized driver (it does) | No | Fixed in the two C tests, with six more gaps found by deleting each line |
| `M1.3-sound` | 9 | `26143cae` (branch) | none | none | Yes | both repeated the deletion sweep with scripts of their own |
| `M1.3-sound` | 10 | `26143cae` (branch) | none | 1: no test sees a wrong file name for a later song when the catalogue is missing | No | Fixed; the two test files widened (232 one-operator changes: 12 survive, all file guards) |
| `M1.3-sound` | 11 | `7c889916` (branch) | 1: the gate's test does not try 11 of its figures | none | No | Fixed, with the notes of both reviewers |
| `M3.3-video` | 1 | `81127942` (branch) | 3: a DMA running past the scroll table leaves stale tiles; two wrong figures (D-148, a comment) | 4: `Original` has late frames in play and was not timed; D-148's cause; the lit-write audit misses two kinds of DMA; the check does not show dropped lists | No | |
| `M1.3-sound` | 12 | `9362b1fe` (branch) | none | none | Yes | |
| `M1.3-sound` | 13 | `9362b1fe` (branch) | none | none | Yes | Gate passed: rounds 6, 7, 9, 12 and 13 clean, the last two in a row |
| `M3.3-user` | 1 | `1f4ad5ca` (branch) | 1: finishing the game with a top-ten score loses the saved table at the next boot | 3: B+C also calls the police; "Programs" of an older base; the host test misses six faults | No | |
| `M3.3-video` | 2 | `9e02083a` (branch) | 1: with planes 32 by 128 a changed cell is drawn into the window's map | 2: the random test misses two faults that change the picture; two figures of the record | No | Fixed, with the notes of both reviewers |
| `M3.3-user` | 2 | `f6ef2b55` (branch) | none | 1: "none is in play" is wrong for the attract routes, two late dark ticks in mode `$16` | No | Fixed, with a test for the note on a Start while the pause byte is set |
| `M3.3-user` | 3 | `a8a5a584` (branch) | none | 1: three sentences of the record that new rows had made wrong | No | Fixed |
| `M3.3-user` | 4 | `87803bc5` (branch) | none | none | **Yes** | One sentence made clearer after it (which run left the Backup RAM) |
| `M3.3-user` | 5 | `d179e7f3` (branch) | none | 1: no host test sees a Japanese game write into the USA edition's scores or stages (it does not) | No | Fixed, with a test for both editions |
| `M3.3-audio` | 1 | `17d6741d` (branch) | 5: wrong letters in the pause menu; the starve count forgets earlier songs; the Sound Room never cuts drums; a fade while a stream starts; a stop in the driver never shows the halt screen | 6: the recording check misses holes, noise and a missing channel; the audio gate was not run; tests miss eight faults; a missing song passes the slice check | No | A's fixed; B's in work |
| `M3.3-user` | 6 | `b8a92313` (branch) | 1: five more faults that the host test does not see | 2: Left or Right on RESUME has no test; no run shows that the menu's profile and port 2's own reach the game (they do) | No | Fixed: tests, and a route with two profiles |
| `M3.3-user` | 7 | `46b8929b` (branch) | none | none | **Yes** | |
| `M3.3-user` | 8 | `46b8929b` (branch) | none | none | **Yes** | Gate passed: rounds 4, 7 and 8 clean, the last two on the same, final files. Merged after `M3.3-video`, which it is built on |
| `M3.3-video` | 3 | `41037259` (branch) | none | 1: the record gives the route `score` to the last renderer commit, but it ran on the one before | No | The route run again; the pictures now also check that nothing on the screen is drawn over |
| `M3.3-video` | 4 | `b3d0e50b` (branch) | none | none | **Yes** | First clean round |
| `M3.3-video` | 5 | `ff2f094a` (branch) | none | none | **Yes** | The code changed since round 4: the display is off for a commit longer than a VBlank, and every game was run again |
| `M3.3-video` | 6 | `ff2f094a` (branch) | none | none | **Yes** | Gate passed: rounds 4, 5 and 6 clean, the last two on the same, final files |
| `M3.3-audio` | 2 | `e9e7d4c7` (branch) | 1: a held chord sounds on when the player leaves the game | 2: the recording check does not judge a song's level or balance; no test plants a fault inside a fade | No | Fixed on the branch |
| `M3.3-audio` | 3 | `40dd633a` (branch) | none | 1: the test of the sound's end does not see a flush before the writes | No | Fixed on the branch |
| `M3.3-audio` | 4 | `7000227b` (branch) | none | none | Yes | |
| `M3.3-audio` | 5 | `7000227b` (branch) | 1: a VBlank inside a read of the timer can end a wait for the sound CPU early | 2: four of the driver's addresses are judged by no check; two faults that a sweep missed | No | Fixed on the branch |
| `M3.3-audio` | 6 | `e9e8adbd` (branch) | 1: the record gives three stage loads to the wrong mode | 3: the same; no check sees FM channel 4 lost over a stream; none sees the timer read without its mask | No | Fixed on the branch, tests and record only |
| `M3.3-audio` | 7 | `854f658e` (branch) | 0 | 3: no run chose Synthesized on the launch card and no check judged the mode; none judged the live effects' waveform; none judged the pause menu's letters | No | Fixed on the branch: tests, one check, record |
| `M3.3-audio` | 8 | `957a8e7b` (branch) | 0 | 2: no test starts a mode over the other mode's state; none judges the white noise's contents | No | Fixed on the branch: tests and record |
| `M3.3-audio` | 9 | `9be0fbac` (branch) | 0 | 0 | Yes | |
| `M3.3-audio` | 10 | `9be0fbac` (branch) | 0 | 0 | Yes | Done: rounds 4, 9 and 10 clean |
| `M3.3-emulator` | 1 | `6d2f3961` (branch) | 4: the gate of both games' saves passed crossed or damaged saves; the console form asked for a loop that Round 1 is too short for, and never put the settings back; the site's build command failed | 12: the Sound Room loop was *SoR2*'s; overruns not told; the pad delay not measured in play; no test of the new default; seven wrong or missing statements; no commands | No | Being fixed on the branch |
| `M4.1b-editions` | 1 | `b11f8a93` (branch) | 8: false entry points and what they hid; tables listed as code; a crossed pair; "same" without the tables' content; five rules without a test | 5: four wrong statements in the record; rules without a test | No | Being fixed on the branch |
| `M4.1a-ref` | 1 | `1296bb03` (branch) | 4: two wrong statements about the sound queue and the branch flags; nine addresses inside operands; seven broken rules that no test caught | 8: runs claimed without a probe; a fault in one Japanese scene not told; four wrong statements; Japanese addresses missing | No | Being fixed on the branch |
| `M4.1a-ref` | 2 | `1d8fbc59` (branch) | 1: scene 9 is the opening of an ordinary game, not the battle | 3: six characters for five; Europe's speeds are not all times 6/5; claims without a probe not marked | No | Being fixed on the branch |
| `M3.3-emulator` | 2 | `612acb66` (branch) | 1: the gate of both games' saves missed crossed or cut score tables | 3: the size of two counted overruns not told; the same gate; commands missing | No | Fixed on the branch |
| `M3.3-emulator` | 3 | `202b226e` (branch) | 0 | 3: one overrun is 10 lines, not 5; one command with the wrong route; two old statements about *SoR1* on the site | No | Fixed on the branch, with a sweep of the site |
| `M3.3-emulator` | 4 | `b8ae14a3` (branch) | 0 | 4: *SoR1*'s old status and "zero CD reads" on the site; one overrun without its figure; the range of late ticks | No | Fixed on the branch |
| `M4.1a-ref` | 3 | `ebec749a` (branch) | 0 | 3: 35 sections run, not 33; the opening scene only on a start at stage 0; three labels older than the probes | No | Being fixed |
| `M4.1b-editions` | 2 | `d98489ac` (branch) | 2: small data tables listed as code; tables named by a base inside code not compared | 3: one of Europe's tables misread; an old sum; commits that no branch holds | No | Being fixed |
| `M3.3-emulator` | 5 | `6317d268` (branch) | 1: two overrun figures from runs before the last change of the programs | 0 | No | Both run again on the final programs: 4 and 10 lines |
| `M3.3-emulator` | 6 | `9210b182` (branch) | 1: "Not checked" did not know the new run of `Original` with Synthesized | 1: the same | No | Fixed on the branch |
| `M4.1a-ref` | 4 | `fbaf0020` (branch) | 1: the stage select by its menu marked as run for all three, with a probe that does not use the menu | 0 | No | Being fixed (the statement itself holds) |
| `M3.3-emulator` | 7 | `d3691118` (branch) | 0 | 0 | Yes | |
| `M4.1a-ref` | 5 | `85deffa2` (branch) | 1: player state `$58` is also the return after a lost life | 2: the countdown without its Japanese addresses; a figure that did not say how it was taken | No | Being fixed |
| `M3.3-emulator` | 8 | `d3691118` (branch) | 0 (built the disc again: the kit's, byte for byte) | 0 (ran both games on one save again: the same) | Yes | |
| `M3.3-emulator` | 9 | `d3691118` (branch) | 0 (20 planted faults; none lets a wrong kit through) | 1: the console form opens the lid at a stage change, where *SoR1* reads no data | No | Fixed on the branch; the kit's forms made again, its image unchanged |
| `M3.3-emulator` | 10 | `c99fab1d` (branch) | 0 | 0 | Yes | |
| `M3.3-emulator` | 11 | `c99fab1d` (branch) | 0 | 0 | Yes | Done: 4 clean rounds, the last two in a row; merged |
| `M4.1b-editions` | 3 | `b3de6ef5` (branch) | 1: 56 bytes of Japanese code also counted as data | 1: the size of one Japanese routine is the old one | No | Being fixed |
| `M4.1a-ref` | 6 | `5b4ccf92` (branch) | 0 | 0 | Yes | Both reviewers' notes mended after it (wording, `others.sh`) |
| `M4.1b-editions` | 4 | `264bb06a` (branch) | 1: the record names the commit before the one its figures come from | 1: the same | No | Fixed on the branch |
| `M4.1b-editions` | 5 | `dfd7000e` (branch) | 0 | 2: the 409,600 B limit on the image left out of the recommendations; loading one edition's own code not weighed | No | Being fixed |
| `M4.1a-ref` | 7 | `97ff9802` (branch) | 1: the map does not say when an enemy is out, and its life misleads | 3: mode `$34` is not only a game over; the 68000 plays the music, against D-062; limits missing from "Not done" | No | Being fixed |
| `M4.1b-editions` | 6 | `f87d720f` (branch) | 3: a fourth place holds the image limit; the 508 KiB case; an address in a table row | 2: the same fourth place; what a program for each edition saves | No | Being fixed |
| `M4.1b-editions` | 7 | `4ffb17c0` (branch) | 1: mode `$34` is the score ranking, not "game over" | 0 | No | Being fixed |
| `M4.1b-editions` | 8 | `fb085346` (branch) | 0 | 1: the record does not say that the pictures behind the mode names were made by hand, nor that one name is from code | No | Being fixed |
| `M4.1a-ref` | 8 | `e386ce92` (branch) | 1: the rule for enemies stalls a bot on those that wait behind the wall | 2: two documents still give the Z80 the music; the driver's cost missing from the limits | No | Being fixed |
| `M4.1b-editions` | 9 | `c06367e3` (branch) | 0 | 1: two details with no source named (the 1,268 *SoR2* instructions; the two readers of code as data) | No | Being fixed |
| `M4.1b-editions` | 10 | `a2c9f290` (branch) | 0 | 0 | Yes (1st) | — |
| `M4.1b-editions` | 11 | `1f8a8037` (branch) | 2: gaps in the tests: *SoR1*'s and *SoR2*'s rules in `callgraph.py`; two rules of `editions.py` | 2: padding counted as data; four rows of section 3 leave out differences | No | Being fixed |
| `M4.1b-editions` | 12 | `a3fe302b` (branch) | 3: old figures in two places; runs of `$FF` that the game reads called padding | 2: the same old figures | No | Being fixed |
| `M4.1a-ref` | 9 | `05a1cc1c` (branch) | 2: the trap in 6.4 is C while holding, not a throw; a state table entry wrong behind a jump table | 3: Japan's code differs for one enemy; life falling in states said to be safe; the throw has no probe | No | Being fixed |
| `M4.1b-editions` | 13 | `7a44ab6b` (branch) | 0 | 1: the claim on padding leaves out that the runs have no Z80, so sample reads are not seen | No | Being fixed, with a question of mine on the sound driver, which stalls in these runs |
| `M4.1a-ref` | 10 | `52f078f1` (branch) | 1: other kinds break a hold too; what sets kind `$4A` apart is a test that it lacks | 0 | No | Being fixed |
| `M4.1a-ref` | 11 | `521be97f` (branch) | 0 | 1: an unexplained case is not among the open points | No | Fixed on the branch |
| `M4.1b-editions` | 14 | `97c8c4db` (branch) | 0 | 1: that Japan has samples of its own is not said where the packs are planned | No | Fixed on the branch |
| `M4.1b-editions` | 15 | `62cea12a` (branch) | 0 | 0 | Yes (2nd) | — |
| `M4.1a-ref` | 12 | `f971f23e` (branch) | 1: no test covers the new switches of `run_mdrt` and `bot_server` | 1: the music numbers are wrong by edition | No | Being fixed |
| `M4.1b-editions` | 16 | `62cea12a` (branch) | 0 | 0 | Yes (3rd, 2nd in a row) | Done |
| `M4.1a-ref` | 13 | `eba873e2` (branch) | 0 | 2: another pad called a Sega Mouse; three of Europe's 162 bytes not listed | No | Fixed on the branch |
| `M4.1a-ref` | 14 | `b92c2ef6` (branch) | 0 | 0 | Yes (2nd, 1st in a row) | Two notes on the words around the continues in the `M4.1b` record, not counted, kept for after the gate |
| `M4.1a-ref` | 15 | `b92c2ef6` (branch) | 2: an effect on the wrong PSG channel; the star scores | 0 | No | Fixed on the branch, with five of the same kind the author found |
| `M4.1a-ref` | 16 | `4ab12128` (branch) | 1: the last life takes all the stars, not one | 2: three songs use the PSG tones later than the probe ran; request 1 fades the music, it does not stop it | No | Sent to the author |
| `M4.1a-ref` | 17 | `88fb85e3` (branch) | 1: a refused `$2xx` answers 0, not -1 | 2: `$320` left out of the effects; a fade figure true only early in the song | No | Sent to the author; the driver's inner behaviour moved to a list for `M4.1d-sound` |
| `M4.1a-ref` | 18 | `5ae020eb` (branch) | 1: examples of where the game stops or fades its music read as the whole list | 1: the same | No | Fixed on the branch |
| `M4.1a-ref` | 19 | `b1ea8cdc` (branch) | 1: the choice of way in 4.0 holds for one player only | 0 | No | Fixed on the branch, with a section on two players |
| `M4.1a-ref` | 20 | `562976bf` (branch) | 1: 5.0 is not free of every refusal of a continue | 3: the same; what the end of a section waits for; the arguments of two probes | No | Fixed on the branch |
| `M4.1a-ref` | 21 | `1ead33d2` (branch) | 2: the end of a section in 3.1; four sections that do not use the walk | 3: the same two; places measured from the wrong picture edge | No | Sent to the author |
| `M4.1a-ref` | 22 | `454753a2` (branch) | 0 | 0 | Yes (3rd, 1st in a row) | Nothing changed |
| `M4.1a-ref` | 23 | `454753a2` (branch) | 1: a test named that round 12 replaced | 1: the same | No | Fixed on the branch |
| `M4.1a-ref` | 24 | `53b13d2b` (branch) | 1: typing initials (state `$62`) after the last life left out | 0 | No | Sent to the author |
| `M4.1a-ref` | 25 | `de4d2c85` (branch) | 2: when initials come after a continue or a refused one | 1: the state tables differ by character | No | One fixed; two sent to the author, with the word to narrow rules to what was run |
| `M4.1a-ref` | 26 | `c05a14bd` (branch) | 0, but a note that was an issue: the condition for a loss left out player 1 | 0 | No (counted as an issue by the lead) | Fixed on the branch, with the other notes |
| `M4.1a-ref` | 27 | `eabe5909` (branch) | 0 | 1: a rule on choosing a character to continue is not Japan's | No | Fixed; every pair of USA and Japan addresses in the record is compared before round 28 |
| `M4.1a-ref` | 28 | `4742b6a2` (branch) | 1: 7.3 does not end with the initials in Japan, and 6.4 does in the USA and Europe | 1: the same line | No | Fixed on the branch |
| `M4.1a-ref` | 29 | `ee954b70` (branch) | 0, but a note with a wrong figure (457 frames, not 460) | 1: the initials also come at the early end after 4.7 | No | Fixed; `claims.py early_end` added, which shows them at option 4 only |
| `M4.1a-ref` | 30 | `9c61fbce` (branch) | 0 | 0 | Yes | First of the two in a row (4 clean in total); round 31 on the same files |
| `M4.1a-ref` | 31 | `9c61fbce` (branch) | 2: the runners' README left out *SoR3*; the driver's load in the execution plan was not Europe's | 1: Japan's screen says "ROUND n START" | No | Fixed on the branch, with the notes |
| `M4.1a-ref` | 32 | `fde58612` (branch) | 2: two more of Japan's words ("ROUND 5", "OPTION") | 2: tracks of three songs end while the rest loop; "ROUND 5" too | No | Fixed on the branch; `claims.py channels` names those tracks |
| `M4.1a-ref` | 33 | `92ff44ca` (branch) | 0 | 0 | Yes | First of the two in a row (5 clean in total); round 34 on the same files |
| `M4.1a-ref` | 34 | `92ff44ca` (branch) | 2: the execution plan's M4 cards used old cartridge file names and called the wrong stages branches | 0 | No | Fixed on the branch |
| `M4.1a-ref` | 35 | `308e48ed` (branch) | 1: two of the Z80's three sample registers are on the first port, not the second | 1: the plans asked for four endings in Japan, which has three | No | Fixed on the branch |
| `M3.3-cdread` (the disc reads after the console's failure, EXP-0102) | 1 | `58f7db5f` (branch) | 8: the error text lost the refused answer and the first fault, and was missing on three screens; a retry without the range let late sectors in; a flag that never comes failed every read; the sign-off gave no waiting time; two bench builds; two statements | 9: Mednafen's block is busy too; the photo shows only the root read; the argument for the cause; the repeat count left out; three wide statements; the recovery and the new failure paths had no test | No | Fixed on the branch |
| `M4.1a-ref` | 36 | `6dca6b0f` (branch) | 0 | 1: "state 8 is out" is false for kind `$4A` of 6.4, which gets up again | No | Fixed on the branch |
| `M3.3-cdread` | 2 | `1ee00a6c` (branch) | 4: the covers' message hid the launch's fault; a silent pack read under music never counted; a refused music read held each frame half a second; a stale note | 4: the same hidden fault; "every screen" untrue; a song's start gives up; a log line | No | Fixed on the branch |
| `M3.3-cdread` | 3 | `984fb871` (branch) | 2: a CD block that is only busy stopped a song or failed a pack; a song's failed read shows no fault | 2: the Sound Room could blame the disc for a damaged bank; how long a command is sent again | No | Fixed on the branch |
| `M3.3-cdread` | 4 | `e0506a01` (branch) | 1: a late answer to the taking of a sector lost it, and the music with it | 0 | No | Fixed on the branch |
| `M3.3-cdread` | 5 | `6403b71b` (branch) | 0 | 0 | Yes (1 in total) | |
| `M4.1a-ref` | 37 | `571a62e9` (branch) | 2: state 8 is not the end of kinds `$40`, `$32` and `$38` either; a figure (72, 77) | 2: boss sections do not wait for empty slots; a figure (685, 687) | No | Fixed on the branch |
| `M4.1a-ref` | 38 | `329e584c` (branch) | 5: which bosses end a section with slots used; kind `$42` in 0.2; an address; a run's condition; a probe that could crash on a freed ROM | 1: the same bosses | No | Fixed on the branch |
| `M4.1a-ref` | 39 | `c8feaaea` (branch) | 1: a figure of kind `$42` in 0.2 (304, 308) | 0 | No | Fixed on the branch |
| `M4.1a-ref` | 40 | `0fb79312` (branch) | 0 | 0 | Yes (6 in all, 1 in a row) | |
| `M4.1a-ref` | 41 | `0fb79312` (branch) | 0 | 1: when kind `$4A`'s slot comes free with a score | No | Fixed on the branch |
| `M4.1a-ref` | 42 | `d9651310` (branch) | 2: the same line, its figures for Japan and for a score without initials | 1: the same line | No | Fixed on the branch |
| `M4.1a-ref` | 43 | `490d1e3f` (branch) | 0 | 0 | Yes (7 in all, 1 in a row) | |
| `M4.1a-ref` | 44 | `490d1e3f` (branch) | 0 | 0 | Yes (8 in all, 2 in a row) | **Done**; rebased onto main without a change to its files |
| `M3.3-console` | 1 | `c5edb446` (branch) | 4: D-155's figure, *SoR1*'s dropped list not recorded, a code comment on CPU slots, where the line was seen | 7: two of the same; a stale open question, D-157's name reads, two figures of the all-sounds study, the first kit called present | No | Records corrected on the branch; the comment follows once the builds end |
| `M3.3-console` | 2 | `73e222d7` (branch) | 0 | 0 | Yes (1 in all, 1 in a row) | |
| `M3.3-console` | 3 | `73e222d7` (branch) | 1: when the shelf cannot be read after play, its error screen is not visible | 6: stale statements (EXP-0102, the M2.3 kit, a path), two gaps in the console checks | No | Being fixed on the branch |
| `M4.1d-sound` | 1 | `9dba445b` (branch) | 7: request 0 and a fade during an effect, rests, the samples' commands, the Z80's command byte, a comment, a weak test | 1: `S3_19` repeats a silent first pass | No | With the author |
| `M4.1d-sound` | 2 | `96e88043` (branch) | 4: a stale tool is used again, the drum notes' second byte, `$119`'s start, two gaps in the test | 2: `$119`'s start, a probe that did not run all that the record says | No | With the author |
| `M4.1d-sound` | 3 | `804e6f43` (branch) | 1: only one of three places that ask for `$11A` is named | 1: `S3_19` starts inside its first notes, with a click | No | With the author |
| `M3.3-console` | 4 | `aa648841` (branch) | 3: notes that name an older kit | 5: the same, and two notes that the kits made stale | No | Fixed on the branch |
| `M4.1d-sound` | 4 | `ea90393c` (branch) | 1: the emulator probe fails on `$4xx` effects | 0 | No | Fixed on the branch |
| `M3.3-console` | 5 | `e1cff285` (branch) | 0 | 5: states in older records that these results made stale | No | Fixed on the branch |
| `M3.3-console` | 6 | `0b55a90c` (branch) | 1: the matrix limits the Sound Room's Synthesized to *SoR2* | 1: the same | No | Fixed on the branch |
| `M4.1d-sound` | 5 | `04d5ab7b` (branch) | 0 | 0 | Yes (1) | |
| `M3.3-console` | 7 | `ae2b964d` (branch) | 0 | 1: the matrix understates Europe at 50 Hz (text of 2026-12-12) | No | Fixed on the branch |
| `M4.1d-sound` | 6 | `04d5ab7b` (branch) | 1: the log tool asks for a song at the one moment that loses its first instruments; six songs, two called silent | 0 | No | With the author |
| `M3.3-console` | 8 | `dd5e70a6` (branch) | 0 | 1: D-155 doubles the dropped lists Colin accepted for *SoR2* (4 to 8), D-137 does not say so; two modes not measured | No | Measuring, then the record |
| `M3.3-console` | 9 | `0b620a98` (branch) | 1: the open entry on *SoR2*'s dropped lists kept the old figures | 2: Original had 163 the day before, not about 270; the cause of the rise is not separated | No | Measuring each change by itself |
| `M4.1c-routes` | 1 | `89bc3496` (branch) | 8: byte count of what did not run, the options routes miss the stage select, X never pressed, wording | 11: the same two, `+$DF` in Japan, the pillar's countdown, the split by stage missing, others | No | With the author; all 22 scripts replay |
| `M4.1d-sound` | 7 | `6b1f7a6a` (branch) | 0 | 0 | Yes (2 in all, 1 in a row) | |
| `M4.1d-sound` | 8 | `6b1f7a6a` (branch) | 1: `S3_0B` lacks three notes that sound with the song before's instruments | 3: a drum clears the running effect's flags, tones go on in mid-note after a pause, special mode stays on in two songs | No | With the author |
| `M4.1c-routes` | 2 | `206b8017` (branch) | 2: the skip rule for one player is reversed; a wrong variable's name | 2: the closed line of 5.0 is slanted; Japan's further life bars left out | No | With the author |
| `M3.3-console` | 10 | `4b52dc5a` (branch) | 1: the cause of the dropped lists is shown for Original only | 0 | No | Fixed on the branch |
| `M3.3-console` | 11 | `b21e894c` (branch) | 0 | 0 | Yes (2 in all, 1 in a row) | |
| `M3.3-console` | 12 | `b21e894c` (branch) | 0 | 0 | Yes (3 in all, 2 in a row) | **Done**; merged with main, 913 tests passed |
| `M4.1d-sound` | 9 | `28a63be6` (branch) | 1: `S3_15` equals the game in 2 of 109 requests, not 75 | 2: the same; one command's byte the wrong way round | No | With the author |
| `M4.1c-routes` | 3 | `4b56d21a` (branch) | 3: D-160 claims too much; a bound off by one; rules marked as run that `rules.py` does not test | 1: D-160, the same | No | With the author |
| `M4.1c-routes` | 4 | `cf53adf2` (branch) | 1: the hold at a section's end is eleven frame waits, not ten | 0 | No | With the author |
| `M4.1d-sound` | 10 | `fb4b9ac2` (branch) | 0 | 1: most resting tones stay silent in a fade | No | Fixed on the branch |
| `M4.1c-routes` | 5 | `1873350b` (branch) | 0 | 0 | Yes (1 in all) | A's lead on doors 7 to 9 added to the open questions |
| `M4.1d-sound` | 11 | `84f0d673` (branch) | 1: a fade step does not write a tone that has a note | 1: the same, and it adds an eighth of the fade | No | Fixed on the branch |
| `M4.1d-sound` | 12 | `296c7735` (branch) | 0 | 0 | Yes (3 in all, 1 in a row) | |
| `M4.1c-routes` | 6 | `4d1e1c34` (branch) | 0 | 0 | Yes (2 in all, 1 in a row) | |
| `M4.1d-sound` | 13 | `296c7735` (branch) | 0 | 0 | Yes (4 in all, 2 in a row) | **Done**; to be merged with main |
| `M4.1c-routes` | 7 | `4d1e1c34` (branch) | 0 | 0 | Yes (3 in all, 2 in a row) | **Done**; to be merged with main |
| `M4.1e-budget` | 1 | `23eba3f0` (branch) | 5: kinds not recorded outside play; the layout lacks what kinds 36 and 48 are; D-161 leaves out a condition | 11: 11 KB of hit boxes missing from the tables; the headline is not the recommended layout; an animation dropped | No | With the author |
| `M4.1e-budget` | 2 | `fd59c319` (branch) | 6: the coverage check passes wrong attributions; option D's list loses art where packs overlap; a screen in no pack | 4: the decisions for Colin do not stand alone; options A and B lack the index | No | With the author |
| `M4.1e-budget` | 3 | `4a3fe5eb` (branch) | 2: a lost program table passes the checks; the span list's text leaves out the streams | 1: decision 1 puts its "no" worse than it is | No | With the author |
| `M4.1e-budget` | 4 | `331a0130` (branch) | none | 1: a "no" to the memory plan does not always need the loader | No | Text mended in `b7225fee` (branch) |
| `M4.1e-budget` | 5 | `b7225fee` (branch) | 3, in what the packer gets: three maps in 6.0 and 7.0 need another unpacker; the span format is not said; streams and plain data need two packs | 1: the opening calls two recommendations necessities (mended in `c980c383`) | No | With the author |
| `M4.1e-budget` | 6 | `8bcee832` (branch) | 1: what only 6.0 and 7.0 hold is in no list once they are left out | 1: a search cost in `known_unknowns.md` on its old basis | No | With the author |
| `M4.1e-budget` | 7 | `cfddb63e` (branch) | 1: program code that 6.0 and 7.0 read as data is in neither list (mended in `028db05a`) | none | No | Text mended |
| `M4.1e-budget` | 8 | `028db05a` (branch) | none | none | Yes (1) | First clean round |
| `M4.1e-budget` | 9 | `028db05a` (branch) | 2: a failed run is dropped without a word; the command needs its folder to exist | 1: the same command | No | With the author; figures unchanged by a new recording |
| `M4.1e-budget` | 10 | `cb1f03cb` (branch) | 1: an unknown step name ends as a success | 2: Colin's decision recorded wider than it was asked; the master plan's memory map contradicts it | No | With the author |
| `M4.1e-budget` | 11 | `be9778c6` (branch) | 1: the card denies the 400 KiB limit that the source still has | 2: `M4.2` does not have the promised early measurement; no task owns the larger image | No | With the author |
| `M4.1e-budget` | 12 | `c54f89e1` (branch) | 2: the gate's speed figure cannot be measured on a few hundred instructions; no check of the shared switch code | 1: the gate names no machine, and the emulator's default timing would pass it wrongly | No | With the author |
| `M4.1e-packs` | 1 | `891248e3` (branch) | 2: the lost record is the 45th song; the verifier trusts the packer's own list of samples | 5: the same record; the launcher does read `SFX.PAK`; no samples in the Sound Room with Japan's cartridge alone; a total of a state that never occurs; the master plan's names | No | With the author; the packs themselves are right in all seven sets |
| `M4.1e-budget` | 13 | `ef45ea66` (branch) | 2: the gate's search is not defined closely enough to decide a miss; two averages rounded wrongly | 1: the same averages (mended in `5b495c77`) | No | With the author; figures and outputs hold |
| `M4.1e-budget` | 14 | `8c8045ad` (branch) | none | 1: the gate does not say that the slave SH-2 must be stopped | No | Text mended |
| `M4.1e-budget` | 15 | `3f824b81` (branch) | 1: a false reason against Mednafen's default mode, copied from D-059 | none | No | Text mended in both |
| `M4.1e-budget` | 16 | `7a782f7c` (branch) | 1: the disc's sum leaves out the indexes of the two leftover packs (0.1 MiB) | none | No | With the author |
| `M4.1e-packs` | 2 | `3993cba0` (branch) | 1: no task owns the songs not yet put through `audio_gate.py` | 3: the reading of `S3_12`'s fail is wider than its test; the same owner; a command without its path | No | With the author |
| `M4.1e-budget` | 17 | `752c4332` (branch) | none | none | Yes | Clean rounds: 8 and 17 |
| `M4.1e-budget` | 18 | `752c4332` (branch) | 1: the sound program's own data (songs, effects, tables) is in no pack, no region and no sum | none | No | With the author; the plan changes |
| `M4.1e-budget` | 19 | `be4b04fc` (branch) | 1: a sum in the record is 162 B too low | 2: the same; the packs named as counted too high are the wrong ones | No | Mended; the tool now knows the size of the jump tables |
| `M4.1e-budget` | 20 | `cb674841` (branch) | 2: *SoR2* does not switch the audio mode in play; the M4.3 card lacks the record and the test left to it | 1: what Colin was told is out of date | No | Text mended |
| `M4.1e-budget` | 21 | `c2e7df25` (branch) | 1: no card owns the list of spans and the stop on a missing byte | 1: no card owns what no recorded run met | No | Both in the M4.2 and M4.3 cards |
| `M4.1f-disc` | 1 | `6a588868` (branch) | 1: the test's model of Yaul's walk lacks the rule for a name that ends in a dot | 2: which disc has the old reader; one CRC in decimal in the older record | No | With the author |
| `M4.1e-budget` | 22 | `d31d7e81` (branch) | 2: whose art the plain list loses; Roo is missing from Europe's character select | 1: the cards' list of spans takes in sections read ahead | No | List mended; the rest with the author |
| `M4.1e-packs` | 3 | `ddbbe92f` (branch) | 1: data of one value would pass in `blank`, and the record does not say so | none | No | With the author, after the budget's next layout |
| `M4.1f-disc` | 2 | `dec9c9b5` (branch) | 1: the new test leaves out one more disc than the record says | 1: a reviewer's run cited too widely | No | Mended |
| `M4.1f-disc` | 3 | `fe1582c9` (branch) | none | none | Yes | First clean round |
| `M4.1f-disc` | 4 | `fe1582c9` (branch) | none | 1: the discs' hashes depend on the covers, which the record does not name | No | Mended |
| `M4.1f-disc` | 5 | `7074627f` (branch) | none | none | Yes | Clean rounds: 3 and 5 |
| `M4.1f-disc` | 6 | `7074627f` (branch) | 2: a run that the record has is called not run; a comment with the wrong sum | none | No | Mended |
| `M4.1f-disc` | 7 | `f54b58c6` (branch) | 1: a comment of the test claims every place of a sector | none | No | Mended |
| `M4.1f-disc` | 8 | `e25a951c` (branch) | none | none | Yes | Clean rounds: 3, 5 and 8 |
| `M4.1f-disc` | 9 | `e25a951c` (branch) | none | none | Yes | Clean rounds: 3, 5, 8 and 9. Review gate met; merged after `M4.1e-packs`, which it is built on |
| `M4.1e-budget` | 23 | `20d46e33` (branch) | 1: some object lists' own bytes are in no pack (5.0; Japan's 5.7) | none | No | With the author |
| `M4.1e-budget` | 24 | `a57989f3` (branch) | none | 1: the most streams beside the list are 56, not 34 | No | Mended |
| `M4.1e-budget` | 25 | `f412be15` (branch) | none | none | Yes | Clean rounds: 8, 17 and 25 |
| `M4.1e-budget` | 26 | `f412be15` (branch) | 2: the players' name tiles and Zan's weapon kind `$84` are missing in places the tool's runs did not try | none | No | With the author |
| `M4.1g-songs` | 1 | `eb8e4d80` (branch) | 3: a sample lost in the middle of a song that does not loop can pass the gate; "Residual, worst" is one window for looping songs; a figure in a docstring | 3: the same column; the same docstring; the packs' row in `TASKS.md` contradicts this one | No | With the author |
| `M3.3-stream` | 1 | `83fbe1c9` (branch) | 6: a slow seek counts as a dead play; a retry over a live play lets a wrong sector in; a refused count read as "paused"; pause, fade and packs during a start that is retried; untrue sentences; `SOR2.BIN`'s end | 5: `SOR2.BIN`'s end; EXP-0102's sentence; "one try fits"; the whole-game runs lack their build and hashes; the log on 4 MiB | No | With the author |
| `M4.1e-budget` | 27 | `156c2535` (branch) | 5: the 3 s rule can hang after a song that ends; near a loop 3 s is too little; `$9E` missing in 1.0; the name tiles of a container's item in 11 sections; Japan's battle result texts | 2: 8 B is 10 B now; section 8's reason is false for round 18 | No | With the author, who also closes the class by the code |
| `M1.3-polish` | 1 | `27cf7e43` (branch) | 3: a dead disc loops the last 0.13 s on the shelf (`M3.3-stream` mends it and merges first); D-166 on the registers Yaul writes; the check "the drive was free" cannot fail | 5: *SoR1*'s launch time; D-166; the record cannot be repeated; a bar test that does not test; the CD error check covers 3 of 5 songs | No | With the author |
| `M1.3-polish` | 2 | `6b49b8c1` (branch) | 1: the loading screen comes one frame later than the record says, and the launch times were old | 1: the record says that the song returns after any disc fault, without excluding the opened lid | No | With the author |
| `M1.3-polish` | 3 | `e87e8d34` (branch) | 0 | 0 | Yes (1 in total, 1 in a row) | Round 4 on the same commit |
| `M1.3-polish` | 4 | `e87e8d34` (branch) | 1: a host test for the bar's size 0 passes without the guard at `-O2` | 0 | No (1 in total, 0 in a row) | Mended (tests and a comment); round 5 |
| `M1.3-polish` | 5 | `ad096290` (branch) | 0 | 0 | Yes (2 in total, 1 in a row) | Round 6 on the same commit |
| `M1.3-polish` | 6 | `ad096290` (branch) | 0 | 0 | Yes (3 in total, 2 in a row): **gate met** | Merge |
| `M3.3-stream` | 2 | `e8143efc` (branch) | 1: a pack's play tried again over its own running play takes a wrong sector | 2: the list of plays is of the first version; the watch reads every eighth frame, not every frame | No | With the author |
| `M3.3-stream` | 3 | `5218f518` (branch) | 1: a refused pause is ignored, so a play can still start over the running drive | 1: the 84 timed plays include a run with a planted fault, which the record does not say | No | With the author |
| `M3.3-stream` | 4 | `94209df4` (branch) | None | 1: the record does not say that every CD read now needs a pause that no console run has shown | No | With the author |
| `M3.3-stream` | 5 | `b1622c4a` (branch) | None | 1: the open question on the pause says step 0 cannot be told from a block that refuses everything; at the start of a program it can (step 9 comes first) | No | With the author |
| `M3.3-stream` | 6 | `53904f8b` (branch) | None | None | Yes (1) | Round 7 on the same files |
| `M3.3-stream` | 7 | `53904f8b` (branch) | None | 1: the clip's picture shows the first part of the level, which the record leaves open; the likely cause follows from it | No | With the author |
| `M3.3-stream` | 8 | `fc4eeb38` (branch) | None | 2: the clip starts 0.2 s earlier than the record says; the way to repeat one figure gives another song's | No | With the author |
| `M3.3-stream` | 9 | `4025bcb4` (branch) | None | None | Yes (2) | Round 10 on the same files |
| `M3.3-stream` | 10 | `4025bcb4` (branch) | None | None | Yes (3, two in a row) | **Gate met**; merged to `main` |
| `M4.1e-budget` | 28 | `01832b13` (branch) | 5: a stream asked for by number behind a branch is not seen; an excused address in no place passes; `$277666` is called dead code, and the interrupt reads it; "all 126" for 114; 0.1 to 0.2 is short by 57,344 B | 6: the size model uses old programs; tables and a list of kinds that rounds 26 and 27 made stale; 18 sections, not eleven; `M3.3-stream` is merged; "all 126" | No | Mended; 39,370 B of High WRAM, not 8,629 |
| `M4.1e-budget` | 29 | `4c559d78` (branch) | 3, overlapping with B: *SoR2*'s 68000 sound driver is in the instructions and not in the bytes; dead entries are counted by two rules; the gate's threshold mixes game and driver; one place still says 653,283 B | 2: the driver's bytes; the dead entries' rule | No | Mended; 24,503 B of High WRAM, nothing left at 8.86 B an instruction |
| `M4.1e-budget` | 30 | `ef86aae8` (branch) | 4: the tool counts for a tag what its walk reaches in untagged routines; a few hundred instructions cannot judge the size; a lifted function can be missing from the link; the overlay's instructions have no source | 2: two rules for the instructions; three texts say that the rates fell, and only *SoR1*'s did | No | Mended; about 19 KB of High WRAM |
| `M4.1e-budget` | 31 | `02b38cb4` (branch) | 2, on the gate | 3, on the gate: when a total decides, which functions the link must keep, what comes before the bulk lift | No | Mended, as the coordinator decided |
| `M4.1e-budget` | 32 | `1d6d03fa` (branch) | 0 | 1: the gate's tool counts Japan's own C and not its instructions | No | One sentence in the card |
| `M4.1e-budget` | 33 | `8112b56b` (branch) | 0 | 0 | Yes (4 in all, 1 in a row) | |
| `M4.1e-budget` | 34 | `8112b56b` (branch) | 0 | 0 | Yes (5 in all, 2 in a row) | **Done**, full pass; A traced a fault of the cartridge in 3.2 (`docs/known_unknowns.md`) |
| `M4.1e-packs` | 4 | `9a60e2df` (branch) | 1: the check's 2 B of tolerance also lets a size through that is too large | 2: the same; the edition file's own index is not in the sizes on the disc | No | Mended, texts only |
| `M4.1e-packs` | 5 | `b7ac9900` (branch) | 1: the loader's note allows word reads of data that can lie on an odd address | 1: status lines say that round 4 is to come | No | Mended, texts only |
| `M4.1e-packs` | 6 | `accbb1ce` (branch) | 0 | 1: the log still counts three rounds | No | Mended |
| `M4.1e-packs` | 7 | `b037c742` (branch) | 0 | 0 | Yes (1 in all) | A's remark on `D0` added to the loader's points |
| `M4.1e-packs` | 8 | `8f4b8eef` (branch) | 0 | 0 | Yes (2 in all) | B's remark on `D0`'s flip bits added |
| `M4.1e-packs` | 9 | `6c73506e` (branch) | 0 | 0 | Yes (3 in all) | |
| `M4.1e-packs` | 10 | `6c73506e` (branch) | 1: a unit test needs a *SoR3* cartridge, so it fails in a checkout without `local/` | 0 | No | Mended; the whole suite run in an export without `local/` |
| `M4.1e-packs` | 11 | `ff167979` (branch) | 0 | 0 | Yes (4 in all, 1 in a row) | |
| `M4.1e-packs` | 12 | `ff167979` (branch) | 0 | 0 | Yes (5 in all, 2 in a row) | **Done.** Clean rounds: 7, 8, 9, 11 and 12 |
| `M4.1f-disc` | 10 | `7994090e` (branch, `main` merged in) | 0 | 1: the record names the wrong commit for five of section 4's discs | No | Mended. Both rebuilt the full disc and Japan's to the recorded hashes |
| `M4.1f-disc` | 11 | `c07eeb3d` (branch) | 0 | 0 | Yes (5 in all, 1 in a row) | B: the switch-check disc rebuilt to its hash, 16 of 16 |
| `M4.1f-disc` | 12 | `c07eeb3d` (branch) | 0 | 0 | Yes (6 in all, 2 in a row) | **Done.** B: the Sound Room with three cartridges also on `extram4`, 44 samples, 0 errors |
| `M4.1g-songs` | 2 | `a8fbf842` (branch) | 1: `audio_gate.py --wraps 0` without `--keyed` passes a song cut 50 ms early or a recording that ends 1 s after it | None; both note that the runs are of the player before `M3.3-stream` | No | With the author |
| `M4.1g-songs` | 3 | `b211d370` (branch) | 0 | 0 | Yes (1 in all) | Remarks on two texts, mended with the merge of `main` |
| `M4.1g-songs` | 4 | `a0d8c72c` (branch, `main` merged in) | 0 | 0 | Yes (2 in all, 2 in a row) | |
| `M4.1g-songs` | 5 | `a0d8c72c` (branch) | 0 | 0 | Yes (3 in all, 3 in a row) | **Done.** B: a *SoR1* and a *SoR2* song through the changed gate, 4 of 4 pass |
| `M4.2b-speed` | 1 | `8c12ee36` (branch) | 1: the record did not say that the pass depends on a faster search than *SoR2*'s, which misses in the same bench (404 cycles) | 2: "a console 10% slower would still pass" holds only while `L` is at most 51; the budget lost its label Hypothesis for the counts | No | Mended, texts only; both reproduced the image and the table, B also the run |
| `M4.2b-speed` | 2 | `135f2faa` (branch) | 2: the ledger said that A too had run the image; the record said that nothing was changed after the first run, but a comment was | 0 | No | Mended, texts only. B repeated the comparison with *SoR2*'s search independently |
| `M4.2b-speed` | 3 | `3a992b54` (branch) | 0 | 2: two older texts still call the price open; a sentence on B's own runs could be read wrongly | No | Mended, texts only. A ran the committed image: the same screen, byte for byte |
| `M4.2b-speed` | 4 | `ac356a93` (branch) | 0 | 0 | Yes (1 in all) | B's two wordings taken over |
| `M4.2b-speed` | 5 | `cda4e9da` (branch) | 0 | 0 | Yes (2 in all, 2 in a row) | A: four other links, `S` 232 to 233, `L` 49 |
| `M4.2b-speed` | 6 | `cda4e9da` (branch) | 0 | 0 | Yes (3 in all, 3 in a row) | **Done.** A: five links made to collide in the cache, `S` 231 to 255, `L` 49: all pass |
| `M4.2a-image` | 1 | `43525094` (branch) | 4: three tests that pass with a wrong limit or without *SoR3*'s own check; a comment | 2: older texts with the old limit; "differ in the switch code only" too wide, so *SoR2* was timed again | No | |
| `M4.2a-image` | 2 | `50e2fce7` (branch, `main` merged in) | 1: the halt screen of *SoR2*'s demo shows the length that a text calls unknown | 1: a count that holds for one input script only | No | Found by the author: *SoR2* halts when its demo begins (`M2.3-demo-halt`) |
| `M4.2a-image` | 3 | `c48a5c64` (branch) | 0 | 0 | Yes (1 in all) | |
| `M4.2a-image` | 4 | `c48a5c64` (branch) | 0 | 0 | Yes (2 in all, 2 in a row) | A: the seven links at the limits again. B: drawn shelf on `extram4`, `switch-again` on `none` |
| `M4.2a-image` | 5 | `c48a5c64` (branch) | 0 | 0 | Yes (3 in all, 3 in a row) | **Done.** Read only |
| `M4.2c-queue` | 1 | `4991f210` (branch) | 8 | 6 | No | Mended: among others the object passes run after the handlers, the states of kind `$B8`, the count of the gate |
| `M4.2c-queue` | 2 | `e58f9692` (branch) | 1 | 3 | No | Mended: the handler of kind `$68` was missing among the needs of the object passes |
| `M4.2c-queue` | 3 | `a53fa092` (branch) | 4 | 0 | No | Mended: `waits` and `skips` through jumps now come from a walk of the stack; Japan's `$028DE0`; other numbers in changed rows; work RAM addresses that differ in Japan |
| `M4.2c-queue` | 4 | `9c8d72e9` (branch) | 1 | 2 | No | Mended: a sixth table read past its end (`$02D5CC`), a fourth call of `$028DE0`, 59 waits and not 60. The queue did not change |
| `M4.2c-queue` | 5 | `b2941ec8` (branch) | 0 | 0 | Yes (1 in all) | Nothing to mend |
| `M4.2c-queue` | 6 | `b2941ec8` (branch) | 1 | 2 | No | Mended: kind `$76` and tables cut at a name (mark `cut`); which runs the scripts' hashes belong to; Europe's untested values |
| `M4.2c-queue` | 7 | `cd4703f0` (branch) | 1 | 1 | No | Mended: the tables are compared from Japan's side too; four entries of the options screen named. The queue did not change |
| `M4.2c-queue` | 8 | `20a03cc9` (branch, `main` merged in) | 0 | 1: this ledger gave round 6 a mend of round 3 | No | Mended |
| `M4.2c-queue` | 9 | `dcbe8409` (branch) | 2: `callers` leaves out who jumps in; four `JMP (A6)` not named | 1: "lift the six last" against the queue | No | Mended in the record; the queue is the same file |
| `M4.2c-queue` | 10 | `1b4e0574` (branch) | 0 | 3: `$01CC6C` in the wrong row, six and not five ways back in wave 9, the rule for whom an instruction counts | No | Mended, rows read from the manifest |
| `M4.2c-queue` | 11 | `5bbae839` (branch) | 1: the triage's "in `$Y`" is not always the row | 1: code before every entry that reaches it | No | Mended; the queue and the triage are the same files |
| `M4.2c-queue` | 12 | `c05f637b` (branch) | 0 | 0 | Yes (2 in all) | Both read the whole record |
| `M4.2c-queue` | 13 | `c05f637b` (branch) | 1: 8.86 B is an early warning, by the queue's count it fits up to 9.03 | 0 | No | Mended in the card and the budget; the gate stays at 8.86 |
| `M4.2c-queue` | 14 | `b1d6b642` (branch) | 0 | 0 | Yes (3 in all) | |
| `M4.2c-queue` | 15 | `b1d6b642` (branch) | 0 | 0 | Yes (4 in all, 2 in a row) | **Done.** 20 rows of the queue, every column, against the cartridges and traces |
| `M4.2d-harness` | 1 | `d9e7f7c3` (branch) | 13: no wrong C, but the harness let kinds of it pass (order and memory at frame waits, code that Japan leaves out, branch directions, writes of a value already there, parts of a result), tries at borders, a false reason for a waiver | 4: size table roots every function, trailing blanks, three gaps in the guide, 2,524 jumps | No | Mended, each hole with a test; one named case of the tenth was called an equal program (false: round 2); Nemesis's table at `$FFF800` is left open with its cost |
| `M4.2d-harness` | 2 | `f2aac308` (branch) | 7: no wrong C seen, but extra or missing writes of a value already there, work RAM held over a wait, a forgotten Japanese number in a comparison and the order of a write and a DMA could pass; specs with too few tries; Nemesis's table is needed before batch 24, not 77 | 3: the size table could drop a routine and count its instructions, the syntax of `@try`, and a false "not tried by a second author" | No | Mended at `579d2766`: 13 wrong versions that passed are refused; one address in `$001A98` read without its sign was found and mended |
| `M4.2d-harness` | 3 | `18396441` (branch, `main` merged in) | 1: in a changed replay a difference that first shows at a frame wait was left out instead of refused | 3: the same hole, shown on `$021EE8`; an idle `@fixed` passed in silence; a comment against the guide | No | Mended at `e6c20417`; no wrong C in the 69 rows |
| `M4.2d-harness` | 4 | `06f5b937` (branch) | 0 | 0 | Yes (1 in all) | Eight more rows lifted from the guide as a trial pass in three editions; of 73 planted mistakes 68 are refused and 5 are the same program |
| `M4.2d-harness` | 5 | `8aeebbf8` (branch) | 1: a left-out test for an empty object slot passed (`$002698`) | 2: two rows with one function and one mutant crashed the run; the guide was silent on plain numbers taken for addresses | No | Mended at `6a38737c`. 34 more rows lifted as a trial pass; a whole easy batch (19 rows, 398 instructions) took one author 10 minutes |
| `M4.2d-harness` | 6 | `99fbafe0` (branch) | 0 | 1, text: the record said nobody had lifted a whole batch | No | Mended, and the new test for two rows with one mutant now fails every time without the repair. 192 of A's 196 planted faults are refused, and the other four are the same program; both reviewers' 42 trial rows pass |
| `M4.2d-harness` | 7 | `1e065a1f` (branch) | 0 | 2: two runs of one batch at once lost captures and still passed, with the USA's in the place of Europe's; packs of another version stopped the run instead of being made anew | No | Mended: a lock for each folder that a run fills, and a run stops if a capture is missing. A planted 511 faults, 491 are refused and the other 20 do no harm. The trial rows are 41 different ones, `$021EE8` twice |
| `M4.2d-harness` | 8 | `bec5cc97` (branch) | 1: packs and the capture tool could go stale without a word when a module or header they depend on changed | 0 | No | Mended: one key helper, `rows.json` has a key too, and a recorder left over from a killed run keeps its lock |
| `M4.2d-harness` | 9 | `81639761` (branch) | 0 | 1: the key of `rows.json` left out two modules that run for it, and the texts said otherwise | No | Mended: the key follows the imports, with a test; the table made again is the same file. The guide names the two links a new worktree needs, and one more message |
| `M4.2d-harness` | 10 | `449ce132` (branch) | 1: a word read as a byte passed at `$024C22` though the spec tries the right value, because the captures had used up the changed replays | 0 | No | Mended: each value of a `@try` is changed whatever ran before, with a test at the entry and after a wait; other budgets that left a check out in silence say so or stop |
| `M4.2d-harness` | 11 | `e149d5ec` (branch) | 0 | 1: a longword that a `@try` sets and two instructions read in parts was changed only as a whole | No | Mended, with a test that fails without it. A planted narrow and unsigned reads again and read the seven noted instructions against the 68000: right. B lifted two new rows of batch 13 at the first run |
| `M4.2d-harness` | 12 | `52411aed` (branch) | 2: parts of a tried value that a loop reads were left out; nothing said that bytes under `@dead` are never changed | 0 | No | Mended: each word and byte of a tried value is changed by itself, and a note names what `@dead` hides; both with a test. B lifted four new rows, one with a jump table of 11 and Japan's own code, one with 64 waits: the C was right at the first run |
| `M4.2d-harness` | 13 | `d4ff00ce` (branch, `main` merged in) | 1: a tried value that the same instruction reads again after a later wait was changed after the first wait only | 0 | No | Mended: each wait counts by itself, with a test. `M4.2e-nemesis` is now named where the lift's blockers are listed |
| `M4.2d-harness` | 14 | `d2d39276` (branch) | 0 | 0 | Yes (2 in all, 1 in a row) | A held a value over the last of 2, 3, 20 and 40 waits: refused at the right wait each time |
| `M4.2d-harness` | 15 | `3cfac4fc` (branch) | 0 | 0 | **Yes (3 in all, 2 in a row): Done** | A lifted three new rows and planted 131 faults of new kinds, 126 refused, the other five no hole; B lifted `$00F9CA` and the 11 routines it calls from the guide alone and ran all but one of its command blocks |
| `M2.3-demo-halt` | 1 | `99107695` (branch, `main` merged in) | 2: the old code halts in play too (a join while objects are read), and tests that let near misses through | 3: a second halt, `$1BBE80`, after a game over past Stage 1 (next demo or new game), texts that say the opposite, and labels | No | All five mended at `8c190711`: the set-up's stream is in `COMMON.PAK`, four routes more |
| `M2.3-demo-halt` | 2 | `385ec728` (branch, `main` merged in) | 2: the Python model of the rule still loads `STG1` for a Duel, and the merge dropped two next steps of `M4.2d-harness` from TASKS | 0 | No | Mended; the reviewers' runs with the cartridge and in Synthesized are in the record |
| `M2.3-demo-halt` | 3 | `88e1b721` (branch) | 1, older than the branch: the Japanese *SoR2* halts in Stage 8 (`$01EE12`) | 0 | No | An open item and a task of its own, `M2.3-jp-throw`; the reviewer's runs of Japan and Europe are in the record |
| `M2.3-demo-halt` | 4 | `82d7a5b8` (branch) | 1: a note says that all the Japanese whole-game routes, played on, halt in Stage 8; three of the five do | 0 | No | Mended |
| `M2.3-demo-halt` | 5 | `b1c97437` (branch) | 0 | 0 | Yes (1 in all) | 104 more host runs in all editions pass; the demo runs at `385ec728` have equal work RAM too (read later) |
| `M2.3-demo-halt` | 6 | `5a47b6ca` (branch) | 1: the join measured at 57 VBlanks loads Skate's pack, not Max's | 1: the same | No | Mended, and Max measured: 75 VBlanks. 24 more joins after Stage 1 in Japan and Europe pass; read errors halt and show no wrong picture |
| `M2.3-demo-halt` | 7 | `03f0e96a` (branch) | 3, texts: the logo, not the ranking, at 23,500; Stage 1, not Stage 8, fills the stage region most; the first press of `join-move` does nothing | 1, texts: two sentences that say less was run than was | No | Mended; the check for the next kit now tries the new game too |
| `M2.3-demo-halt` | 8 | `e94fc5f8` (branch) | 0 | 0 | Yes (2 in all) | The 92 bytes, the image's size and `CORE_US.PAK` at `$084CD0` checked for the first time |
| `M2.3-demo-halt` | 9 | `baba403c` (branch) | 0 | 0 | **Yes: done** (3 in all, 8 and 9 in a row) | B played the whole game on the 4 MiB cartridge with the new packs: no halt, 49 late frames (22 lit), 11 dropped lists. `main` alone (`6802e489`) gives the same figures; the record's 47 (21) and 10 are from before `main`'s warning clean-up. A missed load at a join holds the picture for up to 1.25 s |
| `M2.3-jp-throw` | 1 | `8661b7ba` (branch) | 1, texts: the thrown object never bounces | 2, texts: the same; the record did not say that `2p-ab-brawl`, played on in Japan, stops on a dead byte | No | The C is right. Mended: texts, comments and one name; `SOR2.BIN` is the same |
| `M2.3-jp-throw` | 2 | `4a4d7e49` (branch) | 0 | 1, text: on the Saturn the collection's pause menu hides Japan's counts, and the record did not say so | No | Mended. The throw is exact in Synthesized mode too; Europe passes the same inputs on the host at 60 and 50 Hz, but never gets to the last boss's fight by them (round 6) |
| `M2.3-jp-throw` | 3 | `c2fbfea3` (branch) | 2, texts: the two numbers are K.O. counts; after a time over the pause menu can be missing, and then they show | 0 | No | Mended: texts, and names and comments in `sor2_stage_frame.c`. The menu's fault is older and a task of its own, `M2.3-pause-timeover`. `ROUTES=all` passes for Japan and Europe |
| `M2.3-jp-throw` | 4 | `f385c386` (branch) | 2, texts: L + R + Start still leads to the shelf; old words for the K.O. counts in four places | 0; shows the missing menu in Mednafen | No | Mended, and a search of the whole project found one more (`OBJ_HITS_4C` and `4E`) |
| `M2.3-jp-throw` | 5 | `12ee2d54` (branch) | 0 | 0 | Yes | Same `SOR2.BIN`; no old name left |
| `M2.3-jp-throw` | 6 | `4a33c9b0` (branch) | 0 | 1, text: row 2 let a reader think that Europe's last boss had been fought | No | Mended. B played Europe's fight on the host and in Mednafen; its route is kept and runs with `EDITION=eu ROUTES=all` |
| `M2.3-jp-throw` | 7 | `db9f3226` (branch) | 1, a comment: Europe's Start falls in the ranking, not in the story | 0 | No | Mended. Both show that the new route fails if it does not reach the boss |
| `M2.3-jp-throw` | 8 | `864f9fef` (branch) | 2, texts: the tick of Japan's demo; the whole-game routes reach the throw only when played on | 1, the same tick | No | Mended. Both read every sentence of the branch again |
| `M2.3-jp-throw` | 9 | `f0745178` (branch) | 0 | 0 | Yes | Texts only since round 8; the kept routes pass again |
| `M2.3-jp-throw` | 10 | `03c3a8da` (branch) | 0 | 0 | Yes | **Done.** Mednafen: Japan, Synthesized, 4 MiB, into the demo (35,700: 0 pixels, 20 (1) late, 0 dropped); the USA's Stage 8, Streamed, no cartridge (35,500: 0, 17 (1), 0). Host: the throw with a player dying near it, and on the two hardest levels |
| `M2.3-pause-timeover`, `M2.3-stale-mutants` | 1 | `08f4e2ec` (branch) | 1, text: "but for the case below" in `known_unknowns.md` | 4, texts: the same; the tick total (it holds, with 4,000 idle ticks the record did not name); no commands; *SoR1*'s second write to `$FFFA46` | No | Mended, and the like sentence in `m2.3-jp-throw.md` too. Code: the menu now simply follows the flag. A: 84 host runs in a closed loop, 15,144 pauses, 639 out of a time over, and *SoR1*, 4,727: 0 wrong. B: Mednafen with 4 MiB, Synthesized, Japan, Europe at 60 Hz, and the return to shelf |
| `M2.3-pause-timeover`, `M2.3-stale-mutants` | 2 | `de2cb8c4` (branch) | 0 | 1, text: this table's row 1 gave B a finding that B had not made | No | Mended. A: the closed loop on the new code, 2,268 pauses in *SoR2* and 1,411 in *SoR1*, 0 wrong. B: Mednafen on the new code, *SoR2* and a normal pause of *SoR1* |
| `M2.3-pause-timeover`, `M2.3-stale-mutants` | 3 | `cc412b1a` (branch, `main` merged in) | 0 | 0 | Yes (1) | The unit test now reads *SoR3*'s mutants too. A played 4,440 chosen moments (a Start 0 to 3 ticks before a stage's end, a fade, a life lost, a join) in both games: 0 wrong. B: Synthesized with the 4 MiB cartridge at 22,200 |
| `M2.3-pause-timeover`, `M2.3-stale-mutants` | 4 | `8d6109b6` (branch) | 0 | 0 | Yes (2) | Since round 3 only this table's row and the count in `TASKS.md`. A: every row of the menu out of a time over (776 resumes, 194 returns to the shelf); Starts on the continue, game-over and player-out screens of both games, 17,757 tries, 39,732 resumes: 0 wrong. B: Mednafen, Japan resumed at 22,200 (0 pixels at 22,400); the return to the shelf out of a time over in the USA |
| `M2.3-pause-timeover`, `M2.3-stale-mutants` | 5 | `7b17f36b` (branch) | 1, text: two sums in row 4 of this table (A's own) | 0 | No | Mended. A: the initials entry and the best-players screen of *SoR2* (10,701 Starts, 9,960 resumes, 0 wrong), the Europe-patched cartridge, the whole diff again. B: Mednafen, Europe at 60 and 50 Hz; a fresh build has the record's sizes, and `SOR2.BIN` its hash; the suite without `local/` |
| `M2.3-pause-timeover`, `M2.3-stale-mutants` | 6 | `d534a223` (branch) | 1, text: Europe at 50 Hz still open in `known_unknowns.md` | 1, the same | No | Mended, and row 5's word on the hashes. A: *SoR1*'s AUDIO row (15,900 presses) and name entry, 1,590 pauses, 0 wrong. B: the return to the shelf out of a time over, Japan with the 4 MiB cartridge |
| `M2.3-pause-timeover`, `M2.3-stale-mutants` | 7 | `fca5a2f7` (branch) | 0 | 0 | Yes (3) | Texts only. Both searched every text of the branch for statements on this task that disagree: none |
| `M2.3-pause-timeover`, `M2.3-stale-mutants` | 8 | `cbadb2e3` (branch) | 0 | 1, text: two lines of `TASKS.md`, already on `main`, call the *SoR2* of older kits the present one | No | Mended, and the like sentences in `m2.3-hardware-signoff.md` and the execution plan. A read the code change once more. B: the kit of 2027-01-01 does not hold this repair, by its source, dates and hashes |
| `M2.3-pause-timeover`, `M2.3-stale-mutants` | 9 | `32a0b718` (branch) | 1, text: `m2.3-hardware-signoff.md` has Colin's word of 2026-12-30 on "the present kit", which now reads as the kit of 2027-01-01 | 0 | No | Mended |
| `M2.3-pause-timeover`, `M2.3-stale-mutants` | 10 | `599964c9` (branch) | 0 | 0 | Yes (4) | Texts only |
| `M2.3-pause-timeover`, `M2.3-stale-mutants` | 11 | `ad8add57` (branch) | 0 | 0 | Yes (5) | **Done.** A: each of the rule's four conditions, taken out alone, fails the unit test |
| `M4.2e-nemesis` | 1 | `1a45ad43` (branch) | 5: no wrong C and no wrong pack; the check let a table's packed length be 2 off, no test held the 160 B of a late read or the packer's stop, three wrong texts | 6, texts, two the same: replays run given as passed, the cost of streams that play unpacks directly, old figures and an old example | No | Mended. The stop now sees streams in no place too, and each new test fails without its repair. The queue was read again: section 5.0 alone fills it, by `$0498CE` too, which A had not found |
| `M4.2e-nemesis` | 2 | `f9ca79a3` (branch) | 1, text: the size before was called not measured, and it is in `M4.2d-harness`'s record | 2, texts: the same, and the open question on the queue left out a change of mode | No | Mended, texts only |
| `M4.2e-nemesis` | 3 | `6f9185c6` (branch) | 2: a stream's 79 to 85 frames hold for one of the two places only; no test had a table's packed length too long | 1, text: the same frames | No | Mended; the test has that length too |
| `M4.2e-nemesis` | 4 | `08c1c628` (branch) | 0 | 0 | Yes (1) | Ledger only since |
| `M4.2e-nemesis` | 5 | `52164ab1` (branch) | 0 | 0 | Yes (2) | Both counted the budget again from the packs, without its tool: equal |
| `M4.2e-nemesis` | 6 | `3a9c3ec7` (branch) | 0 | 0 | Yes (3) | **Done.** |
| `M4.2f-lift1` | 1 | `6b867eff` (branch) | 3: no try just below a cap in `$01C8F6`; `$010FF0`'s D0 and D2 and `$000F06`'s upper byte, which callers not lifted yet read | 6, texts: Japan's share of the instructions; the times; three specs without their callers and one with a wrong one; a stage's number; rows without a guard | No | Mended. A read batches 2 to 11 line by line (no wrong line) and planted 184 faults; then wrote a static check of the registers that callers read, which found the two results. B: batches 4, 5, 7 and 8 from fresh captures, a host run of the health bar |
| `M4.2f-lift1` | 2 | `590bbe6d` (branch, `main` merged in) | 1, comments: four specs said that no object reads what the one before left | 1, text: three more rows without a guard | No | Mended: the places are in the enumeration. B: batches 2 and 11 from fresh captures |
| `M4.2f-lift1` | 3 | `802434ff` (branch) | 1, text: what `$021A64` and `$028D5C` leave, in the new enumeration bullet | 1, text: the same | No | Mended; then `main` with `M4.2e-nemesis` merged in and all batches run again |
| `M4.2g-lift2` | 1 | `965ddb29` (branch; A began on the head before) | 3: `$02FD0C` did not return the direction; D2 and D3 after `$022A04` and D1 after `$02C148`, which rows not lifted yet read | 6: the same two registers; texts: a stage's number, two in the record, one in the log, a loud stop not named in its spec | No | Mended. A's first was mended in `965ddb29`. B: batches 16, 18, 20 and 21 from fresh captures |
| `M4.2g-lift2` | 2 | `c87076ba` (branch) | 1, text: a condition was missing where the enumeration tells what reads D1 after `$02C148` | 0 | No | Mended, and two more planted faults from A's notes. B: batches 13 and 17 from fresh captures. Then `main` with `M4.2e-nemesis` merged in and all batches run again |
