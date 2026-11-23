# Source Catalog

The supplied folder contains 14 ZIPs. Six distinct retail Mega Drive / Genesis
payloads match the pinned catalog by byte size, CRC32 and SHA-1. The inventory
records the archive and member SHA-256 values, filenames and sizes.
[Inventory](source_inventory.json) · [Comparison catalog](https://github.com/libretro/libretro-database/blob/f89f09cbe13f9f7863ecf20d0ebf2c5ce53be029/metadat/no-intro/Sega%20-%20Mega%20Drive%20-%20Genesis.dat)

| Game | Verified retail inputs |
| --- | --- |
| Streets of Rage | World (English/Japanese). Both World Mega Drive ZIPs contain the identical cartridge payload. |
| Streets of Rage 2 | USA and Japan/Europe. Their header product identifiers agree, but their file hashes differ. |
| Streets of Rage 3 | USA, Europe and Japan (Bare Knuckle III). Each has a distinct hash. |

One additional Mega Drive file is labeled Bare Knuckle II Japan Beta. It has
no match in the pinned catalog. The remaining archives contain two Game Gear
files, two Master System files and two arcade sets labeled `mp_sor2` and
`mt_srage`. Keep these entries available as references. The six verified
retail inputs form the initial cartridge test matrix.

For each candidate, record title, region, revision or catalog identifier, input
format, filename, byte size, SHA-256, provenance and external catalog match
(if available). A hash identifies the file measured. If a dump has a header or
other format difference, preserve the original and document any normalization
as a separate derived file with its own hash.

Put input files under ignored `local/inputs/`. Store factual metadata here
without personal paths or media bytes. See the
[source identity command](../README.md#development).
