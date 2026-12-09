# M2.3-video sampling profiler (experiment only)

`sampler.patch` (7 commits, `git am` onto `main` of 2026-12-09) adds to
`SOR2.BIN`, under `-DSOR2_EXP_SAMPLE`:

- a PC sampler: FRT output compare A every 16 FRT/128 ticks, interrupted
  PCs kept for frames from `SOR2_HEAVY_FROM` busier than 3,000 ticks, with
  phase marks (logic, handler, build), in `g_exp_samp` ("S2SAMPL0");
- boot-time 8 KiB copy timings by source (CPU and SH-2 DMAC);
- a list of the frames whose VDP1 plot overran (and, before that commit,
  of the LZ copies).

It is not for `main`: it takes FRT output compare A and 9 KiB of High
WRAM. Build with `EXTRA_CFLAGS_ALL="-DSOR2_HEAVY_FROM=N -DSOR2_EXP_SAMPLE"`
(cart-pack stop build), keep the run's `.mca` and the build's `.sym`, then

    ./invenv.sh python research/experiments/m23v-sampler/samp.py STATE.mca SOR2.sym [FRAME...]

prints samples by function for each kept frame and phase. Results:
`research/m2.3-video.md` (profiling sections).
