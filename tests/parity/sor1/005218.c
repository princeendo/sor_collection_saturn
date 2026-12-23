/*
 * $005218 sor1_player_out: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF18 00 --set8 FFFF1A 00 --set8 FFFF1B 01 --set8 FFFF1C 00 --set8 FFFF1D 01 --set8 FFB880 00 --set8 FFFF25 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF18 01 --set8 FFFF1A 00 --set8 FFFF1B 00 --set8 FFFF1C 00 --set8 FFFF1D 02 --set8 FFB880 00 --set8 FFFF25 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF18 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 00 --set8 FFB880 00 --set8 FFFF25 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF18 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 00 --set8 FFB880 00 --set8 FFFF25 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF18 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 02 --set8 FFB880 01 --set8 FFFF25 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF18 02 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 00 --set8 FFB880 00 --set8 FFFF25 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF18 02 --set8 FFFF1A 00 --set8 FFFF1B 00 --set8 FFFF1C 00 --set8 FFFF1D 02 --set8 FFB880 00 --set8 FFFF25 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF18 02 --set8 FFFF1A 00 --set8 FFFF1B 00 --set8 FFFF1C 00 --set8 FFFF1D 02 --set8 FFB880 01 --set8 FFFF25 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF18 03 --set8 FFFF1A 00 --set8 FFFF1B 01 --set8 FFFF1C 00 --set8 FFFF1D 02 --set8 FFB880 00 --set8 FFFF25 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF18 03 --set8 FFFF1A 00 --set8 FFFF1B 00 --set8 FFFF1C 00 --set8 FFFF1D 00 --set8 FFB880 00 --set8 FFFF25 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB8B0 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFF18 00 --set8 FFFF1A 00 --set8 FFFF1B 01 --set8 FFFF1C 00 --set8 FFFF1D 01 --set8 FFB800 00 --set8 FFFF25 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB8B0 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFF18 01 --set8 FFFF1A 00 --set8 FFFF1B 00 --set8 FFFF1C 00 --set8 FFFF1D 02 --set8 FFB800 00 --set8 FFFF25 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB8B0 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFF18 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 00 --set8 FFB800 00 --set8 FFFF25 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB8B0 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFF18 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 00 --set8 FFB800 00 --set8 FFFF25 01 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB8B0 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFF18 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 02 --set8 FFB800 01 --set8 FFFF25 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB8B0 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFF18 02 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 00 --set8 FFB800 00 --set8 FFFF25 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB8B0 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFF18 02 --set8 FFFF1A 00 --set8 FFFF1B 00 --set8 FFFF1C 00 --set8 FFFF1D 02 --set8 FFB800 00 --set8 FFFF25 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB8B0 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFF18 02 --set8 FFFF1A 00 --set8 FFFF1B 00 --set8 FFFF1C 00 --set8 FFFF1D 02 --set8 FFB800 01 --set8 FFFF25 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB8B0 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFF18 03 --set8 FFFF1A 00 --set8 FFFF1B 01 --set8 FFFF1C 00 --set8 FFFF1D 02 --set8 FFB800 00 --set8 FFFF25 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB8B0 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFF18 03 --set8 FFFF1A 00 --set8 FFFF1B 00 --set8 FFFF1C 00 --set8 FFFF1D 00 --set8 FFB800 00 --set8 FFFF25 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB830 01 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB860 01 --set8 FFFA4C 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 01 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB860 01 --set8 FFFA4C 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 01 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB860 01 --set8 FFFA4C 02 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 01 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB860 02 --set8 FFFA4C 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 01 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB860 02 --set8 FFFA4C 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 01 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB860 02 --set8 FFFA4C 02 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 06 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB860 01 --set8 FFFA4C 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 0B --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB860 01 --set8 FFFA4C 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 02 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 04 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFC05 01 --set8 FFFC09 00 --set8 FFB860 02 --set8 FFB861 09 --set8 FFB862 00 --set8 FFB863 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 04 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFC05 00 --set8 FFFC09 02 --set8 FFB860 01 --set8 FFB861 09 --set8 FFB862 01 --set8 FFB863 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 04 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFC05 10 --set8 FFFC09 80 --set8 FFB860 01 --set8 FFB861 09 --set8 FFB862 00 --set8 FFB863 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 08 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFC05 80 --set8 FFFC09 01 --set8 FFB860 01 --set8 FFB861 09 --set8 FFB862 01 --set8 FFB863 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 0D --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFC05 00 --set8 FFFC09 40 --set8 FFB860 02 --set8 FFB861 09 --set8 FFB862 00 --set8 FFB863 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB8B0 04 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFC05 01 --set8 FFFC09 00 --set8 FFB8E0 02 --set8 FFB8E1 09 --set8 FFB8E2 00 --set8 FFB8E3 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB8B0 04 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFC05 00 --set8 FFFC09 02 --set8 FFB8E0 01 --set8 FFB8E1 09 --set8 FFB8E2 01 --set8 FFB8E3 01 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB8B0 04 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFC05 10 --set8 FFFC09 80 --set8 FFB8E0 01 --set8 FFB8E1 09 --set8 FFB8E2 00 --set8 FFB8E3 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB8B0 08 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFC05 80 --set8 FFFC09 01 --set8 FFB8E0 01 --set8 FFB8E1 09 --set8 FFB8E2 01 --set8 FFB8E3 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB8B0 0D --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFC05 00 --set8 FFFC09 40 --set8 FFB8E0 02 --set8 FFB8E1 09 --set8 FFB8E2 00 --set8 FFB8E3 01 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB830 05 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB863 00 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 05 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB863 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 09 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB863 00 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 09 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB863 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 0E --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB863 00 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 0E --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB863 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB8B0 05 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFB8E3 00 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB8B0 05 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFB8E3 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB8B0 09 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFB8E3 00 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB8B0 09 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFB8E3 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB8B0 0E --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFB8E3 00 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB8B0 0E --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFB8E3 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB830 07 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF22 01 --set8 FFFF25 01 --set8 FFB860 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 07 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF22 00 --set8 FFFF25 01 --set8 FFB860 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 07 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF22 01 --set8 FFFF25 00 --set8 FFB860 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 0A --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF22 01 --set8 FFFF25 02 --set8 FFB860 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 0C --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF22 01 --set8 FFFF25 01 --set8 FFB860 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 0F --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF22 01 --set8 FFFF25 01 --set8 FFB860 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 80 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 01 --set8 FFFA1A 00 --set8 FFFA1B 01 --setreg A0 FFFFB800
 * @mutant / sor1_player_out(/,/^}/s/case 0u: out_start(player); break;/case 0u: out_wait(player); break;/
 * @mutant / sor1_player_out(/,/^}/s/case 1u: out_wait(player); break;/case 1u: out_end(player); break;/
 * @mutant / sor1_player_out(/,/^}/s/case 2u: out_end(player); break;/case 2u: choose(player); break;/
 * @mutant / sor1_player_out(/,/^}/s/case 4u: choose(player); break;/case 4u: answer_alone(player); break;/
 * @mutant / sor1_player_out(/,/^}/s/case 5u: answer_alone(player); break;/case 5u: out_wait(player); break;/
 * @mutant / sor1_player_out(/,/^}/s/case 6u: out_wait(player); break;/case 6u: both_out(player); break;/
 * @mutant / sor1_player_out(/,/^}/s/case 7u: both_out(player); break;/case 7u: choose(player); break;/
 * @mutant / sor1_player_out(/,/^}/s/case 8u: choose(player); break;/case 8u: answer_first(player); break;/
 * @mutant / sor1_player_out(/,/^}/s/case 9u: answer_first(player); break;/case 9u: both_out(player); break;/
 * @mutant / sor1_player_out(/,/^}/s/case 10u: both_out(player); break;/case 10u: out_wait(player); break;/
 * @mutant / sor1_player_out(/,/^}/s/case 11u: out_wait(player); break;/case 11u: both_out(player); break;/
 * @mutant / sor1_player_out(/,/^}/s/case 12u: both_out(player); break;/case 12u: choose(player); break;/
 * @mutant / sor1_player_out(/,/^}/s/case 13u: choose(player); break;/case 13u: answer_second(player); break;/
 * @mutant / sor1_player_out(/,/^}/s/case 14u: answer_second(player); break;/case 14u: both_out(player); break;/
 * @mutant / sor1_player_out(/,/^}/s/case 15u: both_out(player); break;/case 15u: answer_second(player); break;/
 * @mutant s/at.to + 2u/at.to/
 * @mutant s/0x0808u/0x0809u/
 * @mutant s/side->line_1 + 0x12u/side->line_1 + 0x10u/
 * @mutant s/0x07DBu));/0x07DCu));/
 * @mutant s/? 8u : 0x0Du/? 8u : 0x0Eu/
 * @mutant s/if (sor1_r8(is_first(player) ? 0xFFB880u : 0xFFB800u) == 0u) {/if (true) {/
 * @mutant s/alone ? CONTINUE_NEW_GAME : CONTINUE_GAME_OVER/CONTINUE_GAME_OVER/
 * @mutant s/ \&\& sor1_r8(SIDES\[1\].out) == 0u;/;/
 * @mutant s/playing == 1u \&\& sor1_r8/sor1_r8/
 * @mutant s/if (playing == 2u) {/if (playing == 1u) {/
 * @mutant s/0x60u, 0xFAu/0x60u, 0xFBu/
 * @mutant s/side->out, playing/side->out, 1u/
 * @mutant s/line_2 - 4u/line_2/
 * @mutant s/0x049AE0u/0x070A78u/
 * @mutant s/begun | 1u/begun/
 * @mutant s/(begun \& 1u) == 0u/begun == 0u/
 * @mutant s/0x82u/0x83u/
 * @mutant s/0xFFFA4Bu, 1u/0xFFFA4Bu, 2u/
 * @mutant s/0x40u);$/0x41u);/
 * @mutant s/0xFFFA71u, 1u/0xFFFA71u, 2u/
 * @mutant s/0xFF600Au : 0xFF603Eu/0xFF603Eu : 0xFF600Au/
 * @mutant s/0xFFFC05u : 0xFFFC09u/0xFFFC09u : 0xFFFC05u/
 * @mutant s/(pressed \& 3u)/(pressed \& 1u)/
 * @mutant s/0xB9u/0xBAu/
 * @mutant s/sor1_r8(player + 0x61u)/8u/
 * @mutant s/marks + 0x50u, 0x06D7u/marks + 0x52u, 0x06D7u/
 * @mutant s/0x06D7u : 0x07E7u/0x07E7u : 0x06D7u/
 * @mutant s/(pressed \& 0xF0u)/(pressed \& 0x70u)/
 * @mutant s/(side->credits, 0xFFFFu)/(side->credits, 0xFFFEu)/
 * @mutant s/0x50u, sor1_r8(side->who)/0x50u, 0u/
 * @mutant s/0x59u, 4u/0x59u, 8u/
 * @mutant s/0xFFFF26u : 0xFFFF27u/0xFFFF27u : 0xFFFF26u/
 * @mutant s/^    sor1_player_frame(player);/    ;/
 * @mutant s/side->credits, 0u/side->credits, 1u/
 * @mutant s/^    cells_off(number == 0u);/    ;/
 * @mutant s/^    sor1_player_buttons(player);/    ;/
 * @mutant s/(player + 0x4Bu) \& 0x80u/(player + 0x4Bu) \& 0x40u/
 * @mutant s/if (sor1_r16(0xFFFA1Au) != 0u) return;/;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_player_out(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x005218u, call, "sor1_player_out", 0u)
