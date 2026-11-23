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
After [building the diagnostic](saturn-build.md), set `cue` to the absolute
path of `saturn-diagnostic.cue` in the printed build directory.

```sh
MEDNAFEN_HOME="$PWD/local/mednafen/saturn" \
  /opt/homebrew/bin/mednafen -force_module ss \
  -ss.region_autodetect 0 -ss.region_default na "$cue"
```

This selects the North American NTSC configuration tested in
[EXP-0003](../research/experiments/EXP-0003/README.md). Press Return to
send Start to the emulated pad on port 1. F9 saves a snapshot in
`local/mednafen/saturn/snaps/`. Mednafen saves explicit setting overrides
to the profile on exit. Use the [hardware record](hardware_acceptance.md)
for console results and the [Genesis reference profile](genesis.md) for
source cartridge runs.
