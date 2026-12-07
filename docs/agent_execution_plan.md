# Agent execution plan

This plan turns the approved native Saturn architecture into assignable work.
[TASKS.md](../TASKS.md) owns IDs, statuses, hard dependencies and readiness;
the [master plan](sonic_jam_master_plan.md) owns product behavior, budgets and
accepted decisions. The [audit](development_plan_audit.md) records the evidence
and requirement mapping behind these task boundaries. All new paths and
interfaces below are proposals unless explicitly identified as existing.

## Common execution contract

These clauses apply to every task card, including investigations. Cards add
task-specific scope, validation and stop conditions without duplicating them.

- Before assignment, record the source commit, active owners and file claims.
  The 2026-12-07 baseline is `674da34`; do not overwrite useful work already on
  `m22c-f1-wip`, `m22c-f2-wip` or locked agent worktrees. Read their status with
  the coordinating agent before reassigning entries. This audit launches none.
- Status meanings: **Ready** has all hard dependencies complete and no missing
  decision/input; **In progress** retains its current owner; **Blocked** names
  unfinished prerequisites in TASKS; **Planning gate** permits only the
  investigation/decomposition described, not speculative implementation;
  **Ready for sign-off** requires Colin's console run; **Done** cites evidence
  for the stated scope. A parent milestone is a roll-up, not a second job.
- Every result records inputs/hashes, tool and source revisions, exact command,
  expected/observed result, label and tier from [research_protocol.md](research_protocol.md),
  unsupported/skipped cases, remaining uncertainty and reproduction paths.
  Add small evidence to the existing milestone record, or proposed
  `research/<task-id>.md`; raw/generated files belong under a unique ignored
  `build/<task-id>/<run>` or `local/` path. Update TASKS/research log at integration;
  discoveries and unknowns follow the evidence. Never rewrite old results as
  results for a newer candidate.
- Scope excludes interpreter/AOT shipping, new multi-frame queues, ROM/BIOS or
  extracted media in git, sibling edits, and unapproved architecture changes.
  Preserve D-107/D-110 as a data rule, the musical loop decision, 32 kHz audio,
  the SCSP backend and the adopted SoR2 memory sizes. A changed budget or
  product contract requires a concrete replanning decision, not a weakened gate.
- Readiness is transitive through the TASKS dependency graph. Each card's
  prerequisites below explain those edges. If a prerequisite fails, leave
  dependent work blocked, preserve the last passing revision and report the
  first divergent input. Do not convert an unsupported case into a pass.
- For implementation: use the existing guide and the applicable checks below;
  rerun impacted negative cases and integration gates on the merged candidate.
  Unit tests alone cannot close game, audio, frame-pacing or hardware clauses.
  Keep scripts/inputs/versioned metadata needed to reproduce the result; remove
  large transient traces/captures after retaining small evidence.
- No commit or push is authorized for this audit. Later execution follows its
  own authorization and AGENTS. Local planning edits do not close product gates.

## Validation procedures

Commands marked **inspected** have verified syntax in source but were not run
as acceptance checks in this audit. Future procedures are explicitly marked
**proposed**; the implementing task must provide a working command and failure
case before claiming closure. Do not paste placeholders as runnable commands.

| Ref | Command or procedure | Expected result and limits |
| --- | --- | --- |
| V1 | `UV_NO_SYNC=1 ./invenv.sh pytest -q` | **Run:** 498 pass on the audit baseline; synthetic host coverage, not retail acceptance. No dependency installation. README also specifies ruff check, ruff format check and mypy; those were not rerun for this prose-only change. |
| V2 | `./invenv.sh python -m tools.decomp.callgraph local/inputs/streets-of-rage-2-usa.md build/m22c/plan-audit-manifest.json` | **Run:** 2,232 entries / 30,381 instructions. Creates only local analysis output. |
| V3 | `./invenv.sh python -m tools.decomp.verify_coverage static build/m22c/plan-audit-manifest.json` | **Run:** currently fails; 556 ported, 1,676 unported. After coverage repair, every reachable entry has verified ownership or a justified hardware replacement; no trap earns credit. |
| V4 | `./invenv.sh python -m tools.decomp.sor2_m22c queue build/m22c/scope build/m22c/plan-audit-queue.tsv` | **Run:** 574 lifted / 32 left / 391 never observed using existing route evidence. Rebuild that evidence with **inspected** `tools/decomp/sor2_m22c.sh OUT_DIR` when its input/reference revision changes. OUT_DIR is a placeholder. |
| V5 | `ENTRIES="01D34E" tests/parity/sor2_parity.sh build/m22c/parity-01D34E` | **Inspected**, example assignment only. Use the assigned hex entry list; ASan/UBSan replay and meaningful rejected mutants, zero unexplained differences. Supply `ROM` and `CORE` for a worktree; existing cached captures must match their input/tool key. Missing spec is a failure to close, not success. |
| V6 | `tests/parity/sor2_native_run.sh build/m22c/native-regression` | **Inspected:** current Stage 1/join/nohold regression must end `native run: PASS`. It is not a full-campaign gate; M2.2c-host extends it and records new commands. Host runner's simultaneously resident multi-pack access does not prove Saturn residency. |
| V7 | `./invenv.sh python -m tools.pack.rom_catalog` | **Run:** six matched payloads/seven existing edition IDs. Unknown images grant no edition; catalog presence does not certify native implementation. |
| V8 | `SOR2_PACKS=1 AUDIO_DIR=/absolute/audio-root saturn/disc/build_collection.sh LABEL` | **Inspected template**, requires local packs/streams and pinned Yaul image; replace both placeholders. Produces stub SoR2 unless `SOR2_SLICE=1`. The slice validates only `SLICE_TRACKS`; a release profile must explicitly require the complete table. No `PACK_ALLOW_FAIL`. Inspect `footprint.txt`, maps and hashes; `__end <= 0x060F8000`, image <= 400 KiB, actual heap and stack use within their regions. |
| V9 | `tools/saturn/sor2_slice_run.sh BUILD_DIR RUN_DIR [SECONDS]`; `python -m tools.decomp.sor2_m22b gate --help` through `./invenv.sh` | **Inspected templates:** existing runner is stock/no-cart, sound-off timing, and replaces RUN_DIR; use a new isolated path. Its end-marker image is emulator-only. Gate needs candidate, parity/native reports, route summary and both picture sets; missing evidence leaves it open. New campaign/cart/audio procedures are work to implement, not options this runner already supports. |
| V10 | Muted CD-timed audio/video and fault runs | **Proposed extensions:** build from one candidate; isolated quiet profile per run, `-ss.dbg_cem full`, `-sound.volume 0` on every unattended launch; sound enabled for audio capture. Use both cart modes, no unthrottled run for host-wall-clock/audio judgments. Check §8 seams, starves, late commits, plots, latency, unsupported graphics and region guards. Record complete sample bounds, not only a ring-buffer tail. |
| V11 | Hardware checkpoint | **Proposed native checkpoint:** [hardware_acceptance.md](hardware_acceptance.md), candidate hashes, retail inputs, console/video/medium/cart and two pads; both audio modes, heavy scenes, errors, real save and power cycle. Preserve foreign saves. No `SOR2_END_MARK`, BUP seeding, fault flags, held-life or scripted-pad flags. Only Colin supplies Saturn-hardware sign-off. |

