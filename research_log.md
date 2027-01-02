# Research Log

## 2027-01-02 — M4.2g-lift2: *SoR3*'s lift, batches 12 to 22 (Host)

- [Record](research/m4.2g-lift2.md). 274 rows, 4,420 instructions, pass in all three editions, also with `--late`: the queue's first wave is lifted. Second size total: 7.20 B an instruction over 9,142, no conclusion.
- The runs found six faults in new C, two of them a second result that one caller reads.
- Next: two reviewers; before batch 24 `M4.2e-nemesis`.

## 2027-01-02 — M4.2f-lift1: *SoR3*'s lift, batches 1 to 11 (Host)

- [Record](research/m4.2f-lift1.md). 219 rows, 4,722 instructions, pass in all three editions, also with `--late`. 7.43 B an instruction on the Saturn over the 5,030 lifted so far. Three authors side by side, about an hour.
- New: `@stuck` for waits that give up on a device; the brief names the carry set through SR.
- Found in the original: a foe's health can wrap to above its maximum, and its bar then overwrites all of the video memory (`us-1p-axel`, frame 182,143; [known unknowns](docs/known_unknowns.md)). Open for Colin.
- Next: two reviewers; batches 12 to 22 (`M4.2g-lift2`) are being written.

## 2027-01-02 — M4.2e-nemesis: the table that *SoR3*'s unpacker leaves (Host)

- [Record](research/m4.2e-nemesis.md), D-176. Each Nemesis stream's packed code table is now in the packs, at the stream's address + 2, and the C unpacks it to `$FFF800` as the original does. The cheaper way, only the bytes that the game reads, was dropped: nobody can show which these are.
- Equal to the cartridge's own code for every stream of the three editions, both unpackers and the queue, from packs and by late reads, and at all 8,300 tables of the 22 recorded games. Batch 1 passes in three editions with 47 mutants.
- `US.PAK` and `EU.PAK` 6,612,452 B, `JP.PAK` 6,839,544 B; the late-read files are the same bytes. The budget was measured again. Open: a Saturn.
- Storage: the trial packs, recordings and the size build were scratch and are deleted; the packs can be made again in a minute.

## 2027-01-02 — M2.3-pause-timeover and M2.3-stale-mutants: the pause menu after a time over (Host, Emulator)

- [Record](research/m2.3-pause-timeover.md), D-175. *SoR2*'s pause byte `$FFFC3F` outlives a resume in the time over, and the menu waited for it to rise. It follows the paused frame `$007802` now, told by the script object's limit and mode: on the host the same as the program counter on all of 1,657,106 ticks.
- Mednafen, USA, `none`, Streamed: the reviewer's route has the menu at tick 22,200, and after the resume the fight goes on with the host's picture and work RAM; a normal pause and resume and a fade with Start held are right too.
- *SoR1*: not there (reviewer A, host, 388 time overs).
- Three stale mutants bite again, and `tests/unit/test_parity_mutants.py` finds such ones without the cartridge. `OBJ_KOS` is the one name for the K.O. count; no byte of `SOR2.BIN` changed from that.
- `__end` `0x060F7240`, 3,520 B free, as before. Open: a console.
- Review round 1: texts only; the menu now simply follows the pause flag, in both games. Pictures of a pause, its resume and the time-over route made again; the host scan is kept (`research/m2.3-pause-probe/scan.py`) and repeats.
- Storage: the thirteen disc builds, emulator runs, packs and host runs of this task were deleted; nothing was archived.

## 2027-01-01 — M2.3-jp-throw: the Japanese *SoR2* stopped at its last boss (Host, Emulator)

- [Record](research/m2.3-jp-throw.md), D-174. On a Japanese console only, the last boss throws a small object before he gets up; its three routines were listed as "Japan only" and never lifted, so every Japanese game halted there (`$01EE12`). Lifted. The three whole-game routes that halted when they were played on now pass through the ending, and a new kept route plays from Stage 8 to the demo.
- Both cartridges' code compared: nothing else is missing in Japan or Europe. A second kept route runs two Japan-only pieces that no route ran (the counts on the paused game, the name SAMMY after a game over).
- Mednafen, Japan, `none`, Streamed, stopped with the object in the air: picture equal, work RAM as the host's, 0 lists dropped. In review: the whole fight, the ending and the credits into the demo, with and without the 4 MiB cartridge, pictures equal.
- Review round 6: Europe's last boss played on the host and in Mednafen, picture equal; its route `eu-stage8` is kept.
- Review round 1: the object does not bounce (the texts and a comment said so; the code was right).
- The new code first broke the link of the shipping build, and the route build did not show it. `sor2_flow_area.c` is compiled for size now (3,520 B free). Open: a console.
- Storage: both disc builds, the emulator run, the packs and the host runs of this task were deleted; nothing was archived.

## 2027-01-01 — Kit `SOR-M23B`: *SoR2* with the demo-halt repairs, and the span bench (Host, Emulator)

- Built from `08da7bff` (`SOR1_PACKS=1 SOR2_PACKS=1 AUDIO_DIR=local/m33-audio sh saturn/disc/build_collection.sh`), staged in `build/hardware-m23b-sor2/` ([sign-off](research/m2.3b-hardware-signoff.md)); a copy is on the homelab. It boots to the shelf on both cart settings in Mednafen; the checks of its own image went no further.
- `SPANBENCH` is byte for byte the image Mednafen ran on 2026-12-31 (BIN `eee3db48…20036b`).
- Next: Colin's run. Japan's last boss (`M2.3-jp-throw`) is not on it.

## 2027-01-01 — Storage: an overtaken kit and song-test results leave the Mac (Host)

- Deleted from this Mac at Colin's word, after all files matched the homelab's by SHA-256: `build/hardware-m23-sor2` (34 files, 844 MB; archive folder `...-2026-12-23-m23-hardware-test`) and
  `local/m31c-songs`, `local/m31c-songs2`, `local/m23-songs`, `local/m23-songs-r2` (1,354 files, 155 MB; in `shared-local/local/`). To restore, copy them back from there. Keep the archive's copies: they are the only ones now.
- Also deleted: the old build folder `build/m23v-1p-air-44159.GvVK80` (69 MB).

## 2026-12-31 — M2.3-demo-halt: *SoR2* stopped at its own demo (Host, Emulator)

- [Record](research/m2.3-demo-halt.md), D-173. Launched and left alone, `SOR2.BIN` halted at frame 5,195: the demo names its player, Axel, and sends his tiles in the same frame, and the residency rule answered the miss with a read over the next frames. It now reads at once.
- Mednafen: USA, both cart settings in Streamed, `none` in Synthesized; Host: every edition, and the demo after a game over in Stage 1 without Axel, and a join while objects are read. A second fault, found in review: after a game over in Stage 2 to 8 the next demo or new game halted (`$1BBE80`, read before the stage word is written); `COMMON.PAK` holds that stream now. The host run had not seen it because it brought the packs up to date before the VBlank handler, the Saturn after it. It has the Saturn's order now, and seven more routes. *SoR1*, left alone for three demos, passes.
- The demo then equals the reference on the host at every tick, and in Mednafen in picture and work RAM. Open: a console, and a new kit (the program has had the fault since 2026-12-09).

## 2026-12-31 — M4.2d-harness: how a lifted *SoR3* function is checked (Host)

- [Record](research/m4.2d-harness.md), [guide for authors](docs/m4.2-lifting-guide.md). Batch 1 and one file each of batches 2, 11, 14 and 22 pass in all editions: 69 rows, 1,169 instructions, 681,886 replays, 162 mutants rejected (after round 12).
- A row passes only if its replays ran every instruction of its own, both ways of its branches, every known target of its jumps, and what differs in the edition that has it (D-172). Registers that callers read are found by spoiling them.
- The timed search moved to `src/sor3/game/sor3_data.c`; the bench built with it is the same ISO byte for byte, so `S` = 233 stands.
- Open: nothing ran on a Saturn or as a whole game; for a fault of the original's own the C stops, until Colin decides otherwise.
- Review round 1 (17 issues; one case of the tenth was called an equal program and is not, see round 2): no wrong C, but wrong C of several kinds would have passed. Now compared or demanded: work RAM and the order at each frame wait, both ways of each branch, what Japan leaves out or sends elsewhere, writes of a value that was there, each part of a result, results held over a wait. Tries for signs and borders in eight specs. The size with proper roots is 9.04 B an instruction.
- Found with it: the game reads what Nemesis leaves at `$FFF800` ([known unknowns](docs/known_unknowns.md)); the C does not write it yet.
- Review round 2 (10 issues, all confirmed). Each replay now runs again with other work RAM on both sides, at the entry and at each wait; an edition's own number must show; a DMA's source is compared. 13 wrong C that had passed are refused; of 546 planted faults the 76 that pass are the same program. One place of the C mended: `$001A98` extends the sign of the address at +`$7C`. The C is 9.03 B an instruction on the Saturn.
- Nemesis's table comes before batch 24, not 77.
- Review round 3: a changed replay whose difference first showed at a frame wait had been left out as if the C had stopped; it counts now, and so does a wrong device access before a stop. A `@fixed` that keeps nothing is refused. No wrong C in the 69 rows.
- Review round 5: both reviewers lifted real rows. A left-out test for 0 passed on `$002698`, because the changed replays only flipped bits; what an instruction reads is now also set to 0, at the entry and at each wait. Two rows that share a function and a mutant no longer delete each other's object.
- Review round 7: two runs of one batch at once lost captures, and the USA's then served for Europe's without a word. A lock now makes the second run wait, and a run stops if a route called a row and has no capture of it. Packs of another version are deleted before new ones are made.
- Review round 8: the keys of packs and of the capture tool left out modules and headers that their output depends on, and `rows.json` had none. All have one now. A run that waits for another says so, and a recorder that outlives a killed run keeps the lock.
- Review round 9: the key of `rows.json` was a list kept by hand and lacked two modules that run for it (`batches.py`, `aot_recomp.py`). It now follows the imports. The file made again is the same.
- Review round 10: a word read as a byte passed at `$024C22` though the spec tries the right value, because the captures had used up the changed replays. What a `@try` sets is now changed in any case, in one state for each value. Other budgets that left a check out in silence now say so or stop. No wrong C in the 69 rows and the 42 trial rows.
- Review round 11: a tried longword that two instructions read in parts is now changed part by part. No wrong C in the 69 rows.
- Review round 12: the parts of a tried value that a loop reads were still left out; each word and byte of it is now changed by itself. A note names what reads bytes under `@dead`, which are never changed.
- Review round 13: a tried value is now changed after every wait at which it is read, not only the first. Same number of replays.
- Done after 15 review rounds. Next: the lift in parts, `M4.2f-lift1` first.

## 2026-12-31 — Warning cleanup and Stage 1

**Host, macOS arm64.** Starting at 1a38ba93, the host PSG object used
Homebrew Clang 23 (minimum macOS 26.0) while the link used Apple Clang++ 17
(15.5). Compile that object as C11 with the link driver. Both now report
15.5 via `otool -l`. Include the command in the tool cache stamp. A trial
using Homebrew Clang++ for both flagged out-of-range indices in ymfm's
OPL rhythm path on an OPN specialization where rhythm_enable returns zero.
Kept the existing Apple C++ driver and left vendor sources unchanged.

Pinned Yaul GCC 11.2.0 now sees an explicit SoR1 fallthrough, unsigned
SoR2 arithmetic and the pack tables only in the cart build. Also compiled
sor2_sat_main.c with SOR2_CART_PACKS, SOR2_MAX_PACKS=24u and -Werror.
A minimal SH-2 link reproduced the .bss warning after the uncached alias.
Explicit AT retained the same physical address. llvm-readelf confirmed four
ordered LOAD segments per executable with .bss immediately after .uncached,
zero file bytes for .bss and all ends below 0x06100000.

