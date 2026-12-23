/*
 * $0091CE sor1_bonus_mode: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 02 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 46 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF08 00 --set8 FFFF09 40 --set8 FFFF0A 00 --set8 FFFF0B 00 --set8 FFB800 00 --set8 FFB84B 02 --set8 FFB830 05 --set8 FFFF20 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 50 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF10 00 --set8 FFFF11 40 --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFB800 00 --set8 FFB880 01 --set8 FFB8CB 02 --set8 FFB8B0 05 --set8 FFFF23 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 28 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFC40 00 --set8 FFFC41 00 --set8 FFFC42 00 --set8 FFFC43 00 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA50 00 --set8 FFFB00 00 --set8 FFFB01 45
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 46 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF08 00 --set8 FFFF09 60 --set8 FFFF0A 00 --set8 FFFF0B 00 --set8 FFB800 00 --set8 FFB84B 02 --set8 FFB830 05 --set8 FFFF20 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 1A --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFC3C 01 --set8 FFFC3D 00 --set8 FFFC3E 00 --set8 FFFC3F 00 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA50 00 --set8 FFFB00 00 --set8 FFFB01 45
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 5C --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFF00 00 --set8 FFFF01 1A --set8 FFDE10 00
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFB0C 00 --set8 FFFB0D 01
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 06 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFB4E 01
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 0E --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFC3C 00 --set8 FFFC3D 12 --set8 FFFC3E 34 --set8 FFFC3F 56 --set8 FFFC40 00 --set8 FFFC41 07 --set8 FFFC42 18 --set8 FFFC43 29 --set8 FFFC44 00 --set8 FFFC45 30 --set8 FFFC46 50 --set8 FFFC47 60 --set8 FFFC48 00 --set8 FFFC49 98 --set8 FFFC4A 76 --set8 FFFC4B 54 --set8 FFFC4C 00 --set8 FFFC4D 41 --set8 FFFC4E 02 --set8 FFFC4F 03
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 3C --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFC3C 00 --set8 FFFC3D 12 --set8 FFFC3E 34 --set8 FFFC3F 56 --set8 FFFC40 00 --set8 FFFC41 07 --set8 FFFC42 18 --set8 FFFC43 29 --set8 FFFC44 00 --set8 FFFC45 30 --set8 FFFC46 50 --set8 FFFC47 60 --set8 FFFC48 00 --set8 FFFC49 98 --set8 FFFC4A 76 --set8 FFFC4B 54 --set8 FFFC4C 00 --set8 FFFC4D 41 --set8 FFFC4E 02 --set8 FFFC4F 03
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 1A --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFC3C 00 --set8 FFFC3D 00 --set8 FFFC3E 00 --set8 FFFC3F 00 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA50 00 --set8 FFFB00 00 --set8 FFFB01 45
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 1A --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 02 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFC3C 01 --set8 FFFC3D 00 --set8 FFFC3E 00 --set8 FFFC3F 00 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA50 00 --set8 FFFB00 00 --set8 FFFB01 45
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 5C --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFF00 00 --set8 FFFF01 1A --set8 FFDE10 00
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFB0C 00 --set8 FFFB0D 40
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 08 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFC3C 00 --set8 FFFC3D 12 --set8 FFFC3E 34 --set8 FFFC3F 56 --set8 FFFC40 00 --set8 FFFC41 07 --set8 FFFC42 18 --set8 FFFC43 29 --set8 FFFC44 00 --set8 FFFC45 30 --set8 FFFC46 50 --set8 FFFC47 60 --set8 FFFC48 00 --set8 FFFC49 98 --set8 FFFC4A 76 --set8 FFFC4B 54 --set8 FFFC4C 00 --set8 FFFC4D 41 --set8 FFFC4E 02 --set8 FFFC4F 03
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 18 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFC3C 00 --set8 FFFC3D 12 --set8 FFFC3E 34 --set8 FFFC3F 56 --set8 FFFC40 00 --set8 FFFC41 07 --set8 FFFC42 18 --set8 FFFC43 29 --set8 FFFC44 00 --set8 FFFC45 30 --set8 FFFC46 50 --set8 FFFC47 60 --set8 FFFC48 00 --set8 FFFC49 98 --set8 FFFC4A 76 --set8 FFFC4B 54 --set8 FFFC4C 00 --set8 FFFC4D 41 --set8 FFFC4E 02 --set8 FFFC4F 03
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 04 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFB4E 07
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 0C --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFC3C 00 --set8 FFFC3D 12 --set8 FFFC3E 34 --set8 FFFC3F 56 --set8 FFFC40 00 --set8 FFFC41 07 --set8 FFFC42 18 --set8 FFFC43 29 --set8 FFFC44 00 --set8 FFFC45 30 --set8 FFFC46 50 --set8 FFFC47 60 --set8 FFFC48 00 --set8 FFFC49 98 --set8 FFFC4A 76 --set8 FFFC4B 54 --set8 FFFC4C 00 --set8 FFFC4D 41 --set8 FFFC4E 02 --set8 FFFC4F 03
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 3C --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFC3C 00 --set8 FFFC3D 12 --set8 FFFC3E 34 --set8 FFFC3F 56 --set8 FFFC40 00 --set8 FFFC41 07 --set8 FFFC42 18 --set8 FFFC43 29 --set8 FFFC44 00 --set8 FFFC45 30 --set8 FFFC46 50 --set8 FFFC47 60 --set8 FFFC48 00 --set8 FFFC49 98 --set8 FFFC4A 76 --set8 FFFC4B 54 --set8 FFFC4C 00 --set8 FFFC4D 41 --set8 FFFC4E 02 --set8 FFFC4F 03
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 50 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF10 00 --set8 FFFF11 40 --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB8CB 02 --set8 FFB8B0 05 --set8 FFFF23 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 5C --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFF00 00 --set8 FFFF01 1A --set8 FFDE10 01
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFB0C 00 --set8 FFFB0D 02
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 02 --set8 FFFF02 00 --set8 FFFF03 03 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 0C --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFC3C 00 --set8 FFFC3D 12 --set8 FFFC3E 34 --set8 FFFC3F 56 --set8 FFFC40 00 --set8 FFFC41 07 --set8 FFFC42 18 --set8 FFFC43 29 --set8 FFFC44 00 --set8 FFFC45 30 --set8 FFFC46 50 --set8 FFFC47 60 --set8 FFFC48 00 --set8 FFFC49 98 --set8 FFFC4A 76 --set8 FFFC4B 54 --set8 FFFC4C 00 --set8 FFFC4D 41 --set8 FFFC4E 02 --set8 FFFC4F 03
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 10 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFC3C 00 --set8 FFFC3D 12 --set8 FFFC3E 34 --set8 FFFC3F 56 --set8 FFFC40 00 --set8 FFFC41 07 --set8 FFFC42 18 --set8 FFFC43 29 --set8 FFFC44 00 --set8 FFFC45 30 --set8 FFFC46 50 --set8 FFFC47 60 --set8 FFFC48 00 --set8 FFFC49 98 --set8 FFFC4A 76 --set8 FFFC4B 54 --set8 FFFC4C 00 --set8 FFFC4D 41 --set8 FFFC4E 02 --set8 FFFC4F 03
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 20 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFC3C 00 --set8 FFFC3D 12 --set8 FFFC3E 34 --set8 FFFC3F 56 --set8 FFFC40 00 --set8 FFFC41 07 --set8 FFFC42 18 --set8 FFFC43 29 --set8 FFFC44 00 --set8 FFFC45 30 --set8 FFFC46 50 --set8 FFFC47 60 --set8 FFFC48 00 --set8 FFFC49 98 --set8 FFFC4A 76 --set8 FFFC4B 54 --set8 FFFC4C 00 --set8 FFFC4D 41 --set8 FFFC4E 02 --set8 FFFC4F 03
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 2E --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFC3C 00 --set8 FFFC3D 12 --set8 FFFC3E 34 --set8 FFFC3F 56 --set8 FFFC40 00 --set8 FFFC41 07 --set8 FFFC42 18 --set8 FFFC43 29 --set8 FFFC44 00 --set8 FFFC45 30 --set8 FFFC46 50 --set8 FFFC47 60 --set8 FFFC48 00 --set8 FFFC49 98 --set8 FFFC4A 76 --set8 FFFC4B 54 --set8 FFFC4C 00 --set8 FFFC4D 41 --set8 FFFC4E 02 --set8 FFFC4F 03
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 3C --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 02 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFC3C 00 --set8 FFFC3D 12 --set8 FFFC3E 34 --set8 FFFC3F 56 --set8 FFFC40 00 --set8 FFFC41 07 --set8 FFFC42 18 --set8 FFFC43 29 --set8 FFFC44 00 --set8 FFFC45 30 --set8 FFFC46 50 --set8 FFFC47 60 --set8 FFFC48 00 --set8 FFFC49 98 --set8 FFFC4A 76 --set8 FFFC4B 54 --set8 FFFC4C 00 --set8 FFFC4D 41 --set8 FFFC4E 02 --set8 FFFC4F 03
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 28 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFC40 01 --set8 FFFC41 00 --set8 FFFC42 00 --set8 FFFC43 00 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA50 00 --set8 FFFB00 00 --set8 FFFB01 45
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 36 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFC44 01 --set8 FFFC45 00 --set8 FFFC46 00 --set8 FFFC47 00 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA50 00 --set8 FFFB00 00 --set8 FFFB01 45
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 44 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFC48 01 --set8 FFFC49 00 --set8 FFFC4A 00 --set8 FFFC4B 00 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA50 00 --set8 FFFB00 00 --set8 FFFB01 45
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 4E --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFC4C 01 --set8 FFFC4D 00 --set8 FFFC4E 00 --set8 FFFC4F 00 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA50 00 --set8 FFFB00 00 --set8 FFFB01 45
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 28 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFC40 00 --set8 FFFC41 00 --set8 FFFC42 10 --set8 FFFC43 00 --set8 FFFB00 00 --set8 FFFB01 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 5E --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFB800 00 --set8 FFB880 00 --set8 FFB830 00 --set8 FFB8B0 00
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 5E --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFB800 00 --set8 FFB880 0F --set8 FFB830 00 --set8 FFB8B0 00
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 14 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFF18 01 --set8 FFFC04 80 --set8 FFFC3C 00 --set8 FFFC3D 12 --set8 FFFC3E 34 --set8 FFFC3F 56 --set8 FFFC40 00 --set8 FFFC41 07 --set8 FFFC42 18 --set8 FFFC43 29 --set8 FFFC44 00 --set8 FFFC45 30 --set8 FFFC46 50 --set8 FFFC47 60 --set8 FFFC48 00 --set8 FFFC49 98 --set8 FFFC4A 76 --set8 FFFC4B 54 --set8 FFFC4C 00 --set8 FFFC4D 41 --set8 FFFC4E 02 --set8 FFFC4F 03
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 46 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF08 00 --set8 FFFF09 40 --set8 FFFF0A 00 --set8 FFFF0B 00 --set8 FFB800 01 --set8 FFB84B 02 --set8 FFB830 05 --set8 FFFF20 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 46 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF08 00 --set8 FFFF09 40 --set8 FFFF0A 00 --set8 FFFF0B 00 --set8 FFB800 0F --set8 FFB84B 02 --set8 FFB830 05 --set8 FFFF20 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 50 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF10 00 --set8 FFFF11 40 --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFB800 0F --set8 FFB880 01 --set8 FFB8CB 02 --set8 FFB8B0 05 --set8 FFFF23 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 50 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF10 00 --set8 FFFF11 60 --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFB800 00 --set8 FFB880 01 --set8 FFB8CB 02 --set8 FFB8B0 05 --set8 FFFF23 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 46 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF08 00 --set8 FFFF09 60 --set8 FFFF0A 00 --set8 FFFF0B 00 --set8 FFB800 01 --set8 FFB84B 02 --set8 FFB830 05 --set8 FFFF20 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 50 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF10 00 --set8 FFFF11 60 --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB8CB 02 --set8 FFB8B0 05 --set8 FFFF23 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 46 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF08 00 --set8 FFFF09 60 --set8 FFFF0A 00 --set8 FFFF0B 00 --set8 FFB800 0F --set8 FFB84B 02 --set8 FFB830 05 --set8 FFFF20 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 50 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 01 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF10 00 --set8 FFFF11 60 --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFB800 0F --set8 FFB880 01 --set8 FFB8CB 02 --set8 FFB8B0 05 --set8 FFFF23 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 46 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 02 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF08 00 --set8 FFFF09 40 --set8 FFFF0A 00 --set8 FFFF0B 00 --set8 FFB800 00 --set8 FFB84B 02 --set8 FFB830 05 --set8 FFFF20 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 50 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 02 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF10 00 --set8 FFFF11 40 --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFB800 00 --set8 FFB880 01 --set8 FFB8CB 02 --set8 FFB8B0 05 --set8 FFFF23 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 46 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 02 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF08 00 --set8 FFFF09 40 --set8 FFFF0A 00 --set8 FFFF0B 00 --set8 FFB800 01 --set8 FFB84B 02 --set8 FFB830 05 --set8 FFFF20 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 50 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 02 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF10 00 --set8 FFFF11 40 --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB8CB 02 --set8 FFB8B0 05 --set8 FFFF23 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 46 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 02 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF08 00 --set8 FFFF09 40 --set8 FFFF0A 00 --set8 FFFF0B 00 --set8 FFB800 0F --set8 FFB84B 02 --set8 FFB830 05 --set8 FFFF20 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 50 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 02 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF10 00 --set8 FFFF11 40 --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFB800 0F --set8 FFB880 01 --set8 FFB8CB 02 --set8 FFB8B0 05 --set8 FFFF23 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 46 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 02 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF08 00 --set8 FFFF09 60 --set8 FFFF0A 00 --set8 FFFF0B 00 --set8 FFB800 00 --set8 FFB84B 02 --set8 FFB830 05 --set8 FFFF20 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 50 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 02 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF10 00 --set8 FFFF11 60 --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFB800 00 --set8 FFB880 01 --set8 FFB8CB 02 --set8 FFB8B0 05 --set8 FFFF23 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 46 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 02 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF08 00 --set8 FFFF09 60 --set8 FFFF0A 00 --set8 FFFF0B 00 --set8 FFB800 01 --set8 FFB84B 02 --set8 FFB830 05 --set8 FFFF20 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 50 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 02 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF10 00 --set8 FFFF11 60 --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB8CB 02 --set8 FFB8B0 05 --set8 FFFF23 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 46 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 02 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF08 00 --set8 FFFF09 60 --set8 FFFF0A 00 --set8 FFFF0B 00 --set8 FFB800 0F --set8 FFB84B 02 --set8 FFB830 05 --set8 FFFF20 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 50 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 02 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF10 00 --set8 FFFF11 60 --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFB800 0F --set8 FFB880 01 --set8 FFB8CB 02 --set8 FFB8B0 05 --set8 FFFF23 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 46 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF08 00 --set8 FFFF09 40 --set8 FFFF0A 00 --set8 FFFF0B 00 --set8 FFB800 00 --set8 FFB84B 02 --set8 FFB830 05 --set8 FFFF20 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 50 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF10 00 --set8 FFFF11 40 --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFB800 00 --set8 FFB880 01 --set8 FFB8CB 02 --set8 FFB8B0 05 --set8 FFFF23 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 46 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF08 00 --set8 FFFF09 40 --set8 FFFF0A 00 --set8 FFFF0B 00 --set8 FFB800 01 --set8 FFB84B 02 --set8 FFB830 05 --set8 FFFF20 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 50 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF10 00 --set8 FFFF11 40 --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB8CB 02 --set8 FFB8B0 05 --set8 FFFF23 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 46 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF08 00 --set8 FFFF09 40 --set8 FFFF0A 00 --set8 FFFF0B 00 --set8 FFB800 0F --set8 FFB84B 02 --set8 FFB830 05 --set8 FFFF20 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 50 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF10 00 --set8 FFFF11 40 --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFB800 0F --set8 FFB880 01 --set8 FFB8CB 02 --set8 FFB8B0 05 --set8 FFFF23 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 46 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF08 00 --set8 FFFF09 60 --set8 FFFF0A 00 --set8 FFFF0B 00 --set8 FFB800 00 --set8 FFB84B 02 --set8 FFB830 05 --set8 FFFF20 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 50 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF10 00 --set8 FFFF11 60 --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFB800 00 --set8 FFB880 01 --set8 FFB8CB 02 --set8 FFB8B0 05 --set8 FFFF23 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 46 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF08 00 --set8 FFFF09 60 --set8 FFFF0A 00 --set8 FFFF0B 00 --set8 FFB800 01 --set8 FFB84B 02 --set8 FFB830 05 --set8 FFFF20 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 50 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF10 00 --set8 FFFF11 60 --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB8CB 02 --set8 FFB8B0 05 --set8 FFFF23 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 46 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF08 00 --set8 FFFF09 60 --set8 FFFF0A 00 --set8 FFFF0B 00 --set8 FFB800 0F --set8 FFB84B 02 --set8 FFB830 05 --set8 FFFF20 11
 * @sweep FFFF00 0 0 --set8 FFFB4C 00 --set8 FFFB4D 50 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 00 --set8 FFFA4F 00 --set8 FFFFB6 00 --set8 FFFFB7 50 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFF10 00 --set8 FFFF11 60 --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFB800 0F --set8 FFB880 01 --set8 FFB8CB 02 --set8 FFB8B0 05 --set8 FFFF23 11
 * @mutant s/ep == 0u/ep != 0u/
 * @mutant s/)) != 0u/)) == 0u/
 * @mutant s/T) == 0u/T) != 0u/
 * @mutant s/    if (sor1_r16(STAGE) != 7u) sor1_w16(STEP, 0x14/    if (sor1_r16(STAGE) == 7u) sor1_w16(STEP, 0x14/
 * @mutant s/E) != 0u/E) == 0u/
 * @mutant s/    if (sor1_r16(STAGE) != 7u) sor1_w16(STEP, 0x52/    if (sor1_r16(STAGE) == 7u) sor1_w16(STEP, 0x52/
 * @mutant s/TAGE) != 7u) {/TAGE) == 7u) {/
 * @mutant s/u) != 0u/u) == 0u/
 * @mutant s/ne && tw/ne || tw/
 * @mutant s/t) != 0u/t) == 0u/
 * @mutant s/ i < 13/ i <= 13/
 * @mutant s/i\] == 0u/i] != 0u/
 * @mutant s/u) == 0u/u) != 0u/
 * @mutant s/2) || so/2) \&\& so/
 * @mutant s/1) != 0u/1) == 0u/
 * @mutant s/== 0u ? /== 1u ? /
 * @mutant s/!= 0u) b/!= 1u) b/
 * @mutant s/u, 0x40u);/u, 0x41u);/
 * @mutant s/T, 0x20u);/T, 0x21u);/
 * @mutant s/ - 1u));/ - 2u));/
 * @mutant s/== 0u) n/== 1u) n/
 * @mutant s/ (sor1_r16(STAGE) != 7u) sor1_w16(STEP, 0x14/ (sor1_r16(STAGE) != 8u) sor1_w16(STEP, 0x14/
 * @mutant s/P, 0x14u);/P, 0x15u);/
 * @mutant s/D, 0x2000u);/D, 0x2001u);/
 * @mutant s/aying(1u)) nex/aying(2u)) nex/
 * @mutant s/aying(2u)) nex/aying(3u)) nex/
 * @mutant s/1, 1u); /1, 2u); /
 * @mutant s/1, 0x2000u); /1, 0x2001u); /
 * @mutant s/!= 0u) {/!= 1u) {/
 * @mutant s/u, 0x0Cu);/u, 0xDu);/
 * @mutant s/2, 2u);/2, 3u);/
 * @mutant s/2, 0x2000u); /2, 0x2001u); /
 * @mutant s/3, 3u); /3, 4u); /
 * @mutant s/3, 0x2000u);/3, 0x2001u);/
 * @mutant s/ (sor1_r16(STAGE) != 7u) sor1_w16(STEP, 0x52/ (sor1_r16(STAGE) != 8u) sor1_w16(STEP, 0x52/
 * @mutant s/P, 0x52u);/P, 0x53u);/
 * @mutant s/_playing(1u)) sor1_w/_playing(2u)) sor1_w/
 * @mutant s/P, 0x48u);/P, 0x49u);/
 * @mutant s/4, 4u); /4, 5u); /
 * @mutant s/5, 5u); /5, 6u); /
 * @mutant s/!= 7u) {/!= 8u) {/
 * @mutant s/GE) + 1u));/GE) + 2u));/
 * @mutant s/E, 0x28u);/E, 0x29u);/
 * @mutant s/!= 0u ? /!= 1u ? /
 * @mutant s/ ? 0x1Cu : / ? 0x1Du : /
 * @mutant s/ : 0x24u);/ : 0x25u);/
 * @mutant s/P, 0x56u);/P, 0x57u);/
 * @mutant s/EP) + 2u)); }/EP) + 3u)); }/
 * @mutant s/!= 0u; }/!= 1u; }/
 * @mutant s/ta(0x018468u, 1/ta(0x18469u, 1/
 * @mutant s/E, 0x438E0003u);/E, 0x438E0004u);/
 * @mutant s/u, 0x00190001u);/u, 0x190002u);/
 * @mutant s/ = 0u; i/ = 1u; i/
 * @mutant s/ < 13u; i/ < 14u; i/
 * @mutant s/ \* 4u;/ * 5u;/
 * @mutant s/i\] == 0u) {/i] == 1u) {/
 * @mutant s/o, 0u);/o, 1u);/
 * @mutant s/x34u, 0u);/x34u, 1u);/
 * @mutant s/ta(0x06EE4Eu + /ta(0x6EE4Fu + /
 * @mutant s/ \* 4u, 4/ * 5u, 4/
 * @mutant s/o, 0x2100u | /o, 0x2101u | /
 * @mutant s/+ 2u, 0x2100u | cel/+ 2u, 0x2101u | cel/
 * @mutant s/x34u, 0x2100u | cel/x34u, 0x2101u | cel/
 * @mutant s/x36u, 0x2100u | cel/x36u, 0x2101u | cel/
 * @mutant s/ \* 2u + / * 3u + /
 * @mutant s/D, 1u);/D, 2u);/
 * @mutant s/t, 0x2000u), /t, 0x2001u), /
 * @mutant s/ - 3u); / - 4u); /
 * @mutant s/ - 3u, 0/ - 4u, 0/
 * @mutant s/u, 0x47DBu); /u, 0x47DCu); /
 * @mutant s/u, 1u);/u, 2u);/
 * @mutant s/ - 4u) =/ - 5u) =/
 * @mutant s/u) == 0u) {/u) == 1u) {/
 * @mutant s/d, 0x0Du);/d, 0xEu);/
 * @mutant s/_playing(1u)) sor1_b/_playing(2u)) sor1_b/
 * @mutant s/aying(2u)) sco/aying(3u)) sco/
 * @mutant s/r, 0u);/r, 1u);/
 * @mutant s/r, 0x0Fu);/r, 0x10u);/
 * @mutant s/ | 0x80u);/ | 0x81u);/
 * @mutant s/x30u, 0u);/x30u, 1u);/
 * @mutant s/F20u, 0u);/F20u, 1u);/
 * @mutant s/020u, 0x6C0u);/020u, 0x6C1u);/
 * @mutant s/070u, 0x6C1u);/070u, 0x6C2u);/
 * @mutant s/4, 0x2000u);/4, 0x2001u);/
 * @mutant s/aying(2u)) sor/aying(3u)) sor/
 * @mutant s/)) sor1_w16(STEP, 0x5Eu);/)) sor1_w16(STEP, 0x5Fu);/
 * @mutant s/F23u, 0u);/F23u, 1u);/
 * @mutant s/054u, 0x6C0u);/054u, 0x6C1u);/
 * @mutant s/0A4u, 0x6C1u);/0A4u, 0x6C2u);/
 * @mutant s/5, 0x2000u);/5, 0x2001u);/
 * @mutant s/!= 0u) s/!= 1u) s/
 * @mutant s/u) sor1_w16(STEP, 0x5Eu);/u) sor1_w16(STEP, 0x5Fu);/
 * @mutant s/IT) - 1u)/IT) + 1u)/
 * @mutant s/IME + 2u,/IME - 2u,/
 * @mutant s/IME + 1u)/IME - 1u)/
 * @mutant s/GE) + 1u)/GE) - 1u)/
 * @mutant s/EP) + 2u)/EP) - 2u)/
 * @mutant s/INE + 4u,/INE - 4u,/
 * @mutant s/INE + 8u /INE - 8u /
 * @mutant s/E + 8u + i \* 4u/E + 8u - i * 4u/
 * @mutant s/w32(to + 0x34u,/w32(to - 0x34u,/
 * @mutant s/4Eu + tex/4Eu - tex/
 * @mutant s/(to + 2u,/(to - 2u,/
 * @mutant s/w16(to + 0x34u,/w16(to - 0x34u,/
 * @mutant s/w16(to + 0x36u,/w16(to - 0x36u,/
 * @mutant s/ 2u + 0x2/ 2u - 0x2/
 * @mutant s/INE + 0x2/INE - 0x2/
 * @mutant s/INE + 0x5/INE - 0x5/
 * @mutant s/ber + 1u)/ber - 1u)/
 * @mutant s/end - 3u)/end + 3u)/
 * @mutant s/end - 3u,/end + 3u,/
 * @mutant s/E_2 + 4u,/E_2 - 4u,/
 * @mutant s/end - 4u)/end + 4u)/
 * @mutant s/^    sor1_bonus_skip();$//
 * @mutant s/^        sor1_w16(0xFFFB0Cu, 0x40u);$//
 * @mutant s/^        sor1_w8(WAIT, 0x20u);$//
 * @mutant s/^        sor1_w8(WAIT, (uint8_t)(sor1_r8(WAIT) - 1u));$//
 * @mutant s/^        (void)sor1_line_queue(TEXT_HEAD, 0x2000u);$//
 * @mutant s/^            sor1_decimal_add(TIME + 2u, 0x0Cu);$//
 * @mutant s/^            sor1_panel_number(TIME + 1u);$//
 * @mutant s/^            sor1_bonus_sound();$//
 * @mutant s/^        (void)sor1_line_queue(TEXT_3, 0x2000u);$//
 * @mutant s/^            sor1_w16(STAGE, (uint16_t)(sor1_r16(STAGE) + 1u));$//
 * @mutant s/^            sor1_w16(MODE, 0x28u);$//
 * @mutant s/^    sor1_w32(LINE, 0x438E0003u);$//
 * @mutant s/^    sor1_w32(LINE + 4u, 0x00190001u);$//
 * @mutant s/^            sor1_w32(to, 0u);$//
 * @mutant s/^            sor1_w32(to + 0x34u, 0u);$//
 * @mutant s/^        sor1_w16(to, 0x2100u | cells\[0\]);$//
 * @mutant s/^        sor1_w16(to + 2u, 0x2100u | cells\[2\]);$//
 * @mutant s/^        sor1_w16(to + 0x34u, 0x2100u | cells\[1\]);$//
 * @mutant s/^        sor1_w16(to + 0x36u, 0x2100u | cells\[3\]);$//
 * @mutant s/^    sor1_w16(LINE + 0x22u, number);$//
 * @mutant s/^    sor1_w16(LINE + 0x56u, (uint16_t)(number + 1u));$//
 * @mutant s/^    sor1_w8(CHANGED, 1u);$//
 * @mutant s/^    sor1_score_add_entry(SCORE_2 + 4u, 1u);$//
 * @mutant s/^    sor1_w8(0xFFFA50u, number);$//
 * @mutant s/^    sor1_score_add_entry(end, 0x0Du);$//
 * @mutant s/^    sor1_w8(player, 0u);$//
 * @mutant s/^    sor1_w8(player, 0x0Fu);$//
 * @mutant s/^    sor1_w8(player + 0x4Bu, sor1_r8(player + 0x4Bu) | 0x80u);$//
 * @mutant s/^    sor1_w8(player + 0x30u, 0u);$//
 * @mutant s/^    sor1_w8(0xFFFF20u, 0u);$//
 * @mutant s/^    sor1_w16(0xFF6020u, 0x6C0u);$//
 * @mutant s/^    sor1_w16(0xFF6070u, 0x6C1u);$//
 * @mutant s/^    (void)sor1_line_queue(TEXT_4, 0x2000u);$//
 * @mutant s/^    sor1_w8(0xFFFF23u, 0u);$//
 * @mutant s/^    sor1_w16(0xFF6054u, 0x6C0u);$//
 * @mutant s/^    sor1_w16(0xFF60A4u, 0x6C1u);$//
 * @mutant s/^    (void)sor1_line_queue(TEXT_5, 0x2000u);$//
 * @mutant s/16(0xFFFB0Cu, 0/16(0xFFFB0Eu, 0/
 * @mutant s/IME + 2u, 0x0C/IME + 4u, 0x0C/
 * @mutant s/ + 1u);/ + 3u);/
 * @mutant s/r8(0xFFDE10u) !/r8(0xFFDE12u) !/
 * @mutant s/ + 4u, 0/ + 6u, 0/
 * @mutant s/ + 8u + / + 10u + /
 * @mutant s/(to + 0x34u, 0u);/(to + 0x36u, 0u);/
 * @mutant s/(to + 2u, 0x21/(to + 4u, 0x21/
 * @mutant s/(to + 0x34u, 0x21/(to + 0x36u, 0x21/
 * @mutant s/ + 0x36u, 0/ + 0x38u, 0/
 * @mutant s/ + 0x26C2u);/ + 0x26C4u);/
 * @mutant s/ + 0x22u, n/ + 0x24u, n/
 * @mutant s/ + 0x56u, (/ + 0x58u, (/
 * @mutant s/ber + 1u));/ber + 3u));/
 * @mutant s/ + 4u, 1/ + 6u, 1/
 * @mutant s/w8(0xFFFA50u, n/w8(0xFFFA52u, n/
 * @mutant s/ + 0x4Bu, s/ + 0x4Du, s/
 * @mutant s/ + 0x4Bu) |/ + 0x4Du) |/
 * @mutant s/ + 0x30u, 0/ + 0x32u, 0/
 * @mutant s/w8(0xFFFF20u, 0/w8(0xFFFF22u, 0/
 * @mutant s/16(0xFF6020u, 0/16(0xFF6022u, 0/
 * @mutant s/16(0xFF6070u, 0/16(0xFF6072u, 0/
 * @mutant s/w8(0xFFFF23u, 0/w8(0xFFFF25u, 0/
 * @mutant s/16(0xFF6054u, 0/16(0xFF6056u, 0/
 * @mutant s/16(0xFF60A4u, 0/16(0xFF60A6u, 0/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_bonus_mode();
    return true;
}

SOR1_PARITY_ENTRY(0x0091CEu, call, "sor1_bonus_mode", 0u)