## Investigations

### INV-001 Reconcile routine coverage

**Purpose:** make the no-fallback requirement measurable before closing M2.2c.
Ready after M2.2b. Inputs: V2/V4, `verify_coverage.py`,
`sor2_m22b.py::inner_entries`, `inside_entries`, `lifted_entries`,
`sor2_m22c.py::queue`, all `sor2_outside_slice` call sites and parity adapters.

Smallest useful inspection: join the manifest, route starts, `@routine`,
`@inside`, boundary entries and trap targets by cartridge PC. Start with
`$00046A`, one inner entry, one dispatch-only target, one sound boundary and
one never-observed pointer candidate; then account for the entire finite set.
Competing explanations are valid shared-code ownership, scanner false positive,
hardware replacement and real missing code. Record counts and per-entry reasons
in proposed `research/m2.2c-coverage.tsv`, with owner symbol and evidence.

Success: every category has an enforceable rule and synthetic rejection case
(missing owner, duplicate/conflicting ownership, trap credited, missing target).
Failure: reachable code has no implementation; enqueue it. Inconclusive:
reachability cannot be established; retain it as unresolved, never remove it
merely because routes missed it. Stop after one classification pass; produce a
finite unresolved list and concrete follow-up batches. `M2.2c-coverage` is
blocked on this result; routine parity and launcher assets can proceed.

### INV-002 Settle edition and timing contracts

**Purpose:** prevent incompatible launcher, save and port implementations.
Ready after M0.3. Read `sat_bup.h`, `boot_handoff.h`, `sat_manifest.h`,
`rom_catalog.py`, `pack_sor2.py::map_ranges`, §6.1 and the retail region reads.
Inspect the six known payloads and existing ABI first; no new runtime code.

Produce an edition→source→region→timing→save-key table and a proposed versioned
ABI delta. Separate source identity from selectable locale and tick pacing.
Exact questions for Colin if the current decisions do not settle them:
**Does SoR2 JP/EU expose separate Japan and Europe choices, and do their scores
and stage unlocks share a save key? Does the optional 50 Hz setting mean PAL
video output or 50 game ticks under 60 Hz output, and how does audio follow it?**
Default 60 Hz, availability of the timing option and retail support are fixed.

Success: unambiguous behavior and backward-compatible v1 handling, with all
field/CRC/size consumers listed. Failure: fields or storage do not fit; propose
a versioned change and migration before any writer changes. Inconclusive:
product intent remains ambiguous; record the exact question and block only
dependent work. Bound the study to these contracts and the known releases;
no general save-system redesign. Blocks M1.2, M2.3-user/region; lifting,
gallery asset packing and audio study remain independent.

### INV-003 Determine complete Streamed effects representation

**Purpose:** close the DAC-only gap without exceeding SCSP RAM or dropping
FM/PSG effects. Ready after M2.1b. Inputs: `sor2_dac.py`, `sfx_pak.py`,
`sor2_sat_sound.c`, `sat_audio_layout.h`, the retained sound sequencer,
`bgm_tables.json` and verified USA cartridge.

Smallest experiment: enumerate all nonmusic requests from driver tables;
classify DAC/FM/PSG/mixed/stop/fade, then render or trace one request from each
class including overlapping/prioritized requests. Compare pre-rendered PCM
effects plus existing PSG playback against the required live sequencing.
Measure sector/bank bytes, slots and command-state needs; no guessed full-bank
fit. Record request mapping and the unresolved finite set in proposed
`research/m2.3-streamed-effects.md`.

Success: complete representation fits approved regions and preserves source
priority/ducking/duration, with replay/capture checks. Failure: bank or slot
budget fails, or live FM semantics cannot be represented faithfully; stop and
bring a measured choice to Colin before changing the audio architecture.
Inconclusive: loop/effect termination or priority is unknown; isolate the
request and block its implementation. Stop after the request census and class
probes, not an open-ended listening campaign. Blocks M2.3-audio; game lifting,
coverage and launcher art proceed.

### INV-004 Test the lost-tick rule beyond Stage 1

**Purpose:** test D-110's applicability before attributing campaign divergence
to newly lifted logic. Ready after M2.2a/M2.2b. Use the existing whole-game 1P,
2P, Duel/options/continue routes and reference DMA observations; inspect
`tests/parity/sor2_native_run.c`'s `NR_GFX` instrumentation and §known_unknowns
“unobserved band.” The competing explanations are an adequate data predicate,
a later DMA in its unobserved band, and a route/harness alignment defect.

