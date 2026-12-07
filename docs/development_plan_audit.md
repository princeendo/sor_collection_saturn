# Development plan audit

Audit date: 2026-12-07. Source baseline: `674da34` on `main`. This is a planning
audit, not a new game or hardware acceptance run. [TASKS.md](../TASKS.md) is the
status and dependency index; [agent_execution_plan.md](agent_execution_plan.md)
contains executable contracts. The [master plan](sonic_jam_master_plan.md)
continues to own product requirements and architecture.

## Actual state and completion

The product is a local-input-built Saturn trilogy collection for one or two
players: a navigable shelf, regional launch options, Sound Room, gallery,
persistent scores and stage unlocks, and faithful native games on stock 2 MiB.
Completion requires the complete collection flow on Colin's Saturn with and
without the optional 4 MiB cache, not just lifted routines or a bootable image.
Retail ROMs, firmware and derived media remain local. SoR4, hacks and the slave
software synth are outside the current v1 implementation path.

**Confirmed by current Host inspection/checks:**

- `saturn/disc/Makefile` builds the launcher and SoR1/3 diagnostic stubs;
  `SOR2_SLICE=1` selects the native SoR2 platform. Its source list contains
  native game/render/platform files, not the quarantined 68000 runtime.
  This is source-list inspection, not a fresh link-map certification.
- `src/launcher/main.c` is a text shelf with fixed default editions;
  `src/sor1/`, `src/sor3/`, `tools/pack/pack_sor1.py`,
  `tools/pack/pack_sor3.py` and the planned launcher UI modules are not present.
- `src/sor2/saturn/sor2_sat_main.c::load_packs` loads `CORE_US.PAK`, two
  compile-time player choices and `MENU`, `COMMON`, `STG1`, `OBJ1`, `OBJ2`.
  `sat_pak.h` explicitly leaves the cartridge cache to M2.3. Later-stage
  routines do not by themselves provide a playable campaign.
- `sor2_sat_sound.c::sor2_sound_request` counts and drops nonmusic requests;
  stop and fade share the stop operation. `pack_sor2.py` builds DAC samples,
  not a complete FM/PSG effects library. Synthesized gameplay remains open.
- The catalog identifies six retail payloads enabling seven existing edition
  IDs. `SOR2_JPEU` is one ID; no independent SoR2 Europe ID exists in
  `sat_bup.h`. Packer `find_roms` currently requires SoR2 USA; it cannot build
  from JP/EU alone despite the intended graceful-subset behavior.
- Fresh `callgraph` enumeration reproduces 2,232 entries / 30,381 instruction
  starts. The existing static checker reports 556 ported, 0 stubbed, 1,676
  unported (24.9%), plus stray `$00046A`. Queue regeneration reports 2,112
  game entries, 1,721 observed, 1,115 inner entries, 574 lifted, 32 remaining,
  391 never observed. These are different populations, not conflicting
  measurements of implemented gameplay percentage.

**Recorded evidence, not rerun here:** M0.2/M0.3 establish shared platform and
audio foundation in Mednafen; M2.1a/b establish measured SoR2 packs and audio;
M2.2a establishes route enumeration. The final M2.2b record establishes its
bounded Stage 1 slice, including deaths/game over, with music only and two
specifically accepted late commits. `research/m2.2c-high-wram-fit.md` and
`d08e924` document Colin's adopted 352 KiB CORE / 32 B scratch reduction.
No native trilogy hardware acceptance is inferred from the pre-pivot checks.

**Unresolved:** whole-game reachable coverage; later-route equivalence and
lost-tick behavior; campaign residency and CD scheduling; complete effects
and synthesis; JP/EU behavior and timing; later-title resource fit; final
trilogy disc/manifest capacity; current native hardware behavior.

## Findings and dispositions

Every row distinguishes a confirmed planning defect from an investigation.
Paths and symbols name the evidence to revisit when the source changes.