**Full build.** Ran the [full development disc command](docs/building.md#full-development-disc)
with all three pack flags, six inputs and the existing 77 streams. No warnings.
Both SHA-256 lists passed. ISO, raw BIN, staged disc and symbols matched
the previous build byte for byte. Kept the existing verified media, new
maps and test evidence and removed duplicate outputs and test build scratch.
The scripted text launcher exposed an unused shelf callback. Guarded it
with the caller's condition and independently rebuilt the seed, scripted and
ordinary launchers. All three matched their disc binaries without warnings.
Doctor, board, scoped Ruff and mypy passed. Host pytest: 1,113 passed.
The changed cache test also passed separately.

**Saturn emulator, Mednafen 1.32.1, North America, full cache emulation.**
The ordinary BIN/CUE booted to the 3D shelf without a RAM cart. Gameplay
used separate scripted test images, with the same verified packs. Used
isolated saves and muted output. Followed the [M3.3 gate procedure](research/m3.3-sor1-verification.md)
with BUP_SEED=1 and m33e_both.pad. Ran exec_gate bup-both for 210 seconds
each with none and extram4. Both passed 17/17 at tick 5180. SoR1 Adam
and SoR2 Skate each registered Stage 1. SoR1 launched a second time.
Six switches passed CRC checks with no retries. Both foreign saves survived.
SOR_COLL_01 CRC was daee4c0e in both runs.

**Stock memory combat checks.** Streamed, Smooth, held life, timing runs
with sound output off. Each test compares one held frame against the
matching host route at 5-bit color precision.

- SoR1 `sor1_slice_check.sh 1p-adam 3200 OUT`: 0 of 71,680 pixels and
  0 compared RAM bytes differed (standard script exclusions). Ten late
  commits, five with display on, none past VBlank on a lit screen.
  One dropped VDP1 list at frame 916, with minimum plot slack -3 lines
  at 915. This can hold sprites for one frame.
- SoR2 `2p-ab-brawl` with m22b_launch.pad, P1=0, P2=2, STOP_TICK=3600,
  HOLD_LIFE=1 and END_MARK=1. `sor2_slice_picture.sh` at tick 3600
  matched all 71,680 pixels for Axel and Blaze. Nine late commits, none
  on lit pictures. No dropped lists. Three expected D-107 lost ticks.
- Both probes reported zero audio starvation, CD errors, residency misses
  or failures. These checks do not establish uninterrupted 60 fps, later
  stage behavior, audible quality or console acceptance.

## 2026-12-31 — Apple Silicon collection build (Host and Saturn emulator)

At dcd6f53e on macOS 26.5.2 arm64, followed [the build steps](docs/building.md)
with Colima 0.10.3 VZ/Rosetta, Docker Engine 29.5.2, pinned Yaul 1.0.0
GCC 11.2.0 and container xorriso 1.5.4. Doctor passed. A direct -m2 -mb
probe produced a big-endian SuperH object. Boot diagnostic matched EXP-0003.
All six inputs, artwork and existing 77 streams came from verified private
inputs. No fresh music render. The three pack flags and AUDIO_DIR enabled
the complete development image. SoR3 pack readback passed for US, JP and EU.

Host xorriso 1.5.8.pl02 extracted the 366,704,640-byte ISO. Its tree matched
staging. Checked both manifest CRCs, sizes and CRCs for all four programs
and 140 assets, eight present editions and five playable flags. Both SHA-256
lists, raw sector verification and all 179,055 ISO payload comparisons passed.
ISO SHA-256 `48c03430c779d73a3f5d5e44db37a202ae5fa27cf62da1cc6e838522f540eb95`.
Kept images, staged disc, maps and logs. Removed readback, compilation scratch
and verified duplicate pack trees. Rechecked both checksum lists.

Warnings remain. Host sn76489.o targets macOS 26.0 while linked for 15.5.
GCC reports possible fallthrough in sor1_b54, signedness in sor2_draw and
sor2_item_pass and unused constants in sor2_sat_main. The linker reports
backward movement before .bss. The script places .uncached at a high alias.
llvm-readelf -l showed ordered, non-overlapping physical LOAD segments for
all four ELFs within High WRAM. SoR2 ended highest at 0x060f7a40.

Mednafen 1.32.1, muted run_bench.sh, -ss.cart none, NA region, 24 wall
seconds: final frame showed the launcher shelf with SoR1 USA selected and
SoR3 locked. This checks boot only. No gameplay, timing or hardware claim.

## 2026-12-31 — Sanitizer startup and complete host suite (Host)

macOS 26.5.2 arm64, Python 3.12.7, pytest 9.2.0. Apple Clang 17's
`-fsanitize=address,undefined` empty main stalled before entry. macOS sample
showed ASan examining dyld mappings, allocating through Block_copy and
re-entering initialization while holding its lock. Homebrew LLVM 23.1.8
selected in the virtual environment passed both doctor probes within the
unchanged timeout. Deliberate signed overflow and heap overrun each produced
the expected diagnostic. [Setup and rollback](docs/project_checks.md#macos-sanitizer-startup-timeout).

First complete run: 1,111 passed, one failure, one skip. LLVM diagnosed two
definitions of g_wram in the SoR2 options fixture and linked memory module.
Removed the fixture definition and verified both compilers with the original
assertions. Restored ymfm source, license and README from shared-local
(24 SHA-256 checks passed). The synthetic SoR3 sound test then passed.
Plex health passed after the read. Final `./invenv.sh pytest -ra --durations=10`
with a fresh cache passed all 1,113 tests in 553.41 seconds. No skips.
Optional SH-2 GCC and xorriso were absent from PATH. Host results only.

## 2026-12-31 — Storage baseline (Host)

On macOS arm64, matched EXP-0104 metrics and five probe hashes, verified nine
Yaul layers against the pinned manifest and archived the Janus installer and
probe evidence with a manifest, restoration notes and SHA-256 checksums.
Verified on the destination and compared probe members to the source before
removing expanded SDKs, downloads, caches and archived scratch. Build allocation
fell from 2,610,348 to 110,352 KiB (du -sk, including validation logs).
Transferred 172,491,215 bytes including metadata. Retained Blink and GNU Make
for host probes, stage packs and reference evidence. Matching payloads in
separate test paths or pack slots are still meaningful.

All existing project archive checksum lists passed, including the shared inputs
and seven sign-off kits. All 16 disc images had distinct hashes. Nextcloud
exposes the same volume. No remote deletions. Plex health passed.
Restore into empty scratch per the private dated EXP-0104 README and the
[replay notes](research/experiments/EXP-0104/replay.md). Restore policy edits
before commit with git restore on the edited tracked files only after checking
the diff, or revert the policy commit after publication.

Python 3.12.7 and Apple Clang 17: project_check board, the plain C11
probe, storage dry run, scoped Ruff and mypy checks and ten project/storage
tests passed via ./invenv.sh. Optional SH-2 GCC and xorriso absent from PATH.
Doctor failed its 15-second ASan+UBSan timeout. A standalone empty C main
with the same flags also spun in ASan initialization before main (sampled
with macOS sample). The broader pytest run was stopped after 117 passes in
198 seconds during audio analysis. No full-suite or console claim.

## 2026-12-31 — M4.2c-queue: what has to be lifted from *SoR3* (Host)

- [Record](research/m4.2-sor3-enumeration.md), [queue](research/m4.2-lift-queue.tsv), [triage](research/m4.2-never-ran-triage.tsv). 57,357 instructions of the USA's program and 3,142 that only Japan has, without the sound driver: 160 batches in 15 waves, each with files of its own. No code is lifted yet.
- Everything that ran on the 22 routes (51,047 instructions in the USA, 51,176 in Japan, 47,289 in Europe) lies in the manifests. 7,576 of the queue's instructions ran on no route of any edition, those of 6.0, 7.0 and door 8 of 5.3 among them. About 110 entries in each edition are reached by nothing and stay out.
- Little can be reused: 85 routines (2,193 instructions) are at least half alike to one of *SoR2*'s lifted ones.
- `verify_coverage.py` takes `@routine JP $......`. Where Japan's code differs from the USA's (200 rows), a function needs both tags.
- Review round 1 (2 reviewers, 14 issues, all confirmed): the object passes now come after all handlers, eight states of kind `$B8` were missing, the size gate's count now knows the stages' entries, and routines split in one edition only are joined.
- Review round 2 (four small issues, all confirmed): the USA's handler of kind `$68` (`$0081CA`) was missing among the needs of the object passes; `skips` now also marks ten routines whose code shows it. No count of the queue moved.
- Review round 3 (four issues, all confirmed): `waits` missed rows that a jump enters, `skips` those that jump into code with a mark. A walk of every live path with its stack (`stack_walk.py`) now gives the marks, and the traces also write the calls that were open at the wait: 63 rows wait, 6 more could; 42 can leave their caller. New column `values`: other numbers in instructions with a partner, 116 in 46 changed rows. The walk also found a fault of the original in `$015CCC`. No order or size in the queue moved.
- Review round 4 (three small issues, all confirmed): a sixth table read past its end (`$02D5CC`), one more call of Japan's `$028DE0`, 59 and not 60 waits shown in Japan. The queue is the same file.
- Review round 5 was clean. Round 6 (three issues, all confirmed): the tables that lead to code are now compared whole (`sor3_tables.py`): kind `$76` has another handler in Japan, as `$68` has. 27 rows got the mark `cut`: a data table that was not compared to its end. New: Japan's player states `$44` and `$56` lead astray, and six rows of Japan's (391 instructions) hang on a list that nothing names. Europe's untested values are listed.
- Review round 7 (two small issues, both confirmed): the comparison of the tables now also goes from Japan's side: 31 entries are Japan's alone, and three rows have a longer table there (`$013960` leads to 13 targets more). The queue is the same file.
- Review rounds 8 to 13 (ten small issues, all confirmed, texts only): an instruction counts for the nearest entry before it among those whose code reaches it; `callers` does not show who jumps into a row (look in `tails`), four more `JMP (A6)` with their ways back, and Japan's six doubtful rows are lifted in their batches like the others. The queue is the same file.
- Rounds 14 and 15 were clean: done. Next: `M4.2d-harness`.

## 2026-12-31 — M4.2a-image: room for *SoR3*'s larger program (Host, Emulator)

- [Record](research/m4.2a-image.md). `SOR3.BIN` alone may have 847,872 B and is staged from `0x00200000`; all other programs keep 400 KiB and `0x00250000`. *SoR1* and *SoR2* have the same size and `__end` as before.
- In Mednafen, on both cart settings, a padded stub of exactly that size and the two native games were started ten times in every order and left again. The stub's CRC of its own image was the disc's file's each time. A failed launch from the drawn shelf reads the covers again and goes on.
- The first form of that check was wrong: Yaul's start writes to `.data` before any code of ours, so it now runs in `.ctor`.
- Review round 1: no fault in the switch code; tests now see where each limit stands, and *SoR3*'s checks of itself have their own count. *SoR2* timed old and new on 16,000 ticks of play and on the start without input: the same late frames.
- Found on the way, old and new alike: without input *SoR2* halts as its demo begins, `no pack $084CD0` ([known unknowns](docs/known_unknowns.md)).
- For `M4.3`: *SoR3* must stop its sound driver before it leaves, since the launcher is staged over its core pack.

## 2026-12-31 — M4.2b-speed: *SoR3*'s data in Low WRAM is fast enough in Mednafen (Emulator)

- [Record](research/m4.2b-speed.md). One longest search with a cold list costs 232.70 cycles (limit 258), a line of Low WRAM 49.00 more than one of High WRAM (limit 50). The first run decided. Of a frame that is 3.5 to 4.0% on average and at most 17.6% (Modelled from the budget's counts); no share is over its limit, so the lift need not stop for speed.
- `saturn/spanbench/` holds the bench, `tools/saturn/spanbench.py` makes its list and the table. It is ready for the next console kit. A first image was not run: link-time optimization had moved Yaul's purge into the cached loop (D-170).
- The pass holds for this search only, over one aligned list of 12 B entries. Two reviewers timed *SoR2*'s `sat_spak_lookup_range` in the same bench: 404 cycles, 381 to 390 inline, a clear miss. The `M4.2` card now forbids it for the lifted code.
- Open: a console, and cold code ([known unknowns](docs/known_unknowns.md)).

## 2026-12-31 — M4.1g-songs: `main` with the packs and the disc merged in (Saturn emulator)

- [Record](research/m4.1g-sor3-songs.md), section 2. Review round 3 was clean. The player, its driver and the streams did not change with the merge; `sat_pak.c` did, but only in how it lists directories. `S3_12` and `S3_1C` run again on it pass on both cart settings.

## 2026-12-31 — M4.1f-disc: the full disc without the filler, on today's `main` (Host, Emulator)

- [Record](research/m4.1f-disc.md), section 5. The full disc is 366,700,544 B (349.7 MiB). Every file of its manifest is in the ISO at its size and CRC-32. In Mednafen, without a cartridge, the switch check passes, and the Sound Room plays the 44 samples with three *SoR3* cartridges and with Japan's alone.

## 2026-12-30 — M4.1e-packs: *SoR3*'s packs (Host, Emulator)

- [Record](research/m4.1e-sor3-packs.md). `tools/pack/pack_sor3.py` builds the packs from the budget's settled layout (`dcf58d28`), for any one, two or three cartridges. `verify_sor3_packs.py` reads them back: every stream equals what the cartridge's own 68000 code unpacks, every other entry the cartridge, every sample what its Z80 writes to the DAC, and the sizes and regions are the budget's. All seven sets pass; 105 faults planted in the real files were found.
- An edition's 141 packs do not fit the disc's file table and manifest as files, so each edition is one file (D-163). One more has its whole data for late reads. The packs are 16,384 B below the budget's sum in each edition, the edition file's own index counted.
- *SoR3*'s songs can be rendered from any of the three cartridges, not the USA's only; three songs were tried from the other two and are the same bytes.
- The disc with everything on it is 349.7 MiB of 700. In Mednafen, on both cart settings, the launcher starts and leaves all three programs, and the Sound Room plays the 44 samples and starts the 34 songs without an error. Nothing on the Saturn has read `US.PAK`, `JP.PAK`, `EU.PAK` or the files for late reads yet.
- The launcher could not read the first disc with all 77 songs: Yaul's directory reader loses a record that ends exactly on a sector's end (D-164). `SOR3_PACKS=1` added a small file that moved the records; `M4.1f-disc` has since repaired `sat_pak.c` and taken it out.
- Review found that the check took figures and lists from the packer or the layout; it now has its own, and looks in the cartridge for the reason of every byte that is in no pack.
- Done after 12 review rounds (2026-12-31). The last fault found was a unit test that needed a cartridge. Next: `M4.1g-songs` and `M4.1f-disc`.

## 2026-12-30 — M4.1e-budget, round 28: the new checks tried (Host)

- Whole run repeated with new recordings: JSON and layout byte for byte the same. Three planted mistakes (no graph, `MAYBE` empty, names' tiles left out) each stop the tool in all editions. One half of the second was not seen; the check now also asks that a stream a kind's code names is there in play. No figure changed. [Record](research/m4.1e-sor3-budget.md), section 1.
- Next: two reviewers on round 28, then `M4.1e-packs`.

## 2026-12-30 — M3.3-hardware: Colin accepts *SoR1* on the console (Hardware)

- Colin: "SOR1 can finish fully with no issues. The audio, whether streamed or synth, works fine." `M3.3-hardware` and the roll-up `M3.3` are Done ([record](research/m3.3-hardware-signoff.md), which also lists what he did not report).
- Later the same day: "SoR2 Stage 1 music plays fine now too." So a console takes the drive pause before each read. The cause of the earlier silence stays unknown.
- Colin lifted *SoR3*'s pause. Next: `M4.1e-budget`, the planted mistakes and review round 28.

## 2026-12-30 — M4.1g-songs: review round 2 worked in, `main` merged, all songs again (Saturn emulator)

- [Record](research/m4.1g-sor3-songs.md). `audio_gate.py --wraps 0` without `--keyed` said PASS for a song cut short or a recording that ends too soon. It now judges the end by itself. The 68 runs were always judged on it.
- `main`'s Streamed player is newer (`M3.3-stream`, D-167) than the one in those runs, so all 34 songs were run again on the merged code (`b2e66955`): 68 of 68 pass, and the player never had to try a play again.
- The loudest 100 ms beside the effects, up to 49.2 of 50 RMS, is the end of an effect, not the song; without effects the loudest is 23.9.

## 2026-12-28 — B3 compiler and SDK screen

[EXP-0104](research/experiments/EXP-0104/README.md) tested 23 units and 15 SH-2 probes. Keep Yaul -O2. GCC 14 produced identical probe images with either header set. No memory credit or SoR3 changes.

## 2026-12-28 — SoR3 stock Saturn plan (planning only)

[Execution checklist](docs/superpowers/plans/2026-12-28-sor3-stock-saturn.md) reconciles the independent US host study with the newer three-edition work on `m41-budget`. Start with design D and its single image. Check the stage 3 callers, two-phase 2.2 load and 4.6 to 4.7 transition separately. The US study used different player slots and table placement. Its margins cannot validate D. No implementation resumed or milestone closed.

## 2026-12-28 — Kit `SOR1-M33E`: the music fix, the menu song and the loading screen on one disc (Host, Emulator)

- Built from `d9383d96` and staged in `build/hardware-m33e-sor1/` ([sign-off](research/m3.3-hardware-signoff.md)); it boots to the shelf on both cart settings, and a copy is on the homelab. Its first checks: do the games start (every read now begins with a pause of the drive), *SoR2*'s Stage 1 music, the menu song, the loading screen.
- Whole games on that code end on the cartridge's picture. *SoR2* drops 10 sprite lists when started from the shelf (8 and 9 before the menu work), with 48 and 47 late frames; *SoR1* is unchanged ([figures](research/m1.3-polish.md)).
- Next: Colin's run. All other work waits for him.

## 2026-12-27 — M4.1f-disc: the launcher reads every disc (Host, Saturn emulator)

- [Record](research/m4.1f-disc.md). Yaul's directory walk drops a record that ends exactly on a sector's end (D-164). `list_sector_read` in `sat_pak.c` now makes such a record's length one byte less, which keeps it; a sector without one is handed over unchanged. The host test walks a synthetic ISO 9660 disc and fails on the old reader.
- In Mednafen discs with 45 and 77 songs pass the switch check without the filler file, which is out of `build_collection.sh`; the 45-song disc with the old reader stops at `AUDIO/S3_02.ADP`. The 43-song disc without `SOR3_PACKS` passes as before.
- `jukebox_model.c` knows `SOR3/SFX_JP.PAK`: with Japan's *SoR3* cartridge alone the Sound Room plays all 44 samples.
- `saturn/liftbench` and `saturn/rendbench` do not build, and did not before this change: their scripts do not copy `boot_handoff.h`, `sat_cd.h` and `sat_cd.c`.
- Review round 1: the repair stands. The test's model now drops a dot before `;1` as Yaul does, and the test checks that sectors are handed over byte for byte; three wordings corrected.

## 2026-12-27 — M1.3-polish: a song on the shelf and a loading screen (Host, Emulator)

- [Record](research/m1.3-polish.md). *SoR2*'s Player Select plays on the shelf and the launch card, fades before a game or the Sound Room and comes back after. `Y` turns it off; the save keeps it in a byte that was reserved.
- The game's cover with a bar replaces "loading packs". Yaul clears both VDPs' memory at every program start (D-166), so the games now start through a version that leaves VDP2's alone.
- A launch takes 13 to 26 frames more, of which 16 are the fade: without a cartridge 9 to 10 beyond it for both games. Accepted.
- With `M3.3-stream` merged in, a drive that falls silent leaves the shelf silent, and the song comes back once the drive delivers again (not after an opened lid: Inference, in the record's Limits); a launch meanwhile starts the game (faults planted in the emulator).
- *SoR2* did not link after the merge (576 B over); the loading screen now shares the VDP2 registers that `sat_video.c` keeps. The gates ran on that code.
- Review: six rounds (3, 5 and 6 clean, gate met). Rounds 2 to 4 changed texts and two tests only. In round 6 a damaged song body, a cover pack that fails when read again, and the dying disc and the Japanese editions with 4 MiB did no harm in the emulator.
- Next: a look at both on the console.

## 2026-12-27 — M3.3-stream: the streamed music comes back after a read that brings nothing (Hardware report, then Host and Emulator)

- Colin's clip: *SoR2*, first level, HARD, 4 MiB cartridge, no music. The ring's last 128 ms repeat, so nothing filled it any more (Inference: `Streamed`). Which read failed, or whether the 68000 stopped, is not known.
- The old code never started a song's play again. Now it is tried again at the sector where it was, 0.5 s after the block says that the drive is paused with nothing in the buffer, or after 5 s without a sector; an empty FIFO is silent; the pause menus show a line after a fault ([EXP-0103](research/experiments/EXP-0103/README.md), D-167).
- With faults planted in the emulator (refused, silent, silent in several plays in a row, short; both games, both cart settings) the music goes on where it was, and no frame is late for it. In whole games without a fault every late frame and dropped list is where it was before: *SoR2* 48 and 8 without a cartridge, 49 and 9 with 4 MiB; *SoR1* 42 and 1.
- Review round 1: the first version called a play dead after 1.5 s, which would have thrown away slow seeks; now 5 s as before, or 0.5 s of "paused" with an empty buffer. The old play is paused before a new one, one refused sector no longer costs a play, and a pause, a fade or a pack that comes during a start is kept.
- Review round 2: the same hazard was left in the packs' and whole reads' second plays. Now `sat_cd_play` itself pauses the drive, in one place for all. On that code: *SoR2* whole, 4 MiB, 47 late frames (two of the 49 gone, none new) and the same 9 lists; *SoR1* whole, no cartridge, the same 42 and 1.
- Review round 3: that pause's refusal was thrown away; now it fails the play (step 0 on the error screens). All other ignored results of `sat_cd.c` were looked at: one more could give wrong sectors, a refused filter reset before a play without the range, and is mended. On the final code *SoR2* whole, 4 MiB, has 48 late frames (the 49 without one, none new) and the same 9 lists; *SoR1* whole, no cartridge, is unchanged (42 and 1).
- Review round 4: no change of the code. Written down as open: every CD read now needs the block to take a pause, which no console run has shown; if it does not, no game starts and the error screen shows step 0.
- Review round 5: how an error screen tells a block that refuses only the pause (`cd first 0`, `faults 4`) from one that refuses more is in [known_unknowns](docs/known_unknowns.md). No code changed.
- Review round 7: the clip laid against pictures of the cartridge's game. It is in the level's first part, about 23 s after the song's play, so the play at the loop (144 s) is excluded unless a life was lost. A block that does not go on after its first full buffer would end the music at about 22 s: the best lead for the next kit, an Inference. The final code should mend that case if the block then says "paused" (Inference). Two figures corrected (the loop is at 149.6 s, not 150.7; 88 shows at 22.6 s, not 24). No code changed.
- Review round 8: the clip's timer changes 1.3 s after its start, not 1.1 s; "about 23 s" stands. How the time of the full buffer was measured is put right, and that part of the record is shorter. No code changed.
- Review rounds 9 and 10: clean, gate met. In round 10 a reviewer planted a block that stops by itself at its first full buffer in `S2_00` (Emulator, 4 MiB, reviewer's own copy): the old code's music ends after about 21 s and then repeats every 128 ms, as in the clip; the final code plays again 33 VBlanks after the last sector, with no gap, also when the block stops at every full buffer. It shows what such a fault sounds like, not that it is what happened. *SoR1* whole with 4 MiB is unchanged (42 and 1).
- Next: a kit with it, and Colin's look at the pause menu if the music goes off again.

## 2026-12-27 — M4.1g-songs: *SoR3*'s songs in Mednafen (Saturn emulator)

- [Record](research/m4.1g-sor3-songs.md). All 34 songs play as the host decodes them, on `none` and `extram4`: 68 of 68 runs pass. The first run of all failed `S3_21`, through two faults of the gate, now mended (its left channel comes in after 8 s; its treble is over the limit against an exact interpolation, which the slot does not do).
- `songs_gate.sh` takes `GAME=3`. Songs that do not loop are compared to their end, and 7 s of silence must follow. *SoR1*'s and *SoR2*'s rules are as they were.
- `S3_12` failed because its rejoin fell just after a drum and three notes begin, where the rule on steps cannot tell the music from a click. The loop now begins 4 frames later, and `S3_19`'s, which failed at 2 of 50 sampling positions on the host, 2 frames later. The music is the same, the rule unchanged. Nobody has listened.
- Two streams have new hashes; `local/m41-audio/streams` must follow at the merge.
- Review round 1 corrected: the gate timed a song that does not loop once, 2 s in, so that a sample lost later in a low-pitched song passed. It now holds the time in every 100 ms, in each channel, and the nine songs were run again: 18 of 18 runs pass, with no 100 ms off the time. The table's residual was the one at the start of a looping song; the worst beside a seam now has its own column (`S3_13` -44.2 dB is the worst of all).

## 2026-12-27 — M4.1e-budget: does *SoR3* fit, and how? (Host)

- [Record](research/m4.1e-sor3-budget.md). `tools/pack/sor3_budget.py` plays the 22 games of M4.1c and 754 short asked-for runs, and lists every asset with its users in the three editions. It fails if a run used a byte at a place whose packs do not have it, if a place uses art or animations of a kind that it does not name, or if a byte of the cartridge is in no pack and no list.
- By the model it fits (Modelled): 827,392 of 847,872 B of Low WRAM at the worst moment, 2.2 after its set-up; 2.2 must be loaded in two steps. Axel's and Blaze's art is larger than a slot of 160 KiB (D-161).
- With the program's tables in Low WRAM and a list of the packs' spans in High WRAM, one program for all editions fits (Modelled; the margin is in the record, section 6). No overlay is needed. This reverses M2.2c's "`g_core_pak` must stay in High WRAM" for *SoR3*; it must be timed on a Saturn.
- Review round 1 corrected: 11,264 B of hit boxes were missing from the tables, enemies' art and animations from the demos, battle and screens, and searching the packs from the cost in speed. Round 2: 576 B of art in 1.2, the first screen, and stronger checks of the record; the list of spans leaves out what another span holds; the decisions for Colin are two and stand alone. Round 3: a table lost from the core is no longer taken for code; the options for the code are charged alike (list of spans, test logs). Round 5: a place's streams and plain data are packs apart, which takes 2,048 B more at the worst moment; the layout file explains itself; 6.0 and 7.0 get no packs, and round 6 put what only they use, but for program code read as data, into the lists of what no pack has. Round 9: the tool stops at a wrong cartridge, a failed run or a step left out.
- An effect plays at most 21,001 of the white noise's 57,337 samples (D-162). With 16,384 of them at `0x7C000` all 44 samples fit in every edition.
- Colin decided on 2026-12-27 ("Yes to both"): *SoR3*'s tables in Low WRAM with a list in High WRAM and one program for all editions, and the shorter noise for *SoR3* only. The exact regions follow from that; the order of the reserves is only recommended, and he is asked before the work goes further if the size or the speed misses the estimate. No Saturn build was made; size of the code, speed and the sound of the noise are not measured. Review round 11: `M4.2` now owns raising the 400 KiB image limit for *SoR3* and, as Colin was promised, measures size and speed before the bulk lift. Round 12: that gate has unit costs, a machine and a rule for a miss, all in the `M4.2` card. The packer's author found two faults in the JSON: 2.2's fourth pack was not counted beside a neighbour and on the disc (2,048 B), and the most a section takes with its players left out an enemy's art that a player's pack also has (2.2: 794,624 B, not 739,328). Round 16: on the disc, the two lists of what no pack has and `SFX.PAK` lacked their indexes, and the core was counted as its whole region; one function now counts every pack, and none of the 142 built ones is larger (three editions 19.2 MiB, not 19.1). No conclusion and no byte of the layout changed.
- Review round 18: what the sound driver reads (`$1A8000`–`$1CFFFF`) was in no pack and no sum. Asked for each song and effect alone, the driver reads its tables, the table of requests, the entry itself and, in five songs, `$000004`–`$000007`. Tables, requests and effects (7,983 B and those 4) are now in the core, 96 KiB for 92; the section has 304 KiB for 308, from `0x00283000`; the 36 songs (113,774 B with the index) lie whole in the music's ring, in `Synthesized` only (read in the code, not run). The worst moment leaves 20,480 B, not 24,576; the code's margin is 8,653 B, not 8,725, for six more spans in the list; the packs of three editions are 19.5 MiB. With the driver counted, searches and lines cost 3.8 to 4.2% of a frame on average in `Streamed` and 4.0 to 4.3% in `Synthesized` (worst 18.1 and 19.3%, Europe). The tool now stops at a pack larger than its region and at a missing route.
- Review round 22: a place's packs had only what its own edition's runs used, so Europe's character select lacked Roo. Now what one edition's runs used counts for the others if they have the same bytes, and each section's own object lists are read from the cartridge (5.0 lacked `$2A`, `$2C`, `$30` and a stream). The USA's and Europe's places now have the same contents but for 8 B; Japan's differ for reasons named in the record. The character select never draws Ash or Shiva (code and runs). Shiva is out of mode `$24` in the USA and Japan, Zan out of three demos: both were leftover objects. The sixth demo, 0.0, was missing. An edition has 145 packs, the three 20.0 MiB. The worst moment still leaves 20,480 B; the list has 1,003 spans for 1,000, so the code's margin is 8,617 B, not 8,653.
- Review round 23: the object lists named every kind, but the lists themselves were packed only as far as a run had read them (Japan's 5.7: 104 B; 5.0: 768 B). The tool now takes each section's lists whole, with the tiles and palettes that they name, and stops if a byte or stream of them is in no pack. Looking for the same fault elsewhere found 5.0's lists of tiles and maps by floor: the fourth floor's six streams were in no pack, four of them unknown until now. Gaps up to 256 B in tables and fonts are filled by position. What is still only as read is listed in the record, and `M4.2` owns it. 20,480 B free stay; the longest list has 995 spans for 1,003, so the code's margin is 8,713 B (Colin was told 8,617 on 2026-12-27); still 145 packs, 52 of them changed in each edition; 20.1 MiB for three editions.
- Review round 26: a reviewer's runs with random pairs of players found names of the status bar and Zan's kind `$84` in no pack. Both are now taken by format: all seven players' names, the enemies' and bosses', what containers hold (one sort by the character), weapons that a first action draws. 141 more asked-for runs: CONTINUE with a change of character in every section, which puts each of the seven in each (but for four in 6.0 in the USA and Europe, which no game enters), and a battle in each of its ten arenas. They found a third gap: only the first arena had ever been run, and the others' scenery was in no battle pack. A battle now counts as its arena's section and has no packs. They also showed that each step at CONTINUE changes the figure at once (a task for `M4.3`). 20,480 B stay; the list has 996 spans for 995, so the code's margin is 8,701 B, not 8,713; 141 packs an edition for 145; 19.8 MiB of packs for three.
  The coordinator decided on a safety net, for runs can never prove that nothing is missing: the shipping program reads what no open pack has from a file with the edition's whole data (13.7 MiB for three; the disc 352.8 of 700) into four slots of 4 KiB, waits and counts it; a verification build stops. Worked out on paper in the record's section 8; nothing built.
- Review round 27: two reviewers' seven points are mended, and the tool now reads the program itself (`tools/pack/sor3_code.py`): kinds as a graph over all constant writes, every constant address, and a sorted list of what no pack has. It found `$9E` in 20 sections, `$96` to `$9A` in 6.2, Japan's `$8A` in three. 8,629 B of High WRAM to spare (8,701 before), 20,480 B of Low WRAM as before, disc 353.0 of 700 MiB.
- Review round 28: the code's size is counted anew from kit `SOR1-M33E`'s images, built again byte for byte, each symbol by its source file (`research/m4.1e-probes/owners.py`). What is not the game takes 107,280 B, not 77,914, and is now counted once, not multiplied with the game's code. The tool now finds a stream asked for by number behind a branch (22 and 27, one more each; mode `$44` had it), names the places that must have what the others may lack, and stops if they do not. No pack changed.
- Review round 29: round 28 had left *SoR2*'s 68000 sound driver out of the bytes and not out of the instructions, and dead entries in. Now game and driver are counted apart and classes a and b are out: the game's code takes 8.43 (*SoR1*) and 8.47 B an instruction (*SoR2*), the driver 4.73 and 4.03. The margin is in the record, section 6.
- Review round 30: one rule counts the instructions of all three games, those of the tagged entries, so *SoR2*'s rate is 8.56, not 8.47, and about 19 KB of High WRAM are to spare. The gate no longer judges the size by a few hundred instructions, which spread too widely, but by a running total against the rate at which one program no longer fits, 8.86.
- Review round 31: only the gate's text. The size total decides from about 20,000 lifted instructions on, over 8.86 B; earlier totals are only reported. The table that keeps functions in the link names only those that no lifted function calls yet. The rest of the image is judged after the lift.

## 2026-12-26 — M4.1c-routes: recorded games of *SoR3* (Host)

A look-ahead bot recorded 22 routes from power-on (`research/m4.1c-routes/`); `replay.py` reproduces each one's work RAM twice, with 0 faults. Together they run 51,047 of 60,227 instructions (USA), 51,176 of 59,870 (Japan) and 47,289 of 60,227 (Europe). The timer in 5.0 chooses stage 6 or 7. The source of `+$DF` was read in the code. 5.3 was not reached: walls stop the players before doors 7 and 8. `us-shiva` finishes the game without held life.

## 2026-12-26 — M4.1d-sound: *SoR3*'s sound driver, songs and samples (Host)

- [Record](research/m4.1d-sor3-sound.md). `tools/audio/sor3_sound_log.c` runs the cartridge's driver and its Z80 program alone. In 43 requests, 9,000 frames each, its FM and PSG writes are the same as Genesis Plus GX's.
- One driver, one set of songs for all three editions (D-158). All 34 songs that are asked for are rendered and checked: 130.0 MiB.
- Corrected in review: `$11A` and `$121` seemed silent, and other songs lost their first instruments, because the log tool asked right before a tick; the Z80 then drops the first block. The game asks earlier.
- `S3_0B` is rendered after `$10A`, as in the game: three of its notes sound with what the song before left in the chip. `S3_15` is rendered after `$101`: older songs leave the vibrato of its first notes, in 28 ways in 109 recorded starts; the stream has the commonest (24). The other 29 songs that the recorded games ask for sound as in their streams, up to a fade or pause (`chain.py`). The record's "As it is" lists what a C driver must copy, such as drums that restart an effect's fade.
- Open for `M4.1e-packs`: the samples do not all fit beside the white noise.

## 2026-12-26 — M3.3-console: what Colin's console showed on the second kit (Hardware, then Host and Emulator)

- The menu loads and games start (Hardware). Colin played *SoR2* through with the 4 MiB cartridge: no slowdown, and no fault but the ones below.
- A broken line of old sprite pixels, at row 191 in *SoR2* and about as low in a photo of *SoR1*: a console's VBlank erase ends sooner than Mednafen's (D-155). The clearing polygon begins at row 176 now. In the emulator the kit drops more sprite lists in a whole game than the day before: *SoR2* 8 (4), in Synthesized 24 (16), with Display Original 276 (163), *SoR1* 1 (0). With Display Original it is mostly the taller clearing, in Streamed that and the new disc reads alike; Synthesized was not split ([EXP-0102](research/experiments/EXP-0102/README.md)).
- Plane A 8 dots too far right (Stage 2's truck, two of the three STAGE CLEAR rows): our VDP2 cycle pattern broke the manual's table 3.4 (D-157). A test holds the pattern to the table.
- Missing hit sounds: the cartridge's own priority rule (D-156). Kept, Colin's choice.
- *SoR2*'s options now offer VERY EASY and MANIA without the button code (Colin's wish). No recorded route had played either level, so the native game was held against the cartridge with the level set in work RAM:
  VERY EASY (`1p-brawl`) and MANIA (`1p-brawl`, `2p-ab-brawl`) from each of the eight stages, 40,000 ticks each, life held: 24 runs, 0 ticks differ.
- MANIA's speed in the emulator (code of `251fd636`, no cartridge, Streamed, two players, life held). `2p-ab-brawl` with MANIA picked in the options, 141,300 frames, never leaves Stage 1: 11 late frames, 0 sprite lists dropped.
  The same fight begun in stages 3 to 8, 40,000 frames each: 11, 9, 9, 10, 10 and 10 late frames, of which 8 or 9 a run come before frame 2,700 (boot, menus, the stage's load); lists dropped 0, 1, 0, 0, 6 and 1. Every last picture equals the cartridge's.
- The review found that "Cannot load LAUNCHER.BIN" could not be read after play in either game: the renderer's registers hid the text. Mended, and seen in the emulator in both games ([EXP-0102](research/experiments/EXP-0102/README.md)). The kit with it is `SOR1-M33D`.
- Colin played *SoR1* on the console with `SOR1-M33B` up to just before the final boss, where he lost: "I think the game works fine" (Hardware, one console; that kit still has the two picture faults). The last fight and the ending have not been seen on a console.
- Next: Colin's run of `SOR1-M33D`. Neither picture change has been on a console.

## 2026-12-26 — M3.3-hardware: the console could not read the collection's first file (Hardware, then Emulator)

- Colin ran `SOR1-M33` on the Saturn: the program starts, finds its cartridge and Backup RAM and reads the disc's root directory, then says `MANIFEST.BIN unreadable` ([EXP-0102](research/experiments/EXP-0102/README.md)).
- libyaul's filter commands return too early (D-154). That fits the failure but is not proven to be its cause.
- `src/common/sat_cd.c` does every read now: it waits for each command, tries again, and shows the failing step on the error screen.
- Next: Colin's run of the new kit.

## 2026-12-26 — M4.1a-ref: what a tool must know to drive the three *SoR3* cartridges (Host)

- [Record](research/m4.1a-sor3-ref.md), with each address for the USA, Japan and Europe and a run behind it: boot, menus, stages and their branches, players, enemies, pads, unpackers, sound requests. Probes in `research/m4.1a-probes/`.
- The host reference runs *SoR3* now: life held, stages chosen at the start, the Z80's acknowledgement stood in for. *SoR1* and *SoR2* run as before (seven whole comparisons equal).
- The music and effects run on the 68000, not the Z80 (D-062 corrected).
- Review: 44 rounds, 8 of them clean. Most late finds were figures of one run given as a rule; the record gives the mechanism instead.
- Next: `M4.1c-routes` and `M4.1d-sound`.

## 2026-12-26 — M4.1b-editions: how far the three *SoR3* programs differ (Host)

- `tools/decomp/editions.py` pairs the routines and the data of the USA, Japanese and European cartridges. One `SOR3.BIN` can hold all three ([record](research/m4.1b-sor3-editions.md), D-153).
- The code is the risk: even the USA alone does not fit *SoR2*'s layout at the rates of the finished games. An estimate; nothing was built.
- Review: 16 rounds. Late finds: a second limit (400 KiB for the image) left out of the conclusions, blank bytes counted as data, eight samples that differ, and a sound driver that stood still in the runs.
- One gap known in the tests: lowering the search limit in `editions.py` (`0x20000`) fails none.
- Next: `M4.1a-ref`, then `M4.1c-routes` and `M4.1d-sound`.

## 2026-12-26 — M3.3-emulator: *SoR1* whole in the emulator, and its console kit (Emulator)

- `SOR1.BIN` is the native game by default. 15 whole games to an ending, both editions, sound modes and cartridge settings: work RAM and picture equal to the
  reference's, no audio starve, no late frame in a stage ([record](research/m3.3-sor1-verification.md)).
- For Colin to accept: 38 to 51 late ticks a game at screen changes, and a few VDP1 overruns.
- Two clean builds are the same byte for byte, and a reviewer's own build was the kit's image.
- Review: 11 rounds. Late finds: two figures from runs before the last program change, and a console check that opened the lid where no data is read.
- Not run on a Saturn. Next: `M3.3-hardware` (Colin), and `M4.1`.
- The kit is on the homelab for Colin's test: `Archives/StreetsOfRageCollection-Saturn-2026-12-26-m33-sor1-test` ([sign-off record](research/m3.3-hardware-signoff.md)).

## 2026-12-26 — M3.3-audio: *SoR1*'s music and effects, both ways, in the game and the Sound Room (Emulator)

- The cartridge's sound driver runs in the game: Streamed plays the songs from the disc with live effects over them; Synthesized makes everything on the Saturn's sound chip.
  The pause menu changes between them, and the Sound Room plays *SoR1*'s 58 entries both ways ([record](research/m3.3-audio.md)).
- Three findings about the sound chip and its processor: D-150, D-151, D-152. The shared fixes are in *SoR2* as well.
- A reviewer found that every read of the timer could be torn by an interrupt; each wait now reads it with interrupts masked.
- Not run on a Saturn. Review: 10 rounds. Next: `M3.3-emulator`.

## 2026-12-25 — M3.3-video and M3.3-user: *SoR1*'s pictures, controls, editions and saves (Emulator)

- No late frame in play in three whole games, `Smooth` and `Original`; 780,736 host pictures and 59 emulator checkpoints right ([record](research/m3.3-video.md), D-148).
- The last picture fault came from a reviewer's note: a commit longer than a VBlank ran into the shown picture at two changes after the ending. The display is off for that frame now. *SoR2* was not measured for it.
- Pause menu, control profiles, the back-attack button, both editions, 50 Hz pacing, scores and stages in `SOR_COLL_01` ([record](research/m3.3-user.md), D-149).
- Review: 6 and 8 rounds. Not run on a Saturn. Look at on the console: the black frame of a screen change may show the new screen's lower part early.
- Next: `M3.3-audio`, round 2.

## 2026-12-24 — M1.3-sound: the Sound Room (Emulator)

- The shelf opens a screen that plays every song on the disc: *SoR2*'s 26 Streamed and Synthesized, *SoR1*'s 17 Streamed, with titles,
  composers, clock, loop counter, level meters and samples ([record](research/m1.3-sound.md), D-147).
- Longest frame 1,235 of 1,500 FRT/128 ticks in 51 minutes of Synthesized play; none late. The loop's 8 seams are seamless on the recording.
- The games' programs are byte for byte what they were.
- Not run on a Saturn. The effects of the FM and PSG channels are not offered yet. Review: 13 rounds. Next: `M3.3-audio`.

## 2026-12-24 — M3.3-load: *SoR1* whole on the Saturn build, packs read once at boot (Emulator)

- After boot only the music reads the CD. Whole `1p-axel` and `2p-good-ending`, eight stages and an ending each, end with work RAM and
  picture equal to the reference's on both cartridge settings ([record](research/m3.3-load.md)).
- Every late frame of both games is listed with its cause: 433 and 1,097 (1,152 in the last build), mostly the picture's transfer in Stage 3. For `M3.3-video`.
- The cartridge is itself dark for 16 to 54 frames at screen changes; the Saturn takes 2 to 23 (D-146).
- Not run on a Saturn. Review: 10 rounds. Next: `M3.3-video` and `M3.3-user`.

## 2026-12-24 — M1.2: the shelf and the launch card (Emulator)

- The launcher opens on a 3D shelf: three boxes over a night city, a card with edition, start stage, audio, display, timing,
  buttons and high scores ([record](research/m1.2-shelf.md)). It offers only what `MANIFEST.BIN` marks playable: a native game with all its packs.
- Longest shelf frame 957 of 1,500 FRT/128 ticks, none late, on both cartridge settings. The card's choices reach the game and
  survive a restart; a failed launch stays on the shelf; foreign saves are untouched.
- A build with `PAD_SCRIPT` still gets the M0 text shelf, so the older gates run as before; `PAD_SHELF=1` scripts the 3D one.
- Not run on a Saturn. No menu music yet. Review: 10 rounds. Next: `M1.3-sound`, then `M3.3-audio`.

## 2026-12-24 — M3.3-slice: the first native `SOR1.BIN` plays Stage 1 in Mednafen (Emulator)

- `SOR1_SLICE=1 saturn/disc/build_collection.sh` builds it (off by default). At 14 checkpoints of 4 routes, up to the start of Stage 2, work RAM and
  picture equal the reference ([record](research/m3.3-slice.md)); music streams, no sound effects yet.
- 12 late frames to the end of Stage 1, one pair of them in play. Three are late only by the `INTBACK` wait after a late commit (D-111).
- Known fault: the character profiles in `attract` are cut off (planes 128 cells wide); `M3.3-video` fixes it.
- Review: 6 rounds. Next: `M3.3-load` (in work), then `-video` and `-user`; `-audio` also needs `M1.3-sound`.

## 2026-12-24 — M3.3-sounddriver: *SoR1*'s sound driver as native C (Host)

- `src/sor1/sound/` makes the cartridge driver's work RAM and device writes, in order: 79 requests, their pairs, each song
  under effects, random mixes and the 19 routes, 0 differences ([record](research/m3.3-sor1-sound-driver.md), D-145).
- Its review found that the first version of the test overlapped fewer sounds than it said, and never played the late parts of
  long songs under effects. Widened; still 0 differences.
- Not run on an SH-2. `M3.3-audio` connects it to the Saturn's sound hardware.

## 2026-12-24 — M1.1: launcher art and the gallery packer (Host)

- 17 clean-room pictures (covers, spines, backs, font, icons) and `tools/pack/pack_gallery.py`: every collection disc now has
  `/GALLERY/COVERS.PAK` (479,232 B), and a pack of pages for each game with files in `local/art/gallery/`
  ([record](research/m1.1-launcher-art.md), [README](assets/launcher/README.md)).
- Your own covers and pages replace or join them; a misplaced, misnamed or damaged file stops the build with its name.
- Every collection build now needs macOS `sips`. Nothing here has run on an emulator or a Saturn. Next: `M1.2` draws them.

## 2026-12-24 — M3.2c: the native *SoR1* equals the cartridge over whole games (Host)

- All 19 routes on their own console and on a Japanese one, the four Japanese routes on a USA one, and 480 random games
  (half on each console): work RAM and VDP equal after every tick ([record](research/m3.2c-sor1-campaign-parity.md)).
- `sor1_parity.sh` over all 807 entries, 19 routes, `MAX=32`: PASS, 13,048 mutants rejected.
- The first full run failed because of its caller: in `sh`, `ROUTES=... f` in front of a shell function leaves `ROUTES`
  set afterwards, so parity saw 4 routes. Run each step in a subshell.
- Its first review found that no random game had been cut from a Japanese recording, as the record said: the generator took the
  USA one. Corrected, and every run repeated.
- Its review closed after 5 rounds. The second found that the check's idle-pad fault unplugged the pad; now it lets the buttons go.
- `M3.2c` and `M3.2` are Done. Next: `M3.3-slice`'s review.

## 2026-12-24 — Song test: every looping song of both games passes (Emulator)

- `tools/saturn/songs_gate.sh` at `a87d9d60`, both carts: 25 *SoR2* songs (50 runs) and 13 *SoR1* songs (26 runs), all pass. The test now
  wants the same time in both channels (only `S2_17`'s run enforced it; review rounds 2 to 4 put one stricter rule on all of them, and the 76 kept reports meet it), and recordings wait for the emulator's own time.
- Not heard on the Saturn. `M3.1c-songtest` is Done after 8 review rounds.

## 2026-12-22 — M3.1c and M3.2a Done; M3.2b: 553 *SoR1* entries lifted (Host, Emulator)

- `M3.1c` closed after 18 review rounds, `M3.2a` after 14 ([ledger](research/m3-review-ledger.md)).
- The songs started with a step: ymfm's output at rest is 504, not 0. Taken away in the renderer; all
  17 *SoR1* and 26 *SoR2* songs rendered again. *SoR1*: 26 of 26 emulator runs pass. *SoR2*'s
  run is going on ([status](docs/known_unknowns.md)).
- `sor1_parity.sh` compiles each source once and checks entries side by side: 423 entries in about 9
  minutes, hours before. Its review found that a stopped run's objects reached the next one; fixed.
- `M3.2b`: 121 more entries merged; checked together, 1,501 mutants rejected.

## 2026-12-22 — M3.2a review gate met; M3.2b: first 226 *SoR1* entries lifted (Host)

- **`M3.2a` review:** 11 rounds with the same two reviewers found 36 issues, all fixed. Rounds 3, 5, 7,
  10 and 11 were clean ([ledger](research/m3-review-ledger.md)). The row waits for `M3.1c`.
- **`M3.2b` (started ahead):** 226 entries are in `src/sor1/game/` (`sor1_b01.c`–`sor1_b17.c` without 12–14,
  and `sor1_unpack.c`); 600 remain (20,574 instructions, 72 batches). Each entry passed
  `tests/parity/sor1_parity.sh` on its captures from the 19 routes, and each mutant was rejected.
  Not run yet: all entries in one pass at one commit, and `sor1_native_run.sh`.
- **`$01061C`** loads the Z80 program. It is left for the sound boundary of `M3.2c`.
- **`M3.1c`:** `tools/saturn/sor1_songs_gate.sh` streamed all 13 looping songs in Mednafen on both cartridge
  settings: 26 of 26 runs passed (Emulator).
- **Next:** finish `M3.1c`'s review rounds, then the remaining `M3.2b` batches.

## 2026-12-22 — M3.2a: SoR1 enumerated, harnesses and lift queue ready

- Question: is every *SoR1* instruction a route can reach known, and can lifted C be
  checked against it?
- `callgraph.py --game sor1` gives 1,425 routines and 26,185 instructions; the 24,499
  the nineteen routes execute are all in it. On the twelve routes recorded then, 6,601 were missing at first: *SoR1*
  dispatches through word tables whose base is in an address register.
- Every cartridge byte those routes read is in the packs (`sor1_reads.py`).
- `sor1_parity.sh` passes on the first three lifted routines over all nineteen routes and
  rejects every mutant. `MODE=reference sor1_native_run.sh`: the reference is at a
  frame wait on every tick and loses the census's 16 ticks.
- The lift queue has 823 entries in 86 batches and 16 waves. 190 entries never ran and
  are triaged. Uncertain: the 17 of class `e` have no route, so parity for them needs
  made-up inputs.
- Record: [research/m3.2a-sor1-enumeration.md](research/m3.2a-sor1-enumeration.md).

## 2026-12-19 — M3 SoR1 plan updated with SoR2 lessons; M3.1a Done

- **Planning:** Decomposed `M3` (*Streets of Rage 1*) in `TASKS.md` and `docs/agent_execution_plan.md` into `M3.1a`–`M3.1c`, `M3.2a`–`M3.2c`, `M3.3-load`/`video`/`audio`/`user`, `M3.3-emulator`, and `M3.3-hardware`, incorporating *SoR2* lessons learned (`INV-001`–`INV-005`, `D-115`–`D-138`, `EXP-0101`, `DOC-001`, `COV-001`, `PORT-001`). Promoted `PORT-001` to `Ready` off `M2.3-verify` while `M2.3-hardware` awaits Colin's console sign-off.
- **`M3.1a` (Host, no ROM required):**
  - Added clean-room Mega Drive Nemesis tile decompressor (`tools/pack/nemesis.py`, normal + XOR modes, inline `0b111111` escapes, short-EOF Huffman handling, exact consumed byte count, strict errors).
  - Added synthetic tests (`tests/unit/test_nemesis.py`), including an unbanked `$019B` DAC table lookup check using `tools/pack/sor2_dac.py` (`D-022`).
  - Added `DATA_REGIONS["sor1"] = [(0x000000, 0x000200)]` to `tools/decomp/callgraph.py` and confirmed `tools/decomp/verify_coverage.py` handles `sor1_outside_slice(` and `@routine` tags generically (`tests/unit/test_decomp.py`).
- **Verification (Windows Host, CLANG64 via `invenv.sh`):**
  - `pytest -q`: `600 passed, 2 skipped` (macOS-only multi-arch skips).
  - `ruff check .`: `All checks passed!`
  - `ruff format --check .`: `244 files already formatted`
  - `mypy`: `Success: no issues found in 150 source files`
  - `python -m tools.project_check board`: exit `0`.
- **Next:** `M3.1b` (`Ready`, requires `local/inputs/streets-of-rage-world.gen`, absent in this checkout) and `PORT-001` (`Ready`).

## 2026-12-17 — EXP-0101: the collection disc did not load on the console; CD reset at boot, kit re-staged

- **Symptom:** Colin's Saturn with a Satiator did not load the
  M2.3-hardware kit. The staged image boots in Mednafen (USA and Japanese
  BIOS, full cache) and in Emir, so the fault is in what only the console
  has.
- **Leading cause (H1):** no executable reset the CD block. libyaul's
  sector read assumes filter 0 feeds partition 0, and the BIOS or the
  Satiator menu may leave other routing. In Mednafen, filter 0 routed to
  partition 1 without the reset gives the console's black screen; with
  the reset the disc boots (D-138).
- **Changes:** CD block reset and default standby in `sat_hw_init`, with a
  fallback; MANIFEST.BIN read on every launcher boot (a stale handoff from
  a reset or another image could steer loads); Stack-S `0x06001E00`; a
  `SAT_BOOT_TRACE` build that shows the boot stage as a colour.
- **Checks:** switch and bup-foreign gates pass on both carts; every kit
  image boots to the shelf; 20 three-reviewer rounds, the last two (19
  and 20, after the rebase onto the 2026-12-12 process-audit commits)
  clean. Round 12 found that H6 hangs the directory read, so the
  trace image shows grey instead of blue there.
- **Kit:** re-staged in `build/hardware-m23-sor2/` with the same folder
  names plus `SOR2-M23-TRACE`. The homelab copy of 2026-12-11 is stale.
- **Record:** research/experiments/EXP-0101/README.md.

## 2026-12-11 — M2.3-hardware kit on the homelab, printable checklist

- **Homelab:** the five images, the run sheet and a two-page checklist
  PDF went to the FileBrowser inbox as
  `Archives/StreetsOfRageCollection-Saturn-2026-12-11-m23-hardware-test`.
  The server verified 12 of 12 checksums.
- **Record:** the path and the undo are in
  research/m2.3-hardware-signoff.md.

## 2026-12-11 — M2.3-hardware Ready for sign-off

- **Images:** five staged in `build/hardware-m23-sor2/`. One is the
  candidate; four start in a single mode each, because this build has
  no mode menu yet: JP, Synthesized, Original, and a once-a-minute
  audio swap.
- **Run sheet:** `README.txt` holds the seven checks.
- **Record:** research/m2.3-hardware-signoff.md, with the checksums and
  an empty results table.

## 2026-12-11 — M2.3-verify Done (Host + Saturn emulator)

- **VDP1 drops accepted:** Colin accepted the remaining dropped lists
  (Saturn-only one-frame sprite holds).
- **Whole route on `extram4`:** the same as on `none`.
- **Gates:** `switch`, `bup-foreign` and `bup-full` pass on both carts.
- **Candidate:** staged at `build/hardware-m23-sor2/SOR2-M23/`, `.bin`
  SHA-256 `5dea7cc5…ec76`.
- **Next:** M2.3-hardware (Colin's sign-off).
- **Glitch:** Docker Desktop had stopped mid-session, so the first gate
  builds failed; restarted.

## 2026-12-11 — M2.3-verify: row-major sprite re-layout not kept (Saturn emulator)

- **Built:** one texture and command per sprite, with a cache. The
  pictures match and a host texel test was added.
- **Result:** worse on every variant, Streamed 4 → 33–62 drops. Copying
  textures to VDP1 VRAM adds up to 1,440 build ticks in crowded frames.
- **Kept:** reverted; the patch is kept in
  research/experiments/m23v-relayout.

## 2026-12-10 — M2.3-verify renderer round 1 (Saturn emulator)

- **Mednafen's VDP1 costs:** 16 cycles a command, 12 a line, 1 a pixel.
- **Pre-clipping off** saves 4 of the 12 cycles a line: Streamed drops
  7→4, Synthesized 26→16.
- **Tried and reverted:** driver frames after the commit (Synthesized
  worse: its SH-2 work overruns the frame).

## 2026-12-10 — M2.3-verify: VDP1 margin investigation (Saturn emulator)

- **Mechanism:** the plot starts at the commit and must end by the next
  VBlank-in, or the next list is dropped.
- **Probe fix:** in-VBlank VCNT read as about 284 lines over; real
  overruns are 32-42 lines.
- **Fixes:** the sound step runs after the commit (Streamed drops
  12→7, Synthesized 38→26). Original's clipped runs draw only their
  cells (304→270; pictures unchanged: C rasterizer test plus a Saturn
  picture at 24,938).
- **Left:** VDP1 fill and command time in crowded 2P scenes, which
  needs renderer work.

## 2026-12-10 — M2.3-verify steps 1-4 (host + Saturn emulator)

- **Default build:** the native SoR2 is now the default `TARGET=sor2`.
  The strict build passes: 26 streams, every pack, `SOR2.BIN` 332,000 B,
  no 68000 symbols.
- **Coverage:** 100% after two ledger fixes.
- **Host:** every whole-game route matches in USA, Japan, Europe and
  Europe at 50 Hz.
- **Saturn, whole 2P route** (Streamed and Synthesized, `none` and
  `extram4`, plus Display: Original): 0 starves, 0 residency misses,
  heap 0 B. VDP1 overruns and dropped lists: 18/12 Streamed, 44-48/38-40
  Synthesized, 338/304 Original, against 4/0 at 3043f2f.
- **Bisect:** the drop at 11,020 starts at M2.3-user step 2, but the
  frame's work and picture are unchanged. The plot only had 2 lines to
  spare, and step 2's layout and post-commit work tip it over.
- **Next:** a decision on the VDP1 margin.

Record: research/m2.3-sor2-verification.md.

## 2026-12-10 — M2.3-user Done (host + Saturn emulator)

Item by item against the execution plan's acceptance. With the native
SoR2, the CRC-fault flow passes every fault check on `none` and
`extram4`: 7 of 7 failures, two retry screens, and no game frame after
staging. Its progress check expects a stage the title-screen route never
reaches. The menu Return passes on `extram4`. D-136. Record:
research/m2.3-user.md.

## 2026-12-10 — M2.3-user step 5: 50 Hz Europe (host + Saturn emulator)

SoR2 Europe at 50 Hz reads the PAL version byte, passes its lock itself
and holds one Saturn frame in six. SoR2 has three PAL branches (D-135):
the lock, V30, and a sound-driver call every fifth frame. Natively,
every other byte matches the NTSC Europe reference on all routes. On
the Saturn, 9,000 ticks take 1,813 more VBlanks than at 60 Hz (1,800
expected), the picture matches, and no held frame commits late. Whether
a PAL console loses ticks (D-107) is still open. Record:
research/m2.3-user.md.

## 2026-12-10 — M2.3-user step 4: pause menu (host + Saturn emulator)

SoR2's own pause now brings up the collection's menu, drawn with VDP1
commands over the game: Resume, a QoL/Classic toggle per port, and Return
to Collection Shelf. Resume feeds the game the plain Start it waits for.
At tick 2820 the Saturn run matches the host's plain pause in picture
and work RAM, outside the sound driver's RAM and the stack. Return
flushes the save, and no game frame runs after staging begins. Record:
research/m2.3-user.md.

## 2026-12-10 — M2.3-user step 3: start stage (host + Saturn emulator)

The launcher's start stage writes SoR2's own first-stage option word
(`$FFFD0E`) after the cold start. Stages 2–8 run natively against
`run_mdrt --start-stage` for 9,301 ticks each. Saturn pictures of stages
2, 5 and 8 match (8 also on `extram4`). Stage 8 exposed a native read of
an empty held object from work RAM instead of the cartridge (D-134); it
is fixed, and all whole-game routes still pass. Record:
research/m2.3-user.md.

## 2026-12-10 — M2.3-user steps 1–2 (host + Saturn emulator)

Step 1: the launcher passes the saved controls and audio mode on, and
SoR2 uses them (QoL X equals B+C on the Saturn). Step 2: `SOR_COLL_01`
v2 (1,280 B) keeps SoR2's best-players rows as they are, per edition,
and the highest stage per character. The v1 move is host-tested. Seeded
runs and the four Backup RAM gates pass on `none` and `extram4`. Found
and fixed: after L+R+Start the launcher took held buttons as a press
and relaunched SoR2 (also in `e622221b`). Record: research/m2.3-user.md.

## 2026-12-10 — M2.3-region Done (host + Saturn emulator)

Pictures of SoR2 JP and EU on the Saturn: the story, both titles, the
select screen and Stage 1 with Sammy/Skate on the HUD. All match the
host with 0 differing pixels, Japan also with `extram4`. With step 4's
JP/EU-only build and the all-routes host runs, M2.3-region closes
(D-133). Next for SoR2: M2.3-user. Record: research/m2.3-region.md.

## 2026-12-10 — M2.3-region step 4: the JP/EU cartridge alone builds its editions (host + Saturn emulator)

A tracked recipe (copies from the JP/EU cartridge plus restored USA
addresses, no other cartridge bytes) rebuilds the JP/EU image without the
USA cartridge. Built from USA only, JP/EU only and both cartridges, each
disc passes its pack checks. The JP/EU-only `/SOR2J` is byte-identical to
the both-cartridges one, and its title matches the host. Record:
research/m2.3-region.md.

## 2026-12-10 — M2.3-region: hold states' D6/D7 modelled; all routes pass in USA, Japan and Europe (host)

The hold handlers' dead D6/D7 (the hit reaction's `move.b $49(a2),d6`
and the held states' `andi.w #$7F,d7`) now come out of the lifts. The
walk-off and line-up save them as the original does. Every route passes
natively in all three editions, the whole two-player route included.
Record: research/m2.3-region.md.

## 2026-12-10 — M2.3-region: every route in Japan and Europe on the host (host)

`sor2_native_run.sh EDITION=jp|eu ROUTES=all`. Europe's reference is a
lock-passed copy of the JP/EU cartridge (tools/host_ref/sor2_eu_lockpass.py).
Both editions pass every route but one, and keep the 10 lost ticks. The
exception is the two-player route at tick 75,180: two dead words that
the walk-off saves differ while the players hold each other. The native
lifts return neither register there. Record: research/m2.3-region.md.

## 2026-12-10 — M2.3-region: the JP and EU editions boot on the Saturn (Saturn emulator)

The disc carries the JP/EU packs as /SOR2J, and SOR2.BIN opens them for
SOR2_JP and SOR2_EU. In muted Mednafen the Japanese edition matches the
host pixel for pixel at the Kanji story, the *Bare Knuckle II* title and
Stage 1. The European edition passes its region lock and shows the
*Streets of Rage 2* title. Fixed on the way: the export title's tile map,
which false anchors had scrambled. Record: research/m2.3-region.md.

## 2026-12-10 — M2.3-region: Stage 1 matches in Japanese mode (Host)

The JP/EU edition branches, the Japanese story set-up and the kanji
writer are lifted. The JP/EU cartridge, rebuilt in USA addresses, now
also moves the art and sprite layouts it redrew (Blaze) past the image's
end. The native run on these packs matches the JP/EU cartridge on a
Japanese console from boot to the end of Stage 1 (15,491 ticks), with the
D-107 lost-tick rule agreeing on all 10 lag ticks. Record:
research/m2.3-region.md.

## 2026-12-10 — M2.3-region: SoR2's region lock; the JP/EU cartridge in USA addresses (Host)

SoR2 locks a Japanese console out of the USA cartridge and an export NTSC
console out of the JP/EU one, which INV-002 had missed (corrected). Colin
chose a native lock bypass for Europe at 60 Hz (D-132). A new tool
rebuilds the JP/EU cartridge in USA addresses: 116/116 LZ streams decode
to the JP/EU data, and the USA packer builds every pack from it. The first
native Japanese-mode run differs at tick 2: one JP/EU-only code branch,
and DMA source addresses the comparison must map. Record:
research/m2.3-region.md.

## 2026-12-10 — M2.3-region step 1: editions and the version byte (Host)

`SOR2_JP` (3) and `SOR2_EU` (7) replace `SOR2_JPEU`. SoR2's version
register now follows the edition (`$20` Japan, `$A0` otherwise), and the
host runner takes `--region j`. The USA host checks pass unchanged. In
Japanese mode on the USA cartridge the route matches the reference but
never reaches Stage 1; step 2 starts there. Record: research/m2.3-region.md.

## 2026-12-10 — Colin chose Q-001 (A) and Q-002 (d)

SoR2 Japan and Europe become separate editions (`SOR2_JP` 3, `SOR2_EU` 7)
with their own scores and unlocks (`sat_save_t` version 2). The 50 Hz
option paces logic at 50 ticks/s over 60 Hz output and defaults to 50
only for SoR3 Europe. `M2.3-region` and `M2.3-user` are Ready; `M1.2`
waits on `M1.1` only.

## 2026-12-10 — INV-002: edition, timing and save facts (Host)

All six cartridges' version-register reads are decoded, with the version
byte each native edition needs. SoR2 JP/EU code moves through three
routines with inserted code; the other 2,227 match or only move. SoR3
Europe is a 50 Hz build (speeds ×6/5), and a Saturn cannot select PAL
video, so "50 Hz" can only mean logic pacing on NTSC consoles. Q-001 and
Q-002 go to Colin with byte budgets (an 8th edition costs 88 of the 328
reserved save bytes). Record: research/inv-002-edition-timing-contract.md.

## 2026-12-10 — SoR2 mode switch: 0.57 s, no CD reload (Emulator)

A Streamed ↔ Synthesized switch now moves the SFX bank inside Sound RAM
(the sound reset keeps it) instead of reading SFX.PAK from the CD again.
The silence at each switch fell from 2.35 s and 3.2 s to 0.57 s on both
carts; the moved bank's CRC matches the pack, and the stream comes back
with 0 starves. Record: research/m2.3-audio.md.

## 2026-12-09 — SoR2 streams raised 4.7 dB (Host, Emulator)

All 26 streams re-rendered 4.7 dB louder (check PASS, loop points
unchanged, no clipping). Synthesized − Streamed fell from +4.7 dB to +1.0
dB median; the `S2_03` wrap stays seamless under effects.

## 2026-12-09 — SoR2 voice level: −12 dB, clipping gone (Emulator)

SoR2's Z80 samples were packed at unity, 12 dB above the YM2612's balance
(a full-scale DAC voice equals one full FM channel). At level 5 the
Streamed clip plateau (6,498 samples at ±27,648 on the 2P route) is gone.
With the voices quieter, Synthesized music measures about 4–5 dB louder
than Streamed. That gap is open.

## 2026-12-09 — M2.3-audio step 8: gates; M2.3-audio closed (Emulator)

The Streamed stream wraps and rejoins seamlessly under live effects, and a
395–402 s Synthesized soak shows no queue drops or waits, on both carts.
`audio_gate.py` gained an effects check, a mid-game play locator, a
locked-fit requirement and the soak; the locked-fit rule was added after
a run passed its seams on a fit that never found the stream. V8: no 68000
symbols. Console sign-off is Colin's.

## 2026-12-09 — M2.3-audio step 7: Sound Room provider (Host)

A game-neutral provider table (`sat_sound_provider.h`) and SoR2's
provider: 26 streams, 58 PCM samples, Synthesized through the native
driver, with a full sound reset on every mode change. Host tests cover the
audition rules and the table against `bgm_tables.json`; the launcher's
jukebox (M1.3-sound) is its first user.

## 2026-12-09 — M2.3-audio step 6: all 26 SoR2 streams (Host)

The full stream set re-rendered in five minutes and passes
`render_bgm_streams check` 26/26 without `PACK_ALLOW_FAIL`; every file is
byte-identical to its earlier render (M2.1b record, M2.2b slice). Stored in
`local/m23-audio` (116 MB, untracked).

## 2026-12-09 — M2.3-audio step 5: mode switch (Emulator)

SoR2 switches Streamed → Synthesized → Streamed mid-stage: on both carts the
0x5351 handshake took one try each way, the reloaded SFX.PAK bank's CRC
matched the pack, and the stream played again with no starves. Each switch
holds the game while SFX.PAK reloads (2.35 s and 3.2 s of silence); L and
R stop on the same sample. Synthesized is about 1 dB louder than Streamed
(step 4's 12 dB was against the raw render scale). Record:
research/m2.3-audio.md.

## 2026-12-09 — M2.3-audio step 4: Synthesized mode (Emulator)

SoR2 runs its whole native sound driver through `ym_scsp` and the 68EC000
sequencer, with the Z80's samples played from SFX.PAK on slot 31. A
448.8 s Mednafen run on the 2P route: the register queue never dropped or
waited, past the 380.4 s wrap point, and the late-frame list is the same as
Streamed mode's. A constant buzz in the last two minutes is the game
requesting one voice four times a tick, which the Genesis Z80 also
restarts. Open: Synthesized plays about 12 dB louder than the rendered
streams. Record: research/m2.3-audio.md.

## 2026-12-09 — SoR2 High WRAM room for M2.3-audio (Host, Saturn build)

CORE no longer packs the Z80 program the sound driver's reset copies
(the Saturn has no Z80), and `g_core_pak` shrank from 352 to 328 KiB.
The plain slice image now ends 28,624 B under `0x060F8000` (was 4,048),
against an 8–19 KB model for steps 4–8. All 12 host routes pass with the
native sound A/B at 0 differences. Record: docs/superpowers/plans/2026-12-09-m2.3-high-wram.md.

## 2026-12-09 — M2.3-audio step 3: live effects over the stream (Emulator)

SoR2's FM and PSG effects play in Streamed mode: the native driver's
effect channels run each frame and `ym_scsp_init_direct` maps YM channel 3
to slots 2/8/14/20 and the PSG to 28–31, written straight to the SCSP.
On the 2P route the late-frame list is unchanged and the stream never
starves; the sound step costs about 10 ticks more a frame. To fit High
WRAM, `ym_scsp`'s 8 KiB Z80 copy left the struct and the driver compiles
with `-Os`: 2,000 B left. On `ymfm`, 50 FM effects: median loudness r
0.974; 12 loud effects peak 4–9 dB higher (no 9-bit clip). In a Stage 1
capture 68 of 80 effect requests sound on time; 12 are open.
Record: research/m2.3-audio.md.

## 2026-12-09 — M2.3-audio step 2: the native sound driver (Host)

SoR2's 68000 sound driver is native C in `src/sor2/sound/`, with no 68000
state and no hand-overs. A per-call A/B in `sor2_native_run`
(`NR_SND_NATIVE`) runs each driver call on the 68000 and in C from the
same work RAM and device reads: 0 differences in about 2.6 million calls
over 13 routes, and 0 in 1,408 soak requests. `verify_coverage static`
passes without `--defer-sound` (sound 0, open 0). Unchecked: paths no
route or the soak runs (fade-in, the Z80 busy retry, some PSG clamps);
the Saturn build does not use it yet. Record: research/m2.3-audio.md.

## 2026-12-09 — M2.3-load done (Emulator)

*SoR2* now runs the campaign on the stock 2 MiB layout: packs are loaded by
the INV-005 rule from the work RAM, share the CD with the music, and the
next section's objects and a joining player's pack are read over frames.
Loads the game reads at once wait for a dark picture. A 32 KiB High WRAM
slot holds the next area's map block; it takes ~1,100 ticks off each area
change, but the frames stay 2–29% over because both planes are rewritten
whole (4,096 cells); Colin accepted the one held frame as authentic
(D-127; the Genesis holds ~4.4). The optional 4 MiB cart caches all 22
packs with a CRC per pack and falls back to the CD on a mismatch (table
moved to `0x027FF000`: the packs outgrew INV-005's address). The halt
screen now shows after the renderer has run (A15). Host: 10 routes pass.
Saturn, both cart settings: whole routes exact, 0 starves. Record:
`research/m2.3-load.md`.

## 2026-12-09 — M2.3-audio step 1: pause, fade and voices in Streamed mode

`$0000`/`$0002` pause and resume the stream (the program keeps its decoded
lead in Sound RAM), `$0001` fades it over 187 frames with TL steps, and
`$02xx` plays `SFX.PAK` entry 5 + xx on one voice slot. The program's stop
now clears both rings together. Mednafen capture on a Stage 1 route: L/R
cut equal, voices at their request frames, fade 1.5 dB a step, 0 starves.
The resume replays 11–35 ms (open). The fade keeps the old stream playing
into the next start, which exposed two races (D-128): the FIFO reset now
waits for the stop's ack, and every CD play sets a FAD range. Record:
`research/m2.3-audio.md`.

## 2026-12-09 — INV-003 done: *SoR2* effects in Streamed mode

The new `tools/audio/sor2_sfx_census.py` reads the driver's sound table and
injects each effect request into the paused Stage 1 of the host reference
(`run_sound`). It renders each with `ymfm`, less a baseline render, at 32
and 16 kHz. Results:

- **Requests:** from the ROM's 250 call sites and the sound test: 50 FM
  effects (`$04xx`), 4 PSG (`$074C`–`$074F`), 53 voices (`$02xx`) and
  `$0000`–`$0002`. Every call passes D1 = 0.
- **Hardware:** all FM effects are YM channel 3, and all PSG effects are
  noise.
- **Pre-rendering fails:** 797,121 B at 16 kHz against 79,922 B free.
- **Live effects fit:** 4 slots for the FM channel, slot 31 for noise, and
  a 57,337 B noise table, leaving 22,585 B of the bank.
- **`$0000` is a pause** (effects play on) and `$0002` resumes the music at
  the same note. The slice's stop-on-`$0000` loses the music after a pause.

The L/R stop offset has a hypothesis (`zero_rings` clears left then right).
`Q-003` is not triggered; M2.3-audio is Ready. Unit test (synthetic) 3/3.
Record: [research/inv-003-streamed-effects.md](research/inv-003-streamed-effects.md), D-126.

## 2026-12-09 — INV-005 done: *SoR2* residency and shared-drive contract

The new `tools/pack/sor2_residency.py` replays every LZ call and cartridge
art DMA of the 12 `M2.2a` routes in tick order (199,949 accesses). It runs
them against a state machine of the 508 KiB stage region and the two
160 KiB player slots, driven by mode, stage, section, both kinds, both
player states and the play mode per tick. Nine supplementary routes add
8,197 accesses: the mid-stage join, the attract demo and Duel's 7 other
stage options. All 21 pass: 0 unmapped reads, 0 placement failures.

The rule took four rounds:

- Select animates each cursor's character from the game's player art, so
  select holds all four `P_*.PAK` files.
- Duel reads stage n's streams for option 2(n−1), plus `$1BBE80`, which
  only `STG1` holds.
- `$FC6A` reads 4 in one-player games too, so player 2's presence is its
  state word (`$F000` < `$36`).
- Plain first-fit fragments at Stage 8, so object packs take two fixed
  112,640 B slots (bound 512,000 B).

Every load runs in a dark window (display off or every CRAM colour black)
before its first read. Two kinds are exceptions: object packs, first read
at least 2,182 ticks after the section change, and the join pick (67 ticks
on its script). BGM keeps 2.095 s after the worst live read under a 1 s
seek allowance, so no CD-timed probe was due. `run_mdrt` gained
`--frame-lit`. Unit test (synthetic) 6/6. V1: 517 passed, with the x86_64
Rosetta case deselected (it hangs on this machine). Record:
`research/inv-005-residency-contract.md`.

## 2026-12-09 — M2.2c-host closed: whole-campaign native parity

The 21 enemy handlers from the D3 census return the D3.B they leave
(three parallel workers, merged `a5eb23e`). The routes then stopped at
2p-ab-brawl tick 98,421: a player thrown with no holder (+`$8A` = 0)
reads the cartridge's vector table on the 68000 and work RAM in the
lift. Fixed in `$00C86C`/`$00C77C`, and the pack census now keeps code
bytes read as data in CORE (`0ba772c`). `ROUTES=all` V6 (new mode, one
process per route) passes: 943,097 ticks, 0 differences, 0 lost-tick
mismatches, 5/5 failure cases rejected. V5 (675 entries, 4,229,762
replays, 4,681 mutants rejected), V1 and V8 (SOR2 `__end=0x060eb6b0`,
no 68000 symbols) pass. A newly built x86_64 test binary hangs in exec
under Rosetta on this machine (state `U`, survives `kill -9`); V1 ran
with that one case deselected (511 passed). V1 also caught
`saturn/liftbench/liftbench.h` calling two routines with their old
signatures; fixed. Record: `research/m2.2c-campaign-parity.md`.

## 2026-12-08 — M2.2c-host checkpoint 1: register hand-ons

First run of all 12 `M2.2a` routes through `tests/parity/sor2_native_run.c`
at `76cd506` (Host): char0–3, duel, continue-gameover and options pass; the
five whole-game routes stop between ticks 21,452 and 33,450. Eight fixes,
each a register the 68000 passes from one routine to the next that the lift
dropped: `$00845C`'s A6 and D6.W, the D3.B an enemy handler leaves when
+`$DE` bit 4 skips the area move (`$00E63E`), the enemy script's trigger 2
(`$00E030`), the player move's SF/ST and `$0053EA` D3 (`$00D6C8`), the
jump's D6.W (`$00C0F2`, including the hit test's small-object count), and
the host harness opening only 15 of 22 packs. The whole-game routes now
reach 98,064–137,050 ticks. V6 passes (5/5 failure cases rejected);
parity on the 23 touched entries passes with every mutant rejected.
A reference-side census at `$00DDE8` names 21 more handlers that leave
D3.B to the next slot. Record: `research/m2.2c-campaign-parity.md`.

## 2026-12-08 — M2.2c-parity review: reopened and closed again

Two read-only reviewers checked `bd08512` against the M2.2c-parity
contract. Supported: footprint (SOR2 `__end` `0x060eaeb0`, 53,584 B under
`0x060F8000`, unchanged from `4127e0c`; 0 68000 symbols), packs
(byte-identical; stage region 512,000 / 520,192 B), `$01EBC0`'s cartridge
read (matches the ROM at `$01EBD8`; the records sit in CORE_US.PAK), V6
(route 15,491, join 3,151, no-hold 45,300 ticks, 0 differ, lost ticks
equal), V9 (Stage 1 late only at the accepted 8992 and 13414, 0 pixels
differ at 4260, 7462, 15230), and V5's 11,458 replays and 99/99 mutants.

**Disproven:** "no spec claims sound requests cannot replay".
`01A5CE.c` still said its sound `$020D` path could not replay and had no
mutant; three mutants on that path survived. Fixed: a sweep runs the
count out (+`$D0` = 1, holding) through `$020D`, and six mutants guard the
path. `005A42` (one of the contract's five specs, untouched before) run
through the waits passes 179 of 180; the set-up reads `$036EB4` outside
the packs (region data, not sound), so it stays up to the first wait and
its note says why.

Re-checked on `main`: `005A42` 180 replays, 3/3 mutants; `01A5CE` 90
replays, 12/12 mutants; `parity: PASS`. New leftovers (a possible third
Stage 8 kind-`$30` join past the CORE entry, the stage `$0A` branch with
only synthetic sweeps, timeouts counting as rejections) are in
`docs/known_unknowns.md`.

## 2026-12-08 — M2.2c-parity closed

One worker finished the D-118 gaps:

- No spec still claims sound requests cannot replay. No spec uses
  `@unreplayable`: `00F6D0` now uses `@through-dma`, and all 118 of its
  captures replay (60 before).
- `00DD8A`: new sweeps put kind `$14`'s pair removal (`$01CC2C`,
  `$01D1F8`) in slot `$FFF600` and check where the enemy pass continues. A
  hand-made mutant passes the plain run and the old sweeps, and only the
  new sweep rejects it.
- `00762C` replays its set-up, game over and time over through the waits.
  `008188` sweeps area 6's stage clear through its sound `$010B`. `00E356`
  sweeps the thirteenth slot and the case where no slot is free.
- **Lifted-code bug fixed:** `$01EBC0` (`sor2_kind30_end_states.c`) read
  the section byte of the spawn records at `$FFFCD2`/`$FFFCD6` from work
  RAM. Those pointers are cartridge addresses (`$1F49xx`), so it now reads
  them through `sor2_data`. The stage `$0A` sweeps (sound `$0232`) found
  it, and two mutants guard it.

Re-checked on `main` (5 shards): `00762C`, `00DD8A`, `008188`, `00F6D0`,
`00E356`, `00574C` and `01EBC0`. Result: 11,458 replays, 0 work RAM or
results differ, 0 reference unsupported, 99/99 mutants rejected. Leftovers
are in `docs/known_unknowns.md` ("M2.2c-parity leftovers").

`M2.2c-host` is now Ready: all its prerequisites are Done.

## 2026-12-08 — INV-004: the lost-tick threshold is 5,184 words (D-123)

A census on the lag-free reference covered 30 routes: the 12 M2.2a routes,
the 14 hand routes, join, nohold, duel-stage-08 and duel-stage-0a. It used
the new host tool `tools/host_ref/mdrt/lost_tick_census.c`
([record](research/inv-004-lost-tick-campaign.md)).

- The 5,200-word rule missed a display-on stage DMA of 5,184 words, in
  Stage 7 area `$12` and at Stage 8's start: 13 lag ticks on 7 routes. It
  had 0 false positives.
- The longest non-lagging display-on DMA is 3,840 words (136 DMAs).
  Display-off DMAs never lag.
- Colin chose 5,184, so `SOR2_LOST_TICK_WORDS` is now `5184u`. The census
  at 5,184 on `2p-ab-brawl` ticks 0–141,300 finds 181 stage DMAs and 94
  lag ticks: all predicted, 0 wrong.
- `V6` with the new value: `native run: PASS`. The route, join and nohold
  show the same lost ticks as before, and all five failure cases are
  rejected. The `over` (6,753) and `under` (3,840) cases still hold.

`M2.2c-host` now waits only on `M2.2c-parity`. Its whole-campaign native
runs will be the first to check Stages 2–8 natively.

## 2026-12-08 — M2.2c-branches, -lift and -coverage closed

Closure checks on `main`:

- `V6` (`tests/parity/sor2_native_run.sh`) passes, with 0 ticks differing:
  - the route: 15,491 ticks, with 10 lost ticks, all equal to the
    reference's lag ticks;
  - the join: 3,151 ticks;
  - nohold: 45,300 ticks.
  The five failure cases are rejected: idle, mutant `$010F0C`, norule,
  over and under.
- `V8` gate route image (`SOR2_SLICE=1`, `2p-ab-brawl` 16,000 ticks, life
  held): SoR2 `__end` is `0x060EB6B0`, 51,536 B under `0x060F8000`. After
  wave 2 it was `0x060E0650`. The BIN is 293,072 B. `SOR2.map` and `.sym`
  have no `m68k_`, `md_` or `aot_` symbols.
- `V12`: `verify_coverage static` now fails closed on duplicate tags,
  stray tags without a recorded reason, `sor2_outside_slice` calls missing
  from the sites ledger, stale or to-lift ledger rows, and route-seen jump
  targets of a lifted dispatcher with no case. The ledger
  `research/m2.2c-outside-slice-sites.tsv` covers the 43 calls with 1,308
  rows: 1,232 has-case, 37 unreachable, 33 out-of-bounds guards, 6 Japan
  only. 12 tags name no manifest entry, each with a reason in
  `research/m2.2c-tags-outside-manifest.tsv`. With an unlisted call added
  to a copy of the source, the check exits 1. Nine synthetic unit tests
  were added; 512 pass.
- The scope folder from wave 10 held only the 14 new routes' traces. I
  rebuilt all 24 routes (`tools/decomp/sor2_m22c.sh`, 6.5 min). The
  manifest is unchanged. `V4` reports `to_lift 0`: 2,180 game routines,
  1,843 ran, 690 lifted, 1,153 inner, 337 never ran. The coverage and
  `V12` checks pass on all 24 routes' targets.
- `ruff` and `mypy` are clean on `verify_coverage.py` and `test_decomp.py`
  after the files were reformatted, five type fixes and the long lines
  wrapped.

`M2.2c-host` still waits on `M2.2c-parity` (in progress) and `INV-004`
(ready).

## 2026-12-08 — `$013244` lifted with a documented difference (D-122)

Colin chose option C for `$013244`'s A3 contract. One worker lifted the
holding path of kind `$26` state `$24` as `sor2_kind38_grab_holding`
(`sor2_kind38_grab.c`), in this order:

1. The hit reaction `$00541A`.
2. Let go when the animation ends.
3. The +`$C3` countdown. When it runs out, the held object's +`$48` bit 7
   is set.
4. The steps of +`$CE`:
   - step 0 picks the target and sets the facing step, then clears bit 7
     of +`$49` of A3;
   - steps 1 and 2 set the facing at frame 3;
   - step 3 does nothing.

Step 0's A3 is fixed at `$FFFA00`, the A3 of every forced run. The 68000
uses the leftover A3 (`D-122`). Spec: `@capture-at 01323A` with sweeps,
including `$FFFA49` = `$80`. Re-checked on `main`: `013244` (28 replays,
19 of 19 mutants rejected) and `01323A` (6 replays, 4 of 4). Coverage is
unchanged: 716 lifted, 0 open. Comments in `sor2_kind38_walk.c` now call
`$FFFC6A` probably the difficulty (**Hypothesis**).

## 2026-12-08 — Wave 10: the D2 contract, jump-table roots, one owner per helper

Four workers:

- W10-A: D2's upper word now travels as the 68000 carries it. The object
  pass, the linked placement `$01101A`, the frame waits, the end handlers,
  the area flow and `$00910C` return or carry D2. Lifted the five set-ups
  that fill `$FF9800` with it: `$009BD4`, `$009DAC`, `$009F2A`, `$00A34C`
  (new route `duel-stage-08`) and `$00A3A6` (route `duel-stage-0a`, now
  with its case line). `$00910C` replays through waits, DMA and tiles (126
  replays). One `$00910C` mutant (dropping the DMA wait's D2) was dropped:
  no capture holds an object across that wait.
- W10-B: `$013244`'s A3 contract, measured, not lifted
  ([research/m2.2c-a3-contract.md](research/m2.2c-a3-contract.md)). Step 0
  never runs on a recorded route: every route has `$FFFC6A` = 4 (probably
  the difficulty), and the grab `$01302E` needs it below 4. Forced runs
  show slot `$FFF100` with A3 = `$FFFA00` (the touch scan `$004B18`'s
  leftover) and the `BCLR` changing nothing. Options A, B, C wait on
  Colin.
- W10-C: `callgraph.py` roots jump-table targets as routines: tables
  picked from a table (`$003176`, `$009382`) and long-pointer `JMP` tables.
  Inline +`$CE` move-table arms stay code of their routine (making them
  routines added 304 false open entries). The manifest has 2,300 entries;
  11 tags still name no entry. The 14 wave 8–9 routes are in `ROUTES` and
  `sor2_m22c.sh` (host reference only).
- W10-D: one owner each for the `$011D5C` fuse tail
  (`sor2_item_fuse_go_off`), the BCD add (`sor2_hud.c`) and subtract
  (`sor2_obj_tally.c`), display on/off (`sor2_stage_display`) and the DMA
  with the Z80 off the bus (`sor2_vblank_handler.c`). `clear_e7b0` is now
  `sor2_area_clear_line_scroll` (W10-A).
- `liftbench.h` built `sor2_left_t` without wave 7's D2 field; it now names
  each field (`test_liftbench_header_compiles` failed since wave 7).

Re-check on `main`: 113 changed specs, 184,772 replays, 0 work RAM or
results differ, 0 reference unsupported, 652 mutants rejected. Two
`$00A3FA` mutants still named the removed `clear_e7b0`; one now removes
the shared helper's call, and the other (the loop's bound) is dropped,
since the loop is outside `$00A3FA`'s file. Unit tests: 503 pass.

Coverage on `main` against the new manifest: 716 lifted, 120 sound, 1,215
inner, 212 not code, 26 unreachable, 11 Japan only, 0 open.

Not done: `$013244` (Colin's choice); mode starts (stage, duel, demo)
begin D2 at 0 where the 68000 carries the previous mode's; the walk-off
path's D2 depends on unmodelled item and player handlers (LOOSE).

## 2026-12-08 — Wave 9: duel set-ups, the game's end, the last never-run entries

Seven workers:

- W9-D audited the 45 `sor2_outside_slice` sites (1,031 rows, one per
  table slot): 907 already cased, 83 unreachable, 6 Japan only, 17 entries
  to lift ([audit](research/m2.2c-outside-slice-audit.md)).
- Lifted:
  - the duel area set-ups `$00A2A0`, `$00A2CC`, `$00A3FA`, `$00A43A`
  - `$008626`, the area end where both players walk out (route
    `2p-stage2-walk-out`)
  - `$008234`, the game's end
  - the six open never-run entries, by `@capture-at` (reachability
    unproven): `$011C62`, `$011C7A`, `$011CA6`, `$01A3FE`, `$01E5C4`,
    `$01FF0C`
  - `$0102A2`'s match end (route `duel-p2-ko-match`)
- W9-E gave the demo and duel frames' copied helpers one owner, in
  `sor2_stage_frame.c`.
- Harness: `@through-tiles` makes each through-wait clear the players'
  tile and colour flags (+`$1E` bits 5 and 6), as VBlank does when it
  sends them. Without it, an animation that waits for its last frame never
  ended.

Not lifted:

- `$009BD4`, `$009DAC`, `$009F2A`, `$00A34C`, `$00A3A6`. Each fills RAM
  with D2. D2.W is `$FFFF`; its upper word depends on what ran before:
  - `$0000` in most cases;
  - `$0108` after a stage clear (`$008E9A`) or a duel round (`$0102CA`);
  - the link's +`$06` when the object pass's linked placement `$01101A`
    runs during the frame waits, while a player holds an object.
  Drafts: `m22c-w6b-wip`, `m22c-w9a-wip`, `m22c-w9b-wip`.
- `$013244`: kind `$38` state `$24` step 0 does `BCLR #7,$49(A3)` with the
  previous enemy handler's A3.

Parity (host), re-checked on `main`: 26 specs, 41,080 replays, 251 mutants
rejected, 0 failures. Coverage on `main`: 652 lifted, 0 open. 44
`sor2_outside_slice` calls remain; per the audit, all but the six entries
above are unreachable, Japan only, or default arms whose slots are all
cased. The item-table and no-table enemy rows are marked unreachable but
not proven.

## 2026-12-07 — Wave 8: the never-run entries; coverage rule

W8-H made `verify_coverage static` sort every manifest entry into one
bucket: lifted, stub, sound, inner, triage class, or open. Seven workers
took the 41 class (e)/(f) entries:

- 27 are lifted.
- 5 are unreachable (W8-E): no code, script or record writes their states.
- 3 are Japan only (W8-G): kind `$30`'s throw needs +`$C4` = 0, which an
  export console never has.
- 6 are open.

Findings:

- Stage word `$10` is the duel, so `$00A322` is duel stage 4 and not part
  of a longer ending.
- `$0221D8` (credits page 6) is drawn only at difficulty 8.
- Player state `$28` is the forward special, not a jump.
- `$020258` never ran because `$01FC9E` writes state `$0E` to the grabbed
  player.

New routes (`research/m2.2a-routes/`):

- `attract-idle`
- `duel-stage-06`, `duel-p2-ko`, `duel-stage-0c-p2-ko`
- `forward-special-{max,blaze,skate}`
- `1p-kind2c-jump-hold`, `1p-kind32-idle-vault`

Harness: the spec tag `@capture-at XXXXXX` takes captures at a sibling
handler and replays them from the entry (`--as`).

Parity (Host), re-checked on `main`: 35 specs, 50,576 replays, 311 mutants
rejected, 0 failures. W8-D's renames had already passed on its own branch:
22,669 replays, 65 mutants.

Coverage on `main`: 646 lifted, 120 sound (M2.3), 1,210 inner, 213 not
code, 26 unreachable, 11 Japan only, 6 open.

The manifest misses handlers that are reached only through tables. Six of
the eight duel area set-ups at `$00996C` are absent from it, and 55 tags
name no entry. The ~40 `sor2_outside_slice` sites are the real list of
work left.
[Triage, wave 8](research/m2.2c-never-ran-triage.md#wave-8-results-2026-12-07).

## 2026-12-07 — Wave 7: D2 in `sor2_left_t`; triage of the never-run entries

W7-A added `d2` to `sor2_left_t` (`SOR2_LEFT_D2`; `SOR2_LOOSE_D2` marks
the camera's early return, where D2 is the item pass's leftover). The plane
draws `$003BE0`/`$003CCA`, the camera `$00385C`, the enemy bars `$001DAE`
and the background handlers that write D2 now return it; `$003616` is
lifted. `$009BD4`, `$009DAC`, `$009F2A` stay open: D2's upper word there
is what the last frame's player and item ticks leave, which no C returns.
Parity (host): W7-A's run, 24 specs, 25,770 replays, 160 mutants rejected;
re-check on `main` of the 11 it left, 4,647 replays, 95 mutants rejected.
W7-B triaged the 391 never-run entries
([research/m2.2c-never-ran-triage.md](research/m2.2c-never-ran-triage.md)):
321 not code (mostly pointer-like art and record data the call graph read
as code), 21 unreachable, 8 Japan-only, 36 reachable gameplay in 7 groups,
5 reached only through those.

## 2026-12-07 — M2.2c-branches wave 6

W6-A lifted the area ends `$00841A` (the `$FFEF6C` difference went with
`$003510`'s lift; `@dead $FFFC32 $FFFC39`) and `$008550` (the buttons
reached no replay because player 1 was knocked down and player 2 mid-leap;
two sweeps set both walking). W6-B lifted the set-ups `$009ED4`, `$009F26`
and `$009CBE` (A1 is `sor2_decompress`'s end, `$FF2800`, now passed). The
"reference unsupported" replays were the bus log filling at 4,096 entries
(the background redraw needs 6,866): `REPLAY_MAX_WRITES` = 16,384 now, for
the reference and the host candidate log. Re-check on `main` with fresh
captures: 11 specs (wave 6's plus `040008`, `008188`, `00910C`, `009C28`,
`009AEE`, `022F34`) pass, 1,951 plain replays, 57 mutants rejected.
Leftovers in [known unknowns](docs/known_unknowns.md). Cost: weekly usage
88% to 90%.

## 2026-12-07 — M2.2c-branches wave 5

W5-A verified the 28 area set-up drafts line by line against the 68000
code (no difference found) and committed 26 with specs (`@through-waits`
and `@through-dma` wherever the set-up reaches the shared tail); `$009ED4`
and `$009F26` stay on `m22c-w5a-wip` (reference unsupported, cause
unknown). W5-B lifted `$006B3A` (the duel's stage and jump options; the
duel enters mode `$20`), the attract intro's steps `$02345A`, `$02349E`,
`$022FB2` (`022F34`'s spec now runs through the waits as an export
console), and the story text's `$023BA2`, `$023C46`, `$023D50` (`$02456A`
`@inside`). Re-check on `main` (host parity): 31 specs pass, 1,823 plain
replays, 133 mutants rejected, none left. Mutants dropped with reasons:
`$009AEE`'s loop bound (the replay leaves `$FFEBAC`–`$FFEBAF` equal either
way) and `$00A220`'s sound number (no replay sees it; `$00A252`'s spec
rejects the same change). Cost: weekly usage stayed at 86% (W5-A 31
minutes, W5-B 38).

## 2026-12-07 — Parity: through-waits cap and `@through-dma`

The area set-up drafts `$009C28` and `$009AEE` were "reference unsupported"
through their frame waits. A diagnostic showed `$009C28`'s reference still
looping after 170,494 waits: the set-up polls bit 0 of `$FFFC54` (DMA
pending), which only VBlank clears, and the through-waits VBlank only
cleared `$FFFC10`. New spec tag `@through-dma` clears that bit at each
wait in the reference and the host boundary; through-waits replays now get
50,000,000 instructions. With both, in an experiment worktree, `$009C28`
passes (3/3 mutants) and `$009AEE` passes (2/3; one left for wave 5). All
17 existing `@through-waits` specs re-checked on `main`: pass, 178 mutants
rejected.

## 2026-12-07 — M2.2c-branches wave 4 (two workers, stopped early for usage)

W4-A lifted 17 of the 18 background-scroll handlers at jump site `$003176`
into the cold file `sor2_bg_scrolls.c` (`$003510`, `$003332`–`$0037F2`;
the shared tail `$0037FC` is now `sor2_scroll_draw_tail`). W4-B lifted the
area set-ups `$009B6E` and `$009C9C` into `sor2_area_setups.c` and exported
the area-start tail (`sor2_area_start_tail`, with entry points `$00A48A` and
`$00A492`). Re-check on `main` (host parity): 22 specs (the 19 entries plus
`$003162`, `$00910C`, `$008188`) pass, 9,870 plain replays, 110 mutants
rejected. Skipped for register contracts: `$003616`, `$009BD4`, `$009DAC`,
`$009F2A`, `$009CBE` ([known unknowns](docs/known_unknowns.md)). 26 set-up
drafts are on `m22c-w4b-wip`. Cost: weekly usage 82% to 85% for the two
workers (about 1.5% each; W4-A ran 45 minutes, W4-B 10).

## 2026-12-07 — Planning package re-verified after `M2.2c-branches` start (`aa541ca`)

Planning-only follow-up to the `1042f08` re-audit (`28ce1b0`); no production,
test or tool code changed. Synced
[agent_execution_plan.md](docs/agent_execution_plan.md) and
[development_plan_audit.md](docs/development_plan_audit.md) with commits
`c22064f`..`aa541ca`: the 14 `m22c-w3j-wip` specs are committed, Colin's
`D-121` `@dead $FFFC32 $FFFC39` rule resolves `$008550`'s saved-register
difference, the dispatcher `case` arms (`10d99f5`) and the `$018D9A`
duplicate (`aa541ca`) are done, so `M2.2c-branches` is `In progress` with the
60 `D-120` intra-routine blocks left. Also harmonized validation references in
the task cards with the `V1`–`V12` table (build/ELF hygiene and reproducible
builds are `V8`; Mednafen gates `V9`/`V10`; trap audit `V12`), aligned the
proposed investigation output paths, and fixed a broken audit anchor.

Checks (read-only script over the planning docs): 57 task IDs, 0 missing
dependency IDs, 0 cycles, every `Ready`/`In progress` task has only `Done`
prerequisites; 5 investigation cards with all 9 fields and 28 executable task
cards with all 12 fields, each card's status equal to TASKS.md; 484 local
Markdown links and anchors resolve; `git diff --check` clean. Not run: parity
replays, Saturn builds, Mednafen or console runs.

## 2026-12-07 — M2.2c-branches: lifted handlers wired into their dispatchers

The ROM's area-end tables at `$0081B2` (jump `$0081FA`) name `$00845C`
(stage word `$02` area `$0E`, `$04`/`$00`, `$06`/`$02`, ...) and `$008510`
(`$02`/`$10`, `$04`/`$02`, `$08`/`$02`, `$0E`/`$00`, ...); the item pass's
state tables (jump `$010B40`) reach `$01BCB6` (kinds `$16`/`$34`/`$36`
state `$28`), `$01E050` (`$2C`/`$20`), `$01F0BE` (`$30`/`$2A`) and
`$01F340` (`$30`/`$2C`). All six were lifted but sent to
`sor2_outside_slice` by `sor2_area_flow` and `sor2_item_pass`; they now
have case lines. `$01CC2C` and `$01CE98`, also listed by the re-audit,
already run through `sor2_enemy_dispatch`'s A2 hand-off. Parity (host):
`008188` 564 replays and `010AF0` 564 replays pass, with sweeps forcing
each new path; 32/32 mutants rejected, including one deleting each new
case.

## 2026-12-07 — M2.2c wave 3 closed out

Ten workers lifted 25 queue entries plus `$01323A`, `$00F830` and `$01010E`
and hardened the sound-request specs (`e33bae8`..`bd94038`, `c22064f`).
Re-check on `main` of every changed spec (host, `tests/parity/sor2_parity.sh`
with device reads answered): 112 specs pass, 550,156 replays, 0 unsupported,
1,391 mutants rejected. Two `$013954` mutants (the turn back's count and
+`$CE` clears) were not rejected because no capture or sweep reads those
fields later; they were dropped and the spec says why. The area-end drafts
`$00841A` `$008550` `$008626` stay on `m22c-w3h-wip` pending Colin's decision
on the dead bytes `$FFFC32`–`$FFFC39`; leftovers and unchecked paths are in
[known unknowns](docs/known_unknowns.md). A second planning audit from
another session (`28ce1b0`) records the same queue state and the `D-120`
branch targets behind `sor2_outside_slice`.

## 2026-12-07 — Post-Wave-3 execution plan & codebase audit (`1042f08`)

Planning-only re-audit at `HEAD` `1042f0883cfe76651e5c7beb353d20f10dba788a`
(the prior audit entry below was written against pre-Wave-3 commit `674da34` and
landed on top of 34 `M2.2c` Wave 3 commits `e33bae8`..`bd94038`). No feature,
production-code, test-code, dependency, deployment, commit or push changes were
made; the 14 pre-existing uncommitted `tests/parity/sor2/*.c` edits in the
working tree were left untouched. Full evidence, findings `A01`–`A16`,
bidirectional requirement traceability `R1`–`R10`, and open product decisions
`Q-001`–`Q-004` are in [docs/development_plan_audit.md](docs/development_plan_audit.md);
12-field executable task contracts, 9-field bounded investigations
(`INV-001`–`INV-005`), validation procedures (`V1`–`V12`), acyclic dependency
graph, and conflict-free execution waves (`W0`–`W9`) are in
[docs/agent_execution_plan.md](docs/agent_execution_plan.md); status and hard
dependencies are indexed in [TASKS.md](TASKS.md) and
[research/m2.2c-lift-queue.tsv](research/m2.2c-lift-queue.tsv).

**Confirmed, Host (`1042f08`):**
- **Wave 3 ledger reconciliation (`A01`, `A04`):** `tools.decomp.sor2_m22c queue build/m22c/scope` reports `2,112` game entries, `1,721` observed, `1,115` inner, **`603` lifted**, **`3` `to_lift`** (`$008550`, `$00841A`, `$008626`), and `391` `never_ran`. `verify_coverage static` reports `583` ported / `0` stubbed / `1,649` unported (`26.1%`) plus stray `$00046A`. Two unmerged local branches remain: `m22c-w3h-wip` (`493bc1b`, drafts of `$00841A`, `$008550`, `$008626`) and `m22c-w3j-wip` (`412c567`, matching the 14 dirty `tests/parity/sor2/*.c` files on `main`). `5` committed specs still carry stale pre-`D-118` comments (`00574C`, `005A42`, `00762C`, `008188`, `00E356`), and `00F6D0` retains `@unreplayable` for frame-wait captures.
- **Intra-routine `sor2_outside_slice` blind spot & unwired lifted handlers (`A02`, `A03`, `D-120`):** Exhaustive scan of all `59` `sor2_outside_slice` sites and `41` observed indirect jump tables (`build/m22c/scope/*.targets`) found **60 route-observed USA/export blocks** inside Stage-1-truncated `@routine` functions that `sor2_m22b.py::dispatch_targets`/`inner_entries` omit from `sor2_m22c queue` (`34` of `39` `$009382` area-setup targets + `$008234` in `sor2_flow_area.c`; `18` of `25` `$003176` scroll handlers in `sor2_flow_scroll.c` including `$003510`, which directly blocked `m22c-w3h-wip`'s `$00841A`; `$006B3A` in `sor2_menu_select_screen.c`; `6` attract/story steps in `sor2_intro_{screens,text}.c`), plus **8 already-lifted routines** missing C dispatcher `case` arms (`$00845C`, `$008510`, `$01CC2C`, `$01CE98`, `$01BCB6`, `$01E050`, `$01F0BE`, `$01F340`) and duplicate `@routine $018D9A`. Added `Ready` task `M2.2c-branches` ahead of `M2.2c-lift` and `M2.2c-coverage`.
- **Platform, tooling & sizing defects (`A06`–`A16`):** `src/common/sat_pak.c:8` caps ISO directories at `DIR_ENTRIES = 48` (truncating `/AUDIO/` past 46 files; *SoR2* alone now has **26** tracks in `bgm_tables.json` after `S2_00`) and caches only one directory (`INV-005`/`M2.3-load`). Active Python lint/type checks fail (`ruff check .` `1,135` errors / `840` in `tools tests`; `ruff format --check .` `97` files; `mypy` `254` errors including type bugs in `tools/pack/verify_sor2_packs.py`), assigned to `Ready` task `TOOL-001`. `sor2_probe_t` (`69.6 KiB` `.bss`) wraps `s_ring` at `2,048` frames and caps `s_load`/`s_v1` at `12,288` frames (`M2.3-video` lifetime counters). `tools/disc/manifest.py` omits `"GALLERY"` from `PACK_DIRS` and `SAT_MANIFEST_MAX` is `8,192 B` (`M1.1`/`M1.3-sound`). `sat_save_t` v1 (`1,024 B` = `19` BUP blocks) has `328 B` reserved (`88 B` needed if `Q-001` splits `SOR2_JP` and `SOR2_EU`).

Read-only checks run (temporary `/tmp/sor_audit_check` deleted after run):
- `UV_NO_SYNC=1 ./invenv.sh pytest -q` -> **498 passed in 200.36 s**.
- `UV_NO_SYNC=1 ./invenv.sh ruff check .` (exit 1, `1,135` errors), `ruff format --check .` (exit 1, `97` files), `mypy` (exit 1, `254` errors in `34` files).
- `UV_NO_SYNC=1 ./invenv.sh python -m tools.pack.rom_catalog` -> 6 verified retail payloads / 7 edition IDs (`12` non-edition files ignored).
- `tools.decomp.callgraph`, `tools.decomp.verify_coverage static`, `tools.decomp.sor2_m22c queue`, and Python AST/regex audits of `src/`, `tests/parity/sor2/`, `build/m22c/scope/`, and the revised planning DAG/links.
- Limits: No full 585-entry retail ASan/UBSan replay run (~3.5 h single-core), no new Yaul SH-2 / Mednafen build, and no physical Saturn hardware run were executed during this planning audit.

## 2026-12-07 — Native collection execution plan audit

Planning-only audit of `674da345ef448132485420b61a360041ba730462`. No feature,
production-code, dependency, deployment, commit or push changes. Prior memory
was used only to identify review concerns; current plan/source/history was
checked independently. [Audit](docs/development_plan_audit.md) contains findings,
requirement traceability and inspection limits; [execution plan](docs/agent_execution_plan.md)
contains task contracts, five bounded investigations, validation recipes and
safe execution waves. TASKS remains the dependency/status index.

**Confirmed, Host:** current queue and coverage checker use different entry
models (D-119). Fixed Stage 1 residency, music-only Saturn sound and stub
launcher/SoR1/SoR3 remain implementation limits. Split coverage/parity/campaign
closure and M2.3 loader/video/audio/region/user/integration/hardware work;
added staged launcher integration and explicit release-build/cross-title/console
gates. Corrected stale 44.1 kHz/loop-buffer guidance, made historical acceptance
scope explicit, and preserved Colin's native architecture, lost-tick exception,
musical-loop rule, memory cuts and SFX deferral. No milestone was newly claimed
complete. INV-002 records unresolved JP/EU save/locale and 50 Hz semantics for
Colin; independent work is ready meanwhile.

Checks performed (same input tree; output only under ignored build paths):

- `UV_NO_SYNC=1 ./invenv.sh pytest -q`: **498 passed in 179.89 s**. Synthetic
  host suite; no dependency sync/install. No full per-routine retail replay
  suite, new Saturn build/emulator run or console playtest was performed.
- `UV_NO_SYNC=1 ./invenv.sh python -m tools.decomp.callgraph local/inputs/streets-of-rage-2-usa.md build/m22c/plan-audit-manifest.json`:
  2,232 routines, 30,381 instructions, 121,726 code bytes. Manifest SHA-256
  `3284fec571bf7c127b41ae93cf85ff4f1eb16b678a57a91f6de0e6a1925d9882`, identical
  to the existing `build/m22c/scope/sor2_manifest.json`.
- `UV_NO_SYNC=1 ./invenv.sh python -m tools.decomp.verify_coverage static build/m22c/plan-audit-manifest.json`:
  expected current failure, 556 ported / 0 stubbed / 1,676 unported (24.9%);
  stray `$00046A`. This is a gate/model gap, not a new regression.
- `UV_NO_SYNC=1 ./invenv.sh python -m tools.decomp.sor2_m22c queue build/m22c/scope build/m22c/plan-audit-queue.tsv`:
  2,112 game entries / 1,721 observed / 1,115 inner / 574 lifted / 32 left /
  391 never observed. Uses existing route evidence; reference routes were not
  regenerated. The generated queue matches the tracked 32-entry queue.
- `UV_NO_SYNC=1 ./invenv.sh python -m tools.pack.rom_catalog`: six verified
  retail payloads, seven edition IDs; unrelated images confer no editions.
- Planning-table graph check: 47 task nodes, 8 satisfied foundation IDs,
  68 hard edges; no missing dependency IDs or cycles; all seven Ready tasks
  have completed hard prerequisites. Waves preserve those prerequisites and
  specify shared-file/resource integration ownership.
- Local Markdown path/fragment check: **509 links, zero missing paths or
  fragments**. All active executable tasks have specification cards; graph and
  readiness checks pass. `git diff --check` passes. All 11 changed files are
  Markdown documentation; source HEAD remains `674da34`.

Read all current milestone/master-plan sections and sampled implementation,
acceptance tools and relevant recorded closures. Historical experiments and
all lifted routines were not exhaustively reverified. Documentation evidence
retains its original tier/candidate; no fresh hardware claim is made. Large
new traces/captures were not created; temporary audit manifest/queue outputs were removed after their counts and
hashes were recorded (V2/V4 regenerate them).

## 2026-12-07 — M2.2c: sound-request paths replay

**Confirmed, Host.** `sor2_parity.sh` passes `--device-reads` on every
run (the spec tag is no longer read), so a capture whose `$02xx` sound
request polls the Z80 bus replays instead of being skipped.

- Boundary `$040008`: 512 of 512 route requests replay and pass (334
  before).
- The 109 `@unreplayable` specs, 8 shards in parallel: 465 runs, 473,306
  replays, 473,240 pass, 58 unsupported (`$00F6D0` only: frame waits),
  866 mutants rejected; `$00B4CC` failed 8 join captures on A6.
- Cause: `$00B5E0` (choosing a character) leaves A6 past the face words;
  `$00B4CC` passed the caller's A6 on to the area flow. Fixed
  (`sor2_player_select` returns A6; `run_state` passes it). `$00B5E0`,
  `$00B4CC`, `$00B44E` pass: `$00B4CC` 621 of 621 captures; mutants
  `a6 = face + 0x80u` and `in.a6 = run_state(` rejected.
- 108 specs dropped `@unreplayable` (every capture now replays); `$00F6D0`
  keeps it. 84 of them still describe the old gap in their notes, and the
  newly replayed paths have no mutants of their own: wave 3.
- Guide, D-118, TASKS and known unknowns updated.

## 2026-12-07 — M2.2c: High WRAM cuts adopted

**Colin's decision:** the study's options A and B. `sor_game_mem.h` gives
*SoR2* (and the host tools) a 352 KiB `g_core_pak` and a 32 B `g_scratch`;
the stubs keep 416 KiB and 92 KiB. `sor2_sat_main.c` no longer clears
`g_scratch`. `pack_sor2.py` reads `SOR_GAME_CORE_PAK_SIZE` from the header
for its budget check, and `sor2_m22a.py` uses that reader. Master plan §3.2
updated.

**Check (Saturn build).** The gate route image (`2p-ab-brawl`, 16,000
ticks) on `main` after wave 2: `SOR2 __end=0x060e0650 bin=246992`,
96,688 B under `0x060F8000`; `g_core_pak` 0x58000 B in the map. Unit
suite: 498 passed. No Mednafen run: the study ran these two sizes on the
gate commit (section 4), and nothing else changed in the build.

## 2026-12-07 — M2.2c wave 2: about 140 more routines; 32 left

**Confirmed, Host.**

- Ten workers: six finished wave 1's unchecked drafts (42 entries), four
  took fresh call chains. One parity run at a time each, with the shared
  capture cache; the load stayed near the core count.
- Re-check of the 109 changed specs on `main`, 8 shards: PASS, 97,666
  replays, 0 work RAM or results differ, 1,141 reference unsupported,
  620/620 mutants rejected.
- Bugs found and fixed: `$0172EA` and its copy in `$0173DC` passed the
  dispatcher's D3.B to `$004FB2` after `$00F234`, whose own D3.B the
  68000 code uses (new sweeps with an animation that has no attack box
  reject the old code). The enemy pass ignored the A2 kind $14's pair
  removal (`$01D1F8`) can leave; it now continues from it (no capture
  takes that path yet).
- Merge lessons: union merges kept two versions of an edited comment
  (once breaking the build); prototypes landed after the header's
  `#endif`; two more function names clashed; wave 1 had merged two
  routines' C without their specs (now all lifted routines but
  `$01D34E` have one).
- Queue: 574 lifted, 32 left, 391 never run. Many enemy paths that end in
  a `$02xx` sound request stay unchecked: the request takes the Z80 bus,
  which the reference does not replay.

## 2026-12-07 — M2.2c wave 1: 163 routines lifted

**Confirmed, Host.**

- Ten workers lifted 163 queue entries in about 90 minutes each, every one
  with its own parity spec; all are on `main` (`d09a9e6`).
- One parity run over all 163 on `main`: PASS, 179,312 replays, 0 work RAM
  or results differ, 402 reference unsupported, 769/769 mutants rejected.
  It took 3 h 32 min on one core; wave 2 should split its re-check.
- Merging ten branches at once found what the guide now covers: two
  workers picking the same function name (four times) or file name (once),
  and union merges keeping both sides of an edited comment. Ten workers
  each capturing on their own drove the load to about 216; the shared
  capture cache (`CAPS_CACHE`) is for wave 2.
- The queue missed jumps into another routine's body (a 32-entry cluster
  shares tails at `$00F114`–`$00F230`). `tail_edges` now orders the
  entry after the code's owner, and the guide says to call the existing
  function or keep a `static` copy.
- 139 left: 42 drafted on `m22c-*-wip` branches, 97 fresh.

## 2026-12-06 — M2.2c study: how the whole of *SoR2* fits in High WRAM

**Study (Confirmed, Saturn build and Saturn emulator; estimate Modelled).**
No code changed; the decision is Colin's.

- The gate route image reproduces D-115: `__end` `0x060F5E50`, 8,624 B
  under `footprint.x`'s line; loaded image 175,312 B, so `__end` binds,
  not the 400 KiB cap.
- Lifted game code is 8.09 B per 68000 instruction start at `-O2` and
  7.45 at `-Os` (cold files 8.91 and 8.33). The manifest has 16,263
  instruction starts left (13,733 game, 2,530 sound driver), so the rest
  of the game needs about 94–145 KB.
- `g_scratch` (94,208 B) is never used. `g_core_pak` (425,984 B) holds
  `CORE_US.PAK` 342,016 B in sectors, and `CORE_JP.PAK` is the same size.
  Cutting them to 32 B and 352 KiB costs no SH-2 time and, in a
  throwaway build, leaves 168,368 B under the line (`__end`
  `0x060CEE50`). That variant runs the gate route like the baseline: same late commits, lost
  ticks and stream figures, frame times within 0–5 ticks (one run each).
- Recommendation: those two cuts; overlays, Low WRAM moves (no room on
  stock RAM; misses and stores cost about 4× there) and a probe-less gate
  stay in reserve.

[Record](research/m2.2c-high-wram-fit.md).

## 2026-12-06 — Unattended SoR2 slice runs end at their target

**Confirmed, Saturn emulator.**

- A slice built with `SOR2_END_MARK=1` writes an end mark to backup RAM
  when it holds at its stop tick or halts. Mednafen writes backup RAM to
  `sav/*.bkr` during the run (D-116). `tools/saturn/sor2_slice_run.sh`
  reads that file and stops Mednafen at once. The `FAST_DIV` wait stays the
  upper bound.
- Wall time, before and after: route 140 → 51 s, join 45 → 11 s, picture
  4260 55 → 20 s, picture 45000 about 394 → 146 s. Results are the same:
  route `summary.txt` byte-identical, join `wram.bin` `415f7141…7bb1`,
  pictures pixel-identical. The mark is a data byte, so builds with and
  without it have the same code (same layout, same cache timing).
- The default cache mode gives the same work RAM and pictures but is only
  about 8% faster, so all runs keep full cache.
- Open: the route image's halt screen may never start (known unknowns).

[Record](docs/mednafen.md#sor2-slice-runs-end-at-their-target).

## 2026-12-06 — M2.2b done; sound effects move to M2.3

**Colin's decision.** The slice keeps playing music only, and *SoR2*'s
sound effects and voices in `Streamed` mode move to M2.3, whose 60 fps
gate must then carry their cost. With the death halt and the VDP1 trails
fixed and the gate tool passing all eight clauses, M2.2b is done. Still
open: the two accepted late frames, how the whole game fits in High WRAM
before M2.2c, order-aware pack residency and the strict build with all 25
`.ADP` streams (known unknowns).

## 2026-12-06 — M2.2b: deaths, game over and the High WRAM limit

**Confirmed, Host and Saturn emulator.**

- Lifted the 17 entries the 2P route without hold-life reaches: knock-out
  and lying down, the hold turn, continue and initials, the score insert,
  enemy kind `$12` and boss states, and the best players screen `$006264`.
  The gate scope's lift queue now holds only the 60 sound driver entries.
- Host native run on the route without hold-life: 45,300 ticks, through
  game over and the best players screen to the title, 0 differ. Parity:
  full suite passes (285 specs, 2,012 mutants rejected); **gate tool passes all eight clauses**.
- Saturn pictures without hold-life at 18000, 42900 and 45000 (continue
  prompt, best players, title): 0 of 71,680 pixels differ each. New gate
  clause `deaths_game_over_to_title`.
- The new code broke the link: `__end` was 3,760 B past `0x060F8000`.
  `SOR2_COLD_CODE` (`-Os` on 62 cold files, 8,288 B) and a compact
  built-in route (2 B a span) leave 8,624 B (D-115). New clause
  `cold_code_not_hot`.
- Stage 1 still passes 60 fps: only the accepted 8992 (158.0%) and 13414
  (139.9%) commit late, with 0 drops and 0 starves. Logic on 8992 is up
  2.7%, and logo frame 674 now commits late (102%).
- Open: sound effects (Colin's decision); how the whole game fits in High
  WRAM before M2.2c (known unknowns).

[Record](research/m2.2b-sor2-slice.md#deaths-game-over-and-the-high-wram-limit-2026-12-06-confirmed-host-and-saturn-emulator).

## 2026-12-06 — M2.2b: the timeline's Genesis side measured

**Confirmed, Host.**

- `run_mdrt --pad-log` logs when the reference first reads a pad port each
  frame.
- On the 2P route *SoR2* reads its pads about one line into VBlank, 0.9962
  frames before the next VBlank, in all 13,854 Stage 1 play frames (D-114).
- The Saturn's 1.0760 frames is 0.0798 more.
- `timeline_clause` now needs that measurement (`2p.pads`, added to the
  gate driver's route replay), allows under 0.5 frame added, and checks
  pad freshness (2,048 of 2,048). Its failure cases (a frame later, one
  stale pad step) are rejected, and it passes on the fixed route.

[Record](research/m2.2b-sor2-slice.md#the-timelines-genesis-side-measured-2026-12-06-confirmed-host).

## 2026-12-06 — M2.2b: 60 fps clause checks lost ticks, starves and late-frame busy

**Confirmed, Saturn emulator.** `fps_clause` now also requires:

- probe version 6 or later;
- 0 stream starves;
- the Saturn run's lost ticks equal to the host native run's route lost
  ticks;
- each accepted late frame's busy (from `heavy.csv`) under two frames.

Three failure cases are rejected: one more late frame, an accepted frame
at the bound, and a missing lost tick. On the fixed route at `60ead58` the
clause passes: the 10 lost ticks match, starves 0, 8992 at 154.8% and
13414 at 136.8%.

[Record](research/m2.2b-sor2-slice.md#the-60-fps-clause-checks-lost-ticks-starves-and-late-frame-busy-2026-12-06-confirmed-saturn-emulator).

## 2026-12-06 — M2.2b: Stage 1 picture clause in the gate

**Confirmed, Saturn emulator** (Mednafen 1.32.1 full cache, no cartridge).

- `tools/decomp/sor2_m22b.py` has a sixth clause, `stage1_pictures_match`.
  Its input is `PICTURES`, from `tools/saturn/sor2_stage1_pictures.sh`:
  held route builds at 4260, 7462 and 15230, with life held on both sides.
- It passes only when every pixel matches. Its failure case (one stale
  pixel on line 210) is rejected.
- At `94371ba` all three ticks show 0 differing pixels. An unfixed build
  (`3d058e4`) fails at 7462 with 6,046.
- Unit tests cover a missing tick, a match and a stale pixel.

[Record](research/m2.2b-sor2-slice.md#stage-1-picture-clause-2026-12-06-confirmed-saturn-emulator).

## 2026-12-06 — M2.2b: VDP1 bottom rows cleared

**Confirmed, Saturn emulator** (Mednafen 1.32.1 full cache, no cartridge,
`FAST=1`).

- `sat_video.c` starts a list with a polygon over rows 192–223 in colour 0
  whenever the buffer's previous list reached those rows (D-113).
- Held pictures at ticks 7462 and 15000 match the hold-life reference in
  every pixel (before: 6,053 and 6,764 pixels differed).
- Route timing is unchanged in late commits (only the accepted 8992 and
  13414 in play), lost ticks (10), starves (0) and drops (0). The fps and
  timeline clauses pass, and the join work RAM is `415f7141…7bb1`.
- Least plot slack in Stage 1 went from 36 to 18 lines; the polygon costs
  about 8 lines of VDP1 time a frame.
- A version that drew the polygon on every list dropped frame 675's list:
  frame 674 is a title frame at 97% busy.
- Still open: a picture check in the gate during Stage 1 play.

[Record](research/m2.2b-sor2-slice.md#vdp1-bottom-rows-cleared-2026-12-06-confirmed-saturn-emulator).

## 2026-12-06 — M2.2b: review reopens the slice

**Confirmed, Saturn emulator** (Mednafen 1.32.1 full cache, no cartridge,
quiet profile, `FAST=1`). Two read-only reviewers, each in a detached
worktree of `b4b7656`, tried to disprove the gate. One took memory and
resource ownership; the other took the result a player sees. Both rebuilt
the four images byte for byte equal to the record and reproduced every
recorded figure. Host parity was not re-run. **Colin's decision: reopen
M2.2b.** What disproves "Done":

- The slice halts when a player dies. The route without hold-life stops at
  `$00BBA0`, frame 8138.
- Sprite trails stay on display lines 197–223 throughout Stage 1, because
  VDP1 erases only in VBlank under `vdp1_sync_interval_set(-1)` (D-113).
  Colin saw the strip first.
- No sound effects play.

Also:

- The timeline's Genesis side is a constant.
- The gate parses lost ticks and starves but checks neither.
- The busy statistics skip frames 12289–13442.

Supported:

- memory: route `__end` `0x060F6E50`, 4,528 B under `0x060F8000`;
- packs: the stage region holds 512,000 of 520,192 B;
- no shared VRAM or sound RAM owners;
- no 68000 code linked;
- join agreement.

[Record](research/m2.2b-sor2-slice.md#review-2026-12-06-m22b-reopened).

## 2026-12-06 — M2.2b: gate passes at `b4b7656`

**Confirmed, Host and Saturn emulator** (Mednafen 1.32.1 full cache, no
cartridge, quiet profile). One chain in a detached worktree of `b4b7656`
rebuilt the join and route images, ran them (`FAST=1`), and ran
`CANDIDATE=<final>/join-run/wram.bin ROUTE_RUN=<final>/route-run
tools/decomp/sor2_m22b.sh <final>/gate` (19:18–02:56 CST). `gate: PASS`, all
five clauses:

- slice lifted 264/264;
- 60 fps: Stage 1 play 1636–15489, late only the accepted 8992 and 13414,
  0 VDP1 lists dropped, 0 starves; one more late frame is rejected;
- parity: 283 lifted entries, 1,902 mutants rejected; native run route
  15,491 ticks and join 3,151 ticks, 0 differ, every failure case rejected;
- timeline: 1.08 frames sample to plane latch, 2,048/2,048 plots before
  V(n+1); a frame-late sample is rejected;
- join: candidate `415f7141…7bb1` agrees; port 1 only is rejected.

Images rebuilt byte for byte equal to AN's: join `9cc2dc21…154c` /
`e1fb512a…b59e`, route `ffe91a78…1612` / `16841a3d…97b8`. Inputs: cartridge
`4a314edb…1369b1`, route `6bb95648…9eb33`, join script `6f010ac1…2ca67`,
idle script `e22de082…56506`, route summary `8c9a0e51…d127a`. The tracked
JSON is the gate report with the scratch path neutralised and the parity
line list reduced to counts. M2.2b is Done; physical sign-off is Colin's.
Still open: the two accepted late commits, order-aware pack residency, and
the strict build with all 25 `.ADP` streams.

## 2026-12-05 — Workspace cleanup (homelab archive)

**Confirmed, Host.** Archived closed experiment output and finished milestone
scratch from the `dcb8492` checkout to `plex-thin` under
`/mnt/HD/Seagate22TB/filebrowser-inbox/Archives/StreetsOfRageCollection-Saturn/`,
in two batches laid out like the 2026-11-28 ones (`artifacts.tar.zst`,
`MANIFEST.tsv`, `SHA256SUMS`, `verify.py`, `README.md` with restore steps):

- `2026-12-06T015129Z`: `local/exp66`, `local/exp82`–`local/exp100`,
  `local/m03`, `m21b`, `m22a`, `slave-sh2`, `merge66`, `natbench`, `con66`,
  `md-catalog.dat`; 4,700 files, 1,293,007,791 bytes. `links.tsv` recreates
  the 31 `local/exp99/pic` links into `exp97`.
- `2026-12-06T015345Z-mdrt`: `local/mdrt` except `exp67` (kept: the census
  tool reads its routes); 658 files, 160,976,689 bytes.

No member equals a cartridge input or firmware file by SHA-256; the 92
Mednafen profile links in run folders were left out. On the server,
`sha256sum -c SHA256SUMS` and `python3 verify.py` passed for both batches,
and one sampled file from each restored byte for byte. The Mac files were
re-hashed against the manifests just before removal (0 differ) and moved to
the macOS Trash with RetroArch's stock `database`, `assets`, `shaders` and
`overlays` downloads (357 MB; `core-src` and config stay). The working
folder went from 2.2 GB to 507 MB. Plex health passed before and after.
Nothing the running `b4b7656` gate reads was touched. The EXP-0100 CSV the
[direction review](research/collection-direction-review.md) recomputes from
is in the first batch.

## 2026-12-05 — M2.2b: Colin accepts two late frames; gate at `c7ce3bd`; gate tool reads the Saturn run

- Colin's decision: frames 8992 and 13414 (whole-plane redraws, Genesis
  overruns 3.6–6.4 frames, screen black) may commit late for now; tracked
  in known unknowns.
- Gate at `c7ce3bd` with candidate `415f7141…7bb1`: slice lifted 264/264,
  join PASS, native run PASS, `sor2_parity.sh` PASS; the parity clause said
  FAIL only because 14 `@inside` entries (no spec of their own) counted as
  missing, and the 60 fps and timeline clauses were hard-coded OPEN.
- Gate tool `02d4885`: `@inside` entries pass with their file's routine;
  `ROUTE_RUN` gives the 60 fps clause (Stage 1 play from the first
  display-on tick, 1636; only the accepted frames may be late; failure case
  one more late frame) and the timeline clause (1.08 frames, every VDP1
  plot before V(n+1); failure case a frame later). Dry run: all PASS.
- AN merged (`db76f8a`–`b4b7656`) after a re-check in its worktree: join
  BIN `9cc2dc21…154c`, `SOR2.BIN` `e1fb512a…b59e`, work RAM `415f7141…7bb1`
  unchanged; route BIN `ffe91a78…1612`, `SOR2.BIN` `16841a3d…97b8`; Stage 1
  late only 8992, 13414; 0 VDP1 drops; 0 starves; `$0017D0` parity and the
  native run pass.
- Final gate chain running at `b4b7656` in a detached worktree (both
  Saturn images rebuilt and run there, then `sor2_m22b.sh`).

## 2026-12-05 — M2.2b: last three Stage 1 frames (worker AN)

- Stage 1 late commits 3 → 2: 15222 on time (4,203 → 2,905 ticks, 83%);
  8992 11,158 → 5,338 (152%) and 13414 10,592 → 4,709 (134%) still late.
  Whole run 14 → 9 late (the rest are boot and loads). VDP1 lists dropped 0;
  lost ticks unchanged; Stage 1 busy mean 34.1%, p99 58.0%.
- Changes: a 32-row plane's repeated rows written only where the vertical
  scroll shows them; `$0017D0` sends a work RAM row as one
  `sor2_vdp_data_words` call (weak default per word, so host parity is
  unchanged; the Saturn's copies the stretch into the decoder's run); word
  stores in `store_plane`; two pattern names per long load with a high-byte
  table, written straight to the page; odd-length fills as `memset`
  (D-112).
- Left: a tile-map row still costs about 26 ticks; the map build is at the
  VDP2 write floor. 8992 and 13414 need 1.52× and 1.34× less. On those ticks
  the Genesis overruns 3.6–6.4 frames with the display on and the screen faded
  black. Decision for Colin: accept a late commit there, or fund a whole-map
  Saturn path.
- The 15230 (and 4260) picture differences against main are the VDP1
  framebuffer parity at the hold: the two framebuffers differ only in the
  bottom lines' sprite pieces (known unknowns).
- Checks: pictures 600 and 1050 0 of 71,680; 9005 identical to main;
  `sor2_parity.sh` `$0017D0` 7/7 mutants; native run PASS;
  `vdp_port_check.sh` passes, mutants 1–6; join `wram.bin` unchanged
  (`415f7141…7bb1`); pytest 483 passed.

## 2026-12-05 — M2.2b: cheaper Stage 1 frames (worker AM)

- Stage 1 (frames 1770–15489, 2P route, Mednafen full cache): late commits
  13 → 3 (8992, 13414, 15222); busy mean 35.8% → 33.4%, p99 69% → 57%,
  max 743% → 318%; whole run 36 → 14 late (the rest are boot and loads);
  VDP1 lists dropped 1 → 0. No queue, no frame cut, no deferred VRAM update.
- Changes: long-word VBlank-in copy (it fits VBlank again); CPU access in
  every free VDP2 cycle slot (display-time writes about 84 → 28 cycles a
  long); `memset` fills; a direct data-port path into the decoder's run,
  without per-word FRT timing; word-wise plane stores and marks; row-by-row
  rebuild when a quarter of a plane is pending (D-111).
- The 3,200-tick sound steps were the next VBlank-out handler waiting for an
  INTBACK a late commit had shifted; gone with the late commits.
- Left: 8992 and 13414 (a whole-plane redraw: about 6,000 ticks of game logic
  plus two plane rebuilds) and 15222 (two fills plus two plane rebuilds).
  Each needs a decision: a 64×32 plane layout (halves the map writes; 15222
  would fit) or a rule for ticks the Genesis itself overruns.
- Checks: pictures at 600 and 1050 0 of 71,680; 9005 and 15230 identical
  before and after; `vdp_port_check.sh` passes; join `wram.bin` unchanged
  (`415f7141…7bb1`); pytest 483 passed.

## 2026-12-05 — M2.2b: the lost-tick rule (worker AL)

- `sor2_vblank_interrupt()` notes a stage graphics DMA of 5,200 words or
  more with the display on (`sor2_vblank_tick_lost`). The host native run
  and the Saturn scheduler skip the next logic tick on it (D-110; the
  AGENTS.md exception). The host native run's observed mirror is gone. It
  now fails on any tick where the rule and the reference's lag disagree.
- Host native run: the route passes 0–15,490 and the join passes. The lost
  ticks equal the 13 reference lag ticks. The failure cases are rejected:
  rule off (665), threshold 6,753 (665), threshold 3,840 (1639), idle
  (2161) and the `$010F0C` mutant (4688).
- Parity for `$00049A`, `$000208` and `$00046A` passes; 31 of 31 mutants
  are rejected.
- Saturn join candidate (Mednafen, `SOR2.BIN` `e9bc2155…`): `p2-join`
  agrees.
- Saturn 2P route: it plays to the end of Stage 1, with no `$00CF68` stop,
  and stops at Stage 2's pack. Its lost frames are the reference's lag
  ticks, and its work RAM equals the reference at 9100 and 13440 (outside
  the driver and the stack).
  - Stage 1 busy mean 35.8%, with 13 late commits. Each is within a frame
    of a Genesis overrun.
- Threshold 5,200: with `md_bus.c` rates, what fits depends on the DMA's
  start (4,932–3,710 words), so there is no fixed capacity. The band
  3,841–5,199 is a known unknown.

## 2026-12-05 — M2.2b: stage frame register flow (AK merged)

- `sor2_left_t` carries D3.B/D6.W/D7.W/A6 out of each callee through
  `$00762C`, replacing the `$FFFF`/`$FFFC70` stand-ins.
- Host whole-game native run on `main`: route 0–15,490 passes (0 ticks
  differ), the join passes, idle and mutant failure cases are rejected. Parity on `main` for the 20 entries passes (219 mutants rejected).
- Still unmodelled: enemy handler D6/D7 leftovers without an area move,
  palette handler A6, handler D3 (none changes compared state on the
  routes).

## 2026-12-05 — M2.2b: AJ merged; M0.3 audio flow re-run

- The latency branch (6 commits) is rebased onto `main`. Its discoveries are
  renumbered D-108 and D-109, after AI's D-107.
- Checks: the decoder check `vdp_port_check.sh` passes, and all 5 mutants
  are detected. pytest passes 483 tests.
- The M0.3 audio flow on `sat_audio.c` as changed passes in Mednafen with
  no cartridge and with `extram4` (BIN `d61c4dc6…`).

## 2026-12-05 — M2.2b: host whole-game native run

- `tests/parity/sor2_native_run.sh` runs the reset, the main loop and
  every lifted routine on the host beside the lag-free reference, and
  compares work RAM and the VDP at every frame wait.
- Join script: pass, 3,151 ticks, 0 bytes differ. Its tick-2161 work RAM
  passes `p2-join --candidate` (Host tier).
- Route: equal to tick 8945. At tick 8946, `$FFFC36`–`$FFFC39` differ
  (the D6/D7 that `$008812` saves; `sor2_stage_frame` does not carry
  them). Nothing else differs to 15,490.
- Failure cases: player 2 idle on the native side, and a `$010F0C`
  mutant, are both rejected.
- `@whole-game` specs: `$000208` and `$00046A` take their result from
  the native run, and the gate's parity clause requires it to pass.
- Lag frames: all 13 come from the VBlank handler's stage graphics DMA
  overrunning the frame (D-107). This explains the Saturn slice's
  `$FFF03B` and `$00CF68` divergences.
- Shim fix: a long read of `$A10008` is two word reads.
## 2026-12-05 — M2.2b: slice latency and missed commits

- Pads: INTBACK at VBlank-out with OPE 0 gives results 20 lines before
  VBlank-in; the pad step runs at the frame's start, so frame n's logic
  uses a sample 1.4 ms old (was read at V(n) + 5.6 ms, used at V(n+1)).
- Sprites: VDP1 plots at the commit (Yaul variable interval); every Stage 1
  plot ends before V(n+1), so sprites show with the planes. Sample to
  screen: 1.08 frames for both (was +0.66 / +1.66 over the Genesis).
- Music starts spread over 39 frames (`sat_audio_bgm_start`); a stop no
  longer waits ~24 ms for the driver's ring clear.
- Character select: VDP decoder data runs and 1 stream sector a frame;
  0 late, max 96% (was ~50 late at ~104%).
- Missed commits over the 2P route: 34 → 25, all at loads with the display
  off; the Genesis reference overruns on all of them but 1138–1139.
  Stage 1 1770–11821: mean 31.6%, max 84%, 0 late. Pictures at ticks 600
  and 1050 still equal `md_render`
  ([record](research/m2.2b-sor2-slice.md#latency-and-missed-commits-2026-12-05-supported-emulator)).

## 2026-12-05 — M2.2b: the slice SOR2.BIN runs Stage 1 with two players

- The slice draws through `sor2_rnd`, runs AD's lifted reset and main
  loop, and plays the 2P brawl route (hold-life) to frame 11,821 in
  Stage 1, where it stops at `$00CF68` (not reached by the reference).
- Pictures at ticks 600 and 1050 equal `md_render` (0 of 71,680 pixels).
- Stage 1: busy mean 29.0%, max 62.9%; work ends by 73.3% of a frame;
  0 late. 34 late commits at loads and music starts.
- Shim: I/O control read-back, TMSS no-op, PSG counted.
- Join image at tick 2161 written (`wram.bin`); it fails the check.
  The reference skips the mode's VBlank work on frames 665, 1765 and
  1768; the Saturn does not (`research/m2.2b-sor2-slice.md`).

## 2026-12-05 — M2.2b: eight-worker batch, 240 of 256

- Workers Q–X lifted objects, items, enemy states and stage end. The
  slice has 240 of 256 game routines lifted; 16 left.
- Sound requests replay (the driver's device reads continue the
  caller's answers); `@through-waits` checks code after a frame wait.
- Fixed at merge: two duplicate lifts; `$013DAA` now goes on into
  `$0141E2` with D3 instead of `sor2_outside_slice`.
- Weekly 12% → 17%: about 0.6% a worker, ~6% of a 5-hour window.

## 2026-12-05 — M2.2b: six-worker batch, real slice size

- 73 entries lifted, including the player dispatchers `$00B4CC` and
  `$00B44E`; every worker's entries re-checked on `main`.
- The queue counted 738 points inside other code as entries. The slice
  has 256 game routines: 157 lifted, 99 left.
- `sor2_outside_slice(pc)` for dispatch slots and calls no route runs.
- Replays stop at `$001A5E`'s wait too; `@from`, `@join-every`; the
  liftbench passes D0–D7.
- Weekly 8% → 12%: about 0.67% a worker. Next batch: eight workers.

## 2026-12-04 — M2.2b: five-worker batch, device reads

- 29 entries lifted (85 of 1,054); every worker's entries re-checked on
  `main` (401 mutants rejected).
- `sor2_dev_read` boundary for pad, version, Z80 bus and VDP status reads.
- Fixed: a failing sweep had made mutants count as rejected.
- Weekly 5% → 8%: about 0.6% a worker. Next batch: six workers.

## 2026-12-04 — M2.2b: three-worker batch, stage packs, frame wait

- Workers C, D and E lifted 24 entries (56 of 1,054 lifted); every one
  re-checked on `main` (198 mutants rejected).
- `$0030C0` copies LZ streams from the packs, which hold them unpacked;
  `sor2_data` reads the stage's packs after the core.
- `$001A18`'s wait for VBlank is the boundary `sor2_wait_vblank`;
  replays stop at it on both sides.
- Usage: weekly 3% → 5% for the batch, about 0.1% an entry. The 40%
  cap covers about 350 more entries, not the ~1,000 left.

## 2026-12-04 — M2.2b pilot: two workers, 14 entries

- Worker A (HUD, VDP writes through the new boundary) and worker B
  (seven leaves) lifted 14 entries in about 22 minutes. Every entry was
  re-checked on `main`: 67 of 67 mutants rejected.
- Usage: about 0.43% of a 5-hour window an entry.
- Harness fixes: a CPU limit on mutants, mutants that do not compile
  fail without stopping the run, no-capture and plain-fail stops, and
  `CORE=`.

## 2026-12-04 — M2.2b: one parity spec file per entry; lift queue

- `tests/parity/sor2/XXXXXX.c` holds each entry's adapter, capture
  spacing, sweeps and mutants. They match the old tables for all 17
  entries. An entry with no spec fails the run.
- `sor2_m22b.py queue`: 1,037 entries to lift, callees first, hottest
  first; 950 game entries, then 87 sound driver entries
  (`research/m2.2b-lift-queue.tsv`).
- Worker guide: `docs/m2.2b-lifting-guide.md`.

## 2026-12-04 — M2.2b probe decided by estimate: about 45% of a frame

- Renderer subset `src/sor2/render/sor2_draw.c` (the seed's two
  converters, no emulated-VDP hook); same output as the seed on 2,000
  random tables (`tests/c/test_sor2_draw.c`).
- `drawbench_capture` writes frame 7462's tables and per-frame DMA bytes
  (Stage 1: 2,688 on 7462, p99 3,744, most 16,064 on 11020).
- liftbench with `DRAW.BIN`, Mednafen full cache: sprites 135 commands
  22,160 cycles cold, line scroll mode 3 4,608, a CPU copy of 16,064 B to
  VDP1 VRAM 49,176; 16.9% of a frame. `CHECK: PASS 37 CALLS`.
- Estimate, worst cases stacked: 11.5 + 5.9 + 16.9 + 2 + 7.2 + 1 = ~45%
  (limit 80%; ~61% with every estimate doubled). The probe passes; the
  rest of the slice is lifted.
- Found: after a stream restart the feed moves up to 8 sectors in one
  frame (~47% of a frame). The slice needs the limit at 1–2.

## 2026-12-04 — M2.2b probe: `$00EFA0` lifted; seventeen timed

- `$00EFA0` (an enemy's walk step; takes D3.W, calls `$00EDDC`) is lifted;
  6 of 6 mutants rejected. `LIFT.BIN` call records now carry D3.
- Frame 7462: 49,800 / 34,367 SH-2 cycles (11.1% / 7.7%). Frame 9595:
  51,624 / 36,429 (11.5% / 8.1%). Both `CHECK: PASS`.
- Full parity (seventeen routines): 2,548,928 replays, 85 of 85 mutants
  rejected (28 min).

## 2026-12-04 — M2.2b probe: four more entries; sixteen timed

- Lifted: `$00E508` (enemies in use; returns D0), `$007B20` (type-`$6C`
  timer), `$00F234` and `$00F342` (an enemy's target player; return C,
  A0, D0.W, D1, D2.W, D3.W, all compared with the reference). The
  strict-only mutants of `$00F342` run only against its own captures.
- Frame 7462: 46,840 / 32,115 SH-2 cycles (10.4% / 7.2%). Frame 9595:
  49,304 / 34,805 (11.0% / 7.8%). Both `CHECK: PASS`.
- Full parity (sixteen routines): 2,490,192 replays, 79 of 79 mutants
  rejected (27 min).

## 2026-12-04 — M2.2b probe: `$0052B4` lifted; twelve entries timed

- `$0052B4` (grab search; returns the object, compared with the
  reference's A3) is lifted. 7 of 7 mutants rejected after a sweep with
  the target off the ground was added (the `+$5E` test was otherwise
  untested).
- It does not run on frame 7462. Frame 9595, the busiest where it does,
  costs 43,776 / 33,453 SH-2 cycles (9.8% / 7.5% of a frame), more than
  7462 with fewer instructions. The probe takes the worst of several
  frames.
- Full parity (twelve routines): 2,282,626 replays, 58 of 58 mutants
  rejected (23 min).
- The remaining hot entries are mostly dispatchers into state handlers
  (`$00B4CC` player, `$00DD76` enemies, `$010AF0` the objects at
  `$FFF700`), the VBlank handler and VDP writers (renderer subset), and
  the sound driver (audio).

## 2026-12-04 — M2.2b probe: the object pass lifted; eleven entries timed

- `$01101A` (places a large object's linked object) and `$020BDC` (the
  per-frame object pass) are lifted. The pass calls the five lifted sprite
  and animation routines and `$01101A` as C. Parity for the two: 13 of 13
  mutants rejected. A `$01101A` sweep down to animation -8 read
  cartridge bytes outside the pack; it now runs 0 to 8. A `$020BDC`
  mutant that follows a negative `+$1F` was equivalent (it names memory
  outside the object tables) and was replaced.
- Frame 7462 with eleven entries (28 calls, 64,748 68000 cycles): 42,504 /
  31,545 SH-2 cycles, 9.5% / 7.0% of a frame. `CHECK: PASS 28 CALLS`.
  The pass alone is 22,736 / 21,880. Benched one call at a time its 112
  calls took 48,304 cold, because the bench purges the cache per call.
- Open: the pass takes 54,242 68000 cycles in one replay, but its calls
  replayed apart took 65,040, with the same instructions (known
  unknowns).
- Full parity (eleven routines): 1,651,048 replays, 51 of 51 mutants
  rejected (18 min).

## 2026-12-04 — M2.2b probe: `$004B18` lifted; nine entries timed

- `$004B18` (the first of the six objects at `$FFF700` that the object in
  A2 touches) is lifted. It returns C and A3; parity compares both. The
  work ranking's `$004B10` is this entry: `$004B10` holds data that
  decodes as two `ORI.B` (D-103).
- Its X test is `CMP.W; BPL` (N alone). A signed-compare mutant is
  rejected by a sweep over the whole half-width range. A mutant that
  skips the sixth object passed until a sweep forced only that object.
- Full parity: 1,646,516 replays, 38 of 38 mutants rejected (17 min).
  Unit tests 473 passed. `tests/parity/sor2_parity.sh` takes `ENTRIES=`.
- Frame 7462 with nine entries (139 calls, 75,546 68000 cycles): 68,128 /
  30,509 SH-2 cycles, 15.2% / 6.8% of a frame. `CHECK: PASS 139 CALLS`.
  `LIFT9.BIN` `6f5c7906…72d0ead`, ISO `75499019…a944c25`.
- Next: `$01101A` (linked object) and `$020BDC` (the object pass, which
  calls six lifted routines).

## 2026-12-04 — M2.2b probe: `$0053EA` lifted; eight entries timed

- `$0053EA` (depth overlap; returns C) is lifted. Parity compares the
  returned flag with the reference's C. The full suite passes: 1,396,276
  replays, 31 of 31 mutants rejected.
- Frame 7462 with eight entries (139 calls, 73,154 68000 cycles): 67,064 /
  30,460 SH-2 cycles, 14.9% / 6.8% of a frame. `CHECK: PASS 139 CALLS`.
  `LIFT.BIN` `8e138c93…7d821f28`, image `347a7925…742260b4`.

## 2026-12-04 — M2.2b probe: Colin chose probe first; seven entries timed

- **Decision.** Colin chose probe first. The master plan now defines the
  probe: the 75 hot entries lifted with parity, timed on the busiest Stage 1
  two-player frames (cold), plus the renderer subset, `Streamed` audio and
  the last ~1%. It passes at ≤80% of a frame. Lifting the rest of the slice
  waits for it.
- **`$00EDDC`.** Lifted (walkable area). Parity now compares returned values
  with the reference's registers, each entry names its object register, and
  sweeps can set absolute work RAM addresses. All 10 mutants are rejected.
  A first choice of area rows misread the table and missed the wall path.
- **Bench.** `liftbench_pack` writes `LIFT.BIN` for any entries
  (`NATBENCH_ENTRIES`). On frame 7462 the seven lifted entries took
  92,136 / 52,564 SH-2 cycles (cold / warm). With a page directory in
  `sor2_data` they took 76,928 / 40,268. With native 16-bit work RAM access
  on the SH-2 they take 63,976 / 30,473, which is 14.3% / 6.8% of a frame.
  `CHECK: PASS 127 CALLS` in each run.
- **Mistake.** Rewriting the record's opening cut out its middle sections
  (the slice was taken to the last `## Gate clauses`). The record was
  restored from git and the edits reapplied.

## 2026-12-04 — M2.2b: lifted routines timed on the SH-2 (gate still open)

- Added `saturn/liftbench`, which times the lifted C on the SH-2 as `SOR2.BIN` compiles it, with no 68000 code linked. Also added `tools/host_ref/mdrt/liftbench_expect.c`, which checks every call against the interpreter and writes the Saturn self-check's expected checksums.
- The busiest Stage 1 two-player frame on the lag-free reference is 7462 (112 calls, 65,040 68000 cycles). In Mednafen 1.32.1 (full cache, `-ss.cart none`, quiet profile, `FAST=1`), the first build took 110,784 / 83,820 SH-2 cycles (cold / warm). After the sprite builder looked up its frame data once instead of once per piece: **64,624 / 38,059 (14.4% / 8.5% of a frame)**, 10.2 / 6.0 cycles per 68000 instruction. `CHECK: PASS 112 CALLS`.
- Failure cases: one flipped `EXPECT.BIN` word showed `FAIL 1 BAD, FIRST 6`. The host mutant `0x81u + OBJ_Y` differed on 11 calls. The edge mutant `x <= 0x60u` is not caught on this frame; the parity sweeps catch it.
- A run looked stalled at `MEASURING` at 25 emulated seconds. A trace build with interrupts on showed every call returns; the masked run finishes by 50 s (slow untimed restore and checksum).
- `tools/host_ref/mdrt/natbench.sh` no longer links (the seed's `sor2_natives.c` now refers to every seed routine); the record's commands link `sor2/*.c` instead.
- Record: [research/m2.2b-sor2-slice.md](research/m2.2b-sor2-slice.md#saturn-timing-of-the-lifted-routines-2026-12-04-confirmed-emulator). The gate stays open: there is no slice `SOR2.BIN`, and Colin's probe-first decision is still pending.

## 2026-12-04 — M2.2b: slice scope, per-tick work, and the join check (gate open)

Goal: complete `M2.2b` against the committed plan. Read the M2.2a record
and ledger first. No `src/sor2/game/` exists yet, so no Saturn candidate
can run. This session measured what the slice must lift and where Stage 1's
per-tick work is. It also built the gate driver and exercised the
design-review failure case on the reference. Host tier throughout.

- Entry point `tools/decomp/sor2_m22b.sh OUT` (new): the reference with
  the trace hook, `callgraph.py`, the two-player route and the mid-game
  join script with `--pc-first`, a Stage 1 per-address instruction count
  (`tools/decomp/pc_count.c`, new), then `tools/decomp/sor2_m22b.py gate`.
  Run twice: same JSON apart from the command, byte-identical counts.
  `tests/unit/test_sor2_m22b.py`: 5 tests on synthetic data, all pass.
- Slice: 1,054 entries (967 game, 87 sound driver), 11,892 instruction
  starts run; all 49 seeds in it, 1,005 to lift. Stage 1 averages 6,906
  non-idle 68000 instructions a tick (profile build: median 7,182, p99
  9,965). 99% of that is in 75 entries: 40 seeds, 12 sound driver and 23
  other game entries.
- Join check: player 2's object is `$FFF000`–`$FFF0FF`. At join tick
  2161 the join and idle scripts differ there (`$FFF001`, `$FFF03B`). They
  agree at 2160, and a repeat run agrees. A port-1-only reader differs in
  the same bytes and is rejected.
- Gate open. Every Saturn-side clause lacks a candidate. The decision point
  (60 fps, packs) can only be taken after almost all of the slice is
  lifted, while 99% of the per-tick cost is in 75 entries. Decision asked
  of Colin: should a cost probe on those entries, plus the renderer subset
  and `Streamed` audio, come first?

Lifting started in the same session. `src/sor2/game/` (no 68000 state;
work RAM in `g_wram`, cartridge data from `CORE_US.PAK` via `sor2_data`)
now holds `$020D0E`, `$020DF4`, `$021F6A`, `$021E98`, `$021DD8` and
`$010F0C`. The new parity entry point, `tests/parity/sor2_parity.sh`,
replays route and join captures on the interpreter and on the lifted C under
ASan/UBSan, with sweeps and pokes for rare paths and mutants as the failure
case: 515,380 replays pass, 17 of 17 mutants rejected. On the way:
- Cull-edge mutants survive the route's captures alone.
- One mutant was equivalent to the original.
- `$020DF4`'s `$FA00` split needs the two `$F9xx` objects, visible in 2 of
  512 captures.

Remaining uncertainty: the hot set gives each shared instruction to its
lowest entry. Ownership could move between neighbouring handler entries.
That does not change the totals. Renderer and audio cost are not measured.
[Record](research/m2.2b-sor2-slice.md).

## 2026-12-04 — `ENDING.PAK` review (two read-only reviewers)

Reviewed `ff756b6` against the M2.1b and M2.2a gates. One reviewer tested
memory and resource ownership (pack rebuild, `SOR2.map`, sector
arithmetic, eight replayed routes). The other tested the result a player
sees (`p2-join` re-run, disc rebuilt to the same BIN, muted Mednafen
`packs` flow on cart `none`). Neither disproved a gate clause. Three
statements in the record were wrong and are corrected:
- The largest two-section region is Stage 3 at 421,888 B, not 419,840 B.
- `CORE_US.PAK` shrank mostly because the ending streams moved out and
  DAC-only bytes were attributed. Executed code accounts for only
  20,972 B of the 70,442 B that left it.
- The gate disc carried none of the 25 `.ADP` streams, not two.

Two items stay open (`docs/known_unknowns.md`):
- Pack residency at read time. After the ending, the game reads `MENU.PAK`
  streams again.
- The strict `.ADP` build.

The entry above (`CORE_US.PAK` "more bytes known as code") is kept as
written. [Record](research/m2.2a-sor2-enumeration.md#review-2026-12-04).

## 2026-12-04 — `ENDING.PAK` (Colin's decision after M2.2a)

The ending's 13 LZ streams now go to a new `ENDING.PAK` (stage region,
after Stage 8). `sor2_census.py` marks context-9 streams as the ending only
after a run has played Stage 8 (Duel also sets the stage word past 8), and
keeps each art block's longest DMA (a shorter partial DMA from a new run
could otherwise shrink a block). `sor2_layout.json` was regenerated from the
M2.1a census runs plus the twelve M2.2a routes: `MENU.PAK` 90 KiB,
`ENDING.PAK` 72 KiB, `CORE_US.PAK` 334 KiB (was 396 KiB: more bytes known
as code). The verifier first failed because its LZ check listed no ending
streams; with them, all 98 streams match the game's routine. Every budget
and coverage check passes on both route sets; Mednafen (quiet, muted) loads
all 36 packs on both carts. [Record](research/m2.2a-sor2-enumeration.md#ending-pack-2026-12-04).

## 2026-12-04 — M2.2a: *SoR2* enumeration and parity harness (gate passes)

Host tier. [Record](research/m2.2a-sor2-enumeration.md),
[JSON](research/m2.2a-sor2-enumeration.json). Entry point
`tools/decomp/sor2_m22a.sh OUT_DIR`; a clean re-run from `91550a8` gave an
identical report.

- **Reference that does not lag.** `run_mdrt --lag-free`: before each VBlank
  a 68000 not yet in its frame-wait poll runs on with the frame clock held;
  DMA, FIFO and YM busy finish at once meanwhile (a held clock never cleared
  them: first giveups at `$1734` and `$04152E`). The EXP-0067 routes leave
  their game at frame 156 without the natives, so the bot (`--reference`,
  `--p2 mirror`) recorded five new whole-game routes (1 h 33 min, five at
  once; another project's Mednafen shared the machine).
- **Two-player input.** One parser (`pad_script.h`) for `run_mdrt`,
  `bot_server` and `step_core`; `pad_script.py` takes several spans to a
  line. Player 2 joining at tick 2161 against player 2 idle: both
  references identical before, different on every tick after. With player
  2's buttons removed (the old readers) both are identical: the check fails
  as it must.
- **Static enumeration.** The translator's decoder declines interpreter-only
  instructions, so `m68k_decode.py` decodes the full 68000 set (lengths
  agree on all 30,227 shared instructions). Misses found by the dynamic
  check and fixed one at a time: nested self-relative tables, `BRA.W`
  tables, pointer runs, data records, over-read pointer tables making
  routines inside instructions (now a pointer must land on a known start or
  after a terminator), and data after an `RTS` decoding as code (byte
  immediates must be `$00xx`/`$FFxx`). Result: 2,232 entries, 0 executed
  instructions missing.
- **Gate:** passes (data reads 123,611 B, packed 140,364 B of 425,984 B;
  M2.2c batch list in TASKS.md). The driver first gated M2.1b's pack
  coverage too, which the plan's M2.2a gate does not include; it fails on
  the ending's 13 LZ streams and two short art blocks, and is now reported
  with a decision for Colin.
- **Corrected in the record before commit:** "routines ran" first counted
  only the first owner of an executed instruction (577); by executed entry
  it is 1,801.
- Not done: the `gsaurus` cross-check (download needs Colin's OK).

## 2026-12-03 — Gap review: census, switch recovery, footprint, BUP, ADP, SCSP, 2P input

A second pass over the master plan and [TASKS.md](TASKS.md) against the
pinned Yaul image (`ijacquez/yaul@sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104`)
and retained source. No Saturn or emulator run. The plan, the ledger and
[docs/known_unknowns.md](docs/known_unknowns.md) were revised.

Checked (Host):

- **Yaul link and heap.** `ldscripts/yaul.x` links at `0x06004000`, puts the
  master stack at `0x06002000`–`0x06003FFF` and the slave stack at
  `0x06000C00`–`0x06001FFF`, and ends at `__end = __bss_end +
  SIZEOF(.uncached)`. The disassembled `__mm_init` (`internal.o` in
  `libyaul.a`) makes a 40 KiB (`0xA000`) private TLSF pool in `.bss` and
  gives `__end` … `0x06100000` to the user pool. The plan's fixed
  `g_wram`/`g_core_pak`/fiber/scratch addresses therefore sat inside the
  heap. They are now `.bss` arrays, with one link `ASSERT`
  (`__end ≤ 0x060F8000`, BIN ≤ 400 KiB) for `M0` and `M2`.
- **Backup RAM.** The image has no Backup RAM header and `libyaul.a` has no
  `bup`/`backup` symbol, so `sat_bup.c` calls the BIOS library directly. The
  comment `"STREETS OF RAGE JAM"` (19 characters) became `"SOR JAM"`. The
  vector, area sizes, comment limit and block size are Leads for `M0.2`.
- **SCSP.** `src/audio/ym_scsp.c` (the `M2` `Synthesized` backend) uses Sound
  RAM `0x01000`–`0x5FFFF` and slots 0–29 with its own sequencer, overlapping
  the `Streamed` map. The plan now has one layout per mode and a full sound
  reset on every mode change; `Streamed` slots are BGM 0–1, SFX 2–27, PSG
  28–31.
- **`.ADP`.** The body started at `0x8040` (not a sector boundary) and the
  `0x8040`-byte load overran the 32 KiB pin into the stream ring. The header
  now has its own sector, `loop_head` sectors 1–16, the body `0x8800`, and
  `loop_head_bytes` is sized so the rejoin is sector-aligned (seek window
  ≥ ~697 ms).
- **Switch recovery.** Game → launcher staging overwrites the stage pack, so
  a failed read can no longer resume play: save first, retry, then a retry
  screen. Expected CRCs move into the handoff struct.
- **CORE census.** The ROM data-read set comes from `M2.2a`; the existing
  `MDRT_TRACE_HOOK` log records only accesses at or above `$A00000`.
  `M2.1a` now records lower and upper bounds and `M2.2a` settles the size.
- **2P input.** `tools/genesis/step_core.c` returns 0 for port 2 and
  `tools/mdrt/run_mdrt.c` sets only port 1. One per-tick two-port script
  format now feeds both references and the Saturn scripted-pad hook.

Each change names its owning subtask and the observation that fails its gate.

## 2026-12-03 — Design review of the master plan before kickoff

A full pass over [docs/sonic_jam_master_plan.md](docs/sonic_jam_master_plan.md),
[TASKS.md](TASKS.md) and the retained findings, before any `M0` code. No
experiment ran on a Saturn or an emulator. The plan, the task ledger,
[docs/architecture.md](docs/architecture.md) and
[docs/known_unknowns.md](docs/known_unknowns.md) were revised.

Checked against the repository (Host):

- **`M2.2` scope.** The plan said "55 seed routines plus the remaining ~9%".
  `src/native/sor2/` holds 49 lifted routine files plus the sound sequencer.
  A scan of `local/inputs/streets-of-rage-2-usa.md` for `JSR abs.l`
  (`$4EB9`), `JSR d16(PC)` (`$4EBA`) and `BSR.W` (`$6100`) with even targets
  inside the ROM finds 371 distinct targets (279 below `$030000`). The scan
  can count data that looks like an opcode and misses `BSR.S`, jump tables
  and object-handler pointers, so 371 is a rough lower bound (Supported).
  The source of the 9% figure was not found; it reads like a share of frame
  time.
- **VDP2 priority.** The plan gave plane B a low/high priority of 1/3. D-074
  records that per-character special priority replaces only the lowest bit,
  and that 2/3 on both planes with the tie-break order is the working
  scheme. `saturn/port/saturn_video.c` uses 2-word PNDs and sets `SFPRMD`
  for `NBG1` only.
- **Slave SH-2.** D-077 (two-way mode leaves 2 KiB of cache) contradicts the
  plan's cache-locked `<3.8 KiB` synth loop. D-075 measured a running slave
  costing the master about 13% of Stage 1 step time on the console.
- **Unowned modules.** `sat_video.c`, `sat_pak.c`, the `MANIFEST.BIN` writer
  and the frame-wait fiber had no task.
- **Inputs.** `local/inputs/` holds the three US/World ROMs only.

Reasoned, not measured (Modelled or Hypothesis):

- 44.1 kHz stereo ADPCM leaves the 68EC000 128 cycles a sample; a tuned IMA
  step is estimated at 80–100.
- A 2× CD reads a 150 KiB launcher in about 0.5 s, so a 250 ms return is
  out of reach from disc.
- A `loop_head` cut from the first loop iteration drops the tails of notes
  sounding at the loop end, and the header carried no decoder state for the
  splice.
- The retail game lags in crowded fights while its VBlank handler keeps
  running, so a tick-for-tick comparison needs a lag-free reference.
- `setjmp`/`longjmp` cannot resume a frame that has been left.

Changes made:

1. Execution order is now `M0` → `M2` → `M1` → `M3` → `M4` → `M5`, with a
   size census (`M2.1a`) right after `M0.1`. This replaces the order in the
   entry below.
2. `M2.2` is split into `M2.2a` (enumeration, dynamic cross-check, parity
   harness), `M2.2b` (Stage 1 two-player slice, with a stop-and-revise
   decision point) and `M2.2c` (remaining subsystems in batches).
3. The executable switch stages and CRC-checks the next image from the
   running program; the Low-WRAM stub only copies and jumps.
4. The `.ADP` format gains decoder state and a second-iteration `loop_head`;
   the 68EC000 decode cost is measured first in `M0.3`.
5. `Synthesized` mode uses the SCSP FM translator in `M2`; `slave_ym2612.c`
   is deferred. Every 60 fps gate also runs in `Synthesized` mode.
6. Gates now say what an agent may close: console sign-offs stay with
   Colin, JP/EU paths stay Unverified until those ROMs are supplied, and
   "seamless" has a numeric criterion.

## 2026-12-03 — Architectural Reset: True *Sonic Jam* Model

Following a full process and architecture review of `EXP-0001`–`EXP-0100`, Colin
approved a clean architectural reset onto the **True *Sonic Jam* Model**,
documented in the authoritative blueprint
[docs/sonic_jam_master_plan.md](docs/sonic_jam_master_plan.md) and active
milestone ledger [TASKS.md](TASKS.md):

1. **Architecture:** Standalone per-game native SH-2 C binaries (`LAUNCHER.BIN`,
   `SOR1.BIN`, `SOR2.BIN`, `SOR3.BIN`) with zero runtime 68000 emulation, zero
   partial AOT (`aot_recomp.py`), zero interpreter fallback, and zero simulated
   Genesis VDP/cycle stalls. Pre-pivot state is preserved at commit
   `2c89c2800bc05c5ec601640e9609f1b8782f39dc` (tag `archive/hybrid-exp0100`) and
   [TASKS_hybrid_exp0001_exp0100.md](research/archive/TASKS_hybrid_exp0001_exp0100.md).
2. **Hardware Target:** Stock 2 MiB Sega Saturn required for all retail games via
   offline build-time `.PAK` stage/player packs; 4 MiB Extended RAM cartridge
   supported strictly as an optional fast-cache upgrade.
3. **Audio (Option C — Dual-Mode):** Default gapless 44.1 kHz 4-bit Stereo ADPCM
   ISO data streams (`1× intro + 1× loop` via `ymfm`, first 32 KiB of loop
   pinned in SCSP RAM for zero-gap looping) + live pre-decoded SCSP PCM/PSG SFX,
   paired with a selectable `Synthesized` chip-audio toggle.
4. **Hub, QoL & Execution Order:** Rich `LAUNCHER.BIN` (3D clamshell shelf,
   graceful US/JP/EU edition selector at 60 Hz default, Sound Room jukebox,
   Box/Manual viewer, Smooth vs. Original display toggle, 6-button QoL
   shortcuts, `SOR_COLL_01` Backup RAM saves & Stage Select). Game porting order:
   `M0` (`libsor_saturn` + quarantine) → `M1` (`LAUNCHER.BIN`) → `M2` (*SoR2*) →
   `M3` (*SoR1*) → `M4` (*SoR3*) → `M5` (`REL-001`), with external ROM hacks
   deferred to post-v1 stretch goals (`STRETCH-001`–`003`).

## 2026-12-03 — Collection direction review (Superseded above)

Reviewed the playable code, task dependencies, title and edition coverage,
source comparisons, Saturn hardware reports, and alternate porting paths at
`138ab05`. The [review](research/collection-direction-review.md) records the
decision options, constraints and proposed next player-facing test.

**Confirmed, Host analysis of Saturn emulator records.** Recomputing the
EXP-0100 score from its retained 174,180-frame CSV reproduced 1.44 scored
hitches per nominal minute. There were 70 scored repeats, zero skipped
frames, 267 boot repeats and 123 repeats on 38 later frames classified
as stalls. The review includes the input hash and reproduction command.
Original-cartridge stall durations at those events remain open.

## 2026-11-28 Workspace cleanup

**Confirmed, Host.** Archived 17,050 files (982,492,694 bytes) from older
experiments, retired console cards and implementation scratch from the
`4c5bb44` checkout. The private homelab copy is on `plex-thin` at
`/mnt/HD/Seagate22TB/filebrowser-inbox/Archives/StreetsOfRageCollection-Saturn/2026-11-28T200520Z/`.
The archive preserves paths relative to the checkout root. Its `README.md`
explains how to verify and restore a single path or the entire archive.

Verified the uploaded bundle with `sha256sum -c SHA256SUMS` and checked every
member against `MANIFEST.tsv` with `python3 verify.py`. A sample diagnostic
CUE extracted with the documented command matched the original byte for byte.
Removed the verified local copies, 26,732 RetroArch files whose contents
matched the active profile, and obsolete emulator links and caches. The
secondary Python 3.12 environment had the same packages as a fresh
`uv sync --locked --offline --python 3.12` and was moved to Trash. The active
environment, current benchmark builds and pending console images remain local.
SHA-256 checks confirmed the original cartridge inputs and firmware were
unchanged. Plex and File Browser were healthy after the transfer.

A second batch archived 1,594 EXP-0062 frame images and CPU and bus traces
(357,800,216 bytes) under the same archive at `2026-11-28T211539Z-exp62/`.
The server verified each file against the SHA-256 manifest, and a sample
image restored byte for byte before the local copies were removed. The
Stage 1 routes, preparation files, logs and parity summaries remain local.

## 2026-11-23 — SESSION-0001

**Task** `ENV-001`, initial environment check for `EMU-001`.

Set up the empty repository following the four Saturn sibling projects.
Recorded the Sonic CD and cps2saturn revisions consulted and their
applicable practices in [the references](docs/references.md) and
[technical direction](docs/architecture.md). Carried over the MIT
license, uv wrappers, and source identity tool and its tests from Night
Warriors Deluxe. Enforced the dependency lock in the wrappers.

**Host evidence**

- `./setup_venv.sh` and `uv lock --check` succeeded with uv 0.11.7.
  The four synthetic tests and mypy passed on CPython 3.12.13 and
  3.13.13. Ruff lint and format checks passed.
- The CLI's SHA-256 for a synthetic file matched `shasum -a 256`.
  Git ignore checks passed for local input files, firmware, build
  outputs, and raw captures. Documentation and the lockfile are visible to Git.
- The installed Mednafen 1.32.1 binary on arm64 macOS reported the `ss`
  module and wrote its configuration under `local/mednafen/saturn/`
  when started with the [isolated profile](docs/mednafen.md). Binary
  SHA-256 `bd425e50439cfd332ab30d06a440957828806668e3306f287c13c52926f2d73e`.
  This verified profile initialization only.

The source catalog has open revision entries. A pinned toolchain, a
diagnostic image, and both Saturn boot checks are tracked in [TASKS.md](TASKS.md).

## 2026-11-23 — SESSION-0002

Completed REF-001. Read all 14 supplied ZIP archives in place using Python
zipfile, checked each member's CRC during reading, and recorded archive and
member identities in the [inventory](references/source_inventory.json).
Compared Mega Drive members to the [pinned catalog](references/README.md)
using size, CRC32 and SHA-1. Six distinct retail images matched. The two
first-game World cartridge members have the same SHA-256. The beta label
remains unverified. Expanded the ledger through per-title checks, collection
integration and release verification. No emulator run was part of intake.

## 2026-11-23 — SESSION-0003

Completed EMU-001. Reproduced stock Mednafen profile initialization and
matched the recorded Saturn executable hash. Verified the locally
available USA/Europe and Japan firmware against Mednafen's published
hashes and copied both into the project profile. Built a pinned Genesis
Plus GX core without source changes and used the installed RetroArch
frontend to record and replay a neutral synthetic run. A frame cap
provided a clean process exit after playback reached its end marker.
The two smoke recordings had different BSV header frame counts.
See [EXP-0001](research/experiments/EXP-0001/README.md) for commands and
observations. Saturn disc boot remains open in EMU-002 and the retail
cartridge baseline is ready in REF-002.

## 2026-11-23 — SESSION-0004

Completed SDK-001. Built the original Saturn diagnostic in the pinned
Yaul 1.0.0 Linux amd64 image. The first two builds isolated a timestamp
difference to ISO directory records. After fixing the record timestamps
at the image-building step, two clean builds produced byte-identical
CUE and ISO files. Verified the ISO startup header and first-read payload
against the compiler outputs. [EXP-0002](research/experiments/EXP-0002/README.md)
records versions, commands and hashes. EMU-002 is ready for the boot and
pad checks.

## 2026-11-23 — SESSION-0005

Completed EMU-002. North American Mednafen rejected the original `U`
image in the BIOS. Changed the area field to Yaul's four ordered entries
(`JTUE`) and kept the program unchanged. The new image booted from the
CUE, displayed its build ID and counted two Start presses. Rebuilt the
tested image with the normal build command and matched its bytes.
[EXP-0003](research/experiments/EXP-0003/README.md) records both outcomes,
the input sequence and the checksums for the console run.

## 2026-11-23 — SESSION-0006

Completed REF-002. Verified the World cartridge against the source
inventory and stepped the pinned Genesis Plus GX core with an explicit
input mask per frame. Two independent USA cold starts matched all 17
checkpoints through frame 1920. The route reached the opening stage with
Axel and confirmed movement against a neutral-input control.
[EXP-0004](research/experiments/EXP-0004/README.md) records the route,
frame convention, emulator settings and expected checkpoint hashes.

## 2026-11-23 — SESSION-0007

Completed REG-001. Replayed the same World cartridge and input route
under USA and Japan NTSC settings. The title and opening narration
changed with region, while the sample rate, frame rate and all sampled
checkpoints from the mode menu through the opening stage matched.
Repeated both regions' neutral intro and confirmed its language by
inspection. [EXP-0005](research/experiments/EXP-0005/README.md) records
the commands and regional hashes.

## 2026-11-23 — SESSION-0008

Built and verified the SYS-001 disc in Mednafen. The two pads moved
separate sprites. Port 1 Start controlled scrolling and port 2 Start
controlled a 441.000 Hz tone. The repeat used `-sound.volume 0` and
preserved the tone in the WAV. Three cold boots agreed on the VBlank
timing. Recorded the memory layout and verified the default HW-001
disc still rebuilds to its recorded hashes.
[EXP-0006](research/experiments/EXP-0006/README.md) records the commands,
hashes, measurements and pending console check.

## 2026-11-23 — SESSION-0009

Advanced `ARCH-001` to in progress while keeping `HW-001` and physical
`SYS-001` console verification open. Built static ROM inspection tooling
(`tools/genesis/inspect_rom.py`), added optional `--dump-state` support to
`tools/genesis/step_core.c` with a packed `GENPLUS-GX 1.7.6` state analyzer
(`tools/genesis/analyze_state.py`), and added a Saturn VDP2 cycle-pattern and
trilogy memory-budget verifier (`tools/saturn/vdp2_budget.py`), backed by 40 new
synthetic unit tests. Executed [EXP-0007](research/experiments/EXP-0007/README.md)
on *Streets of Rage (World)* (`MK 00001019-00`) in USA and Japan NTSC modes:
confirmed backward compatibility with `EXP-0004`/`EXP-0005` PPM manifests,
byte-exact cold-boot state determinism outside `YM2612` host-pointer offsets
(`0x2256e–0x234c1`), `320×224` non-interlaced output with active Stage 1 Window
HUD (`V=0x04`) and `Plane A` priority tiles, and recorded the working AOT
recompilation + VDP2/VDP1 bridge and CD-stream memory architecture in
[docs/architecture.md](docs/architecture.md).

## 2026-11-25 — SESSION-0010

Closed `HW-001`, `SYS-001`, and `ARCH-001` from the user's Satiator hardware
confirmation recorded in [EXP-0008](research/experiments/EXP-0008/README.md),
and started `PORT-001`. Built the clean-room portable C11 Mega Drive runtime
(`src/mdrt/`: 68000 core, VDP/DMA, system bus, and host RGB888 renderer),
synthetic C unit suites (`tests/c/test_m68k.c`, `tests/c/test_md_vdp.c`),
host runner (`tools/mdrt/run_mdrt.c`), and PPM diff tool (`tools/mdrt/diff_ppm.py`).
Executed [EXP-0009](research/experiments/EXP-0009/README.md) on *Streets of Rage
(World)* across the 1,920-frame `EXP-0004` (`ntsc-u`) and `EXP-0005` (`ntsc-j`)
routes: both regions booted to Stage 1 with zero CPU faults, 13/17 checkpoints
matched with 0 non-LUT pixel differences (`max_diff <= 17`), frames `1650/1710/1770`
matched within a 1–3 frame phase shift, and the Stage 1 Right-input control and
USA-vs-Japan title check passed cleanly.

## 2026-11-25 — SESSION-0011

Executed Checkpoint 2 of `PORT-001` in
[EXP-0010](research/experiments/EXP-0010/README.md). Added
`md_four_plane_2word_layout()` to `tools/saturn/vdp2_budget.py` (with unit
test coverage) and built the Saturn Yaul VDP2/VDP1/SMPC bridge in
`saturn/port/` (`main.c`, `saturn_video.{h,c}`, `Makefile`, `build.sh`).
Isolated initial dark-screen waits to ~3.0 MD fps C interpreter throughput
using a per-frame backdrop probe (`probe-fps`), then placed `md_system_t` in
High WRAM, added inline `fast_rom`/`fast_wram` bus paths to `src/mdrt/m68k.{h,c}`
and `md_bus.c` (regression-matched bit-for-bit on host `EXP-0009`), and gated
VDP2 nametable/H-scroll updates by dirty tile ranges. Rebuilt the clean image,
verified `MODE1/2352` `bchunk` round-trip and `SHA256SUMS`, and confirmed in
muted Mednafen `1.32.1` that `satiator/saturn-sor1.cue` clears Saturn BIOS to a
clean black screen and renders the SEGA™ logo at ~3.6 MD fps—establishing that
AOT 68000 translation is required next for 60 fps alongside SCSP audio.

## 2026-11-25 — SESSION-0012

Executed Checkpoint 3 of `PORT-001` in
[EXP-0011](research/experiments/EXP-0011/README.md). Implemented cycle-exact
`try_idle_spin_skip()` and `m68k_set_aot()` dispatch in `src/mdrt/m68k.{h,c}`,
shared `noinline` helpers in `src/mdrt/m68k_aot.h`, and the clean-room static
68000-to-C translator (`tools/m68k/aot_recomp.py`, backed by synthetic bit-exact
tests in `tests/unit/test_aot_recomp.py`). Verified `17/17 IDENTICAL` host
parity (`100.00%` match, exact insn/cycle/DMA counts) on both `ntsc-u` and
`ntsc-j` 1,920-frame routes. Moved `md_system_t` to Low WRAM (`0x00200000`) in
`saturn/port/main.c` and compiled `aot_gen.c` (`--max-insns 4000`, `1,372`
blocks) into High WRAM (`< 0x060eb0a0`), verifying the `MODE1/2352` Satiator
package (`bchunk` + Mednafen `1.32.1`) boots past SEGA™ (`t=22..26 s`) through
the Opening parallax cityscape (`t=38.5..45 s`) and scrolling narration
(`t=54..81 s`) cleanly with zero faults.

## 2026-11-25 — SESSION-0013

Ran `PORT-001` checkpoint 4 in
[EXP-0012](research/experiments/EXP-0012/README.md). Added `saturn-wram`, a
synthetic diagnostic that independently places the 68000 CPU state and
64 KiB RAM buffer in High or Low WRAM. Two cold boots of its verified
`MODE1/2352` image in muted Mednafen 1.32.1 gave identical timings and
passed all state and memory checks. Moving the buffer to High WRAM cut
median ticks by 5.5–5.6%. CPU placement changed the median by under 0.2%
with the buffer held in place. Both older diagnostic builds reproduced
their recorded hashes and all 71 host tests passed. Console timing and
full-frame measurements are pending.

## 2026-11-25 — SESSION-0014

Colin reported a physical Saturn boot of the handed-off `saturn-wram`
diagnostic with `PASS` on all four rows. Recorded the hardware functional
result in [EXP-0012](research/experiments/EXP-0012/README.md). Numeric FRT
counts were unrecorded.

## 2026-11-25 — SESSION-0015

Completed `PORT-001` checkpoint 5 in
[EXP-0013](research/experiments/EXP-0013/README.md). The runtime accepts
caller-provided WRAM storage for the CPU, bus and VDP DMA. The Saturn
entry point puts that 64 KiB buffer in High WRAM. The synthetic DMA test
matched the prior layout in host counters and frame output, and all four
muted Mednafen cold boots produced the same green capture. All 71 host
tests passed. Full-frame timing and retail-route verification remain open.

## 2026-11-25 — SESSION-0016

Completed `PORT-001` checkpoint 6 in
[EXP-0014](research/experiments/EXP-0014/README.md). Added the separate
`--profile-wram` build and an original 68000 RAM/DMA fixture. High WRAM
reduced CPU step time by 2.70% in Mednafen. Both layouts required
four Saturn refreshes per guest frame. Two cold boots matched exactly.
Both host frame outputs matched, all 71 tests passed, and the
EXP-0013 normal build reproduced its hashes. Adopted Mednafen for
routine validation and grouped console checks at larger milestones.

## 2026-11-25 — SESSION-0017

Completed `PORT-001` checkpoint 7 in
[EXP-0015](research/experiments/EXP-0015/README.md). Booted the existing
WRAM diagnostic and frame benchmark twice each in Emir 0.4.0 with
scripted BIOS setup. Functional checks matched Mednafen. Emir held
the full-frame benchmark at three refreshes per guest frame for either
buffer placement, and the shorter diagnostic favored High WRAM for
CPU state. Recorded the timing differences and corrected the earlier
digest transcription to `29D16975`. Mednafen remains the routine
benchmark, with Emir available for functional cross-checks.

## 2026-11-25 — SESSION-0018

Completed `PORT-001` checkpoint 8 in
[EXP-0016](research/experiments/EXP-0016/README.md). The first shared
helper increased Mednafen CPU-step time. The retained version inlines
postincrement `ADDQ.W` in AOT self-loops, reducing CPU-step time by
11.1–11.5% in Mednafen and 12.4% in Emir on the same synthetic ROM.
Mednafen dropped from four refreshes to three per guest frame.
Guest counters, memory digest and host frame output matched the
baseline. All 71 tests passed.

## 2026-11-25 — SESSION-0019

Completed `PORT-001` checkpoint 9 in
[EXP-0017](research/experiments/EXP-0017/README.md). A synthetic SCSP
diagnostic played 72 consecutive pages in Mednafen through a 16 KiB
buffer. Two muted captures matched the expected PCM sequence across
all 294,912 samples per output channel. The offline check rejected
silence and stale-page controls. The maximum measured refill took
610 SH-2 FRT ticks. All 71 host tests passed and the prior subsystem
image rebuilt byte for byte.

## 2026-11-25 — SESSION-0020

Ran `PORT-001` checkpoint 10 in
[EXP-0018](research/experiments/EXP-0018/README.md). Added per-frame work
RAM and register traces to both drivers and a trace comparator. The first
RAM divergence from Genesis Plus GX moved from frame 45 to frame 57 after
adding M68000 instruction and EA timing, bus refresh delays, the reference
power-on frame position and line schedule, DMA duration and the DMA-busy
flag. The AOT build matched the interpreter on all 1,920 frames. A
one-frame lag remains from Nemesis decompression; VDP FIFO stalls are the
leading hypothesis. The Saturn image had silently overflowed High WRAM;
the build now fails on overflow and translates 2,800 instructions. The
image booted to the narration in muted Mednafen. All 75 host tests passed.

## 2026-11-25 — SESSION-0021

Ran `PORT-001` checkpoint 11 in
[EXP-0019](research/experiments/EXP-0019/README.md). The VDP FIFO model had
no effect on the route, disproving the EXP-0018 hypothesis. Per-instruction
traces from both runtimes then found Z80-area wait states, the reference's
interrupt sampling and acknowledge timing, and the YM2612 busy flag. Work
RAM now matches Genesis Plus GX through frame 1223 and all 17 checkpoints
match within the color-ramp offset. The first remaining difference, at
frame 665, is a Z80 RAM flag that only a running Z80 sets. AOT and
interpreter matched on every frame. The Saturn image booted to the
narration in muted Mednafen with 2,600 translated instructions.

## 2026-11-25 — SESSION-0022

Ran `PORT-001` checkpoint 12 in
[EXP-0020](research/experiments/EXP-0020/README.md). Disassembled the Z80
program with a new disassembler: it is a 4-bit DPCM DAC sample player with
nine samples in Z80 RAM and a mailbox at `$1FF6`–`$1FFF`. A Python model
reproduced all 118,519 DAC writes the reference made on the route, and a
per-path timing table matched 97.4% of write intervals exactly; the rest
were lengthened by 68000 bus requests. This supports decoding samples
ahead of time for SCSP playback instead of emulating the Z80.

## 2026-11-25 — SESSION-0023

Ran `PORT-001` checkpoint 13 in
[EXP-0021](research/experiments/EXP-0021/README.md). Added `md_dac.c`, a C
version of the Z80 DAC driver model, driven by the 68000's `$1FFF`
requests. Against the reference it produced the same values for all 71
plays, with a median start offset of about 4 Z80 T-states. 68000 behavior
was unchanged, all 83 host tests passed, and the Saturn image built and
booted with the model linked but not yet audible.

## 2026-11-25 — SESSION-0024

Colin asked to prioritize speed, ideally without requiring the 4 MB cart.
Ran `PORT-001` checkpoint 14 in
[EXP-0022](research/experiments/EXP-0022/README.md). Added a scripted
1,920-frame route benchmark to the Saturn port; every run matched the
host's instruction count and RAM digest. Moving the cartridge image to Low
WRAM (read from the disc), profile-guided AOT seeding, incremental
nametable updates, 32-bit frame-time arithmetic and specialized AOT
helpers took Stage 1 from 5.26 to 3.28 Saturn refreshes per frame. A
profile shows translated code, per-scanline overhead and the idle
fast-forward as the main costs; video conversion is under 650 ticks per
frame. No 4 MB cart is needed so far.

Continued in [EXP-0023](research/experiments/EXP-0023/README.md).
Merging event-free scanlines into one slice, moving system state to High
WRAM and VRAM to Low WRAM, cheaper translated instructions, a direct VRAM
DMA loop and, above all, translating code into regions (one C function per
group of blocks, branches as gotos) with one check per segment took Stage 1
68000 emulation to 3,686 ticks per frame, under the 3,729-tick budget, and
1.58 refreshes per guest frame including video. A size-optimized AOT build
was slower and was dropped. The emulation stayed identical to the host on
every run, and 86 host tests passed.

## 2026-11-25 — SESSION-0025

Design and scope planning session (no code changes or emulator runs). Recorded
curated ROM-hack coverage, memory/streaming targets, and launcher UX decisions
in [docs/architecture.md](docs/architecture.md) (section 7), added pending
milestones `HACK-001`–`HACK-003` and updated `COLL-001`/`REL-001` in
[TASKS.md](TASKS.md), and logged open hack/SRAM integration questions in
[docs/known_unknowns.md](docs/known_unknowns.md). Decisions captured:

- **Curated ROM hacks (generic user-patchable slot deferred post-v1)**:
  *Streets of Rage Plus* (`HACK-001` proof of concept on SoR1 World); *SoR2*
  *Restoration*, *Revisited / Enhanced*, *Sandbox*, and *Syndicate Wars* plus
  *Bare Knuckle III* English Translation (+ Fix Patch) and *SoR1 + SoR2 Music
  Mix* (`HACK-002`); and *TMNT: Shredder's Re-Revenge* as an intended v1 Bonus
  showcase behind an explicit host-side go/no-go gate (`HACK-003`). Authentic
  Mega Drive audio only (no CD-DA unless forced).
- **Hardware target**: Stock Saturn (2 MiB WRAM) with trace-assisted paged ROM
  caching in Low WRAM for 2–4 MiB payloads, plus an optional 4 MiB RAM cart
  fast-path.
- **Launcher UX (`COLL-001`)**: *Sonic Jam*-style `320×224` standing 3D
  clamshell cover shelf → edition-select screen, 1:1 Saturn 6-button mapping
  (`L`/`R` as `Mode`, `L + R + Start` soft-return), committed clean-room default
  covers under `assets/launcher/covers/`, and untracked local cover overrides
  under `local/art/covers/` (preferring angled `3D/` clamshells, including
  *Shredders Re-Revenge (USA) - Variant 2* red-stripe box art).

## 2026-11-25 — SESSION-0026

Ran `PORT-001` checkpoint 16 in
[EXP-0024](research/experiments/EXP-0024/README.md). Fixed
`tools/m68k/profile_entries.py` to start new profiled entries after
non-fallthrough instructions (`Bcc`, `DBcc`, `BRA`, `BSR`, `JSR`, `JMP`, `RTS`)
and regenerated `saturn/port/sor1_aot_profile.txt` (`1,998/1,998` covered in
6,000 instructions), cutting Stage 1 AOT dispatches from 100 to 30 per frame
and `STEP` from 423 to 144 ticks/frame. Streamlined `src/mdrt/m68k_aot.h`
(`aot_r{8,16,32}_fast` checking WRAM first after measuring a 73.5% WRAM /
18.9% ROM / 7.6% MMIO read split, single-call `aot_r*x`, `aot_be_r32`/
`aot_be_w32`, and local `aot_wram`/`aot_rom` pointers) and added within-segment
dead-flag elimination (preserving `X`) in `tools/m68k/aot_recomp.py`. Together
these brought Stage 1 68000 emulation from 3,686 to 3,031 FRT/128 ticks/frame
(3,578 including 547 ticks of video conversion; 1.37 refreshes/frame, 612/820
frames within one refresh) and Title/Menus from 3,401 to 2,617 ticks/frame
(1.33 refreshes/frame), with bit-exact host/Saturn parity (`WRAM B1484E6F`,
`VDP2 MAPS 828B1255`) and 88 passing tests. Tested region packing +
jump-table edges and reverted it after measuring a 75 tick/frame regression.
Booted the playable `saturn-sor1` image in muted Mednafen cleanly into the
Opening cityscape and narration.

## 2026-11-25 — SESSION-0027

Ran `PORT-001` checkpoint 17 in
[EXP-0025](research/experiments/EXP-0025/README.md). Added a per-frame
timing dump to the route benchmark (`BENCH_DUMP=1`, written over backup RAM
and read with `tools/saturn/bench_dump.py`), per-frame host event counts
(`run_mdrt --frame-stats`), an unattended runner
(`tools/saturn/run_bench.sh`) and a host parity gate
(`tools/mdrt/route_parity.sh`: CPU trace, work RAM trace, PPMs and final
VDP memory digest against the previous commit). The dump showed one refresh
is 3,507 ticks, not 3,729, and that the Stage 1 window mixes four workloads.
Measured costs led to: closed-form line events and 32-bit frame times,
run-based DMA, table masks and multiply-based shifts (the SH-2 has no
variable shift), an inline work RAM path in translated code with
out-of-line helpers that end a block by clearing its budget, narrow
register stores, a quick path for VRAM data port writes, slices that run to
the end of the frame, dirty marking only on changed video data, a cached
sprite command list, and frame pacing in the port. Stage 1 emulation went
from 3,034 to 2,115 ticks per frame and conversion from 552 to 69; with
pacing the route's gameplay sections run at 99.9–100.1% of full speed
(from 51.1% and 84.9%) and the stage load at 42.9% (from 27.2%). Host and
Saturn state stayed identical on every run (`WRAM B1484E6F`,
`VDP2 MAPS 828B1255`), the per-frame video digest matches a full-rebuild
build (`283C8AA5`), and 94 tests pass. GCC keeps the out-of-line stubs next
to their tests, and block reordering costs 71 KiB; a covered Mednafen
window stalls unless host vsync and blit time sync are off. Booted the
playable `saturn-sor1` image with pacing through the SEGA logo, Opening
cityscape and narration.

### PORT-001 cold-boot route speed (EXP-0026)

Completed `EXP-0026` across four verified iterations (`dmalines`, `coverage`,
`vdp_loops`, and final VDP2 conversion fast paths in `saturn_video.c`). Added
expanded AOT coverage (`2,567` entries across `boot`, `stage1`, and `combat`
traces), `BasicBlock` splitting at kernel `NEXT()` targets, `DIVU.W`/`DIVS.W`
translation, YM2612 busy-poll fast-forwarding, plane-strip/column-metatile
kernels, persistent `s_map_dirty` tracking, pre-tiled `update_a`/`update_b`
writes, and `NBG3` blank skip. Rejected a 64 KiB Low WRAM nametable shadow
after it regressed `boot` (`99.1% -> 98.6%`) and `combat` conversion (`104 -> 113`)
via write-through stalls. Verified `98 passed` in `./invenv.sh pytest -q`,
bit-exact `route_parity.sh` parity on both 1,920- (`vdp=373BEA16`) and 2,580-frame
(`vdp=0CC2B1CC`) routes, `BENCH_VERIFY=1` lockstep digest `283C8AA5` (`0` tile
mismatches), clean playable boot in muted Mednafen (`playable.2lnJ4N`), and
paced Mednafen speeds: `boot 99.4%`, `title 99.7%`, `stage1 99.9%`, `load 98.2%`,
`busy 100.0%`, and `combat 99.5%`. Details in
[EXP-0026](research/experiments/EXP-0026/README.md).

## 2026-11-25 — SESSION-0028

Ran `PORT-001` checkpoint 19 in
[EXP-0027](research/experiments/EXP-0027/README.md). Profiled the burst
frames left after EXP-0026 with a `MDRT_PROFILE=1` paced dump, host
`--frame-stats` counts and per-frame host instruction traces. The causes were
64 KiB VRAM fills in Low WRAM, sound driver YM2612 initialisation, the
`0x8394` bit-stream decoder, active-display VDP port streams and scene-change
conversions. `pace_present` re-based its schedule after each wait and allowed
only one refresh of catch-up. Made the schedule absolute with
`PACE_MAX_DEBT = 6`. The paced 2,580-frame route now reads `boot 100.2%`,
`title 100.0%`, `stage1 100.0%`, `load 100.0%`, `busy 100.0%` and `combat
100.0%` (unrounded 99.995–99.998% in the paced windows). Emulation totals
matched the reference, with 0 tile mismatches. 98 tests passed. The
playable image booted cleanly into the opening narration in muted Mednafen.
Each window displays 1–3 fewer frames. The burst frames themselves remain
candidates for per-frame work.
Added per-frame VBlank counts to non-profiled benchmark dumps (`SBD4`). With
them `bench_dump summary` counts refreshes exactly: every window used exactly
one refresh per frame (`360/360`, `740/740`, `820/820`, `54/54`, `116/116`,
`660/660`). The earlier 99.995–99.998% came from one refresh being about
3,507.09 ticks, not from lost time.
Continued EXP-0027 with per-frame cost work:

- Known-fill VRAM tiles brought four fill frames inside one refresh. The
  lockstep video digest stayed `283C8AA5`.
- Native YM2612 register writes at the sound driver's call sites cut 68000
  step time 4.8%. No combat frame's emulation now exceeds a refresh.
- A conversion-phase profile found that the largest remaining conversions are
  nametable rewrites when the display turns on.
- Converting maps while the display was off gave identical output (digest
  `CC2C4631` in both modes), but it dropped 30 frames against 29. It was
  reverted and recorded as a negative result.

## 2026-11-25 — SESSION-0029

Ran [EXP-0028](research/experiments/EXP-0028/README.md) to cost audio
synthesis before assigning the slave SH-2.

- Added a compile-time sound event hook (`MDRT_SOUND_LOG`) and
  `run_mdrt --sound-log`. Its counts match the emulator's YM, PSG and DAC
  totals, and host parity is unchanged.
- Added `--audio` to the Genesis Plus GX frame-step frontend, a ymfm-based
  host renderer, a project SN76489 and a comparison tool. The rendering tracks
  the reference: loudness r = 0.986 over the route, 0.818 in combat.
- Built `saturn/audio_bench`, which runs ymfm unmodified through C++ header
  shims. Its samples matched the host digest `B820BA8D`. Per guest frame:
  FM 11.33 refreshes, PSG 1.26, mixing and sound RAM writes 0.17.
- Real-time FM needs a cache-sized lower-rate core or SCSP FM translation.
Ran [EXP-0029](research/experiments/EXP-0029/README.md) after Colin chose
SCSP FM translation, keeping a project core as the fallback, to keep SH-2
time free.

- Read Mednafen's SCSP FM pipeline: sound stack, `MDL`, short-wave mask,
  envelope and pitch.
- Wrote `src/audio/ym_scsp.c` with host C tests, `saturn/sound_player` and
  `KEEP_AUDIO=1` audio capture in `run_bench.sh`.
- Translation cost 0.21 refresh per frame. Loudness agreement with the
  reference was 0.803, close to ymfm's 0.818. Timbre needs calibration.

## 2026-11-26 — SESSION-0030

Ran [EXP-0030](research/experiments/EXP-0030/README.md): game sound in the
port.

- Replaced `MDRT_SOUND_LOG` with a `sound_write` callback, reported by the bus
  and the YM kernel; the host logs are byte-identical.
- Added `saturn/port/saturn_sound.c`.
- Found and fixed a master-stack overflow from a 2 KiB DAC buffer.
- The paced combat route stayed at 100% with matching digests.
- The in-game sound tracks the reference (loudness r = 0.974).
- Sound costs up to 0.22 refresh per frame in combat. Combat displays 644/660
  frames, against 658 before.

## 2026-11-26 — SESSION-0031

Ran [EXP-0031](research/experiments/EXP-0031/README.md) after Colin heard
the beat as off in EXP-0030's recording.

- Replaying EXP-0030's frame timing showed FM reaching the SCSP 5–12 ms into
  each frame, at its flush, while DAC samples played on the ring's own
  clock. Drums trailed the music by about 10–33 ms and wandered.
- Added a hand-encoded 68000 register sequencer (`tools/audio/scsp_seq68k.py`)
  that applies queued, timed SCSP writes on the clock slot's time. Tested
  on mdrt's 68000 core and in Mednafen.
- Steered the DAC lead (target 1,800 samples) by small nudges: timeline
  jumps on the route fell from 29 to 4.
- Digests, 100% speed and step cost unchanged. Per-4 s loudness r against
  the reference rose from 0.41–0.98 to 0.69–0.995.

## 2026-11-26 — SESSION-0032

Ran [EXP-0032](research/experiments/EXP-0032/README.md) after Colin chose to
move the DAC ring writes to the sound CPU.

- The 68000 now fills the DAC ring from 2-byte runs. A 4-byte, one-event-
  per-pass first version fell behind in Mednafen; combat ran at 79%.
- Probe builds showed that the SH-2's DAC cost was the per-sample C call
  chain, not the sound RAM stores. A batch call cut combat step time from
  2,318 to 2,168 ticks, with digests and 100% speed unchanged.
- Moved the bench dump to Low WRAM: Yaul aligns `.bss` to 1 KiB, and the
  bench image sat at the High WRAM limit.

## 2026-11-26 — SESSION-0033

Ran [EXP-0033](research/experiments/EXP-0033/README.md) after Colin chose to
move the Z80 DAC decoding to the sound CPU.

- The bus reports sample requests; the port sends them, with changed sample
  bytes, to a 68000 sample player that reproduces md_dac.
- A C reference matched md_dac's values over 8,036 writes, each within two
  ring samples; the 68000 matched the reference byte for byte.
- Getting the 68000 fast enough took a register-resident, unrolled decode
  loop with a spill area after the ring: 750, then 450, then about 260
  cycles per write.
- Combat step time fell from 2,168 to 1,656 ticks per frame; sound now
  costs the master about 100 ticks there.

## 2026-11-26 — SESSION-0034

Ran [EXP-0034](research/experiments/EXP-0034/README.md), the first console
runs of the port, with Colin on a Satiator.

- The route benchmark ran, but one run's emulation diverged, and the
  playable had no sound and slowed down in busy scenes.
- Diagnostic images showed:
  - the SCSP translation plays when the SH-2 writes registers (EXP-0030);
  - the sound CPU is only 8–18% slower than in Mednafen and keeps true time;
  - its start was not reliable.
- Fixed the sound by starting the sound CPU before the INTBACK handler and
  retrying until it runs. Fixed the divergence by saving MACH/MACL around
  BIOS-dispatched SCU interrupts. Three console runs then matched exactly.
- Next: master SH-2 performance on the console.
- Colin ran `SOR1-PROF` on the console: emulation exact again, and 88% of
  the console's extra time is in the translated code itself. Large,
  once-per-frame code is 1.6–1.7 times slower than in Mednafen, and small
  hot routines 1.2–1.3 times, which supports a code-fetch (cache) cost that
  Mednafen undercounts.

## 2026-11-26 — SESSION-0041

Ran [EXP-0041](research/experiments/EXP-0041/README.md), the chaos build: with the MACH/MACL guard, a 5–60-tick jittered FRT interrupt through the whole route left the emulation exact (three identical runs); with the guard's restore replaced by junk the checks failed from frame 1230; the master stack's deepest use was 1,320–1,404 bytes of 8 KiB.

## 2026-11-26 — SESSION-0040

Read the published Satiator sources for [EXP-0040](research/experiments/EXP-0040/README.md): a disc-booted program can switch the card to its public-domain file API and write a file in 2048-byte pieces (Supported, not run on hardware); a test image is proposed, awaiting approval.

## 2026-11-26 — SESSION-0036

Ran [EXP-0036](research/experiments/EXP-0036/README.md): the function replay harness; translated $85A2 (with its `token` and `backref` kernels) matched the interpreter on all 21 route captures, and a one-byte fault was caught in all 21.

## 2026-11-26 — SESSION-0039

Read Mednafen 1.32.1 and Ymir (Emir 0.4.0) source for SH-2 cache timing
([EXP-0039](research/experiments/EXP-0039/README.md)): Mednafen's default
data-only mode charges no instruction cache misses, `-ss.dbg_cem full`
models them, and Ymir never charges fetch time.

## 2026-11-26 — SESSION-0038

Ran [EXP-0038](research/experiments/EXP-0038/README.md): a 5,680-frame route whose busiest 660 frames (4741–5400, the police special at the L'Devo bar) average 4,069.6 non-idle instructions per frame, 61% above the combat window; plain fighting at the bar (3246–3905) averages 3,169.3, 26% above.

## 2026-11-26 — SESSION-0037

Ran [EXP-0037](research/experiments/EXP-0037/README.md), the music driver census: the driver at `0x072914` runs once per frame from the VBlank handler, takes 4.95% of the 68000's combat-window cycles (peak 28.95%), and shares only the request slots `FFF00A`–`FFF00C`, the status byte `FFF002`, the RAM clears and the Z80 bus with the game.

## 2026-11-26 — SESSION-0042

Added the 5,400-frame heavy benchmark route ([EXP-0035 heavy record](research/experiments/EXP-0035/heavy.md)): in Mednafen's full cache mode the exact image takes 112% of a frame in the fight and 130% in the special, the candidate (transfer timing, slave SH-2 off) 98% and 120%. Ran [EXP-0042](research/experiments/EXP-0042/README.md): the second and third games' USA cartridges boot and play Stage 1 in the host runtime without a Z80; ordinary fights cost 4,600–7,600 non-idle 68000 instructions per frame (first game 2,500–3,200, special 4,070); one stage executes about as much distinct code as the first game (8,632 and 9,308 addresses against 8,362). Hypothesis: with the present cost of 111–134 SH-2 cycles per 68000 instruction the later games run at about half speed, and full speed needs 56 or fewer. Their cartridges (2 and 3 MiB) exceed the Saturn's work RAM.

## 2026-11-26 — SESSION-0043

Direction changed to the [native rewrite](docs/superpowers/specs/2026-11-26-native-rewrite-design.md) after EXP-0042. Ran [EXP-0043](research/experiments/EXP-0043/README.md): the interpreter now calls native C routines installed by 68000 entry address, and five of the second game's hot routines (`$020D0E`, `$020DF4`, `$021DD8`, `$021E98`, `$021F6A`) are native. Each matches the interpreter on about 4,000 captured calls in registers, SR, work RAM and bus writes, and a broken copy is caught. Over the 9,300-frame route all pictures are equal and 15 frames are excused as late in the original. Interpreted non-idle instructions per frame fall from 7,179 to 4,233 in the busy window. Review found and fixed a 32-bit access that would fault on the SH-2, and scratch-register lists that were not safe. SH-2 cost is not measured yet (EXP-0044, in progress).

## 2026-11-26 — SESSION-0044

Ran [EXP-0044](research/experiments/EXP-0044/README.md): a Saturn benchmark image replays one busy frame's 83 calls to the five native routines (3,489 68000 instructions) in Mednafen. Full cache mode, SH-2 cycles per 68000 instruction, cold / warm: translated 71.0 / 55.3, native 18.1 / 9.3, native without condition codes 15.2 / 7.6. Both pass a self-check against the host interpreter; no misaligned access on the Saturn build. Review: the counts are sound; the native figure omits the hook's lookup (estimated 8–12%), and the frame projection depends on an unmeasured rate for the second game's remaining code (with five routines native, 115–145% of a frame on one reading and about 150–190% on the other). Also found: the second game's sound driver is 68000 code at `0x040000` called from VBlank (EXP-0042 corrected). Two more batches of native routines are in progress (EXP-0045, EXP-0046).

## 2026-11-27 — SESSION-0045

Merged two more batches of native routines for the second game: [EXP-0045](research/experiments/EXP-0045/README.md) (a way for native code to run 68000 subroutines on the interpreter, `m68k_call`; the per-frame object pass `$020BDC` and eleven small entries) and [EXP-0046](research/experiments/EXP-0046/README.md) (`$00EDDC`, `$00F234`, `$00F342`, `$00EFA0`, `$007B20`). With all 22 entries the whole-route check passes (19 excused frames, 5 settling frames, no picture differs) and interpreted non-idle instructions per frame are 2,513 / 1,984 / 2,493 in frames 2401–3000 / 6001–6600 / 8401–9000, against 7,179 / 4,605 / 7,131 plain. [EXP-0047](research/experiments/EXP-0047/README.md): the second game runs translated on the host with no translator fixes and translated code calls natives directly; with 22 entries the translated run misses about 7,400 native calls made through a register (behaviour equal, counts differ), a fix is in progress. Batch 2 relaxed the whole-route rule by one settling frame and the replay comparison; both are under review. A Saturn benchmark build of the second game (EXP-0048) is in progress.

## 2026-11-27 — SESSION-0048

[EXP-0048](research/experiments/EXP-0048/README.md): the second game runs in the Saturn port (`GAME=sor2`, cartridge in the 4 MiB RAM cartridge, Mednafen) with all 900 work RAM checks passing. Full cache mode, transfer timing, slave off: frames 2401–3000 cost 234% of a frame plain and 201% with five natives; step time is 1.04–1.09 ticks per non-idle 68000 instruction plain. The five natives cut step time 15% for 33–42% fewer instructions. Video conversion is 500–700 ticks per frame in busy windows and the interpreter's step slot about 840. With all 22 entries the image is slower (273%), because `m68k_call` runs callees on the interpreter instead of translated code; being fixed. A review of EXP-0045/0046 found the replay and whole-route checks loosened too far (dead stack, device reads, settling frames, cycles) and timing defects in `m68k_call`; being fixed.

## 2026-11-27 — SoR2 performance audit

A paired five-native control and two identical full-cache Mednafen runs timed
the Stage 1 update, the six-object group inside it, the sprite pass and the
guest music driver. The busy street costs 3,273 ticks per frame for gameplay
and 1,192 for the music driver. Moving those two phases would leave about
860 master ticks for their replacements at the observed video cost.
The [audit](research/experiments/EXP-0048/phase-audit.md) records the
reproduction, alternative plan and decision criteria. No port code changed.

## 2026-11-27 — SESSION-0049

Merged the review fixes for EXP-0045/0046 (replay compares all of the stack but return-address slots, device accesses as one ordered sequence with varied reads, cycle mismatches fail, settling frames restricted to `$FFFC6C`; `m68k_call` moves time forward, is tested in all timing modes and runs translated code; two stack-frame errors found and fixed in `$00F234`/`$00F342` and `$00EFA0`) and made translated code count a native hand-back as the interpreter does: `NATIVES=1 tools/mdrt/sor2_parity.sh` is PARITY OK in exact, transfer and bulk timing with 22 entries. Re-measured in Mednafen ([EXP-0048](research/experiments/EXP-0048/README.md)): with 22 entries the street costs 5013 + 698 ticks (163% of a frame, 60% speed) against 6408 + 699 for a same-revision five-entry control and 7527 + 697 plain; the quieter fight is 106%. The busy windows still need about 2,000–2,200 ticks less per frame.

## 2026-11-27 — SESSION-0050

Started the native music driver ([EXP-0049](research/experiments/EXP-0049/README.md)). The driver at `$040000`–`$04291A` is self-contained: its two per-frame entries restore every register and share three work RAM bytes with the game, and run about 970 68000 instructions a frame. Stages A–C made the two entries' top level, the PSG channels and the sample channel native (24 entries in all), exact on replay, on the route and on two soaks that request every sound number (63,860 and 215,760 frames); paths that never ran hand over to the 68000 code. The FM channels (552 instructions a frame) are still 68000 code; stage D is in progress. Running that polling code under `m68k_call` exposed a relaxed-timing defect — the interpreter did not settle the refresh delay between instructions of a subroutine called from a native routine — fixed in `93a0db3` with a unit test; `NATIVES=1 tools/mdrt/sor2_parity.sh` is PARITY OK in exact, transfer and bulk timing. Mednafen, full cache mode, 24 entries: step + conversion 4631 + 695 ticks in the street (152% of a frame, 64% speed), 3237 + 136 in the quieter fight (96%, full speed on average), 4581 + 500 in the alley (145%).

## 2026-11-27 — SESSION-0051

Finished the native music driver ([EXP-0049](research/experiments/EXP-0049/README.md), stage D): the FM channel routine `$040E46` is C, so no 68000 code runs inside the two sound entries on the route. One real register dependency was found and kept (a masked instrument request stores the D0 the routine was given), proven on constructed captures. All gates pass on main (`NATIVES=1 tools/mdrt/sor2_parity.sh` in exact, transfer and bulk; replay; route and soaks; pytest 274). Mednafen, full cache mode: step + conversion 4149 + 689 ticks in the street (138% of a frame, 70% speed), 2765 + 131 in the quieter fight (83%, full speed), 4082 + 494 in the alley (130%, 74%). The driver's cost fell from about 1,200 ticks a frame to about 340. The busy windows still need 1,331 and 1,069 ticks less. Not reviewed by a second agent; relies on the soak, replay and parity results.

## 2026-11-27 — SESSION-0052

Gameplay phase of the native rewrite ([EXP-0050](research/experiments/EXP-0050/README.md)). Added per-native-routine timing to the profile build: with the music driver native, the native routines are cheap and the time is in the 68000 code still translated and in VDP port writes. Batches 4 and 5 made 25 more routines native (49 entries): the six-object loop at `$FFF700`, the plane column and row writers, both plane scrolls, grab and touch helpers, object helpers under `$00DD8A`, the life bars, pad and score routines. Translated code now hands a native routine back as a real call, as the interpreter's hook does (`b010f69`, with a harness test that failed before): this removed an exact-timing phase difference and lets routines that drop their return address be native. All gates pass on main in exact, transfer and bulk timing; pytest 277. Mednafen, full cache mode, 49 entries: step + conversion 3396 + 681 ticks in the street (116% of a frame, 83% speed), 2396 + 136 in the quieter fight (72%), 3336 + 478 in the alley (109%, 89%). Non-idle 68000 instructions a frame are down to about 600 / 420 / 540 from 7,179 / 4,605 / 7,131 plain. Open: VDP port writes cost about 745 ticks a frame; the palette upload's DMA costs 132; the player and enemy handlers are the largest 68000 code left.

## 2026-11-27 — SESSION-0053

VDP port writes ([EXP-0050](research/experiments/EXP-0050/README.md)). The profile build now separates data port writes from DMA: in the alley 52 data writes cost 418 ticks a frame (about 1,000 SH-2 cycles each, the exact FIFO slot model) and two DMAs 242. On the project owner's decision, bulk and transfer timing no longer model the FIFO's access slots or the wait of a full FIFO (exact timing unchanged; test `tests/c/test_md_bus.c`); a DMA from work RAM to colour RAM is moved directly (exact, tested against the callback path). All host gates pass for both games; the first game's relaxed-mode check tables are byte-identical, the second game's regenerated. Mednafen, full cache mode, 49 entries: step + conversion 3149 + 657 ticks in the street (109% of a frame, 89% speed), 2344 + 137 in the quieter fight (71%), 3100 + 474 in the alley (102%, 94%).

## 2026-11-27 — SESSION-0054

Batch 6 of the native rewrite ([EXP-0051](research/experiments/EXP-0051/README.md)): the player's main handler `$00B4CC` (prologue, state dispatch, area limits) and stand/walk state `$00BD06`, and the two enemy walk handlers `$013DAA` and `$0165B2`; 53 entries. Unseen states hand back at entry; all gates pass on main in exact, transfer and bulk timing; pytest 278. Mednafen, full cache mode: step + conversion 2804 + 630 ticks in the street (98% of a frame, 95.5% speed), 2150 + 139 in the quieter fight (65%), 2748 + 454 in the alley (91%, full speed). First time the busy windows average under a frame. Open: single frames over budget in the street, the console's extra cost, coverage beyond this route (other characters, enemies, stages), the third game.

## 2026-11-27 — SESSION-0055

System-wide pre-console optimizations ([EXP-0052](research/experiments/EXP-0052/README.md)): audited EXP-0051 bottlenecks and landed four verified commits ahead of a physical Saturn console test. (1) Video fast paths (`7d511a9`): column-strip VDP1 packing, window scan bounds, hscroll uniform/cell caches, and big-endian `sv_u16_alias_t` cut Street `Conv/F` from 630 to 296 and Alley from 454 to 196. (2) Native-aware AOT profile (`aa2ebb0`, `sor2_aot_profile_natives.txt`): stripped 2,503 native-covered blocks so all translatable live blocks fit in 6,000 insns, cutting Alley `MAX` from 6,343 to 4,927. (3) Bus reciprocals, aligned VDP copies, `vdp_u16_alias_t` word writes, and `nat_w16`/`nat_w32` `quick_write16` (`345a123`, plus `test_md_vdp.c`/`test_md_bus.c`): Street `Step/F` 2800 -> 2753, Alley 2735 -> 2678, profiler `VDPW` 481 -> 309 and `VDPD` 169 -> 30. (4) Direct `fast_md` YM2612/Z80/PSG helpers in `sor2_snd*.[ch]` (`e1c3b8d`, with `fast_md = NULL` in `run_mdrt.c` `--bus-log`/`acc`): Street `Step/F` 2753 -> 2610, Alley 2678 -> 2528 (`MAX` 3,958), `$040000` ticks 378 -> 224. All host gates pass (`pytest` 278, `replay.sh 40000`, `sor2_parity.sh` exact/transfer/bulk, byte-identical `3CE1334A` check table); Mednafen runs hit 100% V-Blank pacing (`600/3000/600/1800/600`) across all gameplay windows in both default and full cache modes. Ready for physical Saturn console verification.

## 2026-11-27 — SESSION-0056

First physical Saturn console test of SoR2 ([EXP-0053](research/experiments/EXP-0053/README.md), images from `2c7ad78` with Satiator + 4 MiB extended RAM cartridge). `SOR2-BENCH` passed `CHECKS 900 ALL OK` (`WRAM 3CE1334A`, `VDP2 MAPS 9C7EB20B`, `TILES BAD 0`, `SOUND 5351 TRIES 2`); console `STEP/F` matched Mednafen full-cache within `1.5%–2.1%` (`2,662` vs `2,610` in Street, `2,580` vs `2,528` in Alley), while `CONV/F` was `1.39×–1.49×` higher (`415` vs `298` in Street, `603` VBs). `SOR2-PROF` (`+287` profiler ticks/f in Street) dropped frames to `623` VBs. Free play on `SOR2-PLAY` through Stage 1's Jack fight slowed down severely and lacked Axel/enemy voices and drums: code inspection confirmed (1) off-route actions/enemies fall outside `sor2_aot_profile_natives.txt` and decline from `$00B4CC`/`$00BD06` to the raw interpreter, and (2) `src/mdrt/md_dac.c` hardcodes SoR1's `0x019B` Z80 table while SoR2's Z80 driver uses `0x01BF` plus `$6000`-banked 68000 ROM PCM samples (`len = 0` on every request `$81+`), alongside missing YM2612 LFO in `ym_scsp.c`.

## 2026-11-27 — SESSION-0057

Second-game DAC audio ([EXP-0054](research/experiments/EXP-0054/README.md)). Three causes, confirmed on the host: the model read the first game's table (`$019B`) where the second game's driver uses `$01BF` plus 32 KiB ROM banks stepped by per-bank counts (`$8A`+ from ROM `$060000`); the second game's 68000 never turns the DAC on (its Z80 writes `$2B = $80` per request); pan registers reset to 0 instead of `$C0`. Fixed in `md_dac` (layout found in the driver's code), `ym_scsp` (banked sample cache in sound RAM, per-play base in the sound CPU player, the Z80's YM writes, DAC panning, DSP program cleared) and the Saturn glue. Host: first game's DAC log byte-identical; second game 0 → 1,119,111 writes; the real request stream matches through the Saturn path and the 68000 player. Mednafen: emulation digests unchanged, about 10 ticks a frame more; a control from the console image shows drums, voices and cries now sound; `$8B`/`$8C` unconfirmed. Added YM2612 LFO on the SCSP slot LFO (rates and depths from MAME's tables; pitch only on this route); Mednafen digests unchanged, street 14 ticks a frame more. Colin's "horn" in the street clips was zeroed cache data: a report check found slot 0 overwritten. Causes: the sound CPU's ring wrap copied 65,536 bytes on a zero spill count (since EXP-0033; found by running the program over the real request stream on the host) and the BIOS DSP program writing from about `0x30000`. Both fixed; `CACHE BAD 0`, and the horn's place now matches Genesis Plus GX within about 5% pitch.

## 2026-11-27 — SESSION-0058

Slave SH-2 cost before a video offload ([EXP-0055](research/experiments/EXP-0055/README.md)). In Mednafen full cache mode, any running slave costs the master 11% in every window (street 2,914 against 2,624 step ticks), whether Yaul's idle loop runs with the slave's cache off or on, or the slave sleeps (`SLEEP`, confirmed to run on the slave). So the offload cannot be judged in Mednafen; it needs the console A/B of the stopped and sleeping slave.

## 2026-11-27 — SESSION-0059

Started SoR2 off-route speed work ([EXP-0056](research/experiments/EXP-0056/README.md)).
Added a reproducible pad-1 replay extending the 9,000-frame benchmark through
600 frames of varied alley combat. At the same 6,000-instruction budget, the
expanded AOT profile reduced the added window's interpreter work and cut
Mednafen full-cache step time from 2,753 to 2,587 ticks/frame (maximum
5,125 → 4,643). Both completed that window in 600 VBlanks, passed 960 WRAM
checks and matched the host's full WRAM trace. Promoted the widened profile
to the SoR2 native build. Jack and physical Saturn timing remain open.

## 2026-11-27 — SESSION-0060

Reached Jack ([EXP-0057](research/experiments/EXP-0057/README.md)). Found his
spawn record from the ROM name table (Stage 1 records at `$1F0DB4`, Jack's
`$1F0F34`, type `$0C`) and the work RAM state for a search (`$FFFCD2` spawn
record, player `+$80` life and `+$82` lives). A beam search over 60-frame
chunks, replaying from boot in the host runner (new `--wram-final` and
`--ppm-every` options), produced a 14,160-frame route; Jack is on screen from
frame 13,556. Mednafen full cache with EXP-0056's profile: walk to Jack 6,327
step ticks/frame (7,725 refreshes for 3,960 frames), Jack 5,258 (980 for
600); with the route's profile 3,212 and 3,380 (4,181 and 656). All 1,416
checks pass; parity gates pass; the route's profile is the new default.
Profiling Jack's window: translated code outside natives about 1,150 ticks,
twice the alley's; the object pass `$020BDC` declines on `$01101A`'s
linked-object path and `$003162` on section handlers it lacks.

## 2026-11-27 — SESSION-0061

Made those paths native ([EXP-0058](research/experiments/EXP-0058/README.md)):
`$01101A` (place a linked object from per-animation frame records; entry 54)
called as C from `$020BDC`, and `$003162`'s handlers `$00322C` (sections 4/6)
and `$00323A` (8/10). Replay harness exact on every capture, poked branches
included; native parity on the route to Jack and SoR2 parity in all timings
pass; pytest 278. Hand-backs on the route 11,413 → 5,182. Mednafen full
cache: walk to Jack 2,837 step ticks/frame at full speed, Jack 3,113 (618
refreshes for 600 frames). EXP-0056's profile beats EXP-0057's with the new
natives, so it is the default again (image reproduced byte for byte).
Console (Colin): `SOR2-JACK` `CHECKS 1416 ALL OK`, walk to Jack 98.9% speed,
Jack 93.2%; `SOR2-PLAY` cut-short voices, wrong walking tiles, and in the
lounge slowdown, torn audio and a hang after about a minute.

## 2026-11-27 — SESSION-0062

Lounge hang ([EXP-0059](research/experiments/EXP-0059/README.md)). Extended
the route search (`--goal lounge`: Jack's second bar in `+$82`, a walk-left
chunk) to 22,320 frames; a special pressed at the change to section 10
stopped the host CPU at the frame wait. Cause: `$00DE6A` handed back inside
`$00DD8A`'s native call on a section change whose script waits for a frame.
Fix: `$00DD8A` hands back at entry in that case. Replays exact; SoR2 parity
in all timings; Mednafen before/after: `FAULT` at frame 22,272 / `CHECKS
2232 ALL OK`. Free play now prints guest CPU faults. Lounge native parity
shows two late frames where the atomic object pass changes one frame's
sprite buffer (pre-existing). Console (Colin): `SOR2-LOUNGE` `CHECKS 2232 ALL
OK` past the old stop; lounge 99.0% speed; one boot first stopped on the
magenta checksum screen until the RAM cartridge was reseated.

## 2026-11-27 — SESSION-0063

Boss-fight hang ([EXP-0060](research/experiments/EXP-0060/README.md)). The
console fault screen showed PC `$001A70` (the second frame wait, `$001A5E`)
and A7 `$FFFFFFEE`; a route search into the Barbon fight with an
instrumented core reproduced both: the hit-stop at `$00E816` in an enemy
handler run inside `$00DD8A`'s native call. Added a part-way hand-off
(`native_handoff_pc`, `nat_top_level`, `nat_rest`; hook, translated code and
replay harness) and used it at the non-native handler JSRs of `$00DD8A`,
`$010AF0` and `$00B4CC`. Replays exact with about 3,200 hand-offs; parity in
all timings; pytest 278. Mednafen: the route runs to the end with all checks;
the old profile costs up to 1,700 ticks a frame after the hand-off, a profile
widened over the route recovers it (walk to Jack 2,796, Jack 2,920, boss
3,131). Default check table rewritten (one return address slot).

## 2026-11-28 — SESSION-0064

Cut voices ([EXP-0061](research/experiments/EXP-0061/README.md)). An
instrumented Genesis Plus GX on EXP-0057's route showed the Z80 driver
writing the voice's index to `$1FF6` for the voice's length and no drum
requested meanwhile; mdrt cleared `$FFA52D` at the next VBlank and made 30
extra drum requests before frame 5,238. The DAC model now answers `$1FF6`
(set at pick-up for index 5+, cleared after the sample's last write), on a
timeline that counts the ROM window's waits (+6/+3 T-states, measured) and
stops during the 68000's bus holds (native driver and the first game's YM
kernel pass their holds through). Requests and `$FFA52D` now match the
reference on every frame before 5,238 (where the game diverges anyway,
before and after); 45 voice spans within 0.15 frame. `md_dac_run` and the
Saturn player keep a cut sample's tail. pytest 278; SoR2 parity exact
(native parity, same excused frames), transfer, bulk; SoR1 route parity
combat/heavy in all its timings. Plain totals and the seven check tables
updated. The audio timeline still runs at the nominal rate (3–9% short).

Wrote the speed and quality plan and started Part A
([EXP-0062](research/experiments/EXP-0062/README.md)): `bot_server.c` (fork per
try, `--hold-life`), `sor2_bot.py` (three play styles), `sor2_route_prep.py`
(bot routes as Saturn benchmarks with `BENCH_HOLD_LIFE`), `fault_native` in
fault reports, `REPLAY_FIRST_FRAME`. Stage 1 cleared three ways without a
fault; native parity diverges in two styles after a special (lead: a
time-dependent read); Mednafen 93–100% speed under bot play.

Native/plain divergence on the bot routes
([EXP-0063](research/experiments/EXP-0063/README.md)). Bus logs and
instruction traces of frame 4,118 of `air`: the native run's object pass
returned after the vertical interrupt, the plain run's before, so only the
plain run did the frame's VBlank DMA; the native run was 291 cycles late,
226 of them in the sound driver, whose refreshes were charged after it
returned (its YM polls spun more). `NO_REFRESH=1`: `brawl` exact, `air`
exact apart from the interrupt-inside-the-object-pass case at 7,029.
`nat_spend` now charges the refreshes due (`m68k_native_refresh`; a halt
folds its deadlines into one; 68000 code run by natives has the refresh on);
`air` now first differs at 20,596 and ends with the plain run's picture,
`brawl` still at 5,967 (deadline against instruction-start refresh; mean
lateness 5.0 cycles). pytest 278; SoR2 parity exact (36 excused), transfer,
bulk; check table unchanged; replays of all 54 natives on both routes.

Picture faults ([EXP-0064](research/experiments/EXP-0064/README.md)).
Disassembly of Yaul's `vdp_sync.o`: interval 0 is the VDP1's automatic
mode (the whole table redrawn every field), the table's DMA starts at
`vdp1_sync_cmdt_put`, and only the VDP2 register buffer waits for the
VBlank. Two VDP1 tile stores (store guard on CEF or a VBlank since the
hand-over), VBlank queues for map entries, VDP2 tiles, colors and the
backdrop (written by `saturn_video_vblank_in` before the register commit),
a Low WRAM mirror of the map ranges (column writes convert 32 entries, not
512), uniform scroll in the scroll registers, second map and line scroll
copies for full rewrites. Tried first: both map copies kept current (86
ticks a present for planes against 47); queues in Low WRAM (+5–17).
Report: video counts and VFIN (last frame's digest; equals the parent
code's). Mednafen, three bot routes and the default route: all checks,
`TILES BAD 0`, `CACHE BAD 0`, maps unchanged, 0.4–1.4% slower on the bot
routes, none on the default route. The parent's `air` boss windows were a
sound queue stall, not game cost. SoR1's exact-timing budget 5,850 to fit.
pytest 278. Console image `SOR2-S1-BRAWL` built for milestone 1.


## 2026-11-28 — SESSION-0065

Sound queue stall ([EXP-0065](research/experiments/EXP-0065/README.md)). The
sequencer's due test was `sub.l d5,d3; bgt.s`: a signed comparison, wrong only
where the wave-sample clock passes 2^31 (380.4 s), where an entry queued in the
last 32-sample step never comes due. Host test (real 68000 program, clock and
timeline moved on by 255 x 65,536 samples): old program stalls at `178/200`,
control (entry after the crossing) drains, fixed program drains. Mednafen:
`bc4771a`'s `air` image rebuilt reproduces `RQ 0E5/0E4`, 24,926 and 32,004
ticks exactly; with only the sequencer changed it ends `RQ 156/156`, window 7
at 3,327, earlier windows identical; the crossing falls about 845 frames into
window 7, and the rest of the window's mean gives 31,850 ticks a stalled frame
(window 8: 32,004). Fix: `neg.l d3; bmi.s`. SH-2: at most 64 samples' wait a
frame, drops counted, `seq_resend` after a drop. A first version restored slot
copies on a drop through the write path and cost 4–23 ticks a frame; the
sequencer change alone costs nothing (`brawl` identical to `8091193`). Report:
`CLK`, `QUEUE WAIT/DROP`, `DAC JUMP +/- UNDER`, REGION/CHECKS/ALL OK on one row.
Four images: all checks, maps, no waits or drops; `air` crossed 2^31 cleanly.
DAC forward jumps about one in ten frames on the bot routes, 159 underruns even
on the default route: tearing is the lead steering, left for D3. pytest 278.
Console image `build/hardware-sor2-5018b9b/SOR2-S1-BRAWL`.
Room in High WRAM ([EXP-0066](research/experiments/EXP-0066/README.md)).
Layout read from the build, `aot_gen.c` and `nm`: translated regions were
52% of the `brawl` image's High WRAM (501 KiB for 6,000 instructions, about
84 bytes each), all in one unit, dispatched through one table. Added
`aot_recomp --hot-insns` (regions wholly hot or cold, cold ones in section
`.aot_cold`), a second `SECTIONS` script after Yaul's (`INSERT AFTER` is
refused there), `COLD.BIN` on the disc and its loader with tag checks.
Mednafen, `brawl`: split alone at 6,000 faster by 5–57 ticks; budgets 9,000
and 10,000 faster by 39–205 more; 3,000 hot better than 4,000 by 9–29,
2,600 no better. Kept 9,000 / 3,000: High WRAM end `0x060F6A70` →
`0x060BC440`; all four routes pass with EXP-0064's final work RAM and
maps; bot windows now 90.5–99.1% speed. Free play boots; the first game's
three timings pass at 6,000 (5,500 hot). Parity at 9,000: transfer, bulk,
exact and native. pytest 283. Console image `SOR2-S1-BRAWL-B1` built; the
`HW-COST` image has never run on the console.
Console batch, 2026-11-28 ([EXP-0066](research/experiments/EXP-0066/README.md),
[EXP-0065](research/experiments/EXP-0065/README.md),
[EXP-0035 hwcost](research/experiments/EXP-0035/hwcost.md)). `SOR2-S1-BRAWL2`
(merged `1640842`, BIN `48b6a99d…`): every check and digest as expected,
`QUEUE WAIT 0 DROP 0`, `RQ 321/321`; step + conversion 3,236/3,511/3,440/
3,259/3,449/3,257/3,389 after boot, 1.017–1.021 times Mednafen's on the same
BIN (milestone 1: 1.017–1.020), so no Low WRAM cost; the boss window 5,568 →
3,389. `CLK 00FC32A0`: 5.7 s short of the 2^31 crossing, so the sound fix is
not yet tested on the console; `air` crosses it (image built). `HW-COST`:
all 24 rows within 0–10% of Mednafen full (`CAL LOOP` 4.00, `CODE LO` 8.01,
`CODE HI` 1.93, `RD HI HOT` 1.50, `WR VDP2` 5.15); screen 1 recomputed from
screen 2's ticks.

Whole-game coverage ([EXP-0067](research/experiments/EXP-0067/README.md)).
Colin: no hardware until full speed; plan gate moved to Mednafen full cache.
Tools: `BENCH_FRAMES=1` per-frame records in the RAM cart's top 2 MiB read
from Mednafen's save state (`-autosave 1`, which holds both work RAMs and the
cart); `BENCH_SAMPLE_FROM/TO` and `sample_profile.py`; route prep streams the
trace, 32-bit windows, `--every`, `host.digest`; `run_bench.sh NO_CAPTURE=1`
after three 13 GB captures filled the disk (deleted). Bot, life held: all
three styles reach the ending (165,960 / 174,180 / 171,180 frames), no
faults. Stage 1 `brawl`: 103 episodes, 2,403 refreshes lost (268 at boot);
boss stretch sampled: glue 20%, translated 18%, natives 14%, bus/VDP 11%,
interpreter 8%, conversion 8%, `flag_sync` 4.4%. Whole game in Mednafen:
final work RAM equals the host's in all three; Stages 2–8 at 17.5–87% speed,
slow stretches running 900–2,000 interpreted instructions a frame at about
2,000 cycles each (Stage 1: 20–40). Next: whole-game profile (EXP-0068).

Whole-game profile ([EXP-0068](research/experiments/EXP-0068/README.md)).
Traced the three whole-game routes (4 min 18 s): 6,940 entries, 4,425 new.
Coverage of executed instructions at 9,000: 66.2% (old) → 98.6%; full
coverage needs 25,638 instructions for 98.76%. Cold 6,000 overflowed the
512 KiB, so 4,000 hot (3,000 before). Parity OK exact/bulk/transfer on
EXP-0042's route (17 excused frames in native parity, was 36) and transfer
on all three whole-game routes (`sor2_parity.sh` ROUTE_FILE, HOLD_LIFE,
AOT_PROFILE, PPM_EVERY). Mednafen: every stage 82.1–99.7% (was 17.5–87%),
refreshes `brawl` 351,591 → 180,368, final work RAM equal to the host's.
Cost model over about 55,000 frames a route: translated 17–21 cycles,
interpreted 2,062–2,345, native call 380, VDP data write 380. Next: B5.

## 2026-11-28 — Third-game intensity (EXP-0070)

[EXP-0070](research/experiments/EXP-0070/README.md), host only. The third game
boots and plays title, attract and Stage 1 in `run_mdrt` with no fault. Frame
wait `$0011B8` (`TST.B $FFF501.w; BNE.S`), already fast-forwarded. Life at
`$FFDF6C` (max `$FFDF6D`). New flag-gated `run_mdrt` options `--hold-byte` and
`--frame-extra`. Steady demo play (six stages): 6,851 busy instructions and
84,807 busy cycles a frame against the second game's 5,928 / 72,653 (Stage 1
demo) and 76,911 cycles over its whole game (natives): +10–17%. VDP data
writes 69 against 27–40, DMA 2,099 against 986–1,398 bytes. Scripted Stage 1
fights: 16–21% lighter. Stage starts saturate the 68000 for about 70 frames in
a decompressor (`$00149E`). Hot code (demo 1): `$001A00–$001CFF` 33%,
decompressor 9%, depth sort 8%. Coverage per instruction: 3,676 for 98.6%
(second game's Stage 1 demo 2,454). Music runs on the Z80 (68000 YM writes:
4 in 60,000 frames). Line/cell scroll (register 11 `$02`/`$03`), no window
plane, 3 MiB, no SRAM. Model: about 64% speed at the second game's coverage
without natives, 84–87% fully translated; full speed needs natives taking
about 60% of its instructions.
Four cuts ([EXP-0069](research/experiments/EXP-0069/README.md)). Translator:
CCR immediates, ABCD/SBCD with correct flag liveness, blocks at native entries
(untranslated 23 → 8.8 a frame in a Stage 2 stretch); parity in all timings and
whole-game routes. Layout: guest VRAM in High WRAM (VRAM_HIGH default for the
second game), mirror at 0x00200000, cold 0x00229000-0x00300000, 3,000 hot.
`$1FF6` voice cache from a worktree agent (ab2dfdb; decode steps 65.6 → 1.9 a
frame, randomized comparison test). Faithful host traces need the test point
table; profile.sh fixed. Worst window (`air` 140,000-146,000): `$003162`'s
handler `$003448` (144 wave line pairs + 14 x 8 constant pairs), about 10% of
the frame; now native, 768 forced replay captures exact (a first version wrote
7 pairs a group and the replay caught it). Mednafen: whole-game windows
280-720 ticks lower than EXP-0068; 22 of 24 at or under 3,400 (`air` S7 3,512,
S3 3,424); speed 94.7-100%. pytest 296.
Slow frames and SR writes ([EXP-0071](research/experiments/EXP-0071/README.md)).
Frame records: the game runs up to a frame ahead, so a refresh is lost only
when slow frames bunch up; spikes are irregular. New spike sampler
(BENCH_SAMPLE_SPIKE) shows slow frames have the average frame's profile.
New host PC count of interpreted steps (MDRT_STEP_HIST): air S7-8 26.6 a
frame, nearly all in the interrupt code's DMA uploads (SR writes, RTE,
budget stops at static test points with no block entry, held steps after
the DMA start). Transfer-only translation of SR writes/RTE plus block splits
at static test points: 26.6 → 7.3 a frame; exact/bulk code and test points
byte-identical; parity on all routes. Mednafen: every window 170-320 ticks
lower; all 24 whole-game windows at or under 3,400 (worst air S7 3,241);
refreshes lost 0.9-1.8%.

Dispatch cost and region merging ([EXP-0072](research/experiments/EXP-0072/README.md)).
Stage 7 sample: dispatch functions about 14% (m68k_aot_run 3.5%, md_run_to
3.4%, aot_native_call 2.3%, aot_finish 1.2%, m68k_bulk_budget 0.8%,
exec_one 0.9%). Host counts: 6.2 slices, 22.8 runs, 54.6 region entries,
41.9 native calls a frame; 37 entries come from dynamic exits into another
region (MAX_REGION_INSNS never binds). Joined regions along an edge profile
of those exits (merge_regions, --edges, sor2_edge_profile.sh): entries
58 → 27, parity on all routes, but Mednafen 6-50 ticks slower at 1,600
instructions and even at 400-600 (Stage 1 sweep). Reverted (4527a12).
Region entries are cheap; bigger functions cost far jumps and code size.
Slave SH-2 note: Mednafen's source (libretro mirror) shows the slave stepped
in lockstep after every master instruction in full cache mode, but no path
that charges the master emulated time for a sleeping slave; EXP-0055's 11%
stays unexplained.

Sound driver path ([EXP-0073](research/experiments/EXP-0073/README.md)).
Stage 7 sample: sound functions about 12% (md_system_set_busreq 1.86%,
snd_ym_w8 1.51%, snd_ym_wait 1.46%, sound_write 1.24%, flag_sync 1.05%,
__udivdi3 0.48% from update_psg's ratio_pitch). Host: 30.7 YM bytes and
5.0 PSG writes a frame. Each register write was six calls of about 200
cycles. Changes: snd_ym_pair (one call per register write, same accesses
and times), bus request through bus.write16 (md_system_set_busreq direct
breaks the replay/natbench links), PSG pitch cache in ym_scsp, only the
frame's first sound write computes its time. Parity digests identical to
EXP-0072's on all four routes; whole-game windows 60-87 ticks faster, lost
refreshes 12,065/12,325/10,845 -> 10,939/11,274/9,911. Mistake: edited
sor2_snd.h while the image chain was queued; stopped it and rebuilt.

Slave SH-2 in Mednafen ([EXP-0074](research/experiments/EXP-0074/README.md)).
HW-COST with HWCOST_SLAVE_MODES=1 (idle loop, SLEEP with cache on, SSHOFF in
one BIN; the default BIN keeps EXP-0035's hash). With the slave present every
master external access costs more (RD HI CT 8.00 -> 8.85, WR32 HI 3.75 ->
4.24-4.89, WR32 LO 13.69 -> 15.22, CODE HI 1.88 -> 2.02); hits do not
(CAL LOOP, HOT rows), nor do sound RAM stores. Idle loop = SLEEP. Mednafen
1.32.1 source (sibling vendored copy): SlavePenalty applies only to the
slave's accesses; the master-side mechanism is not found.

DAC model bus hook ([EXP-0075](research/experiments/EXP-0075/README.md)).
Host counters over the air route: 20.2 bus requests a frame, 98.7% with
nothing due on the $1FF6 timeline; walking 2.1 writes a frame; no Z80 RAM
plays. md_dac_bus_quick / md_system_set_busreq_quick (inline) do the idle
take and every release in place; the sound native calls them directly.
Parity digests identical; windows 62-87 ticks faster; lost refreshes
9,808 / 9,935 / 8,676. Native exact parity excuses 36 frames on the
committed code and after the change alike (EXP-0069 recorded 17).

Run loop trips ([EXP-0076](research/experiments/EXP-0076/README.md)). Host
counters (m68k.c copy, parity-identical summary): 16.9 translated calls a
frame, 6.2 ended by SR-write interrupt checks (58 of 1,073,971 took one),
5.9 ran nothing (692k at the frame-wait poll $001A4E/$001A52). SR writes now
check readiness first; m68k_aot_run reports a lookup miss and the run loop
keeps two miss PCs. Calls 16.9 -> 9.2 a frame. Parity identical in transfer
(reference digests) and exact; golden file updated for the one line.
Windows 36-70 ticks faster; lost refreshes 9,117 / 9,149 / 7,696.

VDP control writes ([EXP-0077](research/experiments/EXP-0077/README.md)).
Sample of EXP-0076: md_vdp_ctrl_write16 5.3% (copy loop 2.3%, entry 0.7%),
vdp_sync_sat_range 2.9% (19 insns/word: aliasing). Host: 293 DMA longs a
frame, 69% unchanged; 316 SAT words compared, 12% changed. vdp_start_dma out
of line, pointer SAT loop, compare-then-store copy. Parity identical; windows
34-41 ticks faster; lost 8,702 / 8,669 / 7,231.

Line scroll shadow ([EXP-0078](research/experiments/EXP-0078/README.md)).
Conversion hot buckets: line scroll loop 1.9%, tile staging 0.7%, sprite
command build 1.6%. Writing only changed lines: no gain, line-scrolled
windows up to 14 ticks slower; reverted (diff in local/mdrt/exp78). VSEQ is
timing-dependent: 39A8CB84 twice for the same image, 272D43E6 and 5207C16F
with time-only changes; map writes commit at the next VBlank-in. Stage 1
uses no per-line scroll.

Picture check for conversion ([EXP-0079](research/experiments/EXP-0079/README.md)).
EXP-0078's VSEQ changes came from BENCH_PACED (pace_present hands late frames
over without saturn_video_wait, or drops them). Unpaced Stage 1 BENCH_VERIFY
images: committed code D3B6AC3D with and without a 300-tick delay per
conversion; a commit-first digest gave the same and was not kept. Unpaced
captures (~19 GB each) filled the disk; tools/saturn/bench_vseq.py reads VSEQ
from the state's High WRAM (16-bit words little-endian).

Sprite command build ([EXP-0080](research/experiments/EXP-0080/README.md)).
Column loop ~1.5% of Stage 7: local cmd on the stack, field stores, 8-long
copy. Variant 1 (compare-then-store into s_cmdts): VSEQ D3B6AC3D but 30-41
ticks slower (read misses). Variant 2 (8 words from registers): VSEQ
D3B6AC3D, 1-4 ticks faster everywhere, lost 8,630 / 8,557 / 7,171; kept.

## 2026-11-29 Slave SH-2 investigation brief

[Prepared a controlled SoR2 workload test](research/slave-sh2-investigation.md) against the EXP-0080 baseline. The earlier trials measured the master with the slave stopped or idle. The new question is whether useful parallel work improves pacing against the stopped control. The brief documents the sprite-list split, conditional follow-ups and the pinned Emir cross-check. The net gameplay benefit remains **Unknown**.

## 2026-11-29 Slave SH-2 sprite-list split (EXP-0081)

Worktree `local/worktrees/slave-sh2` from `a4e070c`. Control reproduced
EXP-0080 to the tick (air 174,180 frames, `A26E02BF`, 8,557 lost, both cold
boots identical; Stage 1 verify `D3B6AC3D`). `SLAVE_SPRITES=1` image with
modes A/B/C (and E, an empty-job diagnostic) chosen from `MODE.BIN`;
`tools/saturn/slave_mode.py` patches the byte. Slave idles in Yaul's polling
loop (not SLEEP: no interrupt vector needed; EXP-0055 measured both the
same). Verify: VSEQ and VDP1 read-back identical in all modes, 15,861/15,861
jobs, 4,000-tick delayed jobs waited for. Mednafen: B − A +11.7% step;
slave build 1.83× slower, round trip 32.9 ticks, overlap ceiling 42.7 ticks
a frame; C − A +1.45% refreshes on `air`. Emir: no slave cost, C saves 2
refreshes. Emir HW-COST: all three slave states give identical cycle counts.
First B/C air runs ran out of wall time at ~169k frames (slave slows
Mednafen); reran with 5,400. Default builds checked byte-identical
(`2c4b6b5a…`) after putting the one default-path edit behind the flag. The
Emir capture sweep (user report of a black background) found Stage 8's floor
missing; recorded as an open question.

## 2026-11-29 Console images for the slave SH-2 (EXP-0082)

The user offered hardware time. [EXP-0082](research/experiments/EXP-0082/README.md)
adds `HW-DUAL` (`saturn/hwcost/dual.c`, `HWCOST_SLAVE_MODES=2`): the 24
HW-COST rows on the master in seven slave states (Yaul idle, polling with
cache, adding in cache, CT reads flat out, stores flat out, SLEEP, off), the
rows timed by the slave, and 1,024 handoffs. EXP-0074's image rebuilds
unchanged. Mednafen: idle states all cost the same penalty, bus-heavy slave
1–6 cycles more an access, handoff 285 cycles; Emir: no contention at all,
handoff 155. The Stage 1 A/B/C/E discs now report the slave on one row
(`SLV`), so `CHECKS` stays on screen; all four pass in Mednafen.

## 2026-11-29 Stage 8 floor (EXP-0083)

Worktree `gifted-cartwright-595f4d` from `8c8ea70`, local inputs copied in.
Host `run_mdrt` (scratch copy dumping registers and VRAM every 600 frames)
drew Stage 8 fully; registers matched Stages 1–7 (64×32, no window), but
Stage 8's plane B is all high-priority and plane A all low. Cause: plane B
always went to NBG1 below plane A. Fix: plane B's priority bit as NBG1's
per-character special priority; NBG1 2/3, sprites low 3 → 2 (tie order
checked in Mednafen's `vdp2_render.cpp`). Verify with the bit masked gave
`main`'s `D3B6AC3D`; with it `13B6AC3D`. Emir: Stage 8 no longer dark;
451 of 604 air captures changed (Stage 2 on), five matched against host
frames, each closer to or as close as before. Air and Stage 1 timing
unchanged. A first attempt to capture Mednafen video to Stage 8 (two
whole-route `-qtrecord` runs) filled the disk at about 42 GB each and was
deleted; the Mednafen pictures were taken instead by resuming from
`-autosave` states with short captures.

## 2026-11-30 HW-DUAL on the console (EXP-0082)

The user ran `HW-DUAL` and sent nine photographs (kept untracked in
`build/hardware-sor2-f2d3ec0/photos/`). The slave-off screen matches
EXP-0035's console column to ±0.01. An idle, working-in-cache or sleeping
slave slows the master's external accesses as much as Mednafen says or
more; the slave's own accesses are slower than Mednafen's model; handoff 326
cycles (Mednafen 285, Emir 155). Mednafen's penalty is real, so EXP-0081's
conclusion holds on hardware: nothing in the port can repay enabling the
slave. Stage 1 A/B/C/E discs still to run; console details not yet recorded.
Before this, the SD card's 25 old SoR port folders were removed and the
EXP-0082 images copied (hashes checked).

`SOR2-S1-A` on the console (slave stopped): same instructions, work RAM,
maps, `VFIN` and 2,118 checks as Mednafen; step 2,411.7 ticks a frame
against 2,361.5 (+2.1%, every window +1.7–2.3%), 21,460 VBlanks against
21,444. Mednafen full cache predicts the console to 2% on the game.

`SOR2-S1-B` on the console (slave idle): same guest run and checks; step
2,729.0 ticks a frame (Mednafen 2,634.2, +3.6%). Console B − A +317.4 step
ticks a frame (+13.2%), 211 more refreshes lost; Mednafen +272.7 (+11.5%),
114. Audio tearing (known, EXP-0065) and some stutter heard. C and E not
run; EXP-0082 closed.

## 2026-11-30 Yaul's share and HW-BSC (EXP-0084)

Yaul's slave start (disassembled from `libyaul.a`) never writes the
slave's bus state controller. `BENCH_IRQ_TIME=1` on the Stage 1 route
(Mednafen full cache): Yaul's interrupt handlers 30.7 ticks a frame
(VBlank-in 8.6, VBlank-out 14.2, SMPC 5.5, others 2.4), the port's own
VBlank-in work 15.3; step 2,372.2, conversion 187.2. `HW-BSC` built and run
in Mednafen: slave `MCR 0070`, `RTCSR 0000` (refresh already off, as the
BIOS leaves it), refresh off changes nothing, standby equals `SSHOFF`. Disc
staged in `build/hardware-exp84/HW-BSC` for the console.

## 2026-11-30 CPU state in on-chip RAM (EXP-0085)

`CPU_ONCHIP=1`: two-way cache, `m68k_t` at `0xC0000000`. Stage 1 route,
Mednafen full cache, step a frame: control 2,369.1, two-way alone 2,767.9
(+398.8), two-way with the state in on-chip RAM 2,600.4 (+231.3, +9.8%).
Same guest state in all three. Closed; `MD_CPU` kept (no change by
default, BIN identical).

## 2026-11-30 restrict probe (EXP-0086)

`AOT_RESTRICT=1` (regions' `m68k_t *restrict cpu`): Stage 1 step 2,377.0
against 2,369.1, same guest state, region code +3.1%. Ceiling for removing
all CPU-state stores, from EXP-0085: about 230 ticks a frame.

## 2026-11-30 Step-ahead pacing (EXP-0087)

Replay of recorded frames: step-ahead equals a two-frame queue. `PACING=2`
measured: Stage 1 repeated refreshes 1,979 → 404, skipped 1,712 → 0, lost
267 → 404; `air` repeated 11,275 → 1,886, skipped 10,256 → 0, lost 1,019 →
1,886, slowdown episodes 1,367 → 239. Work RAM digests equal; Stage 1
checks pass; screenshots match the control.
Step-ahead made the default (`PORT_PACING=2`); default Stage 1 bench BIN
equals the measured `37bb6cac…`; playable build compiles.

## 2026-12-01 Natives for the slowest stretches (EXP-0088)

Lost refreshes after EXP-0087 bucketed: five 2,000-frame stretches hold 54%.
Sampled images per stretch: handlers `$003354` (`rgn_10` 5.6%) and
`$0032D6` (`rgn_9` 5.1%), the object pass run translated in the 132k
stretch (its entry decline on positive `+$1F`). Interpreter-only host trace
diverges from the route (discarded); step histogram: ~2.5 interpreted
instructions a frame. Natives written; 15 forced replays of `$003162`, four
of `$020BDC` (native and forced), break test caught; parity exact (36
excused, as EXP-0076), bulk, transfer, three whole-game routes; pytest 316.
Mednafen `air`: handlers alone 1,892 → 1,417 lost, work RAM `A26E02BF`
unchanged; with the pass 1,437 lost, new path `96DE5DCE` (host agrees),
diverging at frame 20,760; per-area rates: sway area 103.9 → 52.0 per
1,000 frames, `0004/000A` 23.6 → 5.1.

## 2026-12-01 Sway area and sound timeline (EXP-0089)

Sway area sampled (new path, frames 95,000–99,000): video 11.9%, line-scroll
loop 1.4% (~47 ticks), no single target; bench checksum costs real time
(18.3 vs 6.5 lost per 1,000 frames after a check at 60-frame spacing).
Prep regenerated with `--every 60`. Sound counters read from save states
(`sound_counts.py`); model (`dac_model.py`) predicted −60% jumps for resume
1,800 and nudge 32. Measured `air`: forward jumps 1,171 → 477, underruns 250
→ 119, refreshes 175,613 both, work RAM `96DE5DCE` both. C suite 17 passed.

## 2026-12-01 Underrun guard on the sound CPU (EXP-0090)

`poll` fills the ring with the held value up to 128 samples ahead when the
fill is under the threshold at control +0x10 (64, written at init); count at
+0x0E. New C test; the reference test turns the guard off. First run with
128/256: 10,042 fills; kept 64/128: 12,443 fills, jumps 472, refreshes
175,601, work RAM `96DE5DCE`. Model: the ring ran dry before 1,597 flushes
(8.3 s) where the SH-2 counted 119. pytest 316.

## 2026-12-01 Progress scale and line profiles (EXP-0091)

Scoreboard of `air` runs: 381.4 → 30.6 → 20.7 → 20.6 hitches a minute in
play. `DEBUG_INFO=1` (BIN `055974c8…` unchanged). Sway fight line profile;
32-bit `m68k_bulk_settle`: parity exact/bulk/transfer, host checks
identical, `air` 2,460 → 2,463 mean step: reverted. Translated regions
ranked: `$00D6C8` 1.83%, `$00766A` 1.27%, `$010AF6`, `$0009EC`, `$00DDA4`.

## 2026-12-01 Handlers run inside natives (EXP-0092)

frame_wait_reach.py (6 tests). Player: 22 handlers clean ($0049FA table by
hand), flags bit 0 and $FFFCC9 implemented; replays Stage 1, sway and 14
forced runs exact. Group runner: 228 of 268 handlers clean; $00E692/$00E7E0
hand off only when +$DE bit 2 (or +$0C = $32); replays exact. Parity all,
pytest 322. air (host and image 96DE5DCE, same areas): 20.6 → 15.6 → 14.1
hitches a minute; sway fight 3,390 → 3,241 ticks a frame.

## 2026-12-01 +$CE tables and the second runner (EXP-0093)

Indirect jumps in enemy handlers are one idiom (MOVE.W $CE(A2),D4 ...
JMP (A1)); tables sized by the nearest forward target. 25 more $00DD8A
handlers clean; $010AF0 21. Replays exact (hand-offs 77/225 → 0), parity
all, pytest 323. air: 14.1 → 12.3 → 11.7 hitches a minute; final work RAM
100CB2FD (host agrees; same stage areas).

## 2026-12-02 Fixed addresses for natives, sprite word table (EXP-0094)

Sway fight profile: natives' memory helpers about 12% (pointer reloads
through cpu->bus), sprite command setup per sprite. NAT_FIXED_WRAM /
NAT_FIXED_ROM on the Saturn port; 32-entry sprite head-word table. Parity
all, pytest 323, work RAM 100CB2FD. air: 11.7 → 10.2 → 9.1 → 8.2 hitches a
minute; mean 2,592 → 2,525; sway fight 3,113 ticks, 211 lost refreshes.

## 2026-12-02 Flag bits without libgcc shifts (EXP-0095)

Profile showed the ashiftrt helper bucket at 1.2%: nat_ccr_* N/V flags
(exts.w + ashiftrt 12/14) and pnd_2word flips (11/12). NAT_BIT and an
entry-based pnd_2word; parity all, pytest 323, work RAM 100CB2FD. air: 8.2
→ 7.4 → 7.1 hitches a minute; mean 2,525 → 2,492. Pacing model: about 12%
less per frame for nearly no lost refreshes.

## 2026-12-02 Spikes were interpreted handler code; budget 12,000 (EXP-0096)

Host per-frame counts vs Saturn step: spikes = 4x 68000 work, up to ~590
interpreted insns inside native calls ($01B2EE/$01B6C2 table targets,
below the 9,000 budget). Budget 12,000 (cold to 0x2F9800) + weights raised
to measured interpreted work: 82% of interpreted starts translated. Parity
all, work RAM 100CB2FD. air: 7.1 -> 5.7 -> 5.2 hitches a minute. VDP
traffic per frame in the fight: 4 DMAs from WRAM tables. Decision: build a
Saturn-native renderer for SoR2 next (option 2).

## 2026-12-02 Renderer phases 0 and 1 (EXP-0097, EXP-0098)

Picture checks: host Genesis frames (every sprite) vs Mednafen captures held
with BENCH_STOP_FRAME; Mednafen's line is 330 dots of 32 units (a 320 scale
squeezed 3%, Colin spotted it). 11/17 checkpoints exact; rest are scroll
effects. Census: no read-back, no H-int, no x=0 sprites. Phase 1: VDP take
hook + sor2_tables snapshots, RENDER=native. VSEQ differed only by the VDP1
tile store: the digest's normalization was a dead store (strict aliasing),
fixed; then VSEQ ED5B4A19 both. air: 6.1 -> 4.3 hitches a minute; sway
fight 151 -> 52 lost refreshes.

## 2026-12-02 Renderer phase 2 (EXP-0099)

sor2_tables -> sor2_render: word snapshots, cached claim window that
follows base moves (write back + reload), CRAM through the take hook, the
sprite builder and line scroll conversion as host-tested functions;
column scroll through VDP2 vertical cell scroll; RENDER=native default for
sor2. First paced run slower (4.6 hitches/min): a 4-byte memcpy became a
byte-copying libc call, 224/frame; fixed with a may_alias load. air: 4.3
-> 3.2 hitches a minute; sway 52 -> 30 lost. VSEQ ED5B4A19 both renders.
Sway checkpoints 4,340/8,791/6,019 -> 666/2,725/1,827; floor strips =
plane A high cells on NBG2 (no line scroll), phase 3.

## 2026-12-03 Toward 0.5 lost refreshes a minute (EXP-0100)

Losses are spikes. Decompressor $0030C0 native (stops before the run's
end, hands off; resume point after interrupts, translated code only),
map queue 192 -> 640 (384-entry map DMAs overflowed into 5k-tick
rebuilds), take-hook claim window, 32-bit keep. air 3.2 -> 2.7 -> 2.0 ->
1.7 -> 1.4. A $003596 handler native targeted the wrong frames (the
interpreter-only host lacked test points and drifted). Output queue ruled
out by Colin (latency). Paused at 1.4.

## 2026-12-03 M0.1: legacy hybrid quarantined

Tag `archive/hybrid-exp0100` -> `2c89c2800bc0…` (verified). Moved
`src/mdrt` + `tools/mdrt` -> `tools/host_ref/mdrt`, `tools/m68k` ->
`tools/host_ref/m68k` (+ `profiles/` from `saturn/port`), `src/native` ->
`tools/host_ref/sor2_lifted_seed` (kept `native.h` + `sor2/` so `"sor2/…"`
and `"../native.h"` includes resolve unchanged). Removed the port's
emulator build (`build.sh`, `Makefile`, `main.c`, `frame_timing.c`, bench
`.inc`s, `render_default.sh` + its test, three port image scripts). Kept
seeds: `saturn_video`, `saturn_sound`, `sor2_render`, `sampler`,
`aot_cold.x`. Skeleton `src/common`, `src/launcher`, `saturn/disc`.
pytest 335 -> 330 passed (5 removed with `render_default.sh`).
`native_parity.sh`: NATIVE PARITY OK, 9,300 frames. Diagnostic `wram`
variant was already broken at HEAD (m68k_aot.h includes mdrt_profile.h,
not copied; `aot_r16/w16` gained a cycle argument); repaired, all four
variants build.

## 2026-12-03 M2.1a: SoR2 USA size census

Hooks in the host reference (`MDRT_TRACE_HOOK` only): cartridge data
reads and fetches (68000 and natives, by native entry), DMA, DAC, native
calls; `run_mdrt --rom-map`; access-log kind 4. The EXP-0067 routes only
stay in step with natives in `transfer` timing (the plain interpreter
falls out of step, reaching only Stage 3–4). Boot checksum read the whole cartridge: own class.
Static scan: 11 DMA-register art tables; 4 players (HUD-checked runs),
7 `$AA00` objects. `tools/pack/sor2_census.sh`, 22 s, reproducible.
Players 153.6 KiB max (159.0 worst) of 160: confirmed. CORE 103.6–292.7
KiB (352.3 with 59.6 KiB sound sequences) of 416: confirmed. Stage 8
566.6 KiB of 508 (501 KiB object art): whole-stage packs fail. Revised
§3.2: shared `OBJ1..7.PAK` loaded per section, need 285.3 KiB max; cart
cache 1,737.4 KiB. Unresolved 193,599 bytes, listed. M0.2 unblocked,
left pending. [Record](research/m2.1a-sor2-size-census.md).


## 2026-12-03 M2.1a review fix

Two read-only adversarial reviewers checked `6cf288e` against the M2.1a
gate. No gate clause was disproved; the census JSON reran byte for byte;
hooked and plain builds gave identical per-frame hashes on a 3,720-frame
Stage 1 route. Fixed what they found: (1) the revised-layout figures were
hand-derived and absent from the JSON; `sor2_census.py` now emits object
packs, base packs, one/two/three-section object windows, region needs,
player worst cases and art ranges ending at the last block. (2) The 17
stage-card/HUD LZ streams (130,080 bytes, all unpacked to `$FFA900`) had
no place in §3.2; they become `COMMON.PAK` in the stage region, need
412.4 KiB max of 508 (502.5 KiB with three sections' packs). (3) 292.7
KiB was not a strict CORE upper bound; conservative upper 402.6 KiB
(plus sound sequences, 9,728 DMA'd outside tables/LZ, 12,872 graphics
read as data, 28,992 estimated art) still fits 416; the verdict now
rests on it. (4) `sor2_census.sh` now stops on any other cartridge.
Limits added: object sections from one-player routes only (no Duel), VDP1
tile-sharing checked for the player window only, no pack header/index
overhead counted. Cart cache 1,864.4 KiB. pytest census: 10 passed.

## 2026-12-03 M0.2: libsor_saturn core and multi-BIN executive

Built `src/common/` (hardware init/teardown, handoff, exec stub and
switch, pad with script hook, BIOS Backup RAM, video core, CD loader,
fiber + host twin, §3.2 `.bss` arrays, heap sampler), an M0 stub
launcher and stub games, `saturn/disc/build_collection.sh` with
`MANIFEST.BIN`, and `tools/saturn/exec_gate.py`, which reads a Low WRAM
evidence block from Mednafen's save state. Gate passed in Mednafen
(`-ss.dbg_cem full`, no cart and 4 MiB cart). Six runs, each repeated
with identical evidence: switch via both ports, the design-review fault
case (shelf failure, 2 retry screens, frame frozen 150/150, pre-switch
save loaded), foreign and nearly full Backup RAM. pytest 330 → 367.

Two design changes. (1) Under the pinned `yaul.x` the BIN carries
`.bss` (Yaul puts loaded `.uncached` code after it): a game would be
682,608 B. `saturn/disc/sor.x` moves `.uncached` before `.bss` → 37,056
B; master plan §3.1/§3.2 revised. (2) An executable's first `BUP_Init`
after a switch faulted in the BIOS ROM decompressor (address error
`0x1E7A`) when it ran right after `dbgio`'s font load. Bisected
one variable at a time: not a second call, ROM reads, interrupts, BIOS
RAM, the `0x354` table pointer, the `.bss` layout, or leftover DMA; it
passes when `BUP_Init` precedes video/text init. Rule adopted, mechanism
open (known unknowns). §6.3 Leads verified; `SOR_COLL_01` = 19 blocks;
`BUP_Write` mode 1 = create only. [Record](research/m0.2-libsor-saturn.md).

## 2026-12-03 M0.2 review: two read-only reviewers, record and checks tightened

Reviewed `1758fdd` + `766b71a` against the M0.2 gate. One reviewer tried
to disprove memory ownership from the link maps and the address
arithmetic; the other tried to disprove the user-visible result. Both
rebuilt from a clean export, and the hashes matched the JSON. The switch
flow (no cart) re-ran muted without the capture: GATE PASS, diag
identical. With P2 removed from the script the gate fails. No clause was
disproved.

Corrections:
- A game's image can be at most 345.6 KiB under the `__end` limit
  (D-093).
- The heap figure is vacuous until code allocates, and it is sampled, not
  a peak.
- `sound_tries` keeps only the last boot.
- The repeats were not stored.
- The atomic commit queue and the `Classic` profile are not exercised.
- Frame pacing is unmeasured.

Changes:
- `exec_gate.py` no longer passes on missing data (frame 0, no CRC
  checks, no foreign save, a full image changed) and gains `--no-record`.
- The `src/` address scan catches every spelling.
- Master plan §3.1 and §3.2 are corrected, including the Low WRAM table.

## 2026-12-03 M0.3: dual-mode SCSP audio, 32 kHz streams, gate passes in Mednafen

Measured the 68EC000 ADPCM decoder first, as the plan requires. The limit
was set before measuring: 75% of the CPU. The first decoder took 274
cycles per stereo sample in Mednafen (107% at 44.1 kHz). The committed one
takes 204.5 (79.9%), so streams are 32 kHz (58.0%) (D-095). Then built:
- `scsp_drv68k`, hand-assembled through new 68000 encoders;
- `sat_audio.c`, with a non-blocking CD streamer and a full reset on every
  mode change;
- the `.ADP` format and codec;
- the BGM renderer, which pauses *SoR2*, injects a request and finds the
  loop in the register log (D-096);
- `SFX.PAK`, `rom_catalog.py`, and `MANIFEST.BIN`'s extension.

The first 32 kHz capture showed one wrong right-channel sample per ring
revolution. An interpolating slot reads the sample at `LEA`, so each ring
gained a guard sample (D-094).

Gate: `S2_13` wraps 3 times, then once more after Streamed → Synthesized
→ Streamed, and every wrap and rejoin is seamless on the capture. SFX play
left and right. The SFX bank matches `SFX.PAK` after each load. Both carts
pass. The design-review case passes on the M0.3 build: CRC-fault switch
recovery, plus the M0.2 switch and Backup RAM flows. A negative build
whose loop-head copy overruns into the FIFO fails the guard clause.
Switch time in Mednafen: 22 VBlanks to `SOR2.BIN`, 18–19 back.
[Record](research/m0.3-dual-mode-audio.md).

## 2026-12-03 M0.3 review: no clause disproved; seam and SFX checks tightened

Two read-only reviewers checked `19956e5` against the M0.3 gate. Reviewer A
checked memory and resource ownership (link map, pack sizes, address
arithmetic). Reviewer B checked the audible result: it rebuilt the audio
image, re-ran the muted `none` flow, and fed the checker synthetic captures
with planted defects. Neither disproved a clause. Each cited a source line
or a command with its output.

The review found:
- The seam check followed §8's wording, so it could pass bad audio. A click
  4–30 samples from a seam passed, and so did 30 zeroed samples beside it.
- The stereo SFX check only counted key presses.
- Some wording claimed more than the evidence. "−56.4 dB, the whole play"
  came from one 68 ms window. The switch time counts only the staging read
  and its check.
- Two `.ADP` and `SFX.PAK` rules were checked only by the packer.
- Three figures were out of date.

All are fixed:
- `audio_gate.py` adds a near-seam match against the host decode, and §8
  now requires it.
- `audio_gate.py` also scans each play in 100 ms blocks, so every SFX,
  click or gap appears as an event with its side.
- `sat_audio.c` checks the loop order and every SFX entry at load.

All images except the bench were rebuilt, and every flow except the bench
was re-run in Mednafen, muted, with `-ss.cart none` and `extram4`. All
pass:
- Near-seam differences are at most 15.6, against 25.2 in the surrounding
  100 ms.
- Every 100 ms block that is not an SFX is within 7.0 RMS of the host
  decode.
- The 5 keyed SFX are heard, each on one side only. The fifth is the
  launch press's second tick.
- The negative head-overrun build still changes 64 bytes and fails.

The event thresholds (50 RMS, 10×) were set after seeing this capture.
[Record](research/m0.3-dual-mode-audio.md#review-2026-12-03).

## 2026-12-03 M2.1b: SoR2 packer built; gate open on SFX bank and loop rule

Built `tools/pack/pack_sor2.py` with an SPAK container (sorted cartridge
address index, CRCs, no sector alignment), an offline LZ unpacker, a DAC
sample decoder, a committed address layout from the M2.1a census runs,
host references for both decoders (`lz_ref.c`, `dac_ref.c`), the Saturn
SPAK reader `sat_spak.c`, and a `PAK_CHECK` stub `SOR2.BIN` with a
Mednafen `packs` flow. M2.1b had no gate; one was assembled from committed
clauses (§8) for Colin to confirm.

Every pack but `SFX.PAK` fits §3.2 as read in whole sectors. Streams,
samples and entries match the game's routine, the C model and the
cartridge, and the routes' data reads, art DMAs, LZ loads and samples all
resolve through pack indexes. Mednafen loads and checks all 35 packs in
their regions with no cart and with the 4 MiB cart, with no guard byte
changed. The M2.1a review's case, `P_MAX.PAK` with sector-aligned data
around its whole art range (165,888 B), fails the build and is refused by
the loader. M0.2's switch flow still passes.

Gate open, two decisions: the DAC samples need 280,526 B against a
262,144 B bank (D-097), and under §4.1's exact-repeat rule nine tracks
loop only after 4.5–15 minutes and two not within 33 (D-098); 23 streams
take 189.8 MiB. Object frames share tiles (4.6% of frames), which does not
change the packs. [Record](research/m2.1b-sor2-packer.md).

## 2026-12-03 M2.1b revision: SFX bank grows to 352 KiB

Colin chose decision 1. The Streamed BGM buffers moved from
`0x48000`–`0x5FFFF` to `0x60000`–`0x77FFF` (loop head, then FIFO), and the
SFX bank now spans `0x08000`–`0x5FFFF`. Only the layout constants, the
generated 68EC000 program's five address immediates and `sfx_pak`'s limit
changed. The packer now passes every budget (SFX 280,526 / 360,448 B). In
Mednafen with both carts, the M0.3 audio flow passes 33/33 with the real
`SFX.PAK`: the bank CRC equals the pack's, the wraps and rejoins are
seamless, and the toggle handshakes. The packs flow passes with the bank
equal. The head-overrun negative still changes the 64 guarded bytes at the
moved FIFO, and the M0.2 switch flow passes. The fit-window residual moved
from −56.4 to −53.6 dB (still a pass; cause not established). The gate
stays open on the music loop rule alone.
[Record](research/m2.1b-sor2-packer.md#revision-sfx-bank-2026-12-03).

## 2026-12-03 M2.1b revision: musical loops; M2.1b done

Colin chose musical loops. `find_musical_loop` matches the note-on sequence
(key-ons with their frequency registers, PSG volume latches). It takes the
period with the earliest start and then the shortest, so a figure that
repeats only late in a run does not count, which the first version got
wrong. The loop starts at a pass as long as the next. A track keeps the
exact rule when its period is the same.

Every long exact period turned out to be 7 or 28 musical passes whose notes
land on the same frames; only per-frame effects differ. `$010A` loops every
153.8 s; `$0117` matches by rhythm (its pitch registers at key-on differ).
All 25 requests now have streams, 78.8 MiB in all, and the 14 exact-rule
streams are byte-identical to before.

Waveform subtraction could not judge the passes (free-running FM phase), so
the render compares band energy per 100 ms block. Musical loops score
0.04–0.17 dB median, like exact loops (0.11–0.13); different music scores
about 1 dB. In Mednafen with both carts, the audio flow passes 43/43
streaming `S2_18` (musical, 19.2 s loop) over the real `SFX.PAK`. The
flow's first SFX check failed because it scanned only up to the third wrap;
the flow now checks every wrap. The M2.1b gate passes.
[Record](research/m2.1b-sor2-packer.md#revision-musical-loops-2026-12-03).

## 2026-12-03 M2.1b review: two reviewers; loop, stream and scan checks tightened

Two read-only reviewers checked `4aa819f` against the `M2.1b` gate. The
memory reviewer rebuilt the packs disc (the recorded BIN) and disproved no
clause. The linker map, the pack sizes in whole sectors and the Sound RAM
arithmetic all held. The listening reviewer confirmed four gaps:

- `find_musical_loop` did not check that notes land on the same frames
  each pass.
- `pass_difference` could not fail a track.
- `build_collection.sh` copied streams without checking them.
- The SFX scan stopped 100 ms after the last checked seam.

That reviewer also found that `$0117`'s rhythm match drops a per-pass
retuning of one FM channel.

All four gaps are fixed and tested. Re-rendering all 25 streams gives
byte-identical files and 0 off-frame notes in the 11 musical tracks. In
Mednafen, on both carts, discs carrying all 25 `.ADP`s pass the packs
flow 10/10, `S2_18` audio 43/43 and `S2_13` audio 33/33.

Extending the scan to each play's end showed that at a mode change the
left channel stops 13.2 ms before the right, and both then sit within ±3
for 3.2 s before exact zeros. The scan's stop rule allows for this; the
cause is a question for M2.3. `$0117` needs Colin's decision.
[Record](research/m2.1b-sor2-packer.md#review-2026-12-03).

## 2026-12-03 M2.1b review: `$0117` spans its 25 passes

Colin chose to have `S2_17` loop when its pitch comes round. A
240,000-frame host log of `$0117` shows the full note sequence, pitch
included, repeating every 25 passes (67,200 frames, 1,121.4 s); every
pass retunes FM part 0 channel 2. That is the §4.1 musical rule as
written, so the rhythm match is removed.

The stream is now 34.3 MiB, with 0 of 223,242 notes off-frame and a
pass difference of 0.09 dB. *SoR2*'s streams total 111.6 MiB, against the
plan's 100–115 MiB estimate for the whole trilogy.

The render now holds PCM as 16-bit arrays (5.0 min, 3.3 GB peak). The
other 24 streams are byte-identical. In Mednafen, on both carts, a
one-wrap script shows the 18.7-minute wrap and its rejoin seamless, with
3 SFX keyed and 3 heard, and 0 starves.
[Record](research/m2.1b-sor2-packer.md#0117-spans-its-passes-2026-12-03).

## 2026-12-09 — M2.3-video late frames and closing checks

Profiled the late frames (Genesis trace, Saturn PC sampler kept as a patch
in `research/experiments/m23v-sampler/`). Fixed: pack lookups (last-hit
cache), word-by-word port writes (rows, fills, 1 KiB runs), `store_plane`
block writes. Busiest Stage 2–8 frame 384% → about 160%; late display-on
commits 37/38 → 25/26 a route. Area changes stay late: the map block's
copy (22–32 KiB, about 1,220 ticks from Low WRAM; DMA only 9% faster) →
Colin chose a High WRAM map-block slot in M2.3-load. VDP1 overruns are all
on late commits. SCU DMA for redraws and tiles was tried and dropped.
Duel, Continue/game over pictures exact; timeline 1.08 frames.

## 2026-12-12 — First process audit changes (Host, Windows)

Starting revision e14b1f4. [Procedure and follow-ups](docs/project_checks.md).
Git Bash, bash invenv.sh, CPython 3.12.14, uv 0.12.7, pytest 9.2.0,
Ruff 0.17.6 and mypy 2.4.1. The kit check against the frozen archive
inventory passed the actual base pair and correctly failed a full run
(2/12). Complete-kit success tested with synthetic files only. Base
footprint margins 6,064 B address and 21,894 B binary. No media changed.
Host preflight reports missing clang. No emulator or physical run.

The active board check reproduced the INV-001 dependency conflict.
The implemented checker, triage, site ledger and merged 2,300-entry result
supersede the proposed investigation output. COV-001 tracks independent
input validation. The graph now passes for 63 IDs. Pack verifier variable
types reconciled without changing comparison rules. Full mypy dropped from
287 to 277 errors and Ruff from 1,198 to 1,197. TOOL-001 remains open.
The archive PDF stays pinned. Use the updated sign-off guidance for
restart timing until the duration criterion is decided.

## 2026-12-12 — ENV-002 and COV-001 (Windows Host)

At ea3d182, added MSYS2 UCRT64 Clang 23.1.5 to the existing toolchain.
Git Bash now finds it within invenv.sh when clang is absent from PATH.
The first compile found -Wunused-but-set-global in the first native
test harness. Removed only unused counting there. The fault comparison
and the second harness's fault-count assertion remain. Rerun with
`bash invenv.sh pytest -q tests/unit/test_aot_natives.py -k translated_native_calls`
passed all six affected cases. Full suite reported separately.

`bash invenv.sh pytest -q tests/unit/test_coverage_gate.py tests/unit/test_project_check.py`
passed 16 cases. [Strict inventory procedure](docs/project_checks.md)
covers 24 route files, manifest and three ledgers. Tested with synthetic
targets and manifest and real ledger files. No local private capture or
approved inventory was available. Real acceptance remains open.

## 2026-12-12 — QA-003 performance comparisons (Host)

[Record and compare procedure](docs/project_checks.md#compare-instrumented-runs).
`bash invenv.sh pytest -q tests/unit/test_performance_check.py` passed
17 tests, including recording a synthetic Mednafen state through the
v8 probe reader, detection of incompatible conditions, a hold streak
regression with equal total drops, and the 64-entry list cutoff. No
real image or emulator state used, D-137 unchanged.

## 2026-12-12 — TOOL-001 Windows diagnostic baseline

Starting from df847b9. 205ae19 reformatted active tools and tests,
plus the post-pivot sampler. The only syntax tree difference observed
in active tools and tests was indentation in the RENDBENCH module
docstring. EXP-0001 through EXP-0100 are excluded from Ruff per
the execution plan. 7a90219 resolved test annotations and selected
tool diagnostics. The project still has 254 Ruff findings (177 E501)
and 225 mypy errors (140 type-arg). The locked Windows scan with
`bash invenv.sh python -m tools.check_quality` verifies formatting
and reports zero new findings against this snapshot. The 35 synthetic
tests in test_check_quality, test_project_check, test_performance_check
and test_coverage_gate passed. Keep the full release gates.

## 2026-12-12 — ENV-002, TOOL-001, and DOC-001 closed (Windows Host)

Resumed from `abf4426` on Windows AMD64 (CPython 3.12.14, uv 0.12.7,
Ruff 0.17.6, mypy 2.4.1, pytest 9.2.0, MSYS2 CLANG64 Clang 23.1.5).

- **ENV-002 (Done):** `bash invenv.sh python -m tools.project_check doctor`
  passed both C11 and ASan+UBSan compile/link/execution probes (optional
  Saturn tools `sh2eb-elf-gcc`, `xorriso`, `mednafen` absent on this host).
  Full `bash invenv.sh pytest -q -ra` completed with 579 passed, 2 skipped
  (`tests/unit/test_sat_common.py:74`: multi-arch builds are checked on macOS),
  0 failed.
- **TOOL-001 (Done):** Resolved all remaining 225 mypy strict errors across
  15 files and all 254 Ruff findings (43 lint + 211 formatting/E501) across
  active `tools/`, `tests/`, and `research/experiments/m23v-sampler/samp.py`
  without changing runtime behavior or schemas. Retired the temporary
  diagnostic baseline (`tools/check_quality.py`,
  `research/quality-baseline.txt`, `tests/unit/test_check_quality.py`) per
  `docs/project_checks.md`.
- **DOC-001 (Done):** Added single-source hardware sign-off form generator
  `tools/saturn/signoff_forms.py` (renders printable HTML checklist,
  plain-text `README.txt`, and Markdown sign-off tables from one validated
  JSON spec, plus `check` drift detection) with 4 synthetic unit tests in
  `tests/unit/test_signoff_forms.py`. Frozen December 11 M2.3 archive files
  remain untouched.
- **Verification after all edits:** `ruff check .` (0 errors),
  `ruff format --check .` (241 files formatted), `mypy` (0 issues in 148
  source files), `tools.project_check board` (63 tasks, 0 errors), and
  `pytest -q -ra` (581 passed, 2 skipped on macOS-only multi-arch, 0 failed).
- **Remaining process audit items:** `QA-002` (full homelab kit + Mednafen
  smoke tests), `QA-003` (matched emulator performance captures), `QA-004`
  and `QA-005` (emulator transition and PAL runs), and `COV-001` (independent
  private-ROM capture). None can run on this Windows host without the full
  archived kit, retail ROMs, and Mednafen.

## 2026-12-22 — M3 review gate; *SoR2*-only host options on *SoR1* (Host)

Colin directed that the `M3` subtasks be run in order, each closed by the
[review gate](docs/superpowers/plans/2026-12-22-m3-review-gate.md).

First look at the cartridge (`local/inputs/streets-of-rage-world.gen`):

- `run_mdrt` built with `clang -std=c11 -Wall -Wextra -Werror -O2
  -Itools/host_ref/mdrt -DMDRT_TRACE_HOOK` from `run_mdrt.c`, `m68k.c`,
  `md_bus.c`, `md_vdp.c`, `md_render.c`, `md_dac.c`; options `--no-ppm --lag-free --timing exact
  ntsc-u`; route `600:- 12:S 300:- 12:S 300:- 12:S 300:- 12:S 300:- 200:R
  20:B 200:R 20:B 200:R`. Result: 2,488 frames, 0 faults, 6 catch-ups, 0
  giveups, final VDP hash `A5C75885`.
- The same run with `--hold-life` ends at `9B7E0843`. The option writes
  *SoR2*'s player life addresses (`md_sor2_hold_life`), so it must not be
  used on this cartridge (Confirmed, Host).
- The main loop at `$0003A2` calls the handler that the mode word `$FFFF00`
  selects from the 22 longwords at `$0003BA`, then waits for VBlank at
  `$010502` (sets `$FFFA00` to 1; the VBlank handler `$019D16` clears it).
- `tools.decomp.callgraph --game sor1`: 1,656 routines, 19,257 instructions,
  70,090 B of code. Not yet compared with executed code.

## 2026-12-22 — M3.1b-ref: host reference on *SoR1* (Host)

[Record](research/m3.1b-sor1-ref.md). `--hold-life` now follows the
cartridge's product code and holds *SoR1* life (`+$32`, `$50`) in play;
*SoR2*-only options are refused elsewhere. Stage 1 runs with all three
characters in both regions: 0 faults, 0 giveups. *SoR2*'s 141,300-frame
`2p-ab-brawl` run is byte-identical before and after. First *SoR1* work RAM map.

## 2026-12-22 — M3.1b-routes: *SoR1* bot and recorded routes (Host)

[Record](research/m3.1b-routes.md). Nineteen routes cover *SoR1* whole games with
each character and with two players, both endings, every boss, police specials,
team throws, continue, game over, options and attract: 0 faults, 0 giveups,
identical on a second replay. The reviews added Blaze as a partner (`2p-blaze`,
`2p-blaze-partner`), a mid-game join with pauses (`join`) and a Japanese console
(`jp-*`), whose title and Mr. X scene use art no other route loads. A twentieth
route ends in a crash of the cartridge's own code. `bot_server` had silently cut lines at 4,096 spans; fixed.

## 2026-12-22 — M3.1b-census: *SoR1* sizes, sound requests, residency, lost ticks (Host)

[Record](research/m3.1b-sor1-census.md). `tools/pack/sor1_census.sh` replays the
nineteen routes: all art unpacked is 435,010 B and fits the stage region at once
(`D-139`); 529,612 accesses, 0 unmapped; all sound numbers classified; lost ticks
come from handler time, not from a long DMA (`D-140`). `run_mdrt --rom-map` and
`--snd-inject` now work on *SoR1*; *SoR2* output is unchanged.

## 2026-12-22 — M3.1c: *SoR1* packs and music streams (Host, Emulator)

[Record](research/m3.1c-sor1-packer.md). Four packs hold the game and stay loaded;
all 131 compressed streams equal what the cartridge's own code unpacks. 17 songs,
62.2 MiB. The pack and stream gates pass in Mednafen without a cartridge and with
the 4 MiB one. Found on the way: the title music had been cut at 32 s of 98.6 s,
and three rules of the audio analyser were wrong for *SoR1*.

## 2026-12-23 — M3.2b, M3.2c: every *SoR1* routine lifted; whole games match (Host)

All 823 entries of the queue are lifted. The coverage gate counts 833 entries of the manifest as lifted: those and ten more.
806 have an `@routine` tag and 27 an `@inside` tag, a point inside another routine's code. Each `@routine` has a spec; with `$00108E`, a
common tail that is no manifest entry, that makes 807. From its own
reset the native game matches the reference on all nineteen routes: 1,951,841 ticks, work RAM and
VDP equal at each, the reference's 16 lost ticks taken as given; the three planted faults are rejected
(`tests/parity/sor1_native_run.sh`, tree `1469df70`). The sound driver runs under the interpreter in
that run; nothing was built for the Saturn. The run found one lifting error that no per-routine check
had seen: `$010F80` leaves after player 2's bar tile, by a branch into another routine's tail.
A rare crash of the original is not reproduced (`D-142`). Still to do: the official parity run of
all entries at one commit, the last rows of the coverage gate, and the reviews.

## 2026-12-23 — M2.3-hardware: kit staged again with the new songs (Emulator, Host)

*SoR2*'s 26 songs were rendered again without the step at their start (Colin's choice). The 25 looping
ones pass the sound test in Mednafen on both carts; `S2_19` was checked on the host. `S2_17` had failed
first because `audio_gate.py` looked for the song's start in too short a span: its right channel starts 40 ms
before its left. The kit in `build/hardware-m23-sor2/` holds the tested files; its programs are
those of 2026-12-17 ([record](research/m2.3-hardware-signoff.md)). Ready for sign-off.

## 2026-12-23 — M3.2b: all entries through the parity script; weak mutants (Host)

`capture_set.c` samples with a fixed seed, so one entry list always replays the same calls. The first run of all
entries (`d1dfcf4e`, `MAX=32`) matched everywhere but let 4 of 13,018 mutants through; a run with one
call a route (`MAX=1`) let 74 through. Those and 26 more now have fixed sweeps. The run at
`c4715213` has one failing line, a new sweep of `$00AD8E` that the reference cannot replay on 3 of 128
captures; no comparison differs. The coverage gate passes: 1,425 entries, 0 open. Next step in TASKS.md, `M3.2b`.

## 2026-12-23 — M3.2b: the official parity run passes (Host)

`sor1_parity.sh` over every `@routine` entry at `3ba86ee5` (default `MAX=32`): 807 specs, 12,662 passing lines,
13,018 mutants rejected, `parity: PASS`. `$00AD8E`'s failing sweep had forced a state that, from the code,
no game reaches ([notes](research/m3.2b-review-notes.md)). Next: the review pair.

## 2026-12-23 — M3.2b: review split in five; first findings; the SH-2 size (Host)

`M3.2b` is reviewed in [five parts](docs/superpowers/plans/2026-12-22-m3-review-gate.md#m32b-split-for-review). Round 1 of the checking tools
found no wrong game code. It found that the gate did not check *SoR1*'s tags outside the manifest (184, all true;
[ledger](research/m3.2b-tags-outside-manifest.tsv)), and that `sor1_parity.sh` took any file ending in a PASS for the whole-game run's
report: it now needs every route and the source the report was made from. *SoR1*'s game code compiles for the SH-2 with the
pinned SDK, 213,364 bytes; *SoR2*'s is 244,586 (`saturn/game_size.sh`, objects without link-time optimization).

The parity sweeps, not the coverage gate, guard an arm of a table that no route reached. A trace of all 805 specs that replay
(12 captures a route) ran 24,422 of 24,563 lifted instructions; 88 more ran only on the routes, 53 in neither, most of them
dead code or known omissions (reviewer's measurement, not repeated).

## 2026-12-23 — M3.2b: review round 1 of the five parts (Host)

Ten reviews at `a5a60ff4` found two faults of the lift, neither shown by any recorded route: the camera's compare of two players past
their lines is unsigned (`$018F5C`, `$018FE8`), and a landing type `$58` boss leaves its ground height for the next one's choice
of target (`$0163DE`). A third case is the original's own crash (D-143). Rows in the [ledger](research/m3-review-ledger.md); settled and
open doubts in the [notes](research/m3.2b-review-notes.md). A second coverage capture of all 19 routes equals the first byte for byte.

## 2026-12-23 — M3.2b: review round 2; all comments checked (Host)

Round 2 at `c3a701b7` found no fault in the lift. `sor1_parity.sh`'s new check of the native run's report could never pass, since the script did
not read `sor1_routes.sh`; it now accepts a report of the same source and refuses another. The build scripts' search for 68000 runtime
symbols missed SH-2 names, which begin with an underscore; *SoR2*'s game code passes the repaired one. The
whole-game run passed at `c3a701b7`. D-144 records a second case where the original jumps past a table. *SoR1*'s game code is now 213,392 bytes.

## 2026-12-23 — M3.2b done: every *SoR1* gameplay routine lifted and reviewed (Host)

All five parts passed the review gate (rows in the [ledger](research/m3-review-ledger.md)). At `f434ad3a` the whole-game run passes on
all 19 routes, and `sor1_parity.sh` passes for all entries: 807 specs, 12,692 passing lines, 13,048 mutants rejected (`MAX=32`). Reports are kept in
`local/m32b-keep/`. The [coverage inventory](research/m3.2b-coverage-inventory.sha256) is approved. Host evidence only: nothing of *SoR1*'s game
code has run on a Saturn or in Mednafen yet. Next: `M3.2c`, and `M3.1c-songtest`'s open points.