Collect display flag, DMA word count, reference lost tick and game context for
each relevant event. Stop after those finite routes and the first counterexample
if any; do not tune a threshold to make the test pass. Success: the predicate
matches observed source events; still require integrated replay in M2.2c-host.
Failure: isolate the first counterexample and propose a data rule consistent
with the no-cycle guardrail. Inconclusive: missing event/order evidence; improve
the host probe before lifting dependent behavior. Record in the existing
M2.2b record/known unknown and proposed M2.2c campaign record. Blocks host
campaign closure, not independent leaf lifts. JP/EU repeats in M2.3-region.

### INV-005 Specify residency and shared-drive ownership

**Purpose:** remove the fixed Stage 1 loader limitation without hiding stalls.
Ready after M2.2a. Inputs: `sor2_layout.json`, pack reports, route LZ/art/data
accesses, `load_packs`, `sor2_data.c`, `sat_pak.c`, `sat_audio.c` and M2.2a's
ending→menu finding. Build an ordered table of mode/stage/section/character
transitions and required packs; count simultaneous bytes in whole sectors.

Compare prefetch-before-transition with demand load using the real stream
buffer bounds and player/section sizes. Specify one owner of CD commands,
when pack pointers cease to be valid, and when the source permits a transition
pause. Multi-pack host lookup is not an experiment in residency. First inspect
the finite recorded routes; use one bounded CD-timed contention probe only if
the existing evidence cannot answer the next scheduling decision.

Deliver proposed `research/m2.3-residency.md` with transition table, pack/cache
API contract and a Player 2 join/Stage 8 test recipe. Success: every observed
access has a resident owner within budgets and a testable refill schedule.
Failure: live-play demand cannot fit timing/RAM; replan scheduling or pack
partitioning without adding display latency or requiring the cart. Inconclusive:
CD timing absent; M2.3-load must measure before claiming feasibility. Stop at
the finite transition inventory and first scheduling blocker. Blocks M2.3-load;
renderer and audio studies proceed against existing interfaces.

## SoR2 task contracts

### M2.2c-lift Complete observed gameplay routines

**Purpose/scope:** finish the 32-entry baseline queue, retaining existing draft
work. In progress after M2.2b; coordinator must establish ownership before
another worker starts. Deliver native handlers plus parity adapters and required
dispatcher patches under `src/sor2/game/` and `tests/parity/sor2/`. Excludes
sound-driver lifting, unobserved-code classification and Saturn campaign loading.

Use [m2.2b-lifting-guide.md](m2.2b-lifting-guide.md) and V4; regenerate after
integration. Treat the group-13 recursive entries as one assignment; reserve
shared tails and global names. Held `$01323A` reads an unset A3: establish its
caller data contract before implementing, rather than reconstructing a CPU
register file. Other held chains retain their recorded reasons until resolved.

Acceptance: every assigned entry is natively dispatched, V5 passes with relevant
return values/device writes and rejected mutants, V4 has no unimplemented
observed gameplay entries, V6 remains passing. Integrator records link `__end`
after batches. Unsupported captures, an unresolved caller value or footprint
overflow block the affected chain. Queue exhaustion does not close M2.2c.

### M2.2c-parity Close sound-request replay evidence gaps

**Purpose/scope:** D-118 verification follow-through. Ready after M2.2b, but
reserve entries against active lifting work. Own parity specs only; route or
harness changes go through the coordinator. Read D-118 and the 2026-12-07 log.
Add discriminating mutants for newly replayed sound-request branches, correct
the 84 stale notes, provide `$01D34E`'s missing spec and exercise the kind-$14
pair-removal A2 continuation. Resolve or explicitly isolate `$00F6D0` waits.

Acceptance: changed specs pass V5 on the integrated revision, each meaningful
new branch has a capture/sweep and rejected mutant, no unexplained skip is
counted as equivalence. Record counts per entry rather than adding historical
totals. If a real logic mismatch appears, hand it to that source-file owner;
rerun only after the fix. Excludes changing audio behavior merely to make
parity pass. M2.2c-host waits for this task.

### M2.2c-coverage Close reachable gameplay ownership

**Purpose:** enforce the gameplay part of §5.2. Blocked by INV-001's classification
and M2.2c-lift's implementations. Own `tools/decomp/verify_coverage.py`, its
synthetic tests and the coverage ledger; the coordinator owns resulting source
tags/dispatcher changes. Implement the agreed entry/inner-owner/boundary model,
triage all never-observed candidates, and create/lift finite batches for real
unimplemented gameplay. A new large batch requires an updated assignment list
before execution; it cannot disappear behind `sor2_outside_slice`.

Acceptance: every gameplay entry has a justified disposition, dynamic route
starts and indirect targets resolve, stale/duplicate/stray tags are rejected
or explicitly reconciled, and synthetic broken ownership fails. V3 must no
longer confuse shared bodies with missing functions. Preserve raw totals and
reasons; no unsupported numerical “100%” by reducing the denominator. Sound
entries may be explicitly assigned to M2.3-audio, not marked implemented by
this task. Full-title closure waits for them. New reachable targets reopen the
classification; no route observation alone proves unreachability.

### M2.2c-host Verify integrated campaign logic

**Purpose:** establish real composition of the lifted game. Blocked by the
three preceding tasks and INV-004. Own `tests/parity/sor2_native_run.c/.sh`,
route fixtures and campaign report. Extend V6 from Stage 1 to the existing
whole-game 1P/2P routes, Duel/options/continue, endings and return to title;
include normal-health paths and both character pairs rather than only held-life
completion routes. Retain per-tick device/WRAM/returned-state comparisons and
negative cases. Record any deliberately excluded sound-owned state explicitly.

Acceptance: zero unexplained state/port-write/lost-tick differences, no reachable
gameplay trap, each route's intended outcome reached, negative mutations fail,
V1/V5 regressions pass. Full source coverage still requires M2.3-audio/region.
Multi-pack host behavior is permitted here but cannot close M2.3-load. First
divergence determines the next single hypothesis; preserve its input and stop
that route. M2.2c closes only when this card and its hard prerequisites pass.

