# Research and Development Tasks

## Current State — Architectural Reset to the True *Sonic Jam* Model (2026-12-03)

**Start here:** Read [docs/sonic_jam_master_plan.md](docs/sonic_jam_master_plan.md) before writing code.

On December 3, 2026, Colin reset the project onto the **True *Sonic Jam* Architecture**:
- **Multi-executable standalone native SH-2 C ports** (`LAUNCHER.BIN` + `SOR1.BIN`, `SOR2.BIN`, `SOR3.BIN`), with **zero runtime 68000 emulation, zero partial AOT (`aot_recomp.py`), zero interpreter fallback, and zero simulated Genesis VDP/cycle stalls**.
- **Stock 2 MiB Sega Saturn** is the mandatory baseline for every retail title via offline build-time `.PAK` stage/player packs; the **4 MiB Extended RAM cartridge** is supported strictly as an optional fast-cache upgrade.
- **Dual-Mode Audio (Option C):** Day-1 gapless 44.1 kHz 4-bit ADPCM BGM streams (`1× intro + 1× loop` rendered via `ymfm` with 32 KiB SCSP RAM `loop_head` pinning) + live SCSP PCM/PSG SFX (`Streamed`, default), paired with selectable `Synthesized` live chip audio.
- **Rich *Sonic Jam* Collection Hub (`LAUNCHER.BIN`):** 3D clamshell box shelf, graceful multi-edition selector (US/JP/EU at 60 Hz default), Sound Room jukebox, Box/Manual viewer, Smooth vs. Original display toggle, 6-button QoL shortcuts, and Saturn internal Backup RAM (`SOR_COLL_01`) saves & unlocked Stage Select.
- **Pre-pivot history preserved:** Commit `2c89c2800bc05c5ec601640e9609f1b8782f39dc` (tag `archive/hybrid-exp0100`) and [TASKS_hybrid_exp0001_exp0100.md](research/archive/TASKS_hybrid_exp0001_exp0100.md) archive the `EXP-0001`–`EXP-0100` hybrid-emulator experiments. Reusable assets carrying forward into `M0`–`M2`: confirmed Saturn hardware invariants ([discoveries.md](docs/discoveries.md)), VDP1/VDP2 atomic commit patterns, SCSP/libsatiator helpers, and the 49 lifted *SoR2* routine files + sound sequencer (to be refactored clean of `m68k_t` in `M2`).

---

## Live Product Matrix

| Deliverable | Binary | Supported Retail Editions | Stock 2 MiB | 4 MiB Cache | 2P Co-op | Streamed Audio | Synth Audio | BUP Saves | Hardware Sign-Off |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| **Collection Hub** | `LAUNCHER.BIN` | Dynamic (`MANIFEST.BIN`) | Pending (`M1`) | Pending (`M1`) | 2-Pad UI | Pending (`M1`) | Pending (`M2`) | Pending (`M0`) | Pending (`M3`) |
| **Streets of Rage 2** | `SOR2.BIN` | `USA`, `JP/EU` (*BK II*) | Pending (`M2`) | Pending (`M2`) | Pending (`M2`) | Pending (`M2`) | Pending (`M2`) | Pending (`M2`) | Pending (`M2`) |
| **Streets of Rage** | `SOR1.BIN` | `USA`, `JP` (*Bare Knuckle*) | Pending (`M3`) | Pending (`M3`) | Pending (`M3`) | Pending (`M3`) | Pending (`M3`) | Pending (`M3`) | Pending (`M3`) |
| **Streets of Rage 3** | `SOR3.BIN` | `USA`, `JP` (*BK III*), `EU` | Pending (`M4`) | Pending (`M4`) | Pending (`M4`) | Pending (`M4`) | Pending (`M4`) | Pending (`M4`) | Pending (`M4`) |

---

## Completed Foundation Milestones (Retained)

