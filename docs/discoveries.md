# Confirmed Discoveries

## D-001 — Source identity can be recorded read-only

**Host.** The source identity tool reports filename, size, description and
SHA-256 for synthetic files. The fixture tests verify the file's contents
after it is read. Run `./invenv.sh pytest tests/unit/test_hash_source.py`
from the repository root.

## D-002 — Six distinct retail cartridge inputs are identified

**Host.** The supplied ZIPs contain all three games. The two first-game
Mega Drive archives contain identical cartridge bytes. Recompute member
SHA-256 values with Python zipfile and hashlib and compare them to the
[source inventory](../references/source_inventory.json). The
[catalog notes](../references/README.md) identify the external comparison.

## D-003 — Stock emulator profiles initialize separately on macOS

**Host.** The pinned Mednafen arm64 binary exposes the Saturn module and
initializes its own profile. Both local Saturn firmware files match their
published identities. The pinned RetroArch and Genesis Plus GX pair
records and replays a neutral input stream with a synthetic cartridge
under a separate profile. See the [test record](../research/experiments/EXP-0001/README.md)
for the runtime identities, playback limit and observed results.

## D-004 — The pinned Yaul toolchain builds the synthetic disc

**Host.** Yaul 1.0.0, SH-2 GCC 11.2.0 and xorriso 1.5.4 produced
byte-identical CUE and ISO files in two clean builds. Fixed timestamps
covered both the ISO volume and its directory records. The ISO's first-read
file matched the compiled payload. See [EXP-0002](../research/experiments/EXP-0002/README.md).
