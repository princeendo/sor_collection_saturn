# Saturn Diagnostic Build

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
the USA Saturn region and a standard pad. The screen is designed to show
`SATURN DIAGNOSTIC SDK-001` and count Start button presses on port 1.
The build uses the diagnostic source and SDK only.

See [EXP-0002](../research/experiments/EXP-0002/README.md) for the exact
image hashes and host checks. See [Mednafen setup](mednafen.md) for the
emulator boot procedure.