| ID | Status | Acceptance Evidence |
| --- | --- | --- |
| `ENV-001` | Done | Locked Python environment (`./invenv.sh`), source hash tool, synthetic tests, research protocol, and ignore rules in place. |
| `SDK-001` | Done | Pinned Yaul 1.0.0 (`sh2eb-elf` GCC 11.2.0, Binutils 2.38, xorriso 1.5.4) reproducible ISO/CUE and `MODE1/2352` Satiator builder ([EXP-0002](research/experiments/EXP-0002/README.md)). |
| `EMU-001` | Done | Pinned stock Mednafen 1.32.1 (with quiet profile & `-ss.dbg_cem full` hardware-calibrated within ~2%, `D-059`), Emir 0.4.0, and Genesis Plus GX host step harness ([EXP-0001](research/experiments/EXP-0001/README.md)). |
| `REF-001` | Done | Six retail trilogy payloads cataloged by SHA-256/CRC32/SHA-1 in [source_inventory.json](references/source_inventory.json). |
| `HW-001` / `SYS-001` | Done | Physical Sega Saturn + Satiator boot, VDP1/VDP2, 2-pad input, and SCSP PCM verified ([EXP-0006](research/experiments/EXP-0006/README.md), [EXP-0008](research/experiments/EXP-0008/README.md)), plus hardware `MACH`/`MACL` SCU guard and `SNDON` sequence ([EXP-0034](research/experiments/EXP-0034/README.md)) and 4 MiB RAM cart coexistence ([EXP-0053](research/experiments/EXP-0053/README.md)). |
| `REF-002` / `REG-001` | Done | Deterministic Genesis Plus GX source baselines and regional checks recorded ([EXP-0004](research/experiments/EXP-0004/README.md), [EXP-0005](research/experiments/EXP-0005/README.md), [EXP-0070](research/experiments/EXP-0070/README.md)). |

---

## v1 *Sonic Jam* Collection Milestones (Active Execution Queue)

Full technical specifications, memory maps, struct definitions, and file formats for every task below are in [docs/sonic_jam_master_plan.md](docs/sonic_jam_master_plan.md).

**Execution order (revised 2026-12-03):** `M0` → `M2` → `M1` → `M3` → `M4` → `M5`. `M2.1a` runs as soon as `M0.1` lands, because it can change the memory map. `M1` may be pulled forward once the `M2.2b` slice passes.

**What an agent may close:** console sign-offs are Colin's, so an agent sets them to *Ready for sign-off*, never Done. Only the three US/World ROMs are in `local/inputs/` (2026-12-03), so JP/EU paths stay *Unverified* until those ROMs are supplied. Unattended pad input uses the `M0.2` scripted-pad hook. The numeric "seamless loop" criterion is in the master plan, §8.

