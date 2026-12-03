# Research and Development Tasks

## Current state

**December 3 decision review.** SoR1 has a playable hardware prototype, SoR2
USA has whole-game emulator coverage with a 4 MiB cart, and SoR3 USA has a
host workload study. The [collection direction review](research/collection-direction-review.md)
compares five porting paths and proposes a normal-health two-player SoR2
reference fight as the next test. EXP-0100 remains paused at 1.4 scored
hitches per minute. The proposed release priorities await Colin's decision.

Workspace maintenance is complete for the November 28 cleanup. Older local
evidence and retired card images are recoverable from the verified homelab
archive documented in the [research log](research_log.md#2026-11-28-workspace-cleanup).

Source intake is complete. The [catalog](references/README.md) identifies six
retail cartridge payloads across the trilogy. Start the source baseline with
the first game's World cartridge as a working choice. Its shared English/Japanese
dump allows regional behavior to be tested while holding the input bytes fixed.
Both emulator builds and their separate profiles are recorded in
[EMU-001](research/experiments/EXP-0001/README.md). The
[pinned Yaul build](docs/saturn-build.md) produces the synthetic Saturn
diagnostic, which [booted and registered Start presses in Mednafen](research/experiments/EXP-0003/README.md).
The [World cartridge baseline](research/experiments/EXP-0004/README.md)
is repeatable through the opening stage. Its [USA and Japan comparison](research/experiments/EXP-0005/README.md)
records regional differences at boot and during the opening narration.
The [Saturn subsystem diagnostic](research/experiments/EXP-0006/README.md)
passed its Mednafen checks, and both `MODE1/2352` `BIN/CUE` diagnostics
(`HW-001` and `SYS-001`) passed on physical Sega Saturn hardware via Satiator
([EXP-0008](research/experiments/EXP-0008/README.md)). Working architecture
notes and the [World hardware profile](research/experiments/EXP-0007/README.md)
are complete for `ARCH-001`, unblocking `PORT-001`.

| ID | Status | Depends on | Acceptance evidence |
| --- | --- | --- | --- |
| ENV-001 | Done | | Locked Python environment, source hash tool, synthetic tests, research docs, and local artifact rules are in place. |
| SDK-001 | Done | ENV-001 | Pin a Saturn SDK, compiler and image builder. Record exact commands that build a minimal synthetic test image and its checksums. |
| EMU-001 | Done | ENV-001 | Identify exact stock Saturn and Genesis/Mega Drive emulator builds. Document isolated configurations and record the Saturn binary identity. |
| REF-001 | Done | ENV-001 | Catalog the available cartridge editions and source provenance in `references/`. Hash approved local candidates without modifying them. |
| EMU-002 | Done | SDK-001, EMU-001 | Boot the synthetic image using its CUE in the Saturn emulator. Display a build ID and show a visible response to Saturn pad input. |
| HW-001 | Done | EMU-002 | User-reported Satiator run of hashed `MODE1/2352` `saturn-diagnostic` BIN/CUE confirmed cold boot and expected diagnostic behavior on physical Saturn hardware ([EXP-0008](research/experiments/EXP-0008/README.md)). |
| SYS-001 | Done | EMU-002 | Mednafen, static memory, and user-reported physical Saturn Satiator run of hashed `MODE1/2352` `saturn-subsystems` BIN/CUE confirmed expected behavior ([EXP-0006](research/experiments/EXP-0006/README.md), [EXP-0008](research/experiments/EXP-0008/README.md)). |
| REF-002 | Done | REF-001, EMU-001 | Record one baseline for a chosen source release, including cold-start settings, input sequence, and frame-count convention. Confirm repeatability on the pinned reference build. |
| ARCH-001 | Done | HW-001, SYS-001, REF-002 | Working architecture, VDP2 schedule, and trilogy budget recorded in [architecture.md](docs/architecture.md) and [EXP-0007](research/experiments/EXP-0007/README.md), with Satiator hardware confirmation in [EXP-0008](research/experiments/EXP-0008/README.md). |


## Port and collection milestones

| ID | Status | Depends on | Acceptance evidence |
| --- | --- | --- | --- |
| REG-001 | Done | REF-002 | Repeat the World cartridge baseline under USA and Japan settings. Record boot screen, language, timing mode, and a reproducible input sequence for each. |
| PORT-001 | In progress | ARCH-001, REG-001 | Demonstrate a first-game playable segment from cold boot with movement, combat, scrolling, audio and two pads. Replay a reference route and report the first divergence. Checkpoints 1–18 cover the [host runtime](research/experiments/EXP-0009/README.md), [Saturn video boot](research/experiments/EXP-0010/README.md), [AOT boot through the opening](research/experiments/EXP-0011/README.md), [synthetic WRAM timing and hardware pass](research/experiments/EXP-0012/README.md), [runtime WRAM split](research/experiments/EXP-0013/README.md), [synthetic full-frame timing in Mednafen](research/experiments/EXP-0014/README.md), [independent Emir cross-check](research/experiments/EXP-0015/README.md), [AOT loop optimization](research/experiments/EXP-0016/README.md), [continuous SCSP PCM playback](research/experiments/EXP-0017/README.md), [per-frame RAM parity with exact 68000 timing](research/experiments/EXP-0018/README.md), [instruction-level interrupt, Z80-bus and YM2612 timing](research/experiments/EXP-0019/README.md) (work RAM identical through frame 1223, all 17 checkpoints matching), [a verified model of the Z80 DAC sample driver](research/experiments/EXP-0020/README.md), [its runtime implementation](research/experiments/EXP-0021/README.md), [the Saturn route benchmark with first speed work](research/experiments/EXP-0022/README.md) (5.3 → 3.3 refreshes per Stage 1 frame), [region translation and cheaper scanlines](research/experiments/EXP-0023/README.md) (Stage 1 68000 emulation within one refresh; 1.58 refreshes per frame with video), [fallthrough profiling, streamlined memory helpers, and within-segment dead-flag elimination](research/experiments/EXP-0024/README.md) (Stage 1 emulation 3,031 ticks/frame, 1.37 refreshes/frame with video, 612/820 frames within one refresh), [per-frame cost attribution, inline work RAM access, changed-contents video tracking and frame pacing](research/experiments/EXP-0025/README.md), and [batch decompression/transfer kernels, division translation, combat route, and VDP2 conversion fast paths](research/experiments/EXP-0026/README.md) (`boot 99.4%`, `title 99.7%`, `stage1 99.9%`, `load 98.2%`, `busy 100.0%`, `combat 99.5%`, `0` tile mismatches, `BENCH_VERIFY=1` digest `283C8AA5`), and [absolute frame pacing with six refreshes of catch-up](research/experiments/EXP-0027/README.md) (`boot 100.2%`, `title 100.0%`, `stage1 100.0%`, `load 100.0%`, `busy 100.0%`, `combat 100.0%`; exactly one VBlank per frame in every window, emulation totals unchanged). Physical hardware validation, DAC playback on the SCSP, FM/PSG synthesis on the slave SH-2, and full Stage 1 replay remain. Group console validation at larger integration milestones. |
| PORT-002 | Pending | PORT-001 | Verify first-game progression through the ending and record two-player, continue, regional and hardware results against named routes. |
| PORT-003 | Pending | PORT-001 | Establish separate baselines for the two retail game-two payloads. Verify progression, audio, two-player behavior and regional differences against the selected editions. |
| PORT-004 | Pending | PORT-001 | Establish separate baselines for the three retail game-three payloads. Track routes, endings and regional differences per edition through emulator and console checks. Host intensity study: [EXP-0070](research/experiments/EXP-0070/README.md). |
| HACK-001 | Pending | PORT-002 | Validate the build-time `.ips`/`.bps` patch pipeline, capability-flagged runtime (`6-button` pad, cartridge `SRAM` → Saturn BUP), and per-hack AOT trace seeding using *Streets of Rage Plus* on *SoR1 World* (stock 2 MiB WRAM). |
| HACK-002 | Pending | HACK-001, PORT-003, PORT-004 | Integrate and verify curated trilogy QOL and remix editions (*SoR2*: *Restoration*, *Revisited / Enhanced*, *Sandbox*, *Syndicate Wars*; *SoR3*: *Bare Knuckle III* English Translation + Fix Patch, *SoR1 + SoR2 Music Mix*) against host and Saturn checks. |
| HACK-003 | Pending | HACK-001, PORT-003 | Run host-side go/no-go triage (flat `<= 4 MiB` mapper, Z80 sound driver, single-stage ROM working set, 68k/VDP load) for *TMNT: Shredder's Re-Revenge* and integrate as the v1 Bonus showcase if viable on stock Saturn (or optional 4 MiB cart); defer or drop if prohibitive. |
| COLL-001 | Pending | PORT-001 | Prototype the *Sonic Jam*-style `320×224` 3D-cover shelf → edition-select launcher, table-driven manifest, `local/art/covers/` override fallback to committed defaults, 1:1 6-button mapping + `L + R + Start` return, and stock-Saturn paged ROM streaming (with optional 4 MiB RAM cart fast-path). Verify cold launch, return and relaunch with clean input and audio state. |
| REL-001 | Pending | PORT-002, PORT-003, PORT-004, HACK-001, HACK-002, HACK-003, COLL-001 | Rebuild the collection from identified local retail inputs, optional local patches, and optional local cover art. Verify each supported selection and record image hashes, console configuration, tested routes and outstanding defects. |

The later milestones describe proposed coverage. Edition, ROM-hack, and launcher
design decisions are recorded in [architecture.md](docs/architecture.md) (section
7); generic user-patchable custom slots remain a post-v1 stretch goal.

PORT-001 speed checkpoints continue in [EXP-0027](research/experiments/EXP-0027/README.md).
[EXP-0028](research/experiments/EXP-0028/README.md) measured audio synthesis.
Unmodified ymfm YM2612 at 53 kHz plus the PSG takes 12.7 refreshes of one
SH-2 per guest frame, so real-time FM needs a cache-sized lower-rate core or
SCSP FM translation before the slave SH-2's time is shared out.
[EXP-0029](research/experiments/EXP-0029/README.md) translates the YM2612
writes into SCSP FM slots for 0.21 refresh per frame. Its loudness agreement
with Genesis Plus GX (0.80) is close to ymfm's (0.82), and timbre needs
calibration. [EXP-0030](research/experiments/EXP-0030/README.md) puts that
sound in the port: emulation is unchanged and every window keeps 100%. Sound
costs up to 0.22 refresh of master time per frame in combat (DAC model and
ring writes), and the playable image boots with music.
[EXP-0031](research/experiments/EXP-0031/README.md) runs a 68000 register
sequencer on the sound CPU, so FM, PSG and DAC changes share the SCSP's
clock. Drums and bass now agree within about 1 ms, where they drifted up to
tens of ms apart. Gentler pacing cuts timeline jumps on the route from 29 to
4, with emulation, speed and step cost unchanged.
[EXP-0032](research/experiments/EXP-0032/README.md) has the sound CPU fill
the DAC ring from 2-byte runs and batches the SH-2's DAC path. Combat step
time fell from 2,318 to 2,168 ticks per frame.
[EXP-0033](research/experiments/EXP-0033/README.md) decodes the Z80 driver's
DAC samples on the sound CPU from play requests. Combat step time is 1,656
ticks per frame (1,553 without sound), with digests and 100% speed
unchanged.
[EXP-0034](research/experiments/EXP-0034/README.md) ran the port on the
console. Sound needed the sound CPU started before the peripheral INTBACK,
with retries. A random emulation divergence came from the BIOS not saving
MACH/MACL around SCU interrupts; with every handler wrapped, three runs
matched the reference exactly. The console's master SH-2 is the remaining
problem: it takes about 60% more time per frame than Mednafen predicts, and
the game slows down as Stage 1 gets busy. Next: profile on the console (`SOR1-PROF`),
then move video conversion and sound translation to the slave SH-2, then
speed up the translated code; a native rewrite stays an option (EXP-0034).
[EXP-0035's heavy record](research/experiments/EXP-0035/heavy.md) adds a
5,400-frame benchmark route (`BENCH_HEAVY=1`): in Mednafen's full cache
mode the candidate image takes 98% of a frame in the fight at the bar and
120% in the police special.
[EXP-0042](research/experiments/EXP-0042/README.md) ran the second and
third games' USA cartridges in the host runtime. Both boot and play Stage 1
without a Z80, and ask for 4,600–7,600 non-idle 68000 instructions per
frame in ordinary fights against the first game's 2,500–3,200. Scaled by
the first game's cost per instruction, the engine as it stands would run
them at about half speed (Hypothesis); full speed needs 2 to 3 times less
SH-2 time per 68000 instruction. Their 2 MiB and 3 MiB cartridges do not
fit in the Saturn's work RAM. The first console card (EXP-0035) is suspended.
The direction is now a [native rewrite](docs/superpowers/specs/2026-11-26-native-rewrite-design.md):
hot 68000 routines become C written for the SH-2, working on the game's own
work RAM and installed by entry address, each checked against the Mega
Drive runtime; code not yet rewritten keeps running on that runtime. [EXP-0043](research/experiments/EXP-0043/README.md) made five of the
second game's sprite routines native on the host: equal to the original on
about 4,000 captured calls each and over the 9,300-frame route, removing
33–42% of the interpreted instructions per frame. [EXP-0044](research/experiments/EXP-0044/README.md) timed them in Mednafen:
9.3 SH-2 cycles per 68000 instruction warm and 18.1 cold, against 55.3 and
71.0 for the translated code. [EXP-0045](research/experiments/EXP-0045/README.md) and
[EXP-0046](research/experiments/EXP-0046/README.md) brought the native
entries to 22: interpreted instructions per frame are 2,513 in the busy
window against 7,179 plain. [EXP-0047](research/experiments/EXP-0047/README.md)
runs the second game translated on the host with natives called directly.
Translated indirect calls and the first Saturn-emulator route measurements are in
[EXP-0047](research/experiments/EXP-0047/README.md) and [EXP-0048](research/experiments/EXP-0048/README.md).
The native-to-guest call repair and stricter parity rules are merged; with
22 entries the busy street costs 163% of a frame in Mednafen (203% for a
same-revision five-entry control, 234% plain) and the quieter fight 106%.
A [performance audit and alternative plan](research/experiments/EXP-0048/phase-audit.md)
times the busy street's gameplay update at 3,273 ticks and its guest music
driver at 1,192 with five natives. The proposed scene-level port is under consideration.
The music driver is native instead ([EXP-0049](research/experiments/EXP-0049/README.md)):
all four parts are C and proven against the 68000 driver (24 entries). In
Mednafen the street costs 138% of a frame, the alley 130% and the quieter
fight 83%; the busy scenes still need about 1,100–1,300 ticks a frame less.
Gameplay batches 4 and 5 ([EXP-0050](research/experiments/EXP-0050/README.md))
brought the native entries to 49, and the relaxed timing modes no longer
model the VDP's write FIFO: the street costs 109% of a frame, the alley
102% and the quieter fight 71% in Mednafen. Left: the player and enemy
handlers, the remaining VDP write and DMA cost, the music driver's device
polling, video conversion, and the console.
Batch 6 ([EXP-0051](research/experiments/EXP-0051/README.md)) made the
player's and the enemies' walk handlers native (53 entries): the route's
three windows averaged 98%, 65% and 91% of a frame in Mednafen.
[EXP-0052](research/experiments/EXP-0052/README.md) landed four system-wide
pre-console speedups (video conversion fast paths in `saturn_video.c`,
native-aware AOT profile `sor2_aot_profile_natives.txt`, aligned VDP
transfers / bus reciprocals / `nat_w16` `quick_write16`, and direct
`fast_md` sound device access): all gameplay segments now pace at 100% in
Mednafen full-cache mode (82.9% Street, 59.3% quieter fight, 77.8% Alley;
`600/3000/600/1800/600` V-Blanks, `CHECKS 900 ALL OK`, bit-identical
`3CE1334A` host/Saturn WRAM parity). Next: a physical Saturn console test,
routes covering more of the game, and the third game.

The first SoR2 console test ([EXP-0053](research/experiments/EXP-0053/README.md))
ran on a physical Saturn (Satiator + 4 MiB RAM cart, images from `2c7ad78`):
`SOR2-BENCH` matched all 900 work RAM checks (`3CE1334A`), `VDP2 MAPS 9C7EB20B`,
and `TILES BAD 0`, with hardware `STEP/F` within `1.5%–2.1%` of Mednafen's
full-cache model (`2,662 + 415 = 3,077 / 3,507` ticks in Street, `603` VBs).
Playtesting `SOR2-PLAY` through Stage 1's Jack encounter hit severe off-route
slowdown (non-AOT interpreter fallback and `$00B4CC`/`$00BD06`/enemy hand-backs)
and silent PCM drums/voices (`md_dac.c` hardcoded to SoR1's `0x019B` Z80 table
while SoR2 uses `0x01BF` + banked 68000 ROM samples, plus missing LFO in
`ym_scsp.c`). Next: SoR2 local+banked PCM & LFO audio fix, full-Stage-1 AOT +
native coverage (8-way moves, specials, Jack), and Slave SH-2 conversion offload.

[EXP-0054](research/experiments/EXP-0054/README.md) fixed the second game's
missing drums and voices: the DAC model follows its driver's banked ROM
samples (table `$01BF`, banks from `$060000`), the Saturn caches them in sound
RAM, the port applies the Z80's own `$2B`/`$B6` writes and clears the BIOS's
SCSP DSP program. Emulation and pacing unchanged. YM2612 LFO maps to the SCSP slot LFO. A ring-wrap bug from EXP-0033 and the BIOS DSP program
had been overwriting the cache (the "horn"). Open: console listening.

[EXP-0055](research/experiments/EXP-0055/README.md): before moving video
conversion to the slave SH-2, a running slave costs the master 11% in
Mednafen even asleep, about what the conversion costs. Next: the console A/B
(slave stopped vs asleep) decides whether the offload can pay.

[EXP-0056](research/experiments/EXP-0056/README.md) starts SoR2's off-route
speed work with a deterministic 600-frame alley fight including direction
changes, a special and a jump. At the same 6,000-instruction AOT budget the
expanded default profile cut the added window from 2,753 to 2,587 step
ticks/frame in Mednafen full-cache mode. Both builds held 600 VBlanks and
matched all 960 host WRAM checks. Next off-route checkpoint is a replay
that reaches Jack and measures his encounter.

[EXP-0057](research/experiments/EXP-0057/README.md) adds a searched 14,160-frame
replay that reaches Jack (on screen from frame 13,556). With EXP-0056's
profile the walk there ran at about half speed in Mednafen full cache
(6,327 step ticks/frame) and Jack's first 600 frames at 61% (5,258): the
console slowdown, reproduced. The route's profile, now the default, brings
them to 3,212 and 3,380 ticks (95% and 91% speed), with `CHECKS 1416 ALL OK`.
What remains is translated code: the native object pass `$020BDC` hands back
whenever `$01101A`'s linked-object path is live (byte `+$32` bit 0), and the
background scroll `$003162` covers only one section handler. Next: make those
native, then a console run of the route.

[EXP-0058](research/experiments/EXP-0058/README.md) made them native (`$01101A`
as entry 54, called as C from the object pass; `$003162` handlers for
sections 4–10). Parity holds on both routes and the hand-backs on the route
to Jack fall from 11,413 to 5,182. In Mednafen full cache the walk to Jack
now runs at full speed (2,837 step ticks/frame, 3,960 refreshes) and Jack's
first 600 frames at 97% (3,113, 618 refreshes). With the natives EXP-0056's
smaller profile is faster than EXP-0057's, so it is the default again.
On the console (`SOR2-JACK`) the route passed all 1,416 checks and ran the
walk to Jack at 98.9% speed and Jack at 93.2%, step time 1.5–2.0% above
Mednafen's. Free play (`SOR2-PLAY`) showed sound clips cut short, wrong
walking tiles, and in the lounge after Jack slowdown, torn audio and a hang.
Next: reproduce the lounge hang on a route, then the sound and sprite faults.

[EXP-0059](research/experiments/EXP-0059/README.md) reproduced the hang on a
22,320-frame route through the lounge: at the change to Barbon's section,
`$00DE6A` handed itself back inside `$00DD8A`'s native call and the new
section's script waited for a frame, which stops the CPU there. `$00DD8A`
now hands itself back at entry first; the route runs to the end in Mednafen
(`CHECKS 2232 ALL OK`, lounge at 99.8% speed), and free play shows a guest
CPU fault on screen. On the console `SOR2-LOUNGE` ran all 22,320 frames
past the old stop with all checks passing (lounge 99.0% speed on this route).
Next: the cut-short voices and the wrong walking tiles.

Free play then stopped in the boss fight on the new fault screen (PC
`$001A70`): an enemy hit-stop waiting a frame inside `$00DD8A`'s call.
[EXP-0060](research/experiments/EXP-0060/README.md) lets a native routine
hand the rest of itself to the 68000 code part way (`nat_rest`); the three
group and player runners hand off at a non-native handler's JSR. A 28,740-frame
route into the boss fight runs in Mednafen (`CHECKS 2874 ALL OK`), and with a
profile widened over it every window is at 97–100% speed. High WRAM is now
within 10 KiB of its limit in the benchmark image. Next: console check of
the boss fight, then the voices and walking tiles.

The work from here follows the
[speed and quality plan](docs/superpowers/specs/2026-11-28-sor2-speed-and-quality-plan.md):
a whole-game coverage bot finds slow code and faults automatically, then
memory, profile, natives, picture timing (sprite tiles, scroll tables) and
sound (the `$A01FF6` flag behind cut voices, pacing during slowdown), with
console timing runs only at milestones.

[EXP-0061](research/experiments/EXP-0061/README.md) fixes the cut voices on
the host: the Z80 driver's `$A01FF6`, which holds the music's drums back
while a voice plays, now comes from the DAC model on its own timeline (with
the ROM window's waits and the Z80's stops during bus holds). Up to where
the game diverges from Genesis Plus GX (frame 5,238 of EXP-0057's route) the
sample requests and `$FFA52D` agree frame by frame; cut samples keep their
tails on the host and the Saturn. All parity gates pass; the second game's
plain totals and all seven work RAM check tables (both games) changed and
were regenerated. Next: hear it on the console.

[EXP-0062](research/experiments/EXP-0062/README.md) adds the coverage bot (a
forking bot server and a two-chunk lookahead driver, life held on the host).
Three play styles cleared Stage 1 with no fault in about 80,000 tries each.
Native parity passes for one style; two diverge after a Grand Upper and a
special, though every native call there replays exactly (a time-dependent read
is the lead). Under the bot's play Stage 1 runs at 93–100% speed in Mednafen.

[EXP-0063](research/experiments/EXP-0063/README.md) explains that divergence:
timing, through the bus refresh. Native routines charged it only after they
returned, so their YM2612 polls and FIFO waits came early; they now charge
it before each device access. The `air` route's first divergence moves from
frame 4,119 to 20,596 and its final picture now matches; `brawl` still
diverges at 5,967, because natives charge each refresh at its deadline and
the original at its next instruction start (a residual of tens of cycles a
frame). Without the refresh the natives are exact on both routes; relaxed
timing (the Saturn's) is unaffected. SoR2 parity passes in all timings and
the check table is unchanged.

[EXP-0064](research/experiments/EXP-0064/README.md) addresses the console's
picture faults (Part C). The VDP1 redraws its whole command table every
field and the table's DMA starts at once, so tiles uploaded before a new
table were drawn with the old one; VDP2 tiles, maps, line scroll tables and
colors changed mid-screen while the scroll registers waited for the VBlank.
Now: two VDP1 tile stores, VBlank queues for map entries, tiles, colors and
the backdrop, uniform scroll in registers, second map and line scroll
copies for full rewrites, and video timing counts plus a last-frame digest
(VFIN) in the report. All Mednafen checks pass with the picture unchanged;
the bot routes run 0.4–1.4% slower. Console milestone 1 (`SOR2-S1-BRAWL`):
every check and digest matched, no garbled sprites or line distortion were
seen, and the first six windows ran within 2% of Mednafen's whole frame
time (three are 89–93% speed). The last window was 65% slower with the sound
register queue full (`RQ 2C7/2C6`): the stall after the boss that looked
like a hang. Next: fix the sound queue stall, then Part B speed.

[EXP-0065](research/experiments/EXP-0065/README.md) finds the sound queue
stall: the sound CPU's sequencer compared an entry's time with its clock (128
wave samples per SCSP sample, 32 bits) by a signed comparison, so an entry due
just before the clock passed 2^31, 380 s after the sound CPU started, never
came due and the queue stopped; each frame then waited 93 ms for room. A host
test on the real sequencer stalls with the old program and drains with the
fix; the parent `air` image stalls in Mednafen exactly where its clock crosses
and not with only the sequencer changed. The sequencer now tests the sign of
the difference; a frame waits at most 64 samples for queue space, and after a
drop every slot is sent again. The report shows the 32-bit clock and the
pacing counts. All Mednafen checks pass; 17 of 21 bot windows are 1–17 ticks
faster, four 1–3 slower. The counts show the audio tearing is the lead
steering's jumps (about one forward jump in ten frames), a separate cause
(D3). Console image `SOR2-S1-BRAWL` (`5018b9b`) built for a rerun. Next: the
console rerun, then Part B speed.
[EXP-0066](research/experiments/EXP-0066/README.md) (Part B1) moves the
cold translated code to Low WRAM: `aot_recomp --hot-insns` keeps the
hottest 3,000 instructions in High WRAM and links the rest at `0x00280000`
from a `COLD.BIN` loaded at boot. The second game's budget is now 9,000
instructions (its whole profile) and its images still keep about 240 KiB
of High WRAM free (5.5 KiB before). In Mednafen every route passes with
the same final work RAM and maps, and the bot routes' windows run at
90.5–99.1% speed (88.8–98.7% before). The first game's exact, bulk and
transfer images fit again at 6,000. Console image `SOR2-S1-BRAWL-B1`
measures the console's cost for Low WRAM code; the `HW-COST` image
(`CODE LO`) has never run on the console. Next: B2, a profile from the
bot's play.
On the console the merged image (`SOR2-S1-BRAWL2`, `1640842`) passed every
check, and its frames ran 1.017–1.021 times Mednafen's, the same ratio as
before the split, so Low WRAM code costs nothing extra on the route. The
boss window went from 5,568 to 3,389 ticks, and only window 2's mean is
over budget, by 4 ticks. The route ended 5.7 s before the sound clock's
2^31 crossing, so the EXP-0065 fix is not yet tested on the console; the
`air` route crosses it and is the next console check. `HW-COST` ran on the
console for the first time: all 24 rows are within 0–10% of Mednafen
with full cache emulation (D-059). Next: the `air` console run, then B2.

Colin will not run hardware again until the image plays at full speed, so
the speed plan's gate is now measured in Mednafen with full cache
emulation (within about 2% of the console). [EXP-0067](research/experiments/EXP-0067/README.md)
builds the instruments: per-frame records read from Mednafen's save state,
ranged sampling, and whole-game benchmark routes. The coverage bot plays
all eight stages to the ending in three styles with no fault, and the
Saturn image ends each with the host's work RAM, so the whole game plays
correctly. Stage 1 runs at 96% speed, Stages 2–8 at 17.5–87%: their 68000
code is mostly not translated (the profile came from Stage 1 routes), and
each interpreted instruction costs about 2,000 SH-2 cycles. Next: a
whole-game translation profile (EXP-0068), then the interpreter's step
cost.
[EXP-0068](research/experiments/EXP-0068/README.md) makes the second game's
translation profile from the whole-game routes: at the same 9,000-instruction
budget it covers 98.6% of the executed 68000 instructions (66.2% before), and
every stage now runs at 82–100% in Mednafen (17.5–87% before), with parity in
every timing and over the whole-game routes. A cost model from the per-frame
records shows an interpreted instruction costs about 2,000 SH-2 cycles,
100 times a translated one, so the remaining 30–150 interpreted
instructions a frame are the largest cost left. Next: B5, the interpreter
step.
[EXP-0069](research/experiments/EXP-0069/README.md) makes four cuts: the
translator handles CCR immediates, BCD and native entries; the guest VRAM moves
to High WRAM with a larger cold-code area; the `$1FF6` voice model ends plays in
one step; and the heaviest 68000 code of the routes, the line-scroll handler at
`$003448`, runs natively. Every check passes and every route ends with the
host's work RAM. 22 of the 24 whole-game windows now meet the gate's
3,400-tick mean (none did before); `air`'s Stages 7 and 3 miss by 112 and 24
ticks, and no window yet runs one refresh a frame (94.7-100%). Next: the
remaining heavy handlers and loops, per-frame peaks, and the interrupt code's
SR writes.
[EXP-0071](research/experiments/EXP-0071/README.md) studies the frames that
cost refreshes: they do more of everything, so the steady cost is the target.
The interrupt code's DMA uploads still ran in the interpreter. Translating SR
writes and `RTE` in transfer timing, and making each static test point a block
entry, cuts interpreted instructions from 26.6 to 7.3 a frame in `air` Stages
7–8 with parity on every route. All 24 whole-game windows now meet the gate's
3,400-tick mean (worst 3,241); the routes still lose 0.9–1.8% of refreshes.
Next: the sound driver path and dispatch glue.
[EXP-0072](research/experiments/EXP-0072/README.md) measured dispatch (about
14% of Stage 7) and joined translated regions along their hot dynamic exits:
region entries halved with parity on every route, but Mednafen timed it no
faster (slower with large regions), so it was reverted. Next: the sound
driver path.
[EXP-0073](research/experiments/EXP-0073/README.md) makes each of the sound
driver's YM2612 register writes one native call instead of six, writes the bus
request straight to its handler, caches the PSG pitches the YM conversion
divided for every frame, and times only a frame's first sound write. Emulation
is unchanged on every route; every whole-game window is 60-87 ticks faster
(worst now `air` Stage 7, 3,154) and about 9% fewer refreshes are lost.
[EXP-0074](research/experiments/EXP-0074/README.md) ran the HW-COST rows with
the slave SH-2 idle, sleeping and stopped: in Mednafen a present slave, even
asleep, adds about 0.5-2 cycles to every master access that leaves the cache
(misses, cache-through reads, every store) and nothing to cache hits, so no
slave setup avoids EXP-0055's 11% and an offload of video conversion and sound
would about break even there. Next: the DAC model's bus hook, the remaining
dispatch glue, and VDP emulation.
[EXP-0075](research/experiments/EXP-0075/README.md) handles the Z80 bus request
in place when the DAC model has nothing due (98.7% of requests; releases always):
emulation unchanged, every whole-game window another 62-87 ticks faster (worst
3,072), refreshes lost 9,808 / 9,935 / 8,676. Next: dispatch glue.
[EXP-0076](research/experiments/EXP-0076/README.md) cuts trips between the run
loop and translated code from 16.9 to 9.2 a frame: SR writes raise an interrupt
check only when an interrupt is ready (58 of 1.07 million checks took one), and
the run loop skips translated code at PCs with no block (the frame-wait poll).
Emulation unchanged; every whole-game window another 36-70 ticks faster (worst
3,006), refreshes lost 9,117 / 9,149 / 7,696. Next: the remaining slow frames
(VDP control writes and DMA, conversion, the run loop's lookup).
[EXP-0077](research/experiments/EXP-0077/README.md) takes the DMA start out of
`md_vdp_ctrl_write16` (its inlined copy loops gave every control write a large
prologue), tightens the sprite table compare, and stores DMA words only where
VRAM changes. Emulation unchanged; every whole-game window another 34-41 ticks
faster (worst 2,968), refreshes lost 8,702 / 8,669 / 7,231. Next: conversion.
[EXP-0078](research/experiments/EXP-0078/README.md) wrote the line scroll tables
only where a line changes: no gain (line-scrolled windows up to 14 ticks
slower: scrolling changes most lines), reverted.
[EXP-0079](research/experiments/EXP-0079/README.md) settles how to check
conversion changes: EXP-0078's moving VSEQ came from pacing (late frames are
not waited for, or dropped); unpaced BENCH_VERIFY images give the same VSEQ with
a delay added to every conversion. `tools/saturn/bench_vseq.py` reads VSEQ from
the save state (unpaced captures reach 19 GB). Next: conversion's sprite command
build and tile staging, checked this way; the run loop's lookup.
[EXP-0080](research/experiments/EXP-0080/README.md) stores each VDP1 sprite
command's eight words from registers instead of building a local command and
copying it: identical picture (VSEQ), 1-4 ticks faster in every window, refreshes
lost 8,630 / 8,557 / 7,171. Storing only differing words was 30-41 ticks slower
(the reads miss the cache). Next: the run loop's lookup, tile staging,
`vdp_start_dma` (4.4%).

[EXP-0081](research/experiments/EXP-0081/README.md) runs the
[slave SH-2 investigation](research/slave-sh2-investigation.md)'s first
split: one executable builds the VDP1 sprite list on the master with the
slave stopped (A) or idle (B), or on the slave while the master converts the
planes (C), chosen at boot from `MODE.BIN` (`SLAVE_SPRITES=1`; default
builds unchanged). Picture and gameplay identical in every mode. Mednafen
`air`: B − A +293.6 step ticks a frame, C − A +2,533 refreshes (+1.45%);
Emir: B − A zero, C − A 2 refreshes saved. The split can overlap at most 43
ticks a frame; closed. Next: no larger offload under the Mednafen gate; the
console's B − A decides whether to pipeline the whole conversion against the
next 68000 step. [EXP-0082](research/experiments/EXP-0082/README.md) prepares
that console run: `HW-DUAL` times the master's accesses with the slave idle,
working in its cache, streaming over the bus, asleep and off, the slave's own
accesses and the handoff; the Stage 1 A/B/C/E discs repeat EXP-0081 on the
game. Emulator figures recorded. On the console (2026-11-30), `HW-DUAL`
shows a running slave slowing the master as much as Mednafen charges or
more, even in `SLEEP`; the slave's own accesses are slower and a handoff
costs 326 cycles. Mednafen's penalty is real, so no slave job in the
current port can pay (D-075). `SOR2-S1-A` on the console repeats Mednafen's Stage 1 run 2.1% slower with every check equal; `SOR2-S1-B` gives the console's B − A directly: +317.4 step ticks a frame (+13.2%; Mednafen +272.7). C and E not needed; EXP-0082 closed. Found on
the way: Stage 8's floor is not drawn in Emir (fixed in EXP-0083).

[EXP-0083](research/experiments/EXP-0083/README.md) fixes Stage 8's missing
floor: the conversion put all of plane B on NBG1 below plane A, but Stage 8
draws its playfield on high-priority plane B over a low-priority plane A
backdrop. NBG1 now takes plane B's priority bit per character (VDP2 special
priority; NBG1 2/3, NBG0 and low sprites 2). Stage 8 draws in Emir and
Mednafen; Stages 2–7's high-priority plane B cells (bridge truss, ship
railing, Stage 7 wall) now draw in front as on the host; Stage 1 pictures
unchanged. New Stage 1 `VSEQ` reference `13B6AC3D` (`D3B6AC3D` with the
bit masked). Air route timing unchanged (−3 refreshes, conversion −0.1
ticks a frame).

[EXP-0084](research/experiments/EXP-0084/README.md) asks whether Yaul holds
the port back. Yaul's slave start never writes the slave's bus state
controller (its settings are the BIOS's), and EXP-0082's penalty was
measured with this repository's loops on the slave, so the SDK is not its
cause. Timing every SCU interrupt handler (`BENCH_IRQ_TIME=1`) on the Stage
1 route in Mednafen puts Yaul's handlers at about 31 ticks a frame (0.9% of
the budget; half of it the VBlank-out INTBACK); nothing else of Yaul's runs
in the frame. `HW-BSC` (`HWCOST_SLAVE_MODES=3`) shows both CPUs' bus
registers and times the master with the slave's refresh off and with the
slave in software standby; in Mednafen the slave's refresh is already off
and standby costs nothing. Next: the console run of `HW-BSC`
(`build/hardware-exp84/HW-BSC`).

[EXP-0085](research/experiments/EXP-0085/README.md) puts the emulated
CPU's state (416 bytes) in the SH-2's on-chip RAM, which two-way cache mode
frees (`CPU_ONCHIP=1`; `MD_CPU(sys)` in `md_bus.h`, default build
byte-identical). On the Stage 1 route in Mednafen the stores it saves are
worth 167.5 step ticks a frame, but halving the cache costs 398.8, so the
port runs 231.3 ticks a frame (9.8%) slower. Closed. The 68000 state's
stores (about 170 ticks a frame) bound what holding 68000 registers in SH-2
registers could save on stores alone; cache capacity is worth about 400.

[EXP-0086](research/experiments/EXP-0086/README.md) probes holding 68000
registers in SH-2 registers (plan B3). Work RAM stores use `__may_alias__`
types, so GCC stores and reloads the CPU state around each one.
Declaring the region's CPU pointer `restrict` (`AOT_RESTRICT=1`) lets GCC
keep values live but makes the code 3% larger and the Stage 1 step 7.9
ticks a frame slower. From EXP-0085, removing every store to the CPU state
could save at most about 230 ticks a frame (registers, flags and exit
bookkeeping together), so the full translator change would gain a few
percent at best. Not started.

[EXP-0087](research/experiments/EXP-0087/README.md) adds step-ahead
pacing (`PACING=2`): after a hand-over the next frame's 68000 step starts at
once, and its conversion waits for the frame before to be committed, so the
one set of staged changes is kept and no buffer is added. On the whole-game
`air` route in Mednafen, refreshes showing no new frame fall from 11,275 to
1,886, no frame goes unshown (10,256 before), and slowdown episodes fall
from 1,367 to 239; the game runs 0.5% slower in game time (867 refreshes)
and input can show a frame later. Same guest runs. A replay tool
(`tools/saturn/pace_replay.py`) predicted it from recorded frames.
Step-ahead is now the default pacing (`PACING=1` builds the earlier one);
bench figures from here on use it, so compare against EXP-0087's `PACING=2`
runs rather than earlier routes' refresh counts.

[EXP-0088](research/experiments/EXP-0088/README.md) samples the stretches
of the whole-game `air` route that lose most refreshes and makes their 68000
code native: the line-scroll handlers at `$0032D6` and `$003354` (inside the
`$003162` native) and the object pass's linked-sprite path (`$020BDC` no
longer hands the pass back). Replays are exact and parity passes on every
route. Lost refreshes fall from 1,892 to 1,437 (272 at boot); per stage
area the worst falls from 104 to 52 per 1,000 frames. The pass change takes
an interrupt later in transfer timing, so the route plays a different valid
path from frame 20,760; bench images now take their checks from
`local/exp88/prep-air`. Next: the sway area's line-scroll conversion.

[EXP-0089](research/experiments/EXP-0089/README.md) profiles the worst
stage area left (the line-scroll sway): no single cost remains (its line
scroll conversion is about 47 ticks a frame), so nothing changes there. It
then measures the sound timeline under step-ahead pacing: resuming at the
full lead after a forward jump and steering by up to 32 samples a frame cuts
forward jumps on `air` from 1,171 to 477 and underruns from 250 to 119, same
latency and game run. Route prep for `air` now checks every 60 frames
(`local/exp88/prep-air`). Next: hold the ring on load frames (sound CPU).

[EXP-0090](research/experiments/EXP-0090/README.md) adds an underrun guard
to the sound CPU: when the DAC ring is filled less than 64 samples ahead of
playback it fills 128 more with the held value, so a late frame gives a hold
instead of sound from a ring length (93 ms) earlier. The SH-2's counter had
missed most of these (119 counted; about 1,600 dry rings by replay); the
guard fills 12,443 times on `air`, with the same game run. Not yet heard.

[EXP-0091](research/experiments/EXP-0091/README.md) puts the speed work on
one scale (`scoreboard.py`): hitches in play on the whole-game `air` route,
381 a minute before step-ahead pacing, 30.6 after, 20.6 now; one fight
(`0004/0008`) holds 58% of the rest. `DEBUG_INFO=1` adds line tables (BIN
unchanged) for `line_profile.py`. A 32-bit bulk settle was identical and no
faster (the line view credits inlined helpers with their callers' time);
reverted. The fight's translated code is about 23% of its time; next,
natives for its top regions, several of them hand-backs inside natives.

[EXP-0092](research/experiments/EXP-0092/README.md) adds
`tools/m68k/frame_wait_reach.py`, which proves 68000 code cannot reach a
frame wait, and uses it to stop two natives handing work back: the player
`$00B4CC` runs all 22 state handlers inside (and its section edge flag and
buttons-off cases), and the group runner `$00DD8A` runs its 228 proven
handlers inside and the two hit handlers unless they will hit-stop.
Replays exact, parity everywhere, same game run. `air`: 20.6 → 14.1
hitches a minute in play; mean frame 2,692 → 2,615 ticks.

[EXP-0093](research/experiments/EXP-0093/README.md) resolves the enemy
handlers' jumps through `+$CE` tables (one 14-byte idiom; the checker takes
the tables), proving 25 more of `$00DD8A`'s handlers waitless (253 of 268),
and gives `$010AF0` the same treatment (21 handlers). Replays exact, parity
everywhere. `air`: 14.1 → 11.7 hitches a minute in play; mean frame 2,591
ticks; the sway fight 3,189 ticks a frame.

[EXP-0094](research/experiments/EXP-0094/README.md) profiles the sway
fight again: about 12% was the natives' memory helpers reloading the work
RAM pointer through the CPU. On the Saturn, natives now address work RAM
and the cartridge image at fixed link-time addresses, and the sprite
conversion takes its command words 0–1 from a table made once. Same game
run, parity everywhere. `air`: 11.7 → 8.2 hitches a minute in play; mean
frame 2,592 → 2,525 ticks; the sway fight 3,113 ticks a frame.

[EXP-0095](research/experiments/EXP-0095/README.md) removes libgcc shift
calls: GCC built the natives' N and V flags and the plane names' flip bits
with arithmetic shifts by 11–14, a one-bit-at-a-time call on the SH-2;
unsigned shifts are inline. Same game run, parity everywhere. `air`: 8.2 →
7.1 hitches a minute in play; mean frame 2,492 ticks; the sway fight 3,082
ticks a frame. A pacing model puts full speed at about 12% less time per
frame (less if the saving is in the crowded stretches).

[EXP-0096](research/experiments/EXP-0096/README.md) finds the sway fight's
spike frames running untranslated enemy-handler code inside native calls
(in the profile, below the budget). A 12,000-instruction budget and
profile weights raised to the host's measured interpreted work translate
82% of it. Same game run, parity everywhere. `air`: 7.1 → 5.2 hitches a
minute in play; the sway fight 3,038 ticks a frame. It also logs the VDP
traffic of the fight (four work RAM tables a frame), the input for the
Saturn-native renderer that replaces the VDP emulation next (decided
2026-12-02).

The renderer's [design](docs/superpowers/specs/2026-12-02-sor2-saturn-renderer-design.md)
(approved 2026-12-02) and its [phases 0–1 plan](docs/superpowers/plans/2026-12-02-sor2-renderer-phases-0-1.md).
[EXP-0097](research/experiments/EXP-0097/README.md) (phase 0): picture
checks at a held frame against the host's Genesis frames, a comparison
page, and a VDP census. The port's picture matches the Genesis exactly at
11 of 17 checkpoints; the rest are scroll effects it does not draw. SoR2
reads no video memory back, uses no H-int and no x = 0 sprites.
[EXP-0098](research/experiments/EXP-0098/README.md) (phase 1): the
sprite table, line scroll and column scroll transfers go to snapshots
(`RENDER=native`), with identical video output (VSEQ, every frame) and
game run. `air`: 6.1 → 4.3 hitches a minute; the sway fight 3,076 →
2,909 ticks a frame, 151 → 52 lost refreshes.
[EXP-0099](research/experiments/EXP-0099/README.md) (phase 2,
[plan](docs/superpowers/plans/2026-12-02-sor2-renderer-phase-2.md)):
sprites, line scroll and palette drawn by `sor2_render.c`, column scroll
through the VDP2's vertical cell scroll, `RENDER=native` SoR2's default.
`air`: 4.3 → 3.2 hitches a minute; the sway fight 2,836 ticks a frame,
52 → 30 lost refreshes. Accepted differences for Colin's review: the
column-scroll residual, and plane A's high-priority cells without line
scroll until phase 3. Next: the phase 3 plan (maps, characters, scene
loads, plane A on one layer).
[EXP-0100](research/experiments/EXP-0100/README.md) (toward 0.5 lost
refreshes a minute): the decompressor `$0030C0` native with a resume point
after interrupts, map queue 640, a claim window, word compares: `air` 3.2
→ 1.4 hitches a minute, game run unchanged. Paused by Colin at 1.4;
display latency (an output queue) is ruled out.