| ID | Evidence and consequence | Correction and affected tasks |
| --- | --- | --- |
| A01 | **Confirmed:** `verify_coverage.scan_tags` accepts only `@routine`/`@stub`; `sor2_m22c.queue` uses `@inside` ownership and omits unobserved entries and the sound driver. The ledger's 32-left queue cannot establish its 100% gate. | `INV-001`, `M2.2c-coverage` reconcile entry ownership, hardware replacements, false positives and remaining code without granting credit to traps. `M2.3-audio` owns sound closure; `M2.3-verify` checks the combined manifest. |
| A02 | **Confirmed:** `tests/parity/sor2_native_run.sh` still limits its main route to 15,490 ticks; individual parity is not later-stage scene equivalence. `research_log.md` D-118 notes missing mutants, a spec-less `$01D34E`, unsupported `$00F6D0` captures and stale notes. | Separate `M2.2c-lift`, `M2.2c-parity`, `M2.2c-host`. Report unsupported cases and first divergences; require complete integrated routes and unassisted death/continue coverage. |
| A03 | **Confirmed:** fixed `load_packs` above; host native runner opens a fixed multi-pack set without Saturn residency limits, whereas Saturn has 508 KiB stage residency. Missing ending→menu reload was already recorded in M2.2a. | `INV-005`, `M2.3-load`: ordered residency, selection/join/reselection, section loads, ending/attract and optional cache, with shared-drive arbitration. An multi-pack host pass cannot close this task. |
| A04 | **Confirmed:** `sor2_rnd.h` lists column scroll unsupported, shows all sprites and uses NBG2/NBG3 window composition; master §3.2 describes a simpler target. | `M2.3-video` extends the actual renderer, validates Original limits and window/priority behavior, and measures later scenes. Preserve proven Stage 1 behavior instead of replacing it from obsolete path sketches. |
| A05 | **Confirmed gap, feasibility Unknown:** `SFX.PAK` contains DAC only; master §4.1 promises FM/PSG effects too. A request-to-DAC lookup cannot implement every effect. | `INV-003` measures/chooses a complete effects representation within the approved PCM/PSG model; `M2.3-audio` implements effects, fades, priorities, sequencer and mode reset. Do not silently expand banks or select a different synth. |
| A06 | **Confirmed ambiguity:** master §6.1 names a SoR2 EU choice while catalog/save/handoff encode only `SOR2_JPEU`; `video_hz` mixes display/tick language. JP pack mapping is explicitly Unverified in `pack_sor2.py`. | `INV-002` records the exact region/timing/save contract and product questions. `M2.3-region`, `M2.3-user`, `M1.2` wait for it; `REL-001-build` covers missing-ROM combinations, including JP/EU only. |
| A07 | **Confirmed inconsistency:** AGENTS permits Colin's D-107 lost-tick data rule, but the master rule lacked that exception. M2.2b gate permits only two named late frames under a bounded busy limit; broad “locked 60 fps” prose concealed this. | Record the exception and bounded historical gate explicitly. `INV-004`, `M2.2c-host`, `M2.3-verify` test later routes; no general allowance for new late frames or simulated cycles. |
| A08 | **Confirmed:** architecture overview still says 44.1 kHz / `0x48000`; master still estimates trilogy audio below SoR2's recorded size, names nonexistent current files and says P2 readers are unfixed. | Correct current architecture text; label target paths, estimates and historical measurements. `REL-001-build` measures final audio/disc/manifest footprint rather than preserving an invalid aggregate estimate. |
| A09 | **Confirmed:** original M2.3 combines loader, cache, renderer, audio, regions, save/QoL and hardware into one assignment. M1.3 cannot finish synthesis solely from M1.2. | Split M2.3 into owned workstreams and explicit integration/hardware gates; split gallery and sound work. Later-title jukebox integration closes at `REL-001-verify`, avoiding a dependency cycle through M1.3. |
| A10 | **Confirmed:** `sor2_sat_main.c` ignores most intended game save/launch options; BUP stub round trips do not prove high-score/stage progression. `sat_save_t` v1 is already a persistent ABI. | `M2.3-user` binds real game state, pause/return, profiles and stage selection. Preserve v1 data or provide explicit migration; test full/foreign/corrupt records and failed executable switching. |
| A11 | **Confirmed risk:** `SOR2_END_MARK` overwrites internal BUP and build knobs allow held life, scripted input, fault injection and incomplete assets. These are diagnostics, not release defaults. | `REL-001-build` creates a fail-closed release profile and verifies its flags/assets/link inputs. `M2.3-hardware` and later hardware gates require a clean image with no destructive diagnostic marker. |
| A12 | **Confirmed planning gap:** later-title packers/native trees do not exist; the master assumes SoR2 budgets transfer. SoR3 needs multi-edition branches and a Z80 backend. | M3.1/M4.1 begin with bounded resource surveys; M3.2/M4.2 require enumeration and concrete batch plans before bulk lifting. Their gates must cover all named endings, characters and regional differences. |
| A13 | **Confirmed coordination risk:** wave-1/2 history records global-name and file conflicts; multiple locked agent worktrees exist. Shared header/dispatcher changes are semantically coupled even when line merges succeed. | One coordinator reserves files, names and recursive groups; owns headers, dispatch, build and ledger integration; workers return patches against a recorded base. Do not reassign or delete existing worktrees on the assumption they are abandoned. |
| A14 | **Unknown failure behavior:** `known_unknowns.md` records a halt before the visible error loop. Missing packs are expected during development and must produce usable diagnostics. | `M2.3-load` reproduces an injected fault after video/audio start, verifies a visible stopped state and safe return/retry. No claim that the fault screen works based on its existence in source. |

