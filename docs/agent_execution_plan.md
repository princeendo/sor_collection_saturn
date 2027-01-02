# Agent Execution Plan

This document turns the approved native Sega Saturn *Sonic Jam* architecture into self-contained, low-ambiguity execution contracts for coding agents.

- **Authority split:** [TASKS.md](../TASKS.md) owns task IDs, current statuses, and hard dependency edges; [sonic_jam_master_plan.md](sonic_jam_master_plan.md) owns product behavior, memory budgets, and accepted architectural decisions; [development_plan_audit.md](development_plan_audit.md) records the `1042f08` codebase audit findings (`A01`–`A16`), requirement traceability (`R1`–`R10`), and open product decisions (`Q-001`–`Q-004`).
- **The cards are contracts as they were planned.** Their status, readiness and "proposed" lines are not kept up to date; [TASKS.md](../TASKS.md) and the records it links have the present state.
- **Path & command convention:** Exact paths, symbols, structs, and commands refer to verified existing artifacts unless explicitly marked **(proposed)**. Never fabricate CLI flags or treat an untested template as verified.

---

## Common execution contract

Every investigation and executable task inherits these baseline rules (not repeated inside individual cards):

1. **Working-tree & branch pre-flight (`1042f08` → `aa541ca` baseline):**
   - The **14 `m22c-w3j-wip` (`412c567`) parity spec updates** (`00CA26.c`..`02063A.c`) that were dirty at `1042f08` passed the Wave 3 re-check and landed on `main` in `c22064f`.
   - Local branch `m22c-w3h-wip` (`493bc1b`) holds the draft for the final 3 `sor2_m22c` queue entries (`$00841A`, `$008550`, `$008626` in `src/sor2/game/sor2_area_end_walks.c`). Under Colin's `D-121` decision (`e183599`, `@dead $FFFC32 $FFFC39`), `$008550` passes plain + all 7 sweeps; preserve and finish that draft in `M2.2c-lift` once `M2.2c-branches` lands `$003510`.
   - Record base commit SHA, assigned files, and reserved global C identifiers with the coordinator before editing.
2. **Status semantics:**
   - `Ready`: All hard `Depends on` tasks in [TASKS.md](../TASKS.md) are `Done` and no unresolved user decision (`Q-*`) blocks execution.
   - `In progress`: Active work or uncommitted/draft state exists; retain or reconcile before reassigning.
   - `Blocked`: One or more hard prerequisites or user decisions (`Q-*`) remain open; do not start implementation.
   - `Blocked (planning gate)`: Once unblocked, permits **only** the bounded resource/enumeration survey and child-batch registration in `TASKS.md` before bulk coding.
   - `Blocked (roll-up)` / `In progress (roll-up)`: Parent milestone closed automatically when its listed closing child reaches `Done`; never assign a parent roll-up as separate work.
   - `Ready for sign-off`: Terminal agent status for physical Saturn hardware tasks (`*-hardware`). Only Colin marks hardware sign-offs `Done`.
3. **Architectural & repo-hygiene guardrails (`AGENTS.md`, Master Plan §1.2):**
   - Never link `m68k.c`, `aot_recomp.py` output, `md_vdp.c`, or `md_bus.c` into Saturn targets; never pass `m68k_t *`, count virtual 68000 cycles, reconstruct unused `CCR` flags, or add multi-frame display queues. Preserve Colin's D-107/D-110 lost-tick data rule (`sor2_stage_dma_loses_tick`), 32 kHz ADPCM streams, musical loop rule, SCSP FM `Synthesized` backend (`ym_scsp.c`), and *SoR2* High WRAM sizes (`328 KiB` `g_core_pak` since the M2.3-audio High WRAM plan, 2026-12-09, `32 B` `g_scratch`).
   - Keep all ROMs, BIOS files, `.PAK`/`.ADP` assets, scans, emulator captures, and generated ISOs/BINs out of git (under ignored `local/` or unique `build/<task-id>/<run>/`). Delete bulky temporary build dirs, `.wav`/`.mov` captures, and completed worktrees/branches once metrics are recorded and merged to `main`.
4. **Evidence & failure discipline ([research_protocol.md](research_protocol.md)):**
   - Record input hashes, tool/commit versions, exact commands, expected vs. observed results, evidence label (`Unknown`, `Hypothesis`, `Supported`, `Confirmed`, `Disproven`), verification tier (`Host`, `Source emulator`, `Saturn emulator`, `Saturn hardware`, `Modelled`), skipped/unsupported counts, and remaining uncertainty in the milestone record (or **(proposed)** `research/<task-id>.md`), [research_log.md](../research_log.md), [discoveries.md](discoveries.md), and [known_unknowns.md](known_unknowns.md).
   - Never convert an unsupported case, ring-buffer truncation, or unmapped trap into a pass. On failure, preserve the first divergent input/tick, leave downstream tasks `Blocked`, and report exact reproduction steps.

---

## Validation procedures

Status labels: **Verified (run)** = executed during the `1042f08` audit with observed output recorded; **Inspected** = verified against existing script/tool source at `1042f08` (requires local ROMs/Docker/Mednafen when run by executing agents); **Proposed** = new command/extension to be delivered by the owning task.

| Ref | Command or procedure | Status, expected result, and scope limits |
| --- | --- | --- |
| `V1` | `UV_NO_SYNC=1 ./invenv.sh pytest -q`<br>`UV_NO_SYNC=1 ./invenv.sh ruff check <touched_py>`<br>`UV_NO_SYNC=1 ./invenv.sh ruff format --check <touched_py>`<br>`UV_NO_SYNC=1 ./invenv.sh mypy <touched_py>` | **Verified (run):** `pytest -q` passes `498` synthetic tests at `1042f08`. Repo-wide `ruff check .` (`1,135` errors), `ruff format --check .` (`97` files), and `mypy` (`254` errors in `34` files) currently fail until `TOOL-001` closes; every task touching Python must pass per-file `ruff` + `mypy` immediately, and post-`TOOL-001` tasks must pass repo-wide checks. |
| `V2` | `UV_NO_SYNC=1 ./invenv.sh python -m tools.decomp.callgraph local/inputs/streets-of-rage-2-usa.md build/m22c/manifest.json` | **Verified (run):** Produces `2,232` routines (`2,112` game, `120` sound), `30,381` instructions, `121,726` B code (SHA-256 `3284fec5…25d9882`). |
| `V3` | `UV_NO_SYNC=1 ./invenv.sh python -m tools.decomp.verify_coverage static build/m22c/manifest.json` | **Verified (run):** Currently exits `1` (`583` ported, `0` stubbed, `1,649` unported = `26.1%`, stray `$00046A`). After `M2.2c-coverage`, must validate reconciled gameplay ownership (`0` unowned reachable gameplay entries, `0` duplicate `@routine` tags, `0` reachable `sor2_outside_slice` traps); full `2,232`-entry closure completes in `M2.3-verify`. |
| `V4` | `UV_NO_SYNC=1 ./invenv.sh python -m tools.decomp.sor2_m22c queue build/m22c/scope build/m22c/queue.tsv` | **Verified (run):** Reports `2,112` game routines, `1,721` ran, `1,115` inner, `603` lifted, `3` to lift (`$008550`, `$00841A`, `$008626`), `391` never ran. If reference or routes change, rebuild `build/m22c/scope` first via **Inspected** `tools/decomp/sor2_m22c.sh build/m22c/scope`. Does **not** detect intra-routine `sor2_outside_slice` cuts (use `V12`). |
| `V5` | `CAPS_CACHE="$PWD/build/m22c/caps" ENTRIES="<HEX_LIST>" tests/parity/sor2_parity.sh build/m22c/parity-<id>` | **Inspected:** Compiles `src/sor2/game/*.c` with `clang -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined`, replays route/join/nohold captures + sweeps against `m68k.c`, and verifies every `@mutant` is rejected. Report must end `parity: PASS` with `0` WRAM/result/device diffs. Pass `ROM=` and `CORE=` when running inside a git worktree. |
| `V6` | `tests/parity/sor2_native_run.sh build/m22c/native-run-<id>` | **Inspected:** Runs `sor2_reset` (`$000208`) + `sor2_main_loop` (`$00046A`) + lifted routines on `sor_fiber_host.c` tick-by-tick against `run_mdrt --lag-free --timing exact`, checking WRAM, VDP shadow, lost ticks, and 5 negative failure cases (`idle`, `mutant`, `norule`, `over`, `under`). Currently covers Stage 1 (`15,490` ticks), `join`, and `nohold` (`45,300` ticks); must end `native run: PASS`. `ROUTES=all tests/parity/sor2_native_run.sh <dir>` also runs all 12 full-game routes, one process each (`M2.2c-host`, 2026-12-09: 943,097 ticks). |
| `V7` | `UV_NO_SYNC=1 ./invenv.sh python -m tools.pack.rom_catalog` | **Verified (run):** Matches `6` retail payloads / `7` edition IDs in `local/inputs/` and ignores `12` non-edition images. |
| `V8` | `SOR1_PACKS=1 SOR2_PACKS=1 AUDIO_DIR=/abs/path/to/audio saturn/disc/build_collection.sh <label>` | **Inspected:** Builds `LAUNCHER.BIN`, `SOR1.BIN`, `SOR2.BIN`, `SOR3.BIN`, `MANIFEST.BIN`, ISO/CUE, and Satiator `MODE1/2352` BIN/CUE in pinned Docker Yaul image (`sha256:68f7dc6f…`). Never set `PACK_ALLOW_FAIL=1` on acceptance builds. Verify `footprint.txt` (`__end <= 0x060F8000`, loaded game BIN `<= 345.6 KiB` / `409,600` B raw for *SoR1* and *SoR2*; *SoR3* has two limits, `847,872` B raw and `__end`, and either can be the one that refuses it), ELF symbol hygiene (`0` `m68k_*`/`md_*`/`aot_*` 68000 symbols/objects), and dual clean-build SHA-256 reproducibility (`RELEASE=1` in `REL-001-build`). |
| `V9` | `tools/saturn/sor2_slice_run.sh <BUILD_DIR> <RUN_DIR> [SECONDS]`<br>`tools/saturn/sor2_stage1_pictures.sh ...`<br>`UV_NO_SYNC=1 ./invenv.sh python -m tools.decomp.sor2_m22b gate ...` | **Inspected:** Unattended stock 2 MiB (`-ss.cart none`), `-ss.dbg_cem full`, sound-off unthrottled Stage 1 timing & pixel-exact picture checks. `RUN_DIR` is deleted and recreated on each invocation—never share `RUN_DIR` across concurrent runs. `SOR2_END_MARK=1` is emulator-only. |
| `V10` | Muted CD-timed Mednafen audio/video/residency/fault gates (`tools/saturn/exec_gate.py`, `tools/saturn/audio_gate.py`, and **(proposed)** `M2.3`/`M1`/`REL-001` extensions) | **Inspected (M0/M2.1b flows) & Proposed (campaign/launcher flows):** Isolated quiet Mednafen 1.32.1 profile per run, `-ss.dbg_cem full`, `-sound 1 -sound.volume 0` (throttled whenever capturing `.wav` or judging CD wall-clock/refill timing), run with both `-ss.cart none` and `-ss.cart extram4`. Verifies Master Plan §8 seamless loop criteria, `0` BGM starves, `0` VDP1 drops, lifetime frame/plot-slack counters, heap `<= 32 KiB`, and 2 KiB region guards. |
| `V11` | Physical Sega Saturn + Satiator checkpoint ([hardware_acceptance.md](hardware_acceptance.md)) | **Inspected checklist, Colin-executed:** Candidate staged under `build/hardware-<milestone>-<sha>/` with `SHA256SUMS`, zero diagnostic/destructive flags (`SOR2_END_MARK`, `BUP_SEED`, `SOR2_HOLD_LIFE`, `PAD_SCRIPT`, `SOR2_ROUTE`, ` SOR2_STOP_TICK`, `FAULT_*`, `PACK_ALLOW_FAIL` all absent). Colin tests cold boot, stock 2 MiB & 4 MiB cart, 2 real pads, both audio modes, heavy scenes, `BUP` persistence across power cycle (foreign saves untouched), and `L+R+Start` launch/return. |
| `V12` | Intra-routine trap, dispatcher-case, & tag-uniqueness audit (**Proposed** formal subcommand in `tools/decomp/verify_coverage.py`; ad-hoc read-only inspection verified in `1042f08` audit) | **Proposed (scripted in `INV-001` / enforced in `M2.2c-coverage`):** Scans `src/<game>/game/*.c` against `<game>_manifest.json` and `*.targets`/`*.first` to verify: (a) zero duplicate `@routine` tags, (b) every observed and statically valid table target has a `case` arm in its C dispatcher, and (c) zero `sor2_outside_slice` calls remain reachable on valid branches/indices (only out-of-bounds table guards beyond fixed ROM table lengths may remain). |

---

## Investigations

Prioritized by **decision value** (low-cost, host-only inspections first where they prevent major downstream rework or unblock critical-path gates). All five investigations have satisfied prerequisites and are `Ready` now.

### INV-001 Reconcile routine coverage

- **Question & why it matters:** How does every one of *SoR2* USA's `2,232` static manifest entries (plus stray tag `$00046A`, `47` `@inside` tags, and all `59` `sor2_outside_slice` call sites in `src/sor2/game/*.c`) map to an enforceable, 100% static coverage rule with zero uncompiled fallback paths (Master Plan §1.2 Rule 2, §5.2)? Without this, `verify_coverage.py` fails at `26.1%` while `sor2_m22c.py queue` falsely reports near-completion despite `60` route-observed intra-routine branches still trapping at `sor2_outside_slice` (`A01`–`A03`; the `8` unwired dispatcher cases found at `1042f08` were wired in `10d99f5`).
- **Existing evidence & competing explanations:** `callgraph.py` (`V2`) finds `2,232` entries (`2,112` game `< $040000`, `120` sound `>= $040000`). `verify_coverage.py static` (`V3`) counts `583` `@routine` (`$018D9A` duplicated across two files, `$00046A` stray). `sor2_m22c.py queue` (`V4`) marks `1,115` entries as `inner_entries`, `603` lifted, `3` to lift, `391` never observed, and misses intra-routine table targets (`$00910C` -> `34` missing area setups; `$003162` -> `18` missing bg scrolls). Unaccounted entries fall into five competing classes: (1) valid shared-body/fall-through inner entry owned by a complete `@routine` C function, (2) truncated branch or missing switch `case` inside an already-tagged `@routine` (`sor2_outside_slice`), (3) hardware/platform-replaced boundary (`wait_vblank`, `$040000+` sound driver, JP-only Kanji routines `$0242BE`/`$023948`/`$024282`), (4) `callgraph.py` data/record-pointer false positive (non-code data bytes), or (5) real reachable unlifted gameplay routine among the `391` never-observed entries.
- **Smallest useful inspection:** Run a single deterministic Python pass joining `sor2_manifest.json`, `build/m22c/scope/*.first` & `*.targets`, all `@routine`/`@inside`/`@stub` tags, all C `switch` cases, and all `sor2_outside_slice` sites in `src/sor2/game/*.c`. Classify every one of the `2,232` entries plus `$00046A` and every `sor2_outside_slice` site into an explicit disposition with owner symbol and evidence.
- **Required inputs, tools, environment, and access:** Verified local `local/inputs/streets-of-rage-2-usa.md`, `build/m22c/scope/`, `src/sor2/game/`, `tools/decomp/{callgraph.py,verify_coverage.py,sor2_m22b.py,sor2_m22c.py}` inside `./invenv.sh` (Host only, read-only, no network or Docker required).
- **Evidence to collect & where to record it:** Complete `2,232`-row (+ stray/trap summary) TSV at **(proposed)** `research/m2.2c-coverage.tsv` and specification summary in **(proposed)** `research/inv-001-coverage-model.md`, plus summary entry in `research_log.md`.
- **Outcomes:**
  - *Success:* Every entry and `sor2_outside_slice` site has a deterministic category, owner rule, and synthetic failure-test specification; real unimplemented gameplay routines among the `391` never-observed entries are enumerated into finite callee-first batches.
  - *Failure:* Static disassembly reveals indirect dispatch tables not captured by `callgraph.py` or `*.targets`; specify the exact `callgraph.py` table-scanner fix before `M2.2c-coverage`.
  - *Inconclusive:* Specific data-pointer candidates have ambiguous reachability from static inspection; retain them in a finite "must-lift or prove unreachable from caller tables" list (never silently drop unobserved candidates).
