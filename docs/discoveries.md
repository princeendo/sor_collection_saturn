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

## D-010 — Satiator hardware confirms HW-001 and SYS-001 diagnostics

**Saturn hardware (user-reported Satiator run).** Both `MODE1/2352` `BIN/CUE`
diagnostic packages (`saturn-diagnostic` in `build/satiator-hw001/` and
`saturn-subsystems` in `build/satiator-sys001/`, round-trip verified to the
EXP-0003 and EXP-0006 ISOs) worked as expected on physical Saturn hardware via
Satiator, closing `HW-001`, `SYS-001`, and `ARCH-001`. Exact console model/region,
Satiator firmware, expansion cartridge presence, and numeric `FRT /128` tick
readings were not transcribed. See [EXP-0008](../research/experiments/EXP-0008/README.md).

## D-011 — Clean-room C11 Mega Drive runtime boots Streets of Rage (World) to Stage 1

**Host.** The portable C11 runtime (`src/mdrt/`: `m68k`, `md_vdp`, `md_bus`,
`md_render`) booted *Streets of Rage (World)* (`MK 00001019-00`) through the
1,920-frame `EXP-0004` (`ntsc-u`) and `EXP-0005` (`ntsc-j`) routes with zero
CPU faults (`27.0M` instructions, `1,800,505` DMA bytes) and without stalling on
Z80 RAM or YM2612 polling. Across the 17 checkpoints, 13 showed 0 non-LUT pixel
differences (`max_diff <= 17` from 3-bit DAC scaling) and frames `1650/1710/1770`
matched within a 1–3 frame phase shift. The Right-input control confirmed Stage 1
Axel movement and USA vs Japan differed only on the Title screen.
See [EXP-0009](../research/experiments/EXP-0009/README.md).

## D-012 — Native Saturn port boots SoR1 SEGA logo on 4-plane VDP2/VDP1 and measures interpreter ceiling

**Saturn emulator.** With `md_system_t` placed in High WRAM, `VDP2` configured
for 4 planes (`NBG1`/`NBG0`/`NBG2`/`NBG3`, 2-word PNDs), and `VDP1` configured
in Palette Sprite Type 0 mode, the Yaul build (`saturn-sor1`) booted directly
from its Satiator `MODE1/2352` `BIN/CUE` package in muted Mednafen `1.32.1`
past the Saturn BIOS and rendered the *Streets of Rage (World)* SEGA™ logo.
Timed backdrop probes showed the C11 68000 interpreter advances at ~3.0 MD fps
in Low WRAM and ~3.6 MD fps with High WRAM plus inline `fast_rom`/`fast_wram`
and dirty-range VDP2 gating, confirming static AOT 68000-to-C translation is
required to reach 60 fps on 26.87 MHz SH-2. See
[EXP-0010](../research/experiments/EXP-0010/README.md).

## D-013 — Cycle-exact WRAM idle-spin skip and static AOT 68000 translation boot SoR1 through Opening cityscape & narration

**Host & Saturn emulator.** Adding `try_idle_spin_skip()` (`TST (wram); B{NE,EQ}.S -disp`)
and the static AOT 68000-to-C translator (`tools/m68k/aot_recomp.py`,
`src/mdrt/m68k_aot.h`) preserved `100.00%` bit-exact host parity across all 17
checkpoints (`0/71,680` differing px, exact instruction and cycle telemetry) in
both `ntsc-u` and `ntsc-j` 1,920-frame runs. Integrated into `saturn-sor1` with
`md_system_t` in cached Low WRAM (`0x00200000`, `4,000` AOT instructions fitting
below `0x060eb0a0`), the Satiator `MODE1/2352` image booted in muted Mednafen
`1.32.1` past the SEGA™ logo (`t=22..26 s`) into the parallax Opening night
cityscape and vertically scrolling narration crawl (`t=38.5..81 s`) with zero
faults or VDP2/VDP1 rendering artifacts. See
[EXP-0011](../research/experiments/EXP-0011/README.md).

## D-014 — High WRAM reduced the cost of synthetic AOT word updates

**Saturn emulator.** Two cold boots in Mednafen 1.32.1 reproduced the
same timer counts for 32,768 word updates per placement. Putting the
64 KiB RAM buffer in High WRAM reduced median SH-2 timer ticks by
5.5–5.6%, depending on CPU location. Moving the CPU structure with the
buffer held in place changed the median by less than 0.2%. All validation
checks passed. See [EXP-0012](../research/experiments/EXP-0012/README.md).

**Saturn hardware.** Colin reported that the same diagnostic booted and
displayed `PASS` in all four rows. Hardware timer counts were unrecorded.

## D-015 — Split runtime WRAM preserved synthetic CPU-to-VDP DMA

**Host and Saturn emulator.** The interpreter wrote the same green palette
word and transferred it via VDP DMA with either memory layout. Host frame
output and guest counters matched. In two cold boots per layout, the
Saturn AOT build produced four byte-identical captures. The split build
linked its 64 KiB buffer in High WRAM and kept CPU and VDP state in Low
WRAM. See [EXP-0013](../research/experiments/EXP-0013/README.md).

## D-016 — WRAM placement and synthetic frame cadence

**Saturn emulator.** With the same AOT code and synthetic RAM/DMA workload
in Mednafen 1.32.1, putting the 64 KiB buffer in High WRAM reduced mean
CPU step ticks per guest frame from 10,103 to 9,830 (2.70%). Each placement
still consumed 128 VBlanks for 32 guest frames. Both cold boots produced
the same results and all placements matched in guest counters and
WRAM/VRAM digest. See [EXP-0014](../research/experiments/EXP-0014/README.md).

## D-017 — Emir reproduced synthetic WRAM behavior with different timing

**Saturn emulator.** Emir 0.4.0 reproduced the synthetic frame benchmark's
guest counters and memory digest, and the word-update diagnostic passed
all four rows. In Emir both WRAM buffer placements took three refreshes
per synthetic guest frame and had equal mean CPU-step time. Mednafen
took four refreshes and favored the High WRAM buffer. The standalone
word-update diagnostic in Emir favored High WRAM for CPU state.
[EXP-0015](../research/experiments/EXP-0015/README.md)

## D-018 — Inline ADDQ.W improved synthetic AOT loop timing

**Host and Saturn emulator.** In the synthetic WRAM/DMA benchmark,
inlining postincrement `ADDQ.W` inside AOT self-loops reduced CPU-step
ticks by 11.1–11.5% in Mednafen and 12.4% in Emir. The Mednafen sample
fell from 128 to 96 refreshes per 32 guest frames. Both emulators
reproduced the guest counters and memory digest. The shared-helper
variant increased Mednafen CPU-step time. See
[EXP-0016](../research/experiments/EXP-0016/README.md).

## D-019 — SCSP PCM streamed 72 pages through a two-page buffer

**Saturn emulator.** Two muted Mednafen 1.32.1 cold boots completed 72
mono 16-bit PCM pages at 44.1 kHz. A host check matched all 294,912
samples in order per output channel and rejected copies with a silent
or stale page. Generating and writing a refill took at most 610 FRT
ticks, about 2.9 ms for this diagnostic. See
[EXP-0017](../research/experiments/EXP-0017/README.md).

## D-020 — Exact 68000 timing aligned boot RAM with the reference

**Host and Source emulator.** Comparing 68000 work RAM after every frame
against Genesis Plus GX v1.7.4, mdrt first diverged at frame 45 because it
charged no effective-address time. With M68000 User's Manual timing, the
reference's 2-cycle bus refresh delay every 128 cycles, its power-on frame
position and line schedule, and DMA duration, RAM matched through frame 56
on the World cartridge USA route. The reference's checksum loop ran 1.5%
slower than raw cycle counts predict, which the refresh delay accounts for
exactly. A VRAM fill does not halt the 68000; the game polls the DMA-busy
flag at `0x007FE4`. See [EXP-0018](../research/experiments/EXP-0018/README.md).

## D-021 — Interrupt, Z80-bus and YM2612 timing extended RAM parity to frame 1223

**Host and Source emulator.** Instruction traces against Genesis Plus GX
v1.7.4 identified three timing rules missing from mdrt: a 1-cycle wait on
68000 accesses to the Z80 area while it holds the Z80 bus, interrupt
sampling only at run start, SR writes and one instruction after a VDP
register write (with a 50–59 cycle acknowledge), and a 32-FM-clock YM2612
busy flag after data writes. With them, work RAM matched on frames 1–1223
of the World cartridge USA route and all 17 screenshots matched within the
color-ramp offset. The first remaining difference is a Z80 RAM flag at
`$A01FFD` set by the Z80 sound program. See
[EXP-0019](../research/experiments/EXP-0019/README.md).

## D-022 — The Z80 program is a DPCM DAC player that a model reproduces exactly

**Source emulator and Host.** The World cartridge's Z80 program plays nine
4-bit DPCM samples stored in Z80 RAM. The 68000 posts `$81 + index` at
`$1FFF`; each sample begins with its own 16-entry delta table, and a zero
nibble repeats the last delta `table[0]` times. A Python model reproduced
all 118,519 DAC values Genesis Plus GX wrote on the USA route. Write
intervals are a per-path base plus 13 T-states per delay count; 97.4%
matched exactly. See [EXP-0020](../research/experiments/EXP-0020/README.md).

## D-023 — A runtime DAC model reproduced every play without a Z80

**Host and Source emulator.** `src/mdrt/md_dac.c` turns the 68000's sample
requests into the Z80 driver's DAC writes. On the USA route it matched the
values of all 71 plays Genesis Plus GX made, starting a median 56 master
clocks early. Play lengths differ where the reference's bus-request
pauses move the point at which a new request cuts a sample short. See
[EXP-0021](../research/experiments/EXP-0021/README.md).

## D-024 — Profile-guided translation and cheaper frame overhead cut Saturn frame time by 40%

**Saturn emulator.** On a scripted 1,920-frame route, the port's Stage 1
68000 emulation fell from 15,501 to 9,062 FRT/128 ticks per frame (budget
3,729) and from 5.26 to 3.28 Saturn refreshes per guest frame, with the
emulation identical to the host. Static discovery had left most executed
code to the interpreter; seeding the translator with entry points from a
host trace raised translated coverage of non-idle work from 67% to 98%.
Video conversion takes under 650 ticks per frame once nametables update
incrementally. See [EXP-0022](../research/experiments/EXP-0022/README.md).

## D-025 — Translated-block overhead, not instruction work, dominated Saturn emulation time

**Saturn emulator.** Stage 1 ran 872 translated blocks per frame averaging
3.4 68000 instructions and about 650 SH-2 cycles each. Grouping blocks into
regions of up to 400 instructions, where branches between them are `goto`s,
cut region calls to 114 per frame and translated-code time from 4,208 to
2,987 FRT/128 ticks per frame. In large SH-2 functions every
per-instruction exit is a far jump; checking the budget and refresh
deadline once per run of time-independent instructions kept the image
within High WRAM. Stage 1 emulation now fits one refresh (3,686 of 3,729
ticks); with video a guest frame takes 1.58 refreshes. Compiling the
translated code with `-Os` was 12% slower. See
[EXP-0023](../research/experiments/EXP-0023/README.md).

## D-026 — Fallthrough profiling, single-call read helpers and dead-flag elimination cut Stage 1 to 1.37 refreshes/frame

**Host and Saturn emulator.** Fixing `tools/m68k/profile_entries.py` so
non-fallthrough instructions (`Bcc`, `DBcc`, `BRA`, `BSR`, `JSR`, `JMP`, `RTS`)
start new profiled entries raised coverage from 1,419 to 1,998 entries (all
1,998 covered within 6,000 instructions), cutting Stage 1 AOT dispatches from
100 to 30 per frame and interpreted fallback from 423 to 144 FRT/128 ticks per
frame. Factoring single-call `aot_r*x` helpers (checking WRAM first after
measuring a 73.5% WRAM / 18.9% ROM / 7.6% MMIO split) with 32-bit aligned
helpers and local `aot_wram`/`aot_rom` pointers, plus within-segment dead-flag
elimination (preserving `X`), brought Stage 1 68000 emulation from 3,686 to
3,031 ticks/frame (total 3,578 with 547 ticks of video conversion, 1.37
refreshes/frame, 612/820 frames within one refresh) and Title/Menus from 3,401
to 2,617 ticks/frame (1.33 refreshes/frame), with identical host/Saturn state.
Packing regions first-fit to 400 instructions regressed Stage 1 by 75
ticks/frame and was reverted. See
[EXP-0024](../research/experiments/EXP-0024/README.md).

## D-027 — One Saturn refresh is 3,507 FRT/128 ticks in the 320-pixel mode

**Saturn emulator.** Every frame shown on time measures 3,506 or 3,507
ticks between display syncs, and 7,014 to 7,016 when it takes two. The
3,729-tick budget of EXP-0022 to EXP-0024 is the 352-pixel mode's 28.6 MHz
clock; the port displays in the 320-pixel mode at 26.8 MHz, so the real
budget is 6% smaller. See
[EXP-0025](../research/experiments/EXP-0025/README.md).

## D-028 — Per-frame timings joined with host event counts located the costs averages hid

**Host and Saturn emulator.** The route benchmark now writes per-frame
timings to backup RAM, and the host counts each frame's events (translated,
interpreted and idle instructions, slices, VDP port writes, DMA bytes); the
emulation is identical, so frame N is the same work on both. The Stage 1
window turned out to be four workloads from 700 to 13,587 instructions per
frame. Scanline bookkeeping cost 190 ticks per frame, each VDP data port
write 450 SH-2 cycles (the game rewrites its 120-word status bar every
update), each interpreted instruction about 1,000, and video conversion
620–690 ticks on update frames because unchanged status bar words and the
whole sprite table were converted again. Translated code made 0.46
out-of-line memory helper calls and 0.30 break tests per instruction.
See [EXP-0025](../research/experiments/EXP-0025/README.md).

## D-029 — Inline work RAM access, changed-contents tracking and frame pacing bring the route's gameplay to full speed

**Host and Saturn emulator.** Translated code now tests a memory address
inline and reads or writes work RAM directly; a helper access that must end
the block clears the block's cycle budget instead of being tested for
after every instruction. Line events of a merged slice are applied in
closed form and a slice runs to the end of the frame when nothing needs a
line of its own (6.0 slices and 16.7 interpreted instructions per frame,
from 9.0 and 24.3). VDP writes mark video data dirty only when it changes,
which cut conversion from 552 to 69 ticks per frame. Stage 1 emulation
fell from 3,034 to 2,115 ticks per frame with identical host and Saturn
state and identical per-frame video output. With frame pacing (a late
frame is handed to the VDPs without waiting for the display, or dropped
when they are still busy) the route's light gameplay runs at 100.1% and
its busiest section at 99.9% of full speed, from 84.9% and 51.1%; the
stage load remains at 42.9%. The SH-2 has no variable shift: `1u << n` and
shifts by a register count are library calls, replaced by table masks and
multiplies. See [EXP-0025](../research/experiments/EXP-0025/README.md).

The SoR1 World boot checksum runs inside a refresh in Mednafen when the
translator batches sixteen ROM words. Frame 20 fell from 8,476 to 1,013
CPU ticks with unchanged per-frame host traces ([EXP-0026](../research/experiments/EXP-0026/README.md)).

## D-030 — Transfer kernels, extended AOT coverage, division translation, and direct VDP2 map fast paths bring boot, stage load, and Stage 1 combat to 98.2–100.0%

**Host and Saturn emulator.** Expanding the AOT profile across boot, Stage 1,
and combat traces (`2,567` entry points), splitting `BasicBlock`s at kernel
`NEXT()` exit points, translating `DIVU.W`/`DIVS.W` with exact cycle timing,
batching decompression/DMA/YM2612 busy-poll/plane-strip/column-metatile paths
in [EXP-0026](../research/experiments/EXP-0026/README.md), and optimizing direct
VDP2 map/window sync brought every measured paced window in Mednafen to
98.2–100.0% (`boot 99.4%`, `title 99.7%`, `stage1 99.9%`, `load 98.2%`,
`busy 100.0%`, `combat 99.5%` with `step>3507 = 1`), with exact 1,920- and
2,580-frame host parity (`vdp=373BEA16`, `vdp=0CC2B1CC`) and `BENCH_VERIFY=1`
lockstep Saturn parity (`0` tile store mismatches, frame digest `283C8AA5`).
A 64 KiB Low WRAM nametable shadow (`0x00240000`) regressed boot (`99.1% ->
98.6%`) and combat conversion (`104 -> 113` ticks) because the SH-2 data cache
is write-through, so shadow writes stall on the 16-bit Low WRAM bus; direct
VDP2 VRAM writes with per-tile PND hoisting and `NBG3` blank skip won instead.

## D-031 — Absolute frame pacing with six refreshes of catch-up holds every route window at full speed

**Saturn emulator.** The refreshes still missing after D-030 came from about 40
burst frames: 64 KiB VRAM fills (3,900–7,900 ticks with the guest VRAM in Low
WRAM), sound driver initialisation, a bit-stream decoder, active-display VDP
port streams and scene-change conversions. Pacing could catch up by only one
refresh. It also re-based its schedule after each wait, so an overrunning
conversion lost a whole refresh. With an absolute schedule and up to six
refreshes of catch-up, the 2,580-frame paced route runs at `boot 100.2%`,
`title 100.0%`, `stage1 100.0%`, `load 100.0%`, `busy 100.0%` and
`combat 100.0%` in Mednafen. Emulation totals and digests were unchanged,
with 0 tile mismatches. Counted by VBlank interrupt (`SBD4` dumps), every window used exactly one refresh per frame (`boot 360/360` through `combat 660/660`). One refresh is about 3,507.09 FRT/128 ticks, not 3,507, so the older tick-based figure reads about 0.003% low. Each window displays 1–3 fewer frames than before.
See [EXP-0027](../research/experiments/EXP-0027/README.md).

## D-032 — Unmodified ymfm YM2612 synthesis needs about 11 SH-2s

**Host and Saturn emulator.** The game's YM2612, PSG and modelled DAC
writes were replayed through ymfm (BSD-3-Clause) and a project SN76489. The
result tracks Genesis Plus GX on the route: loudness r = 0.986. On the
master SH-2 in Mednafen, 120 combat frames cost 39,731 ticks per frame for
FM (11.3 refreshes) and 4,404 for the PSG (1.26). Mixing and sound RAM
writes cost 0.17 refreshes. The Saturn samples matched the host digest
`B820BA8D`. Real-time FM needs about a 15× cheaper core, for example a lower
output rate, skipping silent operators and code that fits the cache, or
SCSP FM register translation. See
[EXP-0028](../research/experiments/EXP-0028/README.md).

## D-033 — The SCSP's own FM can play the YM2612 music for about 0.2 refresh of SH-2 time

**Saturn emulator.** Each YM operator maps to one SCSP slot playing a
short-wave sine loop. Operator stages are six slots apart, so the sound stack
carries modulators within the sample. Feedback reads the slot's own last two
outputs. Modulation levels are `MDL` 13 for operators and `FB + 4` for
feedback. YM pitch, levels and key-scaled rates are converted on the SH-2.
In Mednafen this took 739 ticks per frame on average (max 1,064), against
44,703 for software synthesis. For combat-route audio, loudness agreement
with Genesis Plus GX was r = 0.803 (ymfm r = 0.818). Brightness was 0.542
(ymfm 0.739). FM alone against ymfm reached loudness 0.912 and brightness
0.975. See [EXP-0029](../research/experiments/EXP-0029/README.md).

## D-034 — The port plays the game's sound on the SCSP; the master SH-2 stack is small

**Saturn emulator.** A `sound_write` callback reports each YM2612 and PSG
write from both the bus and the native YM kernel. The kernel's log is
identical to the interpreter's, timestamps included. Each frame,
`saturn/port/saturn_sound.c` passes the writes and the Z80 DAC model's
samples to the SCSP translator. The 2,580-frame paced route kept exactly one
VBlank per frame in every window, with unchanged emulation digests. Its
sound tracked Genesis Plus GX over the route (loudness r = 0.974). Sound
costs up to 763 ticks per frame in combat: 340 for the DAC model and 420 for
translation, mostly DAC ring byte writes. A 2 KiB local array overflowed the
master SH-2 stack and corrupted work RAM, with the instruction and cycle
counts unchanged. See [EXP-0030](../research/experiments/EXP-0030/README.md).

