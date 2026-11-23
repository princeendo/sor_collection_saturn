# Saturn Hardware Acceptance

The first console checkpoint is a cold boot of the synthetic CUE image
used for the emulator test. Record the on-screen build ID and verify that
a pad press produces the intended visible response.

For each console run record:

- Date, source commit, displayed build ID, and SHA-256 of the CUE and each track.
- Saturn model, region and video mode, loading method and firmware if applicable,
  plus any expansion cartridge or accessories used.
- Cold boot outcome, actions performed with the controller, visible response,
  failures and the path to any local evidence.

Add graphics, audio and timing results as the diagnostics gain those
capabilities. Individual checks stay pending until exercised on hardware.
Keep captures in an ignored location and record the result in the
[research log](../research_log.md).