- **Stopping rule / bounded scope:** Stop after one complete classification pass over all `2,232` USA entries and `59` `sor2_outside_slice` sites; do not implement C gameplay lifts or JP/EU enumeration during `INV-001`.
- **How each outcome changes the plan:** Defines the exact `verify_coverage.py` rules and unobserved-code lift batches executed by `M2.2c-coverage` (and reused for *SoR1*/*SoR3* in `M3.2`/`M4.2`).
- **Blocked tasks vs. work proceeding meanwhile:** Blocks `M2.2c-coverage` (and transitively `M2.2c-host`). `M2.2c-branches`, `M2.2c-parity`, `M1.1`, `TOOL-001`, and `INV-002`–`INV-005` proceed in parallel.

### INV-002 Settle edition and timing contracts

- **Question & why it matters:** How do the 6 retail ROMs map to launcher edition choices, console version-register bits (`$A10001`), `sat_save_t` Backup RAM keys, and optional `50 Hz` timing semantics across `boot_handoff_t`, `sat_bup.h`, `sat_manifest.h`, and game I/O shims (`A10`, `Q-001`, `Q-002`)? Settling this before UI and save/region coding prevents incompatible `SOR_COLL_01` save records and rework across `LAUNCHER.BIN` and `SOR1/2/3.BIN`.
- **Existing evidence & competing explanations:** `rom_catalog.py` and `sat_bup.h` define 7 edition IDs (`ED_SOR1_USA=0`, `ED_SOR1_JP=1`, `ED_SOR2_USA=2`, `ED_SOR2_JPEU=3`, `ED_SOR3_USA=4`, `ED_SOR3_JP=5`, `ED_SOR3_EU=6`). `sat_save_t` v1 is `1,024 B` (`19` BUP blocks) with `328 B` reserved (`sat_bup.h:50`). `boot_handoff_t` is `92 B` with `edition_id`, `video_hz` (`0=60 Hz, 1=50 Hz`), and `reserved[6]` (`boot_handoff.h:53-70`). In *SoR2*, `sor2_sat.h:105` hard-codes `SOR2_SAT_VERSION = 0xA0`, `sor2_intro_text.c` branches on bit 7 (`0x80` overseas vs `0x00` Japan Kanji), and `sor2_vblank_handler.c:170-174` double-steps the sound driver every 5th frame when PAL bit 6 (`0x40`) is set. Competing models: (A) split `ED_SOR2_JP` and `ED_SOR2_EU` into 8 edition IDs (`+88 B` fits `sat_save_t`'s `328 B` reserved space with v1->v2 migration) vs. (B) keep 7 save keys and pass a locale byte in `boot_handoff_t.reserved[0]`; and for `50 Hz`, (1) 50 logic ticks/s paced over 60 Hz NTSC VDP2 output vs. (2) hardware 50 Hz PAL VDP2 `TVMD` mode.
- **Smallest useful inspection:** Inspect version-register reads (`$A10001`) across all 6 retail ROMs in `local/inputs/` (via `tools.host_ref.m68k.listing` / `inspect_rom.py`) and check `pack_sor2.py::map_ranges` differences (`327,614` differing bytes between *SoR2* USA and JP/EU) to verify whether *SoR2* JP/EU code relocates relative to USA. Draft the exact edition->ROM->`$A10001`->timing->save-key matrix and present `Q-001` and `Q-002` to Colin with concrete byte budgets.
- **Required inputs, tools, environment, and access:** Verified 6 retail ROMs in `local/inputs/`, `src/common/{boot_handoff.h,sat_bup.h,sat_manifest.h}`, `tools/pack/{rom_catalog.py,pack_sor2.py}`, `./invenv.sh` (Host read-only).
- **Evidence to collect & where to record it:** Edition/ABI/migration specification and `pack_sor2` code-relocation check in **(proposed)** `research/inv-002-edition-timing-contract.md` plus summary in `research_log.md`.
- **Outcomes:**
  - *Success:* Exact `$A10001` bit behavior per ROM and *SoR2* JP/EU code-shift facts are confirmed, v1->v2 save/handoff compatibility math is verified (`<= 1,024 B`, `<= 92 B`), and Colin's answers to `Q-001`/`Q-002` freeze the contract.
  - *Failure:* *SoR2* JP/EU shifts code addresses inside gameplay routines (not only data tables), invalidating pure `CORE_JP.PAK` swap; record exact shifted routine ranges so `M2.3-region` plans explicit branch/delta lifting rather than data-only packing.
  - *Inconclusive:* Technical facts settled, awaiting Colin's product choice on `Q-001`/`Q-002`; keep dependent tasks `Blocked` on the recorded decision memo.
- **Stopping rule / bounded scope:** Stop once the 6 retail payloads' region reads, *SoR2* JP/EU code vs. data delta summary, and ABI delta table are written; do not edit C headers or save writers in `INV-002`.
- **How each outcome changes the plan:** Freezes `boot_handoff_t` / `sat_save_t` / `MANIFEST.BIN` contracts for `M1.2`, `M2.3-user`, and `M2.3-region` (and sets the multi-edition pattern for `M3`/`M4`).
- **Blocked tasks vs. work proceeding meanwhile:** Blocks `M1.2`, `M2.3-region`, and `M2.3-user` (alongside `Q-001`/`Q-002`). All `M2.2c-*` tasks, `M1.1`, `TOOL-001`, `INV-001`, `INV-003`–`INV-005`, `M2.3-load`, and `M2.3-video` proceed independently.

### INV-003 Determine complete Streamed effects representation

- **Question & why it matters:** How are all *SoR2* non-music sound requests (FM, PSG, mixed FM+PSG+DAC effects, voice priority/ducking, music fade-out `$0001`, and the 580-sample L/R stop offset) represented in `Streamed` mode within `0x08000`–`0x5FFFF` (`352 KiB`, currently `280,526 B` used by 53 DAC samples = `79,922 B` free) and SCSP Slots `2–27` (PCM) + `28–31` (PSG) (`A08`)?
- **Existing evidence & competing explanations:** `tools/pack/pack_sor2.py::sfx_samples` extracts 53 DAC requests (`$81`..banked) into `SFX.PAK` (`280,526 B` PCM). `src/sor2/saturn/sor2_sat_sound.c:55-66` currently handles only `$0000`/`$0001` (both immediate stop) and `$01xx` (`.ADP` BGM), dropping all other requests (`$0439` timer warning in `sor2_flow_area.c:389`, `$02xx` combat/boss SFX, menu chimes). Competing approaches inside the approved architecture: (1) pre-render deterministic one-shot FM/mixed SFX via `ymfm` into the remaining `79,922 B` of `SFX.PAK` (`SAT_SFX_MAX` raised above `128` if needed) while driving pure PSG sweeps on Slots `28–31`, vs. (2) run `sor2_snd_*` SFX channels on Master SH-2 emitting PSG/SCSP-FM register updates onto unused `Streamed` slots (`2–27` / `28–31`) alongside `SFX.PAK` DAC voices.
- **Smallest useful experiment:** Parse *SoR2* USA's `$040000` sound-driver request tables to enumerate every valid non-music request ID; classify each as `DAC-only`, `PSG-only`, `FM-only`, `Mixed`, or `Control` (`stop`/`fade`); measure duration, loop/termination behavior, priority/voice-ducking rules (`$A01FF6`), and total 8-bit/16-bit PCM byte size if pre-rendered via `run_sound` + `ymfm`. Also inspect `scsp_drv68k.py` stop sequence to explain the 580-sample (`13.2 ms`) L/R stop offset seen in `M2.1b`.
- **Required inputs, tools, environment, and access:** `local/inputs/streets-of-rage-2-usa.md`, `local/vendor-src/ymfm`, `tools/pack/{sor2_dac.py,sfx_pak.py,render_bgm_streams.py}`, `tools/audio/scsp_drv68k.py`, `tools/host_ref/sor2_lifted_seed/sor2/sor2_snd*.c`, `src/common/{sat_audio.h,sat_audio_layout.h}`, `./invenv.sh` + host `clang`/`clang++`.
- **Evidence to collect & where to record it:** Full request-ID census table, measured byte/slot/CPU totals for Approach 1 vs. Approach 2, and L/R stop root cause in **(proposed)** `research/inv-003-streamed-effects.md` + `research_log.md`.
- **Outcomes:**
  - *Success:* Chosen representation covers 100% of non-music requests, preserves voice priority and `$0001` fade, and fits `352 KiB` (`0x08000`–`0x5FFFF`) and Slots `2–31` without Slave SH-2.
  - *Failure:* Pre-rendered PCM exceeds `79,922 B` (or `79,922 + 32,768 B` with unused `0x78000`–`0x7FFFF`) AND live SFX slot sharing conflicts with `scsp_drv68k`; record exact measured deficit and trigger `Q-003` for Colin before modifying `sat_audio_layout.h`.
  - *Inconclusive:* A small subset of looping/continuous FM effects (e.g., boss/stage hums) cannot be one-shot PCM; specify hybrid handling (PCM bank for one-shots + bounded live PSG/FM slot rule for continuous effects) with exact slot counts.
- **Stopping rule / bounded scope:** Stop once every request ID in the driver table is classified, byte/slot fit is measured, and one specimen per class is host-verified; do not build Saturn discs in `INV-003`.
- **How each outcome changes the plan:** Supplies the exact request-to-SFX/PSG/control specification and `SFX.PAK` schema for `M2.3-audio`.
- **Blocked tasks vs. work proceeding meanwhile:** Blocks `M2.3-audio` (and transitively `M1.3-sound`). All `M2.2c-*`, `M1.1`, `M1.2`, `TOOL-001`, `M2.3-load`, and `M2.3-video` tasks proceed independently.
- **Result (2026-12-09, Host and Modelled): success with Approach 2.** [Record](../research/inv-003-streamed-effects.md) (D-126). Approach 1 fails: the 54 game effects need 797,121 B as 8-bit 16 kHz PCM against 79,922 B free. Approach 2 fits: every FM effect is YM channel 3 (4 SCSP slots at s + 6k, s in 2–9), every PSG effect is noise (slot 31), and voices stay `SFX.PAK` samples (no change). Sound RAM gains a 2,048 B sine and the 57,337 B white-noise table (bank 337,863 of 360,448 B). `$0000` pauses the music (effects go on) and `$0002` resumes it at the same note. `Q-003` is not triggered.

### INV-004 Test the lost-tick rule beyond Stage 1

- **Question & why it matters:** Does the accepted D-107/D-110 lost-tick data rule (`display_on && words >= 5,200` in `sor2_stage_dma_loses_tick`, `src/sor2/game/sor2_vblank_handler.c:99-101`) match 100% of reference VBlank-DMA lag ticks across Stages 2–8, Duel, Options, Continue, and Ending on all 12 `M2.2a` routes, or does a later stage execute a display-on DMA inside the previously unobserved `[3,841 .. 5,199]` word band (`A11`)? Testing this on the reference first prevents misattributing a DMA-threshold mismatch to newly lifted `M2.2c` combat/scroll code during `M2.2c-host`.
- **Existing evidence & competing explanations:** In Stage 1 (`M2.2b`), non-lagging display-on stage DMAs were `<= 3,840` words and lagging ones were `>= 6,752` words, so `SOR2_LOST_TICK_WORDS = 5200` matched all 13 lag ticks (`tests/parity/sor2_native_run.sh:26-29`). Later stages unpack different area tiles (`TILES_A`, `TILES_B`) and mid-stage graphics (`$00F6D0`). Competing possibilities: (1) `5,200` words separates every display-on lagging vs. non-lagging stage DMA across all 12 routes; (2) a later stage issues a display-on DMA in `[3,841 .. 5,199]` (or lags due to combined player+object+stage DMAs in the same VBlank), requiring a refined pure-data predicate (still zero cycle counting per `AGENTS.md`).
- **Smallest useful experiment:** Run the host reference (`run_mdrt --lag-free --timing exact` with `sor2_native_run.c`'s `NR_GFX=1` hook / DMA+lag trace) across all 12 `research/m2.2a-routes/*.txt` files, logging `(route, tick, display_on, stage_dma_words, player_obj_dma_flags, reference_lagged)` for every frame.
- **Required inputs, tools, environment, and access:** `local/inputs/streets-of-rage-2-usa.md`, `research/m2.2a-routes/*.txt`, `tools/host_ref/mdrt/`, `tests/parity/sor2_native_run.c`, host `clang` (no Saturn emulator or Docker needed).
- **Evidence to collect & where to record it:** Complete display-on DMA word-count histogram and lag-agreement table across all 12 routes in **(proposed)** `research/inv-004-lost-tick-campaign.md` + update to `docs/known_unknowns.md` and `research_log.md`.
- **Outcomes:**
  - *Success:* `sor2_stage_dma_loses_tick(words, display_on)` at `5,200` words predicts every reference lag tick on all 12 routes (`0` false positives, `0` false negatives).
  - *Failure:* One or more frames disagree; isolate the exact first tick, DMA word counts, and VBlank flags, verify whether a single adjusted word threshold separates all observed events or whether combined VBlank DMA word sum is required, and escalate to Colin if any rule adjustment beyond the approved D-107 data predicate is needed.
  - *Inconclusive:* Reference trace lacks per-VBlank object-DMA word logging on a mismatching tick; add 5 lines of host-only trace output in `build/` and rerun that single route.
- **Stopping rule / bounded scope:** Stop immediately after scanning the finite 12 `M2.2a` routes (and isolating the first counterexample if any); never tune thresholds blindly against native runs.
- **How each outcome changes the plan:** Confirms or updates the exact lost-tick predicate asserted by `M2.2c-host` across full-campaign native parity runs (and later repeated on JP/EU in `M2.3-region`).
- **Blocked tasks vs. work proceeding meanwhile:** Blocks `M2.2c-host`. `M2.2c-branches`, `M2.2c-lift`, `M2.2c-parity`, `M2.2c-coverage`, `M1.1`, and `TOOL-001` proceed in parallel.

### INV-005 Specify residency and shared-drive ownership

- **Question & why it matters:** What exact ordered `.PAK` residency table, `sat_pak` directory/FAD indexing design, and single-CD-head arbitration schedule allow `SOR2.BIN` to play from boot -> menus -> character select -> Stages 1–8 (including Stage 8's `208.4 KiB` section `OBJ*.PAK` swaps and mid-stage `160 KiB` Player 2 joins) -> `ENDING.PAK` -> `MENU.PAK` -> new game on stock 2 MiB Low WRAM (`508 KiB` stage region + `2 × 160 KiB` player slots + `128 KiB` ADPCM prefetch ring) with zero unmapped reads, zero BGM starves, zero live-play directory stalls, and optional 4 MiB RAM-cart (`2,036 KiB`) acceleration (`A06`)?
- **Existing evidence & competing explanations:** `sor2_sat_main.c::load_packs` currently loads Stage 1 statically at boot. `M2.2a` proved post-ending attract/menus unpack 6 LZ streams present only in `MENU.PAK`/`STG1.PAK`, requiring `MENU.PAK` reload after `ENDING.PAK`. Audit `1042f08` (`A06`) uncovered two additional `src/common/sat_pak.c` defects: `#define DIR_ENTRIES 48` (which truncates `/AUDIO/` once trilogy `.ADP` streams exceed 46 files) and single-directory `s_dir_name[16]` caching (which evicts `AUDIO/` whenever `SOR2/*.PAK` is looked up, causing a ~9-frame synchronous `cdfs_filelist_read` stall on the next music start). Competing CD arbitration designs during live play (mid-stage P2 join & section `OBJ*.PAK` loads while BGM streams): (1) pause CD `disk_play` stream selector cleanly while `128 KiB` Low WRAM ring (`~4.1 s`) + `64 KiB` SCSP FIFO (`~1.5 s` = `~5.6 s` total buffer) sustains BGM, read the `58–208 KiB` pack in bounded sector chunks (or at the section fade/transition boundary where source already pauses), then resume `disk_play` at the saved stream sector; vs. (2) load section `OBJ*.PAK` strictly during `sor2_area_setup` (`$00910C` display-off/fade transition) and load P2's `160 KiB` `P_*.PAK` at P2 character-select / join transition using pre-cached FAD tables (zero directory reads after boot).
- **Smallest useful inspection:** Replay the 12 `M2.2a` route data/LZ/art access traces in chronological tick order against a Python state-machine simulator of the `508 KiB` stage region and `2 × 160 KiB` player slots to verify every transition point (`$FFFC02` mode, `$FFFC42` stage, `$FFFC44` area/section, P1/P2 `$FFEF0C`/`$FFF00C` kind), peak sector-rounded bytes, and exact frame windows (fade/display-off vs. live play) where each pack is first read.
- **Required inputs, tools, environment, and access:** `tools/pack/{sor2_layout.json,pack_sor2.py}`, `research/m2.1b-sor2-packer.json`, `research/m2.2a-sor2-enumeration.json`, `src/common/{sat_pak.c,sat_pak.h,sat_audio.c,sat_manifest.h}`, `src/sor2/game/{sor2_data.c,sor2_flow_area.c}`, `src/sor2/saturn/sor2_sat_main.c`, `./invenv.sh` (Host read-only; optional 1 bounded CD-timed Mednafen probe only if existing `M0.3`/`M2.1b` CD transfer rates leave P2-join buffer margin uncertain).
- **Evidence to collect & where to record it:** Complete ordered state-transition residency table, boot-time FAD table sizing (supporting `>= 128` files per directory / manifest-backed FAD lookup with zero runtime directory reads), CD selector arbitration state machine, and 4 MiB cart cache layout (`0x02400000`–`0x027FFFFF`) in **(proposed)** `research/inv-005-residency-contract.md` + `research_log.md`.
- **Outcomes:**
  - *Success:* Every chronological access on all 12 routes resolves to a resident pack within `508 KiB` / `160 KiB` budgets, boot-time FAD caching eliminates runtime directory reads (`0` eviction stalls, `>= 128` `/AUDIO/` capacity), and `~5.6 s` BGM buffer covers the worst-case `208.4 KiB` (`105` sectors, `< 0.7 s` at 2× CD) pack read with wide margin.
  - *Failure:* An observed transition reads an LZ stream or object tile before its transition hook fires, or exceeds `508 KiB` simultaneously; adjust pack assignment in `sor2_layout.json` or hook point before coding `M2.3-load`.
  - *Inconclusive:* Host arithmetic shows `< 2 s` BGM FIFO margin during a live-play P2 join; specify the exact CD-timed Mednafen contention test that `M2.3-load` must pass first.
- **Stopping rule / bounded scope:** Stop once the chronological route simulator passes 100% of accesses on all 12 routes and the `sat_pak` / `sat_audio` CD-arbitration API contract is written.
- **How each outcome changes the plan:** Freezes the `sat_pak` API, FAD directory table size, and transition hooks implemented in `M2.3-load` (and reused by `M1.3-gallery`, `M3.3`, `M4.3`).
- **Blocked tasks vs. work proceeding meanwhile:** Blocks `M2.3-load`. All `M2.2c-*`, `M1.1`, `M1.2`, `TOOL-001`, `M2.3-video`, and `INV-001`–`INV-004` tasks proceed in parallel.
- **Result (2026-12-09, Host): success.** [Record](../research/inv-005-residency-contract.md) (D-125). All 12 routes pass in tick order, plus 9 supplementary routes. The worst live read is 157,696 B, not 208.4 KiB, because the next section's objects are preloaded one pack at a time. 2.095 s of BGM remain after it (1 s seek allowance).

---

## Tooling task contracts

### TOOL-001 Restore Python lint format and type gates

- **Purpose & requirement served:** Restore green execution of the repository's documented Python static checks (`./invenv.sh ruff check .`, `./invenv.sh ruff format --check .`, `./invenv.sh mypy` in `README.md:22-25`) across active `tools/` and `tests/`, fixing real type defects (`tools/pack/verify_sor2_packs.py`) and eliminating baseline noise (`A07`, Requirement `R10`).
- **Current status & readiness:** `Ready` (all prerequisites `ENV-001` and `M0.1` are `Done`; zero open product questions).
- **Scope, explicit exclusions, and expected deliverables:**
  - *In scope:* Configure `pyproject.toml` `[tool.ruff]` `extend-exclude` for archived pre-pivot analysis scripts under `research/experiments/` (keeping `research/` immutable history untouched); fix all `254` `mypy --strict` errors across `34` files in `tools/` and `tests/` (notably variable-type shadowing in `tools/pack/verify_sor2_packs.py:87-157`, untyped test helpers, and explicit re-exports); fix all `840` `ruff check` issues and `68` `ruff format` files in `tools/` and `tests/` without changing CLI behavior or output schemas.
  - *Exclusions:* Do not alter C sources (`src/`, `saturn/`, `tests/parity/`), do not install new dependencies (`uv.lock` unchanged), do not change JSON/TSV output schemas of packers or decomp tools, and do not modify `tools/decomp/verify_coverage.py` functional semantics before `M2.2c-coverage` (coordinate file lock if `M1.1` or `M2.2c-coverage` is active).
  - *Deliverables:* Updated `pyproject.toml` and clean `tools/**/*.py` + `tests/unit/*.py` passing all four `README.md` commands.
- **Relevant files, modules, interfaces, and reference documents:** `pyproject.toml`, `README.md`, `tools/pack/verify_sor2_packs.py`, `tools/{audio,decomp,disc,genesis,host_ref,pack,saturn,z80}/*.py`, `tests/unit/*.py`.
- **Prerequisites & dependency IDs:**
  - `ENV-001` (`Done`): Provides locked `.venv` (`ruff`, `mypy`, `pytest`) and `./invenv.sh`.
  - `M0.1` (`Done`): Settled post-quarantine `tools/host_ref/` Python module paths.
- **Concrete implementation guidance:**
  1. Add `extend-exclude = ["research/experiments"]` under `[tool.ruff]` in `pyproject.toml` so archived `EXP-0001`–`EXP-0100` one-off scripts are preserved untouched.
  2. Repair `tools/pack/verify_sor2_packs.py` first (rename loop/local variables where `str` variables are reassigned `int` or `bytes` at lines 87–157) and run `pytest -q tests/unit/test_pack_sor2.py`.
  3. Resolve remaining `mypy` strict errors (`dict[str, Any]` type parameters, `assert insn is not None` narrowing in `tests/unit/test_decomp.py`, explicit `__all__` or direct imports for `read_ctx`, `assemble`, `Kernels`), then apply `ruff check` fixes and `ruff format tools tests`.
- **Observable acceptance criteria:**
  - `UV_NO_SYNC=1 ./invenv.sh pytest -q` passes 100% (`>= 498` passed, `0` failed).
  - `UV_NO_SYNC=1 ./invenv.sh ruff check .` exits `0` (`0` errors).
  - `UV_NO_SYNC=1 ./invenv.sh ruff format --check .` exits `0` (`0` files would be reformatted).
  - `UV_NO_SYNC=1 ./invenv.sh mypy` exits `0` (`Success: no issues found`).
  - `V2` (`callgraph`) and `V4` (`sor2_m22c queue`) produce byte-identical JSON/TSV outputs before and after `TOOL-001`.
- **Validation commands & expected results:** Run all four commands in `V1` plus `V2`, `V4`, and `V7`; all exit `0` with unchanged functional outputs.
- **Failure cases, compatibility concerns, and recovery needs:** An automated `ruff --unsafe-fixes` rewrite could subtly alter Python semantics (e.g., generator/dict comprehension scoping); avoid `--unsafe-fixes` or review every hunk line-by-line and verify `V1`/`V2`/`V4`/`V7` hashes.
- **Known uncertainties & replanning conditions:** None; scope is strictly static typing and formatting of existing host Python code.

---

## SoR2 task contracts

### M2.2c-branches Lift truncated intra-routine gameplay branches and wire lifted handlers

- **Purpose & requirement served:** Eliminate the **60 route-observed USA/export code blocks** hidden behind intra-routine `sor2_outside_slice` calls inside already-tagged `M2.2b` `@routine` files, wire the **8 already-lifted handlers** missing `case` arms in C dispatchers (done in `10d99f5`: six new `case` lines; `$01CC2C`/`$01CE98` already ran through the enemy dispatcher's A2 hand-off), and deduplicate `@routine $018D9A` (done in `aa541ca`) (`A02`, `A03`, `D-120`, Requirements `R1`, `R4`).
- **Current status & readiness:** `In progress` (prerequisite `M2.2b` is `Done`; dispatcher wiring landed in `10d99f5` and `@routine $018D9A` deduplication landed in `aa541ca`; the 60 intra-routine blocks remain and directly unblock `M2.2c-lift`'s `$00841A` -> `$003510` dependency).
- **Scope, explicit exclusions, and expected deliverables:**
  - *In scope:*
    1. **18 observed background-scroll handlers** at jump site `$003176` (table `$003178`) currently hitting `default: sor2_outside_slice(handler)` in `src/sor2/game/sor2_flow_scroll.c:164`: `$003332`, `$003344`, `$003354`, `$003448`, `$0034A4`, `$0034B6`, `$003510`, `$00352C`, `$00354E`, `$003596`, `$003616`, `$0036C4`, `$0036D8`, `$0036E2`, `$003776`, `$0037B6`, `$0037C0`, `$0037F2` (place cold helpers in **(proposed)** `src/sor2/game/sor2_bg_scrolls.c` with `SOR2_COLD_CODE`, keeping hot Stage 1 `sor2_flow_scroll.c` `-O2` clean!).
    2. **34 observed area-setup handlers** at jump site `$009382` (table `$0098DC`) currently hitting `default: sor2_outside_slice(handler)` in `src/sor2/game/sor2_flow_area.c:361`: `$0099FC`, `$009AEE`, `$009B6E`, `$009B76`, `$009BA6`, `$009BBA`, `$009BCC`, `$009BD4`, `$009C28`, `$009C9C`, `$009CBE`, `$009D5A`, `$009D88`, `$009DAC`, `$009DF4`, `$009E68`, `$009ED4`, `$009F26`, `$009F2A`, `$009FBE`, `$009FC6`, `$00A03A`, `$00A0AE`, `$00A0B6`, `$00A0B8`, `$00A0DA`, `$00A0EC`, `$00A0F0`, `$00A17A`, `$00A1AA`, `$00A220`, `$00A252`, `$00A266`, `$00A278`, **plus** the Stage 8 completion -> ending branch **`$008234`** at `sor2_flow_area.c:421` (place cold helpers in **(proposed)** `src/sor2/game/sor2_area_setups.c` with `SOR2_COLD_CODE`).
    3. **Duel character-select stage/options continuation `$006B3A`** at `src/sor2/game/sor2_menu_select_screen.c:213` (observed on `duel` route tick `1638`).
    4. **6 observed attract/intro & story-text continuation blocks:** `$02345A`, `$02349E`, `$022FB2` in `src/sor2/game/sor2_intro_screens.c:266-272` (`@routine $022F34`) and `$023BA2`, `$023C46`, `$023D50` in `src/sor2/game/sor2_intro_text.c:190-200` (`@routine $02391E`).
    5. **8 missing dispatcher `case` arms for already-lifted functions:**
       - `src/sor2/game/sor2_flow_area.c:396`: wire `case 0x00845Cu: sor2_area_walk_off(d3); break;` and `case 0x008510u: sor2_end_fade(d6, d7, a6); break;`.
       - `src/sor2/game/sor2_enemy_dispatch.c:281`: wire `case 0x01CC2Cu:` and `case 0x01CE98u:` to their existing lifted functions in `sor2_game.h`.
       - `src/sor2/game/sor2_item_pass.c:54`: wire `case 0x01BCB6u:`, `case 0x01E050u:`, `case 0x01F0BEu:`, and `case 0x01F340u:` to their existing lifted functions in `sor2_game.h`.
    6. **Deduplicate `@routine $018D9A`:** Remove the duplicate `@routine $018D9A` tag from `static void place_part` in `src/sor2/game/sor2_spawn_parts.c:82` and call `sor2_part_moves.c`'s exported `$018D9A` implementation (or tag `@inside` if inlined, verifying `018D9A` and `018C54` parity specs both pass).
    7. Update/add multi-stage parity specs/sweeps for `003162.c`, `00910C.c`, `008188.c`, `0069BE.c`, `022F34.c`, `02391E.c`, `00DD8A.c`, `010AF0.c`, `018D9A.c`, `018C54.c`.
  - *Exclusions:* Japanese-only Kanji/intro branches (`$0242BE`, `$023948`, `$024282` -> `M2.3-region`), `$040000+` sound driver (`M2.3-audio`), never-observed USA routines (`M2.2c-coverage`), and the 3 `m22c-w3h-wip` area-end walk routines (`$008550`, `$00841A`, `$008626` -> `M2.2c-lift`).
  - *Deliverables:* New cold C modules, wired dispatchers, deduplicated `$018D9A`, updated parity specs passing `V5` and `V6`.
- **Relevant files, modules, interfaces, and reference documents:** `src/sor2/game/{sor2_flow_scroll.c,sor2_flow_area.c,sor2_menu_select_screen.c,sor2_intro_screens.c,sor2_intro_text.c,sor2_enemy_dispatch.c,sor2_item_pass.c,sor2_part_moves.c,sor2_spawn_parts.c,sor2_game.h}`, **(proposed)** `src/sor2/game/{sor2_bg_scrolls.c,sor2_area_setups.c}`, `tests/parity/sor2/{003162,00910C,008188,0069BE,022F34,02391E,00DD8A,010AF0,018D9A,018C54}.c`, [m2.2b-lifting-guide.md](m2.2b-lifting-guide.md).
- **Prerequisites & dependency IDs:**
  - `M2.2b` (`Done`): Supplies the outer Stage 1 dispatcher files, `sor_fiber`, and parity harness.
- **Concrete implementation guidance:**
  - **Keep hot files hot:** `sor2_flow_scroll.c` (`$003162`) and `sor2_flow_area.c` (`$008188`, `$00910C`) purposefully omit `SOR2_COLD_CODE` because `$003162` and `$008188` are in Stage 1's `hot_99` (`D-115`, `cold_code_not_hot` gate clause in `tools/decomp/sor2_m22b.py:219`). Put all Stages 2–8 handlers in new `SOR2_COLD_CODE` `.c` files (`sor2_bg_scrolls.c`, `sor2_area_setups.c`) and call them from the switch statements so `cold_code_not_hot` stays green and High WRAM stays compact!
  - Disassemble each target directly from `local/inputs/streets-of-rage-2-usa.md` via `./invenv.sh python -m tools.host_ref.m68k.listing local/inputs/streets-of-rage-2-usa.md 0xSTART 0xEND`. Note `sor2_area_setup` (`$00910C`) passes `d3` and `palette` into the shared tail `area_start` (`$00A482`, `sor2_flow_area.c:251`); export `sor2_area_start_tail(uint8_t d3, uint32_t palette)` if placed in `sor2_area_setups.c`.
  - For `00910C.c` and `$008234` (which cross multiple frame waits), test both pre-wait/sub-handler specs and `V6` (`sor2_native_run.sh`).
- **Observable acceptance criteria:**
  - Zero route-observed targets across all 41 indirect jump sites in `build/m22c/scope/*.targets` lack a C `case` arm (except `$00841A`, `$008550`, `$008626`, which belong to `M2.2c-lift`).
  - Zero route-observed literal PCs in `build/m22c/scope/*.first` hit `sor2_outside_slice(...)` inside `sor2_flow_area.c`, `sor2_flow_scroll.c`, `sor2_menu_select_screen.c`, `sor2_intro_screens.c`, or `sor2_intro_text.c`.
  - `@routine $018D9A` appears in exactly one file in `src/sor2/game/`.
  - `cold_code_not_hot` check passes (`0` `hot_99` entries in `SOR2_COLD_CODE` files).
  - `V5` passes on all touched/added parity specs with rejected mutants, and `V6` (`sor2_native_run.sh`) ends `native run: PASS`.
- **Validation commands & expected results:** `V5` on `ENTRIES="003162 00910C 008188 0069BE 022F34 02391E 00DD8A 010AF0 018D9A 018C54"` (plus any new `@routine` helper specs) -> `parity: PASS`; `V6` -> `native run: PASS`; `V1` (`pytest -q`) -> `498 passed`.
- **Failure cases, compatibility concerns, and recovery needs:** Some `$0098DC` area-setup handlers unpack stage-specific LZ streams (`STG2..8.PAK`, `ENDING.PAK`); `sor2_parity.sh` opens only `CORE_US.PAK` unless LZ packs are opened (note `sor2_native_run.c` opens all packs in `PACK_DIR`). Where a handler calls `sor2_decompress`, test its logic/DMA-queue setup with parity sweeps or through `sor2_native_run` with all packs open.
- **Known uncertainties & replanning conditions:** If any `$003178` background-scroll handler writes VSRAM column-scroll tables (`$FFEBB0`), `V5`/`V6` will verify exact WRAM/VDP-port writes on the host immediately while `M2.3-video` later renders column scroll on VDP2.

### M2.2c-lift Complete observed gameplay routines

- **Purpose & requirement served:** Finish and verify the final **3 route-observed gameplay routines** remaining in `research/m2.2c-lift-queue.tsv` (`$008550`, `$00841A`, `$008626`) and wire them into `sor2_area_flow` (`$008188`), bringing `sor2_m22c.py queue` `to_lift` to `0` (`A02`, `A04`, Requirements `R1`, `R4`).
- **Current status & readiness:** `Blocked` on `M2.2c-branches` (unmerged draft exists on branch `m22c-w3h-wip` commit `493bc1b`, which proved `$00841A` reaches `$003510` in `sor2_flow_scroll.c` owned by `M2.2c-branches` and touches `sor2_flow_area.c`). Ready immediately once `M2.2c-branches` merges.
- **Scope, explicit exclusions, and expected deliverables:**
  - *In scope:* Reconcile and complete `m22c-w3h-wip` (`493bc1b`: `src/sor2/game/sor2_area_end_walks.c`, `tests/parity/sor2/{00841A,008550,008626}.c`), applying `@dead $FFFC32 $FFFC39` per Colin's `D-121` decision (`e183599`, which resolves `$008550`'s `$FFFC37` difference across plain and all 7 sweeps), resolve the remaining parity items (the 3 unreached `$008550` line-up button mutants; `$008626`'s long multi-wait loop replay/capture bound; `$00841A`'s `$FFEF6C` difference and `$003510` scroll call), and add `case 0x00841Au:`, `case 0x008550u:`, and `case 0x008626u:` to `sor2_area_flow` in `src/sor2/game/sor2_flow_area.c`. Update `research/m2.2c-lift-queue.tsv` to `0` remaining rows.
  - *Exclusions:* Do not reconstruct a virtual 68000 register array to satisfy `$FFFC37`—thread only the true `uint16_t d6` / `sor2_left_t` return value left by the last callee (`sor2_stage_frame` pattern from `M2.2b`, `known_unknowns.md` line 71). Excludes sound driver (`$040000+`) and unobserved static-only entries (`M2.2c-coverage`).
  - *Deliverables:* Merged `sor2_area_end_walks.c` (`SOR2_COLD_CODE`), updated `sor2_flow_area.c` / `sor2_stage_dispatch.c` / `sor2_item_pass.c` `D6.W` return contract if needed, passing specs `00841A.c`, `008550.c`, `008626.c`, empty `research/m2.2c-lift-queue.tsv` (`to_lift = 0`), and clean deletion of merged branch `m22c-w3h-wip`.
- **Relevant files, modules, interfaces, and reference documents:** Branch `m22c-w3h-wip` (`493bc1b`), **(proposed from WIP)** `src/sor2/game/sor2_area_end_walks.c`, `src/sor2/game/{sor2_flow_area.c,sor2_stage_dispatch.c,sor2_item_pass.c,sor2_game.h}`, **(proposed from WIP)** `tests/parity/sor2/{00841A,008550,008626}.c`, `research/m2.2c-lift-queue.tsv`, [m2.2b-lifting-guide.md](m2.2b-lifting-guide.md).
- **Prerequisites & dependency IDs:**
  - `M2.2b` (`Done`): Base slice and parity harness.
  - `M2.2c-branches`: Supplies `$003510` in `sor2_flow_scroll.c` (called during `$00841A`'s walk loop) and finishes `sor2_flow_area.c` edits so the two tasks never collide on `sor2_flow_area.c`.
- **Concrete implementation guidance:**
  1. Inspect `git show 493bc1b` to reuse the drafted C and specs.
  2. For `$008550` (`$FFFC36`–`$FFFC37` saved `D6.W` in `end_fade_clear` -> `$008812`): trace on the 68000 (`listing.py` / `NR_BREAK=008812`) which callee inside `$008790`/`$0087A8` (`sor2_walk_in_frame`: `sor2_player_tick_free`, `sor2_life_step`, `sor2_item_pass`, `sor2_scroll_camera`, `sor2_scroll_background`) writes `D6.W = $0081`, and return `sor2_left_t` from `sor2_walk_in_frame` (also check `sor2_area_walk_off` at `sor2_flow_area.c:143`, whose comment already noted later stages leave non-`$FFFF` `D6.W` there!).
  3. For `$008626` (exceeding per-call `replay_run` instruction/wait cap under `@through-waits`): check whether `$008626`'s pre-wait setup + post-loop captures or a bounded `@sweep` reducing the walk distance/timer tests every branch in `sor2_parity` while `M2.2c-host` verifies the full multi-hundred-frame walk in `sor2_native_run`.
  4. For `$00841A`: diagnose the `$FFEF6C` difference with `$003510` now present from `M2.2c-branches`.
- **Observable acceptance criteria:**
  - `V4` (`sor2_m22c queue`) reports `lifted 606, to_lift 0`.
  - `V5` passes on `ENTRIES="00841A 008550 008626 008188 00845C 0087A8"` with `0` diffs and all mutants rejected.
  - `V6` (`sor2_native_run.sh`) passes (`native run: PASS`), ensuring the `sor2_walk_in_frame` `D6.W` return does not regress Stage 1 (`15,490` ticks), `join`, or `nohold`.
- **Validation commands & expected results:** `V4` -> `to_lift 0`; `V5` -> `parity: PASS`; `V6` -> `native run: PASS`. If Docker/local packs are available, record updated `SOR2 __end` via `V8`.
- **Failure cases, compatibility concerns, and recovery needs:** Changing `sor2_walk_in_frame` / `sor2_area_walk_off`'s `end_fade_clear` `D6.W` argument could alter Stage 1 tick `8946` (`known_unknowns.md` line 71) if Stage 1's path doesn't return `0xFFFFu`; running `V6` immediately catches any Stage 1 `$FFFC36` regression.
- **Known uncertainties & replanning conditions:** If `$008626` cannot complete a full 68000 walk loop within `replay_run.c`'s hard instruction limit without `@unreplayable`, verify all pre-wait and bounded-distance sweep branches with rejected mutants in `008626.c` and mandate tick-exact Stage 2 area-end walk verification in `M2.2c-host`.

### M2.2c-parity Close sound-request replay evidence gaps

- **Purpose & requirement served:** Close the remaining `D-118` sound-request replay/spec gaps: clean the **5 remaining stale pre-D-118 spec comments** (`c22064f` committed the 14 `m22c-w3j-wip` specs), add the missing kind-`$14` pair-removal `A2`-continuation sweep, and verify/isolate `00F6D0.c`'s frame-wait `@unreplayable` captures (`A04`, `A05`, `D-118`, Requirement `R4`).
- **Current status & readiness:** `In progress` (prerequisite `M2.2b` is `Done`; the 14 `m22c-w3j-wip` specs landed in `c22064f`; 5 stale-note specs + kind-`$14` continuation sweep remain). Ready to finish immediately in Wave 0.
- **Scope, explicit exclusions, and expected deliverables:**
  - *In scope:*
    1. Run `V5` on the 14 dirty working-tree specs (`00CA26`, `00CDB2`, `013954`, `01603E`, `016A9C`, `0181D4`, `018B44`, `018E74`, `01A376`, `01C004`, `01CBDA`, `01CCEE`, `01F0FE`, `02063A`); refine any surviving mutant or failing sweep per `412c567`'s commit note, integrate cleanly, and delete merged branch `m22c-w3j-wip`.
    2. Audit and update the 5 remaining specs still containing pre-D-118 non-replay notes (`00574C.c`, `005A42.c`, `00762C.c`, `00E356.c`, and `008188.c`—coordinate `008188.c` after `M2.2c-branches`!), adding sweeps/mutants for any newly replayable `$01xx`/`$02xx` branches (note `008188.c` line 13 still says "most replays end in its sound `$010B`, which the reference cannot replay"!).
    3. Add a sweep on `00DD8A.c` (or `01D1F8.c`) exercising `sor2_enemy_dispatch.c`'s continuation from the `A2` returned after kind-`$14` pair removal (`research_log.md` Wave 2 note) with a discriminating mutant.
    4. Inspect `00F6D0.c` (the sole remaining `@unreplayable` spec, 58 frame-wait skips) to confirm >=50% of captures replay with rejected mutants on every branch and accurate notes.
  - *Exclusions:* Do not edit `src/sor2/game/*.c` unless `V5` uncovers a genuine lifted-C defect (like `$00B5E0`'s `A6` in `D-118`); if found, hand the minimal C fix to the coordinator / `M2.2c-branches` owner rather than making uncoordinated C edits.
  - *Deliverables:* Clean `git status` on `main`, verified hardened parity specs in `tests/parity/sor2/`, deleted `m22c-w3j-wip` branch, and a shard-parallel full-suite `V5` summary report.
- **Relevant files, modules, interfaces, and reference documents:** `tests/parity/sor2/{00CA26,00CDB2,013954,01603E,016A9C,0181D4,018B44,018E74,01A376,01C004,01CBDA,01CCEE,01F0FE,02063A,00574C,005A42,00762C,008188,00E356,00F6D0,00DD8A}.c`, `tests/parity/sor2_parity.sh`, `docs/discoveries.md` (`D-118`).
- **Prerequisites & dependency IDs:**
  - `M2.2b` (`Done`): Base parity harness and `--device-reads` support (`D-118`).
- **Concrete implementation guidance:**
  - Step 1 MUST run `CAPS_CACHE="$PWD/build/m22c/caps" ENTRIES="00CA26 00CDB2 013954 01603E 016A9C 0181D4 018B44 018E74 01A376 01C004 01CBDA 01CCEE 01F0FE 02063A" tests/parity/sor2_parity.sh build/m22c/parity-w3j` directly on the main checkout's dirty working tree (using an isolated output dir, never touching `build/m22c/parity-w3chk*`).
  - Defer editing `008188.c` and `00DD8A.c` until `M2.2c-branches` merges its `sor2_flow_area.c` and `sor2_enemy_dispatch.c` case additions (or pass the `008188.c`/`00DD8A.c` spec patch to the coordinator at `M2.2c-branches` merge).
- **Observable acceptance criteria:**
  - `git status --porcelain` has `0` dirty files in `tests/parity/sor2/`.
  - All 14 `m22c-w3j-wip` specs + the 5 stale-note specs + `00F6D0.c` + the kind-`$14` `A2` continuation sweep pass `V5` with `0` diffs and `100%` of listed mutants rejected.
  - Zero specs in `tests/parity/sor2/` claim `$01xx`/`$02xx` sound requests cannot replay.
- **Validation commands & expected results:** `V5` on all modified entries -> `parity: PASS`, `0` surviving mutants.
- **Failure cases, compatibility concerns, and recovery needs:** Newly replayed post-sound-request code paths may expose a latent C bug (as `D-118` found in `$00B5E0`); preserve the failing capture `.caps` file, fix the C routine via coordinator, and add a regression mutant.
- **Known uncertainties & replanning conditions:** None beyond potential latent C bugs uncovered by newly replayed branches.

### M2.2c-coverage Close reachable gameplay ownership

- **Purpose & requirement served:** Upgrade `tools/decomp/verify_coverage.py` to enforce `INV-001`'s complete ownership/trap/dispatcher rules (`V12`) and lift every reachable unobserved USA gameplay routine identified among the `391` never-observed game entries and Category 3 unobserved branches (`A01`–`A03`, Master Plan §1.2 Rule 2, §5.2, Requirement `R1`).
- **Current status & readiness:** `Blocked` on `INV-001`, `M2.2c-branches`, and `M2.2c-lift`.
- **Scope, explicit exclusions, and expected deliverables:**
  - *In scope:*
    1. Upgrade `tools/decomp/verify_coverage.py` (and `tests/unit/test_decomp.py`) to verify:
       - Every one of the `2,112` USA game entries (`< $040000`) + `$00046A` maps to a unique `@routine` owner, a validated `@inside` shared-body owner, an explicitly proven non-code data false-positive record in `research/m2.2c-coverage.tsv`, or an explicitly scoped deferred regional boundary (`$0242BE`, `$023948`, `$024282` owned by `M2.3-region`);
       - `$040000+` (`120` sound-driver entries) are reported under a separate `--allow-deferred-sound` / `M2.3-audio` ledger bucket (never faked as `@stub` or silently dropped from the `2,232` denominator);
       - **Fail closed** on duplicate `@routine` tags, stray tags not in the manifest/entry ledger, any ROM/dynamic jump-table target missing from its C dispatcher, or any `sor2_outside_slice` call reachable on a valid branch/table slot (allowing only documented out-of-bounds table guards).
    2. Lift all reachable unobserved USA gameplay routines surfaced by `INV-001` (including Category 3 branches already visible in code: `$01022A` Duel stage-`$0C` wall check in `sor2_duel_round.c:72`; player state handlers `$00B148`, `$00B256`, `$00B3A6` in `sor2_stage_dispatch.c:66`; `$01A8CC` in `sor2_kind20_start_state.c:104`; `$013244` in `sor2_kind38_grab.c:39`; `$01EE12` in `sor2_kind48_move_up.c:46`; `$0244C0` in `sor2_story_lines.c:63`; plus reachable entries from `M2.2a` batches 16–21), each with synthetic/swept parity specs (`V5`). If `INV-001` identifies `> 25` new C functions to lift, publish their callee-first sub-batch assignment table in `TASKS.md` before parallel lifting.
  - *Exclusions:* `$040000+` sound driver (`M2.3-audio`) and JP-only Kanji/story routines (`M2.3-region`). Never credit `sor2_outside_slice` as coverage.
  - *Deliverables:* Upgraded `tools/decomp/verify_coverage.py` + unit tests (`V1` clean, including `ruff` and `mypy`), tracked `research/m2.2c-coverage.tsv`, lifted C files (`SOR2_COLD_CODE`) + parity specs (`V5`), and zero reachable USA gameplay `sor2_outside_slice` traps.
- **Relevant files, modules, interfaces, and reference documents:** `tools/decomp/verify_coverage.py`, `tests/unit/test_decomp.py`, **(proposed)** `research/m2.2c-coverage.tsv`, `src/sor2/game/{sor2_duel_round.c,sor2_stage_dispatch.c,sor2_kind20_start_state.c,sor2_kind38_grab.c,sor2_kind48_move_up.c,sor2_story_lines.c,sor2_enemy_dispatch.c,sor2_item_pass.c,sor2_game.h}`, `tests/parity/sor2/*.c`.
- **Prerequisites & dependency IDs:**
  - `INV-001`: Supplies the `2,232`-entry classification and enforceable ownership rules.
  - `M2.2c-branches`: Clears the 60 route-observed intra-routine `sor2_outside_slice` sites and 8 missing dispatcher cases first.
  - `M2.2c-lift`: Clears the last 3 observed queue entries first so observed vs. unobserved sets are cleanly partitioned.
- **Concrete implementation guidance:**
  - Write synthetic unit tests in `tests/unit/test_decomp.py` first covering all five negative rejection cases: (1) missing routine owner, (2) duplicate `@routine` tag across two files, (3) stray `@routine` address outside manifest, (4) `@routine` function body calling `sor2_outside_slice` outside an annotated `@oob-guard` default arm, and (5) jump-table target missing from dispatcher `switch`.
  - For routines never reached on the 12 recorded routes (e.g., Duel stage `$0C` `$01022A` or rare grab/player states), construct parity captures either via a short targeted `--script` route (e.g., selecting Duel stage `$0C`) or by sweeping an existing dispatcher/caller capture into that state (`--setreg` / `--poke`).
- **Observable acceptance criteria:**
  - `verify_coverage.py static` (with `--deferred-owner M2.3-audio,M2.3-region` for the explicitly enumerated `120` sound + JP-only entries, and `0` unowned USA gameplay entries) exits `0` and prints exact raw counts summing to `2,232`.
  - Without `--deferred-owner`, `verify_coverage.py static` still exits `1` listing **only** the `M2.3-audio` (`$040000+`) and `M2.3-region` (JP Kanji/intro) entries, proving full-title coverage cannot close prematurely before `M2.3-verify`.
  - All five negative unit-test cases in `test_decomp.py` fail closed as expected.
  - Every newly lifted routine passes `V5` with ASan/UBSan and rejected mutants; `V1` (`pytest`, `ruff`, `mypy` on touched Python) passes.
- **Validation commands & expected results:** `V1` on `tools/decomp/verify_coverage.py tests/unit/test_decomp.py` -> exit `0`; `V2` + `V3` -> `0` unowned USA gameplay entries, `0` reachable gameplay traps; `V5` on new entries -> `parity: PASS`; `V6` -> `native run: PASS`.
- **Failure cases, compatibility concerns, and recovery needs:** Adding unobserved cold routines increases `.text`; compile all new files with `SOR2_COLD_CODE` and check `V8` `footprint.txt` (`__end <= 0x060F8000`). If `__end` approaches within `16 KiB` of `0x060F8000`, trigger High WRAM review (trimming `69.6 KiB` `sor2_probe_t` buffers).
- **Known uncertainties & replanning conditions:** If `INV-001` discovers `> 100` genuinely reachable unlifted gameplay routines among the `391` never-observed entries, split their lifting into 2–4 parallel coordinator-assigned batches before running `M2.2c-host`.

### M2.2c-host Verify integrated campaign logic

- **Purpose & requirement served:** Prove end-to-end native C gameplay composition across all 8 stages, 2P co-op, all 4 characters, Duel, Options, normal-health deaths/continues/game-over, ending credits, and post-ending attract return against the lag-free host reference (`A05`, `A11`, Master Plan §5.2, Requirement `R4`). Closes parent milestone `M2.2c`.
- **Current status & readiness:** `Done` 2026-12-09 at `0ba772c`, Host tier ([record](../research/m2.2c-campaign-parity.md)). Physical sign-off is Colin's.
- **Scope, explicit exclusions, and expected deliverables:**
  - *In scope:* Extend `tests/parity/sor2_native_run.c` and `tests/parity/sor2_native_run.sh` (`V6`) beyond Stage 1 (`15,490` ticks) to run the complete `12`-route `M2.2a` matrix (`2p-ab-brawl`, `2p-ms-air`, `1p-brawl`, `1p-air`, `1p-grapple` full length to ending + post-ending attract; the 4 Stage 1 character routes; `duel`; `continue-gameover`; `options`; `sor2_p2_join`; and `nohold` `45,300`-tick death/continue/initials/best-players->title), comparing every non-stack WRAM byte, full 64 KiB VDP VRAM/CRAM/VSRAM + 24 registers shadow, and every D-107/D-110 lost tick on every frame wait, plus all 5 negative failure cases (`idle`, `mutant`, `norule`, `over`, `under`). Fix any cross-routine register-flow (`sor2_left_t`, `D3`/`D6`/`D7`/`A6`) divergences uncovered during integrated replay.
  - *Exclusions:* Host multi-pack simultaneous loading in `sor2_native_run.c` is allowed here and **does not** certify Saturn `508 KiB` ordered pack residency (`M2.3-load`). Host interpreter boundary execution of `$040000+` sound driver is documented as sound-boundary equivalence and **does not** close `M2.3-audio`.
  - *Deliverables:* Extended `tests/parity/sor2_native_run.c/.sh` (with shard/parallel route execution option so full 12-route verification completes rapidly on multi-core hosts), recorded campaign equivalence artifact **(proposed)** `research/m2.2c-campaign-parity.md` + `.json`, and Saturn link-footprint check (`V8` `footprint.txt` recording `__end`).
- **Relevant files, modules, interfaces, and reference documents:** `tests/parity/{sor2_native_run.c,sor2_native_run.sh}`, `research/m2.2a-routes/*.txt`, `tests/parity/scripts/sor2_p2_{join,idle}.txt`, `src/sor2/game/*.c`.
- **Prerequisites & dependency IDs:**
  - `M2.2c-coverage`: Ensures every reachable USA gameplay routine and dispatcher branch is natively implemented with zero `sor2_outside_slice` traps.
  - `M2.2c-parity`: Ensures per-routine sound-request paths and pair-removal continuations are verified first so host bisection isn't swamped by unit bugs.
  - `INV-004`: Confirms the D-107/D-110 lost-tick predicate across all 12 routes so lag-tick checks are trustworthy.
- **Concrete implementation guidance:**
  - Add a `--routes all|stage1|<list>` mode (or separate `sor2_campaign_run.sh` invoked by `sor2_native_run.sh --full`) that runs the 12 routes in parallel processes (one output log per route, zero shared mutable files) while keeping the fast Stage 1 + `join` + `nohold` smoke mode available for quick inner-loop regression checks.
  - On any divergence at tick `T`, use `sor2_native_run`'s built-in `NR_WATCH=OFFSET` and `NR_BREAK=PC` (`tests/parity/sor2_native_run.c:152-190`) to isolate the exact instruction/register contract (typically a scratch register `D3`/`D6`/`D7`/`A6` carried between passes, as in `known_unknowns.md` lines 70–71), fix the narrowest `sor2_left_t` return contract, add a unit mutant to that routine's spec, and re-run from tick `0`.
- **Observable acceptance criteria:**
  - All 12 `M2.2a` routes + `sor2_p2_join` + `nohold` (`> 700,000` combined ticks across all 8 stages, all 4 characters, 1P & 2P, Duel, Options, Game Over, Ending, and post-Ending attract) complete with **`0` differing WRAM bytes, `0` differing VDP shadow bytes/registers, `0` lost-tick mismatches, `0` `sor2_outside_slice` stops, and `0` pack/device faults**.
  - All 5 negative failure cases (`idle`, `mutant`, `norule`, `over`, `under`) are rejected at their expected ticks.
  - Full `V5` per-routine parity suite and `V1` (`pytest -q`) pass on the final `M2.2c` commit, and `V8` confirms `SOR2.BIN` links with `__end <= 0x060F8000` and zero 68000 runtime symbols.
- **Validation commands & expected results:** Extended `V6` (`full` 12-route matrix) -> `native run: PASS`; sharded full `V5` -> `parity: PASS`; `V1` -> `498+ passed`; `V8` -> `__end <= 0x060F8000`.
- **Failure cases, compatibility concerns, and recovery needs:** Never use `--resync` (`sor2_native_run.c:102`) for acceptance (`--resync` is strictly for diagnostic fault isolation and exits nonzero). Preserve the exact failing route and first differing tick in the log before fixing any divergence.
- **Known uncertainties & replanning conditions:** If an enemy/player pass in Stages 2–8 genuinely depends on uninitialized/carry-over `D3.B` across enemy slots (unlike Stage 1 where 2,238 `D3.B` differences caused `0` state diffs, `known_unknowns.md` line 70), extend `sor2_enemy_dispatch.c` handlers to return `uint8_t d3` where modified.


### M2.3-load Implement campaign residency and optional cache

- **Purpose & requirement served:** Replace the Stage-1-hardcoded pack load in `sor2_sat_main.c:309-339` (`MENU.PAK`, `COMMON.PAK`, `STG1.PAK`, `OBJ1..3.PAK`, `P_AXEL.PAK`, `P_BLAZE.PAK`) with dynamic campaign/character/Duel/ending/menu residency on stock 2 MiB Saturn RAM, optional 4 MiB Extended RAM cart caching, and shared single-drive `.PAK`/`.ADP` arbitration (`R2`, `R3`, `R5`, findings `A05`, `A06`, `A15`).
- **Current status:** `Blocked`.
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Raise `DIR_ENTRIES` in `src/common/sat_pak.c:8` to `>= 128` and eliminate `AUDIO/` vs. `SOR2/` directory-cache thrashing (via dual directory caches or pre-parsed `MANIFEST.BIN` / boot-time FAD lookup per `INV-005`); implement dynamic stage, section-object (`OBJ1..7.PAK`), player (`P_AXEL/BLAZE/MAX/SKATE.PAK`), `ENDING.PAK`, and post-ending `MENU.PAK` reload transitions in `src/sor2/saturn/sor2_sat_main.c` and `src/sor2/game/sor2_data.c`; implement optional 4 MiB RAM cart preload (`0x02400000`–`0x025FCFFF`, `2,036 KiB`, master plan §3.3) with automatic CD fallback; fix `sor2_sat_stop` (`src/sor2/saturn/sor2_sat_main.c:103-114`) so post-renderer-init runtime pack/CRC faults unblank/re-init `dbgio` text and display a visible halt screen (`A15`).
  - *Exclusions:* Do not make any retail feature depend on the 4 MiB RAM cart (`R2`), and do not touch VDP1/VDP2 rendering (`M2.3-video`) or SCSP FM/SFX synthesis (`M2.3-audio`).
  - *Deliverables:* Updated `src/common/sat_pak.{h,c}`, `src/sor2/saturn/sor2_sat_main.c`, `src/sor2/game/sor2_data.{h,c}`, unit test covering `> 48`-file `/AUDIO/` directory lookup, and Mednafen residency/arbitration evidence under `research/m2.3-load.md` (proposed).
- **Relevant files, modules, interfaces & reference documents:** `src/common/sat_pak.{h,c}`, `src/common/sat_spak.c`, `src/common/sat_audio.c`, `src/common/sor_game_mem.h`, `src/sor2/saturn/sor2_sat_main.c`, `src/sor2/game/sor2_data.{h,c}`, `tests/unit/test_sat_common.py`, `docs/sonic_jam_master_plan.md` (§3.2, §3.3), `INV-005` contract (`research/inv-005-residency-contract.md`).
- **Prerequisites & dependency IDs:**
  - `M2.2c`: Complete campaign gameplay logic is required to reach Stages 2–8, mid-stage P2 join, Duel, and Ending→Title transitions on Saturn.
  - `INV-005`: Provides the audited residency state machine, section-eviction window sizes, and single-drive CD block arbitration contract between `sat_pak` and `sat_audio`.
- **Concrete implementation guidance:**
  - In `src/common/sat_pak.c`, increase `DIR_ENTRIES` from `48` to `128` (or `160`; `160 × 24 B = 3.75 KiB` `.bss`), keep at least two resident directory caches (`AUDIO` and active game directory `SOR1`/`SOR2`/`SOR3`) or resolve FAD/size at boot, and return an explicit error code when a directory exceeds `DIR_ENTRIES` instead of silently truncating at `sat_pak.c:55`.
  - Coordinate synchronous `sat_pak_load*` reads with `sat_audio_update()` exactly as specified by `INV-005` (pausing/resuming `.ADP` CD `disk_play` or pre-filling the `32 KiB` SCSP stream ring when display-on mid-stage P2 join or Stage 8 `OBJ` swaps occur).
  - Ensure `g_player_pak[0..1]` (`2 × 160 KiB`), `g_stage_pak` (`508 KiB` shared across `COMMON.PAK`, active `STG*.PAK` / `MENU.PAK` / `ENDING.PAK`, and up to two active `OBJ*.PAK` slices), and `g_core_pak` (`352 KiB`) obey `__end <= 0x060F8000` (`saturn/disc/footprint.x`) with `0` guard-byte overwrites.
  - On `-ss.cart extram4`, verify the 4 MiB RAM cart ID/write probe (`sat_hw_extram_bytes()`), preload immutable `.PAK` files + CRC table into `0x02400000`–`0x025FCFFF`, and serve stage/player transitions by aligned `memcpy` while running identical gameplay code.
- **Observable acceptance criteria:**
  - Every `sor2_data()` / `sor2_unpacked()` lookup across Stages 1–8, all four playable characters, mid-stage P2 character select/join, Duel, Ending (`ENDING.PAK`), and post-credits return to Title (`MENU.PAK`) resolves from currently resident High WRAM (`0` unmapped reads, `0` region guard mutations).
  - Stock 2 MiB (`-ss.cart none`) mid-stage P2 join and Stage 8 section `OBJ*.PAK` load (`<= 208.4 KiB`) incur `0` `.ADP` BGM stream underruns (`starves == 0`).
  - `/AUDIO/` directory lookup succeeds deterministically on an ISO containing `>= 64` files in `/AUDIO/`.
  - Injecting a bad `.PAK` CRC after `sor2_rnd_init()` displays a readable diagnostic halt screen rather than a blank black screen.
- **Validation commands & expected results:**
  - `UV_NO_SYNC=1 ./invenv.sh pytest -q tests/unit/test_sat_common.py` -> passes including `> 48`-entry directory test and High WRAM symbol checks (`V1`).
  - Muted Mednafen `-ss.dbg_cem full` campaign/join/Stage-8 residency runs on both `-ss.cart none` and `-ss.cart extram4` (`V8`, `V10`) -> `0` unmapped lookups, `0` guard-byte changes, `0` audio starves, `__end <= 0x060F8000`, heap high-water `<= 32,768 B`, and positive fault-screen verification under injected bad `.PAK` CRC.
- **Failure cases, compatibility concerns & recovery needs:**
  - If a display-on `OBJ*.PAK` or P2 `P_*.PAK` CD seek starves the `32 KiB` SCSP `.ADP` ring (~0.51 s at 32 kHz stereo 4-bit ADPCM), chunk the `.PAK` read across frames or pre-top the stream FIFO before seeking; never drop to 4 MiB-cart-only operation.
  - If 4 MiB cart verification fails or CRC mismatches on cached copy, disable the cart cache cleanly and fall back to stock CD `.PAK` reads.
- **Known uncertainties & replanning conditions:** Real Satiator / physical CD-block seek latency during concurrent `.ADP` streaming and `208.4 KiB` Stage 8 `OBJ` reads remains emulator-estimated until `M2.3-hardware`.
- **INV-005 (2026-12-09) supersedes figures above.** The rule, stage region layout, `sat_pak` FAD table (192 files a directory), CD arbiter and cart layout are in [the contract](../research/inv-005-residency-contract.md). The stream buffers are the 128 KiB Low WRAM ring (4.096 s) and the 64 KiB Sound RAM FIFO (2.048 s), not a 32 KiB ring. The largest live read is `P_MAX` (157,696 B); the largest Stage 8 object read is 112,640 B. Character select holds all four `P_*.PAK`. Duel holds `STG1` and `STG<n>`. Before closing, run the contract's CD-timed join test.
- **Map-block slot (Colin's decision, 2026-12-09; from `M2.3-video`).** Each area change unpacks the area's map block to `$FF0000` (16–32 KiB: `$1096A0` 22,528 B, `$119D40` 32,768 B, `$1293E0` and `$130698` 32,768 B) and redraws the plane in the same logic tick. From the Low WRAM stage region the copy alone costs about 1,220 of the frame's 3,507 FRT/128 ticks, and those frames run 115–158% (`research/m2.3-video.md`). From High WRAM the same copy costs about a third (8 KiB: 305 vs. 115 ticks). Requirements:
  - **Slot:** one 32 KiB High WRAM buffer that holds the *next* area's map block. Find the room inside `__end <= 0x060F8000` before anything else. Candidates: the probe's 40 KiB frame ring and 12 KiB load array (verification only: smaller, or in the stage region, in retail builds) and cold parts of `g_core_pak`. Record the budget in the INV-005 contract.
  - **Fill:** copy the block from its pack into the slot ahead of its area change, at most 4 KiB a frame (about 150 ticks), only in frames with that much slack. Which block is next comes from the stage's area order: a build-time table per stage (stream address by area), from the route census or the stage's area table.
  - **Use:** `sor2_decompress` / `sor2_unpacked` copy from the slot when the stream is the one it holds, and from the pack otherwise. A wrong or late prediction only costs the copy it does now; the bytes are the same either way.
  - **Acceptance:** on the stock layout (`-ss.cart none`, packs in Low WRAM), whole-route timing on `1p-air` and `2p-ab-brawl` shows `0` late display-on commits at area changes (Stages 2–8), and pictures still match. The host native run still passes. If the frames still miss with the slot, stop and report.
  - **Outcome (Colin's decision, 2026-12-09, D-127):** the slot is in (`27f36323`) and takes ~1,100 ticks off each area change, but the frames stay 2–29% over: the area change rewrites planes A and B whole (4,096 cells, ~1,000 build ticks), and no cut reaches the budget (`research/m2.3-load.md`). The late area-change frames are **accepted as authentic**: the Genesis holds the old picture ~4.4 frames for the same tick, the Saturn one. The `0` late display-on clause is replaced by: late display-on commits at area changes hold the picture at most one frame each, and pictures match.
- **Execution readiness & blockers:** **Blocked** on `M2.2c` and `INV-005`.

### M2.3-video Complete campaign display modes

- **Purpose & requirement served:** Extend the Stage 1 Saturn VDP1/VDP2 renderer (`src/sor2/render/`) to support every *SoR2* Stage 1–8, Duel, intro, menu, and ending visual mode, implement selectable `Smooth` vs. `Original` sprite-limit rendering, and remove the 2,048-frame / 12,288-frame telemetry blind spots (`R3`, `R5`, `R6`, finding `A09`).
- **Current status:** `Done (Emulator)` (2026-12-09, [record](../research/m2.3-video.md)): every display clause passes. The late area-change frames and the VDP1 overruns on them are accepted as authentic after M2.3-load's map-block slot (Colin's decision, D-127): each holds the picture one frame, where the Genesis holds ~4.4.
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Implement Genesis VDP mode-register features exercised outside Stage 1 in `src/sor2/render/sor2_rnd.c`, `sor2_draw.c`, and `sor2_vdp_port.c` — specifically VSRAM 2-cell vertical column scroll (`VDP reg 11 bit 2`, elevator/stage hazards), horizontal cell/line scroll modes, plane windowing/HUD splits, and the `4.6%` of object frames sharing tiles (`M2.1b`, `<= 3,072 B`/frame); implement `Display: Smooth` (no artificial horizontal flicker) vs. `Display: Original` (Genesis 20-sprites / 320-sprite-pixels per scanline culling from `boot_handoff_t`); add lifetime scalar summary counters to `sor2_probe_t` (`min_v1_plot_slack`, `v1_overruns`, `late_display_on_commits`, per-stage `max_busy_ticks`, `lost_ticks_total`) without expanding the `69.6 KiB` `.bss` buffer (`src/sor2/saturn/sor2_sat.h:190-194`, `A09`); revisit Stage 1 whole-plane redraw frames `8992` (`158.0%`) and `13414` (`139.9%`) so dirty/split VDP2 updates bring them within budget if practical without visual tearing.
  - *Exclusions:* Do not add multi-frame display queues (`R3` zero-added-latency rule), and do not alter gameplay logic in `src/sor2/game/`.
  - *Deliverables:* Updated `src/sor2/render/sor2_rnd.{h,c}`, `src/sor2/render/sor2_draw.{h,c}`, `src/sor2/render/sor2_vdp_port.{h,c}`, updated `sor2_probe_t` telemetry in `src/sor2/saturn/sor2_sat.{h,c}`, host VDP-port/draw tests, and multi-stage pixel-comparison evidence against `md_render`.
- **Relevant files, modules, interfaces & reference documents:** `src/sor2/render/{sor2_rnd.h,sor2_rnd.c,sor2_draw.h,sor2_draw.c,sor2_vdp_port.h,sor2_vdp_port.c}`, `src/common/sat_video.{h,c}`, `src/common/boot_handoff.h`, `src/sor2/saturn/{sor2_sat.h,sor2_sat_main.c}`, `tools/saturn/sor2_stage1_pictures.sh`, `docs/sonic_jam_master_plan.md` (§5.1, §8).
- **Prerequisites & dependency IDs:**
  - `M2.2c`: Full-campaign native runs are needed to capture authentic VDP register, VSRAM, CRAM, DMA, and SAT states across Stages 2–8, Duel, and Ending.
- **Concrete implementation guidance:**
  - Preserve atomic VBlank-in commits (`D-056`) and the bottom-row `192–223` VDP1 erase polygon (`M2.2b` review fix) so active-display writes never tear tiles, line-scroll tables, or bottom scanlines.
  - Map Genesis 2-cell vertical column scroll (`VDP reg 11 bit 2`) onto VDP2 `NBG0`/`NBG1` vertical cell scroll table in VDP2 VRAM (`VCTAU`/`VCTAL`), double-buffered across VBlank commits alongside the line-scroll table.
  - Implement `Original` sprite mode directly in `sor2_draw.c` while walking the Genesis SAT link chain: track per-scanline (`0..223`) sprite count (`<= 20`) and pixel count (`<= 320`) in a stack/static `224`-entry byte pair before emitting VDP1 `cmdt` entries; bypass the cap in `Smooth` mode.
  - Keep `sor2_probe_t` `.bss` size `<= 70 KiB` (or shrink `s_load`/`s_v1` once lifetime scalar counters are recorded on every frame) so long 170,000-frame campaign runs cannot wrap out VDP1 plot-overrun or busy-frame evidence.
- **Observable acceptance criteria:**
  - Representative screenshot comparisons across Stages 1–8 (including elevator/column-scroll scenes, boss intros, water/foreground priority splits), Duel, Continue/Best Players, and Ending match the host Genesis renderer (`md_render`) with `0` unintended tile, priority, scroll, or bottom-row trail defects in `Smooth` mode, and reproduce Genesis scanline masking/flicker in `Original` mode.
  - Pad-to-picture timeline remains `<= 0.5` frame above the measured Genesis `0.9962`-frame reference (`1.076` frames baseline), with lifetime `v1_overruns == 0` across full campaign runs.
- **Validation commands & expected results:**
  - Host draw/VDP-port unit & parity checks (`tests/parity/vdp_port_check.sh` and `pytest`) -> `PASS`, all mutants rejected.
  - Muted Mednafen `-ss.dbg_cem full` multi-stage picture and timing runs (`V8`, `V9`, `V10`) -> pixel comparison passes on sampled Stages 1–8/Duel/Ending checkpoints; lifetime `min_v1_plot_slack > 0`, `v1_overruns == 0`, `__end <= 0x060F8000`.
- **Failure cases, compatibility concerns & recovery needs:**
  - Enabling VDP2 vertical cell scroll changes VDP2 VRAM cycle-pattern requirements (`CYCA0`/`CYCB0`); verify CPU VDP2 VRAM write slots (`D-111`) do not collide with VDP2 vertical-cell-scroll fetches on hardware/Mednafen (corrupted fetches manifest as vertical strip jitter).
- **Known uncertainties & replanning conditions:** If Stage 1 frames `8992`/`13414` or analogous later-stage display-on whole-plane transitions still exceed 1 VBlank where the retail Mega Drive itself lags 3.6–6.4 frames (`D-112`), record exact display-on late-frame parity against Genesis overrun ticks for Colin's explicit `M2.3-verify` disposition rather than hiding them with a multi-frame display queue.
- **Execution readiness & blockers:** **Blocked** on `M2.2c`.

### M2.3-audio Integrate complete effects and both audio modes

- **Purpose & requirement served:** Replace `src/sor2/saturn/sor2_sat_sound.c`'s music-only stub (`lines 42-48`, which drops all non-`$0101..$011A` requests) with complete `Streamed` SFX/voices/fade/stop behavior and complete `Synthesized` live YM2612/PSG/DAC playback, refactor the *SoR2* 68000 sound driver (`120` `$040000+` entries) clean of `m68k_t`, validate all **26** `bgm_tables.json` `.ADP` tracks strictly without `PACK_ALLOW_FAIL`, and expose a game-neutral track/SFX audition hook for the Launcher Sound Room (`R1`, `R4`, `R6`, findings `A05`, `A10`, `A11`).
- **Current status:** `Blocked`.
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Implement `INV-003`'s `Streamed` non-music request representation ([contract](../research/inv-003-streamed-effects.md#the-contract-for-m23-audio-streamed-mode)): voices `$02xx` from `SFX.PAK` (entry 5 + xx, one voice slot, always replaces), effects `$04xx`/`$06xx`/`$07xx` live from the native `$040004` effect channels through a Streamed `ym_scsp` variant (one FM channel on 4 slots in 2–9 + 6k, noise on slot 31, header priority rule), `$0000` pause and `$0002` resume of the `.ADP` stream (effects keep playing), `$0001` fade-out (~187 frames on the host); investigate and resolve the 580-sample (`13.2 ms`) L/R stop asymmetry noted in `known_unknowns.md` line 40; refactor `tools/host_ref/sor2_lifted_seed/sor2/sor2_snd*.c` into `src/sor2/` (`m68k_t`-free C covering all `120` `$040000`–`$0417xx` manifest entries) driving `src/audio/ym_scsp.c` and the 68EC000 timed sequencer (`scsp_seq68k`, `D-033`, `D-035`, `D-037`, `D-048`, `D-057`) in the `Synthesized` Sound RAM layout (`src/common/sat_audio_layout.h`); validate all **26** `tools/pack/bgm_tables.json` streams (`S2_00`..`S2_1A`) with `render_bgm_streams.py check` (zero `PACK_ALLOW_FAIL`); expose a clean `sat_audio` / sound-provider table so `LAUNCHER.BIN` (`M1.3-sound`) can audition *SoR2* `.ADP` streams, PCM SFX, and `Synthesized` tracks with full mode-reset handshakes (`0x5351`).
  - *Exclusions:* Slave SH-2 software FM synthesis remains out of scope for v1 (`master plan` §4.2); never link `m68k.h` or `tools/host_ref/` into `src/sor2/` or `src/audio/`.
  - *Deliverables:* Refactored `src/sor2/sound/sor2_snd_*.{h,c}` (proposed path) + `src/audio/ym_scsp.{h,c}`, updated `src/common/sat_audio.{h,c}` and `src/sor2/saturn/sor2_sat_sound.c`, updated `tools/pack/pack_sor2.py` (if `SFX.PAK` adds FM/PSG tables per `INV-003`), host sound-driver equivalence tests across all `120` `$040000+` entries, and Mednafen offline audio captures (`Streamed` + `Synthesized` + mode toggle).
- **Relevant files, modules, interfaces & reference documents:** `src/sor2/saturn/sor2_sat_sound.c`, `src/common/{sat_audio.h,sat_audio.c,sat_audio_layout.h}`, `src/audio/ym_scsp.h`, `saturn/port/saturn_sound.c` (seed reference), `tools/host_ref/sor2_lifted_seed/sor2/sor2_snd*.c` (seed reference), `tools/pack/{bgm_tables.json,render_bgm_streams.py,pack_sor2.py}`, `tools/saturn/audio_gate.py`, `docs/sonic_jam_master_plan.md` (§3.2, §4.1, §4.2, §8), `INV-003` report (`research/inv-003-streamed-effects.md`).
- **Prerequisites & dependency IDs:**
  - `M2.2c`: Gameplay call sites issuing every `sor2_sound_request(req)` across Stages 1–8, bosses, menus, Duel, and Ending must be lifted and wired.
  - `INV-003`: Settles the exact `Streamed` representation, slot allocation (`2..27` PCM/FM, `28..31` PSG), and `352 KiB` (`0x08000`–`0x5FFFF`) Sound RAM fit before code or `SFX.PAK` format changes.
- **Concrete implementation guidance:**
  - Keep `Streamed` and `Synthesized` Sound RAM layouts strictly disjoint per `src/common/sat_audio_layout.h` and perform a full sound reset (`SNDOFF` → clear SCSP DSP/slots → reload 68EC000 program + bank → `SNDON` `0x5351` handshake) on every `Streamed` ↔ `Synthesized` switch (`master plan` §3.2, `AGENTS.md`). Keep Slave SH-2 stopped (`SSHOFF`) in both modes.
  - Tag the native sound driver routines (`$040000`, `$040004`, `$040008`, and internal helpers) so `verify_coverage.py` accounts for all `120` Batch-15 sound-driver entries cleanly without `m68k_t`.
  - Apply the `D-057` signed-difference wrap fix (`neg.l d3; bmi.s`) in the 68EC000 `Synthesized` timed-write queue so runs exceeding `380.4 s` (`2^31` wave samples) never stall.
  - Ensure `sat_audio_bgm_stop()` keys off both stereo slots (`0` and `1`) atomically in the same 68EC000 command step to eliminate the 580-sample L/R stop offset. INV-003's hypothesis: `zero_rings` clears the left ring before the right while both slots loop (4,224 words at about 35 cycles a word is 580 samples).
  - Measure in Mednafen: the master SH-2 cost of the live effect channels (Modelled below D-034's 420 FRT/128 ticks), and `ym_scsp` against `ymfm` on the 50 FM effects (39 use channel-3 special mode).
- **Observable acceptance criteria:**
  - `UV_NO_SYNC=1 ./invenv.sh python -m tools.pack.render_bgm_streams check <audio_dir> --game sor2` passes across all **26** `bgm_tables.json` *SoR2* tracks with `PACK_ALLOW_FAIL` unset (`0` errors).
  - Host sound-driver parity passes on all `120` `$040000+` manifest entries and a full request soak (`$0000`..`$02xx`) with `0` `tools/host_ref/` symbols in Saturn objects (`V5`, `V8`).
  - Muted Mednafen `-ss.dbg_cem full` audio captures (`-sound.volume 0`, `V10`) on both `-ss.cart none` and `-ss.cart extram4` verify: (a) seamless `.ADP` loop wraps/rejoins within master plan §8 RMS/step thresholds while combat SFX and voices fire concurrently (`0` FIFO starves, `0` `0x50000`–`0x5003F` corruption), (b) `Synthesized` mode plays BGM + FM/PSG/DAC SFX with `0` queue stalls past `400 s`, and (c) `Streamed` → `Synthesized` → `Streamed` completes the `0x5351` handshake, restores `SFX.PAK` CRC, and stops L/R channels within `<= 1` sample of each other.
- **Validation commands & expected results:**
  - `V8` binary symbol hygiene check on `SOR2.BIN` -> `0` forbidden symbols.
  - `render_bgm_streams check` -> `26/26` *SoR2* streams valid.
  - `tools/saturn/audio_gate.py` extended for concurrent SFX/voices + `Synthesized` soak (`V10`) -> `PASS` on `none` and `extram4`.
- **Failure cases, compatibility concerns & recovery needs:**
  - If concurrent `Streamed` FM/PSG/PCM SFX translation + `.ADP` feeding pushes crowded 2P combat frames over `3,507` `FRT/128` ticks, move register-rate math into precomputed tables or 68EC000 table lookup (`D-033`, `D-036`) rather than dropping SFX silently.
- **Known uncertainties & replanning conditions:** Hardware 68EC000 Sound RAM wait-state margin (`58.0%` CPU in Mednafen at 32 kHz, `known_unknowns.md` line 45) will be confirmed on physical hardware in `M2.3-hardware`.
- **Execution readiness & blockers:** **Ready** (`M2.2c` and `INV-003` done; `Q-003` not triggered: INV-003's live effects leave 22,585 B of the bank).

### M2.3-region Verify and implement JP and Europe behavior

- **Purpose & requirement served:** Replace the hardcoded `SOR2_SAT_VERSION = 0xA0` export stub (`src/sor2/saturn/sor2_sat_io.c:13`) and unverified `CORE_JP.PAK` address map with verified native *Bare Knuckle II* (`JP`) and *Streets of Rage 2* (`EU`, if enabled by `Q-001`) behavior, including JP Kanji/intro routines, title/copyright art, and standalone non-USA ROM builds (`R1`, `R6`, `R8`, findings `A05`, `A08`).
- **Current status:** `Done` (Host + Emulator, 2026-12-10; D-133; [record](../research/m2.3-region.md)).
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Lift the JP-only routines currently behind `@export-console` / `sor2_outside_slice` — specifically the Kanji/text writer `$0242BE` and JP intro/title helpers (`$023948`, `$024282`, and any JP/EU-specific entry differences identified by `callgraph.py` on `streets-of-rage-2-japan-europe.md`); drive `$A10001` reads in `sor2_sat_io.c` from `boot_handoff_t.edition_id` (`0x00` / bit 7 clear for `JP` *Bare Knuckle II*; `0xA0` / `0xE0` export byte per `INV-002` and `Q-001`); verify and fix `tools/pack/pack_sor2.py`'s `CORE_JP.PAK`, LZ stream table, and title/name art extraction so building with **only** `streets-of-rage-2-japan-europe.md` present in `local/inputs/` succeeds cleanly without `streets-of-rage-2-usa.md`; run host whole-game native equivalence against `run_mdrt` + Genesis Plus GX on `streets-of-rage-2-japan-europe.md` in JP (and EU, if `Q-001` selects separate EU) console-region mode.
  - *Exclusions:* Do not ship separate `SOR2_JP.BIN` / `SOR2_US.BIN` binaries unless `CORE_JP.PAK` + edition branching is proven infeasible (one `SOR2.BIN` switching via `boot_handoff_t` + `CORE_US.PAK`/`CORE_JP.PAK` is the master plan §2.2 architecture).
  - *Deliverables:* Lifted JP/region C routines in `src/sor2/game/`, dynamic `$A10001` region byte in `src/sor2/saturn/sor2_sat_io.c`, verified `CORE_JP.PAK` + JP-only build support in `tools/pack/pack_sor2.py`, parity specs without `@export-console` exemptions, and host + Mednafen JP/EU verification records.
- **Relevant files, modules, interfaces & reference documents:** `src/sor2/saturn/sor2_sat_io.c`, `src/common/boot_handoff.h`, `src/sor2/game/{sor2_intro_text.c,sor2_intro_screens.c,sor2_menu_select_screen.c,sor2_player_select.c}`, `tools/pack/{pack_sor2.py,rom_catalog.py}`, `tests/parity/sor2/*.c` (specs currently tagged `@export-console`), `INV-002` report (`research/inv-002-edition-timing-contract.md`).
- **Prerequisites & dependency IDs:**
  - `M2.2c`: Base USA gameplay routines and host whole-game runner must be complete before layering JP/EU code-shift and region-branch equivalence.
  - `INV-002` (and Colin's `Q-001` decision): Determines the exact `edition_id` set (`SOR2_US` + `SOR2_JP`, or + `SOR2_EU`) and `$A10001` version bytes.
- **Concrete implementation guidance:**
  - Remember `known_unknowns.md` line 38: `streets-of-rage-2-japan-europe.md` (`SHA-256 edeb8a10...`) differs from `streets-of-rage-2-usa.md` in `327,614` bytes across `436` runs due to small code/data shifts (e.g., Mr. X cigar/title screen differences, Kanji intro, character names *Skate* vs. *Sammy*). Never assume USA ROM offsets inside `CORE_JP.PAK` without verifying every `sor2_data(addr)` lookup or translating edition table offsets cleanly.
  - Test `pack_sor2.py` in an isolated input directory containing *only* `streets-of-rage-2-japan-europe.md` so no silent fallback to `streets-of-rage-2-usa.md` survives (`R8`).
- **Observable acceptance criteria:**
  - `pack_sor2.py` succeeds with USA-only, JP/EU-only, and both ROMs present; `CORE_JP.PAK` fits within `352 KiB` (`g_core_pak`).
  - Host native equivalence (`sor2_native_run.sh` extended with `--region jp` / `--rom streets-of-rage-2-japan-europe.md`) passes boot → *Bare Knuckle II* title → Kanji intro → character select (*Sammy*) → Stage 1–8 checkpoints with `0` work-RAM or VDP diffs against the reference running the JP/EU cartridge.
  - All `@export-console` tags in `tests/parity/sor2/*.c` are retired (both domestic and export `$A10001` paths pass parity and reject mutants).
  - Mednafen Saturn screenshot comparison confirms *Bare Knuckle II* title logo, Kanji story text, and *Sammy* HUD/select names match `md_render`.
- **Validation commands & expected results:**
  - Isolated JP-only pack test + `pytest` (`V1`, `V7`).
  - Host JP/EU `sor2_native_run.sh` + parity specs (`V5`, `V6`) -> `0` diffs, all mutants rejected.
  - Muted Mednafen `-ss.dbg_cem full` JP (and EU per `Q-001`) boot/title/intro/Stage-1 visual check (`V8`, `V9`) -> `0` pixel/RAM mismatches.
- **Failure cases, compatibility concerns & recovery needs:**
  - If `CORE_JP.PAK` data offsets shifted relative to USA literal `0xXXXXXX` constants in lifted C functions, route edition-shifted data addresses through a compact `sor2_rom_sym` / edition offset table generated by `pack_sor2.py` rather than duplicating 260 C files.
- **Known uncertainties & replanning conditions:** If `streets-of-rage-2-japan-europe.md` triggers distinct VBlank DMA sizes on JP Kanji/title screens that interact with `D-110`, record and verify under `INV-004`'s data predicate without counting cycles.
- **Execution readiness & blockers:** **Ready** (2026-12-10): `M2.2c` and `INV-002` done; Colin chose `Q-001` (A), separate `SOR2_JP` and `SOR2_EU` editions.

### M2.3-user Bind controls and persistent player progress

- **Purpose & requirement served:** Connect `LAUNCHER.BIN` → `SOR2.BIN` `boot_handoff_t` options, 6-button QoL shortcuts, per-port remapping, enhanced Pause (`Resume`, `Controls`, `Return to Collection Shelf`), `L+R+Start` hold return, and persistent Saturn Backup RAM (`SOR_COLL_01`) high scores and highest-unlocked-stage progression (`R5`, `R7`, findings `A05`, `A08`).
- **Current status:** `Done` (2026-12-10, Host + Emulator; [record](../research/m2.3-user.md), D-136).
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Consume every `boot_handoff_t` field in `src/sor2/saturn/sor2_sat_main.c` and `sor2_sat_io.c` (`edition_id`, `start_stage`, `audio_mode`, `display_mode`, `ctrl_profile[2]`, `pad_map[2]`, `hz_mode` per `Q-002`); implement 6-button QoL (`B=Jump`, `C=Attack`, `A=Special`, `X=Dedicated Back-Attack` simultaneous `B+C` pulse without altering `Classic` 3-button mode or breaking parity when unpressed); implement in-game Pause overlay / option (`Resume`, `Controls`, `Return to Collection Shelf`) plus `30`-frame `L+R+Start` hold return via `sat_exec_return_to_launcher()`; synchronize *SoR2*'s internal Top-10 Best Players table and per-(edition, character) cleared stage progress with `sat_bup.c` (`SOR_COLL_01`, upgrading `sat_save_t` from v1 to v2 non-destructively if `INV-002`/`Q-001` adds an 8th edition slot while keeping size `<= 1,024 B` / `19` BUP blocks).
  - *Exclusions:* Do not touch foreign Saturn Backup RAM saves (`R7`), and never resume a game frame once `sat_exec` begins staging `LAUNCHER.BIN` (`master plan` §3.1).
  - *Deliverables:* Updated `src/common/{boot_handoff.h,sat_bup.h,sat_bup.c,sat_pad.h,sat_pad.c}`, `src/sor2/saturn/{sor2_sat_main.c,sor2_sat_io.c}`, `sat_bup` v1→v2 migration unit tests (if schema bumps), and Mednafen `exec_gate.py` round-trip verification.
- **Relevant files, modules, interfaces & reference documents:** `src/common/{boot_handoff.h,sat_bup.h,sat_bup.c,sat_pad.h,sat_pad.c,sat_exec.h,sat_exec.c}`, `src/sor2/saturn/{sor2_sat_main.c,sor2_sat_io.c}`, `src/sor2/game/sor2_best_players.c` (or score-table owner), `tools/saturn/exec_gate.py`, `docs/sonic_jam_master_plan.md` (§3.1, §6.1–§6.3).
- **Prerequisites & dependency IDs:**
  - `M2.2c`: Full stage-clear, Best Players score-entry (`$006264`), and pause/game-loop hooks must exist in native C.
  - `INV-002` (and Colin's `Q-001`/`Q-002` decisions): Freezes `boot_handoff_t`, `sat_save_t` edition keys, and `50 Hz` option behavior before shared ABI edits.
- **Concrete implementation guidance:**
  - Keep `sat_bup_init()` strictly before `sat_video_init()` / `dbgio_dev_font_load()` (`M0.2` BIOS `BUP_Init` decompressor invariant, `src/common/sat_bup.h`).
  - When `start_stage > 1` is passed in `boot_handoff_t` (unlocked via `highest_stage[edition][character]` in `SOR_COLL_01`), initialize *SoR2*'s stage/area variables cleanly after character selection so 1P and 2P launches enter the selected stage with valid lives, score `0`, and resident stage/player packs.
  - Before calling `sat_exec_switch_to_launcher()`, flush any dirty high-score or stage-unlock update to `SOR_COLL_01` first so a subsequent CD staging CRC retry (`M0.2` design-review clause) preserves the player's progress.
- **Observable acceptance criteria:**
  - `X` triggers *SoR2*'s back-attack (`B+C`) reliably in `6-Button QoL` profile for both Port 1 and Port 2, is inert in `Classic 3-Button` profile, and custom button remaps persist in `SOR_COLL_01` across reboot.
  - Clearing Stage `N` updates `highest_stage` in `SOR_COLL_01`; earning a Top-10 score persists across cold reboot and populates the Best Players table on next boot without altering foreign BUP records or failing ungracefully on a nearly full BUP image.
  - Both the Pause menu `Return to Collection Shelf` action and a `30`-frame `L+R+Start` hold return cleanly to `LAUNCHER.BIN` (`0` post-staging game frames executed on CRC-fault injection).
- **Validation commands & expected results:**
  - `UV_NO_SYNC=1 ./invenv.sh pytest -q` -> passes BUP layout/CRC/migration and pad-remap tests (`V1`).
  - Muted Mednafen `-ss.dbg_cem full` switch/save/control flow via `tools/saturn/exec_gate.py` (`V8`, `V10`) on `none` and `extram4` -> `PASS` (including foreign-save byte-identity, full-BUP warning, and CRC-fault retry clauses).
- **Failure cases, compatibility concerns & recovery needs:**
  - If an existing v1 `SOR_COLL_01` save is present on Backup RAM and `sat_save_t` bumped to v2, migrate v1 scores/settings in-memory and validate CRC before writing; never wipe a player's v1 save silently unless its CRC-32 is genuinely corrupt.
- **Known uncertainties & replanning conditions:** `Q-002` (d): 50 ticks/s over 60 Hz output, default 50 for `SOR3_EU` only; PAL video is not selectable. Open: what a PAL Saturn does with USA/Japan editions.
- **Execution readiness & blockers:** **Ready** (2026-12-10): `M2.2c` and `INV-002` done; Colin chose `Q-001` (A) and `Q-002` (d).

### M2.3-verify Integrate and accept the full SoR2 candidate

- **Purpose & requirement served:** Merge and verify all five `M2.3` subsystems (`load`, `video`, `audio`, `region`, `user`) into the shipping `SOR2.BIN` default build target (no `SOR2_SLICE=1` opt-in), prove `100.0%` whole-title *SoR2* coverage (all `2,232` USA routines + JP/EU paths, `0` gameplay/sound `sor2_outside_slice`), and certify 60.0 fps performance, zero added latency, memory footprint, and Dual-Mode Audio on stock 2 MiB and 4 MiB-cart Mednafen before physical hardware testing (`R1`–`R8`, findings `A05`, `A09`, `A10`, `A16`).
- **Current status:** `Done` (2026-12-11; D-137).
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Make `saturn/disc/Makefile` build the native full-game `SOR2.BIN` by default when `TARGET=sor2` (retiring the `src/sor2_stub/main.c` fallback for shipping collection builds while keeping `SOR2_END_MARK` / scripted-pad diagnostics gated strictly behind opt-in test flags); run combined static + dynamic coverage verification (`2,232/2,232` USA routines + JP/EU deltas accounted for); execute full-campaign 1P & 2P co-op, mid-stage P2 join, Stage 8 `OBJ` load, Duel, Game Over/Continue, Ending→Menu reload, `Streamed` & `Synthesized` audio (with full SFX/voices), `Smooth` & `Original` display, and `LAUNCHER.BIN` ↔ `SOR2.BIN` switch/save runs in Mednafen 1.32.1 (`-ss.dbg_cem full`) on both `-ss.cart none` and `-ss.cart extram4`; stage a clean Satiator `MODE1/2352` `BIN/CUE` candidate (without `SOR2_END_MARK`, `SOR2_HOLD_LIFE`, or scripted pads) for `M2.3-hardware`.
  - *Exclusions:* Does not close physical Saturn console sign-off (`M2.3-hardware`).
  - *Deliverables:* Integrated default `SOR2.BIN` build in `saturn/disc/{Makefile,build_collection.sh}`, reproducible verification runner `tools/saturn/sor2_m23_gate.py` (proposed), permanent verification report `research/m2.3-sor2-verification.md` + `.json` (proposed), and staged hardware candidate under `build/hardware-m23-sor2/` (untracked, SHA-256 recorded).
- **Relevant files, modules, interfaces & reference documents:** `saturn/disc/{Makefile,build_collection.sh,footprint.x}`, `src/sor2/**`, `src/common/**`, `tools/decomp/verify_coverage.py`, `tools/saturn/{exec_gate.py,audio_gate.py}`, `docs/sonic_jam_master_plan.md` (§8 `M2.3` gate), `docs/hardware_acceptance.md`.
- **Prerequisites & dependency IDs:**
  - `M2.3-load`, `M2.3-video`, `M2.3-audio`, `M2.3-region`, `M2.3-user`: Every *SoR2* runtime subsystem must pass its component verification before merged whole-title acceptance.
- **Concrete implementation guidance:**
  - Verify `V8` symbol hygiene on the final `SOR2.BIN` ELF (`0` references to `m68k_*`, `md_vdp*`, `md_bus*`, `md_dac*`, `aot_*`, `sor2_outside_slice` on any reachable code/sound path).
  - Check `__end <= 0x060F8000` (`footprint.x`), `SOR2.BIN <= 345.6 KiB` loaded footprint, and `sat_heap_high_water() <= 32,768 B` across full campaign + mode switches.
  - Measure lifetime `sor2_probe_t` telemetry across all 8 stages with **live SFX/voices active** (closing the `M2.2b` music-only caveat): verify `starves == 0`, `v1_overruns == 0`, pad-to-picture latency `<= 0.5` frame over Genesis (`~1.08` frames), and `0` unapproved display-on late commits across crowded 2P combat in Stages 1–8 in both `Streamed` and `Synthesized` modes on `-ss.cart none` and `-ss.cart extram4`.
  - Delete temporary `.mov`/`.wav` captures and `build/<tmp>` folders after recording exact digests and figures in `research/m2.3-sor2-verification.{md,json}` (`AGENTS.md` workspace-size rule).
- **Observable acceptance criteria:**
  - `verify_coverage.py` passes `100.0%` across all `2,232` USA entries (`2,112` game + `120` sound) and JP/EU regional entries with `0` stubs/unported reachable routines.
  - `build_collection.sh` produces a clean multi-BIN collection image with all `26` *SoR2* `.ADP` streams and all `36+` *SoR2* `.PAK` files (`PACK_ALLOW_FAIL` unset).
  - Full `M2.3` gate passes on Mednafen 1.32.1 `-ss.dbg_cem full` (`-ss.cart none` and `-ss.cart extram4`) across both audio modes, both display modes, 1P/2P/mid-stage join/Duel/Stage 8 loads, US & JP(/EU) editions, and `LAUNCHER.BIN` ↔ `SOR2.BIN` BUP round-trips.
  - Clean interactive Satiator `MODE1/2352` `BIN/CUE` is staged and hash-recorded for Colin's console run.
- **Validation commands & expected results:**
  - `V1` (`pytest`), `V3` + `V12` (`100.0%` full-title coverage & trap audit), `V6` (host whole-game US + JP/EU equivalence), `V8` (`build_collection.sh` strict + ELF hygiene), `V9`/`V10` (Mednafen timing, visual, audio, BUP, switch gates) -> all `PASS`.
- **Failure cases, compatibility concerns & recovery needs:**
  - If adding live SFX/voices or `Synthesized` FM translation pushes any crowded 2P stage fight above `100%` frame budget (`3,507` `FRT/128` ticks) on stock 2 MiB RAM, profile with `heavy.csv` and de-cold (`-O2`) the specific hot Stage 2–8 routine or batch SCSP Sound RAM stores (`D-036`) while keeping `__end <= 0x060F8000`.
- **Known uncertainties & replanning conditions:** Physical Saturn console behavior (68EC000 wait states, Satiator CD streaming + `.PAK` seek coexistence, VDP1/VDP2 real-CRT/scaler output, BIOS BUP) remains unverified until `M2.3-hardware`.
- **Execution readiness & blockers:** **Blocked** on `M2.3-load`, `M2.3-video`, `M2.3-audio`, `M2.3-region`, and `M2.3-user`.

### M2.3-hardware Obtain native SoR2 console acceptance

- **Purpose & requirement served:** Certify **Physical Saturn Satiator Sign-Off #1** on Colin's retail Sega Saturn hardware (both stock 2 MiB RAM and 4 MiB Extended RAM cart) for the complete native `SOR2.BIN` candidate (`R2`, `R3`, `R4`, `R7`, `R10`).
- **Current status:** `Ready for sign-off`, on the kit of 2027-01-01 ([record](../research/m2.3b-hardware-signoff.md)); the first kit is overtaken and not worth running ([record](../research/m2.3-hardware-signoff.md)).
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Agent prepares a concise hardware test checklist and Satiator card staging bundle from the `MODE1/2352` `BIN/CUE` candidate whose SHA-256s are recorded in `research/m2.3-hardware-signoff.md` (`M2.3-verify`'s image, re-staged after EXP-0101) following `docs/hardware_acceptance.md`, sets task status to `Ready for sign-off`, and records Colin's physical console observations (or diagnoses any hardware-only regression one hypothesis at a time if reported).
  - *Exclusions:* Agents **never** mark `M2.3-hardware` or parent `M2.3` `Done` without Colin's explicit physical Saturn test report (`TASKS.md` line 63, `V11`).
  - *Deliverables:* Staged `build/hardware-m23-sor2/` Satiator image + run sheet, and (after Colin's playtest) recorded hardware evidence in `research/m2.3-hardware-signoff.md` (proposed) + `TASKS.md`.
- **Relevant files, modules, interfaces & reference documents:** `docs/hardware_acceptance.md`, `research/m2.3-sor2-verification.md`, `TASKS.md`, `research_log.md`.
- **Prerequisites & dependency IDs:**
  - `M2.3-verify`: Emulator, host parity, coverage, audio, and memory gates must pass 100% before requesting console time.
- **Concrete implementation guidance:**
  - Checklist for Colin's run (`V11`): (1) stock 2 MiB cold boot → `LAUNCHER.BIN` → `SOR2.BIN` (`USA` and `JP`), (2) 2-player 6-button pad input + `X` back-attack + mid-stage P2 join during `.ADP` streaming, (3) `Streamed` loop wrap seamlessness + concurrent voices/SFX + `Synthesized` mode toggle (`0` hangs/glitches), (4) `Smooth` vs. `Original` sprites and bottom lines `192–223` cleanliness, (5) Stage 8 section load on Satiator, (6) `L+R+Start` / Pause return + `SOR_COLL_01` Backup RAM score/stage persistence across power cycle without touching other saves, (7) repeat boot/stage transition check with 4 MiB Extended RAM cart inserted.
- **Observable acceptance criteria:**
  - Agent deliverable: `MODE1/2352` `BIN/CUE` + SHA-256 + checklist staged; status set to `Ready for sign-off`.
  - Final closure (Colin only): Colin confirms all 7 physical console checks pass on stock 2 MiB + Satiator and 4 MiB RAM cart.
- **Validation commands & expected results:** `V11` hardware staging checksum check (`shasum -a 256`) matching the hashes in `research/m2.3-hardware-signoff.md`.
- **Failure cases, compatibility concerns & recovery needs:**
  - Common emulator-vs-hardware divergence traps already discovered in this repo: unsaved `MACH`/`MACL` in a new SCU ISR (`D-038`), single-try `SNDON` timeout (`D-038`), `BUP_Init` called after `dbgio_dev_font_load()` (`M0.2`), 32-bit unaligned SH-2 loads (`D-040`), or 68EC000 Sound RAM wait states exceeding Mednafen's 1.4× factor (`known_unknowns.md` line 45). Any hardware fault returns `M2.3-verify` to active debugging with a targeted reproduction test.
- **Known uncertainties & replanning conditions:** Satiator menu -> collection boot handoff and real CD-block sector timing under concurrent `.ADP` + `.PAK` seeks are tested on hardware for the first time in native *SoR2* mode here.
- **Execution readiness & blockers:** **Blocked** on `M2.3-verify` (and requires physical console sign-off by Colin to move from `Ready for sign-off` to `Done`).

---

## Launcher task contracts

### M1.1 Pack clean room launcher art and local overrides

- **Purpose & requirement served:** Commit clean-room default 3D clamshell box textures, shelf UI chrome, and bitmap font under `assets/launcher/`, implement `tools/pack/pack_gallery.py` for default + optional untracked `local/art/{covers,gallery}/` RGB1555 `.PAK` packing, and wire `/GALLERY/*.PAK` into `MANIFEST.BIN` (`R5`, `R8`, `R9`, finding `A12`).
- **Current status:** `Ready`.
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Author tracked clean-room default cover/spine/back textures (for *SoR1*/*BK*, *SoR2*/*BK II*, *SoR3*/*BK III*), UI chrome icons, and legible 320×224 UI font under `assets/launcher/` (zero copyrighted retail cover scans or Sega logos in git, `R9`); implement `tools/pack/pack_gallery.py` converting default assets plus optional untracked `local/art/covers/` and `local/art/gallery/` PNG/JPEG overrides into tiled RGB1555 `.PAK` files (`GALLERY/*.PAK`) sized for stock 2 MiB Saturn VDP1/VDP2/High-WRAM viewing without clobbering the `0x00250000` Low WRAM staging region (`master plan` §3.1); add `"GALLERY"` to `PACK_DIRS` in `tools/disc/manifest.py:21` (`A12`) and hook `pack_gallery.py` into `saturn/disc/build_collection.sh`; add synthetic unit tests covering both clean-room-only and local-override builds.
  - *Exclusions:* Do not edit `src/sor2/**`, `src/common/boot_handoff.h`, or `src/common/sat_bup.h`; do not build the interactive 3D shelf (`M1.2`) or gallery viewer UI (`M1.3-gallery`) in this task.
  - *Deliverables:* Tracked `assets/launcher/**` + provenance note in `docs/references.md` / `assets/launcher/README.md` (proposed), `tools/pack/pack_gallery.py`, updated `tools/disc/manifest.py` and `saturn/disc/build_collection.sh`, and `tests/unit/test_pack_gallery.py` (proposed).
