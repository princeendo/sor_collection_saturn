# Collection disc builder (`saturn/disc/`)

`build_collection.sh` builds `LAUNCHER.BIN` (also `1ST_READ.BIN`), the native
`SOR1.BIN` and `SOR2.BIN` (`SOR1_SLICE=0`, `SOR2_SLICE=0`: the stub, `src/stub_game/`), the stub `SOR3.BIN` and `MANIFEST.BIN` into an ISO/CUE and a
Satiator `MODE1/2352` BIN/CUE in the pinned Yaul image (master plan §2.2).
Its header lists the test knobs (`PAD_SCRIPT`, `PAD_SHELF`, `FAULT_LAUNCHER`,
`FAULT_GAME`, `BUP_SEED`, `FOOTPRINT_OVERFLOW`, `IMAGE_PAD`, `LINK_LAYOUT`).

- `Makefile`: one executable per invocation (`TARGET=launcher|sor1|sor2|sor3`).
- `sor.x`: the link script, `yaul.x` with `.uncached` before `.bss` (see its header).
- `footprint.x`: the §3.2 link `ASSERT`s (`__end`, 400 KiB image; `SOR3.BIN` 847,872 B).
- `gates/*.pad`: the gates' input scripts (M0.2 on), run by
  `tools/saturn/exec_gate.py` ([M0.2 record](../../research/m0.2-libsor-saturn.md)).
