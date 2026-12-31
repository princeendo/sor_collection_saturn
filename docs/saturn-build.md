# Saturn Diagnostic Build

> **M0.1 (2026-12-03):** the hybrid port build this page describes
> (`saturn/port/build.sh`, its bench checks and card-image scripts) was removed;
> it is preserved at tag `archive/hybrid-exp0100`. `src/mdrt/`, `src/native/`,
> `tools/mdrt/` and `tools/m68k/` now live under `tools/host_ref/` (see its
> README). The `saturn/diagnostic/` builds below are retained and still build.

Run from the repository root with Docker running. On Apple Silicon, the
Docker runtime must support Linux amd64 containers.

```sh
docker pull --platform=linux/amd64 \
  docker.io/ijacquez/yaul@sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104
./saturn/diagnostic/build.sh
```

The script prints a new directory under `build/`. It contains
`saturn-diagnostic.cue`, its companion `saturn-diagnostic.iso`, the
checksums in `SHA256SUMS`, and intermediate files. Keep the CUE and ISO
together. From the printed directory, run `shasum -a 256 -c SHA256SUMS`
before using the image.

The build uses Yaul 1.0.0, GCC 11.2.0 for `sh2eb-elf`, GNU Binutils 2.38,
and xorriso 1.5.4 from the pinned Linux amd64 image. The diagnostic declares
Yaul's four area entries (`JTUE`) and a standard pad. The screen shows
`SATURN DIAGNOSTIC SDK-001` and counts Start button presses on port 1.
The build uses the diagnostic source and SDK only.

See [EXP-0003](../research/experiments/EXP-0003/README.md) for the current
image hashes and tested emulator result. [EXP-0002](../research/experiments/EXP-0002/README.md)
records the original host build checks. See [Mednafen setup](mednafen.md)
for the boot procedure.

## Subsystem diagnostic

```sh
./saturn/diagnostic/build.sh subsystems
```