### `M0` — Repo Reset, Legacy Quarantine & Shared Saturn Platform (`libsor_saturn`)
| ID | Status | Depends on | Deliverable & Acceptance Gate |
| --- | --- | --- | --- |
| `M0.1` | **Done** (2026-12-03) | `HW-001` | **Quarantine legacy hybrid:** Verify `archive/hybrid-exp0100` git tag; move `src/mdrt/` and `tools/m68k/` under `tools/host_ref/`; stage `src/native/sor2/` at `tools/host_ref/sor2_lifted_seed/`; remove emulator wiring from `saturn/`, keeping `saturn/port/saturn_video.c` and `saturn_sound.c` as the starting point for `sat_video.c` and `sat_audio.c`; create `src/common/`, `src/launcher/`, `saturn/disc/` skeleton; update the ~38 test and script files that reference the legacy paths; keep `./invenv.sh pytest` green. **Evidence:** tag resolves to `2c89c28…`; `src/mdrt/` + `tools/mdrt/` → `tools/host_ref/mdrt/`, `tools/m68k/` → `tools/host_ref/m68k/` (AOT profiles in `m68k/profiles/`), `src/native/` → `tools/host_ref/sor2_lifted_seed/` (`native.h` + `sor2/`); `saturn/port/` keeps only the video/sound/render/sampler seeds and `aot_cold.x`; `./invenv.sh pytest` 330 passed (335 before; the removed `render_default.sh` test held 5); `native_parity.sh` NATIVE PARITY OK (9,300 frames); `saturn/diagnostic/build.sh` builds `boot`, `subsystems`, `wram` (repaired: missing `mdrt_profile.h`, stale `aot_r16/w16` calls) and `pcm-stream`. |
| `M0.2` | Pending (unblocked) | `M0.1`, `M2.1a` (player/stage pack sizes only) | **`libsor_saturn` core & multi-BIN executive:** Implement `sat_hw.c` (`scu_ihr_guard`, optional 4 MiB cart probe, safe SMPC/SCSP init & teardown), `boot_handoff.h` (`0x002FEF00`, per-file CRC-32 from `MANIFEST.BIN`), `exec_switch.S` (`0x002FF000` copy-and-jump stub; the outgoing executable stages the next image at `0x00250000` and CRC-checks it first; launcher → game failure stays on the shelf, game → launcher saves first, never resumes gameplay and shows a retry screen, master plan §3.1), `sat_pad.c` (2-port 6-button + remapping + `L+R+Start` + build-time scripted-pad hook reading the §5.2 two-player input script), non-destructive `sat_bup.c` (`SOR_COLL_01` through the BIOS Backup RAM library directly, since Yaul 1.0.0 has none; comment ≤ 10 chars, payload ≤ 1,536 bytes + CRC, full/foreign handling; verify the §6.3 *Lead* facts and record the block count), the `sat_video.c` core (mode set, atomic VBlank commit), `sat_pak.c` (CD file loader), `sor_fiber.S` with its host twin, and the link-footprint `ASSERT` + heap high-water record (§3.2). **Fails when** the link map shows `__end` > `0x060F8000` or the BIN > 400 KiB, `src/` hard-codes a High WRAM region address, or the heap high-water mark exceeds 32 KiB. |
| `M0.3` | Pending | `M0.2` | **Dual-Mode SCSP audio foundation & ROM cataloger:** First measure the 68EC000 ADPCM decode cost and settle the stream rate (44.1 kHz, or 32 kHz if it does not fit). Then implement `tools/pack/rom_catalog.py` (graceful `local/inputs/` discovery), the `MANIFEST.BIN` writer (with a CRC-32 per file), `tools/pack/render_bgm_streams.py` (`ymfm` → 4-bit ADPCM `.ADP` in the §4.1 sector layout: header sector 0, `loop_head` sectors 1–16 cut from the second loop iteration and sized so the rejoin is sector-aligned, body from `0x8800`, decoder state at both splices), and `scsp_drv68k.py` + `sat_audio.c` (gapless `loop_head` BGM on Slots `0–1` + resident PCM SFX on Slots `2–27` + PSG on `28–31`; both §3.2 Sound RAM layouts with a full sound reset on every mode change). **Gate:** Multi-BIN test ISO switches `LAUNCHER.BIN` ↔ stub `SOR1/2/3.BIN`, loops real *SoR2* `.ADP` audio across 3 loop wraps that meet the seamless criterion + plays SFX, round-trips `BUP` save, records the switch time, and passes in Mednafen (`-ss.dbg_cem full`) with both `-ss.cart none` and `-ss.cart extram4`. **Fails when:** a CRC-fault-injected game → launcher switch advances a game frame after staging, shows no retry screen, never reaches the launcher, or loses the pre-switch save; a foreign save changes, or a nearly full Backup RAM hangs, loses data or gives no warning; an `.ADP` offset is not sector-aligned or a `loop_head` load touches SCSP `0x50000`–`0x5003F`; regions or slots overlap within a layout; or after Streamed → Synthesized → Streamed the `0x5351` handshake is missing, the SFX bank differs from `SFX.PAK`, or the next wrap is not seamless. |

