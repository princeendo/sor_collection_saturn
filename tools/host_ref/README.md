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

## Lag-free parity reference (`M2.2a`)

`run_mdrt --lag-free --timing exact` with no `--natives` is the parity
reference of master plan §5.2: the original 68000 code with an unlimited
per-frame budget. Before each VBlank, a 68000 that is not yet in a work RAM
poll loop (the game's frame wait, `TST.x abs / BNE` back, `m68k_at_idle_poll`;
on *SoR3* also with a flag that keeps it there, `m68k_idle_poll_done`)
runs on with the frame clock held, and DMA, the VDP write FIFO and the YM2612
busy flag finish at once meanwhile, so each logic tick completes inside one
video frame (`md_system_set_no_lag`, `tests/c/test_md_lag_free.c`). The
summary line counts the frames that needed it (`lag_free_catchups`, from `md_system_t.no_lag_catchups`) and any
where the CPU reached no poll in about 256 frames of 68000 time
(`lag_free_giveups`; the clock then runs on and the run is not lag-free).

Both ports read the two-player input script (`pad_script.h`,
`md_pad_script.h`; `--script FILE` or spans on the command line, `12:R/S`
gives player 2 Start). `--hold-life` holds both players' life
(*SoR1*, *SoR2* and *SoR3*, by the cartridge's product code; refused on any
other, as `--start-stage 1` to `8` is; `--natives` is refused on any but
*SoR2*). `--six-button` puts such pads in both ports. The console is
`run_mdrt`'s argument `ntsc-u`, `ntsc-j` or `pal`, and `--japan` or `--europe`
for `bot_server` (neither: USA). `--pc-first
FILE` writes the first frame each instruction start ran. `bot_server` takes
the same `--lag-free` and two-port spans; `sor2_bot.py --reference` records
routes on the reference, `--p2 mirror` with player 2 copying player 1.
`sor1_bot.py` does the same for *SoR1* ([routes](../../research/m3.1b-routes.md)).
`tools/decomp/` holds the enumeration and parity tools that use it.