**Saturn emulator, stack depth (EXP-0041).** A watermark in every bench
build fills the master stack below the stack pointer, down to `0x06002000`,
early in `main` and finds the deepest changed byte after the route. Over the
2,580-frame route the deepest use was 1,320 bytes in the exact bench, 1,372
profiled and 1,404 with the sampler's interrupt: at most 17% of the 8 KiB
between `0x06002000` and `0x06004000`. Yaul's linker script reserves that
range for the master stack and nothing else lives there. A 2 KiB buffer on
top of that would still fit, so EXP-0030's overflow account is in doubt.
See [EXP-0041](../research/experiments/EXP-0041/README.md).

## D-035 — FM changes must follow the DAC ring's clock; the sound CPU can sequence them

**Saturn emulator.** When FM changes reached the SCSP at each frame's flush
and DAC samples played on the ring's own clock, drums trailed the music by
about 10–33 ms and the gap wandered. A 136-byte 68000 program on the sound
CPU applies timed register writes queued by the SH-2. It reads the time
from a silent slot at OCT 7, whose 16-bit address wraps every 512 samples
and steps every 32. That puts FM, PSG and DAC on one timeline: drums and
bass agree within about 1 ms, and the paced route's digests, speed and step
cost are unchanged. Steering the ring's lead by at most 8 samples a frame,
and jumping forward only to a low lead after a late frame, cut timeline
jumps from 29 to 4. See
[EXP-0031](../research/experiments/EXP-0031/README.md).

## D-036 — The SH-2's DAC cost is per-sample call overhead; the sound CPU can fill the ring

**Saturn emulator.** About 207 DAC runs per combat frame cost the master
SH-2 about 1 tick each through the C call chain. The sound RAM store was
about 12 ticks per frame of that. The 68000 fills the DAC ring from 2-byte
runs at about 31% of its time on mdrt's core, and keeps up in Mednafen. A
batch call on the SH-2 cut combat from 2,318 to 2,168 ticks per frame.
Yaul's linker script aligns `.bss` to 1 KiB, so a few bytes of code can
cost 2 KiB of High WRAM. See
[EXP-0032](../research/experiments/EXP-0032/README.md).

## D-037 — The sound CPU can play the Z80 driver's DAC samples

**Saturn emulator.** A 68000 program reproduces md_dac's DPCM decoding and
write timing from play requests and an image of Z80 RAM. Its C reference
matched md_dac's values over 8,036 writes, each within two ring samples.
The 68000 matched the reference byte for byte. With its state in registers
and an unrolled loop, the busiest sample costs about 40% of the sound CPU
on mdrt's core, and Mednafen keeps up. The master SH-2's sound cost in
combat fell to about 100 ticks per frame (1,656 against 1,553 without
sound). See [EXP-0033](../research/experiments/EXP-0033/README.md).

## D-038 — The BIOS does not save MACH/MACL around SCU interrupts

**Saturn hardware.** The BIOS dispatcher for SCU interrupts (vectors
`0x40`–`0x5F`, handlers registered with `SYS_SETSINT`, as Yaul does for
VBlank, SMPC and DMA) saves r0–r7, PR and GBR, but not MACH/MACL. Yaul's
handlers multiply. An interrupt between a multiply and the read of its result
corrupted the port's emulation at random on the console, in two of five
runs, and never under Mednafen. Wrapping every SCU handler to save MACH/MACL
gave three of three exact runs. Also on hardware: an SNDON sent once is not
always seen running within 0.1 s; the port waits for the sequencer and
retries. See [EXP-0034](../research/experiments/EXP-0034/README.md).

## D-039 — The later games run in the host runtime and need 1.5 to 3 times the first game's 68000 work

**Host runtime, interpreter, USA cartridges.** The second and third games
boot, reach Stage 1 and play for 9,300 frames in `run_mdrt` with no fault
and no Z80. Ordinary Stage 1 fights execute 4,600–7,600 non-idle 68000
instructions per frame, against 2,500–3,200 for the first game's fights
and 4,070 for its police special; a full frame is about 11,000. One stage
executes about as much distinct code as the first game's (8,632 and 9,308
instruction addresses against 8,362), all of it in ROM. The runtime's
output for these games has not been compared with a reference emulator.
See [EXP-0042](../research/experiments/EXP-0042/README.md).

## D-040 — Native C routines can replace 68000 routines inside the running game and be proved equal

**Host runtime, second game, USA cartridge.** The interpreter calls a C
function in place of a `BSR`/`JSR` to a listed entry address. Five sprite
routines of the second game written this way leave registers, SR, work RAM
and bus writes exactly as the 68000 code does on about 4,000 captured
calls each, and the 9,300-frame route draws the same picture on every
frame. They remove 33–42% of the interpreted instructions per frame.
Registers that look like scratch are not: callers pass them further up, so
a native routine must reproduce every register. A 68000 long is only
word-aligned, so native code must not use 32-bit loads on the SH-2. See
[EXP-0043](../research/experiments/EXP-0043/README.md).

## D-041 — Native routines cost a fifth of the translated code on the SH-2

**Mednafen 1.32.1, full cache mode, second game.** One busy frame's 83
calls to five native routines (3,489 68000 instructions) take 18.1 SH-2
cycles per 68000 instruction cold and 9.3 warm; the translator's code for
the same calls takes 71.0 and 55.3. Keeping the 68000's condition codes
costs the natives 16–18% of their time. The figure omits the hook's table
lookup. Not measured on the console. See
[EXP-0044](../research/experiments/EXP-0044/README.md).

## D-042 — SoR2 gameplay and music account for most of the busy master step

**Confirmed, Saturn emulator.** On the USA cartridge's five-native route
build, the crowded street spends 3,273 of 6,413 step ticks in the Stage 1
update and 1,192 in the guest music driver. The six-object group takes
1,691 ticks inside the update. The separate animation and sprite pass
takes 456. The alley gives 3,156, 1,228 and 464 ticks for update, music
and sprite pass. Two Mednafen 1.32.1 full-cache runs reproduced the same
screen and all 900 work-RAM checks. [Phase timings and limits](../research/experiments/EXP-0048/phase-audit.md)

## D-043 — The second game's music driver runs as native C, exact, for a quarter of its cost

**Confirmed, Host (equality) and Saturn emulator (cost).** The USA
cartridge's sound driver is self-contained: its two per-frame entries
(`$040000`, `$040004`) restore every register and share three work RAM
bytes with the game. Rewritten as native C (top level, FM, PSG and sample
channels), they equal the 68000 code in work RAM, stack, cycles and the
timed sequence of sound-chip writes on replay, on the 9,300-frame route and
on soaks that request every sound number (63,860 and 215,760 frames);
paths that never ran hand over to the 68000 code. In Mednafen 1.32.1 full
cache mode the step falls by 820–880 ticks a frame (the 68000 driver cost
1,140–1,240): the crowded street goes from 163% to 138% of a frame, the
alley from 156% to 130%, and the quieter fight to 83% (full speed). Not
measured on the console; nothing was listened to. See
[EXP-0049](../research/experiments/EXP-0049/README.md).

## D-044 — The second game's remaining cost is spread thin; the VDP write FIFO model was a tenth of it

**Confirmed, Host and Saturn emulator.** With the music driver native, a
per-routine profile of the Saturn build shows the native routines are
cheap (the sprite pass, half the game's instructions, costs 266 ticks of a
3,507-tick frame) and the time is in the 68000 code still translated,
about 50 routines none above 18%, and in VDP port writes. Twenty-five more
native routines (49 entries) take the crowded street from 138% to 116% of
a frame. A data port write during active display cost about 1,000 SH-2
cycles in the exact model of the VDP's write FIFO; the relaxed timing
modes now leave that model out (a deliberate difference from the Mega
Drive, decided 2026-11-27), which with a direct colour RAM DMA brings the
street to 109% and the alley to 102%. The first game's routes do not
depend on the FIFO model. See
[EXP-0050](../research/experiments/EXP-0050/README.md).

## D-045 — The second game's Stage 1 route averages under a frame in the emulator with 53 native routines

**Confirmed, Saturn emulator (Mednafen 1.32.1, full cache mode).** With
the player's main handler and stand/walk state and the two enemy walk
handlers native (53 entries in all), the USA cartridge's 9,000-frame Stage
1 route costs 98% of a frame in the crowded street, 91% in the alley and
65% in the quieter fight (step plus conversion), against 234%, 226% and
147% for the translated game. The alley and the quieter fight run at full
speed; the street at 95.5%, because single frames still go over. Non-idle
68000 instructions a frame are about 310 / 200 / 235, from 7,179 / 4,605 /
7,131. The native code covers what this route runs: other characters,
enemies, moves and stages still run as translated 68000 code, and nothing
is measured on the console. See
[EXP-0051](../research/experiments/EXP-0051/README.md).

## D-046 — System-wide video, AOT-profile, VDP/bus and direct-sound speedups bring the second game's Stage 1 route to 100% pacing in Mednafen

**Confirmed, Host and Saturn emulator (Mednafen 1.32.1, default & full cache modes).**
With the 53 native routines in place, most remaining frame time sat in video
conversion, stale native-covered entries evicting live AOT blocks, generic VDP/bus
dispatch and sound driver bus callbacks rather than unrewritten 68000 logic. Four
isolated changes — column-strip VDP1 packing and tight window/hscroll bounds in
`saturn_video.c`, a native-aware AOT profile (`sor2_aot_profile_natives.txt`),
exact SH-2 `dmulu.l` bus reciprocals + aligned VDP copies + `nat_w16`
`quick_write16`, and direct `fast_md` sound device access in `sor2_snd*.[ch]` —
reduced full-cache Street cost from `2804 Step/F + 630 Conv/F` (`628` VB,
`97.9%` of budget) to `2610 Step/F + 298 Conv/F` (`600` VB, `82.9%` of budget)
and Alley from `2748 + 454` (`91.3%`) to `2528 + 200` (`77.8%`, `MAX` `6266` to
`3958`). Every gameplay window hits 100% pacing in both cache modes with
`CHECKS 900 ALL OK`, `TILES BAD 0`, byte-identical `WRAM 3CE1334A`, and `NATIVE
PARITY OK` / `PARITY OK` across `exact`, `transfer`, and `bulk`. Real-Saturn
hardware cost remains **Hypothesis** pending console testing. See
[EXP-0052](../research/experiments/EXP-0052/README.md).

## D-047 — Physical Saturn hardware runs SoR2's 53 native routines within 2% of Mednafen full-cache speed, while off-route gameplay and SoR2 banked PCM expose the remaining gaps

**Confirmed, Saturn hardware (`2c7ad78`, Satiator + 4 MiB extended RAM cartridge).**
`SOR2-BENCH` reproduced `WRAM 3CE1334A`, `VDP2 MAPS 9C7EB20B`, `TILES BAD 0`, and
`CHECKS 900 ALL OK`, proving 4 MiB extended RAM cart + Satiator operation on real
hardware. Unlike SoR1's 736 KiB AOT build (`1.37×–1.61×` hardware penalty in
`D-034`), SoR2's native C `STEP/F` ran within `1.5%–2.1%` of Mednafen full-cache
(`2,662` vs `2,610` in Street; `2,580` vs `2,528` in Alley), while `CONV/F` was
`1.39×–1.49×` higher (`415` vs `298` in Street). Free play on `SOR2-PLAY`
through Stage 1's Jack fight revealed two structural blockers: (1) any code or
player/enemy state outside the 9,300-frame `R/RB` route falls out of the
6,000-insn AOT profile (`sor2_aot_profile_natives.txt`) and/or declines from
`$00B4CC`/`$00BD06`/`$00DD8A` straight into the uncached C interpreter, and
(2) `src/mdrt/md_dac.c` hardcodes SoR1's `0x019B` 9-sample Z80 table, whereas
SoR2 uses table base `0x01BF` plus `$6000`-banked 68000 ROM PCM streams (`$85+`
for drums, Axel voices, and enemy deaths), muting all PCM while `ym_scsp.c` also
drops YM2612 LFO (`$22`/`$B4`). See
[EXP-0053](../research/experiments/EXP-0053/README.md).


## D-048 — The second game's Z80 driver keeps most samples in 32 KiB ROM banks and turns the DAC on itself

**Confirmed, Host; Confirmed, Saturn emulator (Mednafen 1.32.1) except `$8B`/`$8C`.**
The second game's DAC driver is the first game's with the table at `$01BF`
and a loop that steps the 32 KiB ROM window by the per-bank sample counts at
`$0010`; requests `$8A` up read tables at `$8000` in banks from ROM `$060000`.
Its 68000 never writes YM `$2B = $80`: the Z80 does on every request, and
sets `$B6 = $C0` for requests `$86` up. The model now finds the layout in the
driver's code, the Saturn caches banked samples in sound RAM from `0x20000`,
and the port applies the driver's own YM writes. Two writers spoiled the cache until fixed: the sound CPU's
ring wrap copied 65,536 bytes when its spill count was 0 (a bug since
EXP-0033), and the 100-step SCSP DSP program the BIOS leaves running writes
its ring buffer from about `0x30000` (now cleared). Mednafen: drums, voices
and death cries sound and the cache matches the ROM; banked samples play
about 5% high (the Z80's ROM-window waits, not modelled). See [EXP-0054](../research/experiments/EXP-0054/README.md).

## D-049 — Wider AOT coverage cuts SoR2 alley combat step time by 6%

**Confirmed, Host and Saturn emulator.** The new 600-frame fight in
[EXP-0056](../research/experiments/EXP-0056/README.md) exercised 47 entry
addresses absent from the EXP-0052 profile. Reweighting the same
6,000-instruction budget cut interpreter work per frame from 29.27 to 20.00
in the main loop and 9.01 to 4.46 in calls from native code. Mednafen full
cache measured 2,753 → 2,587 mean and 5,125 → 4,643 maximum step ticks
during the new fight. Both builds held 600 refreshes there and passed all
960 WRAM checks. The route covers the alley before Jack.

## D-050 — Profile coverage caused most of the slowdown by Jack; the object pass now hands back on linked objects

**Confirmed, Host and Saturn emulator.** A searched 14,160-frame replay
([EXP-0057](../research/experiments/EXP-0057/README.md)) reaches Jack, a
Stage 1 enemy type (`$0C`, spawn record `$1F0F34`), on screen from frame
13,556. In Mednafen full cache, EXP-0056's profile ran the walk to him at
6,327 step ticks/frame (about half speed) and his first 600 frames at 5,258;
about 300 68000 instructions a frame ran interpreted. Tracing the route's
frames 9,601–14,160 into the profile (117 new entries, same 6,000-instruction
budget) brought them to 3,212 and 3,380, with all 1,416 work RAM checks
passing. What remains in Jack's window is translated code: the native object
pass `$020BDC` hands itself back whenever an object has bit 0 of byte `+$32`
set (`$01101A` then places the object at `+$34` relative to it), and the
native background scroll `$003162` covers only the handler at `$003218`.

## D-051 — With the object pass's linked-object path native, the route to Jack runs at full speed in the emulator

**Confirmed, Host and Saturn emulator.** `$01101A` positions an object's
linked object (`+$34`, when byte `+$32` bit 0 is set) from frame records in
a per-animation-set table at `$011024`: X, Y and flag bytes indexed by the
holder's `+$0E` and `+$18`; flag bit 3 lowers it one unit, bit 4 turns it,
a zero entry or negative flags hide it. Made native and called as C from
the object pass, with `$003162`'s section 4–10 scroll handlers, it removes
the hand-backs behind EXP-0057's interpreter work: in Mednafen full cache
the walk to Jack runs at 2,837 step ticks/frame (full speed) and Jack's
first 600 frames at 3,113 (618 refreshes). EXP-0056's profile is then faster
than EXP-0057's larger one, whose extra entries covered the pass's 68000
body. See [EXP-0058](../research/experiments/EXP-0058/README.md).

## D-052 — A native hand-back that waits for a frame stops the CPU; the lounge hang was one

**Confirmed, Host and Saturn emulator.** A native routine called from
another native routine's C that hands itself back (`nat_decline`) runs the
68000 routine inside the outer native call, where code cannot wait for the
vertical blank. `$00DE6A` did so on a stage section change, and at the change
from the lounge (section 8) to section 10 the new section's script waits for
a frame (`$00F6D0` → `$001A18`): the nested run stopped at `$001A52` after a
million instructions and the CPU faulted, which froze free play on the
console. `$00DD8A` now hands itself back at entry in that case. A 22,320-frame
route through the lounge faults at frame 22,272 before the fix and runs to
the end with all 2,232 checks after it. See
[EXP-0059](../research/experiments/EXP-0059/README.md).

## D-053 — Native routines can hand the rest of themselves to the 68000 code part way

**Confirmed, Host, Saturn emulator.** Enemy code calls a one-frame hit-stop
(`$001A5E`, from `$00E6A2` and `$00E816`); run inside the native group
runner's call it stopped the CPU in the Stage 1 boss fight (console fault
screen PC `$001A70`, A7 `$FFFFFFEE`, reproduced on the host). A native
routine called by the interpreter's hook or translated code may now set
`native_handoff_pc` with the 68000 state of that point and return its time
so far; the caller writes the return address into the routine's slot and
continues there as ordinary code (`nat_rest`). `$00DD8A`, `$010AF0` and
`$00B4CC` hand off at a non-native handler's `JSR (A0)`. The code after a
hand-off must be in the translation profile: without it Jack's window cost
4,380 step ticks a frame in Mednafen, with it 2,920. See
[EXP-0060](../research/experiments/EXP-0060/README.md).

## D-054 — The Z80 driver's `$1FF6` holds the music's drums back while a voice plays

**Confirmed, Source emulator and Host.** The second game's Z80 driver writes
the sample index to `$A01FF6` when it picks up a request of index 5 or more
(every voice and cry) and 0 when that sample ends; the 68000 voice request
sets `$FFA52D`, the music's sample channel skips its drum while that is set,
and the driver clears it in a VBlank where `$A01FF6` reads 0. mdrt never set
`$A01FF6`, so the next drum cut the voice. The DAC model now keeps that byte
on its own timeline, which must count the ROM window's waits (6 T-states a
nibble, 3 a repeat) and the Z80 stopping while the 68000 holds its bus (about
4.5% of the time); without them a voice ended 0.7 frame early. On EXP-0057's
route, up to where the game itself diverges from the reference (frame
5,238), mdrt and Genesis Plus GX now make the same 159 sample requests and
hold `$FFA52D` equal on every frame; all 45 voice spans end within 0.15
frame. A cut sample also keeps its last frame on the host and the Saturn.
See [EXP-0061](../research/experiments/EXP-0061/README.md).

## D-055 — Native routines must charge the bus refresh before their device accesses

**Confirmed, Host.** The native and plain runs of two bot routes parted for
good because one frame lagged in one run only: the main loop finished the
frame's work within 44–86 cycles of the vertical interrupt in the plain run
and after it in the native run. A native routine charged the 68000's bus
refresh delays (2 cycles per 128) only after it returned, so its device
accesses saw a time without the refreshes due so far: the sound driver's
YM2612 busy polls spun more and its call took 226 cycles longer in a heavy
frame. `nat_spend` now charges the refreshes due before each access, a
DMA or FIFO wait folds the deadlines it spans into one delay as on the
interpreter, and 68000 code run by a native has the refresh on. Native runs
are still a few dozen cycles late per frame: the original takes each
refresh at the next instruction start (5.0 cycles after the deadline on
average), which a native routine does not know. Without the refresh the
native routines are exact on both routes. See
[EXP-0063](../research/experiments/EXP-0063/README.md).

## D-056 — The conversion wrote what the VDPs were reading; now it writes only what they are not

