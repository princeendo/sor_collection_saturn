# Genesis / Mega Drive Reference Emulator

Use the stock macOS RetroArch 1.22.2 frontend (Git `69a4f0ea`) with an
unmodified Genesis Plus GX core built from revision
[`2499cd3e3d1d8b7d0130d8b2825adb4cc608b2c0`](https://github.com/ekeeke/Genesis-Plus-GX/commit/2499cd3e3d1d8b7d0130d8b2825adb4cc608b2c0).
The [EMU-001 record](../research/experiments/EXP-0001/README.md) identifies
the exact binaries and documents the smoke test. The frontend provides
bounded runs and input replays, and the core can force the console region
independently of the cartridge header.

## Build the core on Apple Silicon

From the repository root, with the Xcode Command Line Tools installed, run
these commands once to create a detached checkout under `local/`.

```sh
core_src="$PWD/local/retroarch/genesis/core-src"
mkdir -p "$core_src"
git init -q "$core_src"
git -C "$core_src" fetch --depth=1 https://github.com/ekeeke/Genesis-Plus-GX.git \
  2499cd3e3d1d8b7d0130d8b2825adb4cc608b2c0
git -C "$core_src" checkout --detach FETCH_HEAD
make -C "$core_src" -f Makefile.libretro -j8 platform=osx ARCHFLAGS='-arch arm64'
```

## Initialize the isolated profile

Load the stock frontend with an explicit config and private `HOME` and
`XDG_CONFIG_HOME`. Run the following from the repository root to set up a
fresh profile or reset its frontend and core options to the test settings.
Existing local saves and states stay in their respective directories.

```sh
profile="$PWD/local/retroarch/genesis"
for directory in home cache config playlists remaps saves screenshots states system; do
  mkdir -p "$profile/$directory"
done
cat > "$profile/retroarch.cfg" <<EOF
config_save_on_exit = "false"
history_list_enable = "false"
auto_overrides_enable = "false"
auto_remaps_enable = "false"
auto_shaders_enable = "false"
game_specific_options = "false"
global_core_options = "true"
savestate_auto_load = "false"
savestate_auto_save = "false"
cheevos_enable = "false"
run_ahead_enabled = "false"
rewind_enable = "false"
video_shader_enable = "false"
microphone_enable = "false"
pause_nonactive = "false"
input_libretro_device_p1 = "257"
input_libretro_device_p2 = "257"
cache_directory = "$profile/cache"
core_options_path = "$profile/core-options.opt"
input_remapping_directory = "$profile/remaps"
playlist_directory = "$profile/playlists"
rgui_config_directory = "$profile/config"
savefile_directory = "$profile/saves"
savestate_directory = "$profile/states"
screenshot_directory = "$profile/screenshots"
system_directory = "$profile/system"
EOF
cat > "$profile/core-options.opt" <<'EOF'
genesis_plus_gx_system_hw = "mega drive / genesis"
genesis_plus_gx_region_detect = "ntsc-u"
genesis_plus_gx_vdp_mode = "auto"
genesis_plus_gx_bios = "disabled"
genesis_plus_gx_frameskip = "disabled"
EOF
```

The profile selects a three-button Mega Drive pad on each port, a USA
console, region-derived video timing, and direct cartridge boot. For a
Japan comparison, change `genesis_plus_gx_region_detect` to `ntsc-j` and
leave the other options fixed. See the [core option reference](https://docs.libretro.com/library/genesis_plus_gx/).

After verifying the cartridge hash against the source inventory, launch
an identified local copy by setting `rom` to its absolute path.

```sh
profile="$PWD/local/retroarch/genesis"
env HOME="$profile/home" XDG_CONFIG_HOME="$profile/home" \
  /Applications/RetroArch.app/Contents/MacOS/RetroArch --verbose \
  --config "$profile/retroarch.cfg" \
  -L "$profile/core-src/genesis_plus_gx_libretro.dylib" "$rom"
```

RetroArch's `-R` records from launch and `-P` plays back the recorded session.

In the EMU-001 macOS run, `--eof-exit` left the frontend running after
playback reached its end marker. For an unattended playback, give
`--max-frames` a cap above the expected replay length and verify the end
marker in the verbose log. Two recordings with the same requested frame
cap had different BSV header counts. Verify actual frame counts before
using a CLI frame cap to define baseline checkpoints.

## Run frame-exact cartridge tests

Use the same pinned Genesis Plus GX binary with the project's small libretro
frontend for scripted comparisons. Build it from the repository root.

```sh
core_dir="$PWD/local/retroarch/genesis/core-src"
mkdir -p local/genesis
clang -std=c11 -Wall -Wextra -Werror -O2 \
  -I "$core_dir/libretro/libretro-common/include" tools/genesis/step_core.c \
  "$core_dir/genesis_plus_gx_libretro.dylib" -o local/genesis/step_core
```

Each invocation cold-loads the cartridge and creates a new directory for
captures and core data. Supply `ntsc-u` or `ntsc-j`, the ROM path, a new
output path under an ignored directory, and one or more spans. Optional leading
flag `--dump-state` writes `<run_dir>/frame-%06u.state` alongside each
checkpoint PPM via `retro_serialize()`. Optional `--wram-trace FILE`
appends the 64 KiB 68000 work RAM after every frame in big-endian bus order.
`run_mdrt` accepts the same option, and `--cpu-trace` prints its 68000
registers per frame. Compare two traces with
`./invenv.sh python -m tools.mdrt.wram_trace compare A B` and inspect one
frame pair with `... diff A B FRAME_A FRAME_B`
([EXP-0018](../research/experiments/EXP-0018/README.md)). For
per-instruction traces, see [EXP-0019](../research/experiments/EXP-0019/README.md).
A span holds its pad mask for the
given number of frames and saves its last frame. Use `-` for neutral, `S` for
Start, `A`, `B`, `C` for the Genesis buttons, and `U`, `D`, `L`, `R` for
directions. Combine letters to hold buttons simultaneously. Since `M2.2a` a
span may name player 2's buttons after a `/` (`12:R/S`: player 1 holds Right,
player 2 Start); without one, port 2 is neutral. `--script FILE` reads spans
from a file (white space between spans, `#` comments), the two-player input
script of master plan §5.2 that `run_mdrt` and the Saturn scripted-pad hook
also read (`tools/host_ref/mdrt/pad_script.h`). `X`, `Y`, `Z` and `M` are
refused: the pad is three-button. `--wram-hash FILE` writes each frame's
work RAM hash (FNV-1a 64), which `tools/decomp/parity.py` compares.

Replay the [USA reference route](../research/experiments/EXP-0004/README.md)
for the exact command, frame convention, and expected checkpoint hashes.
The [regional comparison](../research/experiments/EXP-0005/README.md)
includes the Japan checksums and a neutral intro run for both modes.
For static cartridge inspection and `GENPLUS-GX` state-dump analysis, run
`./invenv.sh python -m tools.genesis.inspect_rom` and
`./invenv.sh python -m tools.genesis.analyze_state`.