### M2.3-load Implement campaign residency and optional cache

**Purpose:** play from selection through ending on real stock memory. Blocked
by M2.2c and INV-005. Own `src/common/sat_pak.c/.h` and proposed loader modules
under `src/sor2/saturn/`; integrator owns edits to `sor2_sat_main.c` and
`sor2_data.c` shared contracts. Implement the agreed CD owner/prefetch contract,
invalidate old pack indices before reuse, load chosen players rather than
compile-time defaults, replace section/stage/menu/ending packs in order, and
cache packs only when a 4 MiB cart is detected. Excludes changing combat or
enlarging stock memory budgets.

Acceptance: transition table replays with all lookups resident and guarded;
P2 join/reselection and Stage 8 loads have zero BGM starves, no unexplained
live-play delay, same game outcomes on both carts; full ending→menu→new game
works. Record actual CD time, refill minimum and cache reads. Inject missing,
corrupt and oversize packs after sound/video start: visible fault, stopped
gameplay, safe return/retry without stale stage pointers or BUP damage. Use
V8/V10 and new synthetic residency tests. Failed timing/space measurement
returns to INV-005, not a multi-frame queue. Reproduce the open halt-screen
failure before choosing its fix.

### M2.3-video Complete campaign display modes

**Purpose:** faithful full-game graphics and presentation. Blocked by M2.2c;
own `src/sor2/render/` and renderer fixtures. Start from `sor2_rnd`, `sor2_draw`
and `sor2_vdp_port`, not the proposed `sor2_render.c` sketch. Shared
`sat_video.c` patches go to the platform integrator. Add required column scroll,
Original sprite limits and unimplemented observed modes; retain atomic commits,
bottom-row clear and window/priority composition. No blanket rewrite from the
pre-pivot renderer and no queue that delays output.

Acceptance: paired pictures for each observed display mode, heavy stages,
transitions, HUD and sprite overlap; expected Original culling verified against
the same source configuration, Smooth differences explained; no unexplained
unsupported count, buffer race or stale sprite trail. V10 records full-frame
cost including VDP1 plot and commit, not only conversion time. Retest the two
accepted Stage 1 late frames and empty their exception set if fixed. New misses
or new unsupported retail modes require a scoped plan correction, not broader
exceptions. Console bottom-row erase remains a hardware gate.

### M2.3-audio Integrate complete effects and both audio modes

**Purpose:** satisfy §4 and close sound ownership. Blocked by M2.2c and INV-003.
Own `sor2_sat_sound.c`, proposed native sound modules, audio pack/request data,
`sat_audio.c`, `scsp_drv68k.py` and `src/audio/ym_scsp.c`; serialize shared-driver
changes with loader integration. Refactor retained `tools/host_ref/sor2_lifted_seed/`
sound code into native interfaces, never link its CPU scaffolding. Keep the
SCSP backend selected in §4.2; slave software synthesis is excluded.

Deliver all nonmusic requests including FM/PSG effects, voices, priority,
ducking, pause/fade/stop semantics and native sequencing. The launcher must be
able to call a game-neutral audition interface without linking the entire game
state tree; propose/measure that interface before M1.3-sound integration.

Acceptance: every sound manifest entry/request has verified native ownership
or a tested hardware replacement; source event ordering and representative
overlaps match; all current BGM table entries exist and pass layout checks;
§8 seams, SFX audible-event/channel checks, zero starves and full mode-reset
handshake/bank checks pass V10. Explain the recorded left/right stop mismatch.
Measure gameplay with real SFX cost in both modes and prove launcher footprint
fits. A bank overflow or unrepresentable effect returns to INV-003; missing
requests, stale slots or source state dependence block closure.

### M2.3-region Verify and implement JP and Europe behavior

**Purpose:** fulfill retail edition fidelity. Blocked by M2.2c and INV-002.
Own edition-specific game logic/data mapping and `pack_sor2.py` regional
extraction, with changes to shared format fields owned by the coordinator.
`CORE_JP.PAK` is a candidate mapping, not proof that USA code/art is sufficient.
Compare code targets, strings/fonts, title, enemy names/cigar art, data reads,
sound and region behavior against the exact JP/EU payload and mode.

Deliver only proven shared assets/code, explicit deltas for everything else,
and source-specific manifests/routes. Acceptance: regional boot and complete
campaign/state/picture/audio checks, normal-health and 2P interaction, zero
missing pack/target, correct default 60 Hz and the INV-002 timing contract.
Use V2/V3/V5/V6 adapted explicitly for that release, not USA addresses under
a different filename. If code relocation invalidates the current address map,
stop and enumerate it; do not silently translate through nearest anchors.
JP/EU-only local builds are completed with REL-001-build.

### M2.3-user Bind controls and persistent player progress

**Purpose:** make launch options and return/save behavior real. Blocked by
M2.2c and INV-002. Own proposed SoR2 save/options adapter and `sat_pad` changes;
integrator owns scheduler/handoff/BUP API edits. Map high scores and highest
stage by edition/character to `sat_save_t`; implement unlocked start-stage,
per-port remap/Classic/QoL, enhanced pause return and held L+R+Start. Respect
master §6.2's existing hold duration and the chosen 50 Hz semantics.

Acceptance: two independent pads, back attack without unintended jumps,
mapped buttons preserved across cold boot; all launch choices affect gameplay;
locked stages remain locked and real progress unlocks them. High scores round
trip at game over and return. Missing/full/foreign/corrupt/future-version save
and failed write are handled visibly without destroying another game's data.
If the ABI changes, v1 migration is tested and unknown future data is not
silently overwritten. Failed launcher CRC after save never resumes the game.
Use V1's pad tests, V10 fault/switch procedures and V11 power cycle. UI schema
changes return to INV-002; do not invent a new save key locally.

### M2.3-verify Integrate and accept the full SoR2 candidate

