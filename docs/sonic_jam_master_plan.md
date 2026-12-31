# Streets of Rage Saturn Collection — Master Architecture & Execution Plan

> **Authoritative Blueprint (Approved 2026-12-03).**
> This specification supersedes the hybrid AOT/interpreter/emulated-timing designs in `docs/superpowers/specs/` and the pre-pivot architecture notes from `EXP-0001`–`EXP-0100` (preserved at git tag `archive/hybrid-exp0100`, commit `2c89c2800bc05c5ec601640e9609f1b8782f39dc`, and archived ledger [TASKS_hybrid_exp0001_exp0100.md](../research/archive/TASKS_hybrid_exp0001_exp0100.md)).
> Any agent working on this repository **must** follow this document as the single source of truth.
>
> **Revised 2026-12-03 (design review).** Execution order, the `M2` breakdown, the executable switch, the loop-stream format, the VDP2 priority values, the `Synthesized` backend and the gate wording were corrected; the [research log](../research_log.md) lists what changed and why. Figures marked *Estimate* or *Budget* are not yet measured.
>
> **Revised 2026-12-03 (gap review).** The `CORE.PAK` census, the failed game-to-launcher switch, the High WRAM link footprint, the Backup RAM API and record limits, the `.ADP` sector layout, SCSP Sound RAM ownership per audio mode and the two-player reference input were settled against the pinned Yaul image and retained source; the [research log](../research_log.md) lists the evidence.
>
> **Revised 2026-12-03 (`M0.2`).** Executables link with `saturn/disc/sor.x`, the pinned `yaul.x` with `.uncached` placed before `.bss`: under `yaul.x` the binary carries all of `.bss` (§3.1). The §6.3 Backup RAM Leads were verified in Mednafen, and Backup RAM is initialized before video init ([M0.2 record](../research/m0.2-libsor-saturn.md)).
>
> **Revised 2026-12-03 (`M0.2` review).** §3.2 now says that the `__end` limit, not the 400 KiB image cap, is what binds a game: with the M0.2 `.bss`, a game's loaded image can be at most 345.6 KiB. It also records the TLSF control block at the start of the heap pool, and adds the evidence block and the switch stub's stack to the Low WRAM table ([M0.2 record, Review](../research/m0.2-libsor-saturn.md#review-2026-12-03)).
>
> **Revised 2026-12-03 (`M0.3`).** The 68EC000 ADPCM decoder was measured first: 204.5 cycles per stereo sample in Mednafen, 79.9% of the CPU at 44.1 kHz, so streams are **32 kHz** (58.0%; §4.1 item 4). Each PCM ring in the `Streamed` layout has a guard sample, because an interpolating slot reads the sample at `LEA` (§3.2). The renderer, the `.ADP` header and `MANIFEST.BIN`'s extension are as built ([M0.3 record](../research/m0.3-dual-mode-audio.md)).
>
> **Revised 2026-12-03 (`M2.1a` census).** The player, stage and `CORE.PAK` budgets were measured from the USA cartridge ([census record](../research/m2.1a-sor2-size-census.md)). The player and `CORE.PAK` budgets hold. A stage pack holding all of its stage's art does not fit Stage 8, so the art of the seven large animated objects moved into shared object packs loaded per stage section, and the stage-card and HUD art every stage loads joined the stage region as `COMMON.PAK` after the census review (§3.2); the address map is unchanged.
>
> **Revised 2026-12-03 (`M2.1b`).** The packer's measured packs fit §3.2 after two changes Colin chose. `SFX.PAK` needed 280,526 B against the 256 KiB bank, so the `Streamed` BGM buffers moved to `0x60000`–`0x77FFF` and the bank runs `0x08000`–`0x5FFFF` (352 KiB). Under the exact-repeat loop rule nine *SoR2* tracks looped only after 4.5–15 minutes and two not within 33, so a track whose exact period exceeds its musical one now loops musically (§4.1); `$0117` retunes a channel each pass and loops after 25 passes (18.7 min, review); all 25 *SoR2* streams total 111.6 MiB. `MENU.PAK` was added for the menus' LZ streams (§2.2), and `M2.1b` has a gate (§8) ([M2.1b record](../research/m2.1b-sor2-packer.md)).

> **Revised 2026-12-07 (execution audit, updated at `1042f08`).** [TASKS.md](../TASKS.md) remains
> the status/dependency index; [agent_execution_plan.md](agent_execution_plan.md)
> specifies task contracts, investigations, integration and parallel ownership.
> [development_plan_audit.md](development_plan_audit.md) records evidence,
> requirement dispositions and open decisions (`Q-001`–`Q-004`). Completed
> clauses retain their original scope/tier. `M2.2c` closes all reachable
> gameplay ownership (including intra-routine `sor2_outside_slice` branches in
> `M2.2c-branches`, `D-120`) and host campaign equivalence; `M2.3-audio` closes
> sound ownership across all `26` `tools/pack/bgm_tables.json` *SoR2* tracks
> (`S2_00` was added after `M2.1b`'s initial 25-stream measurement); `M2.3-load`
> raises `sat_pak.c`'s 48-entry directory cap for the trilogy `/AUDIO/` set;
> `TOOL-001` restores Python lint/type gates; and `M2.3-verify` closes
> full-title *SoR2* coverage, including editions. No architecture decision is
> reopened by this decomposition.

---

## 1. Product Vision & Non-Negotiable Guardrails

### 1.1 Product Goal ("The True *Sonic Jam* Model")
Build a Sega Saturn *Streets of Rage* trilogy collection modeled directly after Sonic Team's *Sonic Jam* (1997):
1. **Multi-Executable Native Saturn Collection:** Boot into `LAUNCHER.BIN` — a crisp 60 fps **3D-clamshell box-art shelf** with regional edition selection, per-game quality-of-life options, a **Sound Room Jukebox**, and a **Box/Manual/Artwork Viewer**. Launching a title switches cleanly into a standalone, native SH-2 C executable (`SOR1.BIN`, `SOR2.BIN`, or `SOR3.BIN`); holding `L + R + Start` (or selecting *Return to Shelf* on Pause) reloads `LAUNCHER.BIN`. The return time is measured and recorded per medium (CD-timed Mednafen, Satiator) rather than gated: the earlier 250 ms figure cannot be met from a 2× CD, where the read alone is about 0.5 s for a 150 KiB launcher (*Estimate*).
2. **Stock 2 MiB Saturn Baseline (Optional 4 MiB Upgrade):** Every retail game and edition **must** boot and run at a locked 60.0 fps on an unmodified **stock 2 MiB Sega Saturn** using build-time Saturn stage/player asset packs (`*.PAK`) loaded from CD. If a 4 MiB Extended RAM cartridge (`0x5C` at `0x24FFFFFF`) is inserted, the engine detects it automatically and pre-caches character/stage packs in `0x02400000`–`0x027FFFFF` to eliminate inter-stage and mid-game 2P-join CD reads.
3. **Play Well *and* Stay Faithful:** Game physics, hitboxes, frame timers, hit-stop counters, RNG, damage formulas, spawn scripts, and enemy AI state machines are decompiled directly from the retail 68000 code operating over the original 64 KiB game-state layout (`g_wram`) and read-only ROM data tables (`CORE.PAK`). Default **Smooth Saturn Mode** removes Genesis 20-sprite/scanline flicker and accidental CPU lag while keeping deliberate combat hit-stop intact; an **Original Limits** toggle restores hardware sprite caps for purists.
4. **Dual-Mode Audio (Option C):**
   - **`Streamed` Mode (Default — Day-1 Reference Quality):** Build-time reference BGM streams (`1× intro + 1× loop` selected by the accepted §4.1 rule, rendered from the user's ROMs via `ymfm` as 32 kHz 4-bit Stereo ADPCM `.ADP` files on the ISO, aggregate trilogy size **unmeasured**; the historical 25-stream *SoR2* set alone measured 111.6 MiB in `M2.1b`, and later track additions must be counted by `REL-001-build`; 44.1 kHz does not fit the 68EC000, `M0.3`) with the first 32 KiB of each loop point pinned in SCSP Sound RAM for **zero-gap, zero-seek looping** (sample-exact to the render; where a track's two iterations differ at the rejoin, the render fades the head's last 512 samples into the first iteration, as in `S2_13`, `M0.3`), paired with live pre-decoded PCM/PSG sound effects on the SCSP's remaining 30 slots.
   - **`Synthesized` Mode (Selectable Launch Toggle):** Live chip synthesis driven by each game's sound sequencer (68k drivers in C, *SoR3*'s too: `D-062`, corrected) feeding calibrated SCSP hardware FM (`ym_scsp.c`) in `M2`. A Slave SH-2 software YM2612 + PSG synth is deferred until after `M2` (§4.2).
5. **Scoped v1 Release vs. Stretch Goals:**
   - **v1 Required (`M0`–`M5`):** Retail trilogy (*SoR1 World* [US/JP], *SoR2* [US, JP/EU], *SoR3* [US, JP *Bare Knuckle III*, EU]) + `LAUNCHER.BIN` (Shelf, Edition/Options card, Sound Room, Art/Manual Viewer) + Saturn Backup RAM (`BUP`) saves + 6-button QoL. Builds gracefully from whichever verified ROMs exist in `local/inputs/`.
   - **Post-v1 Stretch Goals (`STRETCH-001`–`003`):** Curated `.ips`/`.bps` ROM hacks (*SoR1 Plus*, *SoR2 Restoration / Revisited / Sandbox / Syndicate Wars*, *BK3 English Translation + Music Mix*, *TMNT: Shredder's Re-Revenge*).

---

### 1.2 Seven Hard Anti-Regression Rules (NEVER Violate)

1. **ZERO Runtime 68000 Emulation in Saturn Builds:** Shipping Saturn binaries (`saturn/`, `src/launcher/`, `src/sor1/`, `src/sor2/`, `src/sor3/`) **must never** link `m68k.c`, `aot_recomp.py` output, `md_vdp.c`, or `md_bus.c`, and **must never** pass `m68k_t *cpu`, reconstruct unused 68000 `CCR` flags, count virtual 68000 instruction cycles, simulate DRAM bus refresh delays, or simulate Genesis VDP DMA CPU halts. **Accepted exception (Colin, 2026-12-05; D-107/D-110):** SoR2 reproduces the logic tick lost after a long display-on stage graphics DMA as a word-count/display-flag data rule. It counts no cycles and does not time DMA. INV-004 and M2.2c-host verify applicability beyond Stage 1; the unobserved band remains an open question.
2. **ZERO Uncompiled Fallback Paths:** 100% of reachable game subroutines and jump-table targets for a ported game must be native C functions verified statically before the game milestone closes. There is no interpreter fallback. Static enumeration cannot see every indirect jump, so the static manifest is cross-checked against the PCs the host reference executes on whole-game routes (§5.2), and Saturn builds halt on a diagnostic screen at any dispatch to an unmapped target. That trap is a failure report, never a fallback.
3. **ZERO Added Display Latency:** Controller inputs read from SMPC in frame $N$ must drive frame $N$'s game update and commit to VDP1/VDP2 on the immediate VBlank boundary. Never add multi-frame output queues to mask slow frames. VDP1 plots into a back buffer while VDP2 shows its registers at once, so the frame timeline (when the pad is read, when VDP1 plotting starts, when the frame buffers swap, when VDP2 scroll and map updates latch) must be written down and measured against the Genesis reference in the `M2.2b` slice.
4. **ZERO Per-60-Frame Emulated WRAM Checksum Chains:** Decompressors, tile uploads, and table transfers execute at full native Saturn speed (never yield mid-decompression across frames just to match 7.67 MHz 68000 interrupt timing). Use `tools/host_ref/` (`mdrt` + Genesis Plus GX) strictly on the host for **subroutine I/O equivalence tests** and **paired video/audio/input-edge acceptance checks**.
5. **ZERO Science-Fair Wheel-Spinning:** Do not create dozens of micro-experiment directories chasing synthetic solo-bot route scores. Organize work into vertical product tasks under `M0`–`M5`, test two-player paths and audio early in Mednafen (`-ss.dbg_cem full`, muted `-sound.volume 0` for unattended captures), and batch physical Saturn console sign-off once per milestone (`stock 2 MiB` and `4 MiB cart`).
6. **Mandatory Saturn Hardware Invariants (Learned in `EXP-0034`–`0099`):**
   - **BIOS SCU `MACH`/`MACL` Guard (`EXP-0034`):** Every Saturn executable **must** wrap all BIOS-dispatched SCU interrupt vectors (`0x06000900` table) with `scu_ihr_guard` saving/restoring `MACH` and `MACL`.
   - **SMPC `SNDON` Ordering & SCSP DSP Clear (`EXP-0034`, `EXP-0054`):** Issue `SNDOFF`, clear SCSP DSP `MPRO` steps (`0x100800`+), upload the 68EC000 sound program, and confirm `SNDON` (`0x5351` magic handshake with up to 4 retries) **before** installing VBlank-out SMPC `INTBACK`. Reverse that exact teardown order before switching executables.
   - **Slave SH-2 Bus Discipline (`EXP-0074`, `EXP-0082`):** Keep Slave SH-2 **stopped (`SSHOFF`)** whenever `Streamed` audio mode is active (`0%` Master SH-2 external bus contention). Only start Slave SH-2 in `Synthesized` audio mode with its synthesis inner loop locked in 2-way instruction cache and working state in `0xC0000000` on-chip SRAM so it does not contend for WRAM.
   - **Atomic VBlank Presentation (`EXP-0064`, `EXP-0083`, `EXP-0099`):** Double-buffer dynamic VDP1 sprite pattern banks, double-buffer VDP2 line-scroll and vertical-cell-scroll tables, commit VDP2 map/CRAM updates strictly inside VBlank-in (via SCU DMA / bounded queue), and enable VDP2 per-character priority on both `NBG0` (Plane A) and `NBG1` (Plane B).
   - **SH-2 Shift Codegen (`EXP-0095`):** Avoid signed arithmetic right-shifts by `>= 2` bits in hot loops (`int32_t >> 12` emits a slow `libgcc` loop call on SH-2 GCC); use unsigned shifts (`uint32_t >> 12`) or explicit bitmask tests.
7. **Clean-Room Provenance & Repo Hygiene:** Keep all retail ROMs, BIOS files, extracted `.PAK`/`.ADP` assets, generated ISOs/BINs, and copyrighted box/manual scans untracked under `local/` or `build/`. Public disassemblies and recompilations (`gsaurus/sor-disassemblies`, `Dandaman955/Streets-of-Rage-1-Disassembly-Redux`, `RuiNelson/StreetsOfRageProject`, `OriginalSwayze/Streets-of-Rage-Collection-Recomp`) are approved as **read-only symbol, struct, and jump-table leads**; verify licenses and log any consulted reference in [references.md](references.md). All shipped asset bytes must be extracted locally from the user's verified ROMs in `local/inputs/` at build time.

---

## 2. Target Repository & Disc Layout

### 2.1 Repository Directory Tree
**Target layout, not an implementation inventory.** Proposed launcher UI and SoR1/3 paths below do not exist yet. The current SoR2 implementation is in `src/sor2/game/`, `src/sor2/render/` and `src/sor2/saturn/`; extend those modules. See the execution audit for current state.
```text
sor_collection_saturn/
├── AGENTS.md                        # Operating contract (points here & TASKS.md)
├── TASKS.md                         # Clean milestone ledger (M0–M5 + STRETCH)
├── docs/
│   ├── sonic_jam_master_plan.md     # THIS DOCUMENT (authoritative spec)
│   ├── architecture.md              # Concise architectural overview & links
│   ├── references.md                # Provenance, SDK digests, disassembly leads
│   ├── discoveries.md               # Confirmed hardware/game findings
│   └── known_unknowns.md            # Open questions
├── assets/
│   └── launcher/                    # Committed clean-room default 3D box art, UI font, icons
├── src/
│   ├── common/                      # libsor_saturn (shared across LAUNCHER + SOR1/2/3)
│   │   ├── boot_handoff.h           # 0x002FEF00 handoff struct + exec_switch_stub API
│   │   ├── exec_switch.S            # Low-WRAM copy-and-jump stub (staged image -> 0x06004000)
│   │   ├── sor_fiber.S / .h         # Frame-wait context switch (SH-2, plus a host twin for parity builds)
│   │   ├── sat_hw.c / .h            # scu_ihr_guard, SMPC/INTBACK init, 4MB cart probe
│   │   ├── sat_video.c / .h         # VDP1/VDP2 320x224 engine, atomic VBlank commit
│   │   ├── sat_audio.c / .h         # Dual-Mode SCSP driver (Streamed ADPCM + Live Synth)
│   │   ├── scsp_drv68k.inc          # Generated by tools/audio/scsp_drv68k.py; 68EC000 stream driver
│   │   ├── slave_ym2612.c / .h      # Slave SH-2 YM2612+PSG synth (deferred until after M2, see 4.2)
│   │   ├── sat_pad.c / .h           # 2-port 3/6-button pad poller, remapping, L+R+Start
│   │   ├── sat_bup.c / .h           # Saturn internal Backup RAM save/load (SOR_COLL_01)
│   │   └── sat_pak.c / .h           # CD / optional 4MB-cart stage & player .PAK loader
│   ├── launcher/                    # LAUNCHER.BIN (1ST_READ.BIN on collection disc)
│   │   ├── main.c
│   │   ├── ui_shelf.c               # 3D clamshell carousel + Edition/Options card
│   │   ├── ui_jukebox.c             # Yuzo Koshiro Sound Room (BGM + SFX player)
│   │   └── ui_gallery.c             # Box/Manual/Flyer VDP2/VDP1 high-color viewer
│   ├── sor2/                        # SOR2.BIN — Standalone native C port (M2, first game)
│   │   ├── sor2_main.c              # Frame loop, stage/player .PAK hooks, pause/return
│   │   ├── sor2_state.h             # Named structs/accessors over 64 KiB g_wram + CORE.PAK
│   │   ├── sor2_render.c            # Direct SAT/scroll/HUD/palette -> sat_video
│   │   ├── sor2_audio.c             # Sound command hook -> Streamed BGM or sor2_snd_*
│   │   └── game/                    # Clean C modules (player, enemies, collision, bosses, scripts, snd)
│   ├── sor1/                        # SOR1.BIN — Standalone native C port (M3)
│   │   └── ...
│   └── sor3/                        # SOR3.BIN — Standalone native C port (M4)
│       └── ...
├── saturn/
│   ├── disc/                        # Collection multi-BIN ISO + Satiator MODE1/2352 builder
│   │   ├── build_collection.sh      # Master build script (gracefully discovers local/inputs/)
│   │   └── Makefile                 # Per-target Yaul builds (launcher, sor1, sor2, sor3)
│   ├── diagnostic/                  # Retained SDK/hardware diagnostics
│   ├── hwcost/                      # Retained hardware timing microbenchmark
│   └── vendor/libsatiator/          # Retained public-domain Satiator SD helper
├── tools/
│   ├── pack/                        # Offline ROM -> Saturn .PAK & .ADP builders
│   │   ├── rom_catalog.py           # Matches local/inputs/* against references/source_inventory.json
│   │   ├── nemesis.py / kosinski.py # Offline Genesis art/map decompressors per game
│   │   ├── pack_sor2.py             # Builds /SOR2/*.PAK (US + optional JP/EU deltas)
│   │   ├── pack_sor1.py             # Builds /SOR1/*.PAK (World US/JP)
│   │   ├── pack_sor3.py             # Builds /SOR3/*.PAK (any of US, JP, EU; each whole)
│   │   ├── render_bgm_streams.py    # ymfm host renderer -> loop-exact 32 kHz 4-bit ADPCM .ADP
│   │   └── pack_gallery.py          # Converts committed + local/art/ PNGs -> RGB1555 .PAK
│   ├── decomp/                      # Static analysis & C-lifting verification helpers
│   │   ├── callgraph.py             # Enumerates candidate code and jump tables; requires dynamic cross-check
│   │   └── verify_coverage.py       # Coverage gate; ownership reconciliation required by INV-001
│   ├── host_ref/                    # Quarantined legacy mdrt + Genesis Plus GX host test harnesses
│   └── disc/                        # iso_to_bin.py, hash_source.py
└── tests/
    ├── unit/                        # Synthetic Python/C unit tests (no ROMs/BIOS required)
    └── parity/                      # Host subroutine & scene equivalence tests (when ROMs present)
```

---

### 2.2 Collection Disc ISO9660 Filesystem Layout
All filenames are uppercase ISO9660 Level 1 (`8.3` compatible) so Yaul's `cdfs` and raw sector directory parsers work identically across emulators, CD-Rs, and Satiator:

```text
/1ST_READ.BIN          # Identical payload to LAUNCHER.BIN (booted by Saturn IP.BIN at 0x06004000)
/LAUNCHER.BIN          # Reload target when returning from any game via L+R+Start
/MANIFEST.BIN          # Binary table of built games, editions, track lists, and gallery items
/SOR1.BIN              # Standalone SoR1 native SH-2 binary (present when SoR1 ROM supplied)
/SOR2.BIN              # Standalone SoR2 native SH-2 binary (present when any SoR2 ROM supplied)
/SOR3.BIN              # Standalone SoR3 native SH-2 binary (present when any SoR3 ROM supplied)
/SOR1/
  CORE.PAK             # Every cartridge byte the other packs do not hold, code included (M3.1c)
  PLAYERS.PAK          # The three characters' art, fits one player slot
  ART.PAK              # All 131 compressed streams, unpacked; fits the stage region, so there are no stage packs
  SFX.PAK              # Pre-decoded 8-bit PCM SFX & voice samples for SCSP RAM
/SOR2/
  CORE_US.PAK          # USA tables (present if streets-of-rage-2-usa.md supplied)
  CORE_JP.PAK          # JP/EU Bare Knuckle II tables (present if JP/EU ROM supplied)
  SFX.PAK              # All local + banked ROM DPCM samples pre-decoded to clean 8-bit PCM
  P_AXEL.PAK, P_BLAZE.PAK, P_MAX.PAK, P_SKATE.PAK
  STG1.PAK .. STG8.PAK        # Current USA stage packs; edition-specific naming is a proposed INV-002/M2.3-region contract
  OBJ1.PAK .. OBJ7.PAK         # Large animated objects' art (VRAM $AA00 sets), loaded per stage section (§3.2)
  MENU.PAK                     # LZ streams the menus unpack, read into the stage region while no stage is loaded (M2.1b)
  ENDING.PAK                   # LZ streams the ending unpacks after Stage 8, read into the stage region once Stage 8's packs are freed (M2.2a, Colin's decision)
  COMMON.PAK                   # Stage cards and HUD art every stage loads, read with each stage's base pack (§3.2)
/SOR3/
  US.PAK, JP.PAK, EU.PAK       # One for each cartridge supplied: all its packs (core, 7 players, places) in one file, each on a sector (M4.1e-packs, D-163)
  US_ALL.PAK, JP_ALL.PAK, EU_ALL.PAK  # The edition's whole data, for late reads of what no open pack has (budget of M4.1e, section 8)
  SFX.PAK, SFX_JP.PAK          # The 44 samples: USA and Europe; Japan
/AUDIO/
  S1_xx.ADP ..             # 32 kHz 4-bit Stereo ADPCM: header sector, loop-head sectors, body from 0x8800 (§4.1);
                           # xx = the low byte of the track's sound request, hex (S2_13 = request $0113)
  S2_xx.ADP ..
  S3_xx.ADP ..
/GALLERY/
  COVERS.PAK           # 3D clamshell sprites (local/art/covers/ override -> assets/launcher/ default)
  GAL_SOR1.PAK .. GAL_SOR3.PAK  # Manual/flyer pages from local/art/gallery/<game>/, only for a game that has any (M1.1)
```

---

## 3. Exact Saturn Memory Map & Multi-Executable Handoff

### 3.1 Multi-Executable Handoff (`0x002FEF00` + `0x002FF000`)
Every executable (`LAUNCHER.BIN`, `SOR1.BIN`, `SOR2.BIN`, `SOR3.BIN`) links as a Yaul program at `IP_1ST_READ_ADDR = 0x06004000` so `crt0` always zeroes `.bss` and initializes hardware cleanly from scratch. The link script is `saturn/disc/sor.x`: the pinned `yaul.x` with one change, `.uncached` placed between `.data` and `.bss`. Under `yaul.x` that section, which holds loaded code (`cpu_cache_purge`), sits after `.bss`, so `objcopy` writes all of `.bss` into the binary as zeros: with the §3.2 regions as `.bss` arrays a game image would be 682,608 bytes, over the 400 KiB cap and the staging area (`M0.2`, Confirmed at link time).

The §3.1 C structure matches the current v1 handoff. The optional region/timing and save-key distinctions are gated by INV-002 before changing this ABI.

Every executable first resets the CD block (`cd_block_init`, drive standby back to its default): the BIOS or an ODE menu leaves its own filters and partitions (EXP-0101). At every boot (cold or a return), `LAUNCHER.BIN` (`1ST_READ.BIN`) scans the root directory via `cdfs`, populates `boot_handoff_t` in uncached Low WRAM (`0x202FEF00`, physical `0x002FEF00`), and installs the small `exec_switch_stub` at `0x002FF000`.

```c
#define BOOT_HANDOFF_MAGIC 0x534A414Du /* "SJAM" */
#define BOOT_HANDOFF_ADDR  0x202FEF00UL /* Cache-through Low WRAM */
#define EXEC_STUB_ADDR     0x002FF000UL /* Top 4 KiB of Low WRAM */

typedef enum {
    EXEC_TARGET_LAUNCHER = 0,
    EXEC_TARGET_SOR1     = 1,
    EXEC_TARGET_SOR2     = 2,
    EXEC_TARGET_SOR3     = 3,
} exec_target_t;

typedef struct {
    uint32_t fad;        /* CD Frame Address (LBA + 150) */
    uint32_t byte_size;  /* Exact executable byte count */
    uint32_t crc32;      /* Expected CRC-32 of the file, copied from MANIFEST.BIN at each launcher boot */
} exec_file_loc_t;

typedef struct {
    uint32_t magic;              /* BOOT_HANDOFF_MAGIC ("SJAM") */
    uint16_t version;            /* 1 */
    uint8_t  target;             /* exec_target_t to boot next */
    uint8_t  edition_id;         /* e.g. ED_SOR2_USA, ED_SOR2_JP, ED_SOR3_JP */
    uint8_t  audio_mode;         /* 0 = Streamed ADPCM (default), 1 = Live Synth */
    uint8_t  sprite_mode;        /* 0 = Smooth Saturn (default), 1 = Original 20/line */
    uint8_t  video_hz;           /* 0 = 60 Hz NTSC (default), 1 = 50 Hz PAL timing */
    uint8_t  pad_profile[2];     /* Per-port: 0 = 6-Btn QoL (default), 1 = Classic 3-Btn */
    uint8_t  btn_map[2][8];      /* Per-port custom Saturn->Action mapping */
    uint8_t  start_stage;        /* 0 = Normal Title boot; 1..8 = Unlocked Stage Select */
    uint8_t  last_shelf_cursor;  /* Restores highlighted box when returning to shelf */
    uint8_t  extram_mb;          /* Detected at boot: 0, 1, or 4 (0x5C -> 4 MiB) */
    uint8_t  reserved[6];
    exec_file_loc_t bins[4];     /* Cached locations for LAUNCHER, SOR1, SOR2, SOR3 */
    uint32_t crc32;              /* CRC-32 over bytes [0 .. offsetof(crc32)-1] */
} boot_handoff_t;
```

**Clean Switch Sequence (`sat_exec_switch(exec_target_t next)`):**
1. **Stage the next image while still running normally.** With interrupts on and Yaul's CD code still available, read `handoff->bins[next]` into the staging area at `0x00250000` (the stage-pack region, 508 KiB; executable images are capped at 400 KiB, and a game's is held to about 345.6 KiB by the `__end` limit, §3.2; so for *SoR1*, *SoR2* and the launcher. *SoR3*'s image alone is staged from `0x00200000` and may have 847,872 B, up to the stream ring, [M4.2a](../research/m4.2a-image.md)) and check its CRC-32 against `handoff->bins[next].crc32`, which the launcher copies from `MANIFEST.BIN` at every launcher boot (the handoff CRC covers it; `boot_handoff_t` is 92 bytes, inside `0x002FEF00`–`0x002FEFFF`). The two directions recover differently:
   - **Launcher → game:** the launcher keeps this region (from `0x00200000`, for *SoR3*) free of anything it needs after this step; the shelf reads its covers again after a failure. On a read or CRC failure, report it and stay on the shelf.
   - **Game → launcher:** staging overwrites the active stage pack, so the game commits first. Flush any dirty `BUP` save data, stop gameplay and mask the display, then stage and CRC-check, up to 3 tries a round. On persistent failure, show a fixed "Cannot load LAUNCHER.BIN — A: retry" screen drawn from the executable's own `.rodata` font (no stage-pack data) and retry on `A`. **Gameplay never resumes once staging has begun.**
2. Mask display (`VDP2 TVMD = 0`), stop VDP1 drawing, flush any dirty `BUP` save data (already done in step 1 for game → launcher).
3. Disable VBlank-out SMPC `INTBACK`, issue `smpc_smc_sndoff_call()`, silence all 32 SCSP slots, and stop Slave SH-2 (`smpc_smc_sshoff_call()`). Stop every SCU DMA level and both SH-2 DMAC channels, so no transfer outlives the program that set it up.
4. Mask all CPU and SCU interrupts (`SR = 0xF0`, `SCU IMS = 0xFFFFFFFF`), restore original BIOS SCU vector table entries unwrapped.
5. Update `handoff->target = next`, recompute `handoff->crc32`, copy `exec_switch_stub` to `0x002FF000`, purge cache, and jump to `0x002FF000`.
6. `exec_switch_stub` (position-fixed SH-2 asm with no High WRAM references and no CD access) sets `R15 = 0x002FEE00`, copies `handoff->bins[next].byte_size` bytes from the staging area (its cache-through address, which the leaving program hands over in `R5`) to `0x26004000`, purges the SH-2 cache (`CCR`), sets `R15 = 0x06004000`, and jumps to `0x06004000`.

The stub does not talk to the CD block. An earlier draft had it read the image over the running program with an inlined register-poll loader; that needs a full CD-block command sequence outside Yaul and leaves no way back after a failed read.

---

### 3.2 Byte-Accurate Stock 2 MiB Memory Map (During Gameplay)

**This map is *SoR1*'s and *SoR2*'s. *SoR3* has its own** ([budget](../research/m4.1e-sor3-budget.md), sections 4 to 6; Modelled; Colin said yes to its plan on 2026-12-27). Its core pack lies in Low WRAM (96 KiB at `0x0026B000`, with the sound driver's tables and effects) with a list of the packs' spans in High WRAM, its players have 214 KiB each and its section 304 KiB from `0x00283000`, whose last 16 KiB are, in play, the buffer for late reads: what no open pack has, the shipping program reads from a file with the edition's whole data (section 8 there). The ring at `0x002CF000` is the music's in `Streamed`; in `Synthesized` it holds the sequence data of all its songs (113,774 B), read by the game or the Sound Room at each switch to that mode. In `Streamed` its white noise lies at `0x7C000` of Sound RAM.
Its program may fill High WRAM up to the `__end` limit, beyond 400 KiB ([budget](../research/m4.1e-sor3-budget.md), section 6). Its image is staged from `0x00200000` (§3.1) and may have 847,872 B; every other image over 400 KiB is refused ([M4.2a](../research/m4.2a-image.md)).

**Budgets measured (`M2.1a`, 2026-12-03, Host; [census record](../research/m2.1a-sor2-size-census.md)).** These figures are for *SoR2* USA; *SoR1* and *SoR3* are measured by their own packers (`M3.1`, `M4.1`).
- **Player packs, 160 KiB each: confirmed.** Largest `P_MAX.PAK` 153.6 KiB (159.0 KiB counting every byte of its art range); Axel 123.2, Blaze 118.2, Skate 78.6 KiB. VDP1 4bpp patterns take the Genesis tile bytes unchanged: in 519,284 measured frames no two pieces of a frame shared a tile.
- **Stage region, 508 KiB: supported after one revision.** A stage pack holding all of its stage's art needs up to 566.6 KiB (Stage 8, which shows six of the seven large animated objects). The objects' art therefore lives in seven shared object packs (`OBJ1`–`OBJ7.PAK`, 58–109 KiB each) that `sat_pak` loads when a section (`$FC44`) that shows them starts, reading the next section's ahead; the stage base pack (`STG<n>.PAK`: LZ tiles, block maps, enemy sheets, the stage's own data) stays for the whole stage. `COMMON.PAK` (127.0 KiB: stage cards and HUD, which every stage unpacks at its start) is read with the base pack and counted resident for the whole stage, although only the stage start needs it. Largest need: 412.4 KiB (Stage 8: 77.0 KiB base + 127.0 KiB `COMMON.PAK` + the two consecutive object-showing sections whose packs take the most, 208.4 KiB). Holding three sections' packs would need 502.5 KiB, 5.5 KiB under the region, so `sat_pak` frees the current section's packs before it reads past the next one. The section-to-object mapping comes from one-player routes; `M2.2a`'s two-player routes re-measure it. The CD time of a section load on stock RAM is not yet measured (`M2.3`).
- **Historical `M2.1a` CORE census against 416 KiB: confirmed for that input/method. Current SoR2 allocation is 328 KiB (D-117; 352 KiB until the M2.3-audio High WRAM plan, which also left the unused Z80 program out of CORE), enforced by `sor_game_mem.h` and `pack_sor2.py`; new native sound/edition data must fit it or trigger a measured revision.** Lower bound 103.6 KiB (route-time data reads), upper bound 292.7 KiB (everything not code, graphics, sound or fill). A conservative upper bound of 402.6 KiB adds the sound driver's sequence data (59.6 KiB, which `Synthesized` mode needs resident), graphics DMA'd from outside the art tables and LZ streams, graphics bytes also read as data and the estimated art blocks; it fits with 13.4 KiB to spare. `M2.2a` still checks the whole-game data-read set against the array; because `g_core_pak` is a linked array (below), a revision is a one-constant change.

#### High WRAM (`0x06000000` – `0x060FFFFF` = 1,024 KiB)
The pinned Yaul 1.0.0 `ldscripts/yaul.x` links the program at `0x06004000` and ends it at `__end` (`.bss` plus `.uncached`). libyaul's `__mm_init` gives everything from `__end` to `0x06100000` to its `malloc` pool, and keeps its own 40 KiB private pool inside `.bss`. So `g_wram`, `g_core_pak`, the fiber stack and the scratch area are **statically allocated `.bss` arrays** of the sizes below (32-byte aligned); their addresses come from the link map, never from constants, and the heap cannot overlap them. The addresses shown are the expected layout when the executable uses its full 400 KiB. That 400 KiB is the loaded image **plus** the program's own `.bss` outside the four regions (libyaul's private pool and other data: 55,680 B in the `M0.2` stubs). The `__end` `ASSERT` is the limit that binds: with that `.bss`, a game's loaded image can be at most 353,920 B (345.6 KiB). The separate 400 KiB cap on the image alone keeps it inside the staging area, and a game cannot reach it first. The top of the code estimate below (75 + 30 + 250 KiB of image, plus that `.bss`) is about 9 KiB over the limit; `M2` re-measures it as code lands.

| Address Range | Size | Owner & Contents |
| --- | ---: | --- |
| `0x06000000` – `0x06000BFF` | 3 KiB | Saturn BIOS vectors & system workspace (Yaul `boot` region) |
| `0x06000C00` – `0x06001FFF` | 5 KiB | Slave SH-2 stack (top `0x06002000`, Yaul `slave_stack`) |
| `0x06002000` – `0x06003FFF` | 8 KiB | Master SH-2 stack (top `0x06004000`; `0x5A` watermarked) |
| `0x06004000` – `0x06067FFF` | 400 KiB | Native SH-2 executable `.text` + `.rodata` + `.data` + its own `.bss` (`libyaul` ~75 KiB plus its 40 KiB private pool + `libsor_saturn` ~30 KiB + complete decompiled game C ~120–250 KiB) |
| `0x06068000` – `0x06077FFF` | 64 KiB | **`g_wram[65536]`** (`.bss`, 32-byte aligned; mirrors original Genesis `$FF0000`–`$FFFFFF` entity/game state at 1:1 offsets) |
| `0x06078000` – `0x060DFFFF` | 416 KiB; *SoR2* 328 KiB | **`g_core_pak`** (`.bss`; `CORE_*.PAK` loaded once at game boot: read-only move tables, hitboxes, frame descriptors, AI tables, edition strings). *SoR2*'s pack is 333,824 B in sectors (US and JP/EU) without the Z80 program, so its array is 328 KiB (M2.3-audio; 352 KiB in `M2.2c`); `pack_sor2.py` reads the size from `sor_game_mem.h` and fails a larger pack |
| `0x060E0000` – `0x060E0FFF` | 4 KiB | Game-logic fiber stack for `sor_yield_frame()` (`.bss`; `0x5A` watermarked, §5.1) |
| `0x060E1000` – `0x060F7FFF` | 92 KiB; *SoR2* 32 B | VDP1 sprite command builder scratch, VDP2 map/CRAM VBlank queues, double-buffered scroll staging (`.bss`). *SoR2*'s renderer keeps its own arrays (`s_vram` 64 KiB, `s_cmdts` 16 KiB, `s_pend` 3 KiB), so its scratch area is 32 B (`M2.2c`) |
| `0x060F8000` – `0x060FFFFF` | ≥ 32 KiB | libyaul `malloc` pool (`__end` … `0x06100000`). The pool's first 3,188 B are libyaul's TLSF control block, so at the limit 29,580 B can be allocated, less block headers. `sat_heap.c` measures high-water from `__end`, so the control block counts as use. A link-time `ASSERT` (`saturn/disc/footprint.x`) fails the build if `__end > 0x060F8000` or the loaded image (to the end of `.uncached`) exceeds 400 KiB (`SOR3.BIN`: 847,872 B); `build_collection.sh` also checks each BIN's size. `M0.2` measured: stub games `__end` `0x060AAA40` with every region array, BIN 37,056 B; heap high-water 0 B (nothing allocates from the user pool yet; re-measured as code lands). |

**Measured for *SoR2* (`M2.2c` High WRAM study, [record](../research/m2.2c-high-wram-fit.md)).** The addresses above are the `M0` plan; the linker places the arrays. In the `M2.2b` gate route image the largest other `.bss` arrays are the probe's logs (69,640 B: `s_ring` 40 KiB, `s_load`, `s_v1`, `s_heavy`), the renderer's (`s_vram` 64 KiB, `s_cmdts` 16,480 B, `s_pend` 3,072 B) and libyaul's private pool (40 KiB) and pads (7,392 B). With 416 KiB `g_core_pak` and 92 KiB scratch, `__end` was 8,624 B under `0x060F8000`; with 352 KiB and 32 B it is 168,368 B under, against a modelled 94–145 KB for the rest of the game's code. Each `M2.2c` merge records the gate image's `__end`.

#### Low WRAM (`0x00200000` – `0x002FFFFF` = 1,024 KiB)
| Address Range | Size | Owner & Contents |
| --- | ---: | --- |
| `0x00200000` – `0x0024FFFF` | 320 KiB | **Active Player 1 & Player 2 Packs** (`P1.PAK` @ `+0x00000`, `P2.PAK` @ `+0x28000`, 160 KiB each: pre-converted VDP1 4bpp sprite tiles for every animation frame of the active characters) |
| `0x00250000` – `0x002CEFFF` | 508 KiB | **Active Stage Pack + section object packs** (`STG<n>.PAK` for the whole stage: LZ-unpacked VDP2 tiles, block-map chunks, enemy VDP1 4bpp sheets, palettes, spawn/camera scripts, ≤ 130.0 KiB as built; `COMMON.PAK`, 128.0 KiB; then the `OBJ<k>.PAK` sets the current and next object-showing section show, loaded at each section change; ≤ 412.0 KiB in all; figures as read in whole sectors, `M2.1b` packer) |
| `0x002CF000` – `0x002EEFFF` | 128 KiB | **CD ADPCM Stream Prefetch Ring** (64 whole sectors, ~4.1 seconds of 32 kHz stereo ADPCM ahead of the Sound RAM FIFO, so minor CD seeks never underrun BGM). *SoR3* in `Synthesized`: its songs' sequence data (planned) |
| `0x002EF000` – `0x002F4FFF` | 24 KiB | BIOS Backup RAM library area (16 KiB) + work area (8 KiB) for `sat_bup.c` (§6.3; sizes are a *Lead*) |
| `0x002F5000` – `0x002FDFFF` | 36 KiB | Temporary load / decompression scratch |
| `0x002FE000` – `0x002FFFFF` | 8 KiB | `sat_diag_t` gate evidence block (`0x002FE000`, 412 B as of `M2.1b`) + the switch stub's stack (top `0x002FEE00`; the stub pushes nothing) + persistent `boot_handoff_t` (`0x002FEF00`, 92 B) + `exec_switch_stub` (`0x002FF000`) |

#### Optional 4 MiB Extended RAM Cartridge (`0x02400000` – `0x027FFFFF` = 4,096 KiB)
- Probed at boot (`*(volatile uint8_t *)0x24FFFFFF == 0x5C`, initialized via Yaul `dram_cart_init()`).
- **Never required; planned in `M2.3-load`, not implemented by current `sat_pak_init()`.** When `extram_mb == 4`, the game cache will preload **all** playable character `P_*.PAK` files (*SoR2*: 478.0 KiB), **all 8 stages'** `STG*.PAK` files (702.0 KiB), `COMMON.PAK` (128.0 KiB), `MENU.PAK` (90.0 KiB), `ENDING.PAK` (72.0 KiB) and the `OBJ*.PAK` files (566.0 KiB), 2,036.0 KiB in all (as read in whole sectors; layout regenerated with the `M2.2a` routes), into `0x02400000`–`0x027FFFFF` during initial game boot (a single ~8–10s load with progress bar, or backgrounded per stage), reducing inter-stage transitions, section object loads and mid-stage Player 2 join-ins to instantaneous memory copies (`0 ms` CD seek).

#### VDP1 (`512 KiB`), VDP2 (`512 KiB` + `4 KiB` CRAM), and SCSP (`512 KiB` Sound RAM)
- **VDP1 VRAM (`0x25C00000`, 512 KiB):**
  - `0x00000` – `0x01FFF` (`8 KiB`): Command list (`<= 256` 32-byte commands; normal/scaled sprites).
  - `0x02000` – `0x1FFFF` (`120 KiB`): Resident common sprites (HUD digits/portraits, hit sparks, weapons, pickups).
  - `0x20000` – `0x5FFFF` (`256 KiB`): Double-buffered dynamic character/enemy pattern stores (`Bank 0` @ `0x20000`, `Bank 1` @ `0x40000`, 128 KiB each — flips in lockstep with the VDP1 command list so character pose DMA never races the rasterizer, `EXP-0064`).
  - `0x60000` – `0x7FFFF` (`128 KiB`): Genuinely static stage-prop sprites uploaded once at stage load.
- **VDP2 VRAM (`0x25E00000`, 512 KiB) & CRAM (`0x25F00000`, 4 KiB):**
  - Display mode: `320×224` (`H40` 1:1 pixel match, `26.87 MHz` dot clock, non-interlaced, `3,507 FRT/128` ticks/frame).
  - `NBG0` (Plane A): 4bpp characters in Bank `B0`, 2-word PNDs in Bank `A0` (double-buffered map pages), **per-character priority bit enabled** (low=2, high=3) + HBlank line-scroll + vertical cell-scroll (`EXP-0083`, `EXP-0099`).
  - `NBG1` (Plane B): 4bpp characters in Bank `B1`, 2-word PNDs in Bank `A1`, **per-character priority bit enabled** (low=2, high=3) + HBlank line-scroll + vertical cell-scroll.
  - Priority scheme (`D-074`): per-character special priority replaces only the lowest bit of a layer's priority, so a low/high pair is always `2n`/`2n+1`. Both planes use 2/3, low sprites use 2 and high sprites 3. At equal priority VDP2 draws sprites over `NBG0` over `NBG1`, which gives the Mega Drive order. The retained pre-pivot renderer had per-character priority on `NBG1` only. The current native renderer (`src/sor2/render/sor2_rnd.h`) already uses both planes, NBG2/NBG3 window composition and high sprites at priority 4. That measured implementation is the starting point for `M2.3-video`; validate ordering by paired pictures instead of imposing this simplified register sketch.
  - `NBG2` (Window / HUD layer, used by *SoR1* top 4 rows and *SoR2* top 5 rows; disabled in *SoR3* which draws HUD via sprites/planes): fixed zero-scroll overlay at priority 4.
  - CRAM: 4 Genesis 16-color palettes (`64` colors) mapped to RGB1555 via exact `k_3to5` ramp in slots `0..63`, plus dedicated launcher/HUD palettes in `64..255`.
- **SCSP Sound RAM (`0x25A00000`, 512 KiB) — one layout per audio mode.** Only `0x00000`–`0x00FFF` (68EC000 vectors, program origin `0x0400`, command/status mailbox with control at `0x0F00`) is common to both modes. **Any mode change** (game boot, Sound Room `Y` toggle) is a full sound reset: the rule-6 `SNDOFF` → DSP `MPRO` clear → upload that mode's 68EC000 program → `SNDON` handshake (`0x5351`), then the SH-2 reloads that mode's regions. Nothing carries over between modes. Each region has one writer: the SH-2 writes the SFX bank (at load), `loop_head` (at track start) and the stream ring (indices in the mailbox); the 68EC000 writes the PCM output ring and status words.
- **`Streamed` layout** (program `scsp_drv68k`; slots: BGM `0–1`, SFX `2–27`, PSG `28–31`):
  - `0x00000` – `0x07FFF` (`32 KiB`): 68EC000 vectors (`0x0000`), `scsp_drv68k` binary (`0x0400`, its stack below `0x0F00`), command/status mailbox (`0x0F00`), PSG waves (`0x1000`), the left PCM ring (`0x2000`, 4,096 16-bit samples) and its guard sample (`0x4000`), the right ring (`0x4100`) and its guard (`0x6100`), and the decode table (`0x6200`–`0x783F`). Slots `0`/`1` play the rings at 31,998 Hz (OCT −1, FNS 462) and interpolate: at a ring's last sample they blend toward the sample at `LEA`, so each guard holds its ring's sample 0 (`M0.3`, D-094). Exact layout: `src/common/sat_audio_layout.h`.
  - `0x08000` – `0x5FFFF` (`352 KiB`; 256 KiB until `M2.1b`, which measured *SoR2*'s samples at 280,526 B): Resident pre-decoded 8-bit linear PCM SFX & voice bank (`SFX.PAK` loaded once at game boot — eliminates runtime DPCM decoding bugs and ROM bank-window stalls!).
  - `0x60000` – `0x77FFF` (`96 KiB`; `0x48000`–`0x5FFFF` until `M2.1b`): **Gapless BGM Stream Buffers**:
    - `0x60000` – `0x67FFF` (`32 KiB`): **Pinned `loop_head` ADPCM/PCM cache** (holds the first ~1.0 s of audio starting at `loop_start_sample` for the active BGM track).
    - `0x68000` – `0x77FFF` (`64 KiB`): Active streaming ADPCM input FIFO refilled by Master SH-2 from `0x002CF000` (the body bytes in playback order; write and read indices in the mailbox) and decoded to stereo 16-bit PCM on SCSP Slots `0` (Left) and `1` (Right) by the 11.3 MHz 68EC000.
  - `0x78000` – `0x7FFFF` (`32 KiB`): Unused in this mode.
- **`Synthesized` layout** (`M2` backend: the retained `src/audio/ym_scsp.c` layout verbatim, with its own 68EC000 register sequencer `scsp_seq68k`; slots: FM `0–23`, DAC `24`, PSG `25–28`, clock `29`). Game SFX play through the driver's own FM/PSG/DAC channels, so `SFX.PAK` is not loaded:
  - `0x01000` – `0x10FFF`: sine, square and periodic-noise waves (`0x1000`, `0x1800`, `0x1900`) and the SN76489 white-noise sequence (`0x3000`).
  - `0x11000` register-event queue, `0x13000` DAC queue, `0x14000` DAC mirror, `0x16000` DAC ring.
  - `0x20000` – `0x5FFFF` (`256 KiB`): banked DAC sample cache (8 × 32 KiB).
  - The deferred Slave SH-2 synth (§4.2) needs its own layout before it can ship.

---

## 4. Dual-Mode Audio Specification (Option C)

### 4.1 Mode 0: Gapless Streamed Reference Audio (Default)
1. **Build-Time Rendering (`tools/pack/render_bgm_streams.py`):**
   - Uses the host `ymfm` + game sound driver harness against the user's verified ROM in `local/inputs/` (as built in `M0.3`): the host reference (`run_mdrt -DMDRT_SOUND_LOG`) runs a route that pauses the game (for *SoR2*, pausing Stage 1 silences the music and stops sound requests), injects the track's sound request, and logs the register writes; the loop is the shortest period after which every frame's YM2612/PSG writes repeat to the end of the run (the exact rule), unless the note-on sequence (YM2612 key-ons with their frequency registers, PSG volume latches) repeats with a shorter period, its notes on the same frames each pass: then the track loops on that musical period, from the first pass as long as the next (`M2.1b`, Colin's decision; the exact periods were whole numbers of such passes, up to 28, and only per-frame effects such as modulation phase differed; notes match with their pitch, so `$0117`, which retunes one FM channel each pass, loops when the pitch comes round, after 25 passes, 1,121.4 s, Colin's decision at the `M2.1b` review); `tools/audio/render_stream.cpp` renders it with ymfm.
   - For each BGM track ID in a curated per-game track table (`tools/pack/bgm_tables.json` specifying track command ID, loop-detection rule / exact loop sample timestamps, and Sound Room title/composer metadata):
     - Steps the driver at exact 53,267 Hz YM2612 + PSG + DAC rate, resamples cleanly to **32,000 Hz stereo** (within 0.5 ppm, chosen so the loop is a whole number of samples), and renders the intro plus **two** loop iterations. The stream body is **`[0 .. loop_end_sample]`** (`1× intro + 1× single loop cycle`, typically 35–75 seconds per track).
     - The `loop_head` block is cut from the start of the **second** iteration, so it carries the tails of notes still sounding at the loop end. A head cut from the first iteration would drop those tails at every wrap. After `loop_head` the stream rejoins the first iteration at `loop_start + loop_head_bytes` (a body sector boundary, see below); the build compares the two iterations at that splice and fails the track (or bakes a short crossfade into the end of `loop_head`) when they differ by more than the ADPCM noise floor.
     - Encodes stereo 4-bit IMA ADPCM (`AUDIO/<game>_<id>.ADP`). Each stereo sample is one byte (two nibbles) with no per-block headers, so body byte `n` is sample `n`; decoder state is reset only at the two splices in `loop_state`. Every part starts on a 2,048-byte CD sector:
       - **Sector 0 (`0x0000`–`0x07FF`):** the 64-byte `sor_adp_header_t`, zero-padded: `magic = "SADP"`, `sample_rate = 32000`, `total_samples`, `loop_start_sample`, `loop_end_sample`, `loop_flag` (`1` = looping BGM, `0` = one-shot jingle like Stage Clear / Game Over), `loop_head_bytes`, `rejoin_sector`, and `loop_state` (the IMA predictor and step index per channel at the start of `loop_head` and at the rejoin point, so the decoder resets its state at each splice instead of carrying the state it had at `loop_end`).
       - **Sectors 1–16 (`0x0800`–`0x87FF`):** the **pre-extracted `loop_head` block**, zero-padded. `loop_head_bytes = 32,768 − (loop_start_sample mod 2,048)`, so the rejoin point `loop_start_sample + loop_head_bytes` falls on a body sector boundary (`rejoin_sector`).
       - **Sector 17 on (`0x8800`–):** the stream body from sample `0`.
2. **Zero-Gap Runtime Playback:**
   - When game code issues `sat_audio_play_bgm(track_id)`:
     - Master SH-2 reads sectors 0–16, keeps the header in SH-2 memory, copies only `loop_head_bytes` into SCSP RAM `0x60000` (never past `0x67FFF`), and primes `32 KiB` of initial stream sectors into `0x002CF000` / `0x68000` (`PRIME_BYTES`, `sat_audio.c`).
     - The 68EC000 decodes stereo ADPCM into SCSP Slots `0` & `1` (`PAN = full L / full R`).
     - The exact instant sample playback reaches `loop_end_sample`, the 68EC000 **switches to the already-resident `loop_head` at `0x60000` without waiting for a CD seek** and raises `need_loop_seek = 1` in the mailbox.
     - Master SH-2 has **at least ~960 milliseconds** (`loop_head_bytes` ≥ 30,721 bytes at 32 kHz stereo; up to ~1,024 ms) to seek the CD-block to `rejoin_sector` and refill `0x002CF000`. In Mednafen every wrap and rejoin meets the §8 seamless criterion (`M0.3`); a physical CD and a Satiator are not yet measured.
3. **Live Sound Effects & Voices (`Streamed` mode: Slots `2`–`27` PCM, `28`–`31` PSG):**
   - All punch, hit, weapon, crowd, menu, and voice cries (`SFX.PAK`) sit pre-decoded in SCSP RAM `0x08000`–`0x5FFFF` on Slots `2–27`, plus synthesized PSG square/noise channels (`Slots 28–31`) for crisp retro menu/hit sweeps. In `Synthesized` mode SFX come from the game driver's own channels (§3.2). Priority and voice-ducking rules (such as *SoR2*'s voice priority flag equivalent to `$A01FF6`, `EXP-0061`) are handled natively in `sat_audio.c` / `scsp_drv68k`.
4. **68EC000 Decode Budget (measure first in `M0.3`):**
   - 88,200 ADPCM samples a second on an 11.29 MHz 68EC000 leaves 128 cycles per sample for the decode, the ring writes and the mailbox. **Measured (`M0.3`, Saturn emulator):** the table-driven decoder takes 204.5 cycles per stereo sample in Mednafen (`-ss.dbg_cem full`; the first version took 274), 79.9% of the CPU at 44.1 kHz against a 75% limit set before measuring. **Streams are 32 kHz**, where it takes 58.0%. The host 68000 core counts 144 cycles for the same loop; Mednafen charges about 1.4 times that, probably for Sound RAM wait states, and the console is not yet measured ([known unknowns](known_unknowns.md)).
5. **One CD Head:**
   - BGM streaming and pack loads share the drive, and the 128 KiB prefetch ring covers about 4.1 s (plus ~1.5 s in the Sound RAM FIFO). On stock RAM a mid-stage Player 2 join reads a 160 KiB player pack while the BGM streams. `M2.3` tests that join for underruns on a CD-timed Mednafen run.

### 4.2 Mode 1: Live Synthesized Audio (Selectable Toggle)
- Selectable on the `LAUNCHER.BIN` launch card (`Audio: Streamed / Synthesized`) and inside the Sound Room Jukebox (allowing instant A/B listening!).
- **Sequencer side:**
  - *SoR1* & *SoR2*: Execute the decompiled C sound sequencer (the retained SoR2 driver was verified in the pre-pivot `EXP-0049`/`0061`, but still needs native adaptation and current acceptance in `M2.3-audio`; SoR1 needs its own driver work) once per 60 Hz frame on Master SH-2 (historical cost estimate ~150–250 ticks/frame; remeasure inside complete native gameplay), emitting timestamped YM2612/PSG/DAC events into a lock-free mailbox.
  - *SoR3*: The 68000 driver at `$1A8000` in C, as for the other two games; the Z80 only copies FM writes and plays banked samples (`D-062`, corrected). 8.0 to 9.4 KB of C (Modelled, `M4.1d-sound`).
- **Synthesis side:**
  - **`M2` backend:** the existing SCSP hardware FM translator (`src/audio/ym_scsp.c` + its 68EC000 sequencer `scsp_seq68k`), on the `Synthesized` Sound RAM layout and slots in §3.2. It needs no Slave SH-2, so the master runs at full speed in both audio modes. Selecting it is a full sound reset (§3.2).
  - **Deferred until after `M2`:** `slave_ym2612.c`, a fixed-point **26,633 Hz** (`53,267 / 2`) YM2612 + PSG core on the Slave SH-2 writing stereo bursts to a Sound RAM ring (`~444` stereo samples/frame) in a layout of its own. Two recorded facts are its entry conditions. Two-way cache mode leaves 2 KiB of cache (`D-077`), so the earlier claim of a `<3.8 KiB` loop locked in cache with 2 KiB of on-chip RAM does not hold as written. And a running slave cost the master about 13% of Stage 1 step time on the console (`D-075`).
  - Whichever backend ships, every 60 fps gate is also run in `Synthesized` mode.

---

## 5. Clean-Room C Decompilation & Game Porting Architecture

### 5.1 Preserving 100% Gameplay Fidelity Without Emulation
Why do fan engine rewrites feel "off," while our old emulator port felt "slow"?
- Fan rewrites guess at entity state machines, hitbox math, and frame timers.
- Our old port ran an actual 68000 emulator on Saturn.
- **The *Sonic Jam* sweet spot:** Keep the original game's **exact data structures in `g_wram[65536]`** and **exact read-only data tables from the ROM (`CORE.PAK`)**, and translate **100% of the 68000 subroutines into clean, idiomatic C functions**!

Concretely, for every game (`sor2`, `sor1`, `sor3`):
1. **Clean C Function Signatures (No `m68k_t`):**
   - Replace `uint32_t sor2_00b4cc_player(m68k_t *cpu)` with readable, direct C functions operating on a lightweight `sor2_ctx_t` (or direct globals `g_wram` + `g_core` + typed struct pointers `sor2_obj_t *obj`):
     ```c
     void sor2_player_update(sor2_obj_t *player, sor2_obj_t *partner, uint16_t buttons);
     ```
   - Delete **all** `nat_set_ccr`, `cycles += ...`, `nat_decline`, `nat_rest`, `SOR2_FORCE`, and scratch-register reconstruction code when refactoring `tools/host_ref/sor2_lifted_seed/sor2/*.c` into `src/sor2/game/`. Only values actually read by callers become C parameters, struct fields, or return values!
2. **Frame-Wait Synchronization Replaces Mid-Code Interrupt Preemption:**
   - All three *Streets of Rage* titles are structured around an explicit VBlank frame-wait call (`$001A4E`/`$001A6C` in *SoR2*, `$0011B8` in *SoR3*, and VBlank flag spin in *SoR1*) — including multi-frame scripted sequences, hit-stop pauses, and fade loops!
   - Instead of spinning on a RAM byte waiting for a hardware 68000 interrupt, every call to `wait_next_frame()` invokes **one clean C coroutine/state-step yield (`sor_wait_vblank()`)** (implemented either via top-level state machine or a cooperative fiber with its own 4 KiB stack for scripted cutscenes/menus, running the game's VBlank housekeeping function `sorN_vblank_tick()` once, presenting to `sat_video_commit()`, polling `sat_pad_poll()`, and resuming cleanly on the next 60 Hz tick!).
   - **Why a tiny cooperative fiber (`sor_yield_frame()`) for `wait_next_frame()` is magic:** In 68000 games, title/intro/cutscene/continue routines often call `JSR WaitVBlank` nested 3 calls deep inside a loop! With a single 4 KiB game-logic stack switching to the main loop at `sor_yield_frame()`, nested cutscene/menu loops translate **1:1 into clean structured C `while` loops calling `sor_yield_frame()`** with **zero `nat_rest` complexity** and **zero mid-instruction interrupt emulation**!
   - **Fiber implementation:** `setjmp`/`longjmp` cannot resume a frame that has been left, so `sor_yield_frame()` is a real context switch (`src/common/sor_fiber.S`: saves `r8`–`r15`, `PR`, `GBR`, `MACH`/`MACL` and swaps stacks) onto the linker-allocated 4 KiB `g_fiber_stack` (no hard-coded High WRAM address). The host parity build needs a twin of the same switch for arm64 and x86-64 so `tests/parity/` runs the same C.
3. **Eliminating Runtime Tile Decompression and Raw ROM Residency:**
   - Whenever the original game loads a stage or spawns an object (` DMA from ROM $08xxxx -> VRAM $3000` or LZ/Nemesis decompress to `$FFA900` -> VRAM):
     - In our offline packer (`tools/pack/pack_sorN.py`), every ROM compressed art block and sprite DMA source offset is cataloged into a fast sorted lookup table `(rom_offset -> pak_asset_id)`.
     - At runtime, `sor2_load_tiles(rom_offset, vram_slot)` looks up `pak_asset_id` through the indexed pack lookup (the current SoR2 path uses a page directory; instruction cost is measured, not assumed) and either points the VDP1 sprite emitter directly at the pre-unpacked 4bpp pixels in `P1.PAK` / `STG<n>.PAK` or issues a hardware SCU DMA to VDP1/VDP2 VRAM!
   - Current native `sor2_rnd` retains a 64 KiB graphics-data shadow to detect changed tiles/maps; it is not a cycle-timed Genesis VDP emulator. Extend its event-driven output in `M2.3-video`.
   - Result: **Zero runtime LZ/Nemesis CPU stalls (`$0030C0` disappears completely from gameplay cost)** and **zero 2–3 MiB raw ROM resident in RAM**!

### 5.2 Static 100% Coverage & Host Equivalence Verification
Before any game (`M2`, `M3`, `M4`) boots for full-campaign sign-off:
1. **`tools/decomp/callgraph.py`:** Parses the retail ROM's vectors, `BSR`/`JSR`/`BRA`/`Bcc` targets, and every jump table (using public disassembly symbol/table maps from `gsaurus/sor-disassemblies` and `Dandaman955/Streets-of-Rage-1-Disassembly-Redux` as read-only leads, verified directly against the user's ROM bytes). Outputs `build/<game>_manifest.json` listing every reachable subroutine `[start_pc, end_pc, callers, jump_tables]`.
2. **`tools/decomp/verify_coverage.py`:** Verifies that **100.0% of subroutines** in `<game>_manifest.json` map to an implemented C function in `src/<game>/game/` (or an explicit hardware-replaced stub such as `wait_vblank`, `vdp_dma_request`, or `sound_cmd`). **Required final gate: fail if reachable entries remain unimplemented.** The current checker is a tag counter, not proof of semantic coverage: INV-001/M2.2c-coverage must reconcile shared inner entries, invalid scan candidates and hardware boundaries with implemented owner symbols, dynamic targets and parity. `sor2_outside_slice` never earns coverage credit. M2.2c closes gameplay; native sound and edition closure complete the full-title gate in M2.3-verify.
3. **Dynamic Cross-Check:** `tools/host_ref/` records every PC executed over the whole-game two-player routes. Any executed routine missing from `<game>_manifest.json` fails the gate, because it shows the static enumeration missed an indirect target. The same run records every ROM address read as data (the ROM-read record kind added for M2.1a/M2.2a to the `MDRT_TRACE_HOOK` access log), which defines what `CORE_*.PAK` must hold.
4. **Host Subroutine & Scene Equivalence (`tests/parity/`):** Compiles `src/<game>/game/*.c` natively on macOS (`clang -O2 -fsanitize=address,undefined`) and runs captured real-game call states + multi-thousand-frame 2-player combat sequences against `tools/host_ref/`, verifying identical entity positions, HP, score, RNG progression, spawn order, and hitbox outcomes.
   - **Two-player input script.** Every route, parity run and unattended Saturn gate is driven by one per-tick two-port script: lines of `<ticks>:<p1>/<p2>`, buttons from `SABCXYZMUDLR` or `-`; a line with no `/` leaves P2 idle, so the existing `tools/genesis/step_core.c` spans stay valid. The same file feeds the `M0.2` Saturn scripted-pad hook (injected at Saturn-button level under the `Classic` 1:1 profile), `run_mdrt` (both ports, per logic tick) and `step_core.c` (both ports, per video frame, for picture checks only). Both readers were fixed and the P2 join/idle negative case passed in M2.2a; preserve that two-port contract.
   - **Use the established reference tick model.** The retail game drops logic frames while its VBlank handler keeps running; the native build removes incidental compute slowdown but retains the accepted D-107/D-110 data-rule ticks. Run the established `mdrt --lag-free --timing exact` reference and compare per logic tick, with inputs fed per tick. Preserve its accepted D-107/D-110 display-on DMA lost ticks; “lag-free” does not authorize removing state-significant source ticks. Genesis Plus GX at retail speed is used for picture and pad-to-picture checks, not for tick-indexed state equality.

**Historical enumeration scale (2026-12-04, Host, Confirmed; `M2.2a`; current lifting state is in TASKS).** `tools/decomp/callgraph.py` finds 2,232 routine entries (30,381 instructions, 121,726 B of code) in *SoR2* USA; the twelve `M2.2a` routes execute 25,452 of the instructions and every one is in the manifest. Many entries are extra entry points into shared code (object state handlers). Against them, 49 lifted routine files plus the sound sequencer exist in `tools/host_ref/sor2_lifted_seed/`, so `M2.2` is the largest task in the project. ([record](../research/m2.2a-sor2-enumeration.md); the 2026-12-03 opcode scan's 371 direct targets was a lower bound.)

---

## 6. Regional Editions, QoL Features & Backup RAM (`BUP`)

### 6.1 Graceful Multi-Edition Matrix
`tools/pack/rom_catalog.py` scans `local/inputs/` (both loose `.md`/`.gen`/`.bin` and `.zip` archives) by SHA-256 against [source_inventory.json](../references/source_inventory.json):

| Game | Edition ID | Source ROM SHA-256 (`source_inventory.json`) | How Differences Work |
| --- | --- | --- | --- |
| **Streets of Rage** | `SOR1_USA`<br>`SOR1_JP` (*Bare Knuckle*) | `dd44f12044...da95c0` (*World*, 512 KiB) | Single ROM + binary (`SOR1.BIN`); `edition_id` sets region byte (`0xA0` USA English vs `0x20` Japan Japanese title & intro narration). |
| **Streets of Rage 2** | `SOR2_USA`<br>`SOR2_JPEU` (*Bare Knuckle II* / EU) | `4a314edbfe...369b1` (*USA*, 2 MiB)<br>`edeb8a10ab...b59dc` (*JP/EU*, 2 MiB) | Shared `SOR2.BIN` engine; `edition_id` selects `CORE_US.PAK` vs `CORE_JP.PAK` + uncensored art/title/Mr. X cigar/names & region bit (`USA` vs `JP` vs `EU` at 60 Hz default). |
| **Streets of Rage 3** | `SOR3_USA`<br>`SOR3_JP` (*Bare Knuckle III*)<br>`SOR3_EU` | `c29f54a1...aed7b` (*USA*, 3 MiB)<br>`70d40c55c4...1cd60` (*JP*, 3 MiB)<br>`e9ab569b11...7a82` (*EU*, 3 MiB) | Shared `SOR3.BIN` engine + branch-aware edition flags + per-edition `CORE_*.PAK` / stage & character packs (preserving *BK3*'s distinct enemy HP/damage tables, Japanese cutscenes, palettes, Ash miniboss, and costumes vs Western rearrangements). |

- **Graceful Partial Builds:** If only the 3 USA/World ROMs are in `local/inputs/`, `build_collection.sh` succeeds cleanly, marks `SOR1_USA`, `SOR1_JP`, `SOR2_USA`, and `SOR3_USA` active in `MANIFEST.BIN`, and hides or badges unavailable regional editions on the launcher card rather than failing!
- **Edition/timing contract gate (`INV-002`):** Current catalog/save/handoff has seven IDs including a combined `SOR2_JPEU`, no separate `SOR2_EU`. The table above describes required content, not proof of runtime support. Settle how Japan/Europe locale, shared or separate progress and optional 50 Hz pacing/output/audio are encoded before M1.2/M2.3-user/region changes. Default 60 Hz and the requested optional timing mode remain requirements.
- **Timing per edition (Q-002 (d), Colin 2026-12-10):** output is always the console's own standard (NTSC 60 Hz, `320×224`, on NTSC Saturns; the Saturn cannot select PAL video). A `Timing: 60 Hz / 50 Hz` toggle on the edition card sets game-tick pacing: 50 ticks/s repeats one display frame in six and sets the version byte's PAL bit. It defaults to 50 for `SOR3_EU`, whose speeds are tuned for 50 Hz (INV-002), and to 60 for every other edition, `SOR2_EU` included.

### 6.2 Quality-of-Life & Control Profiles
1. **Video / Sprite Mode (`Smooth` [default] vs `Original`):**
   - `Smooth`: Emits up to 128 hardware VDP1 sprites with no scanline culling; runs at locked 60.0 fps while keeping every explicit game-logic hit-stop frame counter intact.
   - `Original`: Enforces the Mega Drive's 20-sprites-per-line / 320-pixels-per-line hardware drop rule in `sat_video.c` so authentic sprite masking/flicker appears if desired.
2. **Saturn 6-Button Pad Mapping & Shortcuts (`sat_pad.c`):**
   - Default 1:1 layout: Saturn `A, B, C, X, Y, Z, Start` → Genesis `A, B, C, X, Y, Z, Start`.
   - **6-Button QoL Profile (Default for *SoR1* & *SoR2*, toggleable to *Classic 3-Button*):**
     - Adds **Dedicated Back Attack** on `X` (cleanly synthesizes `B + C` for that player's input word) and **fully remappable `A/B/C/X/Y/Z/L/R`** per port saved to Backup RAM.
   - **Universal Soft Return:** Holding `L + R + Start` for 30 frames (`0.5 s`) — or selecting *Exit to Collection Shelf* from an enhanced Pause overlay — saves any updated high score / stage progress and calls `sat_exec_switch(EXEC_TARGET_LAUNCHER)`.

### 6.3 Saturn Internal Backup RAM (`SOR_COLL_01`)
The pinned Yaul 1.0.0 has no Backup RAM API (no header in the image, no `bup`/`backup` symbols in `libyaul.a`), so `sat_bup.c` calls the **BIOS Backup RAM library directly**, **never** overwriting raw Backup RAM addresses (fixing `BENCH_DUMP`'s destructive behavior from `EXP-0034`). Its entry is the BIOS vector at `0x06000358`, with a 16 KiB library area and an 8 KiB work area at `0x002EF000` in Low WRAM (§3.2). **Verified in `M0.2` (Saturn emulator, BIOS `mpr-17933`):** the entry (`0x0007D600`) decompresses the library from ROM into the library area, which it fills to 14,394 bytes; the work area takes under 200 bytes and holds the function table (`*0x06000354 = 0x002F3000`). Each executable calls `sat_bup_init` **before** video and text init: in Mednafen an executable's first `BUP_Init` just after `dbgio`'s font load faults in that decompressor after a switch (mechanism unknown, [known unknowns](known_unknowns.md)).
- Filename: `"SOR_COLL_01"` (≤ 11 characters), `comment = "SOR JAM"` (≤ 10 characters; a 10-character comment reads back intact), internal Backup RAM only.
- Payload ≤ 1,536 bytes with a version field and a CRC-32. Version 1 is a 1,024-byte record, **19 blocks** of 64 bytes as the BIOS reports it (internal RAM: 512 blocks, 510 free when blank). `BUP_Write` mode 1 creates only (an existing name returns `BUP_FOUND`); mode 0 overwrites, and `sat_bup.c` uses it only once `SOR_COLL_01` exists.
- **Full or foreign Backup RAM:** if there are not enough free blocks, the shelf warns and the session runs without saving. Other titles' saves are never deleted or overwritten. A record that fails its CRC loads defaults.
- Persists:
  1. Global audio/display defaults and last-selected game/edition cursor,
  2. Per-port custom button maps for each game,
  3. Top-10 High Score tables per edition (automatically synced to/from `g_wram`'s score table at boot and Game Over!),
  4. **Highest Stage Reached** per `(edition_id, character)` — unlocking a ***Sonic Jam*-style Stage Select (`Stage 1` .. `Highest Reached`)** directly on the `LAUNCHER.BIN` launch card!

---

## 7. `LAUNCHER.BIN` UX Specification (The *Sonic Jam* Hub)

Runs at `320×224` non-interlaced 60.0 fps with stylized dark urban night parallax (`NBG0`/`NBG1` city skyline + neon reflections) and Yuzo Koshiro menu BGM:

1. **Main Shelf View:**
   - Displays standing **3D angled clamshell boxes** (`Streets of Rage`, `Streets of Rage 2`, `Streets of Rage 3`, plus bottom navigation tabs for **Sound Room** and **Museum Gallery**).
   - Cover override pipeline (`tools/pack/pack_gallery.py`): checks untracked `local/art/covers/<edition_id>.png` → `local/art/covers/<game_id>.png` → committed clean-room vector/pixel clamshells in `assets/launcher/covers/`, pre-converted to RGB1555 VDP1 scaled sprites (`0x0000` transparent, dark-pixel clamped to `0x8421` so black outlines never turn transparent).
   - Left/Right smoothly interpolates box scale and Z-order at 60 fps; highlighting a different edition dynamically swaps the 3D box art (e.g., *Streets of Rage 2* US Genesis grid box ↔ Japanese *Bare Knuckle II* painted cover!).
2. **Launch Card Overlay (Press `A`/`C`/`Start` on a Box):**
   - **Edition:** `USA` / `Japan (Bare Knuckle)` / `Europe` (shows built editions).
   - **Start Stage:** `Title Screen (Normal)` or `Stage 1 .. N` (unlocked via Backup RAM progress).
   - **Audio:** `Streamed Reference (Gapless)` / `Synthesized`.
   - **Display:** `Smooth Saturn` / `Original Limits`.
   - **Controls:** `6-Button QoL` / `Classic 3-Button` / `Configure Buttons...`.
   - **View High Scores** for the selected edition.
3. **Sound Room Jukebox (`ui_jukebox.c`):**
   - Full tracklist across *SoR1*, *SoR2*, and *SoR3* + SFX audition bank, displaying track title, game, composer credit (*Yuzo Koshiro* / *Motohiro Kawashima*), elapsed loop counter, real-time SCSP channel level meters, and live `Y` button toggle between `Streamed` and `Synthesized` playback!
4. **Box / Manual / Artwork Viewer (`ui_gallery.c`):**
   - Packs any PNG/JPG scans placed under `local/art/gallery/<game>/` (boxes, cartridges, manual pages, flyers) into one `GALLERY/GAL_<game>.PAK` a game as tiled RGB1555 pages with smooth D-pad panning, `L`/`R` page turn, and `A`/`B` zoom. When `local/art/gallery/` is empty, displays the built-in 3D cover & historical edition trivia cards cleanly without errors.

---

## 8. Phased Milestones, Task Breakdown & Acceptance Gates

Each milestone **must** leave `main` buildable, passing `./invenv.sh pytest`, verified in muted Mednafen (`-ss.dbg_cem full`), and packaged as a Satiator `MODE1/2352` `BIN/CUE` ready for console sign-off.

**Execution order (revised 2026-12-03):** `M0` → `M2` → `M1` → `M3` → `M4` → `M5`. Milestone IDs are unchanged. `M2.1a` (size census) runs as soon as `M0.1` lands, because it can change the §3.2 memory map. The launcher is low-risk and waits until *SoR2* has shown the native design holds 60 fps in 2 MiB; `M1` may be pulled forward once the `M2.2b` slice passes.

**What an agent may close:**
- Console sign-offs are done by Colin at the hardware. An agent sets them to *Ready for sign-off* and never to Done.
- Unattended Mednafen gates that need pad input use the scripted-pad hook from `M0.2`. That proves program flow; the SMPC read path is covered by `HW-001` and by attended runs.
- As of `M0.3` (2026-12-03), `local/inputs/` holds all six retail cartridges, which give all seven editions (*SoR1* World covers `SOR1_USA` and `SOR1_JP`): `tools/pack/rom_catalog.py` matches each by SHA-256 against [source_inventory.json](../references/source_inventory.json). JP/EU code paths stay *Unverified* in [TASKS.md](../TASKS.md) until code that depends on them is tested against those ROMs. Builds must still work from the three US/World ROMs alone (§6.1, `REL-001`).
- A loop is **seamless** when the captured `.wav`, aligned to the host render of the same stream, shows no dropped or repeated samples across the wrap, no step at the seam larger than the largest step in the 100 ms on either side, and no sample within 50 output samples (1.1 ms) of the seam that differs from the aligned render by more than twice the largest difference in those 100 ms (or 64, whichever is larger). The last clause was added after the `M0.3` review: without it a click a few samples from the seam, or a short gap beside it, passed (`tools/saturn/audio_gate.py`).

### Milestone `M0` — Repo Reset, Legacy Quarantine & Shared Saturn Platform (`libsor_saturn`)
- **`M0.1` Quarantine Legacy Hybrid:**
  - Verify git tag `archive/hybrid-exp0100` points to `2c89c2800bc05c5ec601640e9609f1b8782f39dc`.
  - Move `src/mdrt/` and `tools/m68k/aot_recomp.py` (+ helpers) under `tools/host_ref/` for host-only testing.
  - Move `src/native/sor2/` to `tools/host_ref/sor2_lifted_seed/` (read-only staging input to be refactored cleanly into `src/sor2/game/` in `M2` without `m68k_t`).
  - Remove `saturn/port/`'s old emulator build wiring, keeping `saturn_video.c` and `saturn_sound.c` as the starting point for `sat_video.c` and `sat_audio.c`. About 38 test and script files reference the legacy paths and need updating. Create the clean `src/common/`, `src/launcher/`, and `saturn/disc/` skeleton. Update existing unit tests so `./invenv.sh pytest` stays green.
- **`M0.2` Build `libsor_saturn` Core & Multi-BIN Switcher:**
  - Implement `sat_hw.c` (`scu_ihr_guard`, 4 MiB RAM cart probe, SMPC/SCSP safe init & teardown), `boot_handoff.h`, `exec_switch.S` (`0x002FF000` copy-and-jump stub; the outgoing executable stages and CRC-checks the next image first, with the launcher → game and game → launcher recovery cases of §3.1), `sat_pad.c` (2-port 6-button + `L+R+Start`), and `sat_bup.c` (`SOR_COLL_01` non-destructive Backup RAM save/load through the BIOS library directly, with the §6.3 limits and full/foreign handling; verify the §6.3 *Lead* facts and record the block count).
  - Implement the `sat_video.c` core (mode set and atomic VBlank commit, derived from `saturn/port/saturn_video.c`), `sat_pak.c` (CD file loader), and `sor_fiber.S` with its host twin. These had no owning task before this revision, and `M1` and `M2` both need them.
  - Add the link-footprint `ASSERT` (`__end ≤ 0x060F8000`, BIN ≤ 400 KiB, §3.2) with the High WRAM regions as `.bss` arrays, and record libyaul's heap high-water mark. **Fails when** the link map shows either limit exceeded, `src/` hard-codes a High WRAM address for `g_wram`, `g_core_pak`, the fiber stack or the scratch area, or the heap high-water mark exceeds 32 KiB.
  - Add a build-time scripted-pad hook to `sat_pad.c` that reads the §5.2 two-player input script, so unattended Mednafen gates can drive menus, P2 joins and `L+R+Start`; a synthetic test covers the script parser.
- **`M0.3` Build Dual-Mode SCSP Audio Foundation & ROM Catalog Tool** (done 2026-12-03, [record](../research/m0.3-dual-mode-audio.md)):
  - First step: measure the 68EC000 ADPCM decode cost (§4.1 item 4) and settle the stream rate before the `.ADP` format is frozen.
  - Implement the `MANIFEST.BIN` writer (built games, editions, track lists and a CRC-32 per file).
  - Implement `tools/pack/rom_catalog.py` (graceful `local/inputs/` scanner) and `tools/pack/render_bgm_streams.py` (`ymfm` → `.ADP` encoder with the §4.1 sector layout and `loop_head` extraction). **Fails when** a synthetic test finds the body offset or rejoin byte not a multiple of 2,048, or `loop_head_bytes` > 32,768.
  - Implement `scsp_drv68k.py` + `sat_audio.c` (gapless `loop_head` ADPCM playback on Slots `0–1` + pre-decoded PCM SFX on Slots `2–27` + PSG on `28–31`) and `sat_audio_set_mode` with both §3.2 Sound RAM layouts and the full reset on every mode change. **Fails when** a synthetic check finds overlapping regions or slots within one layout.
- **`M0` Gate:** A multi-BIN test disc boots `LAUNCHER.BIN` → switches into stub `SOR1.BIN`/`SOR2.BIN`/`SOR3.BIN` → plays a real looped *SoR2* `.ADP` track across 3 seamless loop boundaries + triggers stereo PCM SFX → saves/loads a `BUP` test record → returns cleanly to `LAUNCHER.BIN` via `L+R+Start` in Mednafen (`-ss.dbg_cem full`) with **both** `-ss.cart none` (stock 2 MiB) and `-ss.cart extram4`. The loops meet the seamless criterion above, and the switch time on a CD-timed run is recorded. The gate **fails** on any of these:
  - **Switch recovery:** in a test build whose CRC check fails the first two attempts, a game frame advances after staging starts, no retry screen appears, the launcher is not reached once the injected failures clear, or the `BUP` record lacks the progress written before the switch.
  - **Backup RAM:** with a backup image holding a foreign save, that save's bytes differ after the round trip; with a nearly full image, the program hangs, deletes or overwrites anything, or shows no warning; or the BIOS write returns an error for `SOR_COLL_01`.
  - **`.ADP` load:** the first 64 bytes of the input FIFO (`0x50000`–`0x5003F` in M0.3, `0x68000`–`0x6803F` since `M2.1b`) change during a `loop_head` load.
  - **Mode toggle:** after Streamed → Synthesized → Streamed, the `0x5351` handshake is missing after a toggle, the SFX bank checksum differs from `SFX.PAK`, or the next loop wrap fails the seamless criterion.

---

### Milestone `M1` — `LAUNCHER.BIN`: *Sonic Jam* 3D Shelf, Sound Room & Gallery
- **`M1.1` Clean-Room Default Art & Gallery Packer:** Create clean-room default 3D clamshell covers + UI bitmap font in `assets/launcher/`, plus `tools/pack/pack_gallery.py` supporting `local/art/covers/` and `local/art/gallery/` overrides.
- **`M1.2` 60 fps Shelf, Launch Card & BUP UI:** Build `ui_shelf.c` (3D-cover carousel, dynamic per-edition cover swap, Stage Select / Audio / Display / Pad configuration, button remapper, High Score viewer).
- **`M1.3` Sound Room Jukebox & Art/Manual Viewer:** Build `ui_jukebox.c` (plays every `.ADP` track that has a `bgm_tables.json` entry, with loop counter & channel meters) and `ui_gallery.c` (pan/zoom viewer). *SoR2* tracks come first; *SoR1* and *SoR3* tracks arrive with `M3` and `M4`. The live `Streamed`/`Synthesized` toggle needs each game's sequencer in the launcher and arrives per game with `M2.3`, `M3.3` and `M4.3`.
- **`M1` Gate:** Complete `LAUNCHER.BIN` running at locked 60.0 fps (`<= 1,500` FRT ticks/frame) on stock 2 MiB Mednafen; seamless loop wraparound (criterion above) in offline `.wav` capture; ready for optional quick Satiator visual/audio check.

---

### Milestone `M2` — *Streets of Rage 2* Standalone Native C Port (Stock 2 MiB + Optional 4 MiB)
*(First complete game — leverages our deep *SoR2* knowledge while proving the zero-emulation architecture end-to-end.)*
- **`M2.1a` Size Census (runs as soon as `M0.1` lands, before `M0.2` closes):**
  - A script measures, from the USA ROM, the Saturn-format size of each player's sprite set and each stage's enemy/boss sprites, tiles, maps and scripts. These gate `M0.2`.
  - `CORE.PAK` gets two bounds, because the full data-read set only exists after `M2.2a`. The **lower bound** is the ROM data-read set from the existing `MDRT_TRACE_HOOK` access log, extended with a ROM-read record kind (below `$400000`) and run on the existing recorded routes. The **upper bound** is the ROM bytes not attributed to graphics, maps or sound data. If the upper bound is ≤ 416 KiB the budget is confirmed; if the lower bound is > 416 KiB, §3.2 is revised now; otherwise the budget stays *provisional* and `M2.2a` settles it.
  - **Gate:** the report is recorded and the player and stage budgets (160 KiB per player, 508 KiB per stage) are confirmed, or §3.2 is revised before any code depends on it. **Fails when** the report lacks either `CORE.PAK` bound, or the lower bound is > 416 KiB and §3.2 is unchanged.
- **`M2.1b` Offline *SoR2* Packer (`tools/pack/pack_sor2.py`):**
  - Decompresses all *SoR2* graphics/maps (`$0030C0` LZ streams & raw sprite banks) offline from `streets-of-rage-2-usa.md` (and `Streets of Rage II (Japan, Europe).md` when present) into `CORE_US.PAK` (`CORE_JP.PAK`), `SFX.PAK` (all local + banked ROM DPCM samples decoded to 8-bit PCM), `P_AXEL/BLAZE/MAX/SKATE.PAK`, `STG1..8.PAK` (stage base packs), `COMMON.PAK` (the stage-card and HUD streams every stage loads) and `OBJ1..7.PAK` (the seven `$AA00` object art sets, §3.2). `tools/pack/sor2_census.py` already locates the art tables and LZ streams.
  - **As built (`M2.1b`, done; [record](../research/m2.1b-sor2-packer.md)):** packs are SPAK containers (`tools/pack/spak.py`): a header with CRCs, an index sorted by cartridge address (§5.1; `sat_spak_lookup` on the Saturn), longword-aligned data and no sector alignment. `tools/pack/sor2_layout.json` (addresses only, committed) says what each holds. `CORE_*.PAK` holds every data byte, single-stage data included; the stage packs hold the LZ streams. Menu streams go to `MENU.PAK`. Measured: players ≤ 157,696 B as read; stage region ≤ 421,888 B (509,952 B with three sections' objects); `CORE_US.PAK` 405,504 B; `SFX.PAK` 280,526 B of PCM, over the old 256 KiB bank, so the bank grew to 352 KiB (§3.2).
  - **Gate:** through `build_collection.sh` (`SOR2_PACKS=1`), every §2.2 *SoR2* file and an `.ADP` per music request is built; each pack fits its §3.2 budget counted in whole sectors (160 KiB a player; per stage, base + `COMMON.PAK` + the two heaviest consecutive sections' object packs ≤ 508 KiB; 416 KiB `CORE`; 352 KiB SFX bank; the 4 MiB cache); every unpacked stream equals the game's `$0030C0` output on the host 68000 core, every DAC sample the C DAC model's writes, every pack entry the cartridge's bytes; every route-time data read, art DMA, LZ load and banked sample resolves through a pack index; every `.ADP` passes the §4.1 layout checks; and the stub `SOR2.BIN` loads every pack into its region in Mednafen (`-ss.cart none` and `extram4`) with header, index and data CRCs, every lookup and 2 KiB region guards intact, and the Sound RAM SFX bank equal to `SFX.PAK`. **Fails when** any of these does not hold, or when a `P_MAX.PAK` built with sector-aligned data around its whole art range (the `M2.1a` review's case: 1,068 B to spare) is not refused by both the build and the loader.
- **`M2.2a` Enumeration & Parity Harness:**
  - Build `tools/decomp/callgraph.py` and `verify_coverage.py`, and run them on *SoR2* (cross-checked with `gsaurus/sor-disassemblies`) to enumerate reachable subroutines and jump tables.
  - Build the dynamic cross-check and the lag-free, tick-aligned parity harness (§5.2 items 3–4), with `run_mdrt` and `step_core.c` both reading port 2 from the two-player input script.
  - **Gate:** the manifest contains every routine the whole-game routes execute; the routine count is recorded; the subsystem batch list for `M2.2c` is written into [TASKS.md](../TASKS.md); the packed size of the whole-game ROM data-read set fits the `g_core_pak` array (a one-constant change before `M2.2b` if it does not). **Fails when** the packed data-read set exceeds the CORE array, any route-time ROM data read is missing from `CORE_US.PAK`'s index, or a script where P2 presses Start to join and one where P2 stays idle give identical per-tick state in either reference.
  - **`ENDING.PAK` (2026-12-04, Colin's decision after `M2.2a`):** the ending's 13 LZ streams (`$028F56`–`$031D57`, 72,928 B unpacked; 73,728 B in sectors) go to a new `ENDING.PAK` read into the stage region after Stage 8. `sor2_layout.json` is regenerated from the M2.1a census runs and the twelve `M2.2a` routes: two art blocks take their observed lengths, `MENU.PAK` grows to 90 KiB (Duel, continue, options and attract streams), `CORE_US.PAK` shrinks to 334 KiB (the ending streams move to `ENDING.PAK`, and the routes execute more code and reach more DAC samples, so fewer bytes are left unattributed; review, 2026-12-04). Every budget passes; Mednafen loads all 36 packs on both carts ([record](../research/m2.2a-sor2-enumeration.md#ending-pack-2026-12-04)).
  - **As built (`M2.2a`, done 2026-12-04; [record](../research/m2.2a-sor2-enumeration.md)):** entry point `tools/decomp/sor2_m22a.sh`. The no-lag reference is `run_mdrt --lag-free --timing exact` without natives: before each VBlank a 68000 not yet in its frame-wait poll runs on with the frame clock held, and DMA, FIFO and YM busy finish at once meanwhile. Retail lag does change logic state (the VBlank handler re-reads the pads and steps `$FFFC11` every frame), so tick parity uses this reference. The routes are in `research/m2.2a-routes/` (bot-recorded on the reference; 1P and 2P to the ending). Measured: 2,232 routine entries, 0 executed instructions missing; data reads 123,611 B, packed 140,364 B in the 416 KiB array (no change); P2 join differs in both references from the join tick, and the check rejects port-1-only readers. The M2.2c batch list is in [TASKS.md](../TASKS.md). Found: M2.1b's packs lacked the ending's LZ streams and two art blocks were short; resolved by `ENDING.PAK` (above).
- **`M2.2b` Stage 1 Two-Player Slice (the first real test of the design):**
  - Refactor the 49 seed routine files and the sound sequencer from `tools/host_ref/sor2_lifted_seed/` into clean, emulator-free C modules in `src/sor2/game/` (deleting all `m68k_t`, `CCR`, cycle-counting, and `nat_rest` scaffolding, replacing frame waits with `sor_yield_frame()`), and lift whatever else title → character select → Stage 1 needs.
  - Bring up the renderer subset Stage 1 needs on `sat_video.c` (both planes with per-character priority, line scroll, VDP1 sprites from the packs) and `Streamed` audio.
  - **Original gate wording (read with the dated closure below):** Stage 1 two-player co-op holds 60.0 fps in Mednafen full-cache with `-ss.cart none`; parity passes for every lifted routine; the frame timeline (rule 3) is measured against the Genesis reference. **Fails** also when the Saturn scripted run and `mdrt`, fed the same two-player script, diverge in P2 object state on the tick of the join.
  - **Decision point:** if the slice cannot hold 60 fps or the packs do not fit, stop and revise this plan before lifting further.
  - **Measured (2026-12-04, Host; [record](../research/m2.2b-sor2-slice.md)):** the slice is 1,054 routine entries (967 game, 87 sound driver; 47% of the 2,232). 1,005 of them are beyond the 49 seeds. Stage 1's per-tick work is 99% in 75 entries (40 seeds, 12 sound driver, 23 other), so the decision point above sits after almost all of the slice's lifting.
  - **Probe first (Colin's decision, 2026-12-04).** The 60 fps decision is taken on a cost probe before the rest of the slice is lifted. The probe holds:
    - the Stage 1 hot set lifted with parity: the 75 entries, with the sound driver's only as far as `Streamed` mode still runs them;
    - its SH-2 time on the busiest captured Stage 1 two-player frames, cold cache, in Mednafen full cache with no cartridge (`saturn/liftbench`);
    - the renderer subset's per-frame SH-2 cost and `Streamed` audio's;
    - the remaining ~1% of logic, estimated at the measured SH-2 cycles per 68000 instruction.

    **The probe passes** when the sum on the busiest frame is at most 80% of a frame (359,117 of 448,896 cycles). The 20% is a margin for the entries not yet lifted and for code placement; Colin may change it. **When it fails**, stop and revise this plan before lifting further. Lifting the rest of the slice starts only after the probe passes. The slice gate above is unchanged.
  - Player 2's object at the join tick is `$FFF000`–`$FFF0FF`. On the reference it already differs on that tick, and the check rejects a reader of port 1 only.
  - **Gate reopened (2026-12-06, Colin's decision after review; [record](../research/m2.2b-sor2-slice.md#review-2026-12-06-m22b-reopened)).** The gate tool's clauses pass at `b4b7656` (Stage 1 two-player play at 60 fps except the accepted frames 8992 and 13414). A read-only review found that the gate route holds both players' life, and the slice halts when a player dies (`$00BBA0`). It also found that VDP1 erases only during VBlank, so sprite trails stay on display lines 197–223, and that no sound effects play. Before the gate is taken again: the frame buffer must be fully erased and checked by picture during play, the gate route must run without hold-life, and the timeline's Genesis side must be measured, not assumed. Since then, the frame buffer is fully erased, the gate checks pictures during Stage 1 play, and the Genesis side is measured (0.996 frames against the Saturn's 1.076). The decision point did not trigger.
  - **Gate closed (2026-12-06; [record](../research/m2.2b-sor2-slice.md#deaths-game-over-and-the-high-wram-limit-2026-12-06-confirmed-host-and-saturn-emulator)).** The death and game-over code is lifted and the gate runs a route without hold-life to the title; the gate tool passes all eight clauses. **Sound effects move to `M2.3` (Colin's decision, 2026-12-06):** the slice plays music only. Its measured gate admits only the two named Stage 1 late commits (8992 and 13414, each under two frames busy), requires probe version 6, zero starves and reference-matching lost ticks. This is a bounded accepted slice result, not an unconditional 60 fps claim or permission for additional campaign misses. The earlier probe estimates and open-gate statements above are history.
- **`M2.2c` Remaining Subsystems to 100% (`src/sor2/`):**
  - Complete the child tasks in TASKS: observed lifts, parity gaps, reachable gameplay coverage (including never-observed candidates), and integrated campaign host equivalence. The current route queue excludes sound and is not the full static manifest. Gameplay must have zero unimplemented reachable entries; sound entries have explicit M2.3-audio ownership until full-title closure, not fake stub credit. Raw entry counts include shared inner entries and sound; use the reconciled ownership model rather than treating every entry as a separate C function.
  - Each batch passes subroutine & combat equivalence on the host with `clang -fsanitize=address,undefined` against `tools/host_ref/` before it merges.
- **`M2.3` Complete Direct Saturn Renderer & Dual-Mode Audio Integration:**
  - Extend the current `src/sor2/render/sor2_rnd.c` and `sor2_draw.c` on `sat_video.c` (`sor2_render.c` in the original directory sketch was proposed): Plane A on `NBG0` with per-character priority + line-scroll + vertical cell-scroll (resolving the `EXP-0099` Phase 3 plane-A priority & column-scroll items), Plane B on `NBG1`, HUD on `NBG2`, and VDP1 sprites from `P1/P2.PAK` + `STG<n>.PAK` (`Smooth` vs `Original` sprite cap).
  - Play *SoR2*'s sound effects and voices in `Streamed` mode (§4.1 item 3; moved from `M2.2b`, Colin's decision 2026-12-06), with their per-tick cost in the 60 fps gate.
  - Wire `Streamed` audio (default) + `Synthesized` audio (`sor2_snd_*.c` driving the SCSP FM translator, §4.2), `BUP` high-score & stage-unlock persistence, and 6-button QoL shortcuts.
  - Test a mid-stage Player 2 join on stock RAM for BGM underruns on a CD-timed run (§4.1 item 5), and the section object-pack loads (§3.2; up to 208.4 KiB at Stage 8's section changes) for BGM underruns and for any frame the game waits on them.
- **`M2` Gate:**
  - Link-map `__end` `<= 0x060F8000` (§3.2); works identically with `-ss.cart none` (stock 2 MiB) and `-ss.cart extram4` (cached fast-path).
  - **Locked 60.0 fps** across all 8 stages including **2-player co-op crowded fights** (sway fight, elevator, bosses) in Mednafen full-cache (`-ss.dbg_cem full`), zero added input latency (pad edge → first visible attack frame matches Genesis Plus GX), the 60 fps runs and a verified audio capture in both `Streamed` and `Synthesized` modes, clean `L+R+Start` return and relaunch (to the `M0` stub launcher until `M1` lands).
  - **Console Sign-Off #1:** Physical Saturn Satiator playtest by Colin (both without RAM cart and with 4 MiB cart). An agent marks this *Ready for sign-off*.

---

### Milestone `M3` — *Streets of Rage 1* Standalone Native C Port (Stock 2 MiB + Optional 4 MiB)
- **`M3.1` Offline *SoR1* Packer (`tools/pack/pack_sor1.py`):** Extract Nemesis-compressed stage/sprite tiles, maps, palettes, and DPCM drum/voice samples from `streets-of-rage-world.gen` into `/SOR1/*.PAK` + `/AUDIO/S1_*.ADP`.
- **`M3.2` 100% Static C Decompilation of *SoR1* (`src/sor1/`):**
  - Enumerate 100% of *SoR1*'s ~45 KiB code section via `callgraph.py` (using `Dandaman955/Streets-of-Rage-1-Disassembly-Redux` & `gsaurus` as read-only symbol/table leads).
  - Lift all gameplay, 2P co-op (including partner throw/team maneuvers & 2P bad-ending split!), boss AI, police-car special, menus, narration intro, and endings into clean C over `g_wram` + `CORE.PAK` (`verify_coverage.py` = 100.0%).
- **`M3.3` Saturn Video, Dual-Mode Audio & QoL Integration:**
  - Bind *SoR1* onto `libsor_saturn` (`SOR1_USA` vs `SOR1_JP` *Bare Knuckle* switchable from `LAUNCHER.BIN`), wire `Streamed` + `Synthesized` audio, 6-button back-attack QoL, and `BUP` high scores / stage unlock.
- **`M3` Gate:** Police special (`EXP-0035`'s former 80%-speed bottleneck) and 2-player Stage 1–8 co-op hold **locked 60.0 fps** in Mednafen full-cache on **stock 2 MiB Saturn**; USA & Japan titles/narration verified; clean shelf launch/return; **Console Sign-Off #2**.

---

### Milestone `M4` — *Streets of Rage 3 / Bare Knuckle III* Standalone Native C Port (Stock 2 MiB + Optional 4 MiB)
- **`M4.1` Offline *SoR3* Multi-Edition Packer (`tools/pack/pack_sor3.py`):**
  - Extract compressed art (Nemesis, whose inner loop is `$00149E`, and Enigma; `M4.1a-ref` found no caller of the Kosinski routine), stage maps, 6-button character sheets (`Axel, Blaze, Skate, Zan` + unlockable `Roo, Shiva`, and `Ash` in *BK3*), Z80 sound banks, and one file of packs for each edition (`US.PAK`, `JP.PAK`, `EU.PAK`, the core pack in each; D-163) from available *SoR3* ROMs + `/AUDIO/S3_*.ADP`.
- **`M4.2` 100% Static C Decompilation of *SoR3* (`src/sor3/`):**
  - Enumerate 100% of *SoR3*'s code & jump tables (`gsaurus/sor-disassemblies` read-only lead) across USA, Japan (*Bare Knuckle III*), and Europe editions; isolate regional logic/table deltas cleanly behind `edition_id`.
  - **Before the bulk lift** come the larger image (§3.2) and the speed half of the gate promised to Colin; its size half runs along with the lift. All are in the [`M4.2` card](agent_execution_plan.md#m42-enumerate-and-lift-complete-sor3-gameplay).
  - Lift all gameplay (run/roll, blitz upgrades, special Okamoto meter, branching routes (stage words 4 to 7), 4 endings (3 in Japan)), bosses, cutscenes, and menus into clean C (`verify_coverage.py` = 100.0%).
- **`M4.3` Saturn Video, Dual-Mode Audio (Streamed + Synth) & QoL:**
  - Map *SoR3*'s per-cell (`reg 11 = $02`) and per-line (`$03`) scrolling onto VDP2 `NBG0`/`NBG1`.
  - Wire Day-1 `Streamed` `.ADP` BGM + SCSP PCM SFX, plus the native C sound sequencer driving the `Synthesized` backend chosen after `M2` (§4.2); native 6-button Saturn pad mapping + `60 Hz / 50 Hz` option for `SOR3_EU` + `BUP` saves. Colin hears *SoR3*'s shorter white noise as soon as it can be played.
- **`M4` Gate:** All sampled heavy stages (waterfront, disco, bulldozer, Robo X / Shiva / Neo X) and 2-player co-op hold **locked 60.0 fps** on **stock 2 MiB Mednafen full-cache**; branching routes and regional editions verified; **Console Sign-Off #3**.

---

### Milestone `M5` — Full Collection Integration, Polish & `v1.0` Release (`REL-001`)
- End-to-end rebuild from clean checkout + `local/inputs/` (verified both with 3-ROM US/World subset and full 6-ROM US/JP/EU set, plus optional `local/art/` overrides).
- Verify cold boot → Sound Room → Gallery → launch every game & edition → 2-player combat → `BUP` save/reload across power cycle → `L+R+Start` shelf return → relaunch another game without audio/input/VRAM leaks.
- Final physical Sega Saturn Satiator validation on **stock 2 MiB** and **with 4 MiB RAM cart**, recording image SHA-256s and closing `REL-001`.

---

### Post-v1 Stretch Goals (`STRETCH-001` – `STRETCH-003`, Non-Blocking)
Once `REL-001` ships:
- **`STRETCH-001` (*SoR1* Hacks):** Build-time `.ips`/`.bps` patcher + *Streets of Rage Plus* edition flag support.
- **`STRETCH-002` (*SoR2* & *SoR3* Curated Hacks):** *Bare Knuckle III English Translation + Fix Patch* (patch/code/data delta must be verified before choosing a pack-swap implementation), *SoR1+SoR2 Music Mix*, *SoR2 Restoration*, *Revisited*, *Sandbox*, and *Syndicate Wars* (edition-overlay feasibility must be established per hack).
- **`STRETCH-003` (Bonus Total Conversion):** Feasibility triage and optional 4 MiB-cart integration for *TMNT: Shredder's Re-Revenge*.


## 9. Agent execution and release closure

The assignable contracts, bounded investigations, hard dependency graph and
parallel ownership rules are in [agent_execution_plan.md](agent_execution_plan.md),
indexed by [TASKS.md](../TASKS.md). M2.3 is split into load/cache, video, audio,
regional and player-facing work, followed by merged emulator acceptance and
Colin's hardware sign-off. M1.3 closes gallery plus SoR2 audition first;
SoR1/3 Sound Room providers arrive with those games and are mandatory for
REL-001. This staging adds no circular dependency on later milestones.

M3/M4 begin with measured resource/enumeration gates and publish concrete child
batches before bulk implementation. REL-001 has separate strict-build,
cross-title verification and physical-acceptance tasks. Release builds must
exclude diagnostic BUP writes, scripted inputs, held life, fault/mutant flags,
stub games and incomplete-asset overrides. Validate complete track/edition
availability and actual manifest/disc size; the historical trilogy audio-size
estimate is withdrawn. No console result is inferred from host tests or emulator
records. Existing accepted Stage 1 exceptions remain bounded to their recorded
route; new misses require explanation and a separate decision.
