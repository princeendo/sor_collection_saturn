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

## Local input names

All 14 archives were checked against the inventory, and every file in
`local/inputs/` matches an inventory SHA-256. Cartridge payloads were
extracted unchanged. The arcade sets stay as their original ZIPs because MAME
loads them in that form. The duplicate World Mega Drive ZIP and its
`readme.html` were not copied.

| Local file | Inventory member | SHA-256 prefix |
| --- | --- | --- |
| `streets-of-rage-world.gen` | Streets of Rage (World) (En,Ja), Mega Drive | `dd44f120446654bb` |
| `streets-of-rage-2-usa.md` | Streets of Rage 2 (USA), Mega Drive | `4a314edbfee92282` |
| `streets-of-rage-2-japan-europe.md` | Streets of Rage II (Japan, Europe) (En,Ja), Mega Drive | `edeb8a10ab697b47` |
| `bare-knuckle-2-japan-beta.md` | Bare Knuckle II (Japan) (Beta), Mega Drive, no catalog match | `63c72920c79de985` |
| `streets-of-rage-3-usa.md` | Streets of Rage 3 (USA), Mega Drive | `c29f54a1f4aa65e5` |
| `streets-of-rage-3-europe.md` | Streets of Rage 3 (Europe), Mega Drive | `e9ab569b114ff1e5` |
| `bare-knuckle-3-japan.md` | Bare Knuckle III (Japan), Mega Drive | `70d40c55c40a1db4` |
| `streets-of-rage-gg-world.gg` | Bare Knuckle ~ Streets of Rage (World), Game Gear | `10e871fc673f4f54` |
| `streets-of-rage-2-gg-world.gg` | Bare Knuckle II ~ Streets of Rage 2 (World), Game Gear | `43d27a0d5f823c0f` |
| `streets-of-rage-sms-europe.sms` | Streets of Rage (Europe), Master System | `ba7f52cafa8dc24b` |
| `streets-of-rage-2-sms-europe.sms` | Streets of Rage II (Europe), Master System | `055947d304695242` |
| `arcade/mp_sor2.zip` | `mp_sor2` arcade set (whole archive) | `6e4acbccf1d664d3` |
| `arcade/mt_srage.zip` | `mt_srage` arcade set (whole archive) | `747dc3e01a6fe984` |
