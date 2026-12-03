# Host reference (`tools/host_ref/`)

Quarantined by `M0.1`. Host-only: nothing here may be linked into a shipping
Saturn binary (master plan §1.2 rule 1).

- `mdrt/` — the clean-room Mega Drive runtime (`m68k.c`, `md_*.c`, formerly
  `src/mdrt/`) and its host runners and scripts (`run_mdrt.c`, `replay_*.c`,
  parity scripts, formerly `tools/mdrt/`).
- `m68k/` — the AOT translator and listing tools (formerly `tools/m68k/`);
  `m68k/profiles/` holds the translation profiles formerly in `saturn/port/`.
- `sor2_lifted_seed/` — the 49 lifted *SoR2* routine files and sound sequencer
  (formerly `src/native/`, layout `native.h` + `sor2/` kept so includes
  resolve). Read-only input to `M2.2b`, which refactors them into
  `src/sor2/game/` free of `m68k_t`.