No active milestone was found without a product or enabling purpose. Old
opcode counts, probe timing estimates and archived hybrid experiments remain
history, not additional work orders. The external disassembly comparison is
an optional corroborating lead; permission to download it remains ungranted,
and no current readiness depends on it. The adopted native architecture,
musical loop rule, 32 kHz rate, memory reduction and sound-effects deferral
are preserved.

## Requirement traceability

| Requirement and authority | Current evidence | Remaining owning tasks |
| --- | --- | --- |
| Native binaries, no 68000 fallback; master §1.2 | Makefile source lists; native game/render boundaries; traps remain | `INV-001`, `M2.2c-coverage`, `M2.3-audio`, M3.2, M4.2, `REL-001-build` |
| Stock 2 MiB and optional cache; §3.2 | `sor_game_mem.h`, `footprint.x`, pack checks; cache not implemented | `INV-005`, `M2.3-load`, `M2.3-verify`, M3.1, M4.1, all hardware gates |
| Same-frame input, fidelity and stable presentation; §1.2/§5 | Stage 1 recorded timeline/pictures, two accepted exceptions | `INV-004`, `M2.2c-host`, `M2.3-video`, `M2.3-verify`, M3.3, M4.3 |
| Entire games, two players, death/continue/endings; §5/§8 | Stage 1 native runner plus per-routine specs | `M2.2c-lift`, `M2.2c-parity`, `M2.2c-host`, `M2.3-load`, M3.2, M4.2 |
| Streamed and Synthesized audio; §4 | Measured decoder/stream format, SoR2 BGM; effects absent in slice | `INV-003`, `M2.3-audio`, `M1.3-sound`, M3.3, M4.3 |
| All retail editions and partial local inputs; §6.1 | Six hashes/seven IDs, USA-required SoR2 packer | `INV-002`, `M2.3-region`, M3.1/2, M4.1/2, `REL-001-build` |
| Default 60 Hz and optional 50 Hz timing; §6.1 | `video_hz` field, no settled runtime contract | `INV-002`, `M2.3-user`, M3.3, M4.3, `REL-001-verify` |
| Remapping, back attack, pause/shelf return; §6.2 | Shared `sat_pad` and executable switch | `M2.3-user`, M1.2, M3.3, M4.3 |
| Persistent scores/unlocks and foreign-save safety; §6.3 | BIOS-backed BUP API and v1 payload, stub tests | `M2.3-user`, M1.2, M3.3, M4.3, `REL-001-verify` |
| Shelf, clean-room art, gallery fallback; §7 | Text stub only | M1.1, M1.2, `M1.3-gallery` |
| Jukebox, credits, meters, mode switching; §7 | Track request data, metadata deferred in `bgm_tables.json` | `M1.3-sound`, `M2.3-audio`, M3.3, M4.3, `REL-001-verify` |
| Hardware invariants and usable release; AGENTS, §8 | Historical diagnostics; native hardware unverified | All `*-hardware` tasks, `REL-001-build`, `REL-001-verify` |
| Provenance/local media and post-v1 separation; §1.2/§8 | `references.md`, ignore rules, archived hybrid tree | Every task's common contract; release packaging; STRETCH remains deferred |

## Audit validation and limits

Read all current milestone rows and master-plan sections, README, AGENTS,
architecture overview, research protocol, hardware checklist, active unknowns,
lifting guide, recent history, relevant research closure sections and JSON
records. Inspected shared ABI/loader/audio headers, build source lists, native
scheduler/loader/sound/render interfaces, catalog/packer, enumeration/coverage/
queue logic and parity/native-run/gate commands. Code inspection was targeted;
this is not a line-by-line audit of every lifted routine or all pre-pivot
experiments. No nested AGENTS or local_agent_guidance file was found.

The exact commands and final check results are recorded in the 2026-12-07
planning-audit entry in [research_log.md](../research_log.md). Static coverage
failure is an observed baseline, not a regression introduced by these docs.
Routine replay suites, new Saturn builds, emulator runs and console runs were
not repeated: they are unnecessary to establish these planning gaps and do
not fit a documentation-only acceptance claim. Existing research evidence
retains its original candidate, route, date and verification tier.
