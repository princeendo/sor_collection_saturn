# EXP-0002 — Build a synthetic Saturn diagnostic disc

- **Date** 2026-11-23
- **Task** SDK-001
- **Evidence** Confirmed, Host
- **Host** Apple Silicon, macOS 26.7.3 (25G342), Docker Desktop 4.100.1
  with Docker Engine 29.9.3

## Hypothesis

The pinned Yaul toolchain can build a single-track Saturn image from the
project's diagnostic source. Two clean runs with fixed timestamps should
produce matching CUE and ISO bytes.

## Setup and command

Use the Linux amd64 [Yaul 1.0.0 image](https://hub.docker.com/layers/ijacquez/yaul/1.0.0/images/sha256-68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104)
at manifest digest
`sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104`.
Package versions came from `pacman -Q` inside the image.

| Tool | Version checked |
| --- | --- |
| Yaul | `1.0.0-1` |
| Yaul toolchain package | `r132.00b3688-1` |
| SH-2 compiler and linker | `sh2eb-elf-gcc` 11.2.0, GNU ld 2.38 |
| GNU Make | 4.3, package `4.3-3` |
| Yaul image helpers | `make-ip`, `make-iso`, and `make-cue` from Yaul `1.0.0-1` |
| ISO builder | xorriso 1.5.4, `libisoburn 1.5.4-2` |

From the repository root, build twice using the same source and image.
Each command prints its own newly created directory.

```sh
docker pull --platform=linux/amd64 \
  docker.io/ijacquez/yaul@sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104
./saturn/diagnostic/build.sh
./saturn/diagnostic/build.sh
```

The [build script](../../../saturn/diagnostic/build.sh) invokes GNU Make
inside the container using the project source. Set `first` and `second`
to the printed directories to compare the outputs. The inspection used
host `isoinfo` 3.02a09.

```sh
cmp "$first/saturn-diagnostic.cue" "$second/saturn-diagnostic.cue"
cmp "$first/saturn-diagnostic.iso" "$second/saturn-diagnostic.iso"
(cd "$first" && shasum -a 256 -c SHA256SUMS)
isoinfo -i "$first/saturn-diagnostic.iso" -x '/A.BIN;1' |
  cmp - "$first/build/saturn-diagnostic.bin"
head -c 4108 "$first/saturn-diagnostic.iso" | cmp - "$first/build/IP.BIN"
```

## Observations

The first two runs with Yaul's default ISO command and
`SOURCE_DATE_EPOCH=1795392000` produced identical program and IP.BIN bytes.
The two ISOs differed at seven bytes, all in directory record timestamps.
The follow-up kept the SDK command and fixed directory and file times with
`--set_all_file_dates "=$SOURCE_DATE_EPOCH"`.

Two clean runs with that option produced byte-identical CUE and ISO
files. The CUE references the sibling ISO as one `MODE1/2048` data track.
The ISO has 226 sectors, the `U` area flag and the title
`SATURN DIAGNOSTIC SDK-001`. The ISO system area begins with the exact
generated IP.BIN, and the first-read file `A.BIN` matches the compiled
program. The compiler emitted a 32-bit big-endian Renesas SH ELF.

| Output | Bytes | SHA-256 |
| --- | ---: | --- |
| `saturn-diagnostic.cue` | 80 | `216dfb28b93ea1b029e617c3d6b89e8f6e6a7e90280d88f9c6fcc5892e282633` |
| `saturn-diagnostic.iso` | 462,848 | `e220955d17098ef7299389b5403cf17faf921af4241430a0433ad45d06e71679` |
| `build/IP.BIN` | 4,108 | `49c133513081481130da8694f4df68c8e03a7314f5cfdb29936ccb15983326d3` |
| `build/saturn-diagnostic.bin` | 80,800 | `42229d75e941888a8679dfa319752c704c230d9ca91dc10db4005333fcc49832` |

## Remaining verification

The hashes above identify the original host-build candidate with area
`U`. [EXP-0003](../EXP-0003/README.md) records its BIOS rejection and the
new `JTUE` image verified in Mednafen. Use the newer record for HW-001.