### `M1` — `LAUNCHER.BIN`: *Sonic Jam* 3D Shelf, Sound Room & Museum Viewer
| ID | Status | Depends on | Deliverable & Acceptance Gate |
| --- | --- | --- | --- |
| `M1.1` | Pending | `M0.3`, `M2.2b` | **Clean-room launcher assets & gallery packer:** Commit clean-room default 3D clamshell covers & UI font under `assets/launcher/`; implement `tools/pack/pack_gallery.py` supporting untracked `local/art/covers/` and `local/art/gallery/` overrides into RGB1555 `.PAK` assets. |
| `M1.2` | Pending | `M1.1` | **60 fps 3D-cover shelf & launch card (`ui_shelf.c`):** Standing 3D box carousel, per-edition cover swaps, Launch Card options (Edition, Backup-RAM Stage Select, Audio `Streamed/Synthesized`, Display `Smooth/Original`, Controls `6-Btn QoL/Classic/Remap`, High Scores). |
| `M1.3` | Pending | `M1.2` | **Sound Room Jukebox & Art/Manual Viewer (`ui_jukebox.c`, `ui_gallery.c`):** Track/SFX player for every game that has a `bgm_tables.json` entry (*SoR2* first; *SoR1* and *SoR3* arrive with `M3`/`M4`) with composer metadata, loop counter and level meters, plus pan/zoom gallery viewer. The live `Streamed`/`Synthesized` toggle arrives per game with `M2.3`, `M3.3` and `M4.3`. **Gate:** Locked 60.0 fps (`<= 1,500` FRT ticks/frame) on stock 2 MiB Mednafen; offline audio capture meets the seamless-loop criterion. |

