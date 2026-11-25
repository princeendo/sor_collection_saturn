# EXP-0020 — The Z80 DAC sample driver and a verified decoding model

- **Date** 2026-11-25
- **Task** PORT-001, checkpoint 12
- **Evidence** Confirmed, Source emulator (every DAC write on the route) and Host
- **Host** Apple M4 Pro, macOS 26.7.3 (25G342), Apple clang 21.0.0, Python 3.13.13
- **Reference** Genesis Plus GX v1.7.4 at
  `2499cd3e3d1d8b7d0130d8b2825adb4cc608b2c0`, scratch build with the
  [EXP-0019](../EXP-0019/README.md) and [`instrument.py`](instrument.py) patches
- **Input** World cartridge, SHA-256
  `dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0`, unchanged

## Question and prediction

[EXP-0019](../EXP-0019/README.md) traced the first remaining difference to
a flag the Z80 sound program writes at `$A01FFD`. What does that program do,
and can a high-level model reproduce its output exactly? Predict that it is
a DAC sample player whose output depends only on Z80 RAM and the request
byte, so a decoder can reproduce every DAC value the reference writes.

## The driver

The Z80 RAM image after upload (frame 665 savestate, SHA-256
`3edc2651dc23d6dcd7ef6407594d1120a235cdfec0c3422f06415692cb77dacc`) holds
a 411-byte program followed by sample data up to `$1EC6`. A new
[disassembler](../../../tools/z80/disasm.py) decoded it.

| Address | Use |
| --- | --- |
| `$1FFF` | 68000 request `$81 + index`; the Z80 replaces it with the index while playing |
| `$1FFD` | `$80` while the Z80 is writing the YM2612 (the 68000 waits on it) |
| `$1FF6` | nonzero while a sample beyond index 4 plays |
| `$1FF7` | last request |
| `$1FF8`–`$1FF9` | 68000-supplied table offset for requests `$8A` and above |
| `$1FFA`–`$1FFB` | ROM bank for the `$8000` window, `$078000` on this cartridge |
| `$019B` | nine 5-byte entries: pointer, byte length, delay count |

For each request the driver enables the DAC (YM2612 `$2B` = `$80`), copies
the sample's first 16 bytes to `$001E` as a delta table, and starts the DAC
value at `$80`. It then reads the rest of the sample high nibble first. A
nonzero nibble `n` adds `table[n]` (mod 256), saves it at `$002E` as the
last delta and writes YM2612 `$2A`. A zero nibble writes `table[0]` more
values (256 when zero), each adding the last delta again. A `DJNZ` loop on
the entry's delay count sets the rate. A new request with bit 7 set aborts
the current sample after the byte in progress. Index 4 (`$85`) has length
0; the game uses it to stop playback. All nine samples live in Z80 RAM;
requests `$8A` and above would read a table from the banked ROM, but the
route never makes one.

[`tools/z80/sor1_dac.py`](../../../tools/z80/sor1_dac.py) implements this
model. Its decoded lengths are 2,146 (`$81`), 2,516 (`$82`), 2,008 (`$83`),
3,920 (`$84`), 2,626 (`$86`, `$87`) and 1,894 (`$88`, `$89`) DAC writes.

## Method

