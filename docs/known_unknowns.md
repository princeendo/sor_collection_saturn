# Known Unknowns

## Active native planning gates as of 2026-12-12

[TASKS.md](../TASKS.md) owns current readiness. The
[execution plan](agent_execution_plan.md#investigations) gives bounded procedures
and how each answer changes the plan. Earlier experiment rows below retain
history and their original verification scope; they are not all active jobs.

| Question | Owner and effect |
| --- | --- |
| How do we detect incomplete inputs for the 2,300-entry static check? | COV-001. [Recorded ownership result](../research/m2.3-sor2-verification.md). Require complete route inputs and ledgers. |
| Does a PAL Mega Drive lose SoR2 logic ticks (D-107) under the same rule as NTSC? A 50 Hz frame has 313 lines, V30 and a palette spin. The 50 Hz Europe option keeps the NTSC rule (Colin, 2026-12-10; D-135). | A PAL mode in the host Genesis model or a PAL console; `M2.3-verify` or later. |
| What does a PAL Saturn (fixed 50 Hz video) do with the USA and Japan editions: 50 ticks/s, 1/6 slow as on a PAL Mega Drive, or 60 ticks over 50 Hz output by dropping frames? (Q-001 and Q-002 were answered 2026-12-10: (A) and (d); [INV-002](../research/inv-002-edition-timing-contract.md).) | Decide in `M2.3-user`; needs a PAL console or Mednafen's PAL Saturn for a check. |
| Can complete FM/PSG/DAC effects fit the approved `Streamed` representation, slots and `352 KiB` (`0x08000`–`0x5FFFF`) bank (`Q-003` if overflow)? Current `SFX.PAK` (`280,526 B`) is DAC only (`79,922 B` headroom). | **Answered at Host (INV-003, D-126):** yes, live. Pre-rendered PCM needs 797,121 B; one live FM channel (4 slots) plus noise (slot 31) costs a 57,337 B noise table, leaving 22,585 B. `Q-003` not triggered. [Contract](../research/inv-003-streamed-effects.md#the-contract-for-m23-audio-streamed-mode). |
| What do INV-003's live effects cost the master SH-2 per frame in Streamed mode, and how close is `ym_scsp` to `ymfm` on the 50 FM effects (39 in channel-3 special mode)? Modelled below D-034's 420 FRT/128 ticks. | `M2.3-audio` (Mednafen), then `M2.3-hardware`. |
| Does `$0001`'s fade take the same time on every track? 187 frames to the last music write on `$0101` only (INV-003, Host). | `M2.3-audio`, per track against the host. |
| Does `D-110`'s display-on lost-tick predicate hold on later routes and editions? USA, 30 routes: answered by `INV-004` (D-123). The threshold is now 5,184 words; 5,200 missed a Stage 7/8 DMA of 5,184. Sizes from 3,841 to 5,183 are still unobserved. Editions: JP/EU in Japan and Europe (lock passed), all 12 routes, 10 lost ticks equal to the reference's (2026-12-10). | `INV-004`, `M2.2c-host`, and `M2.3-region`; preserve the accepted no-cycle rule, isolate counterexamples. |
| Can ordered campaign/player/ending/menu residency, `sat_pak.c` directory scaling (`DIR_ENTRIES = 48` currently truncates `/AUDIO/` past 46 streams, with single-directory cache eviction between `AUDIO/` and `SOR2/`), and one-drive arbitration meet stock-RAM gameplay/audio gates? | **Answered at Host (INV-005, D-125):** yes on all 21 replayed routes, with the boot-time FAD table and CD arbiter in [the contract](../research/inv-005-residency-contract.md). `M2.3-load` implements it. Open below: seek times, the join stall, and what is left of multi-sector directories. |
| How long does a CD seek take while the `.ADP` stream plays (Mednafen CD-timed, physical CD, Satiator)? INV-005's margins use a 1.0 s allowance (Estimate). BGM stays ≥ 2 s buffered for seeks up to 1.047 s. The join pick is stall-free only for seeks ≤ 0.30 s (`P_MAX`) or ≤ 0.425 s (`P_SKATE`) on its 67-tick script. | `M2.3-load`'s CD-timed join test ([contract](../research/inv-005-residency-contract.md#recommendations-for-m23-load-not-done-here)), then `M2.3-hardware`. |
| Does Yaul's `cdfs_filelist_read` follow a directory extent longer than one sector (more than about 40 records)? The `sat_pak` contract needs 192 files a directory. | **Two sectors: yes** (`M4.1f-disc`, Saturn emulator: 77 songs, D-164). Five sectors with 191 files: yes on its own SH-2 code in a reviewer's interpreter and on a model of it (Host). |
| Which player art blocks does character select's animation use in all? The routes read 38,464 B in 30 blocks, but Blaze showed 16 blocks against 3 for Skate. A complete set would let `MENU.PAK` carry select art and drop the 489,472 B select-entry read. | Optional `M2.3-load` follow-up (static enumeration); until then select holds all four `P_*.PAK`. |
| How large are the final trilogy streams, metadata/`MANIFEST.BIN` (`8,192 B` cap) and disc, including the 26th *SoR2* track `S2_00` and gallery? | `M1.1`, `M1.3-sound`, and `REL-001-build` measure and enforce fit; historical `111.6 MiB` describes the 25-stream `M2.1b` *SoR2* set, not the 26-track or trilogy set. |
| Do the native timeline, bottom-row clear, audio decoder/streaming and BUP behavior hold on Colin's hardware? | M2.3-hardware, M3.3-hardware, M4.3-hardware and REL-001-hardware; emulator results do not close them. *SoR1* played to its end with both sound modes on 2026-12-30 (`M3.3-hardware`); its saves are not reported. |

## Prior investigations and scoped results

The December 3 [collection review](../research/collection-direction-review.md)
identifies two gaps in the SoR2 USA speed evidence. Which of EXP-0100's
38 post-boot high-cost frames repeat for the same duration in the retail
game? On an ordinary two-player route, how does the playable build's
pad-to-picture response compare with the pinned Genesis reference?

| Question | Where to resolve it |
| --- | --- |
| How many reachable routines does *SoR2* USA have? An opcode scan finds 371 distinct direct `JSR`/`BSR.W` targets (a lower bound: no `BSR.S`, jump tables or object-handler pointers) against 49 lifted routine files. | **Resolved (`M2.2a`, [record](../research/m2.2a-sor2-enumeration.md)).** 2,232 routine entries (30,381 instructions) by static enumeration; all 25,452 instructions the twelve routes executed are in the manifest. 431 entries never ran (2,489 instructions of their own) and are triaged in `M2.2c`. |
| Do the real pack sizes fit the master plan's §3.2 budgets (160 KiB per player, 508 KiB per stage, 416 KiB `CORE.PAK`)? | **Resolved for *SoR2* USA (`M2.1a`, [census](../research/m2.1a-sor2-size-census.md)).** Players and `CORE.PAK` fit; stages fit after moving the large objects' art into section-loaded object packs (§3.2). |
| How large is the whole-game ROM data-read set that `CORE.PAK` must hold? `M2.1a` bounds it at 103.6–292.7 KiB (352.3 KiB with the sound driver's sequence data), inside the 416 KiB budget (402.6 KiB conservative upper bound). | **Resolved (`M2.2a`).** 123,611 B on the twelve routes, all in `CORE_US.PAK`; packed 140,364 B of the 425,984 B array. The census's conservative bound on these routes is within 416 KiB (`confirmed`). |
| Do two-player play and Duel mode show other or more `$AA00` object sets per stage section than Axel's one-player routes (packed region need ≤ 421,888 B as read, 509,952 B with three sections' packs, `M2.1b`)? Object frames do share tiles (`M2.1b`: 6,706 of 146,657 frames, at most 96 cells = 3,072 B in one frame; packs unaffected): does `M2.3`'s renderer draw per tile, or build per-piece patterns that need the extra bytes? | **Two-player part resolved (`M2.2a`):** two whole-game two-player routes and Duel show no object set the layout lacks; region need at most 424,726 B (two sections) or 514,666 B (three). The renderer question stays with `M2.3`. |
| How long does loading a section's object packs (up to 208.4 KiB at Stage 8) take from CD on stock RAM, while the BGM streams, and does the game ever wait on it? | `M2.3` (CD-timed run with the Player 2 join test) |
| What are *SoR2* USA's 193,599 unresolved cartridge bytes (no run touched them, no scan attributes them; largest `$028F56`–`$031D57`, 36,354 bytes)? Likely unrun code and its tables, and unplayed sound or art. Thirteen art blocks' lengths are also estimates (Max 7,296 bytes, Blaze 2,816, Skate 1,248); the packs hold bounds for them (`M2.1b`). | **Largest range resolved (`M2.2a`):** `$028F56`–`$031D57` is the ending's 13 LZ graphics streams, which no pack holds yet (row below). The rest: `M2.2c` triage. |
| Where does `SFX.PAK` go? *SoR2*'s 53 DAC samples are 280,526 B of 8-bit PCM against the old 262,144 B Streamed bank (`M2.1b`, Host). | **Resolved (`M2.1b`, Colin's decision).** BGM buffers moved to `0x60000`–`0x77FFF`; the bank spans `0x08000`–`0x5FFFF` (352 KiB). The M0.3 audio flow passes on the new layout in Mednafen. *SoR1* and *SoR3* banks are measured by `M3.1`/`M4.1`. |
| Which loop rule do the streams use? Under §4.1's exact-repeat rule nine *SoR2* tracks loop only after 4.5–15 min and `$010A`/`$0117` show none in 33 min (`M2.1b`, Host). | **Resolved (`M2.1b`, Colin's decision).** Musical loops where shorter: all 25 streams, 78.8 MiB; passes match as closely as exact loops' (band energy). `$0117` retunes FM part 0 channel 2 each pass and its notes, pitch included, repeat only every 25 passes; by Colin's decision at review its stream spans them (1,121.4 s loop, 34.3 MiB; seamless wrap in Mednafen, both carts). Streams total 111.6 MiB ([record](../research/m2.1b-sor2-packer.md#0117-spans-its-passes-2026-12-03)). |
| Can one `SOR2.BIN` serve JP/EU by swapping `CORE_JP.PAK`? The JP/EU cartridge differs from the USA one in 327,614 bytes in 436 runs, code moved by small shifts; `CORE_JP.PAK` is built through an address map and is Unverified (`M2.1b`). | `M2.2` (when edition code paths are lifted and tested) |
| How does Streamed mode play *SoR2*'s FM and PSG sound effects? `SFX.PAK` holds the DAC samples only (`M2.1b`). | **Answered (INV-003, D-126):** live, one FM channel and noise on SCSP slots; voices stay `SFX.PAK`. Implementation: `M2.3-audio`. |
| Why does the left stream channel stop 580 output samples (13.2 ms) before the right at a Streamed mode change, with about 3.2 s of output within ±3 before exact zeros? Seen in all four `M2.1b` review captures (Mednafen 1.32.1, both carts, `S2_13` and `S2_18`); cause not established, console not run. INV-003 hypothesis (code reading, not run): the stop's `zero_rings` clears the left ring and gap (4,224 words) before the right while both slots loop; 580 samples is about 35 68EC000 cycles a word. The ±3 tail is unexplained. | `M2.3-audio` (key both slots off in one step, then recapture) |
| Backup RAM facts taken from Sega's library documentation, not yet tested: BIOS library entry at vector `0x06000358`, 16 KiB library + 8 KiB work areas, 10-character comment limit, about 64-byte blocks on internal memory. | **Resolved in Mednafen (`M0.2`, [record](../research/m0.2-libsor-saturn.md)).** All four hold with BIOS `mpr-17933`; `SOR_COLL_01` takes 19 blocks. Not checked on a console. |
| Why does an executable's first `BUP_Init` fault in the BIOS ROM decompressor (CPU address error at `0x1E7A`) when it runs just after `dbgio_dev_font_load()` following an executable switch, while it succeeds before video init, at cold boot, and twice in a row? Masking CPU interrupts does not prevent it, and BIOS ROM and work RAM read identically at the call. Leads: something asynchronous that `dbgio`'s async font load leaves running. Does the console behave the same? | Read Yaul's `dbgio` VDP2-async font load; check on a console when `M0.3`'s disc goes to Colin. Until then `sat_bup_init` runs before video and text init (`sat_bup.h`). |
| Is the heap high-water mark still under 32 KiB once real code allocates? The M0 stubs and launcher allocate nothing from libyaul's user pool (0 B; the walker sees a 4 KiB probe). | `M1`, `M2` (`sat_heap_sample` in each executable) |
| What does 44.1 kHz stereo IMA ADPCM decoding cost on the 68EC000? The budget is 128 cycles a sample; 80–100 is an estimate, not a measurement. | **Resolved in Mednafen (`M0.3`, [record](../research/m0.3-dual-mode-audio.md)).** 204.5 cycles per stereo sample (79.9% at 44.1 kHz): streams are 32 kHz (58.0%). |
| Does the console's 68EC000 run the stream decoder at Mednafen's speed? Mednafen charges the loop about 1.4 times the nominal 68000 timing (204.5 against 144 cycles per stereo sample), probably for Sound RAM wait states. A slower console leaves less than 42% of the 68EC000 free at 32 kHz. | Colin's console check of the `M0.3` disc (`AUDIO_BENCH` build), or `M2.3` sign-off |
| Does a console SCSP slot interpolate toward the sample at `LEA` at a ring's end, as Mednafen and MAME do (D-094)? The guard samples are right either way; without them the console might still be clean. | Console check of the `M0.3` disc (capture, or listen for a 31 Hz tick on the right channel with the guards removed) |
| Do the CD block streaming commands (`disk_play` per pass, `sector_number_get`, one-sector `transfer_data`) keep the Sound RAM FIFO over half full on a console and a Satiator, as in Mednafen (least 34,816 B)? | Console check of the `M0.3` disc; `M2.3` (stream plus pack loads) |
| Why does `vdp2_tvmd_vblank_in_next_wait(1)` return at once during a stub game's boot, before its first frame (found in `M0.3`)? `sat_audio` waits on the FRT instead. | Read Yaul's implementation if a later boot path needs VBlank waits before the main loop |
| How long does a return to `LAUNCHER.BIN` take on a CD-timed run and on the Satiator? The 250 ms target was dropped as unreachable from a 2× CD (Modelled). | `M0.3` gate |
| Does the retail game's VBlank handler change state the logic reads (RNG, timers) on frames where the logic lags? This decides how the lag-free parity reference must be driven. | **Resolved (`M2.2a`, Supported, Host).** Yes: on every VBlank, lag or not, it re-reads both pads (press bytes `$FC09`/`$FC0B` included) and adds 1 to `$FFFC11`, which logic reads at 36 places. Parity therefore uses the no-lag reference (`run_mdrt --lag-free`). The routes overran a frame on 0.3% (1P) and 0.8–0.9% (2P) of ticks. |
| Where do *SoR2*'s ending graphics go? The ending unpacks 13 LZ streams (`$028F56`–`$031D57`, 72,928 B unpacked) that no M2.1b pack holds, and two bounded art blocks are short (Max `$0B075A` by 32 B, `OBJ7` `$1DE632` by 96 B) (`M2.2a`, Confirmed, Host). | **Resolved (Colin's decision, 2026-12-04).** A new `ENDING.PAK` (73,728 B in sectors) read into the stage region after Stage 8; the layout is regenerated with the `M2.2a` routes, so the two blocks take their observed lengths. Mednafen loads all 36 packs on both carts ([record](../research/m2.2a-sor2-enumeration.md#ending-pack-2026-12-04)). |
| **Answered at Host (INV-005, D-125): yes, on 21 routes in tick order.** Is every *SoR2* pack read resident when the game reads it? Coverage checks only that a read is in some pack. After the ending (still context 9) the game unpacks six streams held only by `MENU.PAK` and `STG1.PAK`, so `MENU.PAK` must be read again after `ENDING.PAK` (`M2.2a` review, Confirmed, Host). The ending rule alone matches 19 streams; six stay out only because `menu_lz` already holds them. | `INV-005` / `M2.3-load`: an order-aware residency check on the `M2.2a` routes ([record](../research/m2.2a-sor2-enumeration.md#review-2026-12-04)) |
| Does the strict *SoR2* disc build hold with all 25 `.ADP` streams? The M2.1b clause "an `.ADP` per music request is built" was not re-run after `ENDING.PAK`: `render_bgm_streams check local/m03/audio` reports 23 problems across 25 requests, so the gate used `PACK_ALLOW_FAIL=1` (`M2.2a` review). | M2.2b closed on its slice track subset. M2.3-audio / REL-001-build must validate the complete current track table without `PACK_ALLOW_FAIL`; the historical 25-track count/size is not a current full-set measurement |
| Which *SoR2* paths that end in a `$02xx` sound request (the Z80 bus handshake) behave as the lift says? **Mostly answered 2026-12-07 (D-118 + Wave 3):** parity now answers every device read, so those captures replay; the 108 specs that skipped them pass in full (one real difference found and fixed, `$00B5E0`'s A6). Wave 3 (`e33bae8`..`bd94038`) merged `$01CB80` (`m22c-f1-wip`), added `$01D34E`'s spec, and landed ~75 mutant/note updates. The `14` `m22c-w3j-wip` spec updates passed the wave 3 re-check on `main` (112 specs, 550,156 replays, 1,391 mutants rejected; two unreached `$013954` mutants dropped) and are committed (`c22064f`). Still open: `5` committed specs still carry pre-`D-118` notes (`00574C`, `005A42`, `00762C`, `008188`, `00E356`), `$00F6D0` keeps `@unreplayable` for post-frame-wait captures, and kind `$14`'s pair-removal A2 continuation still needs a sweep/mutant check. | `M2.2c-parity` |
| Wave 3 leftovers (2026-12-07). Decisions for Colin: should parity track the real D6/D7/A6 that the area flow saves at `$FFFC32`–`$FFFC39`, or ignore those bytes as proven dead? (`$008550` differs only at `$FFFC37`; `$00845C`'s lift hardcodes A6 = `$FFEC80` where some `$008452` paths have `$FFEC86`.) Does `$01323A`'s `$013244` path get an A3 contract (A3 = `$FFFA00` at both `$00DD9E` calls)? Not yet lifted: `$01A8CC` (kind `$20` +`$CE` = 2 jump from `$019A2C`, no route runs it); static states with no dispatcher case `$01E576` `$01E59C` (kind `$2C`), `$0139AA` (kind `$26`), `$0128BE` (kind `$24`). Unchecked paths: `$01AD20`'s +`$32` bit 0 copies and item take at `$01B1A8`; kind `$14`'s split `$01CD36`; `$016DD6`'s close-target decision and `$88` bound; `sor2_kind32_walk_state` move kind 7 ignores `$00F234`'s new target. `sor2_kind38_walk.c` calls `$012C00` state 4 but it is entry 0 of table `$012948`: check how the table is indexed. `$00AE3A` is not an entry (fall-through from `$00AE34`). | `M2.2c-lift`, `M2.2c-parity`; the dead-byte and A3 questions block `$00841A` `$008550` `$008626` (`m22c-w3h-wip`). |
| Wave 4 leftovers (2026-12-07). Register contracts the lifted dispatchers do not pass yet: `$003616` (Stage 6 scroll, sections 0 and 2) writes the D2 that `$003162`'s caller leaves into the line table and sets D6, which callers read; `$009BD4`, `$009DAC` and `$009F2A` write D2 to `$FF9800` 512 times, and `$009CBE` writes through A1, registers `$00910C` leaves unset. Harness: through-waits replays of area set-ups (`$009C28`, `$009AEE`) and `$008626` are reference unsupported at the 1,000,000-instruction cap; they need a higher cap or a capture point after the set-up's frame waits. Wave 5 settled the harness part (`@through-dma`, 50M cap); still reference unsupported with both tags: `$009ED4` (one replay) and one of `$009F26`'s three, cause unknown (`m22c-w5a-wip`). The area set-ups run once per route, so each spec has only 1–5 replays; mutants and sweeps carry the check. | `M2.2c-branches`. |
| Wave 6 leftovers (2026-12-07). D2 contract: `$009BD4`, `$009DAC`, `$009F2A` use D2 with D2.W = `$FFFF` (`$0017D0`'s DBRA) and the upper word left by earlier code (`$0000` after a walk-off or fade, `$0108` after the stage clear `$00897E`), and it is live; `$003616`'s D2.W comes from `$00385C` (`$FC44`<<2, or 0/`$FFFF` after `$003BE0`, by `$FC48` & `$F8`), and when both players' +`$82` are negative it is what the item pass `$010AF0`'s handlers left, so passing it needs a `d2` field in `sor2_left_t`. `$008626`: the route's one capture (tick 22559) has player 2 in a combo hit (`$00C468`) whose animation never ends in a replay, so the walk-out loop never ends; it passes only with both players set walking. Harness: a `sor2_outside_slice` reached inside a callee showed as 0 "not lifted" in `$009BD4`'s run. | `M2.2c-branches` (`m22c-w6a-wip`, `m22c-w6b-wip`). |
| Wave 8 leftovers (2026-12-07). Six never-run entries are still open, with no writer of their state found: `$011C62`, `$011C7A`, `$011CA6` (item kind `$46`), `$01A3FE` (kind `$20` state `$22`, not proven), `$01E5C4` (drop in, needs +`$CE` = 2 or 3 at spawn) and `$01FF0C` (needs +`$48` bit 6 on a thrown kind `$32`). Spec tag `@capture-at` can check them. The manifest misses handlers reached only through tables: 55 tags name no manifest entry, and six duel area set-ups (`$00A2A0`, `$00A2CC`, `$00A34C`, `$00A3A6`, `$00A3FA`, `$00A43A`, from the table at `$00996C`) are not in it. The C still hands control back to the 68000 code at about 40 `sor2_outside_slice` sites. `sor2_demo_frame.c` copies the time over `$007986` and the play-frame helpers from `sor2_stage_frame.c`. `$007986` is untested because `$00BBA0` is not lifted. `$0102A2`'s match-end path was not captured. `OBJ_COMBO` (+`$80`) in `sor2_attack_states.c` and `sor2_forward_special_axel.c` is really health. The new routes `attract-idle`, `duel-stage-06`, `duel-p2-ko`, `duel-stage-0c-p2-ko`, `forward-special-*`, `1p-kind2c-jump-hold` and `1p-kind32-idle-vault` are not in `ROUTES` in `tools/decomp/sor2_m22c.py`. | `M2.2c-coverage` |
| Wave 9 leftovers (2026-12-08). D2 contract: `$009BD4`, `$009DAC`, `$009F2A`, `$00A34C` and `$00A3A6` fill RAM with D2. D2.W is `$FFFF`. D2's upper word is `$0000` in most cases, `$0108` after a stage clear (`$008E9A`) or a duel round (`$0102CA`), or the link's +`$06` when `$01101A` (ADD.L at `$01110A`) runs in the frame waits while a player holds an object: seen as `$00AE` at tick 21423 and `$0082` at tick 47978. It must be returned through the object pass and the frame waits (drafts on `m22c-w6b-wip`, `m22c-w9a-wip`, `m22c-w9b-wip`). A3 contract: `$013244` (kind `$38` state `$24` step 0) clears bit 7 of +`$49` of whatever object A3 points to. A3 is the previous enemy slot handler's leftover, because the grab sets +`$C3` = `$16`, so A3 is never loaded from +`$86` on that frame. The six never-run entries lifted with `@capture-at` are still not proven reachable. `callgraph.py` treats jump-table targets as more code of the routine that jumps, so 45 lifted handlers have no manifest entry. Static helper copies remain: `clear_e7b0` in `sor2_duel_area_setups_b.c`, the `$011D5C` tail in `sor2_kind46_fuse_states.c`, and bcd, display and DMA helpers in obj_tally, end_bonus, hud, title_logo, ending_credits, the menus, io_vblank and vblank_handler. | `M2.2c-coverage` |
| Wave 10 leftovers (2026-12-08). A3 contract: `$013244` (kind `$38` state `$24` step 0, `BCLR #7,$49(A3)`) is not lifted. Step 0 runs on no recorded route (`$FFFC6A` = 4 everywhere; the grab needs it below 4). When forced, A3 is `$FFFA00` in slot `$FFF100` and the previous handler's leftover in other slots. Options A, B and C are in [research/m2.2c-a3-contract.md](../research/m2.2c-a3-contract.md). Colin chose C: `$013244` is lifted with A3 = `$FFFA00` (`D-122`), and option A remains open if a lower-difficulty route is recorded. D2: the C starts each mode (stage, duel, demo set-up) with D2 = 0, where the 68000 carries the previous mode's D2. D2 on the walk-off path depends on item and player handlers that are not modelled (LOOSE). No capture holds an object across `$00910C`'s DMA wait. No spec mutates `sor2_area_clear_line_scroll`'s loop bound. 11 tags name no manifest entry (`$00046A`, `$008234`, `$00C836`, `$012872`, `$01BBB4`, `$01CD36`, `$01D1F8`, `$01E4D6`, `$01E512`, `$01FDCE`, `$02456A`). Coverage counts an entry with a tag but no case line as lifted. `duel-stage-08` and `duel-stage-0a` are not in `ROUTES`. Inline display and DMA code remains inside options_screen, title_screen, ending_pictures, vram_fade, obj_letters, vram_clear and main_loop; `sor2_io_pads.c` keeps its own Z80 bus helpers (hot, built without LTO). The parity script cannot run only some of a spec's mutants or none of them. | `M2.2c-coverage` |
| M2.2c-parity leftovers (2026-12-08). `00F6D0`'s loop that waits for the DMA bit cannot be checked, because `@through-dma` clears that bit at each wait. One `00762C` mutant, the stage tiles' VRAM command, was dropped: a later load overwrites `$FFFC56`. `$01CE98`'s pair removal uses the same continuation as `$01D1F8` but has no sweep of its own. Harness trap: `sor2_parity.sh` reads any comment line that starts with ` * @through-waits` (or another tag) as the tag, so a spec's note must not begin a line with a tag name. Review of `bd08512` (2026-12-08): `$01EBC0`'s stage `$0A` branch has only synthetic sweeps, no recorded capture. A third kind-`$30` join on Stage 8 (`ADDQ.L #2,$FFFCD2` at `$01EF0C`) would step `$FFFCD2` from `$1F4BB4` to `$1F4BB6`, past the CORE pack entry `$1EF408`..`$1F4BB6`: the 68000 reads `$FF` there, the Saturn's `sor2_data` faults (`$01EBC0`, `$00DE6A` and `sor2_enemy_script` alike); whether three joins can happen is not shown. A mutant counts as rejected on any failure, the 120 s CPU limit included. | `M2.2c-host` |
| Which of the 431 never-run *SoR2* manifest entries are code? They come mostly from pointers in data. | `M2.2c` (triage batches 16–21 first) |
| Does `gsaurus/sor-disassemblies` agree with the `M2.2a` manifest? The plan names it as a read-only cross-check; it has not been downloaded. | Optional corroboration only; not downloaded. Prior request for Colin's OK remains pending. Native coverage closure uses direct ROM evidence and does not depend on this external lead |
| Does *SoR2* Stage 1 two-player co-op hold 60 fps on stock 2 MiB? The early probe estimated about 45%; the slice now exists. | **Resolved for the bounded M2.2b gate (2026-12-06):** Stage 1 pictures/timeline/death/game-over checks pass, music only, two specifically accepted late commits. Full-game SFX-inclusive performance is M2.3-verify |
| What does a CD block data read cost the SH-2, and so one `Streamed` sector moved to Low WRAM? The probe charges each 16-bit read as a Sound RAM store (18.68 cycles, EXP-0035); with that, one sector and a frame's FIFO feed take about 7.2% of a frame (D-104). | Time `sat_audio_update` per frame in the slice `SOR2.BIN` (Emulator), with `FRAME_SECTOR_LIMIT` at 1–2 |
| What must the Saturn's I/O shim behind `sor2_dev_read` answer for each device read the lifted code makes (MD pad protocol over TH writes from SMPC state, version register, Z80 bus grant, VDP status), and can paths whose `$02xx` sound requests take the Z80 bus be checked by replay (a boundary that skips that bus access)? The replay half is answered (D-118: synthetic answers to every device read, the same on both sides). | `M2.2b` |
| What does the Saturn's `sor2_wait_vblank` (the frame wait inside `$001A18`) do between the logic's frame and the next: which of the original VBlank handler's work (`$00049A`: sprite queue, DMA, palette, pads, `$FFFC10`) runs there natively, and in what order with the renderer's commit? Host parity stops replays at the wait. | `M2.2b` renderer subset |
| How should the Saturn build turn the lifted HUD routines' VDP port writes (`sor2_dev_write`: control words, then data words, in the original's order) into VDP2 name-table updates? Host parity checks the write sequence. | **Implemented for the slice:** `src/sor2/render/sor2_vdp_port.c` and `sor2_rnd.c` consume events; full-game display modes remain M2.3-video |
| How much of the 68000 sound driver's per-tick work (15.7% of Stage 1's) does `Streamed` mode still need, for example for sound effects? The slice plays no sound effects: `sor2_sat_sound.c` counts and drops every request that is not music, so the 60 fps figures carry no sound-effect cost (M2.2b review, 2026-12-06). | `M2.3` (moved from `M2.2b`, Colin's decision 2026-12-06) |
| The SoR2 JP/EU-only disc's manifest lists 6 files (USA only: 30). It boots; what should it list for the edition menu? | `M2.3-user`, `M2.3-verify`. |
| How many frames does SoR2's Backup RAM write take at a game over (best-players screen), and does the stream keep up? Not yet run on the Saturn; no route reaches it. | `M2.3-user` (pause/return step), `M2.3-verify`. |
| A `SOR_COLL_01` v1 record (19 blocks) overwritten by v2 (23 blocks) through the BIOS on a nearly full device: host-tested move only. | `M2.3-verify`. |
| Why do *SoR2*'s sprite and animation calls, replayed one at a time on the 68000 reference, take about 96 cycles more each than inside the object pass `$020BDC` (65,040 against 54,242 on frame 7462, same instructions; `M2.2b`, [record](../research/m2.2b-sor2-slice.md))? Until explained, per-call 68000 cycles read high, which matters to the probe's estimate for the last ~1% (SH-2 cycles per 68000 cycle). | Count one call's cycles both ways in `replay_reference` (Host) |
| Do the slice's latency fixes hold on real hardware? In Mednafen, INTBACK issued at VBlank-out with IREG1 OPE 0 returns pad results 20 lines before VBlank-in, and VDP1 started at the commit (PTMR 1) changes frames at the next VBlank-out, so pads and sprites reach the screen 1.08 frames after the sample (Emulator only; [record](../research/m2.2b-sor2-slice.md#latency-and-missed-commits-2026-12-05-supported-emulator)). | Console run of the slice SOR2.BIN once Mednafen shows full speed (pad-to-photon capture) |
| How cheaply can the slice's load frames shrink? 25 commits still miss their VBlank, all at loads with the display off; all but frames 1138–1139 fall where the Genesis overruns too. Each costs the decoder taking the art DMA (about 9,000 ticks for a full VRAM) and the tile copies to both VDP2 banks and one VDP1 store (about 8,100 ticks), then the other VDP1 store the next frame. Candidates: SCU DMA for the VDP1 store copies; deferring VDP1 copies while the display is off. | `M2.2b` (per-frame CSV, `SOR2_STOP_TICK=1700`) |
| Which code does the slice reach only on paths no recorded route takes, now behind `sor2_outside_slice` (18 player state handlers, the game-over and continue code `$00B988`, the Japanese kanji writer `$0242BE`)? A route that loses every life in Stage 1 would check game over before the gate. **Confirmed to matter (M2.2b review, 2026-12-06):** the gate route without `SOR2_HOLD_LIFE` stops at `$00BBA0` at frame 8138, when player 2's life reaches 0; 149 game instruction addresses with no lifted owner run in Stage 1 on the no-hold host run (entries `$00BB62`, `$00BBA0`, `$00CF68`, `$014C98`, `$014CF0`). **Death and game over lifted (2026-12-06, Confirmed, Host and Saturn emulator):** the 17 entries the route without hold-life reaches (`$00B522`–`$00BBA0`, `$00CF68`, `$014C98`, `$014CF0`, `$004B92`, `$010E7E`, `$0160E4`, `$015682`, `$0156DC`, the best players screen `$006264`) are native; the host native run plays that route 45,300 ticks to the title with 0 differences, and the `deaths_game_over_to_title` clause checks it. Still behind `sor2_outside_slice`: 31 call sites no route reaches (the kanji writer `$0242BE`, the Duel's `$0105DE`, unused table slots). | `M2.2c` (paths beyond Stage 1); the M2.2b part is closed |
| How will *SoR2*'s whole game fit in High WRAM? The slice's lifted code (about 113 KB of text for 300 entries at `-O2`) left 8,624 B under `footprint.x`'s 32 KiB heap line only after compiling 62 cold files for size and packing the built-in route (D-115). **Studied 2026-12-06 ([M2.2c High WRAM study](../research/m2.2c-high-wram-fit.md)):** the remaining 16,263 instruction starts (game and sound driver) need about 94–145 KB more. `g_scratch` (94,208 B) is never used, and `g_core_pak` (425,984 B) holds a 342,016 B core pack (US and JP/EU alike). The study recommends cutting them to 32 B and 352 KiB, which leaves 168,368 B under the line (measured), at no SH-2 cost; overlays, Low WRAM moves and a probe-less gate stay in reserve. **Resolved 2026-12-07:** Colin chose the two cuts (D-117). After wave 2 the gate route image's `__end` is 96,688 B under the line with 32 queue entries, 391 never-run routines and the sound driver left; the study's high rate (8.91 B an instruction) puts that within the room. Each merge records `__end`. | Closed |
| What is the Genesis reference's sample-to-picture time for the M2.2b timeline clause? The gate compares the Saturn's measured 1.08 frames with a constant 1.0 (`sor2_m22b.py:658`). It measures VDP1 plot slack only on the last 2,048 frames, and it does not check that pads are fresh (M2.2b review, 2026-12-06). | **Resolved (2026-12-06, Host):** `run_mdrt --pad-log` measures 0.9962 frames (pads read about one line into VBlank) in every Stage 1 play frame; the Saturn's 1.0760 is 0.0798 more. The clause now compares the two and checks pad freshness. Not checked on Genesis Plus GX or a console. |
| The liftbench packer (`tools/host_ref/mdrt/liftbench_pack.c`) does not set up the host boundary (sound driver, device log), so a packed call that reaches it is not compared. Code after a frame wait now replays with `@through-waits` (five specs); `$001A18`, `$00574C` and `$005A42` still stop at their first wait. | `M2.2b` (Saturn bench, parity) |
| Does any enemy handler read the D3 a previous handler left? The lifted enemy pass (`$00DD76`/`$00DD8A`) hands every handler the dispatcher's D3.B (updated by `$00EDDC`'s edge flag after each area move); on the 68000 the next handler gets whatever D3 the previous one left. No capture of 568 differed. `$00DD76`'s replays stop at `$00DE6A`'s frame wait, so its `$FFFCD0 = $32` write is not checked. | **Answered for the two scripts (`M2.2b` host whole-game run, `tests/parity/sor2_native_run.c --d3-census`).** On the route to tick 8946, 1,177 of 24,424 enemy handler calls get a different D3.B on the 68000. To 15,490 with `--resync`, it is 2,238 of 45,397, across twelve handlers: `$00E692`, `$00E7E0`, `$00E908`, `$00E964`, `$00EBB0`, `$00F03A`, `$013AB2`, `$013DAA`, `$014664`, `$014A42`, `$014B28` and `$01543A`. On the join script, 0 of 4,850 differ. No work RAM or VDP byte ever differed because of it, so on these scripts no handler's result depends on the D3 it gets. `$FFFCD0` is compared on every tick and is equal. Whether `$00DD76` itself runs on the scripts was not checked (`NR_BREAK=00DD76`). **Disproven on the whole-game routes (`M2.2c-host`, 2026-12-08):** a handler that leaves +`$DE` bit 4 set skips the area move, and the next handler can store the D3.B it gets (`$0048E6`'s attack height `$FFF329`, first at 1p-brawl tick 22,139). The pass now threads the D3.B each handler leaves; a census at `$00DDE8` names 22 handlers that leave a different one on the routes ([record](../research/m2.2c-campaign-parity.md#the-d3-hand-on-census)). Handlers no route reaches with bit 4 set may still leave an unmodelled D3. **Closed on the routes (2026-12-09, D-124):** all 22 return the D3.B they leave, and the 12 routes match. Still unmodelled, because no route sets bit 4 on them: the wield path `$0141E2`, `$015458`, `$016958` and the default walks, which return the D3.B they got. |
| Why does `$FFFC36`–`$FFFC39` differ at route tick 8946? `$008812` saves D6.W/D7.W (via `$0076AC` → `$008506` → `$008512`). On the 68000, these registers hold what `$00DD8A` (D6 = $0002) and `$00B4CC` (D7.W = $0030) left. The lifted `sor2_stage_frame` passes D6.W = `$FFFF` and D7.W = player 2's buttons word `$FFFC70` (`$0800` at that tick). | **Answered (`M2.2b`).** The lifted callees now return the registers they leave (`sor2_left_t`): `$001A18` (A6, D6), `$00B4CC` → `$00D6C8` (D6 from the Y move's wall test, D7 = `$FFFC44` × 8), `$0077D4` (D3), `$00DD8A`'s last `$00EDDC` (D3, D6, D7), `$001DAE` (D3, D7, A6) and the draws `$003BE0`/`$003CCA` under `$00385C`/`$003162`; the stage frame threads them to `$008188`. The route then matches to tick 15,490 and the join passes. Still not modelled: what an enemy handler leaves in D6/D7 when no area move follows it (`$00541A`/`$00552C` set D6.B = +$49; 32 of 564 `$00DD8A` replays), A6 from the palette handlers, and the D3 the players', enemies' and items' handlers leave. |
| Does the lag-free reference's one-frame VBlank overrun match the real console? `md_no_lag_finish` completes a stage graphics DMA at once at the next step. On hardware, a DMA of 5,200 words or more with the display on would end a few lines into the next VBlank, after that frame's VInt. The next handler would then enter with `$FFFC4B` still set and run only the sound driver, where the reference runs everything but the mode's work. | Console or an accurate emulator trace of Stage 1's start (tick 1765) |
| Is the second loop iteration close enough to the first at the rejoin point (`loop_start + loop_head_bytes`) for a clean splice on every track, or do some need a baked crossfade? | `M0.3` (`render_bgm_streams.py` splice check) |
| Can the Japan beta label be independently verified? | Source catalog follow-up if beta work enters scope |
| Which regional editions beyond World (`MK 00001019-00`) should enter release scope? | `ARCH-001` completion, `PORT-003`, `PORT-004` |
| Does the emulator-verified diagnostic show its build ID and register Start on a physical Saturn? | **Resolved (`HW-001`, [EXP-0008](../research/experiments/EXP-0008/README.md)).** User-reported Satiator run confirmed expected cold boot and diagnostic operation. Exact console model/region and Satiator firmware remain optional unrecorded metadata. |
| Are there additional USA and Japan differences, HBlank raster effects, or Shadow/Highlight modes in later stages or endings of the first game? | `PORT-002`. **Resolved for effects (`M3.3-video`, [record](../research/m3.3-video.md#pictures)):** none on the 19 recorded routes (whole games to both endings, and four Japanese routes). Differences between the consoles beyond those routes stay open. |
| Why did the macOS RetroArch recording report different BSV frame counts under the same frame cap? | [EXP-0001](../research/experiments/EXP-0001/README.md). Frame-exact tests now step the pinned core directly. |
| What timing, memory and loading constraints does the physical Saturn configuration impose? | **Partially resolved (`HW-001`, `SYS-001`, [EXP-0008](../research/experiments/EXP-0008/README.md)).** Satiator functional pass confirmed; exact console model, Satiator firmware, expansion cart presence, and numeric hardware `FRT /128` ticks remain optional unrecorded metadata. |
| Does the subsystem diagnostic reproduce the Mednafen graphics, pad, tone and VBlank results on the physical Saturn? | **Resolved (`SYS-001`, [EXP-0008](../research/experiments/EXP-0008/README.md)).** User-reported Satiator run confirmed expected operation of `saturn-subsystems`; numeric hardware `FRT /128` MIN/MAX/SUM ticks remain optional unrecorded metadata. |
| How much do 64 KiB buffer placement and CPU placement affect physical Saturn timing and full-frame runtime throughput? | `PORT-001`. [EXP-0012](../research/experiments/EXP-0012/README.md) measured synthetic word updates in Mednafen. The diagnostic passed on hardware per Colin. The [runtime split](../research/experiments/EXP-0013/README.md) passed a synthetic cartridge test. [EXP-0014](../research/experiments/EXP-0014/README.md) measured the synthetic full-frame effect in Mednafen. [EXP-0015](../research/experiments/EXP-0015/README.md) reproduced the functional results in Emir and measured different timing. Gameplay timing and physical timing remain open. |
| How much does inlining postincrement `ADDQ.W` affect gameplay timing and the linked footprint at larger AOT coverage? | `PORT-001`. [EXP-0016](../research/experiments/EXP-0016/README.md) measured the synthetic word-update loop. |
| Which Saturn audio synthesis/playback strategy best handles Mega Drive YM2612 FM, PSG, and Z80 DAC within the SCSP and frame budget? | `PORT-001`. [EXP-0017](../research/experiments/EXP-0017/README.md) verified mono PCM streaming in Mednafen. In [EXP-0028](../research/experiments/EXP-0028/README.md), unmodified ymfm FM at 53 kHz took 11.3 refreshes per frame on one SH-2, and the PSG 1.26. [EXP-0029](../research/experiments/EXP-0029/README.md) translated the writes to SCSP FM for 0.21 refresh per frame. Its loudness agreement is close to ymfm's. [EXP-0031](../research/experiments/EXP-0031/README.md) put FM and DAC on one SCSP-clocked timeline through a 68000 sequencer, [EXP-0032](../research/experiments/EXP-0032/README.md) has it fill the DAC ring, and [EXP-0033](../research/experiments/EXP-0033/README.md) has it decode the Z80 driver's samples. Banked samples are played from a sound RAM cache ([EXP-0054](../research/experiments/EXP-0054/README.md)). Still open: the sound CPU's load on hardware, the Z80's 68000-bus waits on ROM-window reads (banked samples about 5% high), timbre calibration (envelope rounding, PSG noise, DAC rate), per-write timing within a frame, and hardware behaviour of the short-wave mask, FM stack, OCT 7 clock slot and sound-CPU polling. |
| Do the SoR2 and SoR3 cartridges require CD-ROM bank streaming (`stock_cd_bank_stream`) or optional RAM-cart caching, and do they use raster or Shadow/Highlight VDP modes? | `PORT-003`, `PORT-004`, `COLL-001` |
| Does modelling the VDP write FIFO remove the one-frame lag that starts during Nemesis decompression (frames 67–82)? | **Disproven ([EXP-0019](../research/experiments/EXP-0019/README.md)).** The display is off there; the lag came from interrupt timing. |
| How should mdrt run or emulate the Z80 sound program, whose RAM flag at `$A01FFD` is the first remaining difference from the reference (frame 665)? | **Partially resolved ([EXP-0020](../research/experiments/EXP-0020/README.md), [EXP-0054](../research/experiments/EXP-0054/README.md)).** It is a DPCM DAC player whose output a model reproduces exactly; banked requests `$8A`+ follow the driver's bank steps. The timing of its `$1FFD`/`$1FF6` flags under a high-level model, and the 68000-bus waits of its ROM-window reads, remain open. |
| Where should the 512 KiB cartridge payload live so the AOT can translate more code within High WRAM? | **Resolved for SoR1 ([EXP-0022](../research/experiments/EXP-0022/README.md)).** Read from the disc into Low WRAM at boot. Larger SoR2/SoR3 images need a plan under `COLL-001`. |
| Can the port reach one guest frame per Saturn refresh without the 4 MB cart? | `PORT-001`. [EXP-0024](../research/experiments/EXP-0024/README.md) brought Stage 1 68000 emulation to 3,031 of 3,729 ticks/frame (3,578 including 547 ticks of video conversion; 1.37 refreshes/frame, 612/820 frames inside one refresh). Remaining options include moving video conversion to the slave SH-2 and caching 68000 registers in locals across segments. [EXP-0027](../research/experiments/EXP-0027/README.md) reached one guest frame per refresh in every route window with pacing. It found that most of the remaining dropped frames come from nametable rewrites at display-on (2,600–8,300 ticks), and that converting maps while the display is off does not help. The slave SH-2 was tried in Mednafen: a present slave slows every master access that leaves the cache, about 11% of the port ([EXP-0055](../research/experiments/EXP-0055/README.md), [EXP-0074](../research/experiments/EXP-0074/README.md)); the console shows the same or a larger cost, even with the slave asleep ([EXP-0082](../research/experiments/EXP-0082/README.md), D-075). |
| Do *TMNT: Shredder's Re-Revenge* and the curated SoR2/SoR3 hacks stay within flat `<= 4 MiB` ROM mapping and compatible Z80 sound drivers, and do their single-stage working sets fit in stock Saturn Low WRAM paging without requiring a 4 MiB RAM cart? | `HACK-002`, `HACK-003` |
| What Saturn internal Backup RAM (BUP) layout cleanly persists Mega Drive cartridge SRAM for high-score hacks (*Streets of Rage Plus*, *SoR2 Sandbox*) without interfering with other Saturn saves? | `HACK-001`, `COLL-001` |
| How do the route benchmark's frame times on a physical Saturn compare with Mednafen's? | `PORT-001`. Every speed figure since [EXP-0022](../research/experiments/EXP-0022/README.md) is Mednafen's; cache-miss and bus costs on hardware decide how the [EXP-0025](../research/experiments/EXP-0025/README.md) and [EXP-0026](../research/experiments/EXP-0026/README.md) gains carry over. A `BENCH_DUMP=1` image overwrites backup RAM, so a hardware run should read the on-screen report. |
| Does frame pacing look and feel right in play, and does handing a frame to the VDPs without waiting behave on hardware as in Mednafen? | `PORT-001`. [EXP-0025](../research/experiments/EXP-0025/README.md) measured speed only; a late frame shows one refresh late and a frame is dropped when two finish within one refresh. [EXP-0027](../research/experiments/EXP-0027/README.md) lets late frames catch up by up to six refreshes, which drops 1–3 displayed frames per route window. |
| How heavy is Stage 1 with enemies on screen? | **Partially resolved for emulator (`EXP-0026`).** The 660-frame `BENCH_COMBAT=1` extension (frames 1921–2580 with Stage 1 enemy encounters and score 500) runs at 99.5% of real time in Mednafen (`1,636` CPU ticks/frame, `103` conversion ticks/frame, `1` frame `>3507`). Physical Saturn validation and later stages remain open. |
| Can the route benchmark write its results to the Satiator's SD card on the console, and how does a console or emulator without a Satiator answer the switch command? | [EXP-0040](../research/experiments/EXP-0040/README.md). Source reading supports a write with public-domain libsatiator. Firmware support, card filesystems and the no-Satiator case need the proposed test image. |
| What corrupted work RAM in EXP-0030, if not a stack overflow? | [EXP-0041](../research/experiments/EXP-0041/README.md) measured the master stack's deepest use at 1,320–1,404 bytes of 8 KiB, so EXP-0030's 2 KiB stack buffer alone could not have overflowed it. Also open: the stack's depth on the console, and whether the forced MACH/MACL fault shows in Mednafen without jitter. |
| What does a 68000 instruction of the second and third games cost on the Saturn, and can the engine reach 56 SH-2 cycles or fewer per instruction? | `PORT-003`, `PORT-004`. [EXP-0042](../research/experiments/EXP-0042/README.md) scaled the first game's 111–134 cycles; nothing of the later games has been translated or timed. |
| Do the second and third games match a reference emulator frame for frame in the host runtime, and what does their sound need from the port? | `PORT-003`, `PORT-004`. EXP-0042 showed that they boot and play plausibly without a Z80, and that the second game's sound driver is 68000 code at `0x040000` called from VBlank (about 15% of executed instructions); the third game's is 68000 code at `$1A8000` (D-062, corrected); its Z80 program was read in part, not run ([reference](../research/m4.1a-sor3-ref.md#sound)). |
| Where do the 2 MiB and 3 MiB cartridges live on the Saturn: the 4 MiB extended RAM cartridge (does it work beside the Satiator?) or loading from disc in parts? | **Resolved for 4 MiB RAM cart (`EXP-0048`, `EXP-0053`).** Physical Saturn console run (`EXP-0053`) confirmed the 4 MiB extended RAM cartridge works alongside Satiator with `SOR2-BENCH` matching 900/900 checks; stock 1 MiB Low WRAM disc streaming (`PORT-003`/`PORT-004`) remains open if no-cart support is wanted. |
| How heavy are later stages and two-player play in the second and third games? | `PORT-003`, `PORT-004`. EXP-0042 measured one scripted route through part of Stage 1 with one player. |
| How should native routines behave while line (horizontal) interrupts are enabled? | Native rewrite. A native call is one step, so interrupts raised inside it can be lost ([EXP-0043](../research/experiments/EXP-0043/README.md)); the measured second-game route has them disabled. |
| How does a native routine call 68000 code that is not rewritten (needed for `$020BDC` in the second game)? | Native rewrite, EXP-0043. |
| What does the second game's remaining (not native) code cost per 68000 instruction on the Saturn? | **Measured in Mednafen ([EXP-0048](../research/experiments/EXP-0048/README.md)):** 1.04–1.09 ticks plain, 1.38–1.52 for what remains beside five natives. Open: why the interpreter's step slot costs about 840 ticks for about 60 instructions, why conversion is 500–700 ticks in busy windows, and the cost with 22 entries once `m68k_call` runs translated code. |
| Can a native SoR2 Stage 1 update and an independently scheduled guest music driver fit the crowded street's remaining master time while preserving gameplay and sound events? | The [performance audit](../research/experiments/EXP-0048/phase-audit.md) models 860 master ticks for both replacements at the observed video cost. The proposal needs a live-input prototype, a paired run against the repaired hybrid and a console check. |
| What limits off-route SoR2 speed by Jack on physical Saturn? | **Partially resolved in Mednafen ([EXP-0057](../research/experiments/EXP-0057/README.md)).** A 14,160-frame replay reaches Jack. Profile coverage was the main cause (walk to Jack 6,327 → 3,212 step ticks/frame, Jack 5,258 → 3,380). Both remaining hand-backs are native in [EXP-0058](../research/experiments/EXP-0058/README.md): the walk to Jack runs at full speed and Jack's first 600 frames at 97% (618 refreshes). On the console the route runs the walk at 98.9% and Jack at 93.2%. Open: the interpreter slot's 453 ticks for about 60 instructions a frame and the 5,182 hand-backs left on the route. |
| Why does free play of SoR2 hang in the lounge after Jack, and what cuts voices short and garbles Axel's walking tiles? | Console play of `SOR2-PLAY` ([EXP-0058](../research/experiments/EXP-0058/README.md)). **Hang resolved ([EXP-0059](../research/experiments/EXP-0059/README.md)):** a native hand-back that waited for a frame; the route through the lounge passes on the console. **Voices resolved on the host ([EXP-0061](../research/experiments/EXP-0061/README.md)):** the music's drums cut them because the Z80 driver's `$1FF6` was never set; not yet heard on the console. **Tiles: a cause found and changed ([EXP-0064](../research/experiments/EXP-0064/README.md)):** the VDP1 redrew the old command table with new tiles when a field started between the upload and the table; not yet seen on the console. |
| Do the DAC samples need the reference's slower rate (ROM window waits, about 2.6% for voices; Z80 stopped during the 68000's bus holds, about 4.5%)? | [EXP-0061](../research/experiments/EXP-0061/README.md): the `$1FF6` timeline counts both; the host's `md_dac_run` and the Saturn's sound-CPU player play at the nominal rate, 3–9% short. Audibility not checked. |
| Why does mdrt's SoR2 work RAM leave the reference's for good at frame 5,238 of EXP-0057's route? | [EXP-0061](../research/experiments/EXP-0061/README.md): the same before and after the `$1FF6` change; not about sound. |
| Can other native calls that run 68000 code inside the call meet a frame wait? | [EXP-0059](../research/experiments/EXP-0059/README.md), [EXP-0060](../research/experiments/EXP-0060/README.md). The boss-fight hit-stop was one; top-level runners now hand off part way at non-native handlers. Still inside the call: natives called from another native's C (enemy walk handlers, `$00BD06`) and `nat_tail` paths. |
| How much High WRAM is left for natives and translated code? | **Resolved for now ([EXP-0066](../research/experiments/EXP-0066/README.md)):** cold translated code is in Low WRAM; the second game's route images keep about 240 KiB, free play 257 KiB, with a 9,000-instruction budget. The Low WRAM area (512 KiB) has 38 KiB left. |
| Does the atomic native object pass matter in late frames? | [EXP-0059](../research/experiments/EXP-0059/README.md): two late frames on the lounge route differ in the sprite buffer for one frame (game state equal). Visible effect, if any, not checked. |
| Why do native and plain runs diverge after a Grand Upper and a special on the bot's `brawl` and `air` routes, when every native call there replays exactly? | **Resolved ([EXP-0063](../research/experiments/EXP-0063/README.md)):** timing. Natives charged the bus refresh only after returning, so their YM busy polls and FIFO waits came early (fixed); they still charge it at the deadline, not the original's next instruction start, so a frame the plain run finishes within tens of cycles of the vertical interrupt can lag in one run only. Without the refresh the natives are exact on both routes. |
| Should native routines charge the bus refresh at the original's instruction starts, for exact native parity in exact timing on long routes? | [EXP-0063](../research/experiments/EXP-0063/README.md): needs time counted one instruction at a time in every native (about 540 places in the sound driver alone). Relaxed timing (the Saturn's) is unaffected. |
| Why does one `$00541A` replay capture that hands back at entry never return in the candidate's run? | [EXP-0063](../research/experiments/EXP-0063/README.md): `brawl` capture 85 (frame 5,915, entry A7 `$FFFFEE`); same at the parent revision; the routes run without fault. |
| Does the interrupt falling inside the native object pass show on the screen? | [EXP-0063](../research/experiments/EXP-0063/README.md): when the plain run takes the vertical interrupt inside the object pass, Axel's legs show stale tiles for 4–6 frames (`air` frames 7,029 and 20,596 on the host); the native run does not. The reference was not checked. |
| Do EXP-0064's changes remove the console's wrong sprite tiles and displaced line segments, and what do conversion timing and the new video counts read on the console? | **Resolved ([EXP-0064](../research/experiments/EXP-0064/README.md) console milestone 1):** no garbled sprites or line distortion seen; every check and digest matched; frame time within 2% of Mednafen in six windows (the console's extra conversion cost of EXP-0058/0059 is gone, Likely from the VBlank writes). |
| Why does the sound request queue sometimes stall in Mednafen (`RQ` unequal at the end of a route)? | **Resolved ([EXP-0065](../research/experiments/EXP-0065/README.md)):** the sequencer's signed due test failed where its clock passes 2^31 (380 s after the sound CPU starts); reproduced on the host and on the parent `air` image, fixed. Open: the console run of the merged image (`SOR2-S1-BRAWL2`, `1640842`) ended 5.7 s before the crossing (`CLK 00FC32A0`), so the fix is untested on the console; the `air` route crosses it. |
| Where in a route do the DAC timeline jumps and underruns fall, and what removes them? | [EXP-0065](../research/experiments/EXP-0065/README.md): totals only; forward jumps about one in ten frames on the bot routes (230–253 from underruns), 199 forward and 159 underruns on the mostly full-speed default route. Not the queue. Plan D3. |
| Where does High WRAM come from now? | **Resolved ([EXP-0066](../research/experiments/EXP-0066/README.md)):** Low WRAM holds the cold translated code (the second game's 6,000 coldest of 9,000 instructions at `0x00280000`, the first game's 500 coldest of 6,000 at `0x00229000`). The first game's exact, bulk and transfer images fit again at 6,000 and pass with their tables. |
| What does code run from Low WRAM cost on the console? | **Resolved ([EXP-0066](../research/experiments/EXP-0066/README.md), [EXP-0035 hwcost](../research/experiments/EXP-0035/hwcost.md)):** `HW-COST` on the console reads 8.01 cycles an instruction from cold Low WRAM lines (Mednafen full 8.00) and 1.00 once cached; the merged route image runs 1.017–1.021 times Mednafen's frame time, as before the split, so the cold code costs nothing extra there. |
| Why do fewer hot instructions run faster in Mednafen? | [EXP-0066](../research/experiments/EXP-0066/README.md): 4,000 → 3,000 hot saved 9–29 ticks a window on `brawl`; denser hot regions in the instruction cache is the lead, not traced. |
| Does `VFIN` depend on which frames pacing dropped? | [EXP-0066](../research/experiments/EXP-0066/README.md): the default route gave `1B6CAB4D` in one image and `7B6CAB4D` in two others, with the same work RAM and maps; the digests differ by `0x60000000` (one input bit before the last multiply). |
| Does the second game run at full speed beyond Stage 1? | **Mean met, peaks open ([EXP-0080](../research/experiments/EXP-0080/README.md)):** all 24 whole-game windows meet the 3,400-tick mean in Mednafen with full cache emulation (worst `air` Stage 3, 2,965), but the routes still lose refreshes to scattered slow frames (8,630 / 8,557 / 7,171), which do more of everything rather than one thing. Open: the rest of dispatch (run loop, lookup, native call wrapper; region entries ruled out by EXP-0072), VDP emulation, conversion and natives' calls into 68000 code. Mednafen measures a cost for enabling an idle slave ([EXP-0074](../research/experiments/EXP-0074/README.md)); a real sprite-list job on the slave loses 1.45% of refreshes on the `air` route in Mednafen and gains 2 refreshes in Emir ([EXP-0081](../research/experiments/EXP-0081/README.md)). The console's `HW-DUAL` run shows Mednafen's penalty is real or larger ([EXP-0082](../research/experiments/EXP-0082/README.md), D-075), so pipelining the whole conversion (226 ticks a frame) cannot repay enabling the slave (~294); the Stage 1 A/B/C/E discs will give the direct game figure. |
| Is the third game heavier than the second, and can the second game's approach carry it at full speed? | `PORT-004`. **Partially resolved ([EXP-0070](../research/experiments/EXP-0070/README.md), Host and Modelled):** in steady demo play it runs 10–17% more 68000 work (about the second game's heaviest stages), 1.7–2.6 times the VDP data writes and 1.5–2.1 times the DMA bytes; the Stage 1 street fights are lighter. Modelled at about 64% speed with the second game's coverage and no natives, 84–87% fully translated; full speed needs natives taking about 60% of its instructions and coverage above 99.5%. Open: its whole game and bosses (no bot route yet), its load with the music running (these figures were taken with the 68000 sound driver stalled: D-062, corrected), the cost of line scroll and a 1 MiB frame-record layout. |
| Why is Stage 8's floor not drawn? | **Resolved ([EXP-0083](../research/experiments/EXP-0083/README.md)).** Stage 8 draws its playfield on high-priority plane B over a low-priority plane A backdrop; the conversion put all of plane B on NBG1 below plane A, so the backdrop hid it. NBG1 now takes plane B's priority bit per character (special priority), giving the Mega Drive order; Stage 8 draws in Emir and Mednafen, and high-priority plane B cells in Stages 2–7 now draw in front as on the host. Stage 1 `VSEQ` is now `13B6AC3D` (`D3B6AC3D` with the bit masked). |
| Why does the last frame's output digest (`VFIN`) change with timing? | **Open ([EXP-0081](../research/experiments/EXP-0081/README.md)).** On the `air` route in Mednafen, modes B and C (slave idle or working; B runs the same serial conversion as A, only slower) end with `04E1E509`, the control and A with `24E1E509`; Emir gives `24E1E509` in all three. Per-frame unpaced checks (`VSEQ`, VDP1 read-back) agree in every mode. Compare the final frame's command list, colors and maps between an A and a B run. |
| Does the slave's bus state (refresh, standby) change what a running slave costs the master on the console? | **Open ([EXP-0084](../research/experiments/EXP-0084/README.md)).** Yaul never writes the slave's bus state controller. In Mednafen the BIOS leaves the slave's refresh off, stopping it changes nothing, and a slave in software standby costs nothing. `HW-BSC` is staged for the console. |
| What does the sway area's line-scroll conversion cost, and can it be cut? | **Resolved ([EXP-0089](../research/experiments/EXP-0089/README.md)):** about 47 ticks a frame (1.4% of the area's samples); the area's remaining cost is the general load of a long fight, with no single target. |
| Can the sound CPU hold the DAC ring when the SH-2 is late, instead of playing stale samples? | **Resolved ([EXP-0090](../research/experiments/EXP-0090/README.md)):** it fills 128 samples of the held value when under 64 ahead (12,443 fills on `air`); the ring had run dry far more often than the SH-2 counted. Whether the console still tears audibly waits for the playtest build. |

## Single frames over 6,000 ticks in the sway fight (EXP-0095)

About 13 frames of the sway fight cost more than 6,000 ticks (step +
conversion), nearly two refreshes each. The pacing model leaves about 6
lost refreshes from such frames even with every frame 20% cheaper. What
they are (a section script, a load, a burst of new objects) is not known.

## The sway fight's column scroll is close but not exact (EXP-0099)

Drawn through the VDP2's vertical cell scroll, the sway fight's
checkpoints still differ from the host's Genesis frames in 666, 2,725 and
1,827 pixels (from 4,340, 8,791 and 6,019), in the background texture at
column edges, where plane A also scrolls per line. Plausible: Mednafen's
VDP2 applies the cell scroll per plane cell, so the column edges move with
the line scroll, while the Genesis (the host renderer) keeps them fixed
on screen; and plane A's high-priority cells (NBG2) get no column scroll.
Not tested apart.

## An exact-timing SoR2 game build no longer links (EXP-0099)

`GAME=sor2 NATIVES=1 saturn/port/build.sh` with the default `TIMING=exact`
overflows the cold translated code area (for either render), while
`TIMING=transfer`, the configuration every run uses, fits
(`0x00229000-0x002F9800`). When it started (likely EXP-0096's 12,000
budget) is not established.

## The emulated build 26 ticks a frame slower after the take hook (EXP-0098)

The `RENDER=emulated` image of EXP-0098's tree averaged 2,504 ticks a frame
on `air` against EXP-0096's 2,478 (5.2 → 6.1 hitches a minute). Candidates:
the NULL tests of the take and census pointers in the VDP's write and read
paths, the conversion's word readers, or image layout. Not measured apart.

## Reference frames where the mode's VBlank work is skipped (M2.2b)

On `sor2_p2_join.txt`, lag-free `run_mdrt` starts frames 665, 1765 and 1768
with the 68000 still in the `$001A4E` poll and `$FFFC10` already clear, so
the next VBlank handler skips the mode's work (no pad step, no `$FFFC11`
count). The slice SOR2.BIN has no such frame and runs one tick ahead from
each, which fails the join check. Unknown: what holds the 68000 there (a
stall in the handler is likely), and whether the reference or the slice
should change. A scratch catch-up that ignores the poll when the byte is
clear did not remove it.

**Resolved (2026-12-05).** A long display-on stage graphics DMA in the
handler holds the 68000 there (D-107). By Colin's decision the slice now loses
the same ticks by a data rule (D-110), and the join check passes in Mednafen.

## The lost-tick rule's unobserved band (M2.2b)

The rule (D-110) loses a tick after a display-on stage graphics DMA of 5,200
words or more.

- On the two scripts, every display-on DMA was 3,840 words or fewer, or
  5,200 or more. Nothing between 3,841 and 5,199 words was seen.
- With `md_bus.c`'s rates, the reference's limit depends on when the DMA
  starts: about `(126,540 − start mclk) × 102 / 3,420 + 2,025` words, which
  is 4,932–3,710 over the observed starts.
- So a display-on DMA in the band that starts late, for example 4,000 words
  after about 55,000 mclk, would lag on the reference, and the rule would
  miss it. The host native run would show that as a "lost-tick mismatch".

Update 2026-12-08 (INV-004, D-123): on 30 USA routes the only DMA in the band
is 5,184 words (Stage 7 area `$12`, Stage 8's start), and it lags. The
threshold is now 5,184. The rest of this note is the M2.2b-era question.

Unknown: whether any later stage, a one-player route or Duel mode has a
display-on stage DMA of 3,841–5,199 words, or one of 5,200 or more that
starts early enough to fit. Resolve it by running the native run (or
`NR_GFX=1`) on each new route the slice takes.

## The SoR2 slice's Stage 1 clear screen differs from the reference (M2.2b)

At route tick 15230 (2P route, `SOR2_HOLD_LIFE=1`), the slice's held picture
differs from `run_mdrt --lag-free --timing exact --hold-life` in 1,007 of
71,680 pixels: lines near the bottom of the "STAGE 1 CLEAR" screen show
pieces of sprites or tiles where the reference is black. The image before and
after the cheaper-frames work (`c827def`) gives the same picture, so it is
older. `tools/saturn/sor2_slice_picture.sh` cannot show it: its host run has
no `--hold-life`, and without it the route's state already differs at tick 9005. Unknown:
whether it is a renderer error (a VDP1 list or plane not cleared) or the hold
loop's view of the last tick. Resolve it with a picture check that holds life
and a frame-by-frame comparison around 15,200.

**Narrowed (2026-12-05, worker AN, Saturn emulator).** The pieces are in the
VDP1 layer. In the held states at 15230 the two VDP1 framebuffers differ only
in Genesis lines 197–223, where both hold sprite pieces across the full width;
the VDP2 maps the screen can show are equal. The same holds at tick 4260
(lines 197–216; the reference shows the pavement there). Which framebuffer the
held picture shows depends on the frame parity, so two builds whose late
commits differ (main against the "Last three Stage 1 frames" work) show
different pieces: 774 pixels at 15230 and 2,230 at 4260, all inside those
lines. Still unknown: which sprites the slice draws there that the reference
does not show (sprite masking, a sprite limit, or the hold loop).
[Record](../research/m2.2b-sor2-slice.md#last-three-stage-1-frames-2026-12-05-confirmed-saturn-emulator).

**Cause found (2026-12-06, M2.2b review, Saturn emulator).** These are
sprite trails, not wrong sprites. `sat_video_vdp1_at_commit()`
(`src/common/sat_video.c:200-202`, `vdp1_sync_interval_set(-1)`, from
`e636951`) puts Yaul's VDP1 sync in variable mode (TVMR `08` VBE, FBCR `03`).
That mode erases the frame buffer only during VBlank, which reaches about
197 of 224 lines. Lines 197–223 keep earlier frames' sprites throughout
Stage 1 play: at tick 7462, 6,053 pixels differ from the reference, and at
15000, 6,764; lines 0–196 match exactly. The erase area, the end command
and TVMD are right.

**Fixed in Mednafen (2026-12-06).** A polygon over rows 192–223 starts the
list whenever the buffer's previous list reached those rows. The held
pictures at 7462 and 15000 now match the reference in every pixel, and
rule 3's same-frame sprites are kept. The gate now checks pictures during Stage 1
play (`stage1_pictures_match`: ticks 4260, 7462 and 15230, all 0 differ).
On Colin's console it reaches about row 190 (D-155, 2026-12-26), so the
polygon now starts at row 176. Still open: that this is enough there.
[Review](../research/m2.2b-sor2-slice.md#review-2026-12-06-m22b-reopened).

## Two accepted late Stage 1 commits (M2.2b, tracked)

Colin accepted, for now (2026-12-05), that the SoR2 slice commits frames
8992 (152% busy) and 13414 (134%) late. On these whole-plane redraw ticks
the Genesis runs 3.6–6.4 frames long behind a black palette
(`ACCEPTED_LATE_FRAMES` in `tools/decomp/sor2_m22b.py`). Since
2026-12-06 the gate also bounds them: each must stay under two frames busy
(`ACCEPTED_LATE_MAX_FRAMES`). With the bottom-row clear they run 154.8% and
136.8%. Unknown: whether a
Saturn-side path that writes a whole tile map in one loop (about 1.5×
cheaper `$0017D0` rows and renderer events needed, D-112) brings them under
a frame. Revisit with the renderer or `M2.2c` performance work; when they
fit, empty the accepted set.

## The SoR2 slice's halt screen may never start (M2.2b)

On the 2P route image (`SOR2_ROUTE_TICKS=16000`, hold-life) the slice halts
at frame 15,490 (`no pack $10ABD0`). The probe's VBlank-in count stops at
that frame (16,045–16,047 in every run, however long Mednafen ran after
it), although `halt_loop` updates it on every pass. So `halt_loop` likely
never reaches its loop: something before it (`sat_audio_bgm_stop`,
`text_screen` or `sat_video_backdrop`) may wait forever on this path. The
end mark (`SOR2_END_MARK`) is written before those calls for this reason.
Unknown: which call waits, and whether the halt screen ever shows. It does
not change any measured figure. Look at it when the halt screen matters.
**Update 2026-12-09 (M2.3-load step 7):** on an injected pack fault at
frame 1,623 (stock build) the halt screen shows its text, so `halt_loop`
reaches its loop there. The 2P route's frame-15,490 case was not rerun.

## SoR2 column scroll's VDP2 cycle slot on hardware (M2.3-video, 2026-12-09)

Plane A's column scroll reads the NBG0 vertical cell scroll table in VRAM
bank A0's T0 slot, before NBG0's pattern names. Mednafen draws it as
expected (Stage 3's ship within the accepted edge error). Unknown: whether
a real VDP2 accepts that slot order with NBG0–NBG3 all on. Check on the
console at Stage 3's ship.

## SoR2's join stall and pack reads on the console's CD (M2.3-load, 2026-12-09)

In Mednafen the CD-timed join (`sor2_p2_join_max`) stalls one frame for
103 ms while `P_MAX.PAK` finishes, and every read leaves the stream ring +
FIFO ≥ 151,550 B. Mednafen's seek and read timing is not the console's.
Unknown: both figures on the console (bound 1.51 s, floor 64,000 B).
Check in `M2.3-hardware`.

## SoR2's Streamed resume point (M2.3-audio, 2026-12-09)

After `$0002` the stream replays what was heard before the pause: 341
samples (11 ms at 32 kHz) in one Mednafen run, 1,134 (35 ms) in another
at about the same stream time. The program copies from its play estimate
(d5), documented to trail the slots by at most 256 samples plus poll
latency, so d5 trailed by more. Not growing (the later pause replayed
less). Unknown: why d5 trails by up to ~6 timer steps, and the figure on
the console. Harmless after a pause; matters if a later step relies on d5
being within one step.

## SoR2 sound driver paths no route runs (M2.3-audio, 2026-12-09)

The native driver lifts paths no route or the soak reaches: the fade-in
(header +$0C bit 2), the Z80-busy retry before a YM write, the D1 ≠ 0
request path, some PSG volume clamps, and the sample channel's panning
and extended commands. They follow the listing but are unchecked. A
soak that answers `$1FFD` as busy would cover the retry.

## SoR2 live effects: mix level and 12 quiet requests (M2.3-audio, 2026-12-09)

- **Level.** 12 FM effects (`$0423 $0427 $0429 $042C $042E $043D $0446
  $0448 $0449 $0451 $0452 $0454`) peak 4–9 dB above `ymfm`, which clips
  each channel at 9 bits; all effects are about +2.3 dB. Whether to limit
  them, and the effects' level against the stream, is open (Colin's ear).
- **Requests without sound.** In the Stage 1 capture 12 of 80 effect
  requests show no new sound within 80 ms (repeats of `$0420`/`$0421`
  during the same-priority effect, two `$0438` before the stage, two at
  the capture's end). The driver matches the 68000 on them; why they are
  silent is not settled. A capture of the Genesis reference's own effects
  at those ticks would answer it.
- **High WRAM for step 4.** Resolved 2026-12-09: CORE without the Z80
  program in a 328 KiB array leaves 28,624 B (plain slice) against an
  8–19 KB model for steps 4–8 (docs/superpowers/plans/2026-12-09-m2.3-high-wram.md).

## SoR2 Synthesized level (M2.3-audio step 4, 2026-12-09)

Voices: resolved 2026-12-09. They now go out at level 5, the YM2612's
DAC-equals-one-channel balance, and the clip plateau is gone in both modes
(research/m2.3-audio.md, "After close: voice level"). The streams were then raised 4.7 dB; Synthesized is now
about 1 dB louder (median). The rest is left: more would clip `S2_0E`.

## SoR2 VDP1 plot margin in crowded frames (M2.3-verify, 2026-12-10)

**Open (Emulator).** On the whole 2P route (stock cartridge), VDP1 overruns and drops lists:

| Mode | Accepted 2026-12-11 | On the kit `SOR1-M33D` (2026-12-26, D-137) |
| --- | --- | --- |
| Streamed | 5 overruns, 4 dropped lists | 8 and 8 |
| Synthesized | 16 and 16 | 24 and 24 |
| Display Original | 287 and 270 | 299 and 276 |

The day before the kit's changes it was 4, 16 and 163 dropped lists. D-155's clearing polygon, which starts higher, and the new disc reads take the time: with Display Original mostly the polygon, in Streamed both alike (D-137).
With the menu work (2026-12-28, kit `SOR1-M33E`) *SoR2* Streamed drops 10 lists when started from the shelf, on both carts ([figures](../research/m1.3-polish.md)); the likely cause is code placement (Inference).
- **To try once the kit has shown on the console that row 176 leaves no line:** a clearing from row 184, still 7 rows above the line at 191. In the
  emulator the kit's code then drops 7 lists in Streamed (8) and 234 with Display Original (276).

**Accepted by Colin (2026-12-11)** as an open item.
- A drop holds the sprites for one frame and skips one pose. It is
  Saturn-only (the Genesis has no frame buffer).
- Mednafen's cost model explains the time: 16 cycles a command, 12 a
  line, 1 a pixel.
- Tried:
  - Kept: pre-clipping off.
  - Ruled out: an 8-bit frame buffer.
  - Built and reverted: a row-major texture re-layout, because its VDP1
    VRAM writes cost more SH-2 time.

Open:
- whether a console drops more or fewer lists than Mednafen (to check in
  M2.3-hardware; revisit then if it drops more);
- Original mode's cost, from its clip rectangles.

Record: [research/m2.3-sor2-verification.md](../research/m2.3-sor2-verification.md).


## Why the collection disc did not load on the console (EXP-0101, 2026-12-17)

**Partly settled (Hardware, 2026-12-26).** `SOR1-M33`, which has the reset, starts on Colin's Saturn and reads the disc's root directory; it then failed
to read its first file (the next section). No console run compares it with the build that had no reset. What was open before:

The M2.3-hardware kit did not load on Colin's Saturn
with a Satiator, but it boots in Mednafen (US and JP BIOS) and in Emir. The
leading cause (H1) is CD block state left by the BIOS or the Satiator menu:
the collection never reset the CD block, and libyaul's sector read assumes
filter 0 feeds partition 0. In Mednafen, a build that leaves filter 0
routed to partition 1 shows the same black screen, and the reset fixes it.
Other changes made at the same time: the launcher no longer reuses a stale handoff's file
table (`bins[]` is rebuilt from MANIFEST.BIN on every boot) (H3), and
Stack-S is `0x06001E00` (H4). BIOS Backup RAM (H2) is not changed.
- Also open (H6): libyaul fails a command whose reply has a non-zero
  play repeat count in CR1's low nibble, so every read would fail; the
  console's value after the BIOS boot is unknown. (2026-12-26: 0 when the
  root was read, or that read would never have ended. `sat_cd.c` ignores it.) The directory read
  would then never end; `SOR2-M23-TRACE` shows it as grey instead of
  blue.
- No longer worth a run: that kit is overtaken by the kit of `M3.3-hardware`. What would settle it: `SOR2-M23` on the console. If it stays black, boot
  `SOR2-M23-TRACE` and note the back-screen colour (the boot stage).

## Which fault kept the collection from reading a file on the console (EXP-0102, 2026-12-26)

**Open (Hardware: the symptom, and that the rewritten reads cure it).** On Colin's Saturn the first file read, `MANIFEST.BIN`, failed, after the root directory had been read. Several causes are possible, among them
that libyaul sends the next command while the CD block still works on a filter command ([EXP-0102](../research/experiments/EXP-0102/README.md), D-154).
The reads were rewritten against all but a drive that does not deliver the place, and that code reads the disc on the same console (`SOR1-M33B`). Which part of the change cured it is not known.
- Settles with (if it still matters): kits with one part of the change each, on the console.
- A CD block ROM image would let Ymir run the block's own program; there is none here.

## SoR1's own crash on hit type $0A (M3.1b-routes, 2026-12-22)

**Open.** On the cartridge, a player in action `$7C` can make the enemy subroutine
`$017CF2` (10 call sites; seen with a Souther, kind `$55`) jump past its
10-entry table into data
([record](../research/m3.1b-routes.md#findings)). The native game cannot follow
that, so it needs a rule.
- Settles with: a choice when `$017CF2` is ported in `M3.2` (for example, treat
  type `$0A` as another type), recorded as a deviation.

## SoR1's lost ticks (M3.1b-census, 2026-12-22)

**Settled 2026-12-22: Colin chose (A).** The cartridge loses 1 or 2 ticks in a whole game when
its VBlank handler runs longer than a frame (`D-140`). No data rule like
*SoR2*'s predicts them; it would take a cycle count of the sound driver.
- (A) The native game does not lose them, and the parity check takes the
  reference's lost ticks as given (recommended: nobody can feel one tick in an
  hour, and it needs no new exception in `AGENTS.md`).
- (B) A new exception that models the handler's time.
- `M3.2c` carried it out ([record](../research/m3.2c-sor1-campaign-parity.md)): the native logic waits only on
  the frames where the reference lost a tick, and any other difference in ticks fails.

## SoR2's songs start with a small step (M3.1c review, 2026-12-22)

**Settled 2026-12-22: Colin chose to render them again now.** Every *SoR2* stream made for `M2`
starts at the chip's resting level (866 of 32,767, −31.6 dB of full scale) while the Saturn's
output is at zero, and `S2_19` also ends there. Read from the files and the driver; not heard on
the Saturn. All 26 are rendered again without it
([record](../research/m3.1c-sor1-packer.md#songs)).

- The new files are in `local/m23-audio` and `local/m22b-slice/audio`. `bgm_tables.json` has their
  SHA-256, so a disc build refuses a copy of the old ones.
- **Done 2026-12-23:** the 25 looping songs pass in Mednafen on both carts, all 26 files start at zero,
  and the `M2.3-hardware` kit holds them ([record](../research/m2.3-hardware-signoff.md)). Colin has played *SoR2* through with these files (`SOR1-M33B`, 2026-12-26); nobody has listened for the step itself on the console.

## A CD read that never gets its sector (M1.2 review, 2026-12-24)

**Mostly mended (EXP-0102, 2026-12-26):** a file read now gives up after four tries of 5 seconds without a sector, and shows an error. *SoR2*'s pack read under playing music
gives up too. Not seen on the console. Before:

`sat_pak_read` (`src/common/sat_pak.c`) used Yaul's `cd_block_sectors_read`, which waits for sectors with no time limit
([discoveries](discoveries.md)). If the CD block takes the command and then delivers nothing, for example with the lid open,
the launcher or a game would stay on its loading screen and show no message.

- **Not shown:** it comes from reading the code. In Mednafen a damaged sector is still delivered, and the CRC check then stops the load as it should.
- **To settle:** open the lid during a load on the Saturn, when a console run is planned anyway (`M3.3-hardware` at the latest). If it hangs, the limits do not work there.

## *SoR2*'s commits longer than a VBlank (M3.3-video, 2026-12-25)

*SoR1* queued more VDP2 words than a VBlank can take at 16 screen changes a game, so the end of the writing ran into the shown picture; its build now has the display off for that frame
([record](../research/m3.3-video.md)). *SoR2* uses the same queue without that rule, and its loads were not measured.

- **To settle:** count `queue_spill` and the display flag over *SoR2*'s two-player route. If a lit frame is hit, compile the rule for *SoR2* too; that changes `SOR2.BIN`, so not while Colin tests the present kit.

## A save that the BIOS cannot read is replaced (M3.3-user review, 2026-12-25)

`sat_bup_load` starts with the defaults when the read of an existing `SOR_COLL_01` fails, as it does without a record, and the next save then overwrites the record. This is older than `M3.3-user` and the same in every program.

- **Not shown:** it comes from reading the code; no BIOS read error was made.
- **To settle:** decide whether a read error should stop saving for the session. That changes `LAUNCHER.BIN` and `SOR2.BIN`, so not while Colin tests the present kit.

## *SoR2* leaves held notes sounding while it returns to the shelf (M3.3-audio review, 2026-12-25)

`sor2_sat_main.c` stops only the stream when the player returns to the shelf, and its halt screen does no more. In Synthesized the notes held at that moment, and in Streamed a held effect, sound until the
shelf's own sound reset, and on a retry or halt screen for as long as it stays. *SoR1* had the same and now ends them (`sor1_sat_sound_end`).

- **Not shown for *SoR2*:** it comes from reading the code; *SoR1*'s was heard in a recording.
- **To settle:** call the same few writes in *SoR2*. That changes its game code, so not while Colin tests the present kit.

## An option that plays every *SoR2* effect (Colin's idea, 2026-12-26)

The cartridge leaves out about a fifth of its hit sounds (D-156). Four effects at once would fit in Streamed mode and be enough on one route, by a model.
Open: the time it takes in the busiest frames, the level, and whether voices should overlap. [Study](../research/all-sounds-option.md).

## *SoR3*: doors 7 and 8 of 5.0, and section 5.3 behind door 8 (M4.1c-routes, 2026-12-26)

No recorded game of the three cartridges enters doors 7 and 8. In trial runs on the USA cartridge the players stopped before them: at place 1,068 on floor 2, about 1,660 on floor 1 and 804 on floor 0, while the
doors stand at 1,224 and 1,488 on floor 2. The game has the doors, the rooms and a second lift at the right end that answers only at scroll `$6C0`. M4.1a entered 5.3 only by writing the section.
Where the players stop depends on their depth: the place is 844 + depth on floor 2, 580 + depth on floor 0 and about 1,452 + depth on floor 1 (review of round 5, USA). No compare with these numbers was found, so they may come from the map's collision data; not shown.
On floor 0 stands door 9, at 904, behind such a stop too.

- **Not shown:** whether anything opens the way, or whether the right half is left over and cannot be entered.
- **To settle:** find what limits the scroll of 5.0 on each floor (`$FF8880`), and whether any state of the game lifts it. Until then `M4.1e-packs` should keep 5.3's data and `M4.2` its code.

## *SoR3*: can the joins of its songs' loops be heard? (M4.1g-songs, 2026-12-27)

- **Unknown.** Nobody has listened to any of the 25. `S3_12`'s old join failed `audio_gate.py`'s rule on steps because it fell just after a drum and three notes begin; the step was the song's own. The loop now begins 4 frames later (`S3_19`'s 2) and the seams pass at all 50 sampling positions tried ([record](../research/m4.1g-sor3-songs.md), section 3). No join was shown to be a click, the old one neither.
- **To settle:** Colin compares the WAVs that the record names.

## *SoR3*: what the budget rests on and nobody has measured (M4.1e-budget, 2026-12-27)

- **B of C for each 68000 instruction.** The margin rests on the rates of *SoR1* and *SoR2* ([budget](../research/m4.1e-sor3-budget.md), section 6). **To settle:** the gate in the [`M4.2` card](agent_execution_plan.md#m42-enumerate-and-lift-complete-sor3-gameplay).
- **The price of tables in Low WRAM.** Modelled from the cache lines that the 68000's reads would touch: 0.5% of a frame on average, 1.4% at most for the tables themselves. Searching the packs costs more: 3% on average and at most 16% in one frame (a reviewer's count; 21% if the two worst frames were one) with the list of spans in High WRAM, 8 to 13% and up to a whole frame without it, at an assumed 30 cycles a step. The one search measured before `M4.2b-speed` (M1.3, in the emulator) took about 170 cycles, which gives 2% and 10% (14% if the two worst frames were one). These are the game's reads; the sound driver's add 0.1% on average in `Streamed` and 0.3% in `Synthesized`. M2.2c concluded that `g_core_pak` must stay in High WRAM. **Settled for the two prices in Mednafen** (`M4.2b-speed`: 233 cycles a longest search, 49 a line; see below). Open: a console, and the counts on the SH-2.
- **The songs in the music's ring in `Synthesized`.** That nothing else uses the ring in that mode was read in `sat_audio.c`, the loaders, the save code and the launcher, not run; the time of a switch (about 0.4 s and the seek) is modelled. **To settle:** `M4.3-emulator`, with switches both ways, also while a pack is read ahead.
- **Data that no run read:** 67,361 B that are not blank (USA; Japan 56,053, Europe 68,876), outside code, sound, streams, animations and DMA art. **To settle:** `M4.1e-packs` keeps them on the disc; `M4.2` runs whole games against the packs; a verification build stops at a byte that is in no pack, and the shipping build reads it late and counts it (the budget's section 8).
- **Whether a noise loop of 16,384 samples can be heard as one.** It comes round after 2.3 s at 7 kHz. **To settle:** listen to `$4A4` and `$4A3` with both; Colin too, as soon as it can be played (`M4.3` or earlier).
- **Kinds of object that other objects create by a computed number, where no run of any edition met them.** Their art and animations are in no sum, and the packer's check cannot see it. The kinds that a section's own lists name are all in its packs, and since review round 26 those that containers, first actions, the players' characters and the 137 constant writes of a kind bring (since round 27 the tool follows these from kind to kind; the 33 other writes were read by hand). **To settle:** `M4.2` looks for them in the code that it lifts.
- **What a late read costs on a console** (*SoR3*'s shipping build, a byte or stream that no pack has: the budget's section 8). One seek and 13 ms; the seek is allowed 1.0 s and was never measured. Nothing of it is built, and that four slots of 4 KiB and pointers good for three later lookups are enough was only read in *SoR2*'s code. **To settle:** `M4.2`'s host game with no pack at all; the time in `M4.3-emulator` and on the console.
- **Tables that the packs have only as far as a run read them,** with gaps up to 256 B filled by position: those behind each section's root table, scene scripts, texts, fonts and some palette lists (the budget's section 1 names them). Whether a game can reach 5.0's fourth floor, whose lists and streams are packed, is open too. **To settle:** `M4.2` takes each table's extent from the code that it lifts.

## Whether a console's CD block takes the pause that every read now begins with (M3.3-stream, 2026-12-28)

**Settled for one console (Hardware, 2026-12-30): the block takes the pause; on Colin's Saturn the games start and play from `SOR1-M33E`.** Since `M3.3-stream` every play begins with a pause of the drive (`0x11FF`, `0xFFFF`), and a play whose pause is refused fails ([EXP-0103](../research/experiments/EXP-0103/README.md), D-167). All reads go through it: directories,
files, packs, music. The kits that read on Colin's console sent that command only in a try without the filter's range, and no run is known to have needed one. A block that refuses only the pause would read nothing, and no game would
start: in the Host model a whole read then fails after four tries in 2.1 s, `CD read failed: 0 FF00 0041`. There is no sign of such a block; Mednafen's takes the pause.

- **To settle:** the next console kit. If the games start, the block takes it. If not, a photo of the error screen tells. The first number after `cd first` is the step of the program's first CD fault.

At a program's start `sat_hw_init` resets the block's filters until it takes that, then `sat_pak_init` resets them once more (`sat_cd_reset`, step 9 if refused) and reads the disc's root directory, whose play begins with the pause (step 0 if refused).
So (the code; the numbers from the Host model, where the flags after `FF00` may differ from a console's):

| The block | On the screen |
|---|---|
| refuses only the pause | `cd first 0 FF00 0041 at 166`, `cd last 0n ...`, `faults 4` |
| refuses everything from between the two resets on | `cd first 9 FF00 0001 at 0`, `cd last 0n ...`, `faults 12` |
| refuses everything from after the second reset on | `cd first 0 ...` as well, but `faults 10` |
| refuses everything from the program's start on | no error screen: the program never leaves `sat_hw_init` |

The launcher is the first program to read, so its screen is the one to expect. The words around these lines, when the directory cannot be read:

- **launcher** (dark red, text): `SoR Collection - M0 stub shelf`, `DISC PROBLEM: CD directory unreadable`, the three `cd first`, `cd last`, `faults` lines, then the three games with `(absent)`;
- ***SoR1*** (red): `SOR1 CANNOT START`, `/SOR1`, `is not readable.`, then the three lines;
- ***SoR2*** (red): `SOR2 SLICE STOPPED`, `boot failed, step $000001 (0)`, then the three lines. That step is the game's own, not the CD's.

A later failure to load a program shows its first fault as `CD read failed: 0 ...`: on the drawn shelf in one line, and under `Cannot load LAUNCHER.BIN` (dark blue) with the three lines below it. These two name the program's first fault since its start, and the count then has no fixed value.

## What stopped *SoR2*'s music on the console (Colin's clip, 2026-12-27)

With the 4 MiB cartridge the music went off in the first level. What is known fits a drive that fell silent, a play that was refused or ended, and a 68000 that stopped ([EXP-0103](../research/experiments/EXP-0103/README.md)).
One candidate no emulator run can show: the CD block pauses the drive about twice a second when its buffer is full and must start it again by itself. Whether a console's block, or a Satiator, always does is not measured.
It is the best lead: the clip is in the level's first part, about 23 s after the song's play by the timer, and a block that did not go on after its first full buffer would end the music at about 22 s (Inference; the cause stays unproven, and a life lost before would put the clip later).
The play at the song's loop comes at 144 s, so without a lost life it is excluded.

- **To settle:** a kit with `M3.3-stream`. If the music goes off or drops out again, the pause menu's last line tells which: `R` with a step number is the CD, `SOUND CPU STOPPED` the 68000. A photo of it is enough.
- **Open:** a 68000 that stops is shown and not mended. To mend it the sound start would have to run again in play. Do that only if the line is ever seen.
- **Open:** the lid opened in play. By Mednafen's source the disc then gives no data until the block has authenticated it again, which no read of ours asks for: the music stays off, and the next pack read ends in the disc error (Inference, not run).
  The same holds on the shelf, where the menu song keeps the drive in use (`M1.3-polish`): the next START GAME would fail.
  Check 16 of the console kit opens the lid during a load; what the pause line shows after the lid was opened in a level would settle the music's side.

## SDK comparison follow-up

[EXP-0104](../research/experiments/EXP-0104/README.md) leaves final linked size, VDP handoff, console timings and real span dispatch open. Keep the existing budget until measured.

## *SoR3* itself can fault in 3.2 (M4.1e-budget, review rounds 26 and 34)

A reviewer's asked-for run of the USA's 3.2 (Roo and Skate, random input; Host, repeated and traced) faults in the cartridge's own code, frame 2,856, `pc=$00CFE7`.
The object of kind `$92` at `$FFEC80` is taken to state 2 (`$1438A`), whose fields go up to +`$DE`; its slot is `$80` long, so +`$CE` lies in the next slot, which writes there (`$14D6A`), and `$143BA` takes that word as the index of a jump table.
30 further runs of 3.2 did not fault. Open: whether a game played from the start gets there.
- **For `M4.2`:** the lifted C must keep the slots side by side as the cartridge has them, and a fault here in a comparison run is not a fault of the port by itself.

## *SoR3*'s larger image on a console (M4.2a-image, 2026-12-31)

Staging 847,872 B takes 3.6 s in Mednafen, 649,584 B 2.8 s. How long a console or a Satiator takes, and that the switch works there with an image this large, is open: for the first console kit with a real `SOR3.BIN`.
Open too, for `M4.3`: *SoR3* must have stopped its sound driver and its reads before it stages the launcher over its core and section packs ([record](../research/m4.2a-image.md), section 3).

## *SoR3*'s speed gate: what the pass in Mednafen leaves open (M4.2b-speed, 2026-12-31)

`S` is 233 cycles and `L` 49, a pass ([record](../research/m4.2b-speed.md)).

- **To settle by the next console kit:** `S` on a console. If it is 10% slower there (256), `L` may be 51 at most; it was 49.7 in `hwcost`. The bench is ready ([text](../saturn/spanbench/README.md)). If it shows a miss, ask Colin.
- **For the lift:** use the search that was timed, now `src/sor3/game/sor3_data.c` (the bench builds that file, and is the same byte for byte), over one aligned list of 12 B entries. Never `sat_spak_lookup_range`, *SoR2*'s way: in the same bench it took 404 cycles, 381 to 390 inline, a clear miss (two reviewers' runs, not kept). Any other lookup is timed in this bench first and must stay within 258. Where it lies matters a little (a reviewer's runs, round 5 and 6, not kept): four other links gave 232 to 233, five made so that the lookup's code, its variables, its page table and the list fall on the same cache sets gave 231 to 255. Keep the lookup's variables together in one line and off its code's sets (address bits 4 to 9).
- **Open:** how often the game's other code pushes the lookup's 17 lines out of the cache. A search with none of them there costs about 110 cycles more (Modelled); the gate leaves that out by its own definition. The first native slice (`M4.3-emulator`) shows whole frames.

## SoR2's attract demo on the console (M2.3-demo-halt, 2026-12-31)

The demo's start is black for about 3.5 s in Mednafen without the cartridge (1.4 s with it), the original's for 0.27 s.
Unknown: the time on a console's drive, and that the demo plays there at all: the program has had the fault since 2026-12-09.
A second player who joins just while the next section's objects are read, and picks a character who is not loaded, holds the lit picture for one frame: 0.95 s with Skate and 1.25 s with Max in Mednafen without the cartridge (0.2 and 0.3 s with it), at the one moment tried. Picking a character who is not loaded at the continue screen does the same: about 1 s without the cartridge (`jp-pause-select`, frame 7,417). Unknown on a console.
Check with the next kit: launch *SoR2* and touch nothing for two demos; lose a game in Stage 2 or later twice, once waiting for the demo and once starting a new game before the demo comes.

## *SoR2* in Japan: a dead byte stops one comparison (M2.3-jp-throw, 2027-01-01)

`2p-ab-brawl`, then its last third twice more, stops in Japan at tick 151,310: `$FFFC38`, the D7 that a fade saves, is `$02` in the reference and `$18` native (Host; the same before the task). Nothing reads it before it is written again (D-121), so the game is right; which caller's D7 is not modelled is open.

Japan's *SoR2* shows two numbers of a player who presses A on the paused game (`$0078E6`): the enemies he has beaten since his last join or continue and since the character select, each times 100 (Host: two reviewers' runs of the reference; a continue clears the first only). On the Saturn the collection's pause menu hides that, but for the case below. Whether the menu should show the two numbers in the Japanese edition is Colin's to decide.

## *SoR2*: paused without the menu after a time over (M2.3-pause-timeover, 2027-01-01)

A Start during the 121 frames of the time over (`$007986`) opens the collection's pause menu. Resumed before they end, the game's pause flag `$FFFC3F` stays set, because no paused frame runs to clear it; when they end the game is paused with no menu, until another Start; L + R + Start should still return to the shelf (read from the code). Shown by a reviewer in Mednafen with the USA's cartridge, the clock run down in play (Start at tick 21,951 and 21,971; at 22,200 the picture is the host's, PAUSE and no menu), and on the host with Japan's. The original keeps the flag too; only the missing menu is ours.
Unknown: Europe (the code is shared), and whether *SoR1*'s menu, which has its own flag, does it too.

## *SoR3*'s lift: what the queue leaves open (M4.2c-queue, 2026-12-31)

[Record](../research/m4.2-sor3-enumeration.md).

- **Code that no route runs:** 7,576 of the 60,499 instructions, in 530 rows (column `unrun` of the [queue](../research/m4.2-lift-queue.tsv)): 6.0, 7.0, door 8 of 5.3, states of players and enemies. The comparison on the routes says nothing about them. The parity run asks for them all the same, with chosen inputs (`@try`): then the author's reading of the code is the main proof. Open: whether they are right in a whole game; routes that begin in a stage set by hand would show it. Kind `$3E` runs on Japan's routes only, except five rows (`$01C84C`, `$01C8F6`, `$01C9E0`, `$01CB0C`, `$01CB4C`; 156 instructions) that no route ran.
- **No free slot in `$015CCC`** (Japan `$016B1E`). It makes several new objects, and if the search `$022392` finds no free slot among the 13 from `$FFEB80`, its `RTS` takes a saved A0 for the way back: the 68000 would run on in work RAM. No route did that. **To settle:** whether the 13 slots can be full there, and what the C does then: leave without the rest of the objects, or stop loudly in a verification build. **Rule for now** ([guide](m4.2-lifting-guide.md)): the C stops loudly with the place, on the host and on the Saturn. Whether the finished game goes on instead is Colin's to decide.
- **A foe's health can wrap, and the next bar then wipes the picture** (M4.2f-lift1). In state `$1A` a foe loses 1 of its own health at each attack (`$02B610`), also below 0; from -128 it goes to +127, above its maximum. The next bar drawn for it (`$003E62`) counts its empty cells through zero and writes some 65,530 of them over all of the video memory. Seen on the host: `us-1p-axel`, foe `$FFE200` of kind `$20`, first at frame 182,143; afterwards background and text are stripes, still at 184,500, and only partly redrawn at 196,500 (Confirmed, Host). The run held the players' life; without that the player would have lost a life before. **To settle:** whether it can come in normal play (about 130 attacks without the foe being hit). The C counts as the original does; the replay cannot hold that many writes, so this state is left out of the comparison (`@unreplayable`). **Recommended, for Colin to decide:** the C stops at the bar's end.
- **`$022A04` can loop for ever** (M4.2g-lift2, by reading). It gives an object its speeds towards a point. If the way is a whole number of 512 dots in both directions (and not exactly opposite), the original never leaves `$022A4E`–`$022A62`. The C stops there with the place. Not shown by a run, and not known whether the game gets there.
- **Leftover registers without a target** (M4.2g-lift2, by reading). If a foe has no target, `$0219F4` leaves D1, D2, D3 and A2 as any earlier routine left them, and several callers use them without looking at the carry (`$01829C`, `$0159B2`, `$0144C6`, `$014C14`, `$014EB2`, `$0187FA`, `$01892C`, `$01C44C`). The C takes what they held (`sor3_seen_t`), but the caller's author has to know it, and after other lifted C nobody does. **To settle** with each caller: what the original can hold there, or that the result does not matter.
- **Japan's player states `$44` and `$56`** lead to `$00108E` (no code) and `$001296`, `$10000` below what was surely meant; the USA has `$0081CA` for both. No route went there. **To settle:** whether anything in Japan's game sets these states. Until then the C stops there with the place (`SOR3_STOP_JUMP`), as for every missing or false entry ([guide](m4.2-lifting-guide.md)). Six rows of Japan's (391 instructions) hang on a list of states at `$008ECE` that nothing names: probably dead. A head of seven words at `$008EC0`, laid out like the one at `$008BF6`, leads to that list, and nothing names the head either.
- **What Nemesis leaves at `$FFF800`–`$FFF9FF`** (M4.2d-harness). The original builds a stream's code table there; the lifted unpackers do not, for the packs hold no packed bytes. The game keeps counters of its bosses in the same block and reads the table's bytes as one: in at least 9 of the 22 routes `$01A1BA` (Japan `$01AFF0`) counts up from `$030F` (Confirmed, Host). What follows from it for a player is not known, and a comparison of whole states will differ there.
  **To write it as the original does** the packs need each stream's table as the cartridge has it: 226 streams in the USA and Europe, 231 in Japan, 16.8 and 17.3 KB, at most 139 B each. Packed as spans of the places that have the stream (tried on the host, not kept) that is 70 to 92 KB more, by how they are placed (73 to 75 KB in the better trial, to be measured again), in `US.PAK`, `EU.PAK` and `JP.PAK`; the fullest place gets 31 tables, 2.5 KB and their index; every pack still fits its region. The C is about 15 lines, and up to 256 words written a stream (not timed).
  The price is not the bytes: it reopens the finished pack format of `M4.1e`, with its checker, its budget, the file for late reads and the hashes on record. **Decided 2027-01-01 (coordinator): a task of its own, before batch 24.** `$01A156` itself is in batch 77, but 20 rows below it reach the Nemesis unpacker, directly or through others (batches 24, 26, 28, 39, 41, 46, 47, 51, 57, 60, 68 and 75; the first is `$007306`). Advice for it: with the table as one more stream entry at the stream's address + 2, so that the timed list of spans stays as it is.
- **A jump target that neither the graph nor a route knows** is not among those that the parity run asks for (D-172). The C stops there; nothing says so before.
- **Is class `e` reachable in a real game, and is class `b` really dead?** Not proven either way. A fault at an address of class `b` in a comparison run would be the sign.
