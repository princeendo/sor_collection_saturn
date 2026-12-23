/*
 * $0189D6 sor1_player_out_done: the player A0. The low byte of D7 goes down by one for a player who is done.
 *
 * @sweep FFFF00 0 0 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF02 00 --set8 FFFF03 05 --set8 FFB800 00 --set8 FFB854 11 --set8 FFB855 22 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF02 00 --set8 FFFF03 05 --set8 FFB880 00 --set8 FFB8D4 11 --set8 FFB8D5 22 --setreg A0 FFFFB880 --setreg D7 1
 * @sweep FFFF00 0 0 --set8 FFFA1A 01 --set8 FFFF02 00 --set8 FFFF03 05 --set8 FFB800 0F --set8 FFB830 02 --set8 FFB854 11 --set8 FFB855 22 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFFA1A 01 --set8 FFFF02 00 --set8 FFFF03 05 --set8 FFB800 01 --set8 FFB830 03 --set8 FFB854 11 --set8 FFB855 22 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFFA1A 01 --set8 FFFF02 00 --set8 FFFF03 05 --set8 FFB880 01 --set8 FFB8B0 01 --set8 FFB8D4 11 --set8 FFB8D5 22 --setreg A0 FFFFB880 --setreg D7 1
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF18 00 --set8 FFFF1A 00 --set8 FFFF1B 01 --set8 FFFF1C 00 --set8 FFFF1D 01 --set8 FFB880 00 --set8 FFFF25 00 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF18 01 --set8 FFFF1A 00 --set8 FFFF1B 00 --set8 FFFF1C 00 --set8 FFFF1D 02 --set8 FFB880 00 --set8 FFFF25 00 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF18 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 00 --set8 FFB880 00 --set8 FFFF25 00 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF18 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 00 --set8 FFB880 00 --set8 FFFF25 01 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF18 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 02 --set8 FFB880 01 --set8 FFFF25 00 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF18 02 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 00 --set8 FFB880 00 --set8 FFFF25 00 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF18 02 --set8 FFFF1A 00 --set8 FFFF1B 00 --set8 FFFF1C 00 --set8 FFFF1D 02 --set8 FFB880 00 --set8 FFFF25 00 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF18 02 --set8 FFFF1A 00 --set8 FFFF1B 00 --set8 FFFF1C 00 --set8 FFFF1D 02 --set8 FFB880 01 --set8 FFFF25 00 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF18 03 --set8 FFFF1A 00 --set8 FFFF1B 01 --set8 FFFF1C 00 --set8 FFFF1D 02 --set8 FFB880 00 --set8 FFFF25 00 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF18 03 --set8 FFFF1A 00 --set8 FFFF1B 00 --set8 FFFF1C 00 --set8 FFFF1D 00 --set8 FFB880 00 --set8 FFFF25 00 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB880 0F --set8 FFB8B0 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFF18 00 --set8 FFFF1A 00 --set8 FFFF1B 01 --set8 FFFF1C 00 --set8 FFFF1D 01 --set8 FFB800 00 --set8 FFFF25 00 --setreg A0 FFFFB880 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB880 0F --set8 FFB8B0 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFF18 01 --set8 FFFF1A 00 --set8 FFFF1B 00 --set8 FFFF1C 00 --set8 FFFF1D 02 --set8 FFB800 00 --set8 FFFF25 00 --setreg A0 FFFFB880 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB880 0F --set8 FFB8B0 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFF18 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 00 --set8 FFB800 00 --set8 FFFF25 00 --setreg A0 FFFFB880 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB880 0F --set8 FFB8B0 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFF18 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 00 --set8 FFB800 00 --set8 FFFF25 01 --setreg A0 FFFFB880 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB880 0F --set8 FFB8B0 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFF18 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 02 --set8 FFB800 01 --set8 FFFF25 00 --setreg A0 FFFFB880 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB880 0F --set8 FFB8B0 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFF18 02 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 00 --set8 FFB800 00 --set8 FFFF25 00 --setreg A0 FFFFB880 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB880 0F --set8 FFB8B0 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFF18 02 --set8 FFFF1A 00 --set8 FFFF1B 00 --set8 FFFF1C 00 --set8 FFFF1D 02 --set8 FFB800 00 --set8 FFFF25 00 --setreg A0 FFFFB880 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB880 0F --set8 FFB8B0 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFF18 02 --set8 FFFF1A 00 --set8 FFFF1B 00 --set8 FFFF1C 00 --set8 FFFF1D 02 --set8 FFB800 01 --set8 FFFF25 00 --setreg A0 FFFFB880 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB880 0F --set8 FFB8B0 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFF18 03 --set8 FFFF1A 00 --set8 FFFF1B 01 --set8 FFFF1C 00 --set8 FFFF1D 02 --set8 FFB800 00 --set8 FFFF25 00 --setreg A0 FFFFB880 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB880 0F --set8 FFB8B0 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFF18 03 --set8 FFFF1A 00 --set8 FFFF1B 00 --set8 FFFF1C 00 --set8 FFFF1D 00 --set8 FFB800 00 --set8 FFFF25 00 --setreg A0 FFFFB880 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 01 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB860 01 --set8 FFFA4C 00 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 01 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB860 01 --set8 FFFA4C 01 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 01 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB860 01 --set8 FFFA4C 02 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 01 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB860 02 --set8 FFFA4C 00 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 01 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB860 02 --set8 FFFA4C 01 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 01 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB860 02 --set8 FFFA4C 02 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 06 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB860 01 --set8 FFFA4C 00 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 0B --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB860 01 --set8 FFFA4C 00 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 02 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 04 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFC05 01 --set8 FFFC09 00 --set8 FFB860 02 --set8 FFB861 09 --set8 FFB862 00 --set8 FFB863 00 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 04 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFC05 00 --set8 FFFC09 02 --set8 FFB860 01 --set8 FFB861 09 --set8 FFB862 01 --set8 FFB863 01 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 04 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFC05 10 --set8 FFFC09 80 --set8 FFB860 01 --set8 FFB861 09 --set8 FFB862 00 --set8 FFB863 00 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 08 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFC05 80 --set8 FFFC09 01 --set8 FFB860 01 --set8 FFB861 09 --set8 FFB862 01 --set8 FFB863 00 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 0D --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFC05 00 --set8 FFFC09 40 --set8 FFB860 02 --set8 FFB861 09 --set8 FFB862 00 --set8 FFB863 01 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB880 0F --set8 FFB8B0 04 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFC05 01 --set8 FFFC09 00 --set8 FFB8E0 02 --set8 FFB8E1 09 --set8 FFB8E2 00 --set8 FFB8E3 00 --setreg A0 FFFFB880 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB880 0F --set8 FFB8B0 04 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFC05 00 --set8 FFFC09 02 --set8 FFB8E0 01 --set8 FFB8E1 09 --set8 FFB8E2 01 --set8 FFB8E3 01 --setreg A0 FFFFB880 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB880 0F --set8 FFB8B0 04 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFC05 10 --set8 FFFC09 80 --set8 FFB8E0 01 --set8 FFB8E1 09 --set8 FFB8E2 00 --set8 FFB8E3 00 --setreg A0 FFFFB880 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB880 0F --set8 FFB8B0 08 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFC05 80 --set8 FFFC09 01 --set8 FFB8E0 01 --set8 FFB8E1 09 --set8 FFB8E2 01 --set8 FFB8E3 00 --setreg A0 FFFFB880 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB880 0F --set8 FFB8B0 0D --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFFC05 00 --set8 FFFC09 40 --set8 FFB8E0 02 --set8 FFB8E1 09 --set8 FFB8E2 00 --set8 FFB8E3 01 --setreg A0 FFFFB880 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 05 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB863 00 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 05 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB863 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 09 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB863 00 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 09 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB863 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 0E --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB863 00 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 0E --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFB863 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB880 0F --set8 FFB8B0 05 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFB8E3 00 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB880 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB880 0F --set8 FFB8B0 05 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFB8E3 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB880 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB880 0F --set8 FFB8B0 09 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFB8E3 00 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB880 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB880 0F --set8 FFB8B0 09 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFB8E3 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB880 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB880 0F --set8 FFB8B0 0E --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFB8E3 00 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB880 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB880 0F --set8 FFB8B0 0E --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB8CB 7F --set8 FFB8E3 01 --set8 FFFF1A 00 --set8 FFFF1B 02 --set8 FFFF1C 00 --set8 FFFF1D 03 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF18 00 --set8 FFFF1E 01 --set8 FFFF1F 02 --setreg A0 FFFFB880 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 07 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF22 01 --set8 FFFF25 01 --set8 FFB860 11 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 07 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF22 00 --set8 FFFF25 01 --set8 FFB860 11 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 07 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF22 01 --set8 FFFF25 00 --set8 FFB860 11 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 0A --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF22 01 --set8 FFFF25 02 --set8 FFB860 11 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 0C --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF22 01 --set8 FFFF25 01 --set8 FFB860 11 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 0F --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 7F --set8 FFFF22 01 --set8 FFFF25 01 --set8 FFB860 11 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 80 --setreg A0 FFFFB800 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFB800 0F --set8 FFB830 01 --set8 FFFA1A 00 --set8 FFFA1B 01 --setreg A0 FFFFB800 --setreg D7 2
 * @mutant s/if (sor1_r8(player) == 0u) return true;//
 * @mutant s/== 0u) return true/== 0u) return false/
 * @mutant s/00FEu/00FFu/
 * @mutant s/^    sor1_player_out(player);$//
 * @mutant s/0xFFFF02u, 7u/0xFFFF02u, 6u/
 * @mutant s/^    sor1_w16(player + 0x54u, 0u);$//
 * @mutant s/== 2u/== 3u/
 * @mutant s/== 2u/!= 0u/
 * @mutant s/== 2u/>= 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return (uint8_t)(in->d[7] - (sor1_player_out_done(in->a[0]) ? 1u : 0u)) == (uint8_t)ref->end.d[7];
}

SOR1_PARITY_ENTRY(0x0189D6u, call, "sor1_player_out_done", 0u)