**Purpose:** establish the combined user outcome after all five M2.3 workstreams.
Blocked until load/video/audio/region/user cards pass. One integrator owns
`saturn/disc/Makefile`, `build_collection.sh`, scheduler wiring, shared headers,
gate tools and final evidence. Resolve API/ownership changes before measuring;
rerun regressions on the merged candidate, not a collection of branch reports.

Acceptance: full coverage dispositions including sound and regions; strict
complete-asset build; stock and 4 MiB, each edition, both audio modes, Smooth
and Original, 1P/2P campaign/heavy scenes/normal-health death/continue/endings,
mid-stage join, section loads, scores/unlocks and clean shelf return/relaunch.
Use V1/V3/V5/V6/V8/V10. Frame/plot/latency/audio/heap/stack/region guards pass
together. Include total elapsed frames and any log overflows: a last-2,048-frame
ring or first-64-heavy-event list cannot silently certify an entire campaign.
The two historical Stage 1 exceptions are not blanket later-stage allowances.
Produce a clean Satiator candidate plus checklist/hashes for M2.3-hardware.

### M2.3-hardware Obtain native SoR2 console acceptance

**Purpose:** Console Sign-Off #1. Blocked by M2.3-verify; then agent may mark
Ready for sign-off only. Colin runs V11, including input-to-visible response,
bottom-row erase, audio decode/loop/load contention, full campaign and
save/return on stock and 4 MiB. Record the actual loading medium; a Satiator
result does not assert a physical CD drive result. Failure returns to the
owning implementation task and invalidates only the affected candidate;
hardware sign-off is tied to hashes. M2.3 rolls up this result.

## Launcher task contracts

### M1.1 Pack clean room launcher art and local overrides

**Purpose:** supply the shelf/gallery without requiring scanned media. Ready:
M0.3 provides the platform and M2.2b satisfies the approved native-slice entry
gate. Own `assets/launcher/` and proposed `tools/pack/pack_gallery.py` with
synthetic fixtures. Create clean-room covers/font/icons, edition→game→default
override resolution and bounded tiled RGB1555 pages. Use §7 transparency rules;
store local copyrighted overrides only under `local/art/` and generated packs
under build. No shelf code or new edition-ID allocation in this task.

Agree gallery indexing, dimensions, tile/page bounds and metadata consumption
with the future UI owner before coding. Acceptance: empty art directories still
produce usable defaults; valid edition/game overrides win in the specified
order; malformed/oversize input gives a clear build error; pixel conversion,
alpha/dark outlines and indexing have synthetic checks. Decode the generated
pack in a small preview or diagnostic to verify orientation and readability at
320×224. Record worst-case resident/VRAM sizes. V1 plus a proposed packer CLI
and fixture test are deliverables, not existing commands. If pages do not fit,
use bounded tiling/loading within §3.2 rather than a larger baseline.

### M1.2 Implement shelf and launch options

**Purpose:** navigable collection entry with meaningful choices. Blocked by
M1.1's asset contract and INV-002's edition/save/timing contract. Own
`src/launcher/main.c` and proposed `ui_shelf.c`; shared manifest/BUP/handoff
patches are integrated by the coordinator. Implement shelf interpolation,
edition art swaps, availability, option card, remapper, scores and unlocked
stage selection. Consume the manifest extension rather than the stub's fixed
USA list. A present cartridge is not enough to advertise an unimplemented
game; development builds must identify unavailable capabilities honestly.

Acceptance: both pads navigate; correct choices survive launch/return/reboot;
unavailable editions cannot launch; bad/missing manifest and BIN show a usable
error, failed CRC leaves the shelf intact. Stage unlock and game-specific
options are exercised end to end when M2.3-user arrives (final confirmation
in REL-001-verify). V8/V10 verify measured 60 Hz presentation and the existing
M1 <=1,500 FRT/128 ticks work budget, including animation/input/art changes;
record heap/VRAM/stack peaks. Excludes jukebox/gallery implementation. Pending
product decisions keep the corresponding card behavior blocked.

### M1.3-gallery Implement the gallery experience

**Purpose:** make supplied scans and built-in fallback usable. Blocked by M1.2
for navigation and M1.1 transitively for packs. Own proposed `ui_gallery.c`
and gallery-specific tests; shelf navigation changes go to the UI owner.
Implement indexed page load, pan, zoom, page turn and return with bounded
memory. Excludes audio/backend changes and fetching copyrighted images.

Acceptance: no-art fallback, one/multiple pages, maximum supported page,
first/last-page boundaries, corrupt/missing optional file, repeated zoom/pan
and return all work without leaks or clobbering the executable staging region.
Pictures at 320×224 and V10 frame/heap/VRAM checks meet M1's gate. A large
scan is paged or rejected predictably; it cannot crash a stock console.

### M1.3-sound Implement the SoR2 Sound Room

**Purpose:** usable audition with metadata and mode switching. Blocked by
M1.2 and M2.3-audio's measured audition interface. Own proposed `ui_jukebox.c`
and titles/composer metadata in `tools/pack/bgm_tables.json`; cooperate with
the audio owner on shared API changes. Implement available-track list, SFX
audition, loop counter, meters and Y mode toggle. Metadata needs a provenance
entry; do not invent track names/credits. Missing title/composer evidence is
an explicit metadata gap to close before release.

Acceptance: every built SoR2 track/effect selectable; counter/meters follow
playback; next/previous/stop/mode change/return leave no stale slots or streams;
full reset and §8 seamless tests pass; launcher link/heap/frame budgets hold
with the sequencer linked. Use V8/V10; test a missing stream and input during
a mode switch. M1.3 closes on gallery plus SoR2 sound capability. SoR1/3
audition providers and their metadata arrive in M3.3/M4.3 and are mandatory
in REL-001-verify; this staged scope prevents circular dependencies.

## Later title planning gates

