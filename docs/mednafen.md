# Emulator Setup

Use separate homes for Saturn and source-system testing so configuration,
save data and captures stay isolated. Use stock Mednafen 1.32.1 from the
Homebrew `1.32.1_1` arm64 package. See the
[EMU-001 record](../research/experiments/EXP-0001/README.md) for the binary
hash and runtime libraries. Record the binary identity, launch arguments
and relevant settings for each run.

From the repository root, create the Saturn home and initialize its config.
`--help` prints version and base-directory information and may exit with a
nonzero status.

```sh
mkdir -p local/mednafen/saturn/firmware
MEDNAFEN_HOME="$PWD/local/mednafen/saturn" /opt/homebrew/bin/mednafen --help
```

Place locally supplied firmware in `local/mednafen/saturn/firmware/` according
to the region and filenames in the
[Mednafen Saturn documentation](https://mednafen.github.io/documentation/ss.html).
Verify the firmware SHA-256 against that page before boot testing.
Once the diagnostic image is built, open its CUE file with the same home. The
following example assumes the image builder outputs `build/saturn-test.cue`.

```sh
MEDNAFEN_HOME="$PWD/local/mednafen/saturn" \
  /opt/homebrew/bin/mednafen -force_module ss "$PWD/build/saturn-test.cue"
```

Capture the visible build ID, pad response, exact image hashes and any
emulator-specific behavior. Use the separate [hardware record](hardware_acceptance.md)
for console results. Use the [Genesis reference profile](genesis.md) for
source cartridge runs.
