# Retained seeds from the hybrid port (`saturn/port/`)

`M0.1` removed this directory's emulator build (`build.sh`, `Makefile`,
`main.c`, bench checks); the full port is at tag `archive/hybrid-exp0100`.
What remains is source material, not a build:

- `saturn_video.c/.h`, `sor2_render.c/.h` — starting point for
  `src/common/sat_video.c` (`M0.2`) and `src/sor2/sor2_render.c` (`M2.3`).
  `sor2_render.c` still reads emulated VDP state (`md_vdp.h`) and must not be
  linked into a shipping binary as is.
- `saturn_sound.c/.h` — starting point for `src/common/sat_audio.c` (`M0.3`).
- `sampler.c/.h` — PC sampler (host-tested by `tests/c/test_sampler_index.c`).
- `aot_cold.x` — the link-time `ASSERT` pattern `M0.2` reuses (§3.2).