- **Relevant files, modules, interfaces & reference documents:** `assets/launcher/` (proposed), `tools/pack/pack_gallery.py` (proposed), `tools/disc/manifest.py`, `src/common/sat_manifest.h`, `saturn/disc/build_collection.sh`, `docs/sonic_jam_master_plan.md` (§2.2, §3.1, §6.1, §7.2), `AGENTS.md` (asset hygiene rule).
- **Prerequisites & dependency IDs:**
  - `M0.3`: `MANIFEST.BIN` format (`SJMX`), CRC-32 packer, and `rom_catalog.py` exist (`Done`).
  - `M2.2b`: Per `TASKS.md` line 61 execution order, `M1` is unlocked now that the `M2.2b` Stage 1 slice gate is `Done`.
- **Concrete implementation guidance:**
  - Format multi-page manual/art scans into fixed RGB1555 tile chunks (e.g., `64×64` or `128×128` tiles with a compact page/tile index header) so `M1.3-gallery` can stream/pan pages within `LAUNCHER.BIN`'s High WRAM + VDP1/VDP2 VRAM budget without touching `0x00250000`–`0x002FEFFF` (from `0x00200000` since `M4.2a-image`) or requiring the 4 MiB RAM cart.
  - Check `MANIFEST.BIN` byte size in `tools/disc/manifest.py`: ensure adding `GALLERY/*.PAK` entries keeps `MANIFEST.BIN` comfortably below `SAT_MANIFEST_MAX` (`8,192 B` in `src/common/sat_manifest.h:12`, currently `~6.3 KiB` capacity across `128` file records; keep default + override pack count compact by bundling multi-page manuals per title into `GALLERY/GAL_SOR1.PAK`, `GAL_SOR2.PAK`, `GAL_SOR3.PAK`, `COVERS.PAK`).
  - Verify `.gitignore` excludes `local/art/` and `build/` outputs so no user scan can be staged accidentally.
