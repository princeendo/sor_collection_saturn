# Technical Direction

> [!IMPORTANT]
> **Active Architecture (Approved 2026-12-03):** The authoritative specification for this project is **[sonic_jam_master_plan.md](sonic_jam_master_plan.md)** (**True *Sonic Jam* Multi-Executable Native C + Build-Time Stage Packs + Dual-Mode Audio**).
> Earlier static-AOT/interpreter (`EXP-0009`–`0042`) and incremental `m68k_t` hybrid (`EXP-0043`–`0100`) designs are superseded and archived at git tag `archive/hybrid-exp0100` (`2c89c2800bc05c5ec601640e9609f1b8782f39dc`) and [TASKS_hybrid_exp0001_exp0100.md](../research/archive/TASKS_hybrid_exp0001_exp0100.md).

---

## 1. Architecture Summary

This is the product architecture. Current implementation/status and executable
work are indexed in [TASKS.md](../TASKS.md) and
[agent_execution_plan.md](agent_execution_plan.md). The launcher is currently a
text stub, SoR1/3 are stubs, and SoR2 is a Stage 1 Saturn runtime with broader
host lifting in progress. See the [audit](development_plan_audit.md).

1. **Multi-Executable *Sonic Jam* Disc Structure:**
   - `1ST_READ.BIN` / `LAUNCHER.BIN` runs the 60 fps **3D-clamshell box-art shelf**, **Edition & QoL Launch Card**, **Yuzo Koshiro Sound Room Jukebox**, and **Box/Manual/Artwork Viewer**.
   - Selecting a game switches cleanly via a staged image and a small Low-WRAM copy-and-jump stub (`0x002FF000`) and persistent parameter block (`0x002FEF00`) into a standalone native SH-2 C executable (`SOR1.BIN`, `SOR2.BIN`, or `SOR3.BIN`) linked at `0x06004000`. Holding `L + R + Start` saves progress to Backup RAM (`SOR_COLL_01`) and reloads `LAUNCHER.BIN` (return time measured per medium, not gated).
