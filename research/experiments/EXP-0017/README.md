# EXP-0017 — Continuous SCSP PCM with two sound RAM pages

- **Date** 2026-11-25
- **Task** PORT-001, checkpoint 9
- **Evidence** Confirmed, Saturn emulator and offline capture analysis
- **Host** Apple M4 Pro, macOS 26.7.3 (25G342), Python 3.13.13
- **SDK** [Pinned Yaul 1.0.0](../EXP-0002/README.md), `sh2eb-elf-gcc` 11.2.0 at `-O2`

## Question and prediction

Can the master SH-2 keep a looping SCSP PCM slot supplied by rewriting the
inactive sound RAM page? Predict that playback visits all 72 synthetic
pages in order with one key-on and one key-off. A stale page, a gap, or
a repeated sample would disrupt the recorded waveform.

The [diagnostic](../../../saturn/diagnostic/pcm_stream.c) extends the slot 0
setup in [EXP-0006](../EXP-0006/README.md). The sound CPU is held off.
Slot 0 plays two 4,096-sample pages of mono, signed 16-bit PCM at unity
pitch. The 16 KiB allocation begins at sound RAM offset `0x1000`.
The diagnostic polls the slot's current page at VBlank and rewrites the
page that completed playback. It times the generation and write together
on the master SH-2 and checks the page index after each refill. The final
refill puts silence behind the last audible page before key-off.
[Sega's slot status reference](https://www.infochunk.com/saturn/segahtml_en/hard/scsp/hon/p04_28.htm)
[Sega's PCM streaming procedure](https://docs.exodusemulator.com/Archives/SSDDV1R1E/c/c08/hon/p037.htm)

Each page has an original triangular waveform with `43 + 2 * page`
whole periods, with the page index starting at zero. At the nominal
44,100 samples per second, one page lasts 92.88 ms and the sequence
contains 294,912 samples, or 6.687347 seconds. The program polls once
per Saturn refresh and reports the observed maximum poll gap.

## Build and launch

Run `./saturn/diagnostic/build.sh pcm-stream` from the repository root.
Two clean builds produced byte-identical CUE and ISO files.

| File | Bytes | SHA-256 |
| --- | ---: | --- |
| `saturn-pcm-stream.cue` | 80 | `c360bf5c7af8085edd498006a6d7593839245a08243a4999e8c5a8a366bb6473` |
| `saturn-pcm-stream.iso` | 454,656 | `b740369f212d6d333b41f72f849efd7cf370547d93e59425921f1a58d1884686` |

Set `out` to the absolute path of the printed build directory. Each run
used a clean profile, neutral pads, stock arm64 Mednafen 1.32.1, and the
North American BIOS from [EXP-0003](../EXP-0003/README.md). Sound was
enabled at 44.1 kHz and speaker output was muted.

```sh
quiet_home="$PWD/local/mednafen/saturn-quiet"
evidence="$PWD/research/experiments/EXP-0017/raw"
mkdir -p "$evidence"
run=$(mktemp -d "$evidence/mednafen.XXXXXX")
cp "$quiet_home/mednafen.cfg" "$run/"
ln -s "$quiet_home/firmware" "$run/firmware"
(cd "$out" && shasum -a 256 -c SHA256SUMS)
MEDNAFEN_HOME="$run" /opt/homebrew/bin/mednafen \
  -force_module ss -sound 1 -sound.volume 0 -sound.rate 44100 \
  -ss.region_autodetect 0 -ss.region_default na \
  -soundrecord "$run/audio.wav" -qtrecord "$run/capture.mov" \
  "$out/saturn-pcm-stream.cue" > "$run/mednafen.log" 2>&1 &
emulator_pid=$!
sleep 26
kill -INT "$emulator_pid"
wait "$emulator_pid"
ffmpeg -nostdin -loglevel error -sseof -1 -i "$run/capture.mov" -frames:v 1 \
  -vf 'scale=330:240:flags=neighbor,scale=1320:960:flags=neighbor,setsar=1' "$run/report.png"
./invenv.sh python research/experiments/EXP-0017/check_capture.py "$run/audio.wav"
```

## Results

Both cold boots displayed PASS with **72 pages completed, 71 refills,
610 ticks maximum per refill, one VBlank maximum between polls, and
401 VBlanks elapsed**. The report PNGs were byte-identical, with SHA-256
`0beffe9ff60b94ca90d9caf63b010e0cbe75c0aaa0932f075c1433bf56ad041d`.
Using the measured FRT calibration from [EXP-0006](../EXP-0006/README.md),
610 ticks is about **2.9 ms**, or 17.4% of a Saturn refresh interval.
That includes generating 4,096 samples and writing them to sound RAM.

Both WAV files contained the expected sequence at sample index 553,482.
The [analyzer](check_capture.py) backs up the expected sample count from
one past the last active sample to align the stream. It fits gain and DC
offset once per output channel and compares every sample in order,
including each page boundary. Its acceptance threshold is 1% of fitted
peak amplitude, or 34.56 signed PCM counts for this recording.
Both boots had the same measured gain of 0.843750. Maximum error was
2.57 counts on the left and 2.58 on the right.

Two negative controls used copies of the first WAV. At zero-based page 20,
one replaced the full stereo page with zeros and one copied page 18 over
it. Both had the same length and alignment as the unmodified recording.
The analyzer rejected both, with maximum errors of 3,412 and 6,690
counts respectively.

All 71 host tests passed. The [EXP-0006](../EXP-0006/README.md)
subsystem image rebuilt byte for byte. The result establishes continuous
SCSP playback for the synthetic stream under a one-VBlank polling
schedule. Guest synthesis, refill scheduling under gameplay load and
physical Saturn behavior remain open.