- **Observable acceptance criteria:**
  - Clean build with **no** `local/art/` directory succeeds and packs clean-room default `COVERS.PAK` / gallery metadata into `/GALLERY/` and `MANIFEST.BIN` (`<= 8,192 B`).
  - Build with synthetic `local/art/covers/` and `local/art/gallery/` fixtures overrides cover textures and packs multi-page tiled RGB1555 gallery `.PAK`s deterministically (identical inputs -> byte-identical `.PAK` SHA-256).
  - `git status` shows only clean-room tracked `assets/launcher/` files and tooling/tests (zero copyrighted scans).
- **Validation commands & expected results:**
  - `UV_NO_SYNC=1 ./invenv.sh pytest -q` -> passes new `test_pack_gallery.py` and existing manifest/common unit tests (`V1`).
  - `saturn/disc/build_collection.sh` -> builds ISO containing `/GALLERY/*.PAK` indexed with valid CRC-32s in `MANIFEST.BIN`.
- **Failure cases, compatibility concerns & recovery needs:**
  - Reject corrupt, oversized, or unsupported image files in `local/art/` with a clear diagnostic naming the offending path, or fall back cleanly when `local/art/` is absent.
- **Known uncertainties & replanning conditions:** If `M1.3-sound` later embeds track title/composer metadata inside `MANIFEST.BIN` and pushes total size past `8,192 B`, store Sound Room/Gallery strings in a dedicated `/GALLERY/META.PAK` rather than inflating Low WRAM `MANIFEST.BIN` (`A12`).
- **Execution readiness & blockers:** **Ready** (all prerequisites `Done`; zero file overlap with `src/sor2/`).

### M1.2 Implement shelf and launch options

- **Purpose & requirement served:** Replace the `src/launcher/main.c` text-stub executive test harness with the 60.0 fps *Sonic Jam* 3D clamshell box carousel and per-title Launch Card UI (`Edition`, `Stage Select`, `Audio: Streamed/Synthesized`, `Display: Smooth/Original`, `Controls: 6-Btn QoL/Classic/Custom Remap`, `Top-10 High Scores`), driven dynamically by `MANIFEST.BIN` and persisted in `SOR_COLL_01` (`R2`, `R3`, `R5`, `R7`, `R8`).
- **Current status:** `Done` (Emulator, 2026-12-24; [record](../research/m1.2-shelf.md)).
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Implement `src/launcher/ui_shelf.{h,c}` (proposed) and refactor `src/launcher/main.c` (preserving `EXEC_GATE_FLOW` / `M0` automated regression modes or isolating them cleanly so `tools/saturn/exec_gate.py` continues to pass); render standing 3D-textured VDP1 distorted-sprite clamshell boxes over a VDP2 background floor/backdrop using `COVERS.PAK` from `M1.1`, swapping cover art live when toggling `USA` / `JP` / `EU` editions; populate available games and editions truthfully from `MANIFEST.BIN` (`SJMX` `editions_mask`, disabling or hiding unbuilt editions when a subset of ROMs was supplied, `R8`); read/write `SOR_COLL_01` via `sat_bup` to display Top-10 High Scores, cap Stage Select to `1..highest_stage[edition][character]`, and persist last-used launch preferences and 2-port custom pad remaps; populate `boot_handoff_t` (`0x002FEF00`) and launch `SOR1/2/3.BIN` via `sat_exec` (staying on the shelf with an error banner if pre-jump staging CRC fails, `M0.2`).
  - *Exclusions:* Sound Room playback (`M1.3-sound`) and pan/zoom Gallery viewer (`M1.3-gallery`) are separate child tasks wired as menu entries from the shelf/title card.
  - *Deliverables:* `src/launcher/ui_shelf.{h,c}`, updated `src/launcher/main.c`, `saturn/disc/Makefile` launcher object rules, and Mednafen 60 fps + switch/BUP gate verification.