2. **100% Emulator-Free Native C Ports:**
   - Each game's 68000 subroutines are decompiled 100% statically into clean C operating over the original 64 KiB entity/state layout (`g_wram`) and read-only ROM data tables (`CORE_*.PAK`), synchronized at explicit frame waits (`sor_yield_frame()`).
   - Zero runtime `m68k.c` interpreter, zero `aot_recomp.py` C bloat (keeping `.text` compact so hot paths stay inside the SH-2's 4 KiB cache), zero virtual cycle/CCR accounting, and zero simulated Genesis VDP DMA halts. Colin's D-107/D-110 exception reproduces SoR2's lost logic tick as a word-count/display-flag data rule, without cycles or DMA timing.
3. **Stock 2 MiB Saturn Baseline + Optional 4 MiB RAM Cart Upgrade:**
   - Offline Python packers (`tools/pack/pack_sor{1,2,3}.py`) decompress and pre-convert ROM tiles, sprites, maps, palettes, and 8-bit PCM SFX into per-player (`P_*.PAK`) and per-stage (`STG*.PAK`) Saturn assets loaded from CD into Low WRAM + VDP1/VDP2 VRAM. *SoR1* differs: its four packs hold plain cartridge bytes (`CORE`, `PLAYERS`), unpacked Genesis art (`ART`) and 8-bit PCM samples (`SFX`), and all load at boot ([record](../research/m3.1c-sor1-packer.md)).
   - All retail titles run at locked 60.0 fps on an unmodified **stock 2 MiB Saturn**. If a 4 MiB Extended RAM cartridge (`0x5C`) is detected, packs are pre-cached in `0x02400000`–`0x027FFFFF` to eliminate inter-stage and mid-stage 2P-join seeks.
4. **Dual-Mode Audio (Option C):**
   - **`Streamed` (Default):** Build-time `ymfm`-rendered 32 kHz 4-bit Stereo ADPCM files (`AUDIO/*.ADP`, `1× intro + 1× loop`, trilogy total unmeasured; historical SoR2 set alone 111.6 MiB) with the first 32 KiB of each loop point pinned in SCSP RAM (`0x60000`) for **zero-gap, zero-seek sample-accurate looping** decoded by the 11.3 MHz 68EC000, alongside live pre-decoded PCM/PSG SFX on SCSP Slots `2–31` (Slave SH-2 stays stopped via `SSHOFF` for `0%` WRAM bus contention).
   - **`Synthesized` (Launch/Jukebox Toggle):** Native sound sequencers (each game's 68000 driver in C) driving calibrated SCSP FM (`ym_scsp.c`) in `M2`; a Slave SH-2 software YM2612 + PSG synth is deferred until after `M2`.
5. **Graceful Multi-Edition & Stretch-Goal Separation:**
   - Builds cleanly from whichever verified retail ROMs are present in `local/inputs/` (`SoR1 World` [US/JP], `SoR2` [US, JP/EU], `SoR3` [US, JP *BK III*, EU at 60 Hz default / 50 Hz optional]).
   - Curated `.ips`/`.bps` ROM hacks and *TMNT: Shredder's Re-Revenge* are deferred to post-v1 stretch goals (`STRETCH-001`–`003`).

See [sonic_jam_master_plan.md](sonic_jam_master_plan.md) for byte-exact memory maps, C structs, `.PAK`/`.ADP` formats, hardware invariants, and `M0`–`M5` task gates.

---

## 2. Retained Source & Target Hardware Baselines (`ARCH-001`, Confirmed)

### Sibling & Reference Practices Carried Forward
- Controlled reproducibility, read-only source inputs in `local/inputs/`, pinned Docker Yaul 1.0.0 toolchain ([saturn-build.md](saturn-build.md)), stock muted Mednafen (`-ss.dbg_cem full`, `-sound.volume 0`, [mednafen.md](mednafen.md)), Genesis Plus GX host baseline harnesses, and provenance logging in [references.md](references.md).

### Confirmed Source Profiles ([EXP-0007](../research/experiments/EXP-0007/README.md), [EXP-0070](../research/experiments/EXP-0070/README.md), [EXP-0097](../research/experiments/EXP-0097/README.md))
- **Display geometry across trilogy:** `320×224` (`H40`) non-interlaced across all three games, Shadow/Highlight disabled, HBlank raster IRQs disabled in gameplay.
  - *SoR1*: `64×64` planes on intro/title (`HScroll=line`); `64×32` planes in gameplay (`HScroll=full`, `VScroll=full`) with top 4-row Window HUD (`reg 18 = 0x04`).
  - *SoR2*: Full/line horizontal scroll + 2-cell vertical column scroll (`VSRAM`) + top 5-row Window HUD (`reg 18 = 0x05`); reads no VRAM back and uses no `x = 0` sprite masking.
  - *SoR3*: Per-cell (`reg 11 = 0x02`) and per-line (`0x03`) horizontal scroll; no Window plane (`reg 18 = 0x00`); 68000 music/SFX driver at `$1A8000`; the Z80 copies its FM writes and plays banked ROM samples (`D-062`, corrected).
- **Confirmed Saturn Hardware Timing & Invariants ([EXP-0006](../research/experiments/EXP-0006/README.md), [EXP-0008](../research/experiments/EXP-0008/README.md), [EXP-0034](../research/experiments/EXP-0034/README.md), [EXP-0064](../research/experiments/EXP-0064/README.md), [EXP-0082](../research/experiments/EXP-0082/README.md), [EXP-0083](../research/experiments/EXP-0083/README.md)):**
  - `320×224` NTSC cadence = `3,507 FRT/128` ticks per VBlank (`26.87 MHz` clock); Mednafen `-ss.dbg_cem full` tracks physical Saturn SH-2 execution within ~2% (`D-059`).
  - BIOS SCU interrupt dispatcher clobbers `MACH`/`MACL` unless wrapped (`scu_ihr_guard`); `SNDON` must complete before SMPC `INTBACK` starts; SCSP BIOS DSP residual program must be cleared at init; VDP2 per-character priority on `NBG0` and `NBG1` reproduces Mega Drive plane/sprite layering cleanly.