### `M2` — *Streets of Rage 2* Standalone Native C Port (Stock 2 MiB + Optional 4 MiB)
| ID | Status | Depends on | Deliverable & Acceptance Gate |
| --- | --- | --- | --- |
| `M2.1a` | **Done** (2026-12-03) | `M0.1` | **Size census:** Measure from the USA ROM the Saturn-format size of each player's sprite set and each stage's sprites/tiles/maps/scripts; bound `CORE.PAK` from below (ROM data reads on existing routes, via a ROM-read kind added to the `MDRT_TRACE_HOOK` log) and above (ROM bytes not graphics, maps or sound). **Gate:** report recorded; the master plan's §3.2 player (160 KiB) and stage (508 KiB) budgets are confirmed or the map is revised before `M0.2` closes; the 416 KiB `CORE.PAK` budget is confirmed, revised, or left *provisional* for `M2.2a`. **Fails when** either CORE bound is missing, or the lower bound is > 416 KiB and §3.2 is unchanged. **Evidence** ([census record](research/m2.1a-sor2-size-census.md), `tools/pack/sor2_census.sh`, cartridge SHA-256 `4a314edb…1369b1`, reproducible): players confirmed (largest Max 153.6 KiB, 159.0 worst case); `CORE.PAK` confirmed (103.6–292.7 KiB; 352.3 KiB with the 59.6 KiB of sound sequence data); a whole-art stage pack fails at Stage 8 (566.6 KiB), so §3.2 was revised: seven shared `OBJ*.PAK` object art sets load per section and `COMMON.PAK` (127.0 KiB) shares the region, largest need 412.4 KiB of 508 (502.5 KiB if three sections' packs were held); 4 MiB cart cache 1,864.4 KiB. 193,599 cartridge bytes stay unresolved (listed; inside the CORE upper bound). Review fix (2026-12-03): every figure now comes from the tool's JSON; conservative CORE upper bound 402.6 KiB; the script checks the cartridge hash. Object sections are from one-player routes only; `M2.2a` re-measures them on two-player routes. |
| `M2.1b` | Pending | `M0.3`, `M2.1a` | **Offline *SoR2* asset & audio packer (`tools/pack/pack_sor2.py`):** Unpack all *SoR2* graphics, maps, sprites, palettes, pre-decoded 8-bit PCM SFX/voices (`SFX.PAK`), `CORE_US.PAK` (+ `CORE_JP.PAK` when JP/EU ROM present), `P_*.PAK`, `STG1..8.PAK` (stage base packs), `COMMON.PAK` (stage cards and HUD), `OBJ1..7.PAK` (section-loaded object art, master plan §3.2), and `/AUDIO/S2_*.ADP`. |
| `M2.2a` | Pending | `M2.1b` | **Enumeration & parity harness:** Build `tools/decomp/callgraph.py` & `verify_coverage.py`, the dynamic cross-check (every PC the host reference executes on whole-game routes must be in the manifest, plus every ROM data read), and the lag-free, tick-aligned parity harness, with `run_mdrt` and `step_core.c` reading port 2 from the two-player input script. **Gate:** manifest covers every executed routine; routine count recorded; the `M2.2c` subsystem batch list is added to this table; the packed whole-game ROM data-read set fits the `g_core_pak` array. **Fails when** it does not fit, a route-time ROM data read is missing from `CORE_US.PAK`'s index, or P2 pressing Start and P2 idle give identical per-tick state in either reference. |
| `M2.2b` | Pending | `M2.2a` | **Stage 1 two-player slice:** Refactor the 49 seed routine files + sound sequencer free of `m68k_t`/CCR/cycle scaffolding onto `sor_yield_frame()`; lift what title → character select → Stage 1 needs; renderer subset on `sat_video.c`; `Streamed` audio. **Gate:** Stage 1 two-player co-op holds 60.0 fps on stock 2 MiB Mednafen full-cache; parity passes for every lifted routine; frame timeline measured against the Genesis reference; the Saturn scripted run and `mdrt` agree on P2 object state at the join tick. **Decision point:** if it cannot hold 60 fps or the packs do not fit, stop and revise the master plan. |
| `M2.2c` | Pending | `M2.2b` | **Remaining subsystems to 100% (`src/sor2/`):** Lift the rest in the batches listed by `M2.2a` (by routine count, most of the game: at least 371 direct call targets against 49 lifted files) until `verify_coverage.py` = 100.0%, 0 unported routines; each batch passes host `clang -fsanitize=address,undefined` subroutine & 2P combat equivalence before it merges. |
| `M2.3` | Pending | `M2.2c` | **Saturn VDP1/VDP2 renderer, Dual-Mode Audio & Hardware Sign-Off #1:** Direct `sor2_render.c` on `sat_video.c` (per-char priority on `NBG0` & `NBG1` + line/column scroll, `Smooth`/`Original` sprites), `Streamed` + `Synthesized` (`sor2_snd_*` driving the SCSP FM translator on its own §3.2 Sound RAM layout; the Slave SH-2 synth is deferred) audio, 6-button back-attack QoL, `BUP` high scores & stage unlock, a mid-stage Player 2 join test for BGM underruns on stock RAM, and the same test for Stage 8's section object-pack loads (up to 208.4 KiB, master plan §3.2). **Gate:** Link-map `__end` ≤ `0x060F8000`; locked 60.0 fps across Stages 1–8 including 2-player co-op crowded fights on **stock 2 MiB** (`-ss.cart none`) and cached (`-ss.cart extram4`) Mednafen full-cache in both audio modes, zero added input lag, clean `L+R+Start` return (to the `M0` stub launcher until `M1` lands), then *Ready for sign-off* for **Physical Saturn Satiator Sign-Off #1**. |

### `M3` — *Streets of Rage 1* Standalone Native C Port (Stock 2 MiB + Optional 4 MiB)
| ID | Status | Depends on | Deliverable & Acceptance Gate |
| --- | --- | --- | --- |
| `M3.1` | Pending | `M2.3` | **Offline *SoR1* packer (`tools/pack/pack_sor1.py`):** Extract Nemesis tiles/sprites, maps, palettes, `CORE.PAK`, pre-decoded `SFX.PAK`, `P_*.PAK`, `STG1..8.PAK`, and `/AUDIO/S1_*.ADP` from `streets-of-rage-world.gen`. |
| `M3.2` | Pending | `M3.1` | **100% static C decompilation of *SoR1* (`src/sor1/`):** Enumerate and lift 100% of *SoR1*'s ~45 KiB code section (`USA` *Streets of Rage* & `JP` *Bare Knuckle* via region byte), including 2P team throws, police specials, bosses, and good/bad endings (`verify_coverage.py` = 100.0%); pass host equivalence tests. |
| `M3.3` | Pending | `M3.2` | **Saturn integration & Hardware Sign-Off #2:** Bind onto `libsor_saturn` with Dual-Mode Audio, 6-button QoL, and `BUP` saves. **Gate:** Police-car bazooka/napalm special and 2P Stage 1–8 co-op hold locked 60.0 fps on **stock 2 MiB** Mednafen full-cache; US & JP modes verified; **Physical Saturn Satiator Sign-Off #2**. |