The following objectives are deliberately not implementation-ready today.
Their prerequisites preserve the accepted M2→M3→M4 sequence. A gate owner
produces concrete files/interfaces/batches from the new title's measured
evidence before bulk work starts. Common exclusions, evidence, rollback and
validation rules above apply. SoR2 byte counts are not accepted measurements
for another title. Proposed paths below are not present implementations.

### M3.1 Measure and build SoR1 packs

**Purpose:** make the World cartridge's USA/Japan content fit stock memory.
Blocked by M2.3's proven platform, audio and hardware result. Initial planning
gate: inventory Nemesis/art/maps/PCM and music commands using the verified
World payload and read-only host reference. Measure all players/stages, core,
SFX, streams and optional cache, counting resident combinations and sectors;
enumerate region-dependent data/title/narration. Inspect the existing
`tools/z80/sor1_dac.py` and its tests as a lead, not a complete packer.

Smallest bounded investigation is one format specimen and a complete table/size
census; success freezes layout and permits proposed `tools/pack/pack_sor1.py`;
failure over budget prompts measured repartitioning; unknown format/extent
blocks that asset and gets an explicit follow-up. Stop before rendering a
whole library on an unverified format. Deliver extraction/provenance metadata,
pack builder and request table, exact commands, guards and failure fixtures.
Acceptance: source decoder/output matches, all reads resolve and fit on stock,
all tracks pass §4/§8, over-budget/corrupt packs rejected. V1/V8/V10 adapted
with explicit new title support; existing SoR2-only switches are not commands
for SoR1. Excludes gameplay lifting and new audio architecture.

### M3.2 Enumerate and lift complete SoR1 gameplay

**Purpose:** source-equivalent native SoR1. Blocked by M3.1 data/format contracts.
First deliver per-region reachability/ownership manifest, full-game 1P/2P
reference routes, data-read inventory and parity harness using INV-001's
resolved model. Partition proposed `src/sor1/game/` into callee-first batches
with exact file ownership and separate integrated host acceptance. Register
those child IDs in TASKS before lifting; this card is not a single bulk-agent
assignment. The ~45 KiB historical estimate is not a verified denominator.

Acceptance: complete gameplay/hardware-boundary dispositions, zero unexplained
native/reference differences, no fallback, all characters and 2P team throws,
police specials, bosses, death/continue/game over and good/bad endings including
the two-player ending choice. Normal-health routes supplement completion routes.
V2/V3/V5/V6 equivalents and negative mutations must exist with exact commands.
Unobserved reachable states stay open until proven or implemented; a region
delta changes the batch plan, not the fidelity requirement. Sound-driver work
may use a declared boundary here but must close in M3.3-emulator.

### M3.3-emulator Integrate and verify native SoR1

**Purpose:** complete the second game on Saturn. Blocked by M3.2. Before coding,
split any substantial new loader/audio/renderer work into owned child tasks;
otherwise reuse the proven platform with proposed `src/sor1/` adapters. Include
both audio modes, USA/Japan title/narration, BUP/QoL/stage selection, return,
and SoR1's launcher audition provider/metadata. Preserve the regional/timing
contract; no SoR2 global patches without regression evidence.

Acceptance: V8/V10 complete-title matrix, all eight stages, both players and
audio modes, stock and cart, normal deaths and both endings; police-car
bazooka/napalm special and dense scenes meet the frame/input contract with
audio on; no unknown graphics/audio requests; save/return/relaunch works.
Compare source and candidate picture/input/audio evidence, coverage, link/heap/
stack and pack residency. Failure belongs to a named child task; do not hide
it in a future release test. Excludes physical acceptance.

### M3.3-hardware Obtain native SoR1 console acceptance

Blocked by M3.3-emulator. Stage the clean hashed candidate and V11 checklist
for Colin's Sign-Off #2, including police special, 2P ending behavior,
USA/Japan, both carts/audio modes and real save/power cycle. Ready for sign-off
is the agent's terminal status until Colin reports results. M3.3 rolls up this
result; M4.1 waits for it. Failure returns to M3.3-emulator's owning task.

### M4.1 Measure and build multi-edition SoR3 packs

**Purpose:** verify SoR3 feasibility before a large port. Blocked by M3.3.
Initial bounded study: the three identified payloads' art decompression,
per-edition stages/branches and character availability, Z80 program/banking,
sample/effects sizes and music rendering. Include unlockable characters and
Ash only where the source supports them; do not invent retail availability.
Read EXP-0070 as a lead, not a whole-game or Z80 acceptance result.

Measure peak player/stage/core/audio/VRAM/cart residency for every branch and
edition; prototype one representative Z80-driven request on the host before
rendering all streams. Success freezes proposed `tools/pack/pack_sor3.py`,
formats and finite extraction tasks. Failure of stock/SFX/Z80 feasibility
requires a measured design decision. Inconclusive driver/bank coverage blocks
dependent rendering/lifting, not a guessed <12 KiB runtime promise. Stop after
the full finite census and representative format/audio probes.

Deliver verified source-derived packs, Z80 bank descriptors, track/request
tables, budgets, failure fixtures and exact build/validation commands.
Acceptance: all edition assets resolve, decoder/reference checks pass and
overflows fail closed. V1/V8/V10 equivalents are new title work. Excludes
selecting a deferred slave synth or merging regional tables by appearance.

### M4.2 Enumerate and lift complete SoR3 gameplay

**Purpose:** faithful native gameplay across all retail editions. Blocked by
M4.1's contracts. First enumerate code/tables per payload, share only proven
equivalent routines, record conditional edges, then publish callee-first
owned batches and integrated host-test child tasks in TASKS before bulk lifts.
Proposed `src/sor3/game/` remains a target until that gate passes.

Acceptance: source-equivalent run/roll/blitz/special meter, playable/unlockable
characters, branching Stage 4–7 paths and four endings, regional balance,
scripts/costumes, menus and 2P death/continue behavior. Every reachable target
has implemented or justified boundary ownership and every branch has an
explicit source route/procedure. V2/V3/V5/V6 equivalents must fail deliberate
wrong-region/wrong-branch mutants. Unresolved branch reachability or a data
layout mismatch reopens the task plan. Sound closure belongs to M4.3-emulator.