```sh
S=/path/to/scratch
rom="$PWD/local/inputs/streets-of-rage-world.gen"
core_dir="$PWD/local/retroarch/genesis/core-src"
route=(360:- 12:S 90:- 12:S 90:- 12:S 90:- 12:S 420:- 60:R 60:- \
       12:S 420:- 60:R 60:- 90:R 60:-)
git -C "$core_dir" archive HEAD | tar -x -C "$S/gpgx"
./invenv.sh python research/experiments/EXP-0019/instrument_gpgx.py "$S/gpgx"
./invenv.sh python research/experiments/EXP-0020/instrument.py gpgx "$S/gpgx"
(cd "$S/gpgx" && make -f Makefile.libretro -j8)
cp src/mdrt/*.[ch] "$S/mdrt/"
./invenv.sh python research/experiments/EXP-0020/instrument.py mdrt "$S/mdrt"
clang -std=c11 -O2 -I"$S/mdrt" tools/mdrt/run_mdrt.c "$S"/mdrt/m68k.c \
  "$S"/mdrt/md_vdp.c "$S"/mdrt/md_bus.c "$S"/mdrt/md_render.c -o "$S/mdrt/run"
ev=research/experiments/EXP-0020/raw && mkdir -p "$ev"
MDRT_DAC_FILE="$ev/dac.log" DYLD_LIBRARY_PATH="$S/gpgx" \
  ./local/genesis/step_core ntsc-u "$rom" "$ev/gpgx" "${route[@]}"
"$S/mdrt/run" ntsc-u "$rom" "$ev/mdrt" "${route[@]}" 2> "$ev/mailbox.log"
DYLD_LIBRARY_PATH="$core_dir" ./local/genesis/step_core --dump-state \
  ntsc-u "$rom" "$ev/state" 665:-
python3 -c "d=open('$ev/state/frame-000665.state','rb').read(); \
  open('$ev/zram-665.bin','wb').write(d[0x10010:0x12010])"
./invenv.sh python research/experiments/EXP-0020/check_dac_log.py \
  "$ev/zram-665.bin" "$ev/dac.log" "$ev/mailbox.log"
```

The mailbox log comes from mdrt because its 68000 behavior matched the
reference for this purpose: it posts the same requests in the same order.

| File | SHA-256 |
| --- | --- |
| `dac.log` (118,519 writes) | `13eba0585fb0ceee4300d143d1d8325e710131b869ef4cca90d28b3563e4f086` |
| `mailbox.log` (128 writes) | `d1c28a1b20d5eb7ea8726780936b988598e3a54011779e3845a50285bcebb1b4` |

## Results

The game posted 112 requests on the route: `$81` 39 times, `$82` 31, `$84`
once and the stop request `$85` 41 times. The first DAC sample starts in
frame 664.

**The model reproduced every DAC value the reference wrote**: all 118,519
writes, as 71 plays (30 complete, 41 cut short by the next request).

Each interval between DAC writes is `base + 13 × delay` Z80 T-states (15
master clocks each), where the base depends on the code paths of the two
writes:

| Previous → next | Base T-states |
| --- | ---: |
| high nibble → low nibble | 194 |
| low → high (next byte) | 238 |
| high → zero-nibble repeat (first) | 218 |
| low → zero-nibble repeat (first) | 266 |
| repeat → repeat | 219 |
| last repeat (high) → low | 218 |
| last repeat (low) → high | 266 |
| last repeat (high) → first repeat (low) | 242 |
| last repeat (low) → first repeat (high) | 294 |

For `$82` (delay 1) the two common intervals are 207 and 251 T-states,
about 15.1 kHz on average. 115,323 of 118,448 intervals matched the model
exactly; the rest were longer, by up to 1.2 frames, when the 68000 held the
Z80 bus.

## Interpretation

The DAC output is a pure function of Z80 RAM, the request sequence and the
timing table above, apart from pauses while the 68000 holds the Z80 bus.
A Saturn port can decode the samples ahead of time and play them on an
SCSP slot when the 68000 posts a request, instead of running a Z80. The
68000 also reads `$1FFD` and `$1FF6`, so a high-level model must answer
those reads; exact agreement with the reference's 68000 timing would still
require cycle-level Z80 emulation.

## Remaining uncertainty

- Requests `$8A` and above (banked ROM table) were not exercised.
- `$1FFD`/`$1FF6` timing for a high-level model is not yet defined.
- Longer intervals were attributed to bus requests but not traced one by one.
- The YM2612 FM music and PSG sound remain to be synthesized.
