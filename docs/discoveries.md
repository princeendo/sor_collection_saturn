# Confirmed Discoveries

## D-001 — Source identity can be recorded read-only

**Host.** The source identity tool reports filename, size, description and
SHA-256 for synthetic files. The fixture tests verify the file's contents
after it is read. Run `./invenv.sh pytest tests/unit/test_hash_source.py`
from the repository root.

## D-002 — Six distinct retail cartridge inputs are identified

**Host.** The supplied ZIPs contain all three games. The two first-game
Mega Drive archives contain identical cartridge bytes. Recompute member
SHA-256 values with Python zipfile and hashlib and compare them to the
[source inventory](../references/source_inventory.json). The
[catalog notes](../references/README.md) identify the external comparison.

## D-003 — Stock emulator profiles initialize separately on macOS

**Host.** The pinned Mednafen arm64 binary exposes the Saturn module and
initializes its own profile. Both local Saturn firmware files match their
published identities. The pinned RetroArch and Genesis Plus GX pair
records and replays a neutral input stream with a synthetic cartridge
under a separate profile. See the [test record](../research/experiments/EXP-0001/README.md)
for the runtime identities, playback limit and observed results.

## D-004 — The pinned Yaul toolchain builds the synthetic disc

**Host.** Yaul 1.0.0, SH-2 GCC 11.2.0 and xorriso 1.5.4 produced
byte-identical CUE and ISO files in two clean builds. Fixed timestamps
covered both the ISO volume and its directory records. The ISO's first-read
file matched the compiled payload. See [EXP-0002](../research/experiments/EXP-0002/README.md).

## D-005 — The diagnostic boots and registers Start in Mednafen

**Saturn emulator.** With stock Mednafen 1.32.1 in North American NTSC
mode, the `JTUE` diagnostic booted from its CUE and displayed
`SATURN DIAGNOSTIC SDK-001`. A held Start and a second press advanced the
port 1 count from 0 to 1 to 2. The `U` variant reached the BIOS disc
player and was rejected in the same effective emulator region. The two
ISOs differed only at the area field. See [EXP-0003](../research/experiments/EXP-0003/README.md).

## D-006 — The USA World cartridge baseline repeats frame for frame

**Source emulator.** Two independent Genesis Plus GX cold starts of the
World cartridge in USA NTSC mode matched all 17 recorded checkpoints.
The scripted run reaches the opening stage with Axel and verifies Right
against a neutral-input control. See [EXP-0004](../research/experiments/EXP-0004/README.md).

## D-007 — The World cartridge changes its title and narration by region

**Source emulator.** The same cartridge showed *Streets of Rage* with
English narration in USA mode and *Bare Knuckle* with Japanese
narration in Japan mode. Both ran at the same reported NTSC frame rate.
The 14 sampled checkpoints from the mode menu through the opening
stage matched across regions. See [EXP-0005](../research/experiments/EXP-0005/README.md).

## D-008 — The Saturn subsystem diagnostic passes in Mednafen

**Saturn emulator.** The diagnostic displayed two independently
controlled VDP1 sprites over a scrolling VDP2 tile plane. The SCSP
tone measured 441.000 Hz in a muted capture. Three cold boots agreed on
the first 120 VBlank intervals at 3,509–3,510 SH-2 timer ticks with the
clock divided by 128. See [EXP-0006](../research/experiments/EXP-0006/README.md).

## D-009 — The World cartridge runs 320×224 non-interlaced with an active Window HUD in Stage 1

**Host & Source emulator.** Static inspection and `GENPLUS-GX 1.7.6` state
dumps of *Streets of Rage (World)* (`MK 00001019-00`) confirmed valid header
checksum `0x9409`, absent SRAM, all exception vectors in ROM (VBlank at
`0x00019D16`), and deterministic CPU/VDP/RAM/Z80 serialization across
independent cold boots (outside raw `YM2612` host-pointer bytes
`0x2256e–0x234c1`). All sampled frames used 320×224 (`H40`) non-interlaced
mode without Shadow/Highlight or HBlank IRQs, `HScroll=line` on intro/title
(`64×64` planes, up to 68 linked / 471 sprite cells), and `HScroll=full` with
a 32 px top Window HUD (`V=0x04`) and high-priority `Plane A` tiles in Stage 1.
See [EXP-0007](../research/experiments/EXP-0007/README.md).
