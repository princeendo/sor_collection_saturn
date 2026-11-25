# Technical Direction

## Starting point

The Sonic CD reference runs native SH-2 code, pins its dependencies, and builds
locally with user-supplied media. It runs repeatable controller sequences on a
source-system emulator and the Saturn build, then records console checks
separately. That makes it a useful model for build and validation. Its source
inputs and game-specific implementation belong to Sonic CD. [Sonic CD Saturn
README](https://github.com/t3chnaztea/sonic-cd-saturn/blob/eabde006e6837359fbe05f6b5491e50077571458/README.md)

Evaluate Yaul for a native Saturn test image. Start with a fixed frame count,
a visible build ID and pad feedback. Add a synthetic scrolling background,
sprite overlap, a second controller and an audio tone one at a time. Use those
measurements to decide how to assign work to VDP1, VDP2, SCSP and the SH-2s,
and whether streaming or expansion RAM warrants further testing.

## What carries over from the sibling projects

| Reference | Practice to reuse |
| --- | --- |
| `msh_vs_sf_saturn_en_translation` | Controlled experiments, read-only source images, stock Mednafen first, deterministic checkpoints and traceable findings. |
| `xmen_vs_sf_saturn_en_translation` | Exact source identities, repeatable tools, isolated emulator homes and an explicit record of regression coverage. |
| `cyberbots_saturn_en_translation` | Revalidate game-neutral tools on new inputs and record which cases a test covers. |
| `night_warriors_deluxe` | Treat regional editions independently and document what a comparison actually demonstrates. |

The four projects work with existing Saturn releases. Their disc patch formats,
addresses, asset formats, and cartridge requirements are specific to those
projects. This repository needs a source-platform baseline and its own Saturn
build and budget.

## What carries over from cps2saturn

- Pin the source emulator, inputs and initial state. Repeat a short reference run
  before comparing platforms. Record whether events are indexed by video frame
  or application update and keep the first observed divergence.
- Keep host tests independent of Saturn builds where possible. Measure memory
  and timing on the target and label estimates as modelled. Boot a diagnostic
  image on real hardware early.
- Evaluate `tools/align_gate.py`, `tools/vdp2_cycle_check.py` and
  `tools/iso_verify.py` once this project's build emits the inputs they expect.
  Use `tools/lookdiff.py` for controlled captures if their output can be aligned.
  Review assumptions and test each tool with synthetic data before relying on it.
- The CPS capture Lua, object and tile formats, register layout, and opcode
  handling are board-specific. A shared 68000 instruction set does not
  establish compatible memory maps, peripheral behavior or timing. The Saturn
  destination is where the platform tooling has the clearest potential to transfer.

See the pinned [playbook, tool catalog and source references](references.md).

## ARCH-001 Working Architecture (Satiator hardware confirmed)

> [!NOTE]
> `ARCH-001` is **Done** following Satiator hardware confirmation of `HW-001`
> and `SYS-001` recorded in [EXP-0008](../research/experiments/EXP-0008/README.md).
> Host, emulator, and Satiator hardware results carry `Confirmed` evidence tiers;
> memory and VDP2 capacity projections carry `Modelled` evidence. Exact Saturn
> console model/region, Satiator firmware version, expansion cartridge presence,
> and numeric hardware `FRT /128` tick readings remain optional follow-up
> metadata.

### 1. First title, revision, and regional coverage

- **First title and revision**: *Streets of Rage (World) (En,Ja)* (`MK 00001019-00`,
  524,288 bytes, `JUE` region flag, SHA-256
  `dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0`,
  [EXP-0004](../research/experiments/EXP-0004/README.md)).
- **Why start here**: One fixed 512 KiB cartridge already exercises both USA
  (`STREETS OF RAGE`, English narration, `io_reg[0] = 0xA0`) and Japan
  (`BARE KNUCKLE`, Japanese narration, `io_reg[0] = 0x20`) NTSC behavior
  ([EXP-0005](../research/experiments/EXP-0005/README.md),
  [EXP-0007](../research/experiments/EXP-0007/README.md)), fits cleanly in stock
  Saturn 2 MiB WRAM without expansion hardware, and keeps the initial
  implementation independent of CD streaming.

### 2. Measured source and target baselines

- **Source hardware profile (`Confirmed, Host` & `Confirmed, Source emulator`, EXP-0007)**:
  - **68000 vectors & MMIO**: Initial PC `0x00000208` (`rom`), Level 6 VBlank
    vector `0x00019D16` (`rom`), Level 4 HBlank / Level 2 Ext / Traps at
    `0x00000200` (`rom`), zero vectors in WRAM, SRAM absent. About half of the
    16 KiB ROM blocks show high Shannon entropy (`>= 7.0` bits/byte; overall
    `7.048`).
  - **VDP video & planes**: Consistent `320×224` (`H40`) non-interlaced output
    with Shadow/Highlight disabled (`s/h=False`) and HBlank IRQ disabled
    (`hint=False`). Intro/title frames (`360–462`) use `64×64` planes and
    `HScroll=line`; menu through Stage 1 (`474–2640`) use `64×32` planes,
    `HScroll=full`, and `VScroll=full`, with the Window plane active across the
    top 4 rows (`V=0x04`, 32 px HUD) during Stage 1.
  - **Priority & VRAM load**: Stage 1 enables high-priority `Plane A` foreground
    tiles (`200–282` cells) and up to `1,685 / 2,048` populated VRAM tiles
    (`~54 KiB` of 4 bpp patterns). Title screens peak at `61` linked / `60`
    visible / `432` cells (`USA`) and `68` linked / `67` visible / `471` cells
    (`Japan`), `max/line=9`, `max_px/line=248`, mixing high- and low-priority
    sprites across 4 CRAM palette lines (`37–43` unique colors).
  - **Audio driver**: `zstate=0x01`, `zbank=0x078000`, `7,792–7,796 / 8,192`
    non-zero Z80 RAM bytes, plus `63` `0x00A11100` bus-request references and
    `11` PSG / `3` YM2612 references.
- **Target Saturn baseline (`Confirmed, Saturn emulator` & `Host`, EXP-0006)**:
  - Yaul 1.0.0 static High WRAM span: `84,064 B` (`83,484 B` ELF sections across
    `saturn-subsystems`).
  - Mednafen NTSC `320×224` non-interlaced cadence: `120` VBlank intervals
    measured `3,509–3,510` FRT (`/128`) ticks (`421,129` total; ~`59.826 fps`).
  - Hardware capability demonstrated in `SYS-001`: two VDP1 sprites overlapping
    a scrolling VDP2 `NBG0` tile plane, two independent pads, and an SCSP
    `441.000 Hz` looped PCM slot.

### 3. Compatibility approach trade-off and selection

| Approach | Strengths | Risks / Costs | Fit for 6-payload trilogy |
| --- | --- | --- | --- |
| Full native SH-2 C rewrite | Lowest runtime CPU overhead | Requires reverse-engineering and rewriting three separate 68000 codebases; high divergence risk against reference routes | Poor for multi-title parity |
| Pure runtime 68000 interpreter on SH-2 | Minimal build tooling | High SH-2 instruction-fetch/decode cost per 68k opcode inside a 16.7 ms frame budget alongside VDP1/VDP2/SCSP bridge work | Tight/risky under gameplay load |
| **AOT static 68000-to-C/SH-2 recompilation + hardware VDP/SCSP bridge** *(selected working direction)* | Compiles ROM-resident 68000 basic blocks statically into native SH-2 C/machine code with `O(1)` PC dispatch + safe indirect-jump fallback; lets one shared Mega Drive VDP1/VDP2/IO/SCSP bridge serve all 6 retail payloads and preserves deterministic route testing | Requires handling jump tables, self-modifying/WRAM code fallback (none seen in SoR1 vectors), and translating YM2612/PSG/Z80 audio | **Best fit** for SoR1–SoR3 parity and shared tooling |

**Audio subsystem note**: Although the Saturn SCSP houses an internal 68EC000
sound CPU, its 512 KiB sound RAM cannot directly host 2–3 MiB game cartridges
or Mega Drive VDP/IO hardware; the SCSP 68000 should remain dedicated to audio
mixing/PCM/FM synthesis, while game logic executes on Master SH-2 (with Slave
SH-2 available for VDP command list preparation or audio synthesis).

The master SH-2 can refill a 16 KiB SCSP mono PCM buffer from the slot's
page monitor. The synthetic diagnostic streamed 72 consecutive pages at
44.1 kHz in Mednafen, with about 2.9 ms maximum to generate and write a
page. Gameplay load and audio synthesis still need their own measurements.
[EXP-0017](../research/experiments/EXP-0017/README.md)

### 4. VDP2 / VDP1 mapping and cycle validation (`Modelled`)

`tools/saturn/vdp2_budget.py` validates the `md_three_plane` 320×224
non-interlaced 4 bpp 1-word PND schedule with zero errors or warnings
(`free_slots_by_bank = {A0: 6, A1: 7, B0: 6, B1: 7}`):

- `NBG0` ← Mega Drive **Plane A**: PND in Bank `A0` (`T0`), patterns in Bank
  `B0` (`T4`), per-tile priority bits mapped to VDP2 priority registers.
- `NBG1` ← Mega Drive **Plane B**: PND in Bank `A1` (`T0`), patterns in Bank
  `B1` (`T4`), HBlank line-scroll table enabled (does not consume `T0..T7` active
  display slots).
- `NBG2` ← Mega Drive **Window / HUD**: PND in Bank `A0` (`T1`), patterns in
  Bank `B0` (`T5`); active in Stage 1 across the top 4 cell rows (`V=0x04`).
- `VDP1` ← Mega Drive **Sprites**: SAT linked-list cells (`60–68` sprites,
  `<= 471` 8×8 cells in observed title peaks) translated to 4 bpp VDP1 color-bank
  or CLUT normal sprites, reserving VDP2 sprite priority codes for high- vs
  low-priority sprite ordering relative to `NBG0`/`NBG1`.
- `VDP2 CRAM` ← Mega Drive **64-entry 9-bit BGR CRAM** converted to Saturn
  RGB1555 (`<= 1 KiB` of the 4 KiB CRAM).
- Every bank preserves `T7=CPU` and spare `NO_ACCESS` slots for runtime DMA/CPU
  tile and nametable updates.

### 5. Trilogy memory budget and packaging options (`Modelled`)

Calculated by `tools/saturn/vdp2_budget.py` from the `EXP-0006` Yaul High WRAM
baseline (`84,064 B`), modelled runtime/staging allowances (`286,720 B`), and
the retail ROM sizes (`512 KiB`, `2 MiB`, `3 MiB`):

- **SoR1 (`524,288 B`)**: Fits **stock 2 MiB Saturn WRAM** directly (`895,072 /
  2,097,152 B` WRAM used; `+1,202,080 B` headroom), requiring no RAM cartridge
  or runtime CD streaming for `PORT-001` and `PORT-002`.
- **SoR2 (`2,097,152 B`) & SoR3 (`3,145,728 B`)**: Overflow stock 2 MiB WRAM
  under a naive resident model (`-370,784 B` for SoR2; `-1,419,360 B` for
  SoR3), because compiled/resident SH-2 code plus Mega Drive RAM and staging
  compete with the ROM payload.
- **Two viable collection packaging paths**:
  1. **Stock Saturn CD-ROM bank/stage streaming (`stock_cd_bank_stream`,
     recommended default target)**: Keep shared engine + resident 256 KiB common
     bank in High WRAM (`501,856 / 1,048,576 B`) and stream per-stage ROM banks,
     PCM/audio, or pre-decoded assets into Low WRAM (`655,360 / 1,048,576 B`),
     preserving `+939,936 B` total WRAM headroom across all three titles on stock
     hardware.
  2. **Optional 4 MiB RAM cart cache (`ram_cart_4mib`)**: Fits all three ROMs
     simultaneously (`+1,048,576 B` cart headroom on SoR3) if an optional
     cartridge fast-path is later supported, while `1 MiB` RAM cart still
     overflows SoR3 (`-370,784 B`).

### 6. Open questions feeding into `PORT-001` and later milestones

1. Optional follow-up hardware metadata from future console runs: exact Saturn
   model/region, Satiator firmware version, expansion cartridge presence, and
   numeric `FRT /128` tick readings (`HW-001` and `SYS-001` functional pass
   confirmed on Satiator in [EXP-0008](../research/experiments/EXP-0008/README.md)).
2. Audio synthesis strategy for Mega Drive YM2612 + SN76489 PSG + Z80 DAC:
   determine in `PORT-001` whether real-time FM-to-SCSP synthesis/register
   translation, Slave SH-2 PCM mixing, or pre-rendered CD-DA / sequenced SCSP
   banks best fits the frame and SCSP RAM budget.
3. Static/dynamic profiling of later SoR1 stages (`PORT-002`) and the SoR2/SoR3
   payloads (`PORT-003`, `PORT-004`) to check for raster CRAM splits, Shadow/Highlight
   mode, or HBlank IRQ usage not exercised in SoR1 Stage 1.