### `M4` — *Streets of Rage 3 / Bare Knuckle III* Standalone Native C Port (Stock 2 MiB + Optional 4 MiB)
| ID | Status | Depends on | Deliverable & Acceptance Gate |
| --- | --- | --- | --- |
| `M4.1` | Pending | `M3.3` | **Offline *SoR3* multi-edition packer (`tools/pack/pack_sor3.py`):** Unpack `$00149E`/Kosinski/Nemesis art, maps, all playable/unlockable character packs (`Axel, Blaze, Skate, Zan, Roo, Shiva, Ash`), `SFX.PAK`, `Z80DRV.BIN`, `CORE_US/JP/EU.PAK`, and `/AUDIO/S3_*.ADP` for present ROMs. |
| `M4.2` | Pending | `M4.1` | **100% static C decompilation of *SoR3* (`src/sor3/`):** Lift 100% of *SoR3* gameplay, run/roll/Okamoto blitz gauge, branching Stage 4–7 routes, 4 endings, and `USA` / `JP` (*BK III*) / `EU` balance & script tables (`verify_coverage.py` = 100.0%); pass host equivalence tests. |
| `M4.3` | Pending | `M4.2` | **Saturn VDP2 cell/line scroll, Dual-Mode Audio (Streamed + Z80 Synth) & Hardware Sign-Off #3:** Integrate VDP2 cell/line scroll, Day-1 `Streamed` `.ADP` + compact Z80 sequencer driving the `Synthesized` backend chosen after `M2`, native 6-button controls, `60 Hz / 50 Hz` option, and `BUP` saves. **Gate:** Heavy waterfront/disco/boss scenes and 2P co-op hold locked 60.0 fps on **stock 2 MiB** Mednafen full-cache; **Physical Saturn Satiator Sign-Off #3**. |

### `M5` (`REL-001`) — Full Collection Verification & `v1.0` Release
| ID | Status | Depends on | Deliverable & Acceptance Gate |
| --- | --- | --- | --- |
| `REL-001` | Pending | `M1.3`, `M2.3`, `M3.3`, `M4.3` | Clean rebuild of the complete collection ISO + Satiator `MODE1/2352` `BIN/CUE` from verified local retail inputs (tested with both 3-ROM US/World subset and 6-ROM US/JP/EU set, plus optional `local/art/` overrides). Verify cold boot, Sound Room, Gallery, `BUP` persistence across reboot, 2P co-op, and `L+R+Start` launch/return cycles across all titles on **stock 2 MiB** and **4 MiB cart** Saturn hardware. Record final SHA-256s and release notes. |

---

## Post-v1 Stretch Goals (Non-Blocking)

| ID | Status | Depends on | Scope |
| --- | --- | --- | --- |
| `STRETCH-001` | Deferred (Post-v1) | `REL-001` | Build-time `.ips`/`.bps` patch pipeline + *Streets of Rage Plus* (`SoR1` QoL/SRAM/1P Bad Ending hack). |
| `STRETCH-002` | Deferred (Post-v1) | `STRETCH-001` | Curated *SoR2* & *SoR3* hacks (*Bare Knuckle III English Translation + Fix Patch*, *SoR1+SoR2 Music Mix*, *SoR2 Restoration*, *Revisited*, *Sandbox*, *Syndicate Wars*). |
| `STRETCH-003` | Deferred (Post-v1) | `STRETCH-001` | Feasibility triage and optional 4 MiB-cart bonus integration for *TMNT: Shredder's Re-Revenge*. |