- **Relevant files, modules, interfaces & reference documents:** `src/launcher/main.c`, `src/launcher/README.md`, `src/common/{boot_handoff.h,sat_bup.h,sat_manifest.h,sat_video.h,sat_pad.h,sat_exec.h}`, `tools/saturn/exec_gate.py`, `docs/sonic_jam_master_plan.md` (§3.1, §6.1–§6.3), `INV-002` report (`research/inv-002-edition-timing-contract.md`).
- **Prerequisites & dependency IDs:**
  - `M1.1`: Supplies `COVERS.PAK`, UI font/chrome assets, and `/GALLERY/` manifest entries.
  - `INV-002` (and Colin's `Q-001` / `Q-002` decisions): Freezes `edition_id` enum, `boot_handoff_t` option bits (`hz_mode`), and `sat_save_t` score/unlock indexing before building the Launch Card UI.
- **Concrete implementation guidance:**
  - Keep `sat_bup_init()` as the first initialization step after `sat_hw_init()` before any VDP2/font DMA (`M0.2` invariant).
  - Target `<= 1,500` `FRT/128` ticks/frame (`< 43%` of the `3,507`-tick 320px frame budget, `TASKS.md` `M1.3` gate) during 3D box rotation and edition transitions on stock 2 MiB Mednafen `-ss.dbg_cem full`, using fixed-point 16.16 trig tables and VDP1 `cmdt` quads without heap churn (`sat_heap_high_water() <= 32,768 B`).
  - Accept navigation input cleanly from Port 1 and Port 2 6-button pads, and provide an interactive per-port button-remap capture modal on the Launch Card.
- **Observable acceptance criteria:**
  - Shelf boots to 60.0 fps (`<= 1,500` `FRT/128` ticks/frame, `0` dropped frames) on stock 2 MiB (`-ss.cart none`) and 4 MiB (`-ss.cart extram4`) Mednafen `-ss.dbg_cem full`.
  - Building with a 1-game or 3-ROM subset enables only present titles/editions on the Launch Card (`0` broken launches to missing `.BIN`/`.PAK` files).
  - Launch Card options populate `boot_handoff_t` accurately, persist in `SOR_COLL_01` across reboot, respect foreign BUP saves and full-BUP warning rules, and pass `M0.2`/`M0.3` `exec_gate.py` switch + injected-CRC-failure recovery checks.
- **Validation commands & expected results:**
  - `UV_NO_SYNC=1 ./invenv.sh pytest -q` (`V1`), `V7` catalog subset check, `V8` build & ELF symbol hygiene on `LAUNCHER.BIN`.
  - Muted Mednafen `-ss.dbg_cem full` shelf timing, partial-catalog, BUP, and `exec_gate.py` switch runs (`V10`) on `none` and `extram4` -> all `PASS`, `__end <= 0x060F8000`, `<= 1,500` `FRT/128` ticks/frame.
- **Failure cases, compatibility concerns & recovery needs:**
  - Never overwrite `0x00250000`–`0x002FEFFF` (from `0x00200000` since `M4.2a-image`, for *SoR3*) with persistent launcher buffers that cannot be discarded when `sat_exec` stages the target game binary, or if used temporarily, stop reading them before calling `sat_exec` (`master plan` §3.1).
- **Known uncertainties & replanning conditions:** None once `INV-002` (`Q-001`, `Q-002`) settles the Launch Card option set.
- **Execution readiness & blockers:** **Blocked** on `M1.1` only (`INV-002` done; Colin chose `Q-001` (A) and `Q-002` (d), 2026-12-10).

### M1.3-gallery Implement the gallery experience

- **Purpose & requirement served:** Implement the Museum / Box & Manual Viewer (`src/launcher/ui_gallery.c`) inside `LAUNCHER.BIN` with smooth 60.0 fps pan/zoom inspection of cover textures and multi-page manual scans plus a clean no-art fallback when `local/art/gallery/` overrides are absent (`R2`, `R3`, `R5`, `R8`, `R9`).
- **Current status:** `Blocked`.
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Implement `src/launcher/ui_gallery.{h,c}` (proposed) wired from `ui_shelf.c`; stream tiled RGB1555 pages from `/GALLERY/*.PAK` (`M1.1`) into `LAUNCHER.BIN` High WRAM / VDP1-VDP2 VRAM; support D-pad panning, shoulder/button zoom in/out, page prev/next, and return to shelf at locked 60.0 fps (`<= 1,500` `FRT/128` ticks/frame); display clean-room default 3D box covers and an informative "No local manual scans packed (`local/art/gallery/`)" museum card when optional local scans were not supplied at build time.
  - *Exclusions:* Do not touch the Low WRAM staging memory (from `0x00200000` since `M4.2a-image`) if a switch can happen without re-init, or ensure `ui_gallery` exits cleanly before any `sat_exec` call; do not require the 4 MiB RAM cart (use the 4 MiB cart only as an optional page prefetch cache if desired).
  - *Deliverables:* `src/launcher/ui_gallery.{h,c}`, shelf menu integration in `src/launcher/main.c` / `ui_shelf.c`, and Mednafen verification across both clean-room-only and local-art-override ISOs.
- **Relevant files, modules, interfaces & reference documents:** `src/launcher/{main.c,ui_shelf.c,ui_gallery.c}`, `tools/pack/pack_gallery.py`, `src/common/{sat_pak.h,sat_video.h,sat_manifest.h}`, `docs/sonic_jam_master_plan.md` (§3.1, §6.1).
- **Prerequisites & dependency IDs:**
  - `M1.2`: Provides the launcher UI framework, font renderer, pad loop, and title selection context.
- **Concrete implementation guidance:**
  - Double-buffer VDP1/VDP2 tile uploads across VBlank (`sat_video.c`) during page turns so pan/zoom frames stay `<= 1,500` `FRT/128` ticks/frame and page turns never show half-uploaded RGB1555 tiles.
  - Verify `LAUNCHER.BIN` `__end <= 0x060F8000` and `sat_heap_high_water() <= 32,768 B` across repeated page turns and gallery → shelf → game launch cycles.
- **Observable acceptance criteria:**
  - Clean-room-only ISO opens the Gallery for each present title, inspects front/spine/back clean-room covers with pan/zoom at 60.0 fps (`<= 1,500` `FRT/128` ticks/frame), shows the clean no-manual fallback without error, and launches into a game cleanly afterward.
  - Override ISO (built with synthetic multi-page `local/art/gallery/` fixtures) turns pages, pans to all four corners, and zooms without tile corruption, memory overrun, or dropped frames on stock 2 MiB Mednafen `-ss.dbg_cem full`.
- **Validation commands & expected results:**
  - `V1` (`pytest`), `V8` (build & ELF hygiene), and muted Mednafen `-ss.dbg_cem full` gallery scripted-pad runs (`V10`) on clean-room and override ISOs (`-ss.cart none` and `-ss.cart extram4`) -> `PASS`, `<= 1,500` `FRT/128` ticks/frame, `__end <= 0x060F8000`.
- **Failure cases, compatibility concerns & recovery needs:**
  - If a gallery `.PAK` read fails CRC verification (`MANIFEST.BIN`), display an in-UI read-error message and allow `B` to return to the shelf rather than halting the launcher.
- **Known uncertainties & replanning conditions:** None.
- **Execution readiness & blockers:** **Blocked** on `M1.2` (can run safely in parallel with `M1.3-sound` once `ui_shelf.c`'s view-dispatch interface is frozen).

### M1.3-sound Implement the SoR2 Sound Room

- **Purpose & requirement served:** Implement the *Sonic Jam* Sound Room jukebox (`src/launcher/ui_jukebox.c`) inside `LAUNCHER.BIN` with provenance-backed track titles/composer credits, real-time loop counter, stereo level meters, SFX/voice audition, and live `Y`-button `Streamed` ↔ `Synthesized` audio-mode toggle (wired first for *SoR2* and structured via data-driven provider tables so *SoR1* and *SoR3* plug in during `M3.3` and `M4.3`) (`R4`, `R5`, `R9`, findings `A10`, `A11`, `A12`).
- **Current status:** `Done` (Emulator, 2026-12-24; [record](../research/m1.3-sound.md)). The effects of the FM and PSG channels are not offered yet: they come with `M3.3-audio`.
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Enrich `tools/pack/bgm_tables.json` (currently `26` *SoR2* entries `S2_00`..`S2_1A` with raw fields `{id, req, file, fade_frames}`, `A11`) with verified track titles and composer attributions (Yuzo Koshiro / Motohiro Kawashima per track, recording provenance in `docs/references.md`, `R9`) and pack a compact Sound Room catalog (in `/GALLERY/SNDROOM.PAK` or `MANIFEST.BIN` without exceeding `SAT_MANIFEST_MAX = 8,192 B`, `A12`); implement `src/launcher/ui_jukebox.{h,c}` (proposed) displaying game/track selector, composer tag, elapsed time & loop wrap counter, SCSP slot/output level meters, PCM/FM SFX & voice audition trigger, and `Y`-button live `Streamed` ↔ `Synthesized` toggle performing the full §3.2 SCSP sound reset + `0x5351` handshake via `M2.3-audio`'s audition provider.
  - *Exclusions:* *SoR1* and *SoR3* `Synthesized` providers and `bgm_tables.json` track lists arrive in `M3.3-emulator` and `M4.3-emulator`; the Sound Room UI must automatically list only games whose audio packs/providers are present in `MANIFEST.BIN`.
  - *Deliverables:* Enriched `tools/pack/bgm_tables.json` + provenance entry in `docs/references.md`, Sound Room metadata packer, `src/launcher/ui_jukebox.{h,c}`, and Mednafen 60 fps + offline seamless-loop audio verification.
- **Relevant files, modules, interfaces & reference documents:** `src/launcher/{main.c,ui_shelf.c,ui_jukebox.c}`, `src/common/{sat_audio.h,sat_audio.c,sat_audio_layout.h,sat_manifest.h}`, `tools/pack/bgm_tables.json`, `docs/references.md`, `tools/saturn/audio_gate.py`, `docs/sonic_jam_master_plan.md` (§3.2, §4.1, §4.2, §6.1, §8).
- **Prerequisites & dependency IDs:**
  - `M1.2`: Provides the launcher UI shell, font/meter rendering helpers, and pad navigation.
  - `M2.3-audio`: Provides all `26` validated *SoR2* `.ADP` streams, complete `SFX.PAK` / non-music SFX support, and the `m68k_t`-free *SoR2* `Synthesized` audition interface.
- **Concrete implementation guidance:**
  - Keep `LAUNCHER.BIN` completely free of `tools/host_ref/` (`R1`); for `Synthesized` audition in `LAUNCHER.BIN`, link only the compact `m68k_t`-free sound-sequencer + `ym_scsp.c` module (or load per-game sequence data from `CORE_US.PAK` / `SND_S2.PAK` into High WRAM scratch) while keeping `LAUNCHER.BIN` `__end <= 0x060F8000`.
  - Read real SCSP slot/DSP peak or decoded PCM ring amplitudes for the visual level meters rather than animating fake random bars, while keeping total UI + audio-feed cost `<= 1,500` `FRT/128` ticks/frame.
- **Observable acceptance criteria:**
  - All `26` *SoR2* tracks (`S2_00`..`S2_1A`) and *SoR2* SFX/voices are selectable, display accurate titles and composer credits, advance the loop counter on wrap, and animate stereo level meters at locked 60.0 fps (`<= 1,500` `FRT/128` ticks/frame) on stock 2 MiB Mednafen `-ss.dbg_cem full`.
  - Pressing `Y` toggles `Streamed` ↔ `Synthesized` with a full `0x5351` reset handshake, restores `SFX.PAK` CRC on returning to `Streamed`, and offline capture passes master plan §8 seamless-loop criteria.
  - `MANIFEST.BIN` remains `<= 8,192 B` and `LAUNCHER.BIN` `__end <= 0x060F8000`.
- **Validation commands & expected results:**
  - `V1` (`pytest` schema check on `bgm_tables.json` + manifest size check), `V8` (`LAUNCHER.BIN` build & symbol hygiene).
  - Muted Mednafen `-ss.dbg_cem full` Sound Room timing + `audio_gate.py` capture check (`V10`) on `-ss.cart none` and `-ss.cart extram4` -> `PASS`.
- **Failure cases, compatibility concerns & recovery needs:**
  - Rapid track skipping or repeated `Y` toggling while the CD block is mid-seek must cancel/drain the prior `disk_play` cleanly without wedging the CD FAD state or corrupting SCSP `0x50000`–`0x5003F`.
- **Known uncertainties & replanning conditions:** If linking all three games' `Synthesized` sequencers into `LAUNCHER.BIN` later (`M3.3`/`M4.3`) approaches `__end <= 0x060F8000`, keep only `ym_scsp.c` resident in `LAUNCHER.BIN` and load small per-game driver overlays or sequence packs on Sound Room game selection.
- **Execution readiness & blockers:** **Blocked** on `M1.2` and `M2.3-audio`.

---

## Later title planning gates

> **Planning-gate convention & SoR2-to-SoR1 lessons (updated 2026-12-19):** Colin authorized starting `M3` (*SoR1*) planning and host/tooling prep (`M3.1a`, `PORT-001`) off `M2.3-verify` while `M2.3-hardware` awaits physical console sign-off. Every `M3` task incorporates the concrete lessons learned from *SoR2* (`M2.1a`–`M2.3-verify`, `INV-001`–`INV-005`, `EXP-0101`, `DOC-001`, `COV-001`, `PORT-001`):
> - **Boot / CD invariants (`EXP-0101`/`D-138`, `M0.2`):** `cd_block_init()` reset and default standby at every executable boot, `MANIFEST.BIN` reload on every launcher boot, `IP_SLAVE_STACK_ADDR = 0x06001E00`, and `sat_bup_init()` before video/text init.
> - **Residency & packing (`INV-005`/`D-125`, `M2.1b`):** chronological tick-order simulator before freezing layout, fixed stage-region slots (no plain first-fit fragmentation), boot-time FAD table (`>= 128` entries per directory, zero runtime directory reads), page-directory `O(1)` pack lookup, `bgm_tables.json` provenance from day 1, and cumulative `<= 700 MiB` CD-R check.
> - **Enumeration & lifting (`INV-001`, `D-115`, `D-117`, `D-118`, `D-120`, `D-123`, `D-124`, `D-134`, `COV-001`):** root jump-table targets in `callgraph.py`, triage never-run entries upfront, disallow partial `@routine` tags / `outside_slice` blind spots, answer all device reads in the parity harness from day 1, watch for cross-routine register hand-ons and `$000000` vector-table reads, check explicitly for VBlank DMA lost-tick behavior before assuming none, apply `SOR1_COLD_CODE` (`-Os`) early, and size `SOR_GAME_CORE_PAK_SIZE` in `sor_game_mem.h` per game.
> - **Renderer & timing (`M2.2b`, `D-111`, `D-127`, `D-137`):** `--wrap` `-fno-lto` pad step at frame start for 1.08-frame latency, VDP1 bottom-row clear polygon, VDP1 pre-clipping off, sound step after commit, avoid row-major sprite re-layout, and audit Shadow/Highlight + HBlank raster writes early.
> - **Dual-Mode Audio (`INV-003`, `D-126`, `D-128`, `D-129`, `D-130`):** upfront sound-request census, stop-ack before FIFO reset and TL fade with SDIR off, call-for-call native 68000 sound driver parity, direct SCSP slot writes for live FM/PSG SFX if pre-rendered PCM exceeds headroom, and `sat_sound_provider_t` for Sound Room.
> - **Editions, saves & QA (`INV-002`, `D-131`, `D-135`, `D-136`, `DOC-001`, `QA-003`):** single `CORE.PAK`/`SOR1.BIN` with `$A0`/`$20` edition byte + optional 50 Hz pacing (`Q-002 (d)`), `SOR_COLL_01` v2 scores & stage unlocks, Pause menu with save-before-stage return, single-source `signoff_forms.py`, and `performance_check.py`.
>
> `M4` (*SoR3*) remains gated on full `M3.3` completion.

### M3.1a Prepare SoR1 Nemesis decompressor and decomp hooks

- **Purpose & requirement served:** Build the ROM-independent host foundation for *Streets of Rage 1* so asset unpacking and static coverage enforcement inherit *SoR2*'s `D-120` guardrails from day 1 (`R1`, `R5`, `R10`). Runs cleanly without `local/inputs/`.
- **Current status:** `Done (Host, 2026-12-19)`.
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Clean-room Mega Drive Nemesis tile decompressor (`tools/pack/nemesis.py`, normal + XOR modes, inline `0b111111` escapes, exact consumed byte count, strict error checks) with comprehensive synthetic tests (`tests/unit/test_nemesis.py`); synthetic unbanked `$019B` DAC table lookup test using `tools/pack/sor2_dac.py`; `DATA_REGIONS["sor1"] = [(0x000000, 0x000200)]` in `tools/decomp/callgraph.py`; verify `verify_coverage.py` handles `sor1_outside_slice(` and `@routine` tags generically (`tests/unit/test_decomp.py`).
  - *Exclusions:* No retail ROM reads (census is `M3.1b`); no `src/sor1/` C files; no edits to `src/sor2/**`.
  - *Deliverables:* `tools/pack/nemesis.py`, `tests/unit/test_nemesis.py`, `callgraph.py` `"sor1"` region, and `sor1` coverage unit tests passing `V1`.
- **Relevant files, modules, interfaces & reference documents:** `tools/pack/{nemesis.py,sor2_dac.py}`, `tools/decomp/{callgraph.py,verify_coverage.py}`, `tests/unit/{test_nemesis.py,test_decomp.py}`.
- **Prerequisites & dependency IDs:** `M2.3-verify` (`Done`).
- **Observable acceptance criteria:**
  - `pytest -q`, `ruff check .`, `ruff format --check .`, `mypy`, and `python -m tools.project_check board` all exit `0`.
  - Nemesis tests cover normal mode, XOR mode across rows and tiles, inline escapes, 0-tile stream, and error cases.
  - `callgraph.Graph(rom, "sor1")` skips `$000000..$000200` and `verify_coverage` enforces `sor1_outside_slice(`.
- **Validation commands & expected results:** `V1` + `python -m tools.project_check board` -> all exit `0`.
- **Failure cases, compatibility concerns & recovery needs:** Keep `verify_coverage.py`'s existing `sor2` behavior untouched.
- **Known uncertainties & replanning conditions:** Real cartridge Nemesis stream verification occurs in `M3.1b`/`M3.1c` once `streets-of-rage-world.gen` is present.
- **Execution readiness & blockers:** `Done (Host, 2026-12-19)`.

### M3.1b Measure SoR1 census sound requests and residency

- **Purpose & requirement served:** Validate `PORT-001` on *SoR1* (`streets-of-rage-world.gen`) by measuring all Saturn-format asset budgets, enumerating every sound request upfront (`D-126`), replaying chronological tick-order residency (`D-125`), and explicitly testing whether *SoR1* has any display-on VBlank DMA lost-tick behavior analogous to *SoR2*'s `D-107`/`D-123` (`R1`, `R2`, `R4`, `R8`).
- **Current status:** `Done (Host, 2026-12-22; roll-up)`. Split on 2026-12-22 into `M3.1b-ref`, `M3.1b-routes` and `M3.1b-census` ([split and review gate](superpowers/plans/2026-12-22-m3-review-gate.md#m31b-split)); the cartridge is present on the Mac host.
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Run a *SoR1* size census analogous to `M2.1a` (`CORE.PAK` lower/upper bounds including code-read-as-data per `D-124`, `P_AXEL/BLAZE/ADAM.PAK <= 160 KiB`, `STG1..8.PAK` + `COMMON/MENU/ENDING <= 508 KiB` stage region, 9-sample unbanked `$019B` Z80 DPCM `SFX.PAK <= 352 KiB` per `D-022`/`D-047`); check for any `OBJ*.PAK` split need before freezing layout; run tick-order residency simulator (`D-125` pattern) across representative 1P/2P/ending routes; classify every *SoR1* sound request (DAC/FM/PSG/pause/fade) and measure pre-rendered PCM vs. live-slot fit (`D-126` pattern); compare lag-free vs. retail VBlank DMA ticks to confirm whether *SoR1* needs any lost-tick data rule (escalate to Colin before adopting any new `AGENTS.md` exception); record cumulative disc-space estimate (`<= 700 MiB`).
  - *Exclusions:* Do not build shipping `.PAK`/`.ADP` files (`M3.1c`) or lift gameplay C code (`M3.2b`).
  - *Deliverables:* `research/m3.1b-sor1-census.{md,json}` (proposed) and `PORT-001` validation record.
- **Relevant files, modules, interfaces & reference documents:** `local/inputs/streets-of-rage-world.gen`, `references/source_inventory.json`, `tools/pack/{nemesis.py,sor2_dac.py}`, `tools/host_ref/mdrt/`, `src/common/{sor_game_mem.h,sat_audio_layout.h}`, `docs/discoveries.md` (`D-022`, `D-039`, `D-123`, `D-124`, `D-125`, `D-126`).
- **Prerequisites & dependency IDs:** `M3.1a` for the first part, `M3.1b-ref`; the roll-up closes with `M3.1b-census`.
- **Observable acceptance criteria:**
  - Every player, stage-region, `CORE.PAK`, and `SFX.PAK` budget confirmed (or §3.2 / `sor_game_mem.h` revised before packing); sound-request table 100% classified; VBlank DMA lost-tick question answered with reference evidence; chronological residency has `0` unmapped reads.
- **Validation commands & expected results:** `V1`, `V7`, census/residency/sound-survey reports recorded in `research/`.
- **Failure cases, compatibility concerns & recovery needs:** If any *SoR1* stage exceeds `508 KiB` unpacked, apply *SoR2*'s section-loaded `OBJ*.PAK` fixed-slot split (`D-125`).
- **Known uncertainties & replanning conditions:** Needs `local/inputs/streets-of-rage-world.gen` present on host.
- **Execution readiness & blockers:** `Done (Host, 2026-12-22; roll-up)`.

### M3.1c Build SoR1 packs and BGM streams

- **Purpose & requirement served:** Implement `tools/pack/pack_sor1.py`, `tools/pack/sor1_layout.json`, `"sor1"` entries in `tools/pack/bgm_tables.json` (with provenanced Sound Room titles and composer credits recorded in `docs/references.md`), and build/verify `/SOR1/*.PAK` + `/AUDIO/S1_*.ADP` (`R1`, `R2`, `R4`, `R8`, `R9`).
- **Current status:** `Done` (2026-12-22). Review rounds: [ledger](../research/m3-review-ledger.md).
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Offline Nemesis tile/sprite unpacking, tilemaps, palettes, `CORE.PAK`, `SFX.PAK` (9 DPCM samples decoded to 8-bit PCM), `P_*.PAK`, `STG1..8.PAK`, `COMMON`/`MENU`/`ENDING` (as settled by `M3.1b`) — built as `PLAYERS.PAK` and one `ART.PAK`, with 11 samples, see the [record](../research/m3.1c-sor1-packer.md); `"sor1"` entries in `bgm_tables.json` with provenanced titles/composers; `render_bgm_streams.py` `.ADP` rendering (32 kHz, exact vs. musical loop rule, cumulative disc-size check `<= 700 MiB`); wire `SOR1_PACKS=1` into `saturn/disc/build_collection.sh`; Mednafen pack/stream load gate on `-ss.cart none` and `extram4`.
  - *Exclusions:* Gameplay C lifting (`M3.2b`) and Saturn renderer/audio runtime binding (`M3.3-*`).
  - *Deliverables:* `tools/pack/{pack_sor1.py,sor1_layout.json}`, `"sor1"` in `tools/pack/bgm_tables.json`, `docs/references.md` provenance entry, `tests/unit/test_pack_sor1.py`, and `research/m3.1c-sor1-packer.{md,json}` (proposed).
- **Relevant files, modules, interfaces & reference documents:** `tools/pack/{nemesis.py,spak.py,sfx_pak.py,render_bgm_streams.py,bgm_tables.json}`, `saturn/disc/build_collection.sh`, `docs/references.md`.
- **Prerequisites & dependency IDs:** `M3.1b`.
- **Observable acceptance criteria:**
  - Every Nemesis stream matches host 68000 decompression byte-for-byte; every DPCM sample matches `D-022` host decode; every `.PAK` fits its §3.2 budget in whole 2,048-byte sectors; every `S1_*.ADP` passes `render_bgm_streams.py check` and Mednafen `audio_gate.py` seamless-loop checks on both carts; zero `PACK_ALLOW_FAIL`.
- **Validation commands & expected results:** `V1`, `render_bgm_streams.py check --game sor1`, Mednafen pack + `.ADP` gate (`none` and `extram4`) -> `PASS`.
- **Failure cases, compatibility concerns & recovery needs:** Check `/AUDIO/` count against `sat_pak.c`'s `DIR_ENTRIES >= 128` cap and `MANIFEST.BIN <= 8,192 B`.
- **Known uncertainties & replanning conditions:** Exact *SoR1* stream byte total measured toward the 700 MiB CD-R budget.
- **Execution readiness & blockers:** `Done` (2026-12-22). Review rounds: [ledger](../research/m3-review-ledger.md).

### M3.2a Enumerate SoR1 and build parity harness

- **Purpose & requirement served:** Statically and dynamically enumerate 100% of *SoR1*'s ~45 KiB 68000 code section (`USA` & `JP` `$A10001` paths), triage never-run entries upfront (`INV-001`), stand up the *SoR1* parity/native-run harness with all device reads answered from day 1 (`D-118`), and emit disjoint callee-first lifting batches (`R1`, `R5`, `R6`, `R8`).
- **Current status:** `Done` (2026-12-22). Review rounds: [ledger](../research/m3-review-ledger.md).
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Run `callgraph.py --game sor1` (with jump-table targets rooted) + multi-route `run_mdrt` / Genesis Plus GX whole-game traces (1P & 2P Axel/Blaze/Adam, 2P team throws/vaults, police-car bazooka/napalm specials, all 8 stages & bosses, 1P good ending, 2P good & bad betrayal endings, `USA` `$A0` & `JP` `$20`); verify `0` unmanifested PCs and `0` unindexed `CORE.PAK` reads; upfront triage TSV for never-run entries; `tests/parity/sor1_parity.sh` (answering all device reads from day 1, `D-118`, plus mutant rejection and `CAPS_CACHE`) and `tests/parity/sor1_native_run.{c,sh}` skeleton; emit disjoint `research/m3.2-lift-queue.tsv` with file ownership and cold-file markings (`D-115`).
  - *Exclusions:* Bulk gameplay C lifting is `M3.2b`.
  - *Deliverables:* `sor1_manifest.json`, `research/m3.2-sor1-enumeration.md` (proposed), `research/m3.2-lift-queue.tsv` (proposed), never-run triage TSV, `tests/parity/sor1_{parity,native_run}.sh`, and a *SoR1* mode of `tools/decomp/coverage_gate.py` (it pins *SoR2*'s routes, routine count and ledgers today) for `M3.2b`'s `COV-001` check.
- **Relevant files, modules, interfaces & reference documents:** `tools/decomp/{callgraph.py,verify_coverage.py,coverage_gate.py}`, `tools/host_ref/{mdrt,genesis_plus_gx}`, `tests/parity/`, `docs/discoveries.md` (`D-039`, `D-118`, `D-120`).
- **Prerequisites & dependency IDs:** `M3.1c`.
- **Observable acceptance criteria:**
  - `0` dynamic PCs outside `sor1_manifest.json` and `100%` of route ROM data reads in `CORE.PAK` across `USA` and `JP` routes; P2 join vs. idle negative check passes in both references; disjoint batch queue ready for parallel lifting.
- **Validation commands & expected results:** `V1`, `V2` + `verify_coverage dynamic` (*SoR1*) -> `PASS`.
- **Failure cases, compatibility concerns & recovery needs:** Record any unmanifested indirect dispatch table and extend `callgraph.py` before bulk lifting begins.
- **Known uncertainties & replanning conditions:** Optional corroboration against `Dandaman955/Streets-of-Rage-1-Disassembly-Redux` (`Q-004`) stays strictly optional; ROM bytes + reference execution are authoritative.
- **Execution readiness & blockers:** `Done` (2026-12-22). Review rounds: [ledger](../research/m3-review-ledger.md).

### M3.2b Lift complete SoR1 gameplay and close coverage

- **Purpose & requirement served:** Lift 100% of reachable *SoR1* gameplay (~45 KiB, `USA` & `JP`) into standalone SH-2-clean C (`src/sor1/game/`) on `sor_yield_frame()` with zero `m68k_t`, zero `D-120` partial `@routine` traps, and strict `COV-001` static coverage closure (`R1`, `R5`, `R6`, `R8`).
- **Current status:** `In progress`; `M3.2a` is Done.
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Parallel callee-first lifting waves over disjoint `src/sor1/game/sor1_<area>.c` + `tests/parity/sor1/<entry>.c` batches; apply `SOR1_COLD_CODE` (`-Os`) to non-combat menus/endings/boot files early (`D-115`); model cross-routine register hand-ons (`D-124`) and `$000000` vector-table reads (`D-134`) explicitly where reached; keep `sor1_outside_slice` limited strictly to proven unreachable/oob-guard sites in a tracked ledger; close `verify_coverage static` (`V3`, `V12`) and `COV-001` wrapper check (sound driver entries explicitly owned by `M3.3-audio` until merged).
  - *Exclusions:* Saturn VDP1/VDP2 renderer and SCSP audio binding belong to `M3.3-*`.
  - *Deliverables:* Complete `src/sor1/game/*.{h,c}`, `tests/parity/sor1/*.c`, *SoR1* sites/tags/triage ledgers, and passing `verify_coverage static`.
- **Relevant files, modules, interfaces & reference documents:** `src/common/sor_fiber.h`, `src/sor1/game/` (proposed), `tests/parity/sor1/` (proposed), `tools/decomp/{verify_coverage.py,coverage_gate.py}`, `docs/discoveries.md` (`D-039`, `D-115`, `D-118`, `D-120`, `D-124`, `D-134`).
- **Prerequisites & dependency IDs:** `M3.2a`.
- **Observable acceptance criteria:**
  - `verify_coverage static --defer-sound` exits `0` (`0` open entries, `0` duplicate `@routine` tags, `0` reachable `sor1_outside_slice` traps); every lifted spec passes ASan/UBSan parity + mutant rejection (`V5`); the game code's SH-2 size recorded (`saturn/game_size.sh sor1`; no program links it yet, so `__end <= 0x060F8000` is checked in `M3.3-slice`).
- **Validation commands & expected results:** `V1`, `V3`, `V5`, `V12` -> all `PASS`.
- **Failure cases, compatibility concerns & recovery needs:** Disallow partial `@routine` tags on multi-stage/multi-ending dispatchers from the first commit so `D-120` cannot recur.
- **Known uncertainties & replanning conditions:** None beyond lifting discoveries fed back through `research_log.md`.
- **Execution readiness & blockers:** `In progress`; `M3.2a` is Done.

### M3.2c Verify SoR1 host campaign equivalence

- **Purpose & requirement served:** Prove integrated host whole-game equivalence for `src/sor1/game/` across all `USA` (`$A0`) and `JP` (`$20`) campaigns (`R1`, `R5`, `R6`, `R8`).
- **Current status:** In review ([record](../research/m3.2c-sor1-campaign-parity.md)).
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Run `tests/parity/sor1_native_run.sh` across all 1P, 2P, team-throw/vault, police-car bazooka/napalm, Stage 1–8, continue/game-over, 1P good ending, and 2P good/bad betrayal ending routes in both `USA` (`ntsc-u`) and `JP` (`ntsc-j`) modes; verify negative failure cases (idle, mutant, etc.) are rejected; fix any campaign-level register hand-on or cartridge-read gaps.
  - *Exclusions:* Saturn runtime integration belongs to `M3.3-*`.
  - *Deliverables:* `research/m3.2c-sor1-campaign-parity.md` and green `sor1_native_run.sh`.
- **Relevant files, modules, interfaces & reference documents:** `src/sor1/game/**`, `tests/parity/sor1_native_run.{c,sh}`, `docs/discoveries.md` (`D-124`, `D-134`).
- **Prerequisites & dependency IDs:** `M3.2b`.
- **Observable acceptance criteria:**
  - `0` work-RAM or VDP diffs across all `USA` and `JP` routes; all negative failure cases rejected; full `sor1_parity.sh` suite green.
- **Validation commands & expected results:** `V1`, `V5`, `V6` (*SoR1* all routes, `USA` + `JP`) -> `PASS`.
- **Failure cases, compatibility concerns & recovery needs:** Record any new cross-routine register contract or lost-tick finding in `docs/discoveries.md` and `known_unknowns.md`.
- **Known uncertainties & replanning conditions:** *SoR1*'s lost ticks (`D-140`) are settled (Colin, 2026-12-22): the native game does not lose them, and the parity run takes the reference's lost ticks as given. Any other tick difference fails.
- **Execution readiness & blockers:** `In progress`: in review; `M3.2b` is Done.

### M3.3-slice Bring up the first native SoR1 build

- **Purpose & requirement served:** Produce the first native `SOR1.BIN` that runs on the Saturn, so the four `M3.3` streams complete one shared build instead of each making its own (`R1`, `R2`, `R8`). It is *SoR1*'s counterpart of `M2.2b`.
- **Current status:** `Blocked` on `M3.2c`.
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* the Saturn entry point and frame loop for `src/sor1/game/` on `sor_yield_frame()`; `SOR1_SLICE=1` in `saturn/disc/Makefile` and `build_collection.sh`, which builds the native game instead of `stub_game_main.c`; loading `CORE`, `PLAYERS`, `ART` and `SFX` from the disc; the smallest VDP1/VDP2 output that shows menus and Stage 1; the `Streamed` Stage 1 music; two pads.
  - *Exclusions:* everything the `M3.3-load`, `-video`, `-audio` and `-user` cards add: the fault screen, the cart cache decision, `Original` display, sound effects and `Synthesized`, editions, saves and the pause menu. `SOR1_SLICE` stays off by default; `M3.3-emulator` makes the native build the default.
  - *Deliverables:* `src/sor1/{render,saturn}/**`, the build wiring, and `research/m3.3-slice.md` (proposed), which names the files each of the four streams owns next.
- **Relevant files, modules, interfaces & reference documents:** `src/sor2/{render,saturn}/**` (pattern), `src/common/**`, `saturn/disc/{Makefile,build_collection.sh,footprint.x}`, [M2.2b record](../research/m2.2b-sor2-slice.md).
- **Prerequisites & dependency IDs:** `M3.2c`.
- **Observable acceptance criteria:** On `-ss.cart none`, a scripted run boots from the launcher through the menus and plays Stage 1 to its end with one and with two players, in step with the host reference; Stage 1 checkpoint pictures match `md_render` apart from listed differences; frame times are recorded, and late frames are listed for the stream that owns them; `0` forbidden symbols (`V8`); `__end <= 0x060F8000`.
- **Validation commands & expected results:** `V1`, `V6`, `V8`, and `V9`/`V10` adapted to *SoR1* -> pass.
- **Failure cases, compatibility concerns & recovery needs:** The default collection build and `SOR2.BIN` must not change. In `CORE.PAK`, 60 of 103 entries start at an odd cartridge address but on a multiple of 4 in RAM, so an even cartridge address there is an odd Saturn address: read such data byte by byte (`sor1_be16`, `sor1_be32`), never by a word access or DMA (`M3.1c` review, round 13).
- **Known uncertainties & replanning conditions:** If Stage 1 is far from 60 fps, find the cause here, before the four streams start.
- **Execution readiness & blockers:** `Blocked` on `M3.2c`.

### M3.3-load Implement SoR1 residency and cache

- **Purpose & requirement served:** Load *SoR1*'s four packs once at boot and keep them ([record](../research/m3.1c-sor1-packer.md), `D-139`), then leave the CD to the music; post-init fault screen on `libsor_saturn` (`D-125`, `R2`, `R4`, `R7`).
- **Current status:** `Done` (Emulator, 2026-12-24; [record](../research/m3.3-load.md)).
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Reuse `sat_pak.c` boot-time FAD table (`>= 128` entries per directory, `0` runtime directory reads); `ART.PAK` whole in the stage region and `PLAYERS.PAK` in one player slot (`M3.1c`; there are no stage packs, and `PLAYERS.PAK` holds all three characters, so neither a stage change nor a P2 join reads a pack); after boot only the music streams read the CD during play; decide whether the 4 MiB cart cache has any use for *SoR1*; post-renderer fault screen; `EXP-0101` CD block reset inherited via `sat_hw_init()`.
  - *Deliverables:* `src/sor1/saturn/sor1_residency.c` + `sor1_sat_load.c` (proposed) and Mednafen residency checks: no pack read after boot, through stage changes and a P2 join (`none` & `extram4`).
- **Prerequisites & dependency IDs:** `M3.3-slice`.
- **Observable acceptance criteria:**
  - Whole campaigns run with `0` pack reads after boot, `0` residency misses, `0` BGM starves, `0` CD errors on stock 2 MiB and 4 MiB cart.
- **Validation commands & expected results:** `V8`, `V10` (residency, with a P2 join and stage changes, on `none` & `extram4`) -> `PASS`.
- **Failure cases, compatibility concerns & recovery needs:** Refuse oversized packs explicitly on the post-init fault screen.
- **Execution readiness & blockers:** `Blocked` on `M3.3-slice`.

### M3.3-video Implement SoR1 renderer and display modes

- **Purpose & requirement served:** Implement *SoR1*'s direct VDP1/VDP2 renderer on `sat_video.c` incorporating all *SoR2* visual and timing fixes (`D-111`, `D-127`, `D-137`, `R3`, `R4`, `R5`).
- **Current status:** `Done` (Emulator, 2026-12-25; [record](../research/m3.3-video.md)).
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* `NBG0`/`NBG1` per-character priority + line/column scroll, `NBG2` 4-row fixed HUD, VDP1 sprites from packs, VDP1 bottom-row clear polygon (preventing sprite trails on lines 197–223), VDP1 pre-clipping off (`D-137`), avoid row-major sprite re-layout (`D-137`), `Smooth`/`Original` display modes, lifetime `sor1_probe_t` scalar counters (`QA-003` v8 format), and explicit audit of Shadow/Highlight or HBlank raster writes across Stages 1–8 and endings (`known_unknowns.md`).
  - *Known fault to fix:* the character profiles in `attract` (ticks 11,300 to 12,000 and around) use planes 128 cells wide, of which the renderer draws 64 ([record](../research/m3.3-slice.md#not-done-here)). Its checkpoints must include that screen. VDP1 lists are also dropped in Stage 1 play: `2p-good-ending` 10076 and `1p-blaze` 10262.
  - *Deliverables:* `src/sor1/render/**` (proposed) and paired `md_render` screenshot verification record.
- **Prerequisites & dependency IDs:** `M3.3-load`.
- **Observable acceptance criteria:**
  - Paired `Smooth` and `Original` checkpoints match `md_render` in the title and menus, each of Stages 1–8, every boss and both endings (including police-car special and any Shadow/Highlight effects); lifetime probe reports `0` leaks and captures VDP1 margin cleanly.
- **Validation commands & expected results:** `V8`, `V9`, `V10` (*SoR1* picture + frame checks) -> `PASS`.
- **Failure cases, compatibility concerns & recovery needs:** Map any Shadow/Highlight spotlight/explosion darkening onto VDP2 color-calculation / VDP1 mesh cleanly rather than dropping it.
- **Execution readiness & blockers:** None: done.

### M3.3-audio Integrate SoR1 dual-mode audio and Sound Room

- **Purpose & requirement served:** Deliver complete *SoR1* Dual-Mode Audio (`Streamed` default + `Synthesized` toggle) and wire the *SoR1* Sound Room provider in `LAUNCHER.BIN` (`D-126`, `D-128`, `D-129`, `D-130`, `R4`, `R5`).
- **Current status:** `Done` (Emulator, 2026-12-26; [record](../research/m3.3-audio.md)).
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Native C lift of *SoR1*'s 68000 sound driver (`src/sor1/sound/`, zero `m68k_t`, call-for-call WRAM & device-write parity against cartridge driver per `D-129`); `Streamed` mode (`.ADP` + `SFX.PAK` (11 samples, 16 requests) + live FM/PSG SFX via direct SCSP slot writes per `D-126`/`D-130` if `M3.1b` shows live is required); stop-ack before FIFO reset and TL fade with SDIR off (`D-128`); `Synthesized` mode (`ym_scsp.c`); `LAUNCHER.BIN` `ui_jukebox.c` *SoR1* `sat_sound_provider_t`.
  - *Deliverables:* `src/sor1/sound/**`, `src/sor1/saturn/sor1_sat_sound.c` (proposed), updated `src/launcher/ui_jukebox.c` (*SoR1* provider), and host + Mednafen audio verification.
- **Prerequisites & dependency IDs:** `M3.3-slice`; `M1.3-sound` (creates the `ui_jukebox.c` this card extends).
- **Observable acceptance criteria:**
  - Native sound driver matches reference call-for-call (`0` diffs); Streamed wraps/rejoins seamless under live SFX; Streamed ↔ Synthesized switches pass `0x5351` handshake and restore `SFX.PAK` CRC on both carts; Sound Room auditions *SoR1* tracks with live `Y` toggle.
- **Validation commands & expected results:** `V1`, `V5` (sound driver parity), `V8`, `V10` (`audio_gate.py` on `none` & `extram4`) -> `PASS`.
- **Failure cases, compatibility concerns & recovery needs:** Check `LAUNCHER.BIN` `__end <= 0x060F8000` with *SoR2* + *SoR1* providers linked. On the cartridge the title song `$83` holds for 35 frames right after its first driver tick (`attract` replay, `M3.1c` review, round 13; cause not traced), and the stream does not: check that the title picture and music stay together. `S1_87` alone peaks 0.3 dB under Mednafen's output clip: measure it with effects over it.
- **Execution readiness & blockers:** None: done.

### M3.3-user Bind SoR1 controls editions and saves

- **Purpose & requirement served:** Connect `SOR1.BIN` to `LAUNCHER.BIN` options, `USA`/`JP` edition switching, 6-button QoL, Pause menu return, and `SOR_COLL_01` v2 saves (`D-131`, `D-135`, `D-136`, `R3`, `R4`, `R7`).
- **Current status:** `Done` (Emulator, 2026-12-25; [record](../research/m3.3-user.md)).
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* `boot_handoff_t` options (`ED_SOR1_USA` `$A0` / `ED_SOR1_JP` `$20`, audio/display mode, start stage, optional 50 Hz pacing per `Q-002 (d)` — `D-131`: *SoR1*'s PAL code is a 240-line display and the sound tempo only); 6-button QoL (`A` police, `B`/`C` combat, `X` = `B+C` back-attack) + per-port remap; Pause menu (`Resume`, profile toggles, `Return to Collection Shelf`) + `L+R+Start` hold return with save-before-stage and retry screen on CRC faults (`D-136`); `SOR_COLL_01` v2 Top-10 scores & highest stage per `(edition, character)`; `sat_bup_init()` called before video/text init (`M0.2`).
  - *Deliverables:* `src/sor1/saturn/sor1_sat_user.c` + `sor1_sat_io.c` (proposed) and switch/BUP gate results.
- **Prerequisites & dependency IDs:** `M3.3-load`.
- **Observable acceptance criteria:**
  - Switch, CRC-fault retry, `bup-foreign`, and `bup-full` gates pass on both carts; resuming from Pause matches plain pause byte-for-byte outside driver RAM/stack; `SOR1` scores never corrupt `SOR2` slots.
- **Validation commands & expected results:** `V8`, `V10` (`exec_gate.py` switch, `bup-foreign`, `bup-full` on `none` & `extram4`) -> `PASS`.
- **Failure cases, compatibility concerns & recovery needs:** Check `SOR_COLL_01` size remains `<= 1,536 B + CRC`.
- **Execution readiness & blockers:** None: done.

### M3.3-emulator Integrate and verify native SoR1

- **Purpose & requirement served:** Merge `M3.3-load`, `M3.3-video`, `M3.3-audio`, and `M3.3-user`, flip `TARGET=sor1` to build native `SOR1.BIN` by default (replacing `stub_game_main.c`), verify full-title gates on both carts/editions/audio modes, and stage the console kit for Colin (`R1`–`R10`, `D-137`, `D-138`, `DOC-001`, `QA-003`).
- **Current status:** `Done` (Emulator, 2026-12-26; [record](../research/m3.3-sor1-verification.md)). Late ticks and VDP1 overruns wait for Colin.
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Default `TARGET=sor1` in `saturn/disc/Makefile` (`SOR1_SLICE=0` retains stub if needed); `--wrap` `-fno-lto` pad step at frame start (1.08-frame latency) and sound step after commit (`D-137`); verify `EXP-0101` CD block reset (`D-138`) + `MANIFEST.BIN` reload + `Stack-S = 0x06001E00`; full 1P & 2P Stages 1–8 + police-car bazooka/napalm specials on `-ss.cart none` and `extram4` in both `Streamed` and `Synthesized` modes and both `USA` & `JP` editions; `QA-003` footprint/performance JSON record; stage clean `MODE1/2352` `BIN/CUE` under `build/hardware-m33-sor1/` with `signoff_forms.py` (`DOC-001`).
  - *Exclusions:* Physical Saturn console sign-off is `M3.3-hardware`.
  - *Deliverables:* Default `TARGET=sor1` build, `research/m3.3-sor1-verification.{md,json}` (proposed), and a staged kit (`M3.3-hardware`).
- **Relevant files, modules, interfaces & reference documents:** `src/sor1/**`, `src/common/**`, `src/audio/ym_scsp.{h,c}`, `src/launcher/ui_jukebox.c`, `saturn/disc/{Makefile,build_collection.sh,footprint.x}`, `tools/saturn/{signoff_forms.py,performance_check.py}`, `docs/sonic_jam_master_plan.md` (§5, §6, §8 `M3.3`).
- **Prerequisites & dependency IDs:** `M3.3-load`, `M3.3-video`, `M3.3-audio`, `M3.3-user`.
- **Observable acceptance criteria:**
  - `verify_coverage.py` = `100.0%` across *SoR1* gameplay + sound driver (`V3`, `V12`, no `--defer-sound`); `V8` ELF scan shows `0` forbidden 68000/emulator symbols in `SOR1.BIN` and `LAUNCHER.BIN`; `__end <= 0x060F8000` and heap `<= 32 KiB`; `MANIFEST.BIN <= 8,192 B`; `DIR_ENTRIES >= 128` respected.
  - Police-car bazooka/napalm special and 2P Stages 1–8 co-op hold locked 60.0 fps (`0` unaccepted late commits, `0` VDP1 overruns, `0` audio starves, pad-to-picture latency `<= +0.5` frame over Genesis) on `-ss.cart none` and `-ss.cart extram4` in both `Streamed` and `Synthesized` modes and both `USA` (*Streets of Rage*) and `JP` (*Bare Knuckle*) editions.
  - `LAUNCHER.BIN` Sound Room plays *SoR1* `Streamed` and `Synthesized` tracks + SFX and toggles live via `Y` with seamless loop wraps.
- **Validation commands & expected results:** `V1`, `V3`, `V6`, `V7`, `V8`, `V9`, `V10`, `V12`, `project_check footprint`, and `signoff_forms check` -> all `PASS`.
- **Failure cases, compatibility concerns & recovery needs:** Any regression reopens its owning `M3.3-*` child task with a single-hypothesis test.
- **Known uncertainties & replanning conditions:** Hardware verification waits for `M3.3-hardware`.
- **Execution readiness & blockers:** Done.

### M3.3-hardware Obtain native SoR1 console acceptance

- **Purpose & requirement served:** Certify **Physical Saturn Satiator Sign-Off #2** on Colin's physical Sega Saturn (stock 2 MiB and 4 MiB RAM cart) for native `SOR1.BIN` + Launcher integration (`R2`, `R3`, `R4`, `R7`, `R10`).
- **Current status:** `Done` (*SoR1* accepted by Colin on his console, 2026-12-30; [record](../research/m3.3-hardware-signoff.md)).
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Stage `M3.3-emulator`'s hash-verified `MODE1/2352` `BIN/CUE` + hardware checklist (`USA` & `JP` boot, 2P co-op + team throw + police bazooka/napalm special, `Streamed` & `Synthesized` audio + Sound Room, `Smooth`/`Original` display, `L+R+Start` shelf switch between `SOR1.BIN` and `SOR2.BIN`, `SOR_COLL_01` save persistence on stock 2 MiB and 4 MiB cart), set status to `Ready for sign-off`, and record Colin's hardware report.
  - *Exclusions:* Agents never set `M3.3-hardware` or `M3.3` to `Done` without Colin's physical console sign-off (`V11`).
  - *Deliverables:* The staged kit + checklist (its folder is in `research/m3.3-hardware-signoff.md`), and Colin's results in that record.
- **Relevant files, modules, interfaces & reference documents:** `docs/hardware_acceptance.md`, `research/m3.3-sor1-verification.md`, `TASKS.md`.
- **Prerequisites & dependency IDs:** `M3.3-emulator` (must pass 100% emulator/host gates first).
- **Concrete implementation guidance:** Follow `V11` and verify multi-game `LAUNCHER.BIN` ↔ `SOR1.BIN` ↔ `SOR2.BIN` transitions preserve `SOR_COLL_01` scores for both titles without cross-slot corruption.
- **Observable acceptance criteria:** Candidate staged and set `Ready for sign-off`; closed `Done` only upon Colin's physical console confirmation.
- **Validation commands & expected results:** `V11` SHA-256 verification against `M3.3-emulator`.
- **Failure cases, compatibility concerns & recovery needs:** Any hardware defect reopens `M3.3-emulator` with a single-hypothesis diagnostic test.
- **Known uncertainties & replanning conditions:** None beyond physical hardware run.
- **Execution readiness & blockers:** Done.

### M4.1 Measure and build multi-edition SoR3 packs

- **Purpose & requirement served:** Measure all three *Streets of Rage 3 / Bare Knuckle III* retail cartridges (`USA` `streets-of-rage-3-usa.md`, `JP` `bare-knuckle-3-japan.md`, `EU` `streets-of-rage-3-europe.md` — three genuinely distinct ROM binaries in `references/source_inventory.json`) against stock 2 MiB §3.2 budgets, probe the sound driver (the 68000's; the Z80 copies FM writes and plays samples: `D-062`, corrected), and implement `tools/pack/pack_sor3.py` plus *SoR3* `.ADP` stream rendering (`R1`, `R2`, `R4`, `R8`).
- **Current status:** `In progress`, split into eight rows ([plan](superpowers/plans/2026-12-26-m4.1-sor3-split.md)).
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Run a 3-cartridge size & delta census across `USA`, `JP` (*BK III*), and `EU`: measure playable + unlockable character packs (`P_AXEL`, `P_BLAZE`, `P_SKATE`, `P_ZAN`, `P_ROO`, `P_SHIVA`, `P_ASH` — including JP-exclusive Ash and edition sprite/palette diffs) against the `214 KiB` per-player slot, stage words 0 to 7 with their branches (four ways through 4, the doors of 5, then 6 or 7: `research/m4.1a-sor3-ref.md`) + 4-ending packs and section packs against the `304 KiB` section region, `CORE_US.PAK` / `CORE_JP.PAK` / `CORE_EU.PAK` against `g_core_pak` (`96 KiB`, in Low WRAM; with the sound driver's tables, table of requests and effects), all songs' sequence data as one pack against the `128 KiB` ring at `0x002CF000` (`Synthesized` only), and `SFX.PAK` against the `352 KiB` (`0x08000`–`0x5FFFF`) `Streamed` and `Synthesized` Sound RAM layouts; audit *SoR3*'s 68000 music/effects driver (`$1A8000`) and the Z80's sample player (`D-062`, corrected) so that `Synthesized` mode's native C lift is sized before `M4.3`; populate `"sor3"` in `tools/pack/bgm_tables.json` (covering any `JP` vs. `USA/EU` track table differences) and verify `.ADP` streams + total trilogy disc budget (`<= 700 MiB` CD-R); implement `tools/pack/pack_sor3.py`, with one file more for each edition for late reads (the [budget](../research/m4.1e-sor3-budget.md#8-late-reads-the-safety-net), section 8, says what it holds) (Nemesis (inner loop `$00149E`) / Enigma offline decompression; `M4.1a-ref` found no caller of the Kosinski routine; graceful 1-of-3 / 2-of-3 / 3-of-3 ROM subset builds) and wire `SOR3_PACKS=1` into `build_collection.sh`.
  - *Exclusions:* Gameplay C decompilation is `M4.2`; Saturn VDP2/SCSP runtime binding is `M4.3-emulator`.
  - *Deliverables:* `research/m4.1-sor3-census-and-packer.{md,json}` (proposed), `tools/pack/pack_sor3.py` (proposed), `"sor3"` entries in `tools/pack/bgm_tables.json`, and subset-build + Mednafen pack/stream verification tests.
- **Relevant files, modules, interfaces & reference documents:** `local/inputs/{streets-of-rage-3-usa.md,bare-knuckle-3-japan.md,streets-of-rage-3-europe.md}`, `references/source_inventory.json`, `tools/pack/{rom_catalog.py,render_bgm_streams.py,bgm_tables.json}`, `src/common/{sor_game_mem.h,sat_audio_layout.h}`, `docs/sonic_jam_master_plan.md` (§2.2, §3.2, §4.1, §4.2), `docs/discoveries.md` (`D-062`).
- **Prerequisites & dependency IDs:**
  - `M3.3-emulator` (Colin, 2026-12-25: not the console sign-off) before opening the largest (`3` distinct 3 MiB ROMs, branching stages) title in the trilogy.
- **Concrete implementation guidance:**
  - Verify single-ROM builds independently for **each** of the three *SoR3* files (`USA`-only, `JP`-only, `EU`-only) as well as all three together (`R8`); never let `pack_sor3.py` assume `streets-of-rage-3-usa.md` exists when building *Bare Knuckle III* (`JP`).
  - Check cumulative `/AUDIO/S1_*.ADP` + `S2_*.ADP` + `S3_*.ADP` + `.PAK` + `.BIN` byte total early in `M4.1` so any 25-pass retuned track analogous to *SoR2*'s `34.3 MiB` `S2_17` cannot push the final collection ISO over standard `700 MiB` (`333,000`–`360,000` sectors) CD-R media.
- **Observable acceptance criteria:**
  - Census proves all 7 playable/unlockable character packs (`<= 214 KiB` each), all sections, demos, screens and endings (`<= 304 KiB` active; 2.2 loaded in two steps), `CORE_US/JP/EU.PAK` (`<= 96 KiB`), the songs' pack (`<= 128 KiB`), `SFX.PAK` (`<= 352 KiB`), and trilogy ISO total (`<= 700 MiB`) fit stock 2 MiB Saturn and CD-R limits.
  - `pack_sor3.py` passes host decompression/cartridge equality checks across `USA`-only, `JP`-only, `EU`-only, and 3-ROM inputs; all *SoR3* `.ADP` streams pass `render_bgm_streams.py check` and Mednafen `audio_gate.py`.
- **Validation commands & expected results:** `V1` (`pytest` including 1/2/3-ROM subset matrix), `render_bgm_streams.py check --game sor3`, and Mednafen pack/audio loader checks on `none` and `extram4` -> all `PASS`.
- **Failure cases, compatibility concerns & recovery needs:** `sor_game_mem.h` is compiled per-executable (`SOR3.BIN` links separately from `SOR2.BIN`), so *SoR3* has its own Low WRAM regions. They follow from the plan that Colin said yes to on 2026-12-27 ([budget](../research/m4.1e-sor3-budget.md), sections 4 and 7): players at `0x00200000` and `0x00235800`, core at `0x0026B000`, section at `0x00283000`, end `0x002CF000`. What *SoR3*'s sound driver reads: its tables, table of requests and effects are in the core pack, loaded once at the game's start for both audio modes; its 36 songs (113,774 B) are a pack of their own in the ring at `0x002CF000`, in `Synthesized` only, where no stream uses it. `M4.3`'s loader reads that pack at the start in this mode and at every switch to it (record, section 4). `SOR3.BIN` must keep `__end <= 0x060F8000`. Its image is far over 400 KiB (Modelled; the budget, section 6). Since `M4.2a-image` ([record](../research/m4.2a-image.md)) the source takes it up to 847,872 B and stages it from `0x00200000`; every other image keeps 400 KiB and `0x00250000`. Before the return to the launcher *SoR3* must have stopped all that reads Low WRAM, its sound driver first: the launcher's image is staged over the core and section packs. If the gate in the `M4.2` card finds a miss of size or speed, ask Colin before going further: the record recommends an order of reserves (shorter test logs, a program for each edition, the screens' code as an overlay), but he has not decided the last two. In `Streamed`, *SoR3* alone keeps 16,384 samples of white noise at `0x7C000`.
- **Known uncertainties & replanning conditions:** Exact structural diff between `USA`, `JP` (*BK III*), and `EU` 68000 code binaries (single unified `SOR3.BIN` with edition tables vs. shared core + edition data modules) was measured by `M4.1b-editions`: one source and one program can hold all three (`D-153`). How to fit the code was decided on 2026-12-27: tables in Low WRAM, one program (`M4.1e-budget`). Open until measured on the Saturn: the size of the code, its speed with the tables there, and how the shorter noise sounds.
- **Execution readiness & blockers:** `M4.1a-ref` to `M4.1e-packs` are Done ([packs' record](../research/m4.1e-sor3-packs.md)). `M4.1f-disc` is Done ([record](../research/m4.1f-disc.md)): the directory reader in `src/common/sat_pak.c` lost a file whose record ends exactly on a sector's end (D-164), and `src/launcher/jukebox_model.c` did not know `SFX_JP.PAK`; it is Done when discs with 45 and 77 songs are read without the filler, and the Sound Room of a disc with Japan's cartridge alone has the 44 samples. `M4.1g-songs` is Done ([record](../research/m4.1g-sor3-songs.md)): all 34 songs pass `audio_gate.py` on `none` and `extram4` (`songs_gate.sh` with `GAME=3`). `S3_12`, which failed the gate's rule on steps at the join of its loop, and `S3_19`, which could, now join a few frames later; the rule is unchanged. The core packs named `CORE_…` above are the first pack in `US.PAK`, `JP.PAK` and `EU.PAK` (D-163). The pack loader check in Mednafen needs *SoR3* code for these three files and belongs to the task that writes their loader.

### M4.2 Enumerate and lift complete SoR3 gameplay

- **Purpose & requirement served:** Enumerate 100% of *SoR3 / Bare Knuckle III* 68000 gameplay code across `USA`, `JP`, and `EU` cartridges, reconcile cross-edition code/data shifts, decompose into disjoint file-owned batches, and lift 100% of *SoR3* gameplay (`run/roll`, Okamoto blitz-upgrade gauge, 7 playable/boss-code characters including Roo/Shiva/Ash, branching stage words 4 to 7, all 4 endings, and `USA`/`JP`/`EU` balance/story/censorship differences) into standalone SH-2-clean C (`src/sor3/game/`) with full ASan/UBSan parity and host campaign equivalence (`R1`, `R5`, `R6`, `R8`).
- **Current status:** `In progress` in steps, `M4.2a-image` to `M4.2d-harness` ([TASKS.md](../TASKS.md)); the bulk lift goes on in parts from `M4.2f-lift1`, its batches from 24 on wait for `M4.2e-nemesis`.
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Run `callgraph.py` across `streets-of-rage-3-usa.md`, `bare-knuckle-3-japan.md`, and `streets-of-rage-3-europe.md` plus multi-branch whole-game reference traces (1P & 2P, all 7 playable/secret characters, stage word 4 to 7 branches & all 4 endings (3 in Japan) across `USA`, `JP`, and `EU`); align identical routines across the 3 ROMs via instruction/symbol mapping so edition differences become data/edition-flag branches rather than triple-copied C code; **planning gate sub-step:** emit `research/m4.2-lift-queue.tsv` and assign disjoint file batches; lift 100% of reachable *SoR3* gameplay onto `sor_yield_frame()` (`0` `m68k_t`, `0` `outside_slice` on any reachable or intra-routine branch per `D-120`); pass ASan/UBSan subroutine parity + mutant rejection and host whole-game native equivalence across all 3 editions and all 4 ending branches.
  - *In scope, before the first Saturn image: room for the larger program.* Raise the 400 KiB limit for `SOR3.BIN` to what `__end <= 0x060F8000` allows; *SoR1* and *SoR2* keep theirs. Four places hold it ([M4.1b](../research/m4.1b-sor3-editions.md), "Two limits"): `saturn/disc/footprint.x`, `saturn/disc/build_collection.sh`, `MAX_EXEC_BYTES` in `tools/disc/manifest.py`, and `SAT_EXEC_MAX_BYTES` in `src/common/boot_handoff.h` (checked by `sat_exec.c`); also the test `tests/unit/test_exec_gate.py` and the texts that name the limit. Stage the image from `0x00200000`: an address of its own in `boot_handoff.h`, for `SAT_LOW_STAGE_ADDR` is also where *SoR1* and *SoR2* keep their stage packs, and the copy's source in `exec_switch.S`. The launcher's rule in `M1.2` and `M1.3-gallery` (nothing it still needs from `0x00250000` up when a switch begins) then holds from `0x00200000`, where its covers lie. Built and tried with a padded stub by `M4.2a-image` ([record](../research/m4.2a-image.md)).
  - *In scope: the size and speed gate* (promised to Colin, 2026-12-27; this card alone has its full text). The speed half comes before the bulk lift, the size half runs along with it. **If either is a miss, stop and ask Colin before lifting more.**
    - *Size.* A few hundred instructions say nothing about the whole: in the finished games samples of 300 spread from 2 to 20 B an instruction, of 5,000 from 6 to 12 (a reviewer's count, 2026-12-30). So keep a running total of the game's code: at about 5,000, 10,000 and 20,000 lifted instructions, and at each wave after that, build all that is lifted for the Saturn and run `research/m4.1e-probes/owners.py FOLDER sor3`. Colin gets the figure each time.
      - *A miss:* from about 20,000 instructions on, a total over 8.86 B an instruction: stop and ask Colin. That is an early warning, on the careful side. The budget's 8.86 divides by the whole call graph, 61,666 instructions with dead code; over the 60,499 that are lifted the same room gives about 9.03 B before one program no longer fits (Modelled). The totals at 5,000 and 10,000 are only reported, with their spread. The estimate is about 8.6 (Modelled, [budget](../research/m4.1e-sor3-budget.md), section 6).
      - *The link:* a table in the program keeps alive only the functions that no lifted function calls yet. Compare the tagged functions with the symbols of the link: one may be missing only if a lifted caller in the link has it inlined. A table of all functions must not be used against 8.86: it raises *SoR1* from 8.43 to 9.21 and *SoR2* from 8.56 to 8.78 (a reviewer's link, 2026-12-30).
      - *Japan's own routines* (3,420 instructions of the game; 3,142 without dead code and with split routines joined, see the [queue's record](../research/m4.2-sor3-enumeration.md)): the tool reads only the USA's cartridge, so it counts their C and not their instructions. Tag them `@routine JP $......`, which the tool passes over, and add their lifted instructions by hand before you compare with 8.86.
      - *Not judged here:* the sound driver, counted apart when it is lifted (estimate 4.73), and the rest of the image (estimate 107,280 B), judged at the first real link of *SoR3*, in `M4.3-emulator`'s first slice and so after the lift.
    - *Speed.* A few hundred instructions make no frame of the game, so time the two costs that the estimate is made of, in a small bench: the free-running timer at clock/8, interrupts masked, an empty run subtracted, as `saturn/natbench` and `saturn/hwcost` do. The machine is in their state too: slave SH-2 stopped, sound CPU off, VDP1 idle, VDP2 display off. With the slave running, Mednafen's rows were up to 20% slower ([hwcost](../research/experiments/EXP-0035/hwcost.md)). Each cost has one setup, and only that one decides.
      - `S`, one longest search with a cold list and warm code. The limit is 258 cycles (Modelled: 6 steps of 30, and a cache line of 13 for each step).
        - *What:* the lookup that the lifted code calls, on the largest list (1,002 spans: 4.7, Japan, Axel and Blaze, `Synthesized`, so with the songs' span), in High WRAM. Search only for the starts of spans that need 6 steps, counted on the host as `sat_spak_lookup_range` halves the entries of a 4 KiB page and the one entry before them: 114 of the 1,002, in five pages. The other starts need 1 to 5 steps and would make `S` too small.
        - *One run:* all 114, one after the other. Before each, forget the last span found (else the lookup does not search) and purge those same entries with `cpu_cache_area_purge`, 15 bytes more than they take, or their last line can stay in the cache. This function of the pinned Yaul clears only the lines it is given and runs uncached; `cpu_cache_purge`, which the benches use so far, would clear the code too. The empty run does the same with a function that returns at once.
        - *Code:* warm. One whole untimed run goes first, so the lines of the lookup's code, its page table and its variables are in the cache. The game pays for them again when other code has pushed them out; the 258 leaves that out, so `S` does too. Report the number of the code's lines beside `S`.
        - *Expected:* 249 by the same prices, for neighbouring entries share lines: 5.3 lines a search, not 6.
        - *Is the list cold?* Nothing in this project has used `cpu_cache_area_purge` yet. Time the run once more without the purges, in the empty run too: it must be faster, by about 30 cycles a search (5.3 lines at the 6 to 7 cycles that a miss costs in `hwcost`). If it is not, the purge did nothing and `S` does not count.
        - The one measurement so far, about 170 (M1.3, Saturn emulator), was of another program and other addresses, not this case.
      - `L`, one cold cache line of a table read from Low WRAM, less the same from High WRAM. The limit is 50 cycles (63 less 13). The setup is the rows `RD LO SEQ` and `RD HI SEQ` of `saturn/hwcost` (its default build, not the one with the slave's modes): 64 KiB in order, 4 reads of 32 bits a line, so 4,096 lines, each read once and none in the cache before; `L` is 4 times the difference of the two rows. Already measured so ([hwcost.md](../research/experiments/EXP-0035/hwcost.md)): 49.0 in the mode below, 49.7 on the console. Run both rows again in the bench's image.
    - *From there to a share of a frame:* (searches × `S` + lines × `L`) / 447,900 cycles. The counts are Confirmed (Host, the 22 routes): `reads` of each place in `research/m4.1e-sor3-budget.json` holds frames, then the sum and the most in one frame of table words, table lines, other words, other lines, table searches, other searches, all of the game alone; then, first for `Streamed` and then for `Synthesized`, the sum and the most of the sound driver's words, and of the lines and the searches of game and driver together. The table uses these last two pairs. `Streamed` has the driver's effect tracks only, `Synthesized` the whole driver. The average is the sums over all places by their frames. The worst takes the frame with the most searches and the frame with the most lines, which need not be one frame, without 3.2's lines (it copies art there). The record's "perhaps a fifth" is Europe's worst.

      | Edition, audio mode | Searches, lines a frame | Average at 258 and 50 | Most searches, lines | Worst at 258 and 50 |
      | --- | --- | ---: | --- | ---: |
      | USA, `Streamed` | 56.5, 69.5 | 4.0% | 188, 207 | 13.1% |
      | USA, `Synthesized` | 59.3, 71.6 | 4.2% | 210, 207 | 14.4% |
      | Japan, `Streamed` | 52.6, 65.7 | 3.8% | 184, 206 | 12.9% |
      | Japan, `Synthesized` | 55.5, 67.9 | 4.0% | 209, 206 | 14.3% |
      | Europe, `Streamed` | 59.2, 67.4 | 4.2% | 275, 206 | 18.1% |
      | Europe, `Synthesized` | 62.0, 69.5 | 4.3% | 293, 219 | 19.3% |

      *A miss:* round `S` and `L` to whole cycles, put them in the formula, and compare the shares before rounding with those at 258 and 50. A share that is larger, average or worst, in any row, is a miss; an equal one is not. So at `L` = 49 or 50, `S` = 258 passes and 259 is a miss. The tick does not blur this: a run and its empty run are together less than 8 cycles off, which is under 0.1 cycle a search and less for a line. Addresses may: in `hwcost` some figures moved by up to about 10% when code and data were linked elsewhere. The first valid run decides all the same; nobody links again to get under the limit. If `S` is over 234, a console 10% slower than the emulator would miss: tell Colin that with the result.

      *Result (2026-12-31, Mednafen, [record](../research/m4.2b-speed.md)):* `S` = 233, `L` = 49, a pass. It holds only for the search that was timed, `saturn/spanbench/search.c`, over one aligned list of 12 B entries. *SoR2*'s `sat_spak_lookup_range` took 404 cycles in the same bench, 381 to 390 inline (two reviewers' runs), a miss. **So the lifted code uses this search and never `sat_spak_lookup_range`; any other lookup is timed in this bench first and must stay within 258.**
    - *The machine.* Mednafen with `-ss.dbg_cem full` and `-ss.cart none`: in that mode each row of the cost benchmark was within about 10% of the console (`D-059`). Never the default mode, which charges nothing for fetching code (its data accesses cost the same). Colin was told on 2026-12-27 that this exact mode decides whether the work goes on, and that the same small speed test goes into the next console kit to confirm it. If he asks to have the console's result first, the bulk lift waits for it; if the console shows a miss later, ask him then.
  - *Exclusions:* Apart from that gate, Saturn VDP2 per-cell/line scroll renderer, audio synthesis/streaming binding, and Sound Room integration belong to `M4.3-emulator`.
  - *Deliverables:* `sor3_manifest_{us,jp,eu}.json` + cross-edition map `research/m4.2-sor3-enumeration.md` (proposed), `src/sor3/game/*.{h,c}`, `tests/parity/sor3/**` + `tests/parity/sor3_native_run.{c,sh}` (proposed), and `100.0%` 3-edition gameplay coverage verification.
- **Relevant files, modules, interfaces & reference documents:** `tools/decomp/{callgraph.py,verify_coverage.py}`, `tools/host_ref/{mdrt,genesis_plus_gx}`, `src/common/sor_fiber.h`, `src/sor3/game/` (proposed), `tests/parity/` (proposed `sor3` harness), `research/m4.1e-sor3-budget.md`, `tools/pack/sor3_layout.json`, the files of the image limit (scope), `docs/discoveries.md` (`D-062`, `D-119`, `D-120`).
- **Prerequisites & dependency IDs:**
  - `M4.1`: `CORE_US/JP/EU.PAK` and unpacked Nemesis (inner loop `$00149E`)/Enigma assets are required for `sor3_data()` and host whole-game parity. The core pack also has `$000004`–`$000007`, which five songs read, and the sound's data; `M4.2`'s own code asks for neither.
- **Concrete implementation guidance:**
  - *SoR3* runs `10–17%` more 68000 cycles/frame (`~6,851` busy instructions/frame, `D-062`, measured with the sound driver stalled: with it running, 8,179 cycles/frame more in attract and 13,212 in play in the USA, 8,492 and 6,405 in Europe, 6,629 and 13,198 in Japan, `research/m4.1a-sor3-ref.md`) and `1.7–2.6×` more VDP data-port writes than *SoR2*, though without *SoR2*'s massive VBlank DMA spikes. Keep hot per-frame combat/object/collision files at `-O2` (no `SOR3_COLD_CODE`) and mark branching story/cutscene/menu/ending files `SOR3_COLD_CODE` (`-Os`) while monitoring `__end <= 0x060F8000` at every batch merge.
- **Observable acceptance criteria:**
  - The gate's speed (before the bulk lift) and size totals (along with it) are recorded with the machine and its options, and none is a miss, or Colin has said how to go on. The speed test is ready for the next console kit.
  - The larger image: a `SOR3.BIN` of over 508 KiB (the stub, padded, without its 416 KiB `g_core_pak`, so that `__end` holds) is staged, starts, and returns to the launcher. *SoR1* and *SoR2* still switch both ways, and an image of theirs over 400 KiB is still refused.
  - `0` dynamic PCs outside `sor3_manifest` and `0` unindexed `CORE_{US,JP,EU}.PAK` reads across all 7 characters, stage word 4 to 7 branches, and 4 endings (3 in Japan) on `USA`, `JP`, and `EU`.
  - The lookup of the cartridge's data uses one list of the uncompressed spans of the open packs (core, players, the section being played, songs), built by the rule in section 6 of the [budget](../research/m4.1e-sor3-budget.md) (by start, the longer first, without spans that end no later than one before them); streams are found through their own packs' indexes; a host test has Shiva as a player in 0.2 and 7.3, where the enemy `$42`'s art lies behind two shorter spans of his, and in Japan's 0.1 Ash, with `$3E`'s art behind his; a list that is only sorted must fail it. The search is that of `saturn/spanbench/search.c` (since `M4.2d-harness` `src/sor3/game/sor3_data.c`), over one aligned list of 12 B entries, never `sat_spak_lookup_range`; any other lookup is timed in that bench first and must stay within 258 cycles. An address or a stream that no open pack holds goes to one function. In a **verification build** it stops the program with the address, as `src/sor2/` does in `sor2_fault.c`; in the **shipping build** it is a late read (the next point).
  - **Late reads** ([budget](../research/m4.1e-sor3-budget.md#8-late-reads-the-safety-net), section 8: the rules; decided by the coordinator on 2026-12-27; a build switch chooses between the two behaviours, and nothing else in the program differs). The lifted code keeps those rules, above all: a pointer from the lookup is not used after more than three later lookups. The host harness has the same four slots over the whole-data file and tests it: whole games of each edition with **no** pack open, so that every byte and stream comes through the slots. Work RAM and VDP equal the reference's.
  - The layout's packs hold what each place asks for (late reads do not replace this: each costs a hold of the picture): the kinds of object that other objects create in code, and that no list of the section names and no recorded run met, are in that section's packs (the budget's tool has the lists' own kinds since its review round 22, the lists whole since round 23, and since round 26 what the lists' containers and first actions, the players' characters and the names in the status bar bring, and since round 27 what the constant writes of a kind lead to; the character select draws Axel, Blaze, Skate, Zan and Roo only); and in the whole-game runs of the three editions no read falls outside the packs that `sor3_layout.json` gives to the place (sections, demos and screens). The same holds for what the budget has only as far as a run read it (section 1 there, "What is still only as read"): tables behind a section's root table, scene scripts, texts, palette lists that no section's list names, fonts, 5.0's fourth floor. The extent of each table is taken from the code that is lifted, and the whole table is in the place's packs. What is missing goes into the layout and the packs, and the budget is run again.
  - `verify_coverage.py` = `100.0%` reachable *SoR3* gameplay ownership across all 3 editions (`0` `outside_slice`, `0` `m68k_t`).
  - ASan/UBSan parity passes with mutant rejection on every routine, and `sor3_native_run.sh` matches the reference across full `USA`, `JP` (*BK III*), and `EU` campaign branches (`0` work-RAM or VDP diffs).
- **Validation commands & expected results:** `V1`, `V2` + `V3` + `V12` (*SoR3* 3-edition manifest & coverage), `V5` (*SoR3* ASan/UBSan parity), and `V6` (*SoR3* host whole-game `USA`/`JP`/`EU` branch runs) -> all `PASS`. For the larger image: `V8` and `V10` (`exec_gate.py`, both carts). For the gate: the bench's image in the quiet Mednafen profile with `-ss.dbg_cem full -ss.cart none`.
- **Failure cases, compatibility concerns & recovery needs:** Verify secret boss/character unlock codes (Roo, Shiva, *BK III* Ash) work natively in their respective editions and remain unavailable or edition-accurate where retail restricts them.
- **Known uncertainties & replanning conditions:** If `USA` vs. `JP` code divergence is larger than address-shifted tables in specific boss/cutscene modules, isolate edition-specific C handlers cleanly behind `sor3_edition_t` dispatch tables.
- **Execution readiness & blockers:** `M4.1` is Done. `M4.2a-image` to `M4.2d-harness` are Done and the bulk lift goes on in parts from `M4.2f-lift1`; its batches from 24 on are blocked on `M4.2e-nemesis`; the state is in [TASKS.md](../TASKS.md).

### M4.3-emulator Integrate and verify native SoR3

- **Purpose & requirement served:** Bind `src/sor3/game/` onto `libsor_saturn` to produce the standalone native `SOR3.BIN` executable (replacing the stub that `TARGET=sor3` builds from `src/stub_game/main.c`), implement *SoR3* VDP1/VDP2 per-cell + per-line scroll rendering (`D-062`), Dual-Mode Audio (`Streamed` `.ADP`+SFX and standalone native C `Synthesized` audio (the game's 68000 sound driver) onto `ym_scsp.c` + SCSP PCM), native 6-button controls (the cartridge's Y and Z attacks; blitz, run or roll on a button would be an addition; 3-button compatibility), `60 Hz / 50 Hz` option (`Q-002`), `SOR_COLL_01` saves across `USA`/`JP`/`EU`, and the *SoR3* Sound Room provider in `LAUNCHER.BIN` (`R1`–`R8`).
- **Current status:** `Blocked`.
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* **Planning sub-step before parallel edits:** split work into `sor3-load` (regions by `tools/pack/sor3_layout.json`, 2.2 in two steps; the list of spans in High WRAM, at most 1,002 of 12 B by today's layout, made again whenever a pack opens or closes, the songs' pack at a switch too; a section read ahead opens, and comes into the list, only when it is entered; a list that is full stops the program; the late reads of the budget's section 8: four slots of 4 KiB at `0x002CB000`, the whole-data file of the edition, `sat_audio_pak_read` begun at once with 3 s of music buffered, and otherwise after a wait that lasts only while the stream still has sectors to bring, that lets the jump at a loop's end go first, and that ends after 2 s in any case, the count; the core pack with the sound's tables and effects at the start; the songs' pack into the ring at `0x002CF000` for `Synthesized`, at the start in that mode and at each switch to it, after `sat_audio_set_mode` has stopped the stream and before the driver starts, with a pack that is being read ahead going on afterwards, and back to `Streamed` if the read fails; dynamic 7-character + branching stage/section `OBJ` + 4 MiB cart cache), `sor3-video` (VDP2 vertical cell + horizontal line scroll, `Smooth`/`Original` sprites, heavy waterfront/disco/laser/bulldozer scenes, `1.7–2.6×` VDP port write fast path), `sor3-audio` (`Streamed` `.ADP` + complete SFX/voices, plus standalone native C lift of *SoR3*'s 68000 music sequencer and of the Z80's sample player — **zero** Z80 interpreter — driving `ym_scsp.c` + 68EC000 timed writes, plus `LAUNCHER.BIN` `ui_jukebox.c` *SoR3* provider, which reads the core pack into `g_core_pak` as for the other games and, for `Synthesized`, the songs' pack into the ring after the mode has changed and the stream has stopped (`have_core` runs before that today); in `Streamed` the C driver runs its two effect tracks only, as *SoR2*'s does, for the songs' data is not in memory then, and it must drop the songs' tracks before a stream starts to fill the ring; in `Streamed`, white noise of 16,384 samples at `0x7C000` for *SoR3* only, which Colin should hear as soon as it can be played, here or earlier, and before `M4.3-hardware`), and `sor3-user` (`USA`/`JP`/`EU` edition boot, native 6-button + QoL mappings, `60 Hz/50 Hz` per `Q-002`, Pause/`L+R+Start` shelf return, `SOR_COLL_01` high scores & stage unlocks); make `TARGET=sor3` build native `SOR3.BIN` by default; verify 60.0 fps across heavy waterfront, disco, bulldozer, and boss 2P co-op scenes on stock 2 MiB (`-ss.cart none`) and 4 MiB (`-ss.cart extram4`) Mednafen `-ss.dbg_cem full`; stage clean Satiator `MODE1/2352` `BIN/CUE` for `M4.3-hardware`.
  - *Exclusions:* Physical Saturn console sign-off is `M4.3-hardware`; never link a runtime Z80 or 68000 CPU emulator (`R1`).
  - *Deliverables:* Shipping `src/sor3/{render,sound,saturn}/**`, updated `src/launcher/ui_jukebox.c` (*SoR3* provider completing all 3 trilogy Sound Room tabs), `saturn/disc/Makefile` default `SOR3.BIN`, verification record `research/m4.3-sor3-verification.{md,json}` (proposed), and staged `build/hardware-m43-sor3/`.
- **Relevant files, modules, interfaces & reference documents:** `src/sor3/**` (proposed), `src/common/**`, `src/audio/ym_scsp.{h,c}`, `src/launcher/ui_jukebox.c`, `saturn/disc/{Makefile,build_collection.sh,footprint.x}`, `docs/sonic_jam_master_plan.md` (§3.2 with *SoR3*'s own map, §4.2, §5, §6, §8 `M4.3`), `docs/discoveries.md` (`D-062`), and the [budget](../research/m4.1e-sor3-budget.md): section 4 has the regions, 2.2's two steps, the sections that must not be read ahead (2.0 or 2.1 to 2.2, 1.0 to 1.1 or 1.2, 6.2 to 6.4, in Japan 0.1 to 0.2) and the switch of the audio mode; section 6 has the list of spans.
- **Prerequisites & dependency IDs:**
  - `M4.2`: Complete host-verified 3-edition *SoR3* gameplay C code is required before Saturn runtime integration.
- **Concrete implementation guidance:**
  - Because *SoR3* is the heaviest CPU + VDP-port title (`D-062`), benchmark the busiest 2P disco, waterfront, and bulldozer frames early in Mednafen `-ss.dbg_cem full` (`-ss.cart none`) with live SFX enabled so hot VDP port writers and sprite packers stay well inside `3,507` `FRT/128` ticks/frame and `__end <= 0x060F8000`.
  - At CONTINUE each step of the choice turns the figure into the next character at once, while the old one's art is still sent for some frames ([budget](../research/m4.1e-sor3-budget.md), section 4, "Cost"). A character's pack takes about 0.7 s and a seek. So decide early what is shown until it is there, and keep the old pack open until its last picture has gone.
  - Lift *SoR3*'s 68000 sound sequencer (`$1A8000`; `D-062`, corrected) as clean C state-machine code (just as *SoR2*'s 68000 sound sequencer was lifted in `D-043` / `M2.3-audio`), verified by host YM2612/PSG/PCM register-stream parity against Genesis Plus GX.
- **Observable acceptance criteria:**
  - The first slice's link: what is not the game or its driver (`research/m4.1e-probes/owners.py`) takes at most the budget's 107,280 B, or Colin has said how to go on.
  - `verify_coverage.py` = `100.0%` across *SoR3* gameplay + native C sound sequencer (`V3`, `V12`); `V8` ELF scan shows `0` forbidden 68000/Z80/emulator symbols in `SOR3.BIN` and `LAUNCHER.BIN`; `__end <= 0x060F8000` and heap `<= 32 KiB`.
  - Heavy waterfront, disco, bulldozer, and boss 2P co-op scenes hold locked 60.0 fps (`0` display-on late commits, `0` VDP1 overruns, `0` audio starves, pad-to-picture latency `<= +0.5` frame over Genesis) on `-ss.cart none` and `-ss.cart extram4` in both `Streamed` and `Synthesized` modes across `USA`, `JP` (*BK III*), and `EU`.
  - A byte or a stream that is in no open pack: the verification build stops with a message that names the address and the place; the shipping build reads it late from the whole-data file (`US_ALL.PAK`, `JP_ALL.PAK`, `EU_ALL.PAK`), goes on, and counts it. Each is shown once, with a pack made short on purpose (one that lacks a span of data, a piece of DMA art and a stream): the shipping build's picture, after the hold, and its work RAM equal those of a run with the whole pack, in `Streamed` without a starve and in `Synthesized`. The hold also ends when the song is one that does not loop and is over, and when it begins within 3 s of a loop's end. The count and the last addresses are in the probe, which the gate reads, and in the pause menu when the count is not 0. **In the acceptance runs the count is 0.** The time of a late read is measured in the emulator, and on the console with `M4.3-hardware`.
  - During a game the audio mode is switched both ways, once to `Synthesized` while a pack is read ahead: that pack arrives whole, the song starts again, and a failed read of the songs leaves the game in `Streamed`.
  - `LAUNCHER.BIN` Sound Room auditions all three games (*SoR1*, *SoR2*, *SoR3*) with live `Y` mode reset toggles and seamless loops.
- **Validation commands & expected results:** `V1`, `V3`, `V6`, `V7`, `V8`, `V9`, `V10`, `V12` -> all `PASS`.
- **Failure cases, compatibility concerns & recovery needs:** Check `LAUNCHER.BIN` `__end` and `MANIFEST.BIN <= 8,192 B` with all three games' packs and Sound Room providers active (`A12`).
- **Known uncertainties & replanning conditions:** Hardware confirmation of *SoR3*'s intense VDP2 line/cell scroll + synth cost waits for `M4.3-hardware`.
- **Execution readiness & blockers:** **Blocked** on `M4.2`.

### M4.3-hardware Obtain native SoR3 console acceptance

- **Purpose & requirement served:** Certify **Physical Saturn Satiator Sign-Off #3** on Colin's physical Sega Saturn (stock 2 MiB and 4 MiB RAM cart) for native `SOR3.BIN` across `USA`, `JP` (*Bare Knuckle III*), and `EU` editions (`R2`, `R3`, `R4`, `R7`, `R10`).
- **Current status:** `Blocked`.
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Stage `M4.3-emulator`'s hash-verified `MODE1/2352` `BIN/CUE` + hardware checklist (`USA`, `JP`, `EU` boot, 6-button pads, 2P waterfront/disco/boss co-op, branching stage load on stock 2 MiB Satiator + 4 MiB cart, `Streamed` & `Synthesized` audio + Sound Room, `L+R+Start` shelf return, `SOR_COLL_01` persistence), set status to `Ready for sign-off`, and record Colin's physical console sign-off.
  - *Exclusions:* Agents never mark `M4.3-hardware` or `M4.3` `Done` without Colin's hardware confirmation (`V11`).
  - *Deliverables:* Staged `build/hardware-m43-sor3/` + checklist, and post-test `research/m4.3-hardware-signoff.md` (proposed).
- **Relevant files, modules, interfaces & reference documents:** `docs/hardware_acceptance.md`, `research/m4.3-sor3-verification.md`, `TASKS.md`.
- **Prerequisites & dependency IDs:** `M4.3-emulator` (must pass 100% emulator/host gates first).
- **Concrete implementation guidance:** Follow `V11`.
- **Observable acceptance criteria:** Candidate staged and set `Ready for sign-off`; closed `Done` only upon Colin's physical console confirmation.
- **Validation commands & expected results:** `V11` SHA-256 check against `M4.3-emulator`.
- **Failure cases, compatibility concerns & recovery needs:** Any hardware failure reopens `M4.3-emulator` for targeted single-hypothesis diagnosis.
- **Known uncertainties & replanning conditions:** None beyond physical hardware run.
- **Execution readiness & blockers:** **Blocked** on `M4.3-emulator`.

---

## Release and deferred work

### REL-001-build Produce a reproducible complete collection

- **Purpose & requirement served:** Enforce a fail-closed, deterministic `v1.0` release profile in `saturn/disc/build_collection.sh` and `saturn/disc/Makefile` that rejects all stub binaries, diagnostic/cheat/script hooks, and `PACK_ALLOW_FAIL` bypasses, passes all Python static quality gates, and verifies graceful multi-subset reproducibility across 3-ROM, 6-ROM, JP/EU-only, `.zip`, and local-art-override input matrices (`R1`, `R8`, `R9`, `R10`, findings `A07`, `A10`, `A12`, `A13`, `A16`).
- **Current status:** `Blocked`.
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Add `RELEASE=1` mode (and default strict release script `tools/disc/build_release.sh` or `saturn/disc/build_collection.sh RELEASE=1`) that refuses to build if `PACK_ALLOW_FAIL`, `SAT_PAD_SCRIPT_PATH`, `EXEC_GATE_FLOW`, `SOR*_END_MARK`, `SOR*_HOLD_LIFE`, `SOR*_STOP_TICK`, `AUDIO_BENCH`, or any `src/*_stub/` source is enabled (`A16`); verify **two clean back-to-back builds** from fresh `build/` directories produce **byte-identical** ISO-9660 and Satiator `MODE1/2352` `BIN/CUE` SHA-256 digests (`V8` — pinning `xorriso` modification timestamps, directory sort order, and tool seeds); run the full `rom_catalog` input matrix: (a) 6-ROM full US/JP/EU set, (b) 3-ROM US/World subset (`SoR1 World`, `SoR2 USA`, `SoR3 USA`), (c) non-USA subset (`SoR1 World`, `BK II JP/EU`, `BK III JP` / `SoR3 EU`), (d) `.zip`-wrapped ROM inputs, and (e) with vs. without `local/art/{covers,gallery}/` overrides (`A13`); record exact measured sizes of `/AUDIO/*.ADP`, `/SOR1..3/*.PAK`, `/GALLERY/*.PAK`, `MANIFEST.BIN` (`<= 8,192 B`), each `.BIN` (`__end <= 0x060F8000`), and total disc sectors (`<= 700 MiB`); verify `git status` and tracked-tree license/asset hygiene (`R9`).
  - *Exclusions:* Cross-title runtime emulator testing (`REL-001-verify`) and final physical Saturn console sign-off (`REL-001-hardware`).
  - *Deliverables:* Fail-closed `RELEASE=1` profile in `saturn/disc/{Makefile,build_collection.sh}`, deterministic `xorriso` build flags, automated release-matrix test `tests/integration/test_release_matrix.py` (proposed), and `research/rel-001-build-manifest.{md,json}` (proposed).
- **Relevant files, modules, interfaces & reference documents:** `saturn/disc/{Makefile,build_collection.sh,sor.x,footprint.x}`, `tools/disc/manifest.py`, `tools/pack/{rom_catalog.py,render_bgm_streams.py,pack_gallery.py,pack_sor1.py,pack_sor2.py,pack_sor3.py}`, `README.md`, `docs/references.md`, `docs/sonic_jam_master_plan.md` (§2, §3, §7, §8).
- **Prerequisites & dependency IDs:**
  - `M1.3`, `M2.3`, `M3.3`, `M4.3`: All four shipping executables (`LAUNCHER.BIN`, `SOR1.BIN`, `SOR2.BIN`, `SOR3.BIN`) and their individual hardware sign-offs must be complete before cutting `v1.0`.
  - `TOOL-001`: Python lint, format, and `mypy` static gates must pass cleanly on the shipping toolchain (`A07`).
- **Concrete implementation guidance:**
  - Pass explicit `--modification-date=...` and deterministic file ordering to `xorriso` in `saturn/disc/build_collection.sh` so two clean builds produce identical ISO and `MODE1/2352` `.bin` SHA-256 hashes, and verify that negative tests attempting `RELEASE=1 PACK_ALLOW_FAIL=1` or `RELEASE=1 SOR2_HOLD_LIFE=1` exit non-zero immediately.
- **Observable acceptance criteria:**
  - `V1` (`pytest`, `ruff check`, `ruff format --check`, `mypy`), `V8` (ELF symbol + string scan confirming zero `host_ref` symbols and zero debug/test hooks across all 4 `.BIN`s), and `V3` + `V12` (`100.0%` coverage and trap audit across *SoR1*, *SoR2*, and *SoR3*) all pass.
  - All 5 input-catalog permutations (`6-ROM`, `3-ROM US`, `JP/EU-only`, `.zip`-wrapped, `with/without local/art/`) build cleanly with `PACK_ALLOW_FAIL` unset (`V7`, `V8`), `MANIFEST.BIN <= 8,192 B`, every `.BIN` `__end <= 0x060F8000`, and total 6-ROM image `<= 700 MiB`.
  - Two independent clean rebuilds of the 6-ROM `RELEASE=1` image yield identical SHA-256 digests (`V8`).
- **Validation commands & expected results:** `V1`, `V3`, `V7`, `V8`, `V12` -> all `PASS` with identical SHA-256s across dual clean builds.
- **Failure cases, compatibility concerns & recovery needs:** If total 6-ROM `.ADP` + `.PAK` image approaches `700 MiB`, audit deduplication of identical `USA`/`EU`/`JP` `.ADP` tracks across *SoR3* editions (sharing one `/AUDIO/S3_XX.ADP` file when two editions' YM/PSG sequences are identical) before shortening any musical loop.
- **Known uncertainties & replanning conditions:** Exact 3-game `.ADP` byte total is finalized once `M3.1` and `M4.1` track tables land.
- **Execution readiness & blockers:** **Blocked** on `M1.3`, `M2.3`, `M3.3`, `M4.3`, and `TOOL-001`.

### REL-001-verify Verify the integrated collection experience

- **Purpose & requirement served:** Execute end-to-end cross-title integration testing on the exact `REL-001-build` deterministic `RELEASE=1` candidates (6-ROM full collection and 3-ROM subset) in Mednafen 1.32.1 (`-ss.dbg_cem full`, both `-ss.cart none` and `-ss.cart extram4`) to prove that multi-game switching, Sound Room cross-game auditioning, Gallery viewing, 2P co-op, and shared `SOR_COLL_01` Backup RAM persistence have zero cross-executable state leaks (`R1`–`R10`).
- **Current status:** `Blocked`.
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Run continuous multi-switch marathons (`LAUNCHER.BIN` → `SOR1.BIN` → `LAUNCHER.BIN` → `SOR2.BIN` → `LAUNCHER.BIN` → `SOR3.BIN` → `LAUNCHER.BIN`, across all 7/8 editions, Port 1 and Port 2 pads, `Streamed` and `Synthesized` audio, `Smooth` and `Original` display, Gallery pan/zoom → Sound Room `Y`-toggle across all 3 games → game launch, and cold-reboot `SOR_COLL_01` verification alongside foreign BUP saves and nearly full BUP images) on both `-ss.cart none` and `-ss.cart extram4`; verify the 3-ROM US subset disc cleanly disables unavailable JP/EU editions on the Launch Card without crash or broken Sound Room/Gallery entries; stage the verified 6-ROM `MODE1/2352` `BIN/CUE` for `REL-001-hardware`.
  - *Exclusions:* Physical Saturn console `v1.0` sign-off is `REL-001-hardware`.
  - *Deliverables:* End-to-end verification report `research/rel-001-verification.{md,json}` (proposed), updated user/build documentation (`README.md`, release notes), and staged `build/hardware-rel-001/`.
- **Relevant files, modules, interfaces & reference documents:** `saturn/disc/build_collection.sh`, `tools/saturn/{exec_gate.py,audio_gate.py}`, `README.md`, `docs/sonic_jam_master_plan.md` (§8 `M5`), `docs/hardware_acceptance.md`.
- **Prerequisites & dependency IDs:**
  - `REL-001-build`: Supplies the byte-reproducible `RELEASE=1` 6-ROM and 3-ROM disc images to verify.
- **Concrete implementation guidance:**
  - Test the exact `RELEASE=1` binary artifacts (driving Mednafen external pad input rather than compiling `SAT_PAD_SCRIPT_PATH` into the shipping `.BIN`s, or verifying both an instrumented marathon twin and an uninstrumented cold-boot/input run on the exact `RELEASE=1` SHA-256 image) so the candidate handed to Colin in `REL-001-hardware` is bit-for-bit identical to `REL-001-build`.
- **Observable acceptance criteria:**
  - `0` faults, `0` CRC failures, `0` BGM underruns, `0` VDP1 overruns, `0` display-on late commits, `0` heap leaks (`<= 32 KiB`), and `100%` `SOR_COLL_01` score/unlock/remap retention across multi-title switching and cold reboots on `-ss.cart none` and `-ss.cart extram4`.
  - 3-ROM subset image boots cleanly, locks/hides absent editions truthfully, and launches all 3 present US/World games without fault.
- **Validation commands & expected results:** `V8`, `V9`, `V10` across 6-ROM and 3-ROM `RELEASE=1` images -> all `PASS`.
- **Failure cases, compatibility concerns & recovery needs:** Any cross-executable state leak (e.g., SCSP DSP/slot state, VDP2 scroll/cycle register left dirty after `sat_hw` teardown, or 4 MiB RAM cart stale tag across `SOR1` → `SOR2` switch) returns to `REL-001-build` and re-runs the full marathon after fix.
- **Known uncertainties & replanning conditions:** Final physical hardware behavior across multi-title Satiator sessions is verified in `REL-001-hardware`.
- **Execution readiness & blockers:** **Blocked** on `REL-001-build`.

### REL-001-hardware Accept and hand off the release

- **Purpose & requirement served:** Obtain Colin's final **Physical Saturn Satiator `v1.0` Release Sign-Off** across the complete collection (`LAUNCHER.BIN`, `SOR1.BIN`, `SOR2.BIN`, `SOR3.BIN`) on unmodified stock 2 MiB Saturn hardware and with the 4 MiB Extended RAM cartridge, then record final release SHA-256 digests and release notes (`R2`, `R3`, `R4`, `R7`, `R10`).
- **Current status:** `Blocked`.
- **Scope, explicit exclusions & expected deliverables:**
  - *In scope:* Stage `REL-001-verify`'s exact deterministic `RELEASE=1` `MODE1/2352` `BIN/CUE` + final `v1.0` console acceptance checklist (`docs/hardware_acceptance.md`), set status to `Ready for sign-off`, and — once Colin confirms physical hardware pass — record the final hardware report, release SHA-256s, and `v1.0` tag/release notes in `TASKS.md` and `research_log.md`.
  - *Exclusions:* Agents never mark `REL-001-hardware` or `REL-001` `Done` without Colin's physical console sign-off (`V11`), and never commit/push proprietary ROMs, BIOS files, `.PAK`/`.ADP` assets, or playable `.BIN`/`.ISO` images (`R9`).
  - *Deliverables:* Staged `build/hardware-rel-001/` + `v1.0` checklist, and post-sign-off `research/rel-001-hardware-signoff.md` (proposed) + `v1.0` release notes.
- **Relevant files, modules, interfaces & reference documents:** `docs/hardware_acceptance.md`, `research/rel-001-verification.md`, `TASKS.md`, `research_log.md`, `README.md`.
- **Prerequisites & dependency IDs:** `REL-001-verify` (complete cross-title `RELEASE=1` emulator/host matrix must pass first).
- **Concrete implementation guidance:** Verify cold boot from Satiator menu, 3D shelf, Sound Room (`Streamed` & `Synthesized` across *SoR1/2/3*), Gallery, 2P co-op across all 3 titles, `L+R+Start` & Pause shelf round-trips across all 4 `.BIN`s, and `SOR_COLL_01` Backup RAM persistence across physical console power-off on both stock 2 MiB and 4 MiB RAM cart.
- **Observable acceptance criteria:** Candidate staged and marked `Ready for sign-off`; closed `Done` only after Colin's physical hardware confirmation.
- **Validation commands & expected results:** `V8` + `V11` SHA-256 match + clean `git status` (`0` proprietary artifacts tracked).
- **Failure cases, compatibility concerns & recovery needs:** Any hardware regression reopens `REL-001-build` / `REL-001-verify` and invalidates the `v1.0` candidate hash until rebuilt deterministically and re-verified.
- **Known uncertainties & replanning conditions:** None once `M2.3-hardware`, `M3.3-hardware`, and `M4.3-hardware` have already retired per-title console risks.
- **Execution readiness & blockers:** **Blocked** on `REL-001-verify` (and Colin's physical console sign-off).

### STRETCH-001 through STRETCH-003

- **Purpose & requirement served:** Preserve post-`v1.0` optional ROM-hack/total-conversion goals (`master plan` §1.4, §9) as strictly non-blocking deferred items that cannot dilute `v1.0` retail-trilogy scope or weaken architectural guardrails.
- **Current status:** `Deferred (Post-v1)`.
- **Scope, explicit exclusions & expected deliverables:**
  - `STRETCH-001` (depends on `REL-001`): Build-time `.ips`/`.bps` patch pipeline + native C adaptation of *Streets of Rage Plus* (*SoR1* QoL/SRAM/1P Bad Ending hack) — must still run as native SH-2 C on stock 2 MiB Saturn (**zero** 68000 emulator fallback).
  - `STRETCH-002` (depends on `STRETCH-001`): Feasibility + native C adaptation of curated *SoR2*/*SoR3* hacks (*Bare Knuckle III English Translation + Fix Patch*, *SoR1+SoR2 Music Mix*, *SoR2 Restoration*, *Revisited*, *Sandbox*, *Syndicate Wars*).
  - `STRETCH-003` (depends on `STRETCH-001`): Feasibility census and optional 4 MiB-cart-permitted bonus integration for *TMNT: Shredder's Re-Revenge* (explicitly exempted from the stock 2 MiB retail rule only because its custom sprite sheets far exceed retail *SoR2*, while still requiring native SH-2 C without 68000 emulation).
- **Execution readiness & blockers:** **Deferred (Post-v1)** — blocked on `REL-001` (`v1.0` release completion) and separate post-`v1.0` planning decomposition.

---

## Dependency graph and execution waves

### Acyclic dependency graph (hard vs. preferred edges)

Solid arrows (`-->`) denote **hard dependencies** (recorded in `TASKS.md` **Depends on**; a downstream task cannot finish or enter `Ready` while an upstream hard prerequisite is incomplete). Dashed arrows (`-.->`) denote **preferred sequencing** (non-blocking order chosen to reduce merge churn or surface risk earlier, e.g., running `TOOL-001` and `M1` alongside `M2.2c`/`M2.3` rather than waiting until `M5`).

```mermaid
flowchart TD
  subgraph Done_Baseline["Completed Foundation & Slice Baseline (Done)"]
    FND["ENV-001 / SDK-001 / EMU-001 / REF-001..002 / HW-001"]
    M0["M0.1 -> M0.2 -> M0.3 (libsor_saturn + Dual-Mode SCSP)"]
    M21["M2.1a -> M2.1b -> M2.2a -> M2.2b (SoR2 Packs, Manifest & Stage 1 Slice)"]
    FND --> M0 --> M21
  end

  subgraph Investigations_Tooling["Investigations & Tooling Gates (All Ready Now)"]
    INV1["INV-001 Coverage Reconciliation"]
    INV2["INV-002 Edition / 50Hz / BUP Contract"]
    INV3["INV-003 Streamed FM/PSG/DAC SFX Fit"]
    INV4["INV-004 Later-Stage Lost-Tick Study"]
    INV5["INV-005 Residency & Single-Drive Contract"]
    TOOL1["TOOL-001 Python Lint/Format/Mypy Gates"]
    Q12{{"Colin Decisions Q-001 / Q-002"}}
  end

  M21 --> INV1
  M0 --> INV2 --> Q12
  M21 --> INV3
  M21 --> INV4
  M21 --> INV5
  M0 --> TOOL1

  subgraph M22c_Gameplay["M2.2c SoR2 Whole-Campaign Gameplay"]
    M22CB["M2.2c-branches (60 Intra-Routine Blocks + 8 Cases) [Ready]"]
    M22CP["M2.2c-parity (D-118 Mutants/Notes + 14 Dirty Specs) [In progress]"]
    M22CL["M2.2c-lift (Last 3 Queued Routines: 00841A/008550/008626)"]
    M22CC["M2.2c-coverage (391 Never-Ran Triage + Enforceable Gate)"]
    M22CH["M2.2c-host (All-Routes Host Equivalence -> Closes M2.2c)"]
  end

  M21 --> M22CB --> M22CL
  M21 --> M22CP
  INV1 --> M22CC
  M22CB --> M22CC
  M22CL --> M22CC
  M22CC --> M22CH
  M22CP --> M22CH
  INV4 --> M22CH

  subgraph M23_SoR2_Saturn["M2.3 SoR2 Full Saturn Integration & Sign-Off #1"]
    M23L["M2.3-load Residency + 4MiB Cache + sat_pak>=128"]
    M23V["M2.3-video Column Scroll + Smooth/Orig + Probe Counters"]
    M23A["M2.3-audio Streamed SFX + Native Synth + 26 ADPs"]
    M23R["M2.3-region BK II JP/EU Code & Standalone Pack"]
    M23U["M2.3-user Handoff + 6-Btn QoL + BUP Scores/Unlocks"]
    M23VF["M2.3-verify Full SoR2 Candidate Gate"]
    M23HW["M2.3-hardware Physical Saturn Sign-Off #1 (Colin)"]
  end

  M22CH --> M23L
  INV5 --> M23L
  M22CH --> M23V
  M22CH --> M23A
  INV3 --> M23A
  M22CH --> M23R
  Q12 --> M23R
  M22CH --> M23U
  Q12 --> M23U
  M23L & M23V & M23A & M23R & M23U --> M23VF --> M23HW

  subgraph M1_Launcher["M1 Collection Hub (LAUNCHER.BIN)"]
    M11["M1.1 Clean-Room Art & pack_gallery.py [Ready]"]
    M12["M1.2 60fps 3D Clamshell Shelf & Launch Card"]
    M13G["M1.3-gallery Pan/Zoom Museum & Fallback"]
    M13S["M1.3-sound Sound Room Jukebox (SoR2 First)"]
    M13["M1.3 Roll-Up"]
  end

  M21 --> M11 --> M12
  Q12 --> M12
  M12 --> M13G --> M13
  M12 --> M13S --> M13
  M23A --> M13S

  subgraph M3_M4_M5["Sequential Later Titles & v1.0 Release"]
    M31A["M3.1a Nemesis + Decomp Hooks"] --> M31B["M3.1b Census/SFX/Residency"] --> M31C["M3.1c pack_sor1 + ADP"]
    M31C --> M32A["M3.2a Enum + Harness"] --> M32B["M3.2b Lift + Coverage"] --> M32C["M3.2c Campaign Parity"]
    M32C --> M33S["M3.3-slice First Native SOR1.BIN"] --> M33L["M3.3-load"] & M33A["M3.3-audio"]
    M33L --> M33V["M3.3-video"] & M33U["M3.3-user"]
    M33V & M33A & M33U --> M33E["M3.3-emulator Native SoR1"] --> M33H["M3.3-hardware Sign-Off #2 (Colin)"]
    M33H --> M41["M4.1 SoR3 3-Edition Census & Packer"] --> M42["M4.2 SoR3 100% Lift"] --> M43E["M4.3-emulator Native SoR3"] --> M43H["M4.3-hardware Sign-Off #3 (Colin)"]
    RELB["REL-001-build Deterministic RELEASE=1 Matrix"] --> RELV["REL-001-verify Cross-Title Marathon"] --> RELH["REL-001-hardware Final v1.0 Sign-Off (Colin)"]
  end

  M23VF --> M31A
  M13S --> M33A
  M13 & M23HW & M33H & M43H & TOOL1 --> RELB
  TOOL1 -.->|"preferred before M2.3-verify"| M23VF
```

### Constraining dependency chains

No numerical duration or speedup estimate is claimed (the repository does not measure per-task human turnaround or hardware sign-off turnaround). Structurally, completion is constrained by three serialized chains:

1. **Primary *SoR2* → *SoR1* → *SoR3* → Release spine (longest hard chain):**
   `M2.2c-branches` → `M2.2c-lift` → `M2.2c-coverage` (also gated by `INV-001`) → `M2.2c-host` (also gated by `M2.2c-parity` and `INV-004`) → `{M2.3-load, M2.3-video, M2.3-audio, M2.3-region, M2.3-user}` → `M2.3-verify` → `M2.3-hardware` (*Colin sign-off #1*) → `M3.1` → `M3.2` → `M3.3-emulator` → `M3.3-hardware` (*Colin sign-off #2*) → `M4.1` → `M4.2` → `M4.3-emulator` → `M4.3-hardware` (*Colin sign-off #3*) → `REL-001-build` → `REL-001-verify` → `REL-001-hardware` (*Colin final sign-off*).
2. **Product-decision & Launcher chain (runs off-spine alongside `M2`–`M4` once `Q-001`/`Q-002` resolve):**
   `INV-002` → Colin answers `Q-001` & `Q-002` → unblocks `M1.2`, `M2.3-region`, and `M2.3-user`; `M1.2` + `M2.3-audio` → `M1.3-sound` (+ `M1.3-gallery`) → `M1.3` → `REL-001-build`. Note that **delaying `INV-002` / `Q-001` / `Q-002` past `M2.2c-host` directly blocks `M2.3-region` and `M2.3-user`**, which is why `INV-002` is scheduled in early waves (`W0`/`W1`).
3. **Audio & residency investigation chain:**
   `INV-003` must finish before `M2.3-audio` (and promptly surface `Q-003` only if `SFX.PAK` overflows `352 KiB`); `INV-005` must finish before `M2.3-load`.

### Parallel execution waves (`W0`–`W9`)

- **Minimum viable concurrency (`2–3` agents + coordinator):** Run the core spine streams in each wave (`W0` Streams A, B, C; `W1` Streams A, B, C) and fold the lightweight read-only investigations (`INV-002..005`), `TOOL-001`, and `M1.1` into open slots across `W0`–`W2`.
- **Expanded concurrency (`up to 6` agents + coordinator in `W0`, `up to 5` in `W3`):** Add the optional independent streams listed per wave below; every stream has disjoint file ownership. Do not exceed `6` concurrent implementation streams because `sor2_game.h` prototype merges and host parity/ASAN CPU cores saturate beyond 6–8 local workers.

#### Wave `W0` — Intra-routine branch closure, D-118 parity cleanup, and gating investigations (Immediate Start)

- **Tasks & suggested workstreams:**
  - *Core Stream A (`M2.2c-branches` — `Ready`; optionally split into 2 isolated sub-workers `A1` area/menu/intro and `A2` scroll/enemy/item):* Lift the `60` route-observed intra-routine `sor2_outside_slice` blocks into new `SOR2_COLD_CODE` helper files, wire the `8` already-lifted handler `case`s, and deduplicate `@routine $018D9A`.
  - *Core Stream B (`M2.2c-parity` — `In progress`):* Verify and commit/reconcile the **14 dirty `tests/parity/sor2/*.c` files** currently in the `main` working tree first (`m22c-w3j-wip`), then add D-118 mutants and clean the remaining `5` stale pre-D-118 spec comments (`00574C`, `005A42`, `00762C`, `008188`, `00E356`) on specs **disjoint** from Stream A's `00910C.c`, `003162.c`, `0069BE.c`, `022F34.c`, `02391E.c`.
  - *Core Stream C (`INV-001` then `INV-002` — both `Ready`, read-only):* Reconcile the `2,232`-entry coverage taxonomy (`research/inv-001-coverage-model.md`, `research/m2.2c-coverage.tsv`) and produce the `INV-002` edition/50 Hz/BUP decision memo (`research/inv-002-edition-timing-contract.md`) so Colin can answer `Q-001` and `Q-002` early.
  - *Optional Expanded Stream D (`INV-003` + `INV-004` + `INV-005` — all `Ready`, read-only):* Run the three bounded host inspections (`research/inv-003-streamed-effects.md`, `research/inv-004-lost-tick-campaign.md`, `research/inv-005-residency-contract.md`).
  - *Optional Expanded Stream E (`M1.1` — `Ready`):* Author `assets/launcher/` clean-room covers/font, implement `tools/pack/pack_gallery.py`, and add `"GALLERY"` to `tools/disc/manifest.py`.
  - *Optional Expanded Stream F (`TOOL-001` — `Ready`):* Restore `ruff check`, `ruff format --check`, and `mypy` across active Python modules (`pyproject.toml`, `tools/`, `tests/` — **excluding** `tools/decomp/` if any script edit is later needed in `W1`, or landing `TOOL-001` cleanly before `W1` touches `tools/decomp/verify_coverage.py`).
- **Entry conditions:** Immediate at `HEAD` (`1042f08`). Coordinator snapshots/assigns the 14 dirty `tests/parity/sor2/*.c` files on `main` to Stream B before creating any secondary worktrees (`git worktree add` will not carry uncommitted `main` edits into other worktrees, and merging back onto a dirty `main` would collide).
- **File / module / interface ownership:**
  - *Stream A:* `src/sor2/game/{sor2_flow_area.c,sor2_flow_scroll.c,sor2_menu_select_screen.c,sor2_intro_screens.c,sor2_intro_text.c,sor2_enemy_dispatch.c,sor2_item_pass.c,sor2_part_moves.c,sor2_spawn_parts.c}`, new cold files `src/sor2/game/sor2_area_setups.c` & `sor2_bg_scrolls.c`, and only those outer parity specs (`00910C.c`, `008188.c`, `003162.c`, `0069BE.c`, `022F34.c`, `02391E.c`, `00DD8A.c`, `010AF0.c`, `018D9A.c`, `018C54.c`).
  - *Stream B:* `tests/parity/sor2/*.c` **except** `{00910C,008188,003162,0069BE,022F34,02391E,00DD8A,010AF0,018D9A,018C54,00841A,008550,008626}.c`; zero `src/` edits unless a newly added mutant exposes a genuine register-return bug (reported to coordinator first).
  - *Streams C & D:* Read-only against `src/` and `tools/`; write only their dedicated `research/inv-00*.{md,json}` files.
  - *Stream E:* `assets/launcher/**`, `tools/pack/pack_gallery.py`, `tools/disc/manifest.py`, `saturn/disc/build_collection.sh`, `tests/unit/test_pack_gallery.py`.
  - *Stream F:* `pyproject.toml`, Python files under `tools/` and `tests/` (zero `src/` or `tests/parity/sor2/*.c` edits).
- **Shared contracts to freeze first:**
  - `src/sor2/game/sor2_game.h` and `saturn/disc/Makefile` (`SOR2_GAME_OBJS`) stay coordinator-owned: Stream A appends prototypes in an isolated block at the bottom of `sor2_game.h` for coordinator merge.
  - Shared read-only `CAPS_CACHE` (`build/m22c/caps-cache`) may be read concurrently by Streams A and B, using distinct `RUN_DIR`s (`build/m22c/parity-w0a`, `build/m22c/parity-w0b`).
- **Expected integration order & responsibility:** Coordinator integrates (1) Stream B's 14 dirty `main` parity specs first so `main`'s working tree becomes clean, (2) Stream C/D read-only `INV-001..005` reports (presenting `Q-001`/`Q-002` to Colin immediately), (3) Stream F (`TOOL-001`) and Stream E (`M1.1`), and (4) Stream A (`M2.2c-branches`) + Stream B's remaining D-118 spec batch, recording `__end` against `footprint.x`.
- **Exit criteria & validation gates:** `M2.2c-branches` passes ASan/UBSan parity (`V5`), host native run (`V6`), and Stage 1 `cold_code_not_hot` + `__end <= 0x060F8000` (`V8`, `V9`); `INV-001..005` reports committed; `TOOL-001` passes `V1` (`pytest`, `ruff`, `mypy`); `M1.1` builds `/GALLERY/*.PAK` in `MANIFEST.BIN` (`V8`).
- **Unlocked work:** `M2.2c-lift` (`$00841A` is unblocked by `$003510`), `M2.2c-coverage`, and (once Colin answers `Q-001`/`Q-002`) `M1.2`.

#### Wave `W1` — Final 3 queued gameplay lifts and static/never-ran coverage closure

- **Tasks & suggested workstreams:**
  - *Stream A (`M2.2c-lift`):* Rebase/audit `m22c-w3h-wip` (`493bc1b`) onto `main`, complete and parity-verify `$00841A`, `$008550`, and `$008626`, wire them into `sor2_flow_area.c`, and delete `m22c-w3h-wip` & `m22c-w3j-wip` after merge.
  - *Stream B (`M2.2c-coverage` tooling + `391` never-ran triage/lifting):* Upgrade `tools/decomp/verify_coverage.py` and `sor2_m22b.py` per `INV-001` (failing on intra-routine `sor2_outside_slice`, unwired indirect targets, and duplicate `@routine`/`@inside` tags), and triage/lift all reachable USA gameplay entries among the `391` `never_ran` candidates into new `SOR2_COLD_CODE` files (disjoint from `sor2_flow_area.c`).
  - *Stream C (`M2.2c-parity` completion, if any specs remain from `W0`; otherwise `M1.2` if `Q-001`/`Q-002` are answered):* Finish any remaining D-118 mutant specs, or begin `src/launcher/ui_shelf.c` (`M1.2`) once `M1.1` + `INV-002` + `Q-001`/`Q-002` are settled.
- **Entry conditions:** `M2.2c-branches` and `INV-001` `Done` (plus `M1.1` + `INV-002` + `Q-001`/`Q-002` for `M1.2`).
- **File / module / interface ownership:**
  - *Stream A:* `src/sor2/game/{sor2_stage_clear.c,sor2_flow_area.c}` (or new cold file for `$00841A`/`$008550`/`$008626`) + `tests/parity/sor2/{00841A,008550,008626}.c` + `research/m2.2c-lift-queue.tsv`.
  - *Stream B:* `tools/decomp/{verify_coverage.py,sor2_m22b.py,sor2_m22c.py}`, `tests/unit/test_decomp*.py`, new cold files `src/sor2/game/sor2_unobserved_*.c` + `tests/parity/sor2/<unobserved>.c`, and `@inside` deduplication.
  - *Stream C (`M1.2` if active):* `src/launcher/**` (completely disjoint from `src/sor2/` and `tools/decomp/`).
- **Shared contracts to freeze first:** `INV-001`'s exact tag syntax (`@routine`, `@inside`, `@data-artifact`, `@region-jp`, `@sound-boundary`) frozen before Stream B edits `verify_coverage.py`; coordinator serializes `sor2_game.h` / `saturn/disc/Makefile` object additions.
- **Expected integration order & responsibility:** Coordinator merges Stream A (`M2.2c-lift`, bringing `sor2_m22c queue` `to_lift` to `0`) first, then rebases Stream B (`M2.2c-coverage`) onto `main` so `verify_coverage.py` validates the combined gameplay tree at `100.0%` reachable USA gameplay coverage.
- **Exit criteria & validation gates:** `sor2_m22c.py queue` (`V4`) reports `0` `to_lift`; upgraded `verify_coverage.py` (`V3`, `V12`) passes `100.0%` USA gameplay coverage; all new specs pass ASan/UBSan parity + mutant rejection (`V5`); `V1` (`pytest`/`ruff`/`mypy`) and `footprint.x` `__end <= 0x060F8000` (`V8`) hold.
- **Unlocked work:** `M2.2c-host`.

#### Wave `W2` — Integrated host whole-campaign equivalence (`M2.2c` closure) and Launcher shelf

- **Tasks & suggested workstreams:**
  - *Stream A (`M2.2c-host`):* Extend `tests/parity/sor2_native_run.{c,sh}` and `src/sor2/game/sor2_data.c` across all `12` `M2.2a` whole-game/character/Duel/continue/options routes (Stages 1–8 → Ending → post-credits Title), fix any cross-routine `sor2_left_t` carry-over or `INV-004` lost-tick edge cases, and run a final sharded full-suite `sor2_parity.sh` verification.
  - *Stream B (`M1.2`, then `M1.3-gallery` once `M1.2` lands):* Implement `src/launcher/ui_shelf.c` and `src/launcher/ui_gallery.c` on `LAUNCHER.BIN`.
- **Entry conditions:** `M2.2c-coverage`, `M2.2c-parity`, and `INV-004` `Done` for Stream A; `M1.1`, `INV-002`, and Colin's `Q-001`/`Q-002` decisions `Done` for Stream B.
- **File / module / interface ownership:**
  - *Stream A:* `tests/parity/{sor2_native_run.c,sor2_native_run.sh}`, `src/sor2/game/**` (register-flow fixes only if exposed).
  - *Stream B:* `src/launcher/**` (plus coordinator-approved `boot_handoff.h` / `sat_bup.h` ABI update settled once at the start of `W2` from `INV-002` so `W3`'s `M2.3-user`/`M2.3-region` build against the exact same header).
- **Shared contracts to freeze first:** If `INV-002` / `Q-001` / `Q-002` adds fields or enum values to `src/common/boot_handoff.h` or bumps `src/common/sat_bup.h` (`sat_save_t` v2 `<= 1,024 B`), land that small header + `sat_bup.c` schema commit **first** on `main` before branching Stream B (`M1.2`) and `W3` (`M2.3-*`).
- **Expected integration order & responsibility:** Coordinator lands shared `boot_handoff.h`/`sat_bup.h` contract (if changed), merges Stream A (`M2.2c-host`, closing parent `M2.2c`), and merges Stream B (`M1.2` → `M1.3-gallery`).
- **Exit criteria & validation gates:** All `12` `M2.2a` routes pass `sor2_native_run.sh` (`0` work-RAM/VDP diffs, `V6`); full `588+` parity spec suite passes (`V5`); `LAUNCHER.BIN` shelf & gallery pass 60 fps (`<= 1,500` `FRT/128` ticks/frame) and `exec_gate.py` (`V8`, `V10`).
- **Unlocked work:** All five `M2.3-*` *SoR2* Saturn integration workstreams (`W3`).

#### Wave `W3` — Parallel *SoR2* Saturn subsystem integration (`M2.3-load/video/audio/region/user`)

- **Tasks & suggested workstreams (up to 5 parallel streams, or 2–3 batched streams under minimum viable concurrency):**
  - *Stream A (`M2.3-load`):* `sat_pak.c` (`DIR_ENTRIES >= 128` + dual dir cache), dynamic Stage 1–8 / `OBJ1..7` / `P_*` / `ENDING`→`MENU` residency, 4 MiB cart cache, post-renderer fault screen (`A15`).
  - *Stream B (`M2.3-video`):* VDP2 2-cell vertical column scroll, `Smooth`/`Original` sprite line-culling, shared-tile object frames, lifetime `sor2_probe_t` scalar counters (`A09`).
  - *Stream C (`M2.3-audio`):* `Streamed` FM/PSG/DAC SFX & voices (`INV-003`), 580-sample L/R stop fix, all `26` `.ADP` strict checks, `m68k_t`-free `sor2_snd_*.c` (`120` entries) on `ym_scsp.c` + 68EC000 timed queue, Sound Room audition hook.
  - *Stream D (`M2.3-region`):* Lift JP Kanji/intro (`$0242BE`, `$023948`, `$024282`), dynamic `$A10001` in `sor2_sat_io.c`, verified `CORE_JP.PAK` & standalone JP/EU-only `pack_sor2.py`, host JP/EU whole-game equivalence.
  - *Stream E (`M2.3-user`):* `boot_handoff_t` wiring, 6-button QoL `X` back-attack, per-port remap, `50 Hz` mode (`Q-002`), enhanced Pause + `L+R+Start` shelf return, `SOR_COLL_01` Top-10 scores & stage unlocks.
- **Entry conditions:** `M2.2c` (`M2.2c-host`), `INV-002` (+ `Q-001`/`Q-002`), `INV-003` (+ `Q-003` if triggered), and `INV-005` `Done`; `boot_handoff.h` / `sat_bup.h` ABI frozen on `main`.
- **File / module / interface ownership & conflict prevention:**
  - `src/sor2/saturn/sor2_sat_main.c` and `src/sor2/saturn/sor2_sat_io.c` are touched by `M2.3-load`, `M2.3-region`, and `M2.3-user` if left unsplit! **Mandatory pre-`W3` split (coordinator, 1 small refactor commit at `W3` entry):** factor `sor2_sat_main.c` hooks cleanly into `sor2_sat_load.c` (Stream A), `sor2_sat_user.c` (Stream E: handoff, pause, BUP sync, `L+R+Start`), and keep `sor2_sat_io.c` owned by Stream E with a 1-line `sor2_region_version_byte()` getter implemented by Stream D (`sor2_region.c`), while Stream B owns `src/sor2/render/**` + `sor2_probe_t` counters and Stream C owns `src/sor2/sound/**`, `src/sor2/saturn/sor2_sat_sound.c`, `src/audio/**`, and `src/common/sat_audio.{h,c}`.
  - `tools/pack/pack_sor2.py`: Stream C (`SFX.PAK` FM/PSG extension, if any per `INV-003`) lands before Stream D (`CORE_JP.PAK` / JP-only standalone mode), or edits disjoint subcommands/modules (`tools/pack/sor2_sfx.py` vs. `tools/pack/sor2_region.py`).
- **Expected integration order & responsibility:** Coordinator merges in dependency-minimizing order: (1) `M2.3-load`, (2) `M2.3-video`, (3) `M2.3-audio`, (4) `M2.3-region`, (5) `M2.3-user`, checking `footprint.x` (`__end <= 0x060F8000`) and muted Mednafen smoke boot after each merge.
- **Exit criteria & validation gates:** Each subsystem passes its card's unit, host-parity, and muted Mednafen `-ss.dbg_cem full` (`none` & `extram4`) checks (`V1`–`V10`).
- **Unlocked work:** `M2.3-verify` and `M1.3-sound`.

#### Wave `W4` — Full *SoR2* candidate verification (`M2.3-verify`), *SoR2* Sound Room (`M1.3-sound`), and Sign-Off #1 (`M2.3-hardware`)

- **Tasks & suggested workstreams:**
  - *Stream A (`M2.3-verify` → `M2.3-hardware`):* Flip `TARGET=sor2` to native full-game default, certify `100.0%` (`2,232/2,232` + JP/EU) coverage, run full 8-stage 1P/2P/join/Stage-8/Duel/Ending/BUP/Dual-Audio/Dual-Display Mednafen gates on `none` and `extram4`, and stage `build/hardware-m23-sor2/` (`Ready for sign-off` for Colin).
  - *Stream B (`M1.3-sound`):* Enrich `tools/pack/bgm_tables.json` titles/credits (`docs/references.md`), build `src/launcher/ui_jukebox.c` against `M2.3-audio`'s audition interface, and verify 60 fps + live `Y` mode-reset seamless loops in `LAUNCHER.BIN` (closing parent `M1.3` once `M1.3-gallery` is also `Done`).
- **Entry conditions:** `M2.3-load/video/audio/region/user` `Done` (and `M1.2` `Done` for Stream B).
- **File / module / interface ownership:** Stream A owns `src/sor2/**` and `tools/saturn/sor2_m23_gate.py`; Stream B owns `src/launcher/ui_jukebox.{h,c}`, `tools/pack/bgm_tables.json`, and `docs/references.md`. Coordinator merges `saturn/disc/Makefile` changes.
- **Exit criteria & validation gates:** `M2.3-verify` passes `V1`–`V10` + `V12` and stages `V11` for Colin; `M1.3-sound` passes `V8`/`V10` and closes `M1.3`; Colin's physical Saturn Sign-Off #1 closes `M2.3-hardware` and parent `M2.3`.
- **Unlocked work:** `M3.1` (*SoR1* phase).

#### Waves `W5`–`W6` — *Streets of Rage 1* (`M3.1a`–`M3.1c` → `M3.2a`–`M3.2c` → `M3.3-*` → `M3.3-hardware`)

- **`W5` (*SoR1* prep, census, packer, enumeration & parallel lifting):**
  - `M3.1a` (ROM-free tooling prep: `nemesis.py`, `callgraph`/`verify_coverage` `sor1` hooks, `$019B` DAC test), then `M3.1b` (census + `PORT-001` + sound-request/DMA/residency study) and `M3.1c` (`pack_sor1.py` + `S1_*.ADP`).
  - `M3.2a` (enumeration + upfront triage + `sor1_parity.sh` / `sor1_native_run.sh` + disjoint `research/m3.2-lift-queue.tsv`), `M3.2b` (`2–4` parallel lifting workers on disjoint `src/sor1/game/sor1_<area>.c` + `tests/parity/sor1/<entry>.c` files; `SOR1_COLD_CODE` `-Os` early; zero `D-120` traps; coordinator owns `sor1_game.h`), and `M3.2c` (full `USA`/`JP` campaign equivalence).
- **`W6` (*SoR1* Saturn integration & Sign-Off #2):**
  - Run `M3.3-slice` first (the first native `SOR1.BIN`, Stage 1), then `M3.3-load` and `M3.3-audio` (+ `LAUNCHER.BIN` *SoR1* Sound Room tab) in parallel, then `M3.3-video` and `M3.3-user` in parallel (they build on `M3.3-load`), with disjoint ownership mirroring `W3`, merge into `M3.3-emulator` (default `TARGET=sor1`, `V1`–`V10`, `V12`, `QA-003`, `DOC-001`, `EXP-0101`/`D-138` CD reset), then stage `M3.3-hardware` (`Ready for sign-off` for Colin's Physical Saturn Sign-Off #2).

#### Waves `W7`–`W8` — *Streets of Rage 3 / Bare Knuckle III* (`M4.1` → `M4.2` → `M4.3-emulator` → `M4.3-hardware`)

- **`W7` (*SoR3* 3-edition census, packer, enumeration & parallel lifting):**
  - First run `M4.1` (3-cartridge `USA`/`JP`/`EU` census, sound driver probe, 7-character + branching-stage `pack_sor3.py`, 1/2/3-ROM subset checks, *SoR3* `.ADP` streams + 700 MiB trilogy disc fit check).
  - Then run `M4.2` 3-edition enumeration + cross-edition alignment (`research/m4.2-lift-queue.tsv`). Before the fan-out come the larger image and the speed half of the gate in the `M4.2` card; the size half runs along with the lift. Then fan out `3–5` parallel lifting workers on disjoint `src/sor3/game/sor3_<area>.c` + `tests/parity/sor3/<entry>.c` batches, and verify `sor3_native_run.sh` across all 3 editions, 7 characters, stage word 4 to 7 branches, and 4 endings (3 in Japan).
- **`W8` (*SoR3* Saturn integration & Sign-Off #3):**
  - Decompose `M4.3-emulator` into disjoint `sor3-load`, `sor3-video` (VDP2 cell/line scroll + fast VDP port path), `sor3-audio` (standalone native C sound sequencer + `Streamed` SFX + `LAUNCHER.BIN` *SoR3* Sound Room tab), and `sor3-user` (`USA`/`JP`/`EU`, 6-button pads, `60/50 Hz`, BUP), verify 60.0 fps across heavy 2P waterfront/disco/boss scenes on stock 2 MiB Mednafen (`V1`–`V10`), and stage `M4.3-hardware` (`Ready for sign-off` for Colin's Physical Saturn Sign-Off #3).

#### Wave `W9` — Full Collection `v1.0` Release (`REL-001-build` → `REL-001-verify` → `REL-001-hardware`)

- **Serialized release sequence (single release-coordinator stream + optional parallel read-only audit):**
  1. `REL-001-build`: Enforce `RELEASE=1` fail-closed build, run full 5-way input catalog matrix (`6-ROM`, `3-ROM US`, `JP/EU-only`, `.zip`, `local/art/` overrides), and prove dual clean-build SHA-256 byte-reproducibility (`V1`, `V3`, `V7`, `V8`, `V12`).
  2. `REL-001-verify`: Execute the cross-title 4-executable switch, Sound Room, Gallery, 2P co-op, and `SOR_COLL_01` reboot marathon on the exact `RELEASE=1` 6-ROM and 3-ROM images (`V8`–`V10`).
  3. `REL-001-hardware`: Stage `build/hardware-rel-001/` (`Ready for sign-off`), record Colin's final stock-2-MiB + 4-MiB-cart Satiator `v1.0` acceptance, and finalize release hashes and notes.

### Shared resource constraints

1. **Git worktrees vs. gitignored inputs & dirty root tree:**
   - A secondary `git worktree` does **not** contain untracked/gitignored directories (`local/inputs/`, `local/vendor-src/`, `build/m22c/caps-cache/`, `build/packs/`). Every worker running in a worktree must pass explicit read-only paths (`ROM=/Users/colinwhite/workspace/personal/sor_collection_saturn/local/inputs/...`, `CORE=...`, `CAPS_CACHE=...`) and write outputs exclusively to its own isolated `build/<task>-<worker>/` directory.
   - Never treat worktree isolation as semantic conflict isolation: two worktrees editing the same dispatcher, shared ABI struct (`boot_handoff.h`, `sat_bup.h`, `sat_manifest.h`), or `.PAK` schema create silent semantic incompatibilities even when `git merge` reports zero textual conflicts.
   - Remove every temporary worker worktree and branch immediately once merged to `main` (`AGENTS.md`).
2. **Coordinator-serialized files:**
   - `TASKS.md`, `research_log.md`, `docs/discoveries.md`, `docs/known_unknowns.md`, `saturn/disc/Makefile`, `src/sor*/game/sor*_game.h`, `src/common/{boot_handoff.h,sat_bup.h,sat_manifest.h}`, and central dispatchers (`sor2_enemy_dispatch.c`, `sor2_item_pass.c`, `sor2_flow_area.c`) have a single owner per wave or are merged solely by the wave coordinator.
3. **Host CPU / memory contention during ASan/UBSan parity & `ymfm` rendering:**
   - Full-suite `sor2_parity.sh` compiles hundreds of ASan/UBSan mutant binaries (`clang -fsanitize=address,undefined`); cap total concurrent host parity shards across all parallel agents on this Mac to `<= 8` total worker processes so `120 s` mutant-loop CPU timeouts (`docs/m2.2b-lifting-guide.md:150`) never misfire due to host throttling.
   - Share `CAPS_CACHE` **read-only** once generated; never allow two processes to populate the same `CAPS_CACHE` or `MEDNAFEN_HOME` directory concurrently.
4. **Mednafen & physical Saturn concurrency rules (`AGENTS.md`):**
   - Every unattended Mednafen invocation **must** use an isolated `MEDNAFEN_HOME` (quiet profile) and `-sound.volume 0`.
   - Timing/picture runs that capture no audio (`FAST=1` / sound off) may run `2–4` instances concurrently in isolated `RUN_DIR`s.
   - Audio-recording gates (`tools/saturn/audio_gate.py`, `-sound 1 -sound.volume 0` offline `.wav` capture) should run **one at a time** (or at low host load) so host I/O jitter never perturbs emulator capture framing.
   - Physical Sega Saturn + Satiator hardware (`M2.3-hardware`, `M3.3-hardware`, `M4.3-hardware`, `REL-001-hardware`) is a strictly single-owner, human-in-the-loop resource operated by Colin.