This builds `saturn-subsystems.cue` and `saturn-subsystems.iso`. Left
and Right move each pad's sprite. Port 1 Start toggles tile scrolling.
Port 2 Start toggles the SCSP tone. The display reports the first 120
VBlank intervals measured by the SH-2 timer. Use the
[quiet profile](mednafen.md#unattended-runs) for unattended runs and
[EXP-0006](../research/experiments/EXP-0006/README.md) for hashes,
input bindings and results.

## WRAM timing diagnostic

```sh
./saturn/diagnostic/build.sh wram
```

This builds `saturn-wram.cue` and `saturn-wram.iso` from synthetic data and
the shared 68000 AOT helpers. The diagnostic runs automatically after
cold boot. It displays four rows of master SH-2 timer totals for every
High/Low placement of the emulated CPU state and 64 KiB RAM buffer.
See [EXP-0012](../research/experiments/EXP-0012/README.md) for the image
hashes, workload and emulator results.

## SCSP PCM streaming diagnostic

```sh
./saturn/diagnostic/build.sh pcm-stream
```

This builds `saturn-pcm-stream.cue` and `saturn-pcm-stream.iso`.
The diagnostic runs automatically and reports page counts and refill
timing. [EXP-0017](../research/experiments/EXP-0017/README.md) documents
the quiet capture and sample-by-sample verification.

## Hardware cost image

```sh
./saturn/hwcost/build.sh
```

This builds `saturn-hwcost.cue` and `saturn-hwcost.iso`, the disassembly
`saturn-hwcost.dis`, and the Satiator `MODE1/2352` BIN/CUE under
`satiator/`, from tracked source only. At boot the image times SH-2 code
fetch, data reads and writes and B-bus stores, then shows cycles per unit
on one screen and the raw timer ticks on another; any pad 1 button
switches them, and they also switch every 5 seconds. Run it unattended
with `tools/saturn/run_bench.sh`, or with `saturn/hwcost/run_cemfull.sh`
for Mednafen's full cache emulation. See
[EXP-0035](../research/experiments/EXP-0035/hwcost.md) for the rows,
hashes and emulator results.

## Span bench

```sh
./saturn/spanbench/build.sh
```

This times *SoR3*'s search in its list of spans and a line of Low WRAM. The
list is made at the build from `tools/pack/sor3_layout.json` and is not in
git. Run it with `tools/saturn/run_bench.sh` as in the
[record](../research/m4.2b-speed.md).

## Converting ISO/CUE to MODE1/2352 BIN/CUE

Yaul emits `MODE1/2048` `.iso`/`.cue` pairs. ODEs such as the Satiator
officially accept both `ISO`/cooked `CUE` sets and raw `MODE1/2352` `BIN/CUE`
sets. To generate a verified `MODE1/2352` `.bin`, `.cue`, and `SHA256SUMS`
under an ignored `build/` directory without altering the source `.iso`:

```sh
./invenv.sh python -m tools.disc.iso_to_bin \
  build/<dir>/<image>.iso build/<output-dir>
```

## Native Saturn Port (`saturn/port/`)

```sh
./saturn/port/build.sh [path/to/rom.gen]
```

Mounts `saturn/port/`, `src/mdrt/`, the fixed-timestamp xorriso helper, and
the verified *Streets of Rage (World)* cartridge input read-only into the
pinned Yaul 1.0.0 container (pass `--allow-custom-rom` when testing another
ROM) after generating `aot_gen.c` via `python -m tools.m68k.aot_recomp`.
Outputs `saturn-sor1.iso`, `saturn-sor1.cue`, `SHA256SUMS`, ELF section
and segment tables, and a verified `MODE1/2352` Satiator `BIN/CUE` package
under `build/saturn-sor1.XXXXXX/satiator/`. See
[EXP-0010](../research/experiments/EXP-0010/README.md) and
[EXP-0011](../research/experiments/EXP-0011/README.md) for build hashes
and Mednafen boot verification. [EXP-0013](../research/experiments/EXP-0013/README.md)
verifies the current memory split on a synthetic cartridge. The linker
places the 64 KiB writable RAM buffer in High WRAM while CPU and VDP
state stay in Low WRAM.

The cartridge image is written to the disc as `ROM.BIN` and read into Low
WRAM at boot; an orange screen means it could not be read and magenta that
its checksum failed. The program image must fit in High WRAM below
`0x06100000`. The linker does not check this, so the script prints the
highest section end and fails on overflow. `AOT_MAX_INSNS` (default 6,000)
sets how many 68000 instructions are translated, seeded from the profiled
entry points in `saturn/port/sor1_aot_profile.txt` (regenerate with
`tools/m68k/profile_entries.py` from a `-DMDRT_TRACE_HOOK` trace). The
translated blocks are grouped into region functions (EXP-0023). The
default ends near `0x060E58B0`; the script fails unless at least 32 KiB of
High WRAM stays free after the image, since an image at the limit did not
boot. `AOT_OPT=Os` compiles the translated code for size (slower; kept for
experiments). The 64 KiB VDP VRAM buffer sits in Low WRAM at
`0x00200000`. See [EXP-0022](../research/experiments/EXP-0022/README.md)
and [EXP-0023](../research/experiments/EXP-0023/README.md).

`PORT_BENCH=1` builds the scripted-route benchmark `saturn-sor1-bench`;
`MDRT_PROFILE=1` adds per-path timing to its report and
`VIDEO_FULL_SYNC=1` forces full map rebuilds as a reference.
`BENCH_DUMP=1` writes per-frame timings and the final digests over the
internal backup RAM for [emulator runs](mednafen.md#route-benchmark-runs),
`BENCH_PACED=1` runs the route with frame pacing instead of waiting for
the display after every frame, and `BENCH_VERIFY=1` digests each frame's
video output ([EXP-0025](../research/experiments/EXP-0025/README.md)).
Frame pacing steps ahead by default: the next frame's step starts as
soon as a frame is handed over, and every frame is shown
([EXP-0087](../research/experiments/EXP-0087/README.md)). `PACING=1`
builds the earlier pacing, which waits for the display after a frame in
time and drops frames to catch up ([EXP-0027](../research/experiments/EXP-0027/README.md));
`PACING=0` builds the playable image without frame pacing.

`BENCH_SAMPLE=1` adds a sampling profiler to the route benchmark
(`saturn/port/sampler.c`). During the last window an FRT interrupt records
where the master SH-2 is every 37 ticks. Samples taken while the benchmark
waits for the display are counted as WAIT. The report shows totals by class
and the busiest translated regions in place of the profile. It cannot be
combined with `MDRT_PROFILE` or `BENCH_DUMP`. The function map comes from
the image's own symbols. `build.sh` links twice: once with a padding map,
then with the map that `tools/saturn/sample_map.py` writes from the first
link's symbols. The build fails unless the second link gives the same map
([EXP-0035](../research/experiments/EXP-0035/samp.md)).

`BENCH_CCR=n` runs the route benchmark under one setting of the master
SH-2's cache control register: 0 normal, 1 data replacement disabled (the
cache keeps code only), 2 instruction replacement disabled (data only),
3 two-way mode (half the cache). The setting is applied, and the cache
purged, just before the route starts, after the boot work. The normal
setting is restored, with another purge, before the report is drawn. The
report's title line ends with `CCR <n>`. `BENCH_CCR_MATRIX=1` runs the
route four times, settings 0 to 3. Between runs it restarts the sound CPU
and the emulated system, and resets the video conversion. The report gives
one line per setting: step ticks per frame for each window, the work RAM
digest and, with `BENCH_CHECK=1`, `OK` or `BAD<frame>`. The two switches
cannot be combined with each other, or with `BENCH_SAMPLE`, `MDRT_PROFILE`
or `BENCH_DUMP`. With neither set, none of their code is compiled
([EXP-0035](../research/experiments/EXP-0035/cache.md)).

`BENCH_CHAOS=1` or `2` builds a chaos bench, **for emulator runs only**;
never put one on a card. It implies `BENCH_SAMPLE=1` and needs
`BENCH_CHECK=1`. With 1, the sampler's interrupt runs through the whole
route, its period changing on every interrupt (5 to 60 ticks, from a 16-bit
LFSR). With 2, each SCU handler wrapper also writes junk to MACH/MACL
instead of restoring them, forcing the fault of EXP-0034. Every bench report
shows `STACK <bytes>` on its fourth line: the master stack's deepest use,
from a `0x5A` fill made early in `main` down to `0x06002000`. Chaos builds
add `CHAOS <n>` to that line
([EXP-0041](../research/experiments/EXP-0041/README.md)).

`BENCH_CARD=1` writes the route benchmark's results to the Satiator's SD
card. After the report has been drawn and shown for two VBlanks, with the
sound and the sampler stopped, the image writes `SORBnnnn.TXT` (the first
free number from 0001) and prints one more line: `CARD SORB0001.TXT <bytes>
OK FW<n>`, `CARD NONE` (no Satiator), or `CARD <step> <code> <detail>`. The
file holds a first line `SORB1 <image name> <flags>` (`IMAGE_NAME`, default
`bench`, and the switches that are on), the report's lines as drawn, one
`F <frame> <step> <convert> <vblanks>` line per frame (the last pass of the
cache matrix), with `BENCH_SAMPLE` one `H <address> <count>` line per
non-empty bucket, `TRUNCATED` if the 64 KiB buffer (Low WRAM `0x00240000`)
ran out, and a CRC-32 end line. `python -m tools.saturn.card_result FILE`
checks it and prints the window table. It needs `PORT_BENCH` and cannot be
combined with `BENCH_DUMP`; nothing writes backup RAM. With it unset no card
code is compiled and the images are byte-identical to those before it. The
switch to the card's file API ends disc emulation, so it runs only at the
end. In an emulator, which has no Satiator, `CARD NONE` appears 43 to 45
emulated seconds after the report
([EXP-0035](../research/experiments/EXP-0035/card.md)).

`BENCH_HEAVY=1` (needs `BENCH_COMBAT=1`; a compile error otherwise) plays
the 5,400-frame heavy route: EXP-0038's route cut at frame 5400, whose first
2,580 frames are the combat route, then the fight at the L'Devo bar and the
police special (`tools/mdrt/route_parity.sh --heavy` plays the same route on
the host). The windows end at frames 1920, 2580, 3245, 3905, 4740 and 5400:
boot to Stage 1, combat, the stretch before the fight, the fight (EXP-0038's
3246-3905), the stretch before the special, and the special (4741-5400).
`MDRT_PROFILE=1` profiles the last window, the special. Each window row is
one line, `FRAMES STEP/F MAX CONV/F VB` (no video or over-budget column), so
that six rows fit beside the profile. The per-frame records of `BENCH_CARD`
cover all 5,400 frames (Low WRAM `0x00210000`-`0x0021A8C0`); read a card
file with `card_result FILE --windows 1920,2580,3245,3905,4740,5400`.
`BENCH_CHECK=1` uses `bench_check_heavy.inc` (exact) or
`bench_check_heavy_transfer.inc` (transfer), 540 checks each; there is no
bulk table, and `build.sh` refuses `BENCH_HEAVY=1 TIMING=bulk BENCH_CHECK=1`.
`BENCH_HEAVY` cannot be combined with `BENCH_DUMP` (the records would not fit
the backup RAM). With it unset the images are byte-identical to those before
it ([EXP-0035](../research/experiments/EXP-0035/heavy.md)).

## Satiator card probe

```sh
./saturn/card_probe/build.sh
```

This builds `saturn-card-probe` from tracked source only (no cartridge
data), with the Satiator `MODE1/2352` BIN/CUE under `satiator/`. The image
writes one file, `SORPnnnn.TXT`: the line `SORP1 card-probe <commit>`, 40,960
bytes of a fixed pattern and a CRC-32 end line. It shows each step as it goes
(`MODE`, `OPEN <name>`, `WRITE <bytes>`, `CLOSE`) and ends on
`OK <name> FW <n>` or the failing step with its code and detail
(`NONE -1 -1` without a Satiator). Check a file copied off the card with
`python -m tools.saturn.card_result --probe FILE`. Both images use
`saturn/card/` over the vendored
[libsatiator](../saturn/vendor/libsatiator/README.md)
([EXP-0035](../research/experiments/EXP-0035/card.md)).

## Full-frame WRAM profiling

`./saturn/port/build.sh --profile-wram path/to/synthetic-rom.gen` builds
a separate `saturn-wram-frame` disc. The report compares High and Low
WRAM using the same AOT code and Saturn video bridge. Build the fixture
and use the quiet launch from [EXP-0014](../research/experiments/EXP-0014/README.md).