**Confirmed, code reading and SDK disassembly; Observed, Saturn emulator.**
With `vdp1_sync_interval_set(0)` Yaul runs the VDP1 in automatic mode: it
redraws the whole command table every field, and `vdp1_sync_cmdt_put`
DMAs a new table at once, not at a VBlank. `vdp2_sync` defers only the
register buffer to the VBlank-in handler; tile, map, line scroll, color
and backdrop writes took effect at once, mostly during the display. So a
field starting between a frame's tile upload and its table drew the old
table with the new tiles (4.6% of conversions crossed a VBlank in
Mednafen on a bot route), and line scroll tables changed below the beam
while the other scroll values waited for the VBlank. The conversion now
uses two VDP1 tile stores (the new table points at the one just written),
queues changed map entries, VDP2 tiles, colors and the backdrop for the
VBlank-in callback (before Yaul's register commit), puts a uniform
horizontal scroll in the scroll registers, and writes full map rewrites
and per-line scroll into second copies selected at the commit. Final work
RAM, `VDP2 MAPS` and the final frame's video digest are unchanged; Mednafen
speed is 0.4–1.4% lower on the bot routes. See
[EXP-0064](../research/experiments/EXP-0064/README.md).


## D-057 — The sound queue stalled where the sound CPU's clock passes 2^31

**Confirmed, host (68000 core) and Saturn emulator; Supported, Saturn
hardware.** The sequencer keeps time in wave samples of its clock slot (128
per SCSP sample) in 32 bits and tested an entry with `sub.l d5,d3; bgt.s`, a
signed comparison of the two times rather than the sign of their difference.
They disagree only where the clock passes 2^31 wave samples, 16,777,216 SCSP
samples (380.4 s) after the sound CPU starts: an entry timed in the last
32-sample clock step before it is never due again (for 761 s), and the FIFO
queue stops behind it. Then each frame waited 4,096 samples for room. Whether
a run stalls depends on its length and on where a frame's write time falls,
so only some images stalled. The test is now `neg.l d3; bmi.s`; the SH-2
waits at most 64 samples a frame and resends every slot after a drop. See
[EXP-0065](../research/experiments/EXP-0065/README.md).
## D-058 — Cold translated code runs from Low WRAM; the whole profile fits

**Confirmed, Saturn emulator and host.** The translated code is emitted
hottest first and dispatched through one table, and no region calls
another, so regions can live anywhere. `aot_recomp --hot-insns` puts the
blocks after the first N instructions into regions of their own, linked in
Low WRAM by `saturn/port/aot_cold.x`, stored on the disc as `COLD.BIN` and
loaded at boot. In the second game's images 6,000 of 9,000 translated
instructions (474 KiB) now sit at `0x00280000`, High WRAM keeps about
240 KiB below its limit instead of 5.5 KiB, and the budget covers the whole
profile. In Mednafen full cache the split alone made the hot loop up to
57 ticks a frame faster (denser hot regions, likely; one window 4 slower),
and the 9,000 budget cut 39–205 more: the bot routes' windows ran at
88.8–98.7% speed and now
at 90.5–99.1%, every window under the frame budget on average. Translated
code still ends every run as the interpreter does (parity in all three
timings), so the route check tables made at 6,000 hold. The first game's
images fit again at 6,000 in every timing. On the console (merged image
`1640842`) the route passes every check, and its frames are 1.017–1.021
times Mednafen's, the same as before the split, so the cold code costs
nothing extra there (D-059). See
[EXP-0066](../research/experiments/EXP-0066/README.md).

## D-059 — Mednafen's full cache emulation predicts the console's SH-2 costs

**Confirmed, Console.** The `HW-COST` microbenchmark (EXP-0035 BIN
`3b77bac1…`) ran on the console on 2026-11-28. Every one of its 24 rows
is within 0–10% of Mednafen 1.32.1 with `-ss.dbg_cem full`, and most are
0–4% slower. Code from Low WRAM costs 8.01 cycles an instruction from cold
lines (Mednafen 8.00, 56 cycles a line), High WRAM 1.93 (1.88), and cached
code 1.00. A load that hits costs 1.50, as in Mednafen. The largest gap is
VDP2 VRAM stores (5.15 against 4.69). Emir and Mednafen's default mode
charge nothing for code fetch, and Emir undercharges data access too
(Mednafen's two modes agree on it), so neither predicts console timing. This is consistent with the route benchmark's
console frames being about 2% slower than Mednafen full's since EXP-0064.
See [hwcost.md](../research/experiments/EXP-0035/hwcost.md).

## D-060 — The whole game plays correctly on the Saturn image; Stages 2–8 run interpreted

**Confirmed, Saturn emulator and host.** EXP-0062's coverage bot, with the
life held, plays all eight stages to the ending in three styles (166,000–
174,000 frames, no fault). Each route as a Saturn benchmark image in
Mednafen 1.32.1 with full cache emulation ends with the host's final work
RAM. Stage 1 runs at 96% speed, but Stages 2–8 run at 17.5–87% (window
means up to 20,064 ticks a frame), because their slow stretches run
900–2,000 interpreted 68000 instructions a frame at about 2,000 SH-2
cycles each: the translation profile was trained on Stage 1 only.
Per-frame records come back from Mednafen's save state (`BENCH_FRAMES=1`,
`-autosave 1`). See [EXP-0067](../research/experiments/EXP-0067/README.md).

## D-061 — A whole-game profile brings every stage to 82–100% speed; an interpreted instruction costs 2,000 cycles

**Confirmed, Saturn emulator and host.** Block entries traced over EXP-0067's
three whole-game routes make the second game's profile. At the same
9,000-instruction budget (4,000 hot) the translated blocks cover 98.6% of the
executed 68000 instructions, against 66.2% with the Stage 1 profile. Parity
holds in every timing and over all three whole-game routes. In Mednafen with
full cache emulation every stage now runs at 82.1–99.7% (was 17.5–87%),
refreshes per route fall by about half, and every route ends with the host's
work RAM. Fitting each frame's Saturn step time to the host's counts (R² 0.82)
gives about 20 cycles per translated instruction and 2,000–2,350 per
interpreted one, so the remaining interpreted instructions (about 30 a frame
on average, up to 150) are the largest single cost left. See
[EXP-0068](../research/experiments/EXP-0068/README.md).

## D-062 — The third game does 10–17% more 68000 work than the second, and its music runs on the Z80 (corrected: on the 68000)

**Confirmed, host.** The host runtime plays the third game's title, attract
demos and Stage 1 without a fault. Its frame wait (`$0011B8`, `TST.B
$FFF501.w; BNE.S`) has the second game's form and is already fast-forwarded.
In steady play of six attract-demo stages it runs 6,851 busy 68000
instructions and 84,807 busy cycles a frame, against 5,928 and 72,653 for the
second game's Stage 1 demo and 76,911 cycles over the second game's whole
game; it writes the VDP data port 1.7–2.6 times as often and moves 1.5–2.1
times the DMA bytes, without the second game's large DMA spikes. Its Stage 1
street fights are lighter than the second game's. The 68000 writes the YM2612
4 times in 60,000 frames: the music driver is the Z80 program it loads at
boot. It uses per-cell and per-line horizontal scroll, no window plane, a
3 MiB ROM and no SRAM. EXP-0068's cost model puts it at about 64% speed with
the second game's coverage and no natives, and 84–87% fully translated (Modelled).
See [EXP-0070](../research/experiments/EXP-0070/README.md).

**Corrected, 2026-12-26 (Confirmed, code and host runs, `M4.1a-ref`): the
music runs on the 68000, not on the Z80.** The driver at `$1A8000` reads the
songs and effects, works out every FM register value and writes the PSG
itself. The Z80 program only copies the FM values to the YM2612 and plays
samples. The four YM2612 writes above came from a stalled driver: it hands
over a block of FM values and waits until the Z80 clears a flag (`$0004`), and
`run_mdrt` has no Z80. With the flag cleared each frame, the 68000 handed
over FM notes in 5,999 of 6,000 frames of play. So the load figures above are
too low: in that run the driver took 13,743 cycles a frame in play and 8,711
in attract, against about 530 when stalled (USA, exact timing). The figures
above were not measured again. See
[the *SoR3* reference](../research/m4.1a-sor3-ref.md#sound) (`claims.py driver`).

## D-063 — Four cuts bring 22 of 24 whole-game windows under the gate's mean

**Confirmed, Saturn emulator and host.** On top of EXP-0068 the second game
now translates `ORI`/`ANDI`/`EORI #,CCR`, `ABCD`/`SBCD` and native entries
(untranslated instructions in a heavy stretch 23 → 8.8 a frame), keeps its
guest VRAM in High WRAM with an 860 KiB cold-code area in Low WRAM, ends
`$1FF6` voice plays in one step (decode steps 65.6 → 1.9 a frame), and runs
the line-scroll handler at `$003448` natively (about 10% of the worst
window). Every gate and replay passes, and every route ends with the host's
work RAM. The whole-game windows' means fell by 280–720 ticks; 22 of 24 are
at or under 3,400 (`air` Stage 7 3,512 and Stage 3 3,424 miss), and
frames/refreshes is 94.7–100%. A host trace must link the transfer test
point table to stay on a route. See
[EXP-0069](../research/experiments/EXP-0069/README.md).

## D-064 — Translating the interrupt code's SR writes brings every whole-game window under the gate's mean

**Confirmed, Saturn emulator and host.** The second game's slow frames
have the same profile as its average frames: they do more of everything.
So the steady cost is what to cut. The largest piece was the interrupt
code's DMA uploads, which still ran in the interpreter (about 25
instructions a frame). Translated code did not handle their SR writes or
`RTE`, and a run that stopped at a static test point inside a block went
on in the interpreter. In transfer timing the translator now translates
`ORI`/`ANDI`/`EORI #,SR`, `MOVE <ea>,SR` and `RTE` as block ends that write
SR as the interpreter does. It also splits blocks at their static test
points. Exact and bulk code and the test point table are unchanged, and
parity passes on every route. Interpreted instructions in `air` Stages 7–8
fall from 26.6 to 7.3 a frame. In Mednafen every window fell 170–320
ticks, and all 24 whole-game windows are at or under 3,400 (worst `air`
Stage 7, 3,241). The routes still lose 0.9–1.8% of their refreshes to slow
frames. See [EXP-0071](../research/experiments/EXP-0071/README.md).

## D-065 — Region entries are cheap: joining regions along hot dynamic exits saves no time

**Confirmed, Saturn emulator and host.** A sample put the second game's
dispatch functions at about 14% of `air` Stage 7, and 37 of its 55 region
entries a frame were returns or jumps through registers or tables into
another region. Joining regions along an edge profile of those exits halved
the entries (58 → 27 a frame with the image's layout) with identical
emulation, but timed no faster in Mednafen: joined regions of up to 1,600
instructions made nearly every whole-game window 6–50 ticks slower (far
jumps 575 → 2,025), and joins of 400–600 instructions came out within about
15 ticks of no merge. The change was reverted. Bigger region functions cost
the SH-2 more than region entries do. See
[EXP-0072](../research/experiments/EXP-0072/README.md).

## D-066 — The sound driver's register writes in one call save 60–87 ticks in every whole-game window

**Confirmed, Saturn emulator and host.** The second game's sound path was
about 12% of `air` Stage 7, spread over six calls of about 200 SH-2
cycles for each YM2612 register write (30.7 bytes a frame) and a 64-bit
pitch division for every PSG channel in every frame. One native call per
register write with the same accesses and times, the bus request straight
to its handler, a PSG pitch cache and timing only a frame's first sound
write left emulation unchanged on every route and made every whole-game
window 60–87 ticks faster (worst now 3,154). See
[EXP-0073](../research/experiments/EXP-0073/README.md).

## D-067 — In Mednafen a present slave SH-2 slows every master access that leaves the cache

**Confirmed, Saturn emulator.** With the slave in Yaul's idle loop or
parked in `SLEEP` with its cache on, Mednafen 1.32.1 (full cache) charges
the master about 0.5–1 more cycle per High WRAM or VDP2 access and 1.3–2.1
per Low WRAM access that leaves the cache: line fills, cache-through reads
and every store. Cache hits and sound RAM stores cost the same. So the
slave's 11% (EXP-0055) follows the master's bus traffic, and no slave setup
avoids it. The mechanism in the emulator was not found. See
[EXP-0074](../research/experiments/EXP-0074/README.md).

## D-068 — The Z80 bus request without a call saves 62–87 ticks in every whole-game window

**Confirmed, Saturn emulator and host.** Since EXP-0069 the DAC model's
`$1FF6` timeline almost never walks a sample, yet every Z80 bus request and
release still went through the bus decode, `md_system_set_busreq`,
`md_dac_bus` and `flag_sync` with 64-bit time arithmetic, about 40 times a
frame. 98.7% of requests find nothing due. Handling those and every release
inline left emulation unchanged and made every whole-game window 62–87
ticks faster (worst now 3,072). See
[EXP-0075](../research/experiments/EXP-0075/README.md).

## D-069 — Interrupt checks that take nothing and calls into code with no block cost 36–70 ticks a window

**Confirmed, Saturn emulator and host.** Every translated SR write raised an
interrupt check that ended the run, and only 58 of 1.07 million found an
interrupt to take; and the frame-wait poll, left untranslated, made the run
loop compute a budget and call translated code for nothing several times a
frame. Raising the check only when an interrupt is ready, and skipping the
call at PCs known to have no block, cut calls into translated code from 16.9
to 9.2 a frame with emulation unchanged, and every whole-game window became
36–70 ticks faster (worst now 3,006). See
[EXP-0076](../research/experiments/EXP-0076/README.md).

## D-070 — An inlined DMA made every VDP control write pay a large prologue

**Confirmed, Saturn emulator and host.** `md_vdp_ctrl_write16` inlined the
DMA copy loops, so each of about 41 control writes a frame saved eight
registers and set up a 72-byte frame, though most only set a register or an
address. Moving the DMA start out of line, rewriting the sprite table
compare with local pointers (aliasing had made it about 19 instructions a
word) and storing DMA words only where VRAM changes (69% are unchanged) left
emulation unchanged and made every whole-game window 34–41 ticks faster
(worst now 2,968). See [EXP-0077](../research/experiments/EXP-0077/README.md).

## D-071 — Only unpaced BENCH_VERIFY runs check the picture; a line scroll shadow saves nothing

**Confirmed, Saturn emulator.** `BENCH_VERIFY=1` digests each frame's video
output into `VSEQ`. In a paced run a late frame is handed over without
waiting for its VBlank commit, or dropped, so the sequence moves with
conversion time (EXP-0078: `39A8CB84` → `272D43E6`, `5207C16F`). Unpaced runs
wait for every commit: four Stage 1 images, with and without a 300-tick wait
added to every conversion, all gave `D3B6AC3D`. An unpaced run's capture
reaches about 19 GB, so `tools/saturn/bench_vseq.py` reads the digest from
the save state. Separately, writing the line scroll tables only where a line
changes saved nothing (most lines change while scrolling) and was reverted.
See [EXP-0078](../research/experiments/EXP-0078/README.md) and
[EXP-0079](../research/experiments/EXP-0079/README.md).

## D-072 — Compare-before-store loses where the destination is not cached

**Confirmed, Saturn emulator.** Storing a VDP1 sprite command word only where
it differs from the command list in High WRAM made every whole-game window
30–41 ticks slower: the list is not in the cache, so each compare is a line
fill, which costs about as much as the store it saves. Storing all eight words
from registers instead of copying a stack-built command was 1–4 ticks faster.
(EXP-0077's compare-before-store of DMA words gained because its destination,
the guest VRAM copy, is read anyway.) See
[EXP-0080](../research/experiments/EXP-0080/README.md).

## D-073 — In Mednafen a slave job cannot repay the cost of a running slave

**Confirmed, Saturn emulator.** Building SoR2's VDP1 sprite list on the
slave SH-2 (mode C) while the master converts planes and scroll, against the
stopped slave (A) and an idle slave (B) in one executable: on the air route
in Mednafen full cache, B − A costs the master +293.6 step and +20.1
conversion ticks a frame, and C − A +2,533 refreshes (+1.45%). The list build
can overlap at most min(build, planes), 42.7 ticks a frame; the slave builds
it 1.83 times slower than the master after purging its cache, an empty job's
round trip is 32.9 ticks, and the master's own conversion slows by a fifth
while the slave works. Emir charges nothing for a running slave and gains
15.9 conversion ticks a frame from the same split (2 refreshes over the
route). Picture, VDP1 tables, checks and work RAM matched in every mode. See
[EXP-0081](../research/experiments/EXP-0081/README.md).

## D-074 — Plane B's priority bit must reach the Saturn

**Confirmed, Saturn emulator (against the host runtime).** SoR2 sets plane
B cells high-priority in every stage, and in Stage 8 it draws the whole
playfield on high-priority plane B over a low-priority plane A backdrop.
Converting all of plane B to one NBG below plane A hid Stage 8's floor and
put Stage 2's bridge truss, Stage 5's railing and Stage 7's wall behind
what they cover on the Mega Drive. One NBG per plane suffices: NBG1 in
per-character special priority mode (SFPRMD) takes its priority's lowest
bit from the PND, so plane B low and high are 2 and 3; plane A low and the
low sprites share 2 and win the tie (the VDP2 draws sprites over NBG0 over
NBG1 at equal priority). No timing cost. See
[EXP-0083](../research/experiments/EXP-0083/README.md).

## D-075 — On the console a running slave slows the master, even asleep

**Confirmed, Saturn hardware.** `HW-DUAL` on a Saturn: with the slave
polling or working in its cache, the master's external accesses cost about
what Mednafen charges or more (`RD HI CT` +1.23 cycles, `WR32 HI` +0.74,
`MIX NORM` +0.21 against Mednafen's +0.84, +0.49, +0.17); the slave in
`SLEEP` costs as much as Yaul's idle loop; only `SSHOFF` restores the
master's speed (EXP-0035's console figures to ±0.01). The slave's own
external accesses are slower than Mednafen models (`WR32 HI` 6.71 against
the master's 3.81, `MIX NORM` +32%), and a handoff costs 326 cycles. So
Mednafen's dual-CPU penalty is real, D-073 holds on hardware, and no slave
job in the current port can repay the ~294 step ticks a frame of enabling
the slave. On the game the console charges more: Stage 1 with the slave
idle (`SOR2-S1-B`) runs +317.4 step ticks a frame (+13.2%) over the slave
stopped, against Mednafen's +272.7 (+11.5%). See [EXP-0082](../research/experiments/EXP-0082/README.md).

## D-076 — Yaul costs the port about 31 ticks a frame, all in interrupt handlers

**Confirmed, Saturn emulator** (Mednafen 1.32.1 full cache, which predicts
the console to about 2%). On the second game's Stage 1 route, Yaul's SCU
interrupt handlers take 30.7 FRT/128 ticks a frame (0.9% of the 3,507-tick
budget): VBlank-in 8.6, VBlank-out with the INTBACK issue 14.2, the SMPC
handler 5.5, DMA and sprite-end handlers 2.4. The 68000 step, the bus and
VDP emulation and the video conversion are the port's own code, and Yaul's
slave start leaves the slave's bus state controller as the BIOS sets it. So
the SDK is not what limits the port's speed. See
[EXP-0084](../research/experiments/EXP-0084/README.md).

## D-077 — Half the SH-2 cache costs the port more than on-chip RAM can save

**Confirmed, Saturn emulator** (Mednafen 1.32.1 full cache). On the second
game's Stage 1 route, two-way cache mode (2 KiB of cache) makes the 68000
step 398.8 ticks a frame slower (+16.8%). Moving the emulated CPU's state
into the 2 KiB of on-chip RAM that mode frees wins back 167.5, so the
68000 state's write-through stores cost about 170 ticks a frame, but the
port stays 9.8% slower than with the full cache. See
[EXP-0085](../research/experiments/EXP-0085/README.md).

## D-078 — Most of the port's visible slowdown was pacing, not speed

**Confirmed, Saturn emulator** (Mednafen 1.32.1 full cache). Under the
port's pacing a frame waits for its own VBlank before the next step starts,
so a single slow frame repeats a refresh and the frames after it are run
unseen to catch up: on the whole-game `air` route 11,275 refreshes show no
new frame and 10,256 frames are never shown. Starting the next step at once
after each hand-over (`PACING=2`) leaves 1,886 repeated refreshes and shows
every frame, at 0.5% of game speed. See
[EXP-0087](../research/experiments/EXP-0087/README.md).

## D-079 — The whole-game route's worst slowdown was three 68000 paths still translated

**Confirmed, Saturn emulator** (Mednafen 1.32.1 full cache). After
step-ahead pacing, half the refreshes lost on the `air` route came from a
few stretches, and sampling them named two background line-scroll handlers
of `$003162` (`$0032D6`, `$003354`) and the object pass `$020BDC`, which
handed itself back whenever a large object linked a small one. With the
handlers native, the heaviest stretch's step fell from 3,492 to 3,139 ticks
a frame (lost refreshes 490 → 178); with the pass also drawing linked
sprites, the worst stage area's lost refreshes per 1,000 frames fell from
104 to 52, and the next from 23.6 to 5.1. A long native call takes a
pending interrupt after it in transfer timing, so the pass change moves the
bot route onto another valid path (from frame 20,760). See
[EXP-0088](../research/experiments/EXP-0088/README.md).

## D-080 — The sound timeline's jumps were tuned for catch-up bursts that step-ahead pacing no longer runs

**Confirmed, Saturn emulator** (Mednafen 1.32.1 full cache). Each lost
refresh takes 736 samples from the DAC ring's lead. The timeline resumed at
900 samples after a forward jump to leave room for the old pacing's
catch-up frames; under step-ahead pacing none come, so the next lost
refresh jumped again. Resuming at the full 1,800-sample lead and steering by
up to 32 samples a frame cuts forward jumps on the whole-game `air` route
from 1,171 to 477 and underruns from 250 to 119, at the same latency. The
second game's worst remaining area (the line-scroll sway) has no single
cost left; its conversion's line scroll is about 47 ticks a frame. See
[EXP-0089](../research/experiments/EXP-0089/README.md).

## D-081 — The DAC ring ran dry far more often than the SH-2 counted, replaying 93 ms-old sound

**Confirmed, Saturn emulator and model.** The SH-2 counts an underrun only
when the lead is negative after a frame's release, so a frame late by less
than its own 736 samples let the ring slot play old ring contents (one ring,
4,096 samples or 93 ms, earlier) unseen. On the whole-game `air` route a
replay of the recorded frames finds the ring ran dry before about 1,600
flushes (8.3 s), against 119 counted. The sound CPU now fills the next 128
samples with the held value whenever the fill is under 64 samples ahead of
playback: 12,443 fills on `air`, same game run. See
[EXP-0090](../research/experiments/EXP-0090/README.md).

## D-082 — Most 68000 handlers that natives handed back can never wait for a frame

**Confirmed, host** (static check) **and Saturn emulator.** Natives handed
the rest of their work to 68000 code at any non-native handler, in case it
waited for a frame. Following every static path (`frame_wait_reach.py`):
all 22 player state handlers and 228 of the group runner's 268 handler
table entries never reach a frame wait; the two common hit handlers wait
only behind one bit test each. Running those inside the natives (and
handling the player's section edge flag and buttons-off byte) leaves the
game run identical and cuts the `air` route's hitches in play from 20.6 to
14.1 a minute; the worst fight from 3,390 to 3,241 ticks a frame. See
[EXP-0092](../research/experiments/EXP-0092/README.md).

## D-083 — Natives lost about 12% of the worst fight to reloading the work RAM pointer

**Confirmed, Saturn emulator.** Every native memory access read
`cpu->bus.fast_wram`, tested it for null and tested the offset for
wrapping, and any store through a byte pointer forced the next access to
load the pointer again. On the Saturn the work RAM buffer and the cartridge
image have fixed addresses; using them as link-time constants (and skipping
the wrap test for word accesses at even addresses) makes every large area
of the `air` route about 50 ticks a frame cheaper with the game run
unchanged. With the sprite command words from a table, hitches in play go
from 11.7 to 8.2 a minute. See
[EXP-0094](../research/experiments/EXP-0094/README.md).

## D-084 — GCC built flag bits with arithmetic shifts, a libgcc call on the SH-2

**Confirmed, image disassembly and Saturn emulator.** A test like
`(r & 0x8000u) ? NAT_N : 0u` compiled to a sign extension and an
arithmetic right shift by 12 (V: by 14), and the SH-2, which shifts only by
1, 2, 8 or 16, does that by calling a run of one-bit `shar`s in libgcc:
two calls in every 16-bit compare's flags in the natives, and two in every
plane name the video conversion built. Unsigned shifts (`NAT_BIT`, the
entry's flips moved by one left shift) are inline. Hitches in play on `air`
8.2 → 7.1 a minute, game run unchanged. See
[EXP-0095](../research/experiments/EXP-0095/README.md).

## D-085 — The worst fight's spikes ran enemy-handler code in the interpreter

**Confirmed, host and Saturn emulator.** Frames of the sway fight over
4,500 ticks ran up to about 590 interpreted 68000 instructions inside
native calls: the targets of enemy handlers' `+$CE` jump tables, which the
natives run inside since EXP-0093. They were in the translator's profile
but below its 9,000-instruction budget. A 12,000 budget (it fits the cold
code area) and weights raised to the work measured as interpreted on the
host cut hitches in play on `air` from 7.1 to 5.2 a minute. In an ordinary
frame of the fight the game sends the VDP only four DMAs from fixed work
RAM tables (sprites, line scroll, column scroll, palette). See
[EXP-0096](../research/experiments/EXP-0096/README.md).

## D-086 — The port's picture already matches the Genesis at most checkpoints

**Confirmed, Saturn emulator.** Captured at the Saturn's own resolution
(Mednafen's 10,560-unit line is 330 dots of 32: the picture and a 5-dot
border each side), the port's frames match the host runtime's Genesis
frames, every sprite shown, pixel for pixel at 11 of 17 checkpoints of the
`air` route. The rest are scroll effects the conversion does not draw (the
sway fight's column-scrolled band, a floor strip, two regions not yet
explained). SoR2 never reads video memory back, never enables H-int and
never places a sprite at x = 0. See
[EXP-0097](../research/experiments/EXP-0097/README.md).

## D-087 — The video digest's tile store normalization was a dead store

**Confirmed, Saturn emulator.** `saturn_video_frame_digest` wrote a 16-bit
field of a local command and read the command back through `uint32_t`
pointers; under strict aliasing the compiler dropped the write, so the
per-frame video digest (VSEQ) depended on which VDP1 tile store a frame
used. Copied to words with `memcpy` it is store-independent. See
[EXP-0098](../research/experiments/EXP-0098/README.md).

## D-088 — Taking the per-frame tables out of the emulated VDP saves the worst fight a third of its losses

**Confirmed, Saturn emulator.** Handing SoR2's sprite table, line scroll
and column scroll transfers to the port's own copies, with 68000 timing
and video output unchanged, also stops the conversion uploading those
bytes as changed tiles every frame. Hitches in play on `air` 6.1 → 4.3 a
minute; the sway fight's lost refreshes 151 → 52. See
[EXP-0098](../research/experiments/EXP-0098/README.md).

## D-089 — The renderer module draws column scroll and halves the worst fight's losses again

**Confirmed, Saturn emulator.** With SoR2's sprites, line scroll and
palette drawn by `sor2_render.c` from its own word copies of the tables,
and column scroll through the VDP2's vertical cell scroll, hitches in play
on `air` fall from 4.3 to 3.2 a minute and the sway fight's lost refreshes
from 52 to 30, with the game run unchanged. A 4-byte `memcpy` in a hot
loop compiled to a byte-copying libc call on the SH-2 and first made the
conversion slower; a may-alias word load fixed it. See
[EXP-0099](../research/experiments/EXP-0099/README.md).

## D-090 — The lost refreshes left are spikes, and long natives must stop before interrupts

**Confirmed, Saturn emulator and host.** After EXP-0099 the frames that
lose refreshes are isolated spikes (median 4,767 ticks), from whole-map
rebuilds when the map queue overflowed and from the LZ decompressor at
`$0030C0` running as translated byte loops. A native that runs a long
routine in one step delays the interrupts that fall inside it and breaks
exact parity; stopping before the run's end and resuming natively after
the interrupt keeps the game run identical. `air` 3.2 → 1.4 hitches a
minute. See [EXP-0100](../research/experiments/EXP-0100/README.md).

The December 3 [direction review](../research/collection-direction-review.md#audit-reproducibility)
recomputed the score from the retained run. The 70 counted repeats
exclude 267 at boot and 123 across 38 later frames classified by Saturn
step cost. Zero guest frames were skipped.

## D-091 — SoR2's player and object art is uncompressed, indexed by DMA register tables, and fits VDP1 byte for byte

**Confirmed, Host (`M2.1a`).** On the USA cartridge, players' and large
animated objects' animation frames are uncompressed 4bpp tiles that the
game sends to VRAM (`$3000` for player 1, `$AA00` for the objects) one
frame at a time, from tables of VDP DMA source register blocks
(`95xx 96xx 97xx`): Max `$0F9D54`, Axel `$0FA520`, Blaze `$0FAD6E`, Skate
`$0FB73A`, and seven object tables from `$1EB354`. Frames are packed back
to back (456 of 467 observed blocks end at the next table target). No
frame's sprite pieces share a tile (519,284 frames), so VDP1 patterns take
the same bytes. Stage tiles, block maps and enemy sheets come from the LZ
decompressor `$0030C0` per section; the boot code sums the whole cartridge
(`$000320`–`$000343`). Measured packs: players 78.6–153.6 KiB, `CORE.PAK`
103.6–292.7 KiB (402.6 KiB conservative), whole-art stage packs up to
566.6 KiB (Stage 8); the 17 stage-card and HUD streams every stage loads
all unpack to work RAM `$FFA900` (130,080 bytes). See the
[census record](../research/m2.1a-sor2-size-census.md).

## D-092 — Under Yaul's `yaul.x` the binary carries `.bss`; `sor.x` and the BIOS Backup RAM library hold up across executable switches

**Saturn emulator (Mednafen 1.32.1, `-ss.dbg_cem full`) and Host (link
maps), `M0.2`.** Yaul 1.0.0's `yaul.x` places `.uncached`, which holds
loaded code (`cpu_cache_purge`), after `.bss`, so `objcopy -O binary`
writes `.bss` into the image. A game with the §3.2 regions as `.bss`
arrays ran to 682,608 bytes. With `saturn/disc/sor.x` (`.uncached`
before `.bss`) it is 37,056 bytes, and `crt0` still zeroes `.bss`. The
launcher → game → launcher switch through a Low WRAM copy stub works in
both directions and from both pad ports, with and without the 4 MiB
cartridge. Injected CRC failures are recovered as master plan §3.1
specifies. The BIOS Backup RAM library behaves as the §6.3 Leads say:
entry `0x06000358` → `0x0007D600`, library 14,394 of 16 KiB, work under
200 bytes, 10-character comments, 64-byte blocks, and a 1,024-byte record
takes 19 blocks. `BUP_Write` mode 1 creates only. Foreign saves stay
byte-identical. An executable's first `BUP_Init` must come before `dbgio`
init after a switch (see known unknowns). [Record](../research/m0.2-libsor-saturn.md).

## D-093 — The `__end` limit, not the 400 KiB cap, bounds a game image; the heap pool starts with a TLSF control block

**Host (link maps, `sh2eb-elf-objdump -h`), `M0.2` review.** The stub
games carry 645,504 B of `.bss`: the 576 KiB of §3.2 region arrays plus
55,680 B of libyaul's private pool and other data. With `__end` held at
or below `0x060F8000`, a game's loaded image can be at most 353,920 B
(345.6 KiB), so the 400 KiB image cap cannot bind first. The `ASSERT` is
exact: `FOOTPRINT_OVERFLOW=316832` links (`__end` `0x060F7FE0`), and
`316928` fails. libyaul's `__init` puts a 3,188 B TLSF control block at
`__end` before the user pool, so at the limit 29,580 B can be allocated.
[Record, Review](../research/m0.2-libsor-saturn.md#review-2026-12-03).

## D-094 — An interpolating SCSP slot reads the sample at `LEA` at its loop end

**Saturn emulator (Mednafen 1.32.1), `M0.3`.** Slots 0 and 1 loop over
4,096-sample 16-bit rings (`LSA` 0, `LEA` 4,096) at 31,998 Hz (OCT −1,
FNS 462), so they interpolate. Aligned to the host decode, the captured
right channel had one wrong sample every 128 ms, once per ring revolution,
at the ring's last sample. The slot blends toward the sample at `LEA`,
one past the loop, before it wraps to `LSA`. For the right ring that was
the decode table's first word. The left ring's `LEA` sample is the right
ring's first sample, which is close in a near-mono track, so the left
channel was hit rarely. MAME's SCSP reads `addr + 1` without a loop check
too. With a guard sample after each ring, holding its sample 0, a 92 s
capture had no 10 ms block worse than −40 dB on either channel. A slot at
44.1 kHz never weights the next sample. Not checked on a console.
[Record](../research/m0.3-dual-mode-audio.md).

## D-095 — Stereo IMA ADPCM on the 68EC000 costs 204.5 cycles a sample in Mednafen: streams are 32 kHz

**Saturn emulator (Mednafen 1.32.1, `-ss.dbg_cem full`), `M0.3`.** The
committed table-driven decoder (`scsp_drv68k`: one byte per stereo
sample, a combined difference and next-row table, two samples a pass,
128-sample chunks) decodes 131,072 samples in 409 timer-A overflows. That
is 204.5 cycles per stereo sample: 79.9% of the 68EC000 at 44.1 kHz and
58.0% at 32 kHz, the same with and without the 4 MiB cartridge. The first
version (clamped sums, one sample a pass) took 274. The host 68000 core
counts 144 for the committed loop. Against a limit set before measuring,
75% of the CPU, 44.1 kHz does not fit, so streams are 32 kHz. Mednafen's
output gain for a direct 16-bit slot at `DISDL` 7, hard-panned, is
0.8437. [Record](../research/m0.3-dual-mode-audio.md).

## D-096 — Pausing *SoR2* silences the music and stops sound requests; an injected request then plays alone

**Host (`run_mdrt -DMDRT_SOUND_LOG`, USA ROM), `M0.3`.** On the parity
route's prefix with Start pressed at frame 2,061 in Stage 1, the sound log
holds no write after the pause, and the picture hash stays the same to
frame 4,464. A music request injected at frame 2,200 (`--snd-inject`) then
plays with nothing else in the log, so a single track's register stream
can be rendered and its loop found exactly. Request `$010C` loops in the
log but keys no note; `$010B` and `$0113` are music with 5.6 s and 29.9 s
loops. [Record](../research/m0.3-dual-mode-audio.md).

## D-097 — *SoR2*'s LZ format and DAC tables decode offline exactly; the sample set is larger than the SFX bank

**Host (USA ROM), `M2.1b`.** A Python reading of the `$0030C0` LZ format
unpacks all 85 streams the whole-game routes load (841,744 B) identical to
the game's own routine on the host 68000 core, packed lengths included. The
Z80 driver's sample tables, read from the Z80 RAM after boot, name 58
requests `$81`–`$BE`: five local samples, then banked ones from `$060000`
(window `($1FFA)` = `$0006`, table `($1FF8)` = `$8000`, bank counts 20, 12,
11 …), ending at the first empty entry (`$BF`). The decoded writes equal
the C DAC model's in value and time (305,516 writes). As 8-bit PCM at each
sample's write rate the 53 distinct samples take 280,526 B, over the
Streamed layout's 256 KiB bank; the bank now spans `0x08000`–`0x5FFFF`
(352 KiB) with the BGM buffers at `0x60000`–`0x77FFF` (Colin's decision),
and the M0.3 audio flow passes on that layout in Mednafen. The music uses only `$81`–`$83` (24 tracks
surveyed). [Record](../research/m2.1b-sor2-packer.md).

## D-098 — Most *SoR2* tracks repeat exactly only after minutes; object frames reuse tiles

**Host (USA ROM), `M2.1b`.** With every music request injected into the
paused game, 13 tracks repeat frame for frame within 30,000 frames, nine
more only after 252–897 s (`$0107`: 53,760 frames), and `$010A` and
`$0117` not within 120,000 frames; `$0119` is a 6 s jingle. The tempo is
not the cause: each long period is a whole number of musical passes (7, or
28 for `$0118`) whose notes land on the same frames every time, and only
per-frame writes such as modulation phase come round more slowly. `$010A`
repeats its notes every 153.8 s; `$0117` repeats its note order and timing
every 44.9 s with different FM pitch registers at key-on. Musical loops now
make the streams (§4.1). Separately, the large
objects' window (`$AA00`) draws some tiles more than once in 4.6% of its
frames (at most 96 cells in one frame), where the player window never does
(D-091). [Record](../research/m2.1b-sor2-packer.md).

**Host (USA ROM) and Saturn emulator (Mednafen 1.32.1), `M2.1b` review.**
In all 11 *SoR2* musical loops, every note lands exactly one period after
its match in the previous pass (2,118–62,899 notes checked per track).
`$0117` retunes FM part 0 channel 2 each pass. Its notes, pitch included,
repeat every 25 passes (67,200 frames, 1,121.4 s), verified over three
cycles. In Mednafen, when Streamed mode
stops the stream, the left channel ends 580 output samples (13.2 ms) before
the right, and both stay within ±3 for about 3.2 s before exact zeros.
This was seen in all four captures (`S2_13`, `S2_18`, both carts). The
cause is not established, and no console run was made.
[Record](../research/m2.1b-sor2-packer.md#review-2026-12-03).

## D-099 — *SoR2*'s VBlank handler changes logic state on lag frames

**Host (USA ROM), `M2.2a`.** The VBlank handler (`$00049A`) runs the game
mode's own VBlank work only when the frame wait's flag (bit 1 of `$FFFC10`)
is set, but on every VBlank it re-reads both pads (`$0019DC`: held buttons
to `$FFFC08`/`$FFFC0A`, new presses to `$FFFC09`/`$FFFC0B`), adds 1 to
`$FFFC11` and steps the 68000 sound driver. Game logic reads `$FFFC11` at
36 places and the press bytes at 29 and 24. So when the logic overruns a
frame the counter skips a value and a press made at the lag VBlank can be
overwritten before the logic reads it: lag changes logic state, and a
tick-for-tick reference must not lag. On the `M2.2a` routes the logic
overran its frame on 0.3% of one-player ticks and 0.8–0.9% of two-player
ticks. [Record](../research/m2.2a-sor2-enumeration.md).

## D-100 — *SoR2* holds 2,232 routine entries; data names most of them

**Host (USA ROM), `M2.2a`.** Static enumeration from the vectors finds
2,232 routine entries (30,381 instructions, 121,726 B of code), and every
instruction start the twelve `M2.2a` routes executed (25,452) is among
them. Direct calls give 436 entries; most of the rest come from pointers in
data: 1,292 from runs of cartridge pointers (object handler and state
tables) and 413 from pointer clusters inside records such as the enemy
definitions at `$013A5A`, where a handler sits among other fields and
follows data, not code. Dispatch also goes through self-relative word
tables nested two deep (`ADDA.W (A0),A0`, the background scroll at
`$003162`), nested longword tables (`$010AF0`) and tables of `BRA.W`
entered with `LEA d8(PC,Xn)`. The ending unpacks 13 LZ streams at
`$028F56`–`$031D57`, M2.1a's largest unresolved range.
[Record](../research/m2.2a-sor2-enumeration.md).

## D-101 — *SoR2*'s Stage 1 two-player slice is half the game; its per-tick cost is in 75 entries

**Host (USA ROM), `M2.2b`.** Boot to the end of Stage 1 on the two-player
route, plus a mid-game player 2 join, runs 1,054 of the 2,232 routine
entries (967 game, 87 sound driver; 11,892 of the 25,452 instruction starts
the whole game runs). Stage 1 averages 6,906 non-idle 68000 instructions a
tick (median 7,182, p99 9,965). 95% of that is in 43 entries and 99% in
75: 40 of the lifted seeds, 12 of the sound driver (15.7% of the work) and
23 others. `$020D0E` alone runs 1,998 a tick. Player 2's object is the 256
bytes at `$FFF000`; on the tick player 2 presses Start, `$FFF001` and
`$FFF03B` already change. [Record](../research/m2.2b-sor2-slice.md).


## D-102 — Lifted *SoR2* sprite routines cost 6 to 10 SH-2 cycles per 68000 instruction

**Emulator (Mednafen 1.32.1, full cache, no cartridge; USA ROM),
`M2.2b`.** On the busiest Stage 1 two-player frame of the lag-free route
(7462), the five lifted sprite and animation routines (`$020D0E`,
`$020DF4`, `$021DD8`, `$021E98`, `$021F6A`; 112 calls, 6,366 68000
instructions, 65,040 68000 cycles) take 64,624 SH-2 cycles cold and 38,059
warm: 14.4% and 8.5% of a 448,896-cycle frame. They take 51% of a Genesis
frame. Cartridge data lookups decide the cost. A binary search of
`CORE_US.PAK`'s index per sprite piece made the sprite builder 1.7 times
slower (93,392 / 77,736 cycles for its 51 calls). One lookup per frame
brought it to 47,208 / 32,010. Look data up once per object or frame,
never once per element. A 4 KiB page directory over the pack index, and native 16-bit work RAM access (the SH-2 is big-endian and 68000 words are even-aligned), bring seven lifted entries (71,558 68000 cycles on the same frame) to 63,976 / 30,473 SH-2 cycles: 14.3% / 6.8% of a frame. [Record](../research/m2.2b-sor2-slice.md#saturn-timing-of-the-lifted-routines-2026-12-04-confirmed-emulator).

## D-103 — *SoR2*'s hot entry "`$004B10`" is `$004B18`, and its X test is `BPL`, not a signed compare

**Host (USA ROM; `pc_count`, `tests/parity/sor2_parity.sh`), `M2.2b`.**
The words at `$004B10` are data that decode as two `ORI.B #0`
instructions, so the Stage 1 work ranking (D-101) credits the 179
instructions a tick of the touch search `$004B18` to `$004B10`. The
real entry is `$004B18`: the first of the six objects at `$FFF700` that
the object in A2 touches, returned as C and A3. Its X test ends
`CMP.W D1,D0; BPL`, which reads N alone, so a lift must test bit 15 of
the 16-bit difference: a signed compare differs where the subtraction
overflows, and parity rejects it. [Record](../research/m2.2b-sor2-slice.md#probe-progress-seven-entries-faster-data-and-word-access-2026-12-04-confirmed-emulator).

## D-104 — *SoR2*'s renderer subset costs 16.9% of a frame at most; the slice's busiest frame comes to about 45% by estimate

**Saturn emulator (Mednafen 1.32.1, `-ss.dbg_cem full`, no cartridge) and
estimate, `M2.2b`.** On frame 7462's tables, the renderer subset
(`src/sor2/render/sor2_draw.c`, the seed's converters, equal to them on
2,000 random tables) builds 135 VDP1 sprite commands in 22,160 SH-2
cycles cold and the mode-3 line scroll in 4,608. A CPU copy to VDP1
VRAM of the most VDP DMA bytes in any Stage 1 frame (16,064 B) takes
49,176: about 3 cycles a byte. With the 17 lifted entries (11.5%,
measured) and estimates for the rest of a p99 tick's logic (5.9%), plane
conversion (2%), the `Streamed` CD feed (7.2%, from EXP-0035's store
costs) and input and commit (1%), the busiest frame is about 45% of a
frame cold, with every worst case stacked. The 80% limit holds with
every estimate doubled (about 61%). The feed estimate needs at most one
or two sectors moved a frame. The current limit of 8 after a stream
restart would cost about 47% in that frame. [Record](../research/m2.2b-sor2-slice.md#probe-decision-by-estimate-2026-12-04-supported).

## D-105 — *SoR2*'s LZ decompressor needs no decoder on the Saturn: the stage packs' unpacked streams equal it on every route call

**Host, `M2.2b`.** The packs hold every LZ stream the routes unpack
already unpacked (`tools/pack/sor2_lz.py`). `$0030C0` lifted as a copy
from the pack (`sor2_unpacked`) gives the same work RAM, A0 and A1 as the
interpreter decoding the cartridge on all 208 route calls (Stage 1 and
Stage 2 streams), and 3 of 3 mutants are rejected. A stream a stage's
packs do not hold faults on the Saturn's diagnostic screen. [Record](../research/m2.2b-sor2-slice.md#three-worker-batch-stage-packs-and-the-frame-wait-2026-12-04-confirmed-host).

## D-106 — The slice *SoR2* runs Stage 1 two-player frames in at most 62.9% of a frame; sound request `$0100` starts Stage 1's music

**Emulator, `M2.2b`.** Mednafen 1.32.1 full cache, no cartridge: the slice
SOR2.BIN (lifted logic, `sor2_rnd`, `Streamed` audio) on the 2P brawl route
spends 29.0% of a frame on average and 62.9% at most over Stage 1 frames
9774–11821, with 0 late commits; its pictures at ticks 600 and 1050 equal
the host `md_render`. Request `$0100` starts S2_00 (a 89.7 s loop after
59.9 s), so the sound layer must not treat it as a stop.
[Record](../research/m2.2b-sor2-slice.md#the-slice-sor2bin-2026-12-05-confirmed-emulator).

## D-107 — *SoR2*'s lag frames come from one VBlank DMA: a stage graphics upload of 5,200 words or more with the display on

*Updated by D-123 (2026-12-08): the threshold is 5,184 words.*

**Host, `M2.2b`.** On the lag-free reference, the game's logic loses a
tick only when the VBlank handler's stage graphics DMA (`$0006D4`,
`$FFFC54` bit 0, from `$FFA900`) runs past the end of the frame. This
held for all 13 lag frames on the two-player route and the join script.

- The lagging DMAs were 5,200–6,752 words with the display on.
- No display-on DMA of 3,840 words or fewer lagged, and a display-off
  DMA of 6,144 words did not.
- The handler then returns to the frame wait with `$FFFC10` clear. The
  next handler skips the mode's VBlank work, and the logic runs one
  tick late.
- The cause is not interrupt masking around long loads: the logic never
  spans a VBlank there, and every VInt is taken.
- A native scheduler that runs the logic every frame differs from tick
  665 on. At the join tick, player 2's `$FFF03B` reads 43 against the
  reference's 41.
- The host whole-game native run mirrors these frames and passes the
  join script byte for byte (3,151 ticks).

[Record](../research/m2.2b-sor2-slice.md#host-whole-game-native-run-2026-12-05-confirmed-host).

## D-108 — The slice *SoR2* shows pads, planes and sprites 1.08 frames after the pad sample, and character select fits a frame

**Emulator, `M2.2b`.** Mednafen 1.32.1 full cache, no cartridge, 2P brawl
route with hold-life: with INTBACK issued at VBlank-out with IREG1 OPE 0 the
pad results arrive 20 lines before VBlank-in, the pad step runs at the
frame's start, and VDP1 plots at the commit (Yaul variable interval, PTMR 1;
every Stage 1 plot ends before the next VBlank-in, a mean 157 lines early).
Planes and sprites both show in the field after V(n+1): 1.08 frames after
the sample (was +0.66 and +1.66 frames over the Genesis). Character select
(frames 1412–1598) runs at most 96% of a frame once the VDP decoder hands
contiguous data-port words to the renderer as runs. Missed commits over the
route: 34 → 25, all at loads with the display off; all but frames 1138–1139
are frames where the Genesis reference overruns too. Stage 1 frames
1770–11821: busy mean 31.6%, max 84%, 0 late.
[Record](../research/m2.2b-sor2-slice.md#latency-and-missed-commits-2026-12-05-supported-emulator).

## D-109 — Saturn timing facts behind the slice's timeline: VCNT latch, SMPC OPE, Yaul's VDP1 callback, the driver's stop

**Emulator (Mednafen 1.32.1 source and runs), `M2.2b`.** VDP2's HV counter
latches on a read of EXTEN (`0x25F80002`) while EXLTEN is 0; reading TVSTAT
does not latch it. With IREG1 bit 1 (OPE) clear Mednafen's SMPC times INTBACK
results about 5,000 SMPC clocks before VBlank-in (Yaul's `0x5A` sets it, so
results come just after VBlank-out). Yaul calls its VDP1 render callback from
the VBlank-in handler once EDSR.CEF is set, so it cannot time a plot's end;
the SCU sprite-end interrupt (`0x4D`) can. VDP1 frame buffers change at
VBlank-out. `scsp_drv68k`'s stop clears both 4,096-sample output rings
before it acks, about 24 ms, so the SH-2 must not wait for that ack inside a
frame. `sat_pak` caches one directory listing: a lookup in another
directory reads it again from CD (32,671 ticks for the first music start
until the slice primed the AUDIO directory at boot).
[Record](../research/m2.2b-sor2-slice.md#latency-and-missed-commits-2026-12-05-supported-emulator).

## D-110 — A data rule on the stage DMA reproduces every *SoR2* lag tick: 5,200 words or more with the display on loses the logic's tick

*Updated by D-123 (2026-12-08): the threshold is 5,184 words.*

**Host and Saturn emulator, `M2.2b`.** `sor2_vblank_interrupt()` notes a
stage graphics DMA (`$0006D4`) of 5,200 words or more with mode register 2's
display bit set (`$FFFDF6`). The scheduler then skips that tick's logic, and
the next handler, seeing `$FFFC10` clear, skips the mode's work. This is the
AGENTS.md exception: no cycles are counted and the DMA is not timed.

- **Host native run:** the route passes 0–15,490 and the join passes. The
  rule's lost ticks are exactly the reference's 13 lag ticks. The failure
  cases are rejected: the rule off and threshold 6,753 differ at 665, and
  threshold 3,840 differs at 1639.
- **Saturn join candidate** (Mednafen 1.32.1, `SOR2.BIN` `e9bc2155…f4ea`):
  `p2-join` agrees.
- **Saturn 2P route:** it plays all of Stage 1 to Stage 2's first tick
  (15,490, `STG2.PAK` not loaded), with no `$00CF68` stop. Its lost frames
  are the reference's lag ticks. Its work RAM at ticks 9100 and 13440 equals
  the reference's, outside the sound driver area and the stack.
- **The threshold is not a fixed capacity.** With `md_bus.c`'s rates (102
  words a line in VBlank, 9 with the display on), what fits depends on the
  DMA's start: 4,932 words down to 3,710 over the observed starts. That
  capacity predicts all 24 observed display-on DMAs. 5,200 is the shortest
  seen to lag.

[Record](../research/m2.2b-sor2-slice.md#the-lost-tick-rule-2026-12-05-confirmed-host-and-saturn-emulator).

## D-111 — Mednafen Saturn: display-time VDP2 writes cost by cycle pattern, and a late VBlank copy makes the next INTBACK spin

**Saturn emulator, `M2.2b`** (Mednafen 1.32.1 `ss`, full SH-2 cache, no
cartridge; SoR2 slice 2P route).

- **VDP2 VRAM writes during the display** cost about 84 SH-2 cycles a long
  when the bank's cycle pattern gives the CPU one slot (T7), and about 28
  when every slot no layer fetches is `VDP2_VRAM_CYCP_CPU_RW`. A whole-plane
  rebuild of both map copies fell from 7,705 to about 1,780 FRT ticks.
- **The VBlank-in copy must fit VBlank** (about 520 ticks of 4.76 µs). With
  16-bit writes, the tile copy after a 5,700–6,752-word upload took 609–822
  ticks and Yaul's VDP2 sync completed a frame late. With 32-bit writes it
  took 342–463.
- **A late VBlank-out handler shifts the timed INTBACK** (`sat_hw`, OPE 0):
  the SMPC times it for the following VBlank-in, so the next VBlank-out
  handler waits on SF for most of a frame (about 3,200 ticks; counted as
  `spins`). One late commit costs the next frame too.
- **Two FRT reads cost about 117 cycles.** Timing each of 4,102 data-port
  words was a large part of a 17,499-tick logic frame; with a direct path to
  the decoder's current run and no per-word timing it ran 9,078.

[Record](../research/m2.2b-sor2-slice.md#cheaper-stage-1-frames-2026-12-05-confirmed-emulator).

## D-112 — *SoR2* slice: a whole-plane redraw costs about 26 FRT ticks a 32-word row on the Saturn, and the plane clears are odd-length fills

**Saturn emulator and Source emulator, `M2.2b`** (Mednafen 1.32.1 `ss`, full
SH-2 cache, no cartridge; SoR2 slice 2P route; `run_mdrt` lag-free).

- **A tile-map row costs about 26 ticks (3,300 SH-2 cycles) for 32 words**
  once the words go to the decoder's run in one stretch: about 5 for the
  control long, 3 into the stretch call, 14 for the previous run's renderer
  event (`ev_vram` → `store_plane`) and 4 for the copy. Word by word it was
  about 63. Frame 8992's two-plane redraw (128 rows) fell from about 8,100 to
  about 3,500 ticks.
- **The map build is at the VDP2 write floor.** Rebuilding two 64×32 planes
  writes 4,096 pattern names during the display in about 983 ticks (about 31
  cycles each; D-111: about 28 a long). Writing a 32-row plane's repeated rows
  only where the vertical scroll shows them saved about 180 ticks; building
  two names per long load with a high-byte table saved about 610.
- **SoR2 clears planes A and B with `$FFF`-byte fills** at increment 1
  (lag-free reference frame 15221: `$C000` and `$E000`). Bytes `(dest + i) ^ 1`
  for an even start and odd length are `[dest, dest + len − 1)` and
  `dest + len`; with that as a `memset`, frame 15222's decoder time fell from
  777 to 269 ticks.
- **On the two remaining overrun ticks the screen is black.** The display bit
  is on from timed frame 1653 through Stage 1, but `md_render`'s pictures at
  8988–9003 and 13410–13426 are all black (palette faded).

[Record](../research/m2.2b-sor2-slice.md#last-three-stage-1-frames-2026-12-05-confirmed-saturn-emulator).

## D-113 — Yaul's variable VDP1 interval erases only during VBlank: on a 320×224 screen the bottom 27 lines are never cleared

**Saturn emulator, `M2.2b` review** (Mednafen 1.32.1 `ss`, full SH-2 cache, no
cartridge; SoR2 slice at `b4b7656`, join and route images, held states).

- `vdp1_sync_interval_set(-1)` (Yaul's variable mode, used by
  `sat_video_vdp1_at_commit()` for rule 3) sets TVMR.VBE together with FBCR 3
  (`__vdp1_mode_variable_vblank_in`, disassembly `0x060254AE`–`0x060254D8`).
  The frame buffer is then erased only during VBlank.
- The VBlank erase of a 320-wide buffer reaches about 197 lines:
  197 × (320 + 8) = 64,616 cycles, about 38 lines × 1,703. Mednafen cuts it
  off when the time runs out (`ss/vdp1.cpp`, "VB erase … ran out of time").
- In the slice, rows 197–223 of both frame buffers keep sprites from earlier
  frames, and rows 0–196 are clean. Held stills at ticks 7462 and 15000
  differ from `run_mdrt --hold-life` in 6,053 and 6,764 pixels, all on lines
  197–223. At tick 1700 (stage card) none differ.
- EWLR `0000` / EWRR `0x50E0` (320 × 224) are right; the erase area is not
  the cause.
- Manual mode cannot both change buffers and erase during display on the
  same VBlank: Mednafen changes buffers at VBlank-out only with FCT 1, and
  starts the display-time erase only with FCT 0. A polygon in colour 0 (RGB,
  SPD on) over rows 192–223 clears the rest. In Stage 1 it costs about 8
  lines of VDP1 time a frame: mean plot end 149.2 → 140.9 lines before
  V(n+1).

[Record](../research/m2.2b-sor2-slice.md#review-2026-12-06-m22b-reopened).

## D-114 — *SoR2*'s VBlank handler reads the pads one line into VBlank: 0.996 frames from sample to the next VBlank

**Host, `M2.2b`** (`run_mdrt --lag-free --timing exact --hold-life
--pad-log`, 2P brawl route, cartridge `4a314edb…1369b1`).

- In every Stage 1 play frame (1636–15489, 13,854 frames) the first pad data
  port read comes 3,374–3,542 master clocks after line 224, about one line.
- From that read to the next VBlank start, where the handler sends the
  logic's VDP state out: mean 0.9962 frames (min 0.9960).
- The Saturn slice samples 20 lines before VBlank-in, so its sample to
  V(n+1) is 1.0760 frames: 0.0798 frames (about 21 lines) more, not a frame.

[Record](../research/m2.2b-sor2-slice.md#the-timelines-genesis-side-measured-2026-12-06-confirmed-host).

## D-115 — The *SoR2* slice's limit is High WRAM: lifted code and the built-in route outgrew the heap's 32 KiB, and size optimisation of cold code buys 8 KB

**Saturn build, `M2.2b`** (Yaul image `68f7dc6f…`, `sh2eb-elf` GCC 11.2,
`-O2` with LTO; gate route image, `SOR2_ROUTE_TICKS=16000 SOR2_HOLD_LIFE=1`).

- Lifting the death, continue, initials and best-players code (17 entries,
  2026-12-06) took the route image's `__end` to `0x060F8EB0`: 3,760 B past
  `footprint.x`'s `0x060F8000`, the line that leaves the heap 32 KiB
  (master plan §3.2). Before, it was 4,528 B under.
- High WRAM holds, besides about 113 KB of lifted game text: `g_core_pak`
  425,984 B, `g_scratch` 94,208 B, `g_wram` 65,536 B, the renderer's
  98,532 B, and the probe's frame ring and load logs (65 KB). Low WRAM is
  fully allotted (player and stage packs, stream ring, BUP, scratch).
- `#pragma GCC optimize("Os")` (`SOR2_COLD_CODE`) on the 62 game files that
  hold none of the 75 entries doing 99% of Stage 1's work saves 8,288 B.
  `-Os` on the whole program would save 26,016 B, but it would also slow
  the hot code.
- The built-in route (a test input, `k_sor2_route`) took 6 B a span. As
  distinct button pairs (17 on the brawl route) plus 2 B a span, it takes a
  third of that: 16,000 ticks 7,254 → 2,494 B. The 45,300-tick route
  without hold-life then fits.
- Result: `__end` `0x060F5E50`, 8,624 B under on the gate image.
- Stage 1 logic on the heaviest frames rose 2.7% (8992: 4,130 → 4,241 FRT
  ticks) against the gate before this work (`gate-tighten`). That figure
  covers the size option and the new code layout together.

M2.2c's remaining entries will not fit this way: see `docs/known_unknowns.md`.

[Record](../research/m2.2b-sor2-slice.md#deaths-game-over-and-the-high-wram-limit-2026-12-06-confirmed-host-and-saturn-emulator).

## D-116 — Mednafen 1.32.1 writes Saturn backup RAM to its `.bkr` file during a run, a few emulated seconds after the last write

**Emulator** (Mednafen 1.32.1, Homebrew `1.32.1_1` arm64, quiet profile,
`-sound 0 -nothrottle 1`, full and default cache).

- A fresh profile's `sav/*.bkr` appears about 4 wall seconds into a run of
  the collection, after the launcher's backup RAM initialisation, long
  before exit.
- The SoR2 slice's end mark (`SOR2_END_MARK=1`, written once when the slice
  holds or halts) reaches the file while Mednafen runs, so the host can
  stop a run there: the join run (hold at frame 2161) ended 11 wall seconds
  after launch, at VBlank-in 2,893, a few emulated seconds after the hold.
- Stopping at the mark gives the same work RAM, frame log and pictures as
  waiting the fixed time, so the Mednafen state at the stop is complete.

[Record](mednafen.md#sor2-slice-runs-end-at-their-target).

## D-117 — *SoR2*'s `g_scratch` is never used and its core pack is 342,016 B: sizing both arrays to need frees 160 KB of High WRAM

**Saturn build** (Yaul image `68f7dc6f…`, `sh2eb-elf-gcc` 11.2.0, `-O2`, LTO;
the gate route image: `SOR2_SLICE=1`, `2p-ab-brawl` 16,000 ticks).

- `g_scratch` (92 KiB) had no reader in *SoR2*: `sor2_sat_main.c` only
  cleared it. The renderer keeps its own arrays.
- `CORE_US.PAK` and `CORE_JP.PAK` are both 340,078 B, 342,016 B in sectors,
  against a 416 KiB `g_core_pak`.
- *SoR2*'s sizes are now 352 KiB and 32 B (`sor_game_mem.h`; the stubs keep
  the plan's sizes). On the `M2.2b` gate commit this moved `__end` from
  8,624 B to 168,368 B under `0x060F8000`, with the same late commits, lost
  ticks, stream and busy frames in one Mednafen run each (the study's
  section 4; timing equality Supported). After `M2.2c` wave 2 (574 entries
  lifted) the same image is `__end` `0x060E0650`, 96,688 B under, BIN
  246,992 B (2026-12-07). LTO drops the 32 B `g_scratch` from *SoR2*.

[Record](../research/m2.2c-high-wram-fit.md).

## D-118 — Answering device reads lets *SoR2*'s sound-request paths replay, and found the player select's A6

**Host** (`tests/parity/sor2_parity.sh`, the 68000 interpreter as reference,
the `M2.2c` capture cache; 2026-12-07).

- A `$02xx` sound request makes the driver poll the Z80 bus grant
  (`$A11100`). A device read used to stop the reference (unsupported), so
  109 specs skipped those captures (`@unreplayable`). With every device
  read answered from the replay's synthetic values (`--device-reads`, now
  always on), the driver run inside the candidate continues the same
  sequence of answers, so both sides agree: `$040008` replays 512 of 512
  route requests (334 before).
- The 109 specs: 473,306 replays, 58 still unsupported (all `$00F6D0`'s,
  which stop past frame waits, not in the driver), 866 mutants rejected.
  One spec differed: `$00B4CC`'s join captures in state $34. The player
  select `$00B5E0` reads the version register (the name table) and copies
  the face with A6, leaving A6 at the face + $80, and `$00B4CC`'s caller
  hands A6 to the area flow, which can save it at `$FFFC32`. The lift
  passed on the caller's A6. Fixed: `sor2_player_select` returns its A6,
  and two new mutants check it.
- Specs with no device reads replay as before, so no other spec changes.

[Guide](m2.2b-lifting-guide.md#m22c-the-rest-of-the-game).


## D-119 — SoR2 queue completion and static coverage use different entry models

**Confirmed, Host inspection and analysis (2026-12-07, updated at `1042f08`).**
Fresh `tools.decomp.callgraph` enumeration reproduces `2,232` entries (`2,112`
game, `120` sound) / `30,381` instruction starts (`121,726 B` code). At
`1042f08` (after `M2.2c` Wave 3), `verify_coverage static` counts
`@routine`/`@stub` only: `583` ported, `0` stubbed, `1,649` unported (`26.1%`),
plus stray `$00046A` (and duplicate `@routine $018D9A` across two files).
`tools.decomp.sor2_m22c queue` uses inner-entry ownership and only observed
gameplay below the sound-driver boundary: `603` lifted, `3` remaining
(`$008550`, `$00841A`, `$008626`), `391` game entries never observed. Neither
number is a complete native gameplay percentage.

The observed queue excludes sound, never-observed candidates, and intra-routine
truncations (`D-120`); the static checker does not understand the queue's
ownership model. `INV-001` and `M2.2c-coverage` must reconcile these populations
with actual owner functions, parity and dynamic targets before claiming complete
reachable coverage. Sound closure remains `M2.3-audio`; traps never earn
implementation credit. [Audit and reproduction](development_plan_audit.md),
[execution contract](agent_execution_plan.md#inv-001-reconcile-routine-coverage).


## D-120 — Intra-routine `sor2_outside_slice` traps hide 60 route-observed blocks from `sor2_m22c queue`, and `sat_pak.c` caps directories at 48 entries

**Confirmed, Host code and trace inspection (2026-12-07, `1042f08`).** Two
structural blind spots were verified during the post-Wave-3 execution audit:

1. **Intra-routine `sor2_outside_slice` blind spot:** `tools/decomp/sor2_m22b.py`'s
   `dispatch_targets` filters out indirect jump targets that share the same
   outer routine owner in `sor2_manifest.json`, and `inner_entries` treats every
   intra-routine instruction block as covered once its enclosing function has an
   `@routine` tag. Because `M2.2b` tagged outer Stage-1 functions `@routine`
   while placing Stages 2–8, Duel, and late-attract branches behind
   `sor2_outside_slice(pc)` — and their parity specs (`tests/parity/sor2/00910C.c`,
   `003162.c`, `0069BE.c`, `022F34.c`, `02391E.c`) only replay Stage 1 ticks or
   stop at the first frame wait — **60 route-observed USA/export blocks**
   remain unimplemented while `sor2_m22c queue` omits them: `34` of `39`
   area-setup targets at `$009382` (table `$0098DC`) plus `$008234` in
   `src/sor2/game/sor2_flow_area.c`, `18` of `25` background-scroll handlers at
   `$003176` (table `$003178`, including `$003510` needed by `$00841A`) in
   `src/sor2/game/sor2_flow_scroll.c`, Duel character-select continuation
   `$006B3A` in `src/sor2/game/sor2_menu_select_screen.c`, `3` attract steps in
   `src/sor2/game/sor2_intro_screens.c`, and `3` story-text steps in
   `src/sor2/game/sor2_intro_text.c`. In addition, **8 already-lifted routines**
   with passing parity specs (`$00845C`, `$008510`, `$01CC2C`, `$01CE98`,
   `$01BCB6`, `$01E050`, `$01F0BE`, `$01F340`) lack `case` arms in
   `sor2_flow_area.c`, `sor2_enemy_dispatch.c`, and `sor2_item_pass.c`. Assigned
   to `M2.2c-branches` and enforced by `M2.2c-coverage`.
2. **`sat_pak.c` 48-entry directory cap & single-directory cache eviction:**
   `src/common/sat_pak.c:8-11` defines `DIR_ENTRIES 48` (silently truncating ISO
   directory scans past 48 records, i.e., 46 files after `.` and `..`; *SoR2*
   alone already defines `26` `.ADP` tracks in `tools/pack/bgm_tables.json`) and
   caches only one directory (`s_dir_name[16]`), so loading `/SOR2/*.PAK`
   mid-game evicts `/AUDIO/` and forces a synchronous ~9-frame CD directory
   re-read on the next BGM start. Assigned to `INV-005` and `M2.3-load`.

See [development_plan_audit.md](development_plan_audit.md) (`A02`, `A03`, `A06`).

## D-121 — Parity ignores the area flow's saved registers at `$FFFC32`–`$FFFC39`

**Confirmed, Host (2026-12-07; Colin's decision).** The fade `$008812`
saves D6.W, D7.W and A6 at `$FFFC36`, `$FFFC38` and `$FFFC32`, and
`$001824` or `$001884` writes them again before any code reads them. The
values come from whatever the area-end loops' last callees leave, which no
lifted callee returns. Parity therefore takes `@dead FROM TO` (spec tag,
`sor2_parity --dead`) and leaves those bytes out of the work RAM compare.
With `@dead $FFFC32 $FFFC39`, `$008550`'s draft passes its plain replay and
all seven sweeps (it differed only at `$FFFC37`). `$00845C`'s hardcoded A6
(`$FFEC80` where some routes have `$FFEC86`) lands only in these bytes.
Still open on `m22c-w3h-wip`: three `$008550` mutants that no replay reaches
(the line-up buttons), `$008626` (the reference stops: over its limits),
`$00841A` (reaches `$003510`, a `D-120` target).

## D-122 — `$013244` step 0 clears bit 7 of `$FFFA49`, not of the 68000's leftover A3

**Confirmed, Host (2026-12-08; Colin's decision, option C of
[research/m2.2c-a3-contract.md](../research/m2.2c-a3-contract.md)).**

**What the 68000 does.** Enemy kind `$26`, state `$24` while it holds a
player (`$013244`), runs step 0 (`$013280`) on the grab's first held frame.
Step 0 does `BCLR #7,$49(A3)` at `$0132A6`. A3 is loaded from +`$86`, the
held object, only on the frame the count +`$C3` runs out (`$013260`). After
`grab_any` (`$01302E`) sets +`$C3` = `$16`, step 0's A3 is whatever the code
before this enemy's dispatch left:

- In slot `$FFF100`, A3 is the touch scan `$004B18`'s pointer. That is the
  item a player touched, or `$FFFA00` when the scan touched none.
- In any other slot, A3 is what the previous slot's handler (or `$00EDDC`)
  left.

**What the C does.** `sor2_kind38_grab_holding` (`sor2_kind38_grab.c`)
clears bit 7 of `$FFFA49` (A3 = `$FFFA00`). That was the A3 on all 14
forced runs, and each time the byte held `$00`, so the BCLR changed
nothing. The `+$C3` run-out path is exact.

**When they differ.** Only on a grab's first held frame, when A3 holds a
touched item (its +`$49` bit 7 is set) or another slot's leftover. Then the
68000 makes that object untouchable, and the C leaves it alone. Step 0
needs `grab_any`, which runs only when `$FFFC6A` (probably the difficulty;
**Hypothesis**) is below 4. Every recorded route has 4, so no recorded
route reaches step 0.

**Parity.** Spec `013244.c` uses `@capture-at 01323A` with sweeps that put
the object on the holding path. One sweep sets `$FFFA49` to `$80`, so a
mutant that drops the BCLR is rejected. The captured A3 is `$FFFA00` on
both sides. Result: 28 replays, 19 of 19 mutants rejected.

**Upgrade path.** If a lower-difficulty route is recorded, option A of the
research record applies: keep the touch scan's A3 for slot `$FFF100`.

## D-123 — The lost-tick threshold is 5,184 words: a Stage 7 and Stage 8 DMA of 5,184 words lags

**Confirmed, Host (2026-12-08; INV-004; Colin's decision).** Updates D-107
and D-110, which set 5,200 from Stage 1's routes alone. On the lag-free
reference, 30 routes were checked: the 12 M2.2a routes, the 14 hand routes,
join, nohold, duel-stage-08 and duel-stage-0a. One event fell in the band
Stage 1 never reached: a display-on stage graphics DMA of **5,184 words**,
in Stage 7 area `$12` and at Stage 8's start. All 13 such DMAs lag, and the
5,200-word rule missed every one.

The longest display-on stage DMA that does not lag is still 3,840 words
(136 DMAs, Stages 1–8 and the ending). Display-off DMAs never lag, up to
6,144 words. No lag tick has another cause. Any threshold from 3,841 to
5,184 fits all 30 routes. Colin chose 5,184, the shortest DMA seen to lag.
The rule keeps D-107's form (word count and display flag, no cycles,
within the AGENTS.md exception). `SOR2_LOST_TICK_WORDS` is now `5184u`.

On `2p-ab-brawl`, the whole game (ticks 0–141,300) gives 94 lag ticks, all
predicted, and 0 wrong. Sizes from 3,841 to 5,183 are still unobserved, and
the Japanese and European editions are checked in M2.3-region.
[Record](../research/inv-004-lost-tick-campaign.md).

## D-124 — An enemy handler's D3.B reaches the next slot; a thrown player with no holder reads the vector table

**Confirmed, Host (2026-12-09; M2.2c-host).** Two cross-routine contracts
that Stage 1 never exercised, found on the whole-game routes:

- In the enemy pass (`$00DD9E`), a handler that leaves +`$DE` bit 4 set
  skips the area move (`$00EDDC`), so the next slot's handler gets the
  D3.B it left, and `$0048E6` can store it as an attack height
  (`$FFF329`, 1p-brawl tick 22,139). 22 handlers leave a different D3.B
  on the routes; each now returns it, and its spec compares D3 and
  mutates the return.
- A player thrown while +`$8A` (holder) is 0 reads the holder's kind and
  +`$49` at addresses `$00000C` and `$000049`: the cartridge's vector
  table, so kind 0 (2p-ab-brawl tick 98,421). The lift reads such
  addresses from the cartridge, not work RAM. Those bytes are code read
  as data, so the pack census now puts bytes both fetched and read into
  CORE.

With both, all 12 M2.2a routes, join and nohold (943,097 ticks) match
the lag-free reference with 0 differences.
[Record](../research/m2.2c-campaign-parity.md).

## D-125 — *SoR2* fits stock RAM with every pack read resident; only object packs and a join are loaded in live play

**Supported, Host (2026-12-09; INV-005).** The 12 `M2.2a` routes and 9
supplementary ones were replayed in tick order against a residency state
machine (`tools/pack/sor2_residency.py`): 208,146 LZ and art accesses,
0 unmapped.

- **Stage region:** peak 421,888 B of 520,192 B. `COMMON` and `STG<n>` go
  at the bottom. Object packs take two fixed 112,640 B slots at the top
  (bound 512,000 B). Plain first-fit fragments at Stage 8.
- **Select reads whole-game player art:** each cursor's character
  animates from its `P_*.PAK` art (VRAM `$3000`/`$3A00`), and the cursor
  can move every ~30 ticks. Select therefore holds all four packs (two in
  the slots, two beside `MENU`).
- **Duel:** option `$FC44` = 2(n−1) reads stage n's backdrop streams
  (all 8 options). Every Duel also reads `$1BBE80`, which only `STG1.PAK`
  held then (now `MENU` and `COMMON`, D-173).
- **Player 2 presence is its state word:** `$FC6A` is 4 in one-player games
  too. `$F000` < `$36` means in play; `$34` is the join picker, where
  `$F00C` follows the cursor.
- **Load timing:** every load except two kinds runs in a display-off or
  all-black frame, at most 1 tick after its trigger and at least 1 tick
  before the data's first read. The exceptions: object packs for the next
  section, first read ≥ 2,182 ticks after the section change, at most
  112,640 B; and the mid-stage join pick (67 ticks from the last cursor
  move on its script).

[Record](../research/inv-005-residency-contract.md).

## D-126 — *SoR2*'s effects use one FM channel and one noise voice; `$0000` is a pause

**Confirmed, Host (2026-12-09; INV-003).** The driver's request entry
(`$040192`) splits a request by its high byte:

- `$02xx` is a voice: Z80 sample `$8A + xx`, always replacing the
  current one.
- `$04xx` and `$06xx`/`$07xx` play sound table entry xx (`$0429CE`) on an
  FM or PSG effect block. The block is chosen by the caller's D1, and all
  250 call sites pass 0.
- An effect starts only if its header priority is at least the playing
  one's on that channel; the channel's end clears the priority.

The game requests 50 FM effects, 4 PSG effects and 53 voices; the options
screen's sound test lists every one. Injected one at a time into the
paused Stage 1, every FM effect keys YM2612 channel 3 alone (39 of them in
channel-3 special mode; none uses the LFO, SSG-EG or AMS/PMS), and every
PSG effect is the noise channel. As 8-bit mono PCM at 16 kHz they would
take 797,121 B, against 79,922 B free in the bank, so Streamed mode plays
them live on SCSP slots. `$0000` keys everything off and pauses the music
channels, but the effect channels play on. `$0002` resumes the music at
the same note (290 of 290 frames). The pause button sends `$0000` and
unpausing sends `$0002`.
[Record](../research/inv-003-streamed-effects.md).

## SoR2's late area-change frames: the map block's copy (M2.3-video, 2026-12-09)

Each area change unpacks the area's map block (16–32 KiB) to `$FF0000`,
writes the plane from it and redraws it in one logic tick; the Genesis
itself stalls 1.5–10 frames there. On the Saturn the copy from Low WRAM
costs about 1,220 of 3,507 FRT/128 ticks for 32 KiB (8 KiB: Low WRAM 305,
cartridge 369, High WRAM 115; the SH-2 DMAC from Low WRAM 278). Every
VDP1 overrun seen on whole routes is on such a late commit.
[Record](../research/m2.3-video.md).

## D-127 — *SoR2*'s area change rewrites both planes whole; its one held frame is accepted

- **Evidence:** Emulator (Mednafen, quiet profile, `-ss.cart none`), instrumented `SOR2.BIN` on `1p-air` to 37,300; record `research/m2.3-load.md`.
- **Finding:** at each area change the game rewrites planes A and B entirely (1,946–2,048 of 2,048 words each differ), so the renderer rebuilds 4,096 cells (~1,000 FRT/128 ticks: ~525 pattern names, ~475 VDP2 stores). With the High WRAM map-block slot the area-change frames still run 102–129% of the 3,507-tick frame. The Genesis spends ~4.4 frames on the same logic tick (568,610 cycles).
- **Decision (Colin, 2026-12-09):** accepted as authentic. The Saturn holds the old picture one frame at an area change; the M2.3-load clause requiring 0 late display-on commits there is replaced by "at most one held frame each, pictures exact".

## D-128 — A Streamed start can replace a playing stream only after the stop's ack

- **Evidence:** Emulator (Mednafen 1.32.1, `-ss.cart none`), M2.3-audio step 1 captures; record `research/m2.3-audio.md`.
- **Finding:** with `$0001` a fade, `$01xx` arrives while the old stream plays. The SH-2 must not reset the FIFO pointers until the 68000 has acked the stop: a program still decoding writes `MB_FIFO_R` back, and the new stream decodes from the wrong place (heard as the old stream, then a full-scale square). A selector reset may also not keep the last play's sectors out of the buffer; every play on filter 0 now sets a FAD range (cause likely, not proven).
- **Also:** Mednafen's SDIR bypasses both the envelope and TL (`scsp.inc`), so the fade turns SDIR off and steps TL.

## D-129 — *SoR2*'s sound driver runs natively with the same work RAM and device writes (M2.3-audio, 2026-12-09)

**Verified (Host).** The native driver in `src/sor2/sound/` matches the
cartridge's 68000 driver call for call: work RAM (`$FFA000`–`$FFA833`)
and the ordered YM2612, PSG and Z80 RAM writes, on 13 routes (about
2.6 million calls) and a 1,408-request soak, 0 differences. The YM2612
busy polls and the Z80 bus requests can be dropped without changing
either. The longs at `$0429CE` past index `$7F` are not sound entries.
Record: [research/m2.3-audio.md](../research/m2.3-audio.md).

## D-130 — *SoR2*'s effects can share the SCSP with the stream through direct slot writes (M2.3-audio, 2026-12-09)

**Verified (Emulator).** The YM2612→SCSP translator works without its
sound-CPU sequencer: the SH-2 writes YM channel 3's four slots (2, 8, 14,
20) and the four PSG slots (28–31) once a frame, while the 68EC000 keeps
streaming on slots 0–1. Mednafen's key execute keys on only slots in their
release phase, so a shared execute leaves the stream and a finished voice
alone. On the 2P route this adds no late frame (Mednafen 1.32.1, full
cache). The YM2612 clips a channel's carrier sum at 9 bits and the SCSP mix
does not: 12 of SoR2's 50 FM effects peak 4–9 dB higher.
Record: [research/m2.3-audio.md](../research/m2.3-audio.md).

## D-131 — Region and timing in the six cartridges (INV-002, 2026-12-10)

**Confirmed (Host).** Each cartridge's `$A10001` reads were decoded. SoR1
World has 6 bit-7 tests of the port itself (corrected 2026-12-22: it also keeps
the byte in `$FFFF44` and tests that copy 24 more times. Two are PAL tests, bit 6:
`$007F8A` picks the 240-line display, `$01A088` runs the sound driver twice on
every sixth VBlank. No game speed is scaled). SoR2 USA and JP/EU test bit 6 in
4 places (sound tempo, a V30 240-line display, a delay, and the region
lock: USA passes only export NTSC, JP/EU locks export NTSC out) and
scale no gameplay speed. SoR3 USA and Europe lock on version & `$C0`
(`$80` / `$C0`); Bare Knuckle III locks `$80` out. SoR3 Europe differs from
USA in 175 bytes, most of them speed constants ×6/5: it is tuned for
50 ticks/s and runs 20% fast at 60. SoR2 JP/EU code is USA code moved by
+4 to +30 bytes, the steps being three routines with inserted code
(`$7B6`, `$5950`, `$8AD4` JP/EU); 308 routines differ only by moved
addresses. Record: [research/inv-002-edition-timing-contract.md](../research/inv-002-edition-timing-contract.md).

## D-132 — `SOR2_EU` at 60 Hz bypasses the JP/EU cartridge's region lock (Colin, 2026-12-10)

**Decision (deviation).** The JP/EU cartridge locks out an export NTSC
console (`$57AA`–`$57BC`: bit 7 set passes only with bit 6, PAL). Europe
at 60 Hz (Q-002 (d)) reports `$A0`, and the native lock check takes the
pass branch for `ED_SOR2_EU` only. At 50 Hz Europe reports `$E0` and
needs no bypass. Every other read of the version byte sees `$A0`, so
SoR2's own PAL behaviour (sound step, 240 lines, delay) stays off at
60 Hz. Record: [research/m2.3-region.md](../research/m2.3-region.md).

## D-133 — SoR2 JP/EU editions: one image in USA addresses, built from either cartridge (2026-12-10)

**Finding (Host, Saturn emulator).** The JP/EU cartridge rebuilt in USA
addresses (`tools/pack/sor2_jp_image.py`) and packed by the USA packer
gives `SOR2_JP` and `SOR2_EU` their own packs (`/SOR2J`). The native game
runs both editions on its USA-address code with three edition branches
and the lifted Kanji writer. All M2.2a routes, the join and the
no-hold run match the reference natively in USA, Japan (`ntsc-j`) and
Europe (`ntsc-u`, lock-passed reference), with the lost ticks the same in
each. A tracked recipe (copies plus restored USA addresses, no other
cartridge bytes) rebuilds the image from the JP/EU cartridge alone.
Muted Mednafen pictures for title, story, select screen and Stage 1 HUD
match `md_render` in both editions, stock and `extram4`. Record:
[research/m2.3-region.md](../research/m2.3-region.md).

## D-134 — SoR2's holds read an empty held object from the cartridge (2026-12-10)

**Finding (Host).** When a hold ends with the held object +$86 = 0,
$00CA26 and $00CC48 test bit 4 of `$000049`, a vector-table byte that is
0, and the holder stands. The native accessors had masked that address to
work RAM `$FF0049`. Started at Stage 8 (`--start-stage 8`, M2.3-user),
player 1 took the hit reaction instead and the run differed at tick 2,914.
The native code now reads an empty held object from the cartridge, and
drops writes to it ($00CF68), as `holder8` does for +$8A (tick 98,421).
None of the 12 whole-game routes had reached it. Record:
[research/m2.3-user.md](../research/m2.3-user.md).

## D-135 — SoR2 has three PAL branches: the lock, V30 and a sixth-frame driver call (2026-12-10)

**Verified (Host).** With the version byte's PAL bit set, SoR2 differs
from NTSC in three places only:
- the JP/EU lock passes;
- $0015F4 sets V30 (240 lines, kept at `$FFFDF7`);
- $00049A counts `$FFFCFF` and runs the sound driver twice every fifth
  VBlank, so the music keeps NTSC tempo at 50 Hz.

$00191C's PAL spin is timing only. Across all 12 whole-game routes,
native Europe at `$E0` matches the NTSC Europe reference in every other
byte (`sor2_native_run --region e`). The Saturn runs it at 50 ticks a
second by holding one frame in six (Q-002 (d)). The PAL lost tick is
still open. Record: [research/m2.3-user.md](../research/m2.3-user.md).

## D-138 — Every executable resets the CD block at boot; the launcher reads MANIFEST.BIN on every boot (2026-12-17)

**Verified (Emulator); partly settled on the console (2026-12-26, `docs/known_unknowns.md`).** The M2.3-hardware kit did not
load on Colin's Saturn with a Satiator, but boots in Mednafen and Emir.
- **CD block:** libyaul's `cd_block_sectors_read` resets only partition 0
  and waits, with no time limit, for sectors there; it never routes
  filter 0. `cd_block_init` (Reset Selector `0xFC`) is what makes filter
  *n* feed partition *n*. The collection never called it. In Mednafen a
  build that routes filter 0 to partition 1 before boot shows a black
  screen without the reset and boots with it.
- **Fix:** `sat_hw_init` calls `cd_block_init()` first in every executable
  (if it reports failure: Abort File, End Data Transfer and Reset
  Selector, repeated until the block takes the reset), then Init CD System with standby 0
  until the block takes it.
- **Handoff:** the launcher now clears `bins[]` on every boot and rebuilds
  them from MANIFEST.BIN. Before, a reset or another Satiator image kept the last
  disc's FADs and CRCs from Low WRAM.
- **IP.BIN:** Stack-S is `0x06001E00`, as every console-proven image.
- **Diagnosis:** `EXTRA_CFLAGS_ALL=-DSAT_BOOT_TRACE` paints the VDP2 back
  screen with the boot stage (1 red … 8 white, `sat_hw.h`; mark 6 grey
  when CR1's repeat count is non-zero, H6).

Record: [EXP-0101](../research/experiments/EXP-0101/README.md). A build
with the reset starts on the console (`SOR1-M33`); no run there compares it with one that has none.

## D-137 — M2.3-verify: the native SoR2 is the default and passes its gates; VDP1 drops accepted (2026-12-11)

**Verified (Host + Emulator).**
- **Default build:** `TARGET=sor2` builds the native `SOR2.BIN`
  (`SOR2_SLICE=0` gives the M0 stub).
- **Coverage:** 2,300 entries, 100% accounted for.
- **Host:** every route matches tick for tick in USA, Japan, Europe and
  Europe 50 Hz.
- **Saturn (Mednafen 1.32.1, both carts):** the switch and save gates
  pass. The whole 2P route (all eight stages and the ending) streams
  with 0 starves and 0 pack misses.

**VDP1 time** (Mednafen `ss/vdp1*.cpp`: a command costs 16 cycles,
each line 12, each pixel 1):
- **Pre-clipping off** saves 4 cycles a line on the game's sprite
  commands, which the builder already culls.
- **The sound step after the commit** starts the plot earlier.
- **Rejected:** an 8-bit frame buffer (VDP2 shows every other pixel at
  320 dots) and row-major sprite textures (writing them into VDP1 VRAM
  costs more SH-2 time than the plot saves).

Left on the whole route, stock cart: Streamed 4, Synthesized 16,
Original about 270 dropped lists. Colin accepted these on 2026-12-11
(a Saturn-only one-frame sprite hold).

**2026-12-26:** the same runs on the code of the kit `SOR1-M33D`: Streamed 8, Synthesized 24,
Original 276; every last picture 0 of 71,680 dots off. The day before it was 4, 16 and 163.
One run for each change ([EXP-0102](../research/experiments/EXP-0102/README.md)): with
Display Original D-155's taller clearing adds 94 and the new disc reads 29; in Streamed each adds 2.
D-157 adds none. Synthesized was not run at each step.
Told to Colin that day; his acceptance was of the older figures. Not run again with the 4 MiB cartridge.

Record: [research/m2.3-sor2-verification.md](../research/m2.3-sor2-verification.md).

## D-136 — M2.3-user: SoR2 takes the launcher's options, saves its own table, and returns from a pause menu (2026-12-10)

**Verified (Host + Emulator).** The native SoR2 now takes from the
launcher:
- each port's profile (QoL X = B+C);
- the audio mode;
- a start stage, through its own `$FFFD0E`;
- 50 Hz for Europe (D-135).

It keeps its Best Players rows verbatim, and the highest stage for each
character, in `SOR_COLL_01` v2 (1,280 B), migrating v1. A pause menu
over its own pause offers Resume, a profile toggle for each port and
Return to Collection Shelf. Resuming matches a plain pause byte for byte,
outside the driver RAM and the stack. Every return flushes the save, and
no game frame runs after staging, CRC faults included. Stage 8 exposed
D-134. Record: [research/m2.3-user.md](../research/m2.3-user.md).

## D-139 — All of *SoR1*'s art fits in stock RAM at once (M3.1b-census, 2026-12-22)

**Confirmed, Host.** The World cartridge's 131 compressed streams (four only on a Japanese console) unpack to
435,010 B, under the 520,192 B stage region. The three players' art is 126,250 B
together, under one 160 KiB slot. Everything that is not graphics, the
sound driver and its data included, is 189,646 B, under the 416 KiB `CORE.PAK` budget. *SoR1* can read all its packs once
at boot. Its 48 effects each use one FM channel (3, or 4 for `$AE` and `$C7`), none
the PSG, and need at least 857,866 B as PCM, so they play live.
Record: [research/m3.1b-sor1-census.md](../research/m3.1b-sor1-census.md).

## D-140 — *SoR1*'s lost ticks come from a VBlank handler longer than a frame, not from a long DMA (M3.1b-census, 2026-12-22)

**Confirmed, Host.** On ten whole games the lag-free reference loses 1 or 2
ticks each in play. Each time the VBlank handler ran for 128,572–139,785 cycles (a
frame is about 127,840): the queued Nemesis unpacker met a heavy sound-driver
frame. Two short player-art DMAs (2,112 B, about 5,091 cycles) tip the Round 2 cases over
a frame. The longest handler that lost nothing took 126,525.
Record: [research/m3.1b-sor1-census.md](../research/m3.1b-sor1-census.md#lost-ticks).

## D-141 — *SoR1*'s queued Nemesis unpacker leaves state only it reads (M3.2b, 2026-12-22)

**Confirmed, Host.** The queued unpacker (`$0084BA`, `$008510`) keeps its place in the
packed stream in work RAM: saved registers at `$FFDD10`–`$FFDD27`, a code table at
`$FFF600`–`$FFF7FF`, and the stream's address at `$FFDCD0`. On the nineteen routes no
other instruction reads the first two and no DMA sends them; eight other places
test `$FFDCD0`, only for zero. The native unpacker copies streams unpacked at build
time, so it does not reproduce those bytes, and the whole-game comparison leaves them out
([lifting guide](m3.2-lifting-guide.md#unpackers)).

## D-142 — *SoR1*: a boss's hold table has ten slots, and its holder's +`$7D` can be 10 (M3.2b, 2026-12-23)

**Host, static; not replayed.** `$017CF2` jumps through the ten words at `$017D10` by +`$7D`
of the player who holds the boss. State `$7C` of a player has 10 there. An
eleventh word would be the code at `$017D24` (`$08E8`), so the original would jump to `$0185F8`,
which is data. The one way found: the boss is struck while held, which gives it 8 frames
without a look at its holder; in them the player lets go, an enemy of type `$21` seizes
that player from behind, and the player presses button 5. No recorded route does this. The native
`held()` (`src/sor1/game/sor1_b53.c`) does nothing for 9 and up, so it goes on where the
original would probably crash. This is a deliberate difference.

## D-143 — *SoR1*: a stage's bonus with nobody playing crashes the original (M3.2b, 2026-12-23)

**The original: host, static, not replayed.** When the last player in the game loses the last life while a
stage's last boss is already beaten and falling, `$FFFF18` is 0 and `$FFFA71` comes before the
game over's `$FA` frames end and set `$FFFA4B`. `$0108CC` then picks mode `$18`, the bonus. There `$0182FC` reads the
word before its table (`$4ED1`) and jumps to the odd address `$01D1E1`: an address error,
whose vector (`$000200`) runs into the reset code at `$000208`. The native bonus (`src/sor1/game/sor1_b83_cold.c`)
goes to mode `$0C` instead, as `$0108CC` does after a game over. This is a deliberate difference.
The same holds while that player is still at the continue question or enters a name: `$FFFF18` is 0 there
too, or the bonus clears it, and the game ends without the answer.

**The native path: host run by a reviewer, with the state planted at tick 6000 of `1p-axel`; not played.** Against an
ordinary game over planted at the same tick, the modes are the same but for `$18`, and from mode 2 on the work RAM
and the VDP were equal at every sample.

## D-144 — *SoR1*: a player who holds a boss and is held and struck by the other sends the boss past its table (M3.2b, 2026-12-23)

**Host, static; not replayed.** The bosses of batches 46 and 49 jump by +`$7D` of the player who holds them, through the
twelve words at `$014984` and `$01362A`. The third blow of a hold (`$002C16`, `$002466`) stores 12 in the +`$7D` of a held player.
The way found, by reading, needs two players: player 2 touches player 1 from behind in the frame in which player 1 touches the boss, so
player 1 holds the boss and is held; player 2 vaults to the front and strikes three times. The thirteenth words are code:
`$01362A` gives the odd address `$017853` (an address error, so a reset), and `$014984` gives `$015D00`, in another boss's
code. No recorded route does this. The native `held_step()` (`src/sor1/game/sor1_b46.c`, `sor1_b49.c`) does nothing for 12, so the
game goes on. This is a deliberate difference, as in D-142. By reading, the same double hold can bring 12 to the bosses of
`$017D10` as well, if player 2's first two blows each fall in frames in which such a boss, just hit, does not look at its
holder: the original then jumps to the odd address `$017D47`, and `held()` does nothing.

## D-145 — *SoR1*'s sound driver runs natively with the same work RAM and device writes (M3.3-audio, 2026-12-24)

**Verified (Host).** `src/sor1/sound/` equals the cartridge's driver (`$072914`) frame by frame: the same work RAM and
the same writes to the sound hardware in the same order, for the 79 requests alone, their 6,241 pairs (the second asked
for while the first sounds), each song once through under random effects, random mixes with pauses, and the 19 recorded routes:
18.5 million frames and 1.95 million ticks, 0 differences. A request made in the 79 frames of the music's fade is lost: the
fade's end clears the queue. The cartridge's waits for the YM2612 and its Z80 bus requests are left out; they change neither.
Record: [m3.3-sor1-sound-driver.md](../research/m3.3-sor1-sound-driver.md).

## D-146 — *SoR1*: the cartridge itself is dark for 16 to 54 frames at its screen changes; the Saturn takes 2 to 23 (M3.3-load, 2026-12-24)

**Verified (Host for the cartridge, Emulator for the Saturn; `1p-axel` and `2p-good-ending`).** The cartridge unpacks a screen's art in one logic tick
with the display dark. In the timing-exact reference such a tick lasts 16 to 54 frames: the screens at power-on, the character select, each stage's start, the bonuses and the ending. The native
game unpacks all of it in one tick too, in 2 to 23 frames, so these late frames are not longer than the original's.
**Not covered:** the story's map (tick 619), the title's art (914, as long as the cartridge's own), 173,423 and the end of the story (177,227 to 178,225 with one
player). They are not dark for long, or not at all, on the cartridge. Nor are the tick after a stage's start, the ticks before bosses and bonuses and all late
ticks in play, where the cartridge takes about one frame. Every late tick is listed in the [record](../research/m3.3-load.md#late-frames) for Colin.

## D-147 — *SoR2*'s native sound driver: a song's first tick takes about half a frame (M1.3-sound, 2026-12-24)

**Verified (Emulator, the Sound Room).** With its register writes, the first tick of a song in Synthesized mode took 1,626 FRT/128 ticks of the 3,507 in a
frame, in the longest frame of the first run. Later ticks with new notes and instruments on most channels can take longer: a frame of the room with one of them
took 1,928 in all.
The Sound Room lets the writes of such a tick go out one frame later. The games do not do this.
Record: [m1.3-sound.md](../research/m1.3-sound.md#long-ticks).

## D-148 — *SoR1* uses no Shadow/Highlight, no line interrupts and no lit-screen colour or scroll writes; its late frames in play came from the renderer it shares with *SoR2* (M3.3-video, 2026-12-24)

**Verified (Host, all 19 routes; Emulator, three whole games).** *SoR1* never uses Shadow/Highlight, interlace, line interrupts or lit-screen colour and scroll writes on any of the 19 recorded routes. Its late play frames on the
Saturn were *SoR2* renderer costs that *SoR1*'s habits hit: a line scroll table rewritten every second tick in Stage 3 (2 × 256 words; 6,486 of 12,844 ticks), and a panel whose height register changes
in play. Taking the table as one event and redrawing only a moved table's cells removed all of them on three whole games in `Smooth`. `Original` had five more late ticks in Stage 3 with two players, from walking
every line; it now walks only lines that lose dots, and is on time in the same three games. The busiest play tick takes 69% of a frame in `Smooth` and 79% in `Original`, both with two players.
The logic does write registers 16 (the planes' size) and 18 (the panel's height) with the display on.
Record: [m3.3-video.md](../research/m3.3-video.md).

## D-149 — *SoR1*: the control option turns A, B and C round in play, and Start may pause one tick late (M3.3-user, 2026-12-24)

**Verified (Host for the original's code on a reference route, Emulator for the Saturn).** The control option (`$FFFFC8`, 0-2) changes
the three buttons between the pad and the player (`$00568A`), not in the menus. The back attack is the player's B and C together (`$00322A`), so
one button for it must send A+B under option 1 and A+C under option 2. Under option 2 the pad's own B+C gives state `$18`, and under
option 1 state `$10`, and both call the police car.
Of the game's own work only Start sets the pause flag (`$FFFA46`), so a menu over the pause can open on the flag alone. It must not ask for a Start in the same
tick: in the walk into a stage the game keeps the press in `$FFFA47` and pauses one tick later.
The ten best scores (`$FFFF4A`, 12 bytes each) fit `SOR_COLL_01`'s `scores[edition]`, with the stage and the level in the fourth byte of the name; its
layout and version are unchanged. A name given after Stage 8 has `$FF` for the stage (`$0189D6` puts `$FE` in the stage word), kept as 15. **Not covered:** a console.
Record: [m3.3-user.md](../research/m3.3-user.md).

## D-150 — SCSP: a key off and a key on within one sample leave a slot that has ended silent (M3.3-audio, 2026-12-25)

**Verified (Mednafen's source, and recordings in it).** The chip looks at the key once a sample, and keys on only a slot in its release phase. A slot whose sample has ended and that is keyed off and on again between
two looks stays silent. In Streamed mode two of three effect samples were lost that way, in both games and the launcher. `sat_audio.c` waits one sample (7 ticks of 4.76 us) before the key on. **Not covered:** a console.
Record: [m3.3-audio.md](../research/m3.3-audio.md).

## D-151 — SCSP: a stream must clear a slot's modulation words that Synthesized used (M3.3-audio, 2026-12-25)

**Verified (Emulator).** After a change from Synthesized to Streamed, words `0x0E`, `0x12` and `0x14` of slots 0 and 1 still held the operators' modulation, and the music was noise at full level. Streamed's loader now clears them.
Record: [m3.3-audio.md](../research/m3.3-audio.md).

## D-152 — A stop of the stream takes the sound CPU over two Timer A overflows, and the pending bit holds one (M3.3-audio, 2026-12-25)

**Verified (Host test and Emulator).** Clearing both rings takes longer than two overflows, so the sound program's play position fell behind the slots at each stop. After 13 commands it was 2,262 samples behind, of 4,096, and the next song's first 23 to 46 ms were not heard,
with every counter at 0. The clearing now counts the overflows. Record: [m3.3-audio.md](../research/m3.3-audio.md).

## D-153 — The three *SoR3* cartridges are one program to 94%, and its code is too large for *SoR2*'s memory layout (M4.1b-editions, 2026-12-26)

**Confirmed (Host, static and runs); the sizes in C are Modelled.** 1,535 routines are the same or only moved in all three. Europe is the USA's program with other
constants in 28 routines and 111 other bytes. Japan has 3,420 instructions of its own, 329,609 B of data that the USA lacks, and 8 of 44 sound samples of its own.
*SoR3* has 60,227 instructions, 2.0 times *SoR2*'s. At the rates of the two finished games (8.36 and 9.04 B of C an instruction) the USA's image is 172 to 213 KB over the 400 KiB
limit, and 92 to 133 KB over the end of High WRAM. With the code of screens loaded only when needed and the image limit raised to 508 KiB, 42 to 79 KB are still missing.
The two parts of the core pack counted there were too small, and D-161 has the full sizes. The sizes in C are replaced by the [budget](../research/m4.1e-sor3-budget.md), section 6, which counts the code that the games share once.
Nothing was built. Record: [m4.1b-sor3-editions.md](../research/m4.1b-sor3-editions.md).

## D-154 — libyaul's filter commands return before the CD block has carried them out (M3.3-hardware, 2026-12-26)

**Verified (libyaul 1.0.0's disassembly; Host test).** `cd_block_cmd_filter_range_set`, `cd_block_cmd_filter_mode_set` and `cd_block_cmd_selector_reset` wait for the ESEL flag without clearing it first, so a flag left
by an earlier command ends the wait at once. Its readers also take a failed `cd_block_cmd_sector_number_get` for ready sectors, and send no command twice.
On Colin's Saturn the collection's first file read failed right after two filter commands; with the change below it reads the disc and starts games (Hardware). Which part of the change cured it is **not proven**.
`src/common/sat_cd.c` now clears the flag, waits for it, and sends a refused command again. Record: [EXP-0102](../research/experiments/EXP-0102/README.md).

## D-155 — On a console the VBlank erase of a 320-wide VDP1 buffer ends at about row 190, not 196 (M3.3-hardware, 2026-12-26)

**Observed (Hardware, one console, one video).** In *SoR2* on Colin's Saturn one line of old sprite pixels stays across the whole screen, just above our clearing polygon, which began at row 192 (D-113). In a still of the
video, set straight by its corners, the line's middle is at 192.1 rows from the top, and the status panel's known rows read 0 to 1 row too low: row 191. A photo of *SoR1*'s Round 1 shows such a line too, at the figures' feet and knees (its row was not measured). Mednafen erases rows 0 to 196, so no emulator run shows it.
That is 6 rows fewer than Mednafen's: 1,968 cycles at 328 a row, about 1.2 lines of 1,703 cycles. The polygon now begins at row 176 (`V1_CLEAR_FIRST_ROW`), 15 rows above. The taller polygon takes drawing time, about 3 lines: *SoR2* drops more sprite lists (D-137). **Not covered:** other consoles, PAL, and a console run of the change.

## D-156 — *SoR2* itself leaves out about a fifth of its hit sounds (M3.3-hardware, 2026-12-26)

**Verified (Host, the cartridge's driver and ours side by side, 0 of 31,803 calls differ).** All FM effects share one channel, and a request is refused while an effect of higher priority sounds (D-126). In `1p-brawl` to tick 15,490, 94 of 498
FM effect requests are refused and 13 more are replaced in the same tick. A combo's hit (`$25`, priority 2) refuses the next swings (`$21`, `$22`, priority 0). Axel's Grand Upper asks for a voice, `$56` twice and `$26`
(priority 3); all three effects are refused while `$39` (the timer's warning, priority 5) sounds. A voice always replaces the one before it.
Ours loses none besides (Emulator): in a recording of the same fight with silent music, each of the 735 key-ons that ymfm renders loud enough to judge sounds. **Not covered:** a console's sound.

## D-157 — A console draws a background layer 8 dots too far right when its VDP2 character read breaks table 3.4 (M3.3-hardware, 2026-12-26)

**Observed (Hardware, one console, two photos of *SoR2*).** Our cycle pattern read plane A's names (NBG0) at T1 and its characters at T4. The VDP2 User's Manual, table 3.4, allows T0-T3 and T5-T7 after T1. On Colin's Saturn plane A is 8 dots too far
right: Stage 2's truck, with the leftmost 8 dots uncovered so that the player shows behind it, and the CLEAR BONUS and LEVEL BONUS rows against the cartridge's. TIME BONUS, on plane B (names at T0, characters at T4, allowed), is
where the cartridge has it. Mednafen counts the reads and does not check their slots, so no emulator run shows it. The other three layers (plane B's two and the window) also had a second name read that a 1x layer does not need; plane A had one.
The renderer of both games (`setup_vdp2`) now has one read of each kind in allowed slots, and CPU slots that both banks of a pair share after a slot without access; `tests/test_vdp2_cycle_pattern.py` checks this. Colin sees the left side of *SoR1* off as well: with plane A moved so in the reference's renderer, *SoR1*'s rounds show an open strip of 8 dots at the left, most in Round 2's street (Host, a model of the fault). **Not covered:** a console run of the change.

## D-158 — *SoR3*'s sound is the same in all editions, but its samples and the white noise do not fit the effect bank together (M4.1d-sound, 2026-12-26)

**Confirmed (Host); size in C Modelled.** Driver, Z80 program, songs and effects are the same bytes in the three cartridges; 8 of 44 samples differ in Japan, none of them used by a song. 34 songs make 130.0 MiB of streams for all editions.
All samples take 320,978 B (Japan 344,304 B) as 8-bit samples; with the 57,337 B of white noise that is 17,867 B (41,193 B) over the `Streamed` bank of 352 KiB, and `sat_audio.c` then turns the live effects off.
Record: [m4.1d-sor3-sound.md](../research/m4.1d-sor3-sound.md).

## D-159 — *SoR3*: the countdown of 5.0 chooses the last stage (M4.1c-routes, 2026-12-26)

**Confirmed (Host: runs and code, all three cartridges).** When both machines behind doors 2 and 5 of 5.0 are broken and the player walks to scroll `$500` of floor 1, a talk starts. If the
timer `$FF88EA` is still above 0 there, the game goes to stage 6; at 0 it goes to stage 7 (USA and Europe `$03CE46` to `$03CE92`, Japan `$03E0FC` to `$03E148`; `rules.py`). The other doors are not needed.
The timer starts at `$C00`, `$A00` or `$800` ticks for the difficulty option `$FFFF08` at 4, 6 and 8 (Japan's 2: `$E00`) and runs only in 5.0 itself, not in the rooms.
Seven recorded routes came in time and four late. Record: [m4.1c-routes.md](../research/m4.1c-routes.md).

## D-160 — *SoR3*: a usual enemy's life of 208 or more is stored wrong (M4.1c-routes, 2026-12-26)

**Confirmed (Host: runs and code, USA and Europe; Japan computes life another way).** The routine at `$04948E` to `$0494AA` rounds what is left over a usual enemy's full life bars (52 each) up to a multiple of 4.
From four bars on its `DIVU` overflows, and the rest r becomes (r + 1) x 4: a life of 240 becomes 340 (seen in `us-2p` and `eu-2p`; `rules.py`).
Special entries (bit 6 of byte `$18` set) do not come here: their life is from a table (`$049538`) and is stored right.
A port must compute the same. Record: [m4.1c-routes.md](../research/m4.1c-routes.md).

## D-161 — *SoR3*: Axel's and Blaze's art is larger than *SoR2*'s player slot, yet by the model the game fits 2 MiB (M4.1e-budget, 2026-12-27)

**Confirmed (Host: code, all three cartridges).** The frames of kinds whose art goes to VRAM by DMA hold the VDP's source registers, so the art of these kinds can be listed. Every piece of a player's art that a run sent was in the list; other art that DMA sends is not (52,704 B seen in the USA's runs).
Axel has 200,992 B (Japan 201,056) and Blaze 193,824 B, against a slot of 163,840 B. Four enemies use a player's art: `$36` all of Axel's, `$48` all of Roo's, `$42` most of Shiva's and `$3E` all of Ash's, these two with art of their own besides.
What is not code below `$050000` is 78,312 B (Japan 79,134), and all animations are 177,155 B (Japan 179,348): 70,595 B more than D-153 counted for the USA.
**Modelled (nothing was built or run on a Saturn):** with slots of 214 KiB, 96 KiB for the program's and the sound's tables and 304 KiB for the section, every section that a run loaded fits with any pair of players. 2.2 fits only when loaded in two steps; after its set-up 827,392 of 847,872 B are taken. One program with all three editions then fits High WRAM too, with a thin margin (record, section 6). **Corrected 2026-12-30:** the sizes used before, also in D-153, counted the growth of the code that all games share as the games' own.
**Confirmed (Host: code and runs, all three cartridges):** the character select draws Axel, Blaze, Skate, Zan and Roo, never Ash or Shiva. The attract mode has six demos: 1.2 (Axel, Blaze), 2.1 (Skate, Zan), 4.0 (Axel), 1.1 (Skate), 0.2 (Blaze), 0.0 (Zan).
**Confirmed (Host: code and runs, all three cartridges; review round 26):** the status bar's names are 128 B of tiles each, by a table at `$23CC62` (Japan `$23C9AC`). Zan turns the weapons `$58` to `$5E` into `$84` when he picks one up. A battle is fought in one of ten sections of the game and loads its scenery. At CONTINUE each step of the choice turns the figure into the next character at once.
Record: [m4.1e-sor3-budget.md](../research/m4.1e-sor3-budget.md).

## D-162 — *SoR3*'s effects play at most 21,001 samples of the white noise (M4.1e-budget, 2026-12-27)

**Confirmed (Host: the driver alone, USA; the driver and its data are the same in all editions, D-158).** The chip starts its noise again at every write of the noise register. Of the six effects that make noise, `$4A4` plays the longest piece after a start, 21,001 samples; the others at most 16,218.
The 57,337 samples that we keep in Sound RAM are the whole sequence. Record: [m4.1e-sor3-budget.md](../research/m4.1e-sor3-budget.md).

## D-163 — *SoR3*'s packs cannot be files of their own on the disc (M4.1e-packs, 2026-12-27)

**Confirmed (Host: counted, and `manifest.py` refuses it).** An edition has 141 packs. `MANIFEST.BIN` may have 8,192 B and takes 32 B for a file, and `sat_pak.h` holds 384 files and 7 folders. With all songs and the other two games' packs not even one edition's packs fit the manifest, and three editions' are more than 384 files.
So each edition's packs lie in one file, each on a sector, and the loader must read a part of a file. Record: [m4.1e-sor3-packs.md](../research/m4.1e-sor3-packs.md).

## D-164 — Yaul's directory reader loses a file whose record ends exactly on a sector's end (M4.1e-packs, 2026-12-27)

**Confirmed (Saturn emulator for the fault, Host for the reason: the code of `cdfs.o` in the pinned image).** `_dirent_walk` goes on to the next sector when a record's offset and length together are more than 2,047; it should be more than 2,048. Such a record is never listed.
In `AUDIO` this is the 45th song (`.` and `..` take 68 B, a song 44): 68 + 45 × 44 = 2,048. With all three games' songs it is `S3_02.ADP`, and the launcher stops at `DISC PROBLEM: not on the disc: AUDIO/S3_02.ADP`. It does not depend on *SoR3*'s packs: a build with the 77 songs and without them has the same directory. The first two games have 43 songs together, so their discs do not meet it.
**Repaired in `M4.1f-disc`** (2026-12-27; Host, and Saturn emulator on discs with 45 and 77 songs). `list_sector_read` in `sat_pak.c`, which hands Yaul each sector, makes such a record's length one byte less. The walk then takes it and still goes on to the next sector. Sectors without such a record are handed over as they are, and the pinned Yaul is not changed. The filler file that `SOR3_PACKS=1` put on the disc until then is gone. Records: [m4.1f-disc.md](../research/m4.1f-disc.md); how it was found, [m4.1e-sor3-packs.md](../research/m4.1e-sor3-packs.md), section 6.
The same code passes over a folder whose name is one letter, as if it were `.` or `..` (read in the code, not run). No disc of ours has one.

## D-165 — Mednafen's SCSP slot interpolates in steps of 1/64 of a sample (M4.1g-songs, 2026-12-27)

**Confirmed (Saturn emulator, Mednafen 1.32.1, one recording of `S3_21`).** Played at 1,486 / 2,048 stream samples per output sample, the recording leaves -58 dB against the host's decoding when the position between two samples is cut to 6 bits, and -34, -41 and -43 dB with 5 bits, 7 bits and exactly. So a test that interpolates exactly finds up to about -40 dB of difference in a song with much treble, with nothing wrong. `audio_gate.py` uses the steps for songs that do not loop. A real Saturn was not measured. Record: [m4.1g-sor3-songs.md](../research/m4.1g-sor3-songs.md), section 2.

## D-166 — Nothing on the screen survives a program switch: Yaul clears both VDPs' memory at every start (M1.3-polish, 2026-12-27)

**Confirmed (code of the pinned Yaul; Emulator).** `__vdp_init` runs before `user_init`. It sets `TVMD` to 0 and clears VDP2 VRAM and CRAM, VDP1 VRAM and both frame buffers. So a picture that the launcher leaves is lost, though the hardware would keep it.
Of VDP2's other registers it writes three at once: `EXTEN` (bit 9 cleared), `VRSIZE` (0) and `RAMCTL`, the last twice: `vdp2_vram_control_set` with the bank setting, before the clears, and `vdp2_cram_mode_set(1)`, after them (disassembly of `libyaul.a`). The rest changes only in its own copy, which goes out at the next `vdp2_sync`.
A kept picture must therefore be made with Yaul's own `RAMCTL`: both VRAM banks split, colour RAM mode 1. (`vdp2_vram_control_set` clears the mode's low bit, so the mode has to be set after it: Yaul's start is for that moment in mode 0, with the display off or in the same VBlank.) The shelf uses it for that reason, and `sat_loading_take` counts the picture as kept only if the two values are equal, which the `menu` gate asks for.
`src/common/sat_vdp_boot.c` stands in its place in the two native games: with the launcher's note in VRAM, VDP2's memory is left alone and the display is off only inside one VBlank. In Mednafen no frame of the switch differs from the one before.
**Not covered:** a console. Record: [m1.3-polish.md](../research/m1.3-polish.md).

## D-167 — A read of the streamed music that brought nothing ended the music for the rest of the song (M3.3-stream, 2026-12-27)

**Confirmed (Host test on the old code).** Up to the kit `SOR1-M33D`, `sat_audio.c` never started a play of the playing song again: a play that was refused, fell silent or ended short left the music off until the next song, and the slots
repeated the last 128 ms of the ring, because the 68000 writes nothing while its FIFO is empty. **Observed (Hardware, one console, one clip):** *SoR2*'s music went off in the first level with the 4 MiB cartridge in, and the clip
has a pattern that repeats every 128.01 ms. That it came about in this way is an Inference; which read failed, or whether the 68000 stopped, is **not known**.
The clip begins about 23 s after the song's play by the timer; a CD block that did not start the drive again after its first full buffer would end the music at about 22 s, the best lead (Inference, unproven).
**Verified (Host and Emulator):** the play is tried again now where it was, for as long as the song should sound, and an empty FIFO is silent. In Mednafen a full CD buffer pauses the drive about 3 s after a song's start, and from then on the block pauses and
restarts it by itself about twice a second; a block that says "paused" with an empty buffer was never seen without a fault. A new play over one that still runs lets a late sector of the old one in, although the filter has a range, because the range holds it too: every play, a pack's and a whole read's too, pauses the drive first, and fails if the block refuses the pause (Host, register model; up to `e8143efc` packs and whole reads did not pause, and at `5218f518` a refused pause was not looked at). **Not covered:** a console, the lid; [open](known_unknowns.md): whether a console's block takes that pause, which every read now needs. Record: [EXP-0103](../research/experiments/EXP-0103/README.md).

## D-168 — Janus v0.1.0 needs VDP integration work

Confirmed (Host). [EXP-0104](../research/experiments/EXP-0104/README.md)
compiled 23 units on Yaul and 18 with Janus and a forwarding header.
Both GCC 14 header configurations produced the same -O2 pack probe image.

## D-169 — A program of 847,872 B can be staged and started on a stock Saturn (M4.2a-image, 2026-12-31)

**Confirmed (Saturn emulator, `none` and `extram4`; a stub with a pad, not *SoR3*'s code).** Nothing in Low WRAM below the music's ring (`0x002CF000`) is needed once the launcher has begun a switch, so an image can be staged from `0x00200000`. The started program's CRC-32 of its own image in High WRAM equals the file's at every start. *SoR3* alone uses this; the other programs keep 400 KiB at `0x00250000`.
Yaul's start writes to `.data` before `user_init`: a program that checks its own image must do so in `.ctor`, which `crt0` calls first. **Not covered:** a console. Record: [m4.2a-image.md](../research/m4.2a-image.md).

## D-170 — Link-time optimization copies Yaul's "uncached" functions into cached code (M4.2b-speed, 2026-12-31)

**Confirmed (Host: disassembly of two builds with the pinned Yaul).** `cpu_cache_area_purge` is marked `__uncached_function` and lies at `0x2602A0B6` in the bench's image, so that it runs past the cache. Called directly, it was copied into the caller at `0x06004A0C` instead, and ran from the cache there: the mark is a section, and a copy in the caller does not keep it.
A call through a `volatile` pointer keeps it uncached (`k_purge` in `saturn/spanbench/main.c`). Code that relies on such a function running uncached must look at the disassembly. Whether the finished games have such copies was not looked at.
**Confirmed (Saturn emulator, full cache emulation).** The function does clear the lines it is given: 114 searches in a purged list cost 34.7 cycles more each than in a warm one, 6.6 for each line read. Record: [m4.2b-speed.md](../research/m4.2b-speed.md).

## D-171 — *SoR3*'s game is 60,499 instructions to lift, and little of it is *SoR2*'s (M4.2c-queue, 2026-12-31)

**Confirmed (Host).** The USA's program has 57,357 instructions of the game that something reaches, Japan's 57,011; 3,142 of Japan's have no like in the USA. Europe is the USA's program with other constants in 28 routines and other tables in two. Everything that ran on the 22 recorded routes lies in the three manifests.
889 instructions (878 in Japan) are reached by nothing that was found: no call, table, taken address or recorded jump leads there. Of the 60,499, 7,576 ran on no route of any edition.
**Confirmed (Host).** By instruction shape in the same order, 85 routines with 2,193 instructions are at least half alike to one that is lifted from *SoR2*. The same routines read backwards give none.
**Confirmed (code; Host traces).** *SoR3* has no global base register: A4 to A6 mean what the caller put there. Flags are results after 591 calls. 42 rows of the queue can return past their caller, twelve of them past two; 69 can come to the frame wait. Every live path of both programs was followed with its stack (`tools/decomp/stack_walk.py`); six rows' waits and 18 rows' ways out were only read, no run took them.
In `$015CCC` (Japan `$016B1E`) the original would return to an address in work RAM if no slot is free for a new object (read, never seen).
**Not covered:** code reached by an address worked out in a way the graph does not know, on a path no route took. Record: [m4.2-sor3-enumeration.md](../research/m4.2-sor3-enumeration.md).

## D-172 — What a lifted *SoR3* routine leaves out can be found by what its replays did not run (M4.2d-harness, 2026-12-31)

**Confirmed (Host; a made-up cartridge, and five files of the queue).** The lifted code names cartridge addresses, so a missing case of a jump or a forgotten value of one edition cannot be found by looking for numbers in the C. It is found by running:
for each row the harness knows its instructions in each edition, those that are not alike there (another number, a way to other code, other code beside it), and where its jumps and branches lead, and refuses the row until replays that pass have run all of them. A planted missing case, a planted missing value of Europe's and a case that nothing ran were each refused.
**Confirmed (Host).** What callers read can be found by running too: with one changed register spoilt after the return, the caller goes another way. In batch 2's first file this showed seven results that the author had missed.
**Confirmed (Host).** A recorded state hides faults because bytes already have the value, or nothing changes during a frame wait. Running each replay again with other work RAM on both sides shows them: 13 wrong versions of the C in eleven rows had passed before and were refused then.
**Not covered:** a jump target that neither the graph nor a route knows (the C stops there, but nothing says so before); whole games. Record: [m4.2d-harness.md](../research/m4.2d-harness.md).

## D-173 — *SoR2*'s demo changes a player's character in a stage that is under way, and the packs came too late (M2.3-demo-halt, 2026-12-31)

**Confirmed (Host and Saturn emulator).** The attract demo's mode begins with both players' work RAM clear, so the residency rule loads Stage 1 and Max (kind 0). Three ticks later the set-up (`$005E74`) names Axel, and the VBlank handler of the same frame sends 1,056 B of his art from `$084CD0`.
The rule took the change for a join in the middle of a stage and answered the miss with a read over frames, so the read found nothing: `no pack $084CD0`, the halt screen, at frame 5,195 of a game that nobody touches. A demo passes that if Axel is still loaded from a game before.
A player who joins in play while the next section's objects are read met the same (`$0E968C`; Host, real packs).
**Confirmed (Host and Saturn emulator), the second fault:** a stage's and the demo's set-up unpack `$1BBE80` before they write the stage word `$FFFC42`, and only `STG1` and `MENU` held it. After a game that ended in Stage 2 to 8 the next demo or new game halted (`no pack $1BBE80`).
**What was run:** the first halt on the Saturn (Mednafen) for the USA, Streamed on `none` and `extram4` and Synthesized on `none`; in Japan and Europe on the host only. **Supported (history, no old build run):** the first fault dates from `507cc055` (2026-12-09).
**Repaired:** on a miss nothing is read over frames, and `COMMON.PAK` holds `$1BBE80`. **Rule for the pack layout:** what a set-up reads before it writes the stage word belongs to every stage. **Rule for the next game:** a host model must bring its packs up to date where the Saturn does, after the VBlank handler; one step earlier hid this. *SoR1* reads all its packs at boot and does not have the fault.
**Not covered:** a console. Record: [m2.3-demo-halt.md](../research/m2.3-demo-halt.md).

## D-174 — *SoR2* in Japan: the last boss throws an object before he gets up, and "Japan only" routines were left as halts (M2.3-jp-throw, 2027-01-01)

**Confirmed (Host; Saturn emulator, one route from Stage 8 into the demo).** On a Japanese console `$01E70A` leaves +`$C4` of enemy kind `$30` at 0. Still seated (`$01ED60`) he then throws a small object, which falls, lies still and blinks, and goes (`$01EE12`, `$01EE56`, `$01EE8C`). An export console sets +`$C4` to `$20`, and he never does.
The native game halted there, so no Japanese game could be finished. Three whole-game routes, played on until they finish Stage 8 in Japan, run the throw, and so does the kept route `jp-stage8`. The USA and Europe editions do not have the fault.
**Repaired:** the three routines are lifted. Japan now runs from Stage 8 through the ending and the credits to the demo, equal to the reference at every tick.
**Rule:** "Japan only" in a coverage list means reachable. It is not closed until the code is lifted and a route in that region runs it.
**Rule for builds:** a route build may use 32 KiB more of High WRAM than the shipping one. Link the shipping build too: this change first broke only that one.
**Not covered:** a console. Record: [m2.3-jp-throw.md](../research/m2.3-jp-throw.md).

## D-176 — *SoR3*'s packs carry each Nemesis stream's code table, because the game reads what the unpacker leaves (M4.2e-nemesis, 2027-01-02)

**Confirmed (Host, all three cartridges).** The original builds a stream's code table at `$FFF800`–`$FFF9FF` and then uses the same block for other data: `$01A1BA` (Japan `$01AFF0`) counts on from a word of the last table, `$030F` in nine of the 22 recorded games, `$0201` in two.
**Decision:** the packed table, at most 139 B, is an entry of its own at the stream's address + 2. Only the bytes that the game reads would have been smaller, but nobody can show which these are. The packs grow by 73 to 75 KB an edition and every one still fits.
**Rule:** an unpacker's work area is part of what it leaves. Before it is waived in a comparison, look for everything else that reads the block.
**Not covered:** a Saturn. Record: [m4.2e-nemesis.md](../research/m4.2e-nemesis.md).

## D-175 — *SoR2*'s byte `$FFFC3F` does not say that the game is paused; the script object does (M2.3-pause-timeover, 2027-01-02)

**Confirmed (Host, USA: 34 runs, 1,657,106 ticks, against the program counter; Saturn emulator, six pictures).** `$FFFC3F` is also up in fades, the game over, the duel's round end and, after a Start in it, the rest of the time over. The paused frame `$007802` runs on a tick exactly when the stage frame `$00762C` is the mode's handler, the byte is set, and the script object at `$FFFA40` holds the limit `$0780` (+`$0A`) and the mode 0 (+`$0E`).
The pause menu had gone by the byte and a Start, and was missing when a pause begun in the time over outlived it. It goes by this rule now.
**Not covered:** a console. Record: [m2.3-pause-timeover.md](../research/m2.3-pause-timeover.md).
