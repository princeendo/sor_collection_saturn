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

For `REF-002`, start each baseline run in a fresh process with clean save
and state directories. Record the effective settings, the pad inputs and
the frame-count convention. RetroArch's `-R` records from launch and `-P`
plays back the recorded session. Run independent cold starts as well to
test repeatability from power-on state.

In the EMU-001 macOS run, `--eof-exit` left the frontend running after
playback reached its end marker. For an unattended playback, give
`--max-frames` a cap above the expected replay length and verify the end
marker in the verbose log. Two recordings with the same requested frame
cap had different BSV header counts. Verify actual frame counts before
using a CLI frame cap to define baseline checkpoints.