### M4.3-emulator Integrate and verify native SoR3

**Purpose:** complete the third game with its distinct renderer/audio needs.
Blocked by M4.2. Propose owned adapter and test batches before implementation;
use per-cell/per-line scroll on VDP2, the bounded Z80 sequencer/bank interface
from M4.1, §4.2 SCSP synthesis unless Colin accepts another backend, complete
Streamed effects, native six-button controls, agreed 50 Hz option, scores and
unlocks. Supply the SoR3 Sound Room provider/metadata without leaking game
state into the launcher or exceeding its image footprint.

Acceptance: V8/V10 full edition/branch/character matrix, both audio modes and
carts, normal-health 2P play through endings, waterfront/disco/bulldozer and
Robo X/Shiva/Neo X scenes; faithful per-line/cell display, no dropped sound
bank request, no new latency or live-play frame miss. Measure Z80/synth cost
inside the entire frame; no <12 KiB code claim without a map. Timing-mode
input/audio/save/return behavior matches INV-002. Failed bounds trigger a
measured replan, not a retail cart requirement. Excludes physical acceptance.

### M4.3-hardware Obtain native SoR3 console acceptance

Blocked by M4.3-emulator. Colin's Sign-Off #3 uses V11 across editions, carts,
both audio modes, branch-heavy scenes and the supported timing modes on the
actual display configuration. Record unsampled combinations as open. Agent
stages the candidate and marks Ready for sign-off; M4.3 rolls up Colin's
recorded result. Failures return to the owning integration task.

## Release and deferred work

### REL-001-build Produce a reproducible complete collection

**Purpose:** make a clean local-input build yield only playable, validated
content. Blocked by M1.3 and all three game milestones, preserving the approved
release ordering. Own `build_collection.sh`, Makefile release profile,
`tools/disc/manifest.py`, catalog/build integration and build instructions.
Separate diagnostic knobs from the release entry point; test absence of
`SOR2_END_MARK`, BUP seeding, held life, route/stop/fault/mutant flags and
`PACK_ALLOW_FAIL`. Inspect actual link inputs/symbols for the no-emulation
contract. A stub binary must not count as a supported game.

Acceptance: clean checkout plus verified local inputs builds the 3-ROM US/World
subset, full six payloads and each independently available title/edition
(including JP/EU-only SoR2 and zip inputs) without another absent cartridge.
Empty/unknown/missing/corrupt input has an explicit truthful outcome, no false
available edition. Optional local art and no-art cases work. Measure the full
track table's audio size, complete ISO/BIN size and 8 KiB manifest fit; make
gallery/track metadata fit or version the format with readers changed together.
No guessed trilogy capacity and no silently omitted tracks. Repeated builds
with identical inputs/settings produce identical deliverables or an explained
and eliminated nondeterministic field. Keep hashes, provenance/licenses and
release notes; never commit generated playable assets. New CLI/profile and
strict full-track gate are deliverables, V8's slice subset is insufficient.

### REL-001-verify Verify the integrated collection experience

**Purpose:** close cross-title behavior the individual game gates cannot prove.
Blocked by REL-001-build. Integrator runs V1/V8/V10 on the final candidate:
cold boot→shelf options→each game/edition→2P play→save→shelf→different game,
Sound Room across all three providers with credits/meters/toggles, gallery
with/without scans, real unlock/high-score persistence and option restore.
Repeat with stock/cart, both audio modes and the agreed timing options.

Acceptance: no stale audio/VRAM/input/pack state after transitions, no lost
settings/scores, bounded memory after repeated cycles, correct missing-edition
UI, every built track auditionable, full/foreign/corrupt/future save cases
handled, version/CRC and failed-switch cases rejected safely. Cross-title
changes rerun the impacted game's gate on this exact merged candidate.
Deliver final matrix with every required cell passed or explicitly blocked;
do not translate partial coverage into Done. Excludes final hardware approval.

### REL-001-hardware Accept and hand off the release

Blocked by REL-001-verify. Stage final MODE1/2352 BIN/CUE and checksums under
`build/hardware-*`, with concise controls/build/recovery notes, limitations
and provenance. Colin runs final V11 collection flow, stock and cart, cold boot
and power-cycle persistence, actual two-pad play, each title's heavy/branch
checks and Sound Room/gallery. Record candidate hashes and actual environment.
Any failed required matrix cell keeps release open. Agent marks Ready for
sign-off; Colin's acceptance closes REL-001. Publication or deployment is a
separate authorized action, not implied by preparing this candidate.

### STRETCH-001 through STRETCH-003

All remain Deferred after REL-001; STRETCH-002/003 also require STRETCH-001.
They are not executable v1 tasks. Before activation, produce a hash-bound
patch-input/provenance study, per-hack code/data delta and resource/route
acceptance plan. STRETCH-001 owns build-time IPS/BPS and SoR1 Plus;
STRETCH-002 owns the curated SoR2/3 list; STRETCH-003 is TMNT feasibility with
optional bonus cart policy. A translation is not assumed to be a pure pack
swap and a code-modified hack is not assumed to fit an edition overlay.
No speculative implementation details or speed estimates are approved here.

## Dependency graph and execution waves

The canonical edge list is the **Depends on** column of the active and child
tables in TASKS. Every listed dependency is hard. Parent edges point to their
closing children; children never depend on their own parent. Historical done
foundation tasks are satisfied roots. The following compressed graph shows
the completion chains; it does not add edges:

```mermaid
flowchart TD
  Slice[M2.2b complete] --> Lift[M2.2c lift and parity]
  CoverageStudy[INV 001] --> Coverage[M2.2c coverage]
  Lift --> Coverage
  Coverage --> Host[M2.2c host]
  Lag[INV 004] --> Host
  Host --> Game[M2.2c complete]
  Game --> Integration[M2.3 load video audio region user]
  Contracts[INV 002 003 005] --> Integration
  Integration --> Verify[M2.3 verify]
  Verify --> Hardware[M2.3 hardware and complete]
  Slice --> Art[M1.1]
  Art --> Shelf[M1.2]
  Contracts --> Shelf
  Shelf --> UI[M1.3 gallery and sound]
  Integration --> UI
  Hardware --> S1[M3.1 then M3.2 then M3.3]
  S1 --> S3[M4.1 then M4.2 then M4.3]
  UI --> Release[REL build then verify then hardware]
  S3 --> Release
```

The dependency-constrained chains are gameplay coverage→campaign equivalence→
SoR2 integration/hardware→SoR1→SoR3→release, and assets/edition contract→
shelf→jukebox/gallery→release. Audio feasibility joins both the game and Sound
Room chains. No elapsed-time critical path or numerical parallel speedup is
claimed. The old M0→M2→M1→M3→M4 order remains the preferred broad sequence;
pulling M1 forward after M2.2b is the already-approved exception.

| Wave | Assignments and entry | Ownership and integration order | Exit and newly available work |
| --- | --- | --- | --- |
| W0 now | Coordinator reconciles existing M2.2c owners; one investigation stream takes INV-001 then INV-004; one existing lift stream continues M2.2c-lift; one evidence stream takes disjoint M2.2c-parity specs. | Lock names/files/recursive groups before assignment. Coordinator owns headers, dispatchers, ledger and merged verification. INV-001 supplies contracts before checker implementation; leaf lifts before their callers. | Finite coverage map, reserved remaining queue, replay gaps resolved. M2.2c-coverage opens after its two hard prerequisites; host integration waits for coverage/parity/INV-004. |
| W0 optional | With additional capacity: M1.1, INV-002, INV-003 and INV-005 are ready studies/assets. | Separate art, contract and inspection outputs; no parallel shared-driver edits. INV-002 may wait on Colin without blocking unrelated work. One writer merges findings into shared docs. | M1.2 opens after M1.1/INV-002. Audio and residency contracts are ready for M2.3 after M2.2c. |
| W1 | M2.2c-coverage then M2.2c-host on a fixed integrated revision; M1.2 may proceed if its dependencies passed. | Coverage owns checker; host owner owns native-run harness. Serialize code fixes discovered by either with active lift files. UI owner stays in launcher; shared ABI changes integrate first and get regressions before both resume. | M2.2c complete; M2.3 implementation streams open. Shelf enables gallery, but sound waits on audio. |
| W2 | M2.3-load, video, audio, region and user, only when each listed prerequisite passes; M1.3-gallery independently after shelf. | Minimum two streams: platform/load/user coordinator and renderer/audio serial specialist. Extra workers may split render, audio, regional data and gallery only with exclusive files. Freeze CD owner, audio request/audition API, edition/save ABI and renderer commit boundaries first. Merge load and shared contracts, then video/audio, then region/user adapters; shared scheduler edits remain coordinator-only. | All M2.3 child implementations pass their local gates; M2.3-verify opens. M1.3-sound may integrate after its audio prerequisite; it shares driver contract, not source ownership. |
| W3 | M2.3-verify then hardware; M1.3-sound and gallery closure can proceed on isolated builds. | Integration owner reruns merged gates before staging Colin's candidate. Launcher changes touching shared platform force corresponding regression; no unrelated changes to a candidate during console validation. | M2.3 hardware acceptance opens M3.1. M1.3 may close independently on its staged SoR2 capability. |
| W4 | M3.1 survey/packer→M3.2 enumerate/batch/host→M3.3 emulator→hardware. | New child graph required before parallel lifts; shared core/platform owner retained. The SoR1 jukebox provider joins the launcher through its owner. | M3.3 hardware acceptance opens M4.1. No assumed SoR1/3 independence before shared platform settles. |
| W5 | M4.1 survey/packer→M4.2 enumerate/batch/host→M4.3 emulator→hardware. | Separate edition assets only after a common format contract; mutually dependent gameplay/driver work stays grouped. Jukebox integration serialized with launcher owner. | All games accepted; release chain opens when M1.3 also complete. |
| W6 | REL-001-build→verify→hardware. | One release integrator owns candidate and manifest; read-only review can parallelize by matrix cell with isolated profiles. Colin owns final physical acceptance. | REL-001 complete only on recorded acceptance; stretch work becomes eligible for planning. |

### Shared resource constraints

Use separate branches/worktrees for assigned source changes, under
`/Users/colinwhite/.codex/worktrees/<name>/sor_collection_saturn` for Codex-created
worktrees, attached to their chat. Do not disturb existing `.claude/worktrees`
or drafts. Isolation prevents working-copy collisions, not semantic conflicts.
Workers do not both append global prototypes/dispatcher cases and assume a
text union is correct: return those patches to the integrator for name/type/
call-contract review, build and parity on the merged tree.

Read local inputs read-only from the main checkout. Each worker has unique
build/output/profile/save/capture paths; several scripts delete their output
directory, so never share RUN_DIR. Shared parity capture caches are optional:
one writer publishes a complete input-keyed cache, others consume it read-only,
or use private caches. Never compile from a tree another worker is editing.
Coordinate CPU/memory-heavy parity/ymfm renders and Docker builds according to
observed host capacity; prior worker counts are not a capacity recommendation.
Stock/full-cache sound-off timing runs may run concurrently per AGENTS; audio
captures and real-device runs need exclusive audio/device access. No worker
may use emulator BUP markers on Colin's console.

The coordinator owns TASKS, master-plan updates, discovery IDs and research-log
integration. Each worker returns evidence and a concise proposed update instead
of simultaneously rewriting these shared files. Preserve a passing candidate
and exact inputs before replacing it; rerun only the gates affected by a
change, plus the explicit merged acceptance gate. Delete temporary captures
after figures are recorded, and remove completed worktrees only once their
work is integrated and their owner confirms they are finished.
