# EXP-0008 — Satiator hardware confirmation of HW-001 and SYS-001

- **Date** 2026-11-25
- **Tasks** HW-001, SYS-001, ARCH-001
- **Evidence** Confirmed, Saturn hardware (user-reported Satiator run)

## Setup

The emulator-verified `MODE1/2048` ISO images from
[EXP-0003](../EXP-0003/README.md) (`HW-001`) and
[EXP-0006](../EXP-0006/README.md) (`SYS-001`) were converted to raw
`MODE1/2352` `BIN/CUE` packages with [`tools.disc.iso_to_bin`](../../../tools/disc/iso_to_bin.py)
and verified by `bchunk` round-trip back to the exact source ISO SHA-256 digests:

| Task | Package dir | File | Bytes | Sectors | SHA-256 |
| --- | --- | --- | ---: | ---: | --- |
| `HW-001` | `build/satiator-hw001/` | `saturn-diagnostic.cue` | 80 | — | `74db877cca4d24a6a9cb3753defc7402c19353bccc14dcf6e571ba92f083fdbf` |
| `HW-001` | `build/satiator-hw001/` | `saturn-diagnostic.bin` | 531,552 | 226 | `4d260acbaff27da8a4b429ab3b46e009f79a53959c9fc5fa0372240925b35e8f` |
| `SYS-001` | `build/satiator-sys001/` | `saturn-subsystems.cue` | 80 | — | `0e91ca1ebb0f7c6b25275301991043ac3f7c387fe0606bd401b560c266856299` |
| `SYS-001` | `build/satiator-sys001/` | `saturn-subsystems.bin` | 536,256 | 228 | `7bf06d0761433715505ea6c8b9338bc745bc521e6a2d8a31103e473f14dd7e5b` |

- `HW-001` round-trip `bchunk` verified to EXP-0003 ISO
  `a13561d47916abca793413cc1d11053cd77bfccaf21d8c02341d2c30cc6d3a9e`.
- `SYS-001` round-trip `bchunk` verified to EXP-0006 ISO
  `118a1db456922dd6f8fd6833c45d5b35fad5eafe384801b1900db2d2adbb7ac6`.

## Observed hardware result

- **User report (2026-11-25):** `"Both of those images work as expected on the Satiator"`
- **Confirmed:**
  - `HW-001`: Cold boot of `saturn-diagnostic` on physical Sega Saturn hardware
    via Satiator succeeded and behaved as expected (build ID display and
    port 1 Start press response).
  - `SYS-001`: Execution of `saturn-subsystems` on physical Sega Saturn hardware
    via Satiator succeeded and behaved as expected (overlapping VDP1 sprites
    over scrolling VDP2 `NBG0` tile plane, dual-pad controls, SCSP tone
    toggle, and VBlank frame timing display).
  - `ARCH-001`: Physical Saturn hardware baseline sign-off is satisfied to
    proceed to `PORT-001` against the [working architecture](../../../docs/architecture.md)
    and [EXP-0007](../EXP-0007/README.md).

## Unrecorded optional metadata

The following fields from the [hardware acceptance checklist](../../../docs/hardware_acceptance.md)
were **not transcribed** in the user report and remain optional follow-up
metadata:

- Exact Sega Saturn console model and region
- Satiator firmware version
- Expansion cartridge presence (none vs. 1 MiB / 4 MiB RAM cart)
- Numeric `FRT /128` `MIN`, `MAX`, and `SUM` tick readings displayed after 120
  VBlank intervals in `saturn-subsystems`
