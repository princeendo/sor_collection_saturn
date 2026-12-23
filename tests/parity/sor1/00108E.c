/*
 * $00108E sor1_menu_step: no argument. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 00 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFB0C 00 --set8 FFFB0D 01 --set8 FFB840 00 --set8 FFB841 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 00 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFB0C 00 --set8 FFFB0D 02 --set8 FFB840 00 --set8 FFB841 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 00 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFB0C 00 --set8 FFFB0D 40 --set8 FFB840 00 --set8 FFB841 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 0E --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFB0C 00 --set8 FFFB0D 01 --set8 FFB840 00 --set8 FFB841 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 0E --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFB0C 00 --set8 FFFB0D 02 --set8 FFB840 00 --set8 FFB841 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 0E --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFB0C 00 --set8 FFFB0D 40 --set8 FFB840 00 --set8 FFB841 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 02 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFB840 00 --set8 FFB841 01 --set8 FFFA09 03 --set8 FFFC0A 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 02 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFB840 00 --set8 FFB841 01 --set8 FFFA09 03 --set8 FFFC0A 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 02 --set8 FFFC05 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFB840 00 --set8 FFB841 01 --set8 FFFA09 03 --set8 FFFC0A 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 02 --set8 FFFC05 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFB840 00 --set8 FFB841 01 --set8 FFFA09 03 --set8 FFFC0A 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 02 --set8 FFFC05 02 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFB840 00 --set8 FFB841 01 --set8 FFFA09 03 --set8 FFFC0A 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 02 --set8 FFFC05 02 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFB840 00 --set8 FFB841 01 --set8 FFFA09 03 --set8 FFFC0A 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 02 --set8 FFFC05 0F --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFB840 00 --set8 FFB841 01 --set8 FFFA09 03 --set8 FFFC0A 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 02 --set8 FFFC05 0F --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFB840 00 --set8 FFB841 01 --set8 FFFA09 03 --set8 FFFC0A 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 02 --set8 FFFC05 10 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFB840 00 --set8 FFB841 01 --set8 FFFA09 03 --set8 FFFC0A 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 02 --set8 FFFC05 10 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFB840 00 --set8 FFB841 01 --set8 FFFA09 03 --set8 FFFC0A 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 02 --set8 FFFC05 20 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFB840 00 --set8 FFB841 01 --set8 FFFA09 03 --set8 FFFC0A 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 02 --set8 FFFC05 20 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFB840 00 --set8 FFB841 01 --set8 FFFA09 03 --set8 FFFC0A 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 02 --set8 FFFC05 40 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFB840 00 --set8 FFB841 01 --set8 FFFA09 03 --set8 FFFC0A 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 02 --set8 FFFC05 40 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFB840 00 --set8 FFB841 01 --set8 FFFA09 03 --set8 FFFC0A 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 02 --set8 FFFC05 80 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFB840 00 --set8 FFB841 01 --set8 FFFA09 03 --set8 FFFC0A 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 02 --set8 FFFC05 80 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFB840 00 --set8 FFB841 01 --set8 FFFA09 03 --set8 FFFC0A 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 04 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 28 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 0C --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 06 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFB0C 00 --set8 FFFB0D 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 06 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFB0C 00 --set8 FFFB0D 02
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 06 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFB0C 00 --set8 FFFB0D 40
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 2A --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFB0C 00 --set8 FFFB0D 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 2A --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFB0C 00 --set8 FFFB0D 02
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 2A --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFB0C 00 --set8 FFFB0D 40
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 08 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFB840 00 --set8 FFB841 00 --set8 FFFC08 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 08 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFB840 00 --set8 FFB841 01 --set8 FFFC08 78
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 08 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFB840 00 --set8 FFB841 02 --set8 FFFC08 78
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 08 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFB840 00 --set8 FFB841 02 --set8 FFFC08 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 08 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFB840 00 --set8 FFB841 02 --set8 FFFC08 F8
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 08 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFB840 00 --set8 FFB841 02 --set8 FFFC08 70
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 0A --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 05 --set8 FFFFC6 00 --set8 FFFFC7 02 --set8 FFFFC8 00 --set8 FFFFC9 01 --set8 FFFFCA 00 --set8 FFFFCB 02 --set8 FFFF02 00 --set8 FFFF03 03
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 0A --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFFC4 00 --set8 FFFFC5 05 --set8 FFFFC6 00 --set8 FFFFC7 02 --set8 FFFFC8 00 --set8 FFFFC9 01 --set8 FFFFCA 00 --set8 FFFFCB 02 --set8 FFFF02 00 --set8 FFFF03 03
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 10 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 05 --set8 FFFFC6 00 --set8 FFFFC7 02 --set8 FFFFC8 00 --set8 FFFFC9 01 --set8 FFFFCA 00 --set8 FFFFCB 02 --set8 FFFF02 00 --set8 FFFF03 03
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 14 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 05 --set8 FFFFC6 00 --set8 FFFFC7 02 --set8 FFFFC8 00 --set8 FFFFC9 01 --set8 FFFFCA 00 --set8 FFFFCB 02 --set8 FFFF02 00 --set8 FFFF03 03
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 18 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 05 --set8 FFFFC6 00 --set8 FFFFC7 02 --set8 FFFFC8 00 --set8 FFFFC9 01 --set8 FFFFCA 00 --set8 FFFFCB 02 --set8 FFFF02 00 --set8 FFFF03 03
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1C --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 05 --set8 FFFFC6 00 --set8 FFFFC7 02 --set8 FFFFC8 00 --set8 FFFFC9 01 --set8 FFFFCA 00 --set8 FFFFCB 02 --set8 FFFF02 00 --set8 FFFF03 03
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 20 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 05 --set8 FFFFC6 00 --set8 FFFFC7 02 --set8 FFFFC8 00 --set8 FFFFC9 01 --set8 FFFFCA 00 --set8 FFFFCB 02 --set8 FFFF02 00 --set8 FFFF03 03
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 24 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 05 --set8 FFFFC6 00 --set8 FFFFC7 02 --set8 FFFFC8 00 --set8 FFFFC9 01 --set8 FFFFCA 00 --set8 FFFFCB 02 --set8 FFFF02 00 --set8 FFFF03 03
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 2C --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 05 --set8 FFFFC6 00 --set8 FFFFC7 02 --set8 FFFFC8 00 --set8 FFFFC9 01 --set8 FFFFCA 00 --set8 FFFFCB 02 --set8 FFFF02 00 --set8 FFFF03 03
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 0E --set8 FFFC05 80 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 05 --set8 FFFFC6 00 --set8 FFFFC7 02 --set8 FFFFC8 00 --set8 FFFFC9 01 --set8 FFFFCA 00 --set8 FFFFCB 02 --set8 FFFF02 00 --set8 FFFF03 03
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 10 --set8 FFFC05 80 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 05 --set8 FFFFC6 00 --set8 FFFFC7 02 --set8 FFFFC8 00 --set8 FFFFC9 01 --set8 FFFFCA 00 --set8 FFFFCB 02 --set8 FFFF02 00 --set8 FFFF03 03
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 80 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 05 --set8 FFFFC6 00 --set8 FFFFC7 02 --set8 FFFFC8 00 --set8 FFFFC9 01 --set8 FFFFCA 00 --set8 FFFFCB 02 --set8 FFFF02 00 --set8 FFFF03 03
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 26 --set8 FFFC05 80 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 05 --set8 FFFFC6 00 --set8 FFFFC7 02 --set8 FFFFC8 00 --set8 FFFFC9 01 --set8 FFFFCA 00 --set8 FFFFCB 02 --set8 FFFF02 00 --set8 FFFF03 03
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 28 --set8 FFFC05 80 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 05 --set8 FFFFC6 00 --set8 FFFFC7 02 --set8 FFFFC8 00 --set8 FFFFC9 01 --set8 FFFFCA 00 --set8 FFFFCB 02 --set8 FFFF02 00 --set8 FFFF03 03
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 02 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 04 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 04 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 04 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 48
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 08 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 08 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 47
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 08 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 48
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 0C --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 40 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 10 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 48
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 20 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 48 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 72 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 16 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC6 00 --set8 FFFFC7 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 16 --set8 FFFC05 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC6 00 --set8 FFFFC7 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 16 --set8 FFFC05 02 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC6 00 --set8 FFFFC7 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 16 --set8 FFFC05 04 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC6 00 --set8 FFFFC7 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 16 --set8 FFFC05 04 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC6 00 --set8 FFFFC7 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 16 --set8 FFFC05 04 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC6 00 --set8 FFFFC7 03
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 16 --set8 FFFC05 08 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC6 00 --set8 FFFFC7 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 16 --set8 FFFC05 08 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC6 00 --set8 FFFFC7 02
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 16 --set8 FFFC05 08 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC6 00 --set8 FFFFC7 03
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 16 --set8 FFFC05 0C --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC6 00 --set8 FFFFC7 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 16 --set8 FFFC05 40 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC6 00 --set8 FFFFC7 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 16 --set8 FFFC05 10 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC6 00 --set8 FFFFC7 03
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 16 --set8 FFFC05 20 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC6 00 --set8 FFFFC7 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 16 --set8 FFFC05 48 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC6 00 --set8 FFFFC7 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 16 --set8 FFFC05 F2 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC6 00 --set8 FFFFC7 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1A --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC8 00 --set8 FFFFC9 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1A --set8 FFFC05 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC8 00 --set8 FFFFC9 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1A --set8 FFFC05 02 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC8 00 --set8 FFFFC9 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1A --set8 FFFC05 04 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC8 00 --set8 FFFFC9 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1A --set8 FFFC05 04 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC8 00 --set8 FFFFC9 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1A --set8 FFFC05 04 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC8 00 --set8 FFFFC9 02
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1A --set8 FFFC05 08 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC8 00 --set8 FFFFC9 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1A --set8 FFFC05 08 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC8 00 --set8 FFFFC9 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1A --set8 FFFC05 08 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC8 00 --set8 FFFFC9 02
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1A --set8 FFFC05 0C --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC8 00 --set8 FFFFC9 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1A --set8 FFFC05 40 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC8 00 --set8 FFFFC9 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1A --set8 FFFC05 10 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC8 00 --set8 FFFFC9 02
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1A --set8 FFFC05 20 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC8 00 --set8 FFFFC9 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1A --set8 FFFC05 48 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC8 00 --set8 FFFFC9 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1A --set8 FFFC05 F2 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC8 00 --set8 FFFFC9 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1E --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFFCA 00 --set8 FFFFCB 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1E --set8 FFFC05 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFFCA 00 --set8 FFFFCB 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1E --set8 FFFC05 02 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFFCA 00 --set8 FFFFCB 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1E --set8 FFFC05 04 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFFCA 00 --set8 FFFFCB 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1E --set8 FFFC05 04 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFFCA 00 --set8 FFFFCB 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1E --set8 FFFC05 04 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFFCA 00 --set8 FFFFCB 03
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1E --set8 FFFC05 08 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFFCA 00 --set8 FFFFCB 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1E --set8 FFFC05 08 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFFCA 00 --set8 FFFFCB 02
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1E --set8 FFFC05 08 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFFCA 00 --set8 FFFFCB 03
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1E --set8 FFFC05 0C --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFFCA 00 --set8 FFFFCB 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1E --set8 FFFC05 40 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFFCA 00 --set8 FFFFCB 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1E --set8 FFFC05 10 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFFCA 00 --set8 FFFFCB 03
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1E --set8 FFFC05 20 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFFCA 00 --set8 FFFFCB 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1E --set8 FFFC05 48 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFFCA 00 --set8 FFFFCB 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 1E --set8 FFFC05 F2 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFFCA 00 --set8 FFFFCB 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 22 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 22 --set8 FFFC05 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 22 --set8 FFFC05 02 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 22 --set8 FFFC05 04 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFF02 00 --set8 FFFF03 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 22 --set8 FFFC05 04 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 22 --set8 FFFC05 04 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFF02 00 --set8 FFFF03 07
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 22 --set8 FFFC05 08 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFF02 00 --set8 FFFF03 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 22 --set8 FFFC05 08 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFF02 00 --set8 FFFF03 06
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 22 --set8 FFFC05 08 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFF02 00 --set8 FFFF03 07
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 22 --set8 FFFC05 0C --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 22 --set8 FFFC05 40 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 22 --set8 FFFC05 10 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFF02 00 --set8 FFFF03 07
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 22 --set8 FFFC05 20 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFF02 00 --set8 FFFF03 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 22 --set8 FFFC05 48 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 22 --set8 FFFC05 F2 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 01 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 10 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 10 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 10 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 47
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 10 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 48
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 20 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 20 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 20 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 47
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 20 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 48
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 40 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 40 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 01
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 40 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 47
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFC05 40 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00 --set8 FFFFC4 00 --set8 FFFFC5 48
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 26 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 26 --set8 FFFC05 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 26 --set8 FFFC05 02 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 26 --set8 FFFC05 04 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 26 --set8 FFFC05 10 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 26 --set8 FFFC05 20 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 26 --set8 FFFC05 40 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA7B 00
 * @mutant s/>= 0x10u \&\&/>= 0x12u \&\&/
 * @mutant s/>= 0x10u \&\&/>= 0x0Eu \&\&/
 * @mutant s/STEP) < 0x28u/STEP) <= 0x28u/
 * @mutant s/STEP) < 0x28u/STEP) < 0x26u/
 * @mutant s/PRESSED) \& 0x80u) != 0u) {/PRESSED) \& 0xC0u) != 0u) {/
 * @mutant s/^        sor1_w16(STEP, 0x28u);/        sor1_w16(STEP, 0x26u);/
 * @mutant s/STEP) + 2u/STEP) + 4u/
 * @mutant s/choice < 2u/choice < 1u/
 * @mutant s/0x00117Au + choice/0x00117Au/
 * @mutant s/MODE, 0x0020u/MODE, 0x0010u/
 * @mutant s/== 0x78u/== 0xF8u/
 * @mutant s/ALL_OPTIONS, 1u/ALL_OPTIONS, 2u/
 * @mutant s/^    sor1_vram_planes_clear();/    ;/
 * @mutant s/0xFFDA00u, 0u/0xFFDA00u, 1u/
 * @mutant s/0x0D0C0504u/0x0D0C0500u/
 * @mutant s/^    sor1_byte_maps(0x10u);/    ;/
 * @mutant s/^    sor1_options_name(0u);/    sor1_options_name(0x2000u);/
 * @mutant s/sor1_options_level(0x2000u);/sor1_options_level(0u);/
 * @mutant s/sor1_options_buttons(0x2000u);/sor1_options_buttons(0u);/
 * @mutant s/if (sor1_r8(ALL_OPTIONS) != 0u)/if (true)/
 * @mutant s/if (sor1_r8(ALL_OPTIONS) != 0u)/if (false)/
 * @mutant s/sor1_options_lives(0x2000u);/sor1_options_lives(0u);/
 * @mutant s/sor1_options_stage(0x2000u);/sor1_options_stage(0u);/
 * @mutant s/0x0F0Eu/0x0F00u/
 * @mutant s/^    show(0u);$/    show(0x2000u);/
 * @mutant s/^        show(0x2000u);/        show(0u);/
 * @mutant s/value >= last/value > last/
 * @mutant s/pressed \& 8u/pressed \& 4u/
 * @mutant s/(value - 1u) < 0/(value - 1u) <= 0/
 * @mutant s/PRESSED) \& 0x0Cu/PRESSED) \& 0x08u/
 * @mutant s/0xE1u);$/0xE2u);/
 * @mutant s/0xBAu/0xB9u/
 * @mutant s/(sor1_r8(PRESSED) \& 0xF0u) == 0u/(sor1_r8(PRESSED) \& 0x70u) == 0u/
 * @mutant s/(sor1_r8(PRESSED) \& 0xF0u) == 0u/(sor1_r8(PRESSED) \& 0xE0u) == 0u/
 * @mutant s/^            sor1_title_choice();/            ;/
 * @mutant s/^            sor1_menu_cursor();/            ;/
 * @mutant s/^        sor1_menu_cursor();/        ;/
 * @mutant s/0xFFFB0Cu, 0x40u/0xFFFB0Cu, 0x41u/
 * @mutant s/case 0x28u:/case 0x2Eu:/
 * @mutant s/case 0x2Au:/case 0x2Eu:/
 * @mutant s/sor1_fade_out() == 0u/sor1_fade_out() != 0u/
 * @mutant s/sor1_fade_in_all() == 0u/sor1_fade_in_all() != 0u/
 * @mutant s/0x072684u/0x07267Cu/
 * @mutant s/line_reached(5u, sor1_options_name)/line_reached(6u, sor1_options_name)/
 * @mutant s/line_reached(6u, sor1_options_level)/line_reached(5u, sor1_options_level)/
 * @mutant s/line_reached(7u, sor1_options_buttons)/line_reached(8u, sor1_options_buttons)/
 * @mutant s/line_reached(8u, sor1_options_lives)/line_reached(7u, sor1_options_lives)/
 * @mutant s/line_reached(9u, sor1_options_stage)/line_reached(8u, sor1_options_stage)/
 * @mutant s/0x48u, 0x0Bu/0x47u, 0x0Bu/
 * @mutant s/0x48u, 0x0Bu/0x48u, 0x0Cu/
 * @mutant s/3u, 0x0Cu/2u, 0x0Cu/
 * @mutant s/3u, 0x0Cu/3u, 0x0Bu/
 * @mutant s/2u, 0x0Du/3u, 0x0Du/
 * @mutant s/2u, 0x0Du/2u, 0x0Cu/
 * @mutant s/3u, 0x0Eu/2u, 0x0Eu/
 * @mutant s/3u, 0x0Eu/3u, 0x0Du/
 * @mutant s/7u, 0x0Fu/6u, 0x0Fu/
 * @mutant s/7u, 0x0Fu/7u, 0x0Eu/
 * @mutant s/pressed \& 0xF0u) != 0u/pressed \& 0xE0u) != 0u/
 * @mutant s/pressed \& 0xF0u) != 0u/pressed \& 0xF1u) == 0u/
 * @mutant s/0x00128Au + sor1_r16(0xFFFFC4u)/0x00128Au/
 * @mutant s/sor1_byte_maps(0x0Au);/sor1_byte_maps(0x0Bu);/
 * @mutant s/^            sor1_byte_maps(0x10u);/            sor1_byte_maps(0x0Fu);/
 * @mutant s/(sor1_r8(PRESSED) \& 0xF0u) != 0u) {/(sor1_r8(PRESSED) \& 0xE0u) != 0u) {/
 * @mutant s/(sor1_r8(PRESSED) \& 0xF0u) != 0u) {/(sor1_r8(PRESSED) \& 0xF4u) != 0u) {/
 * @mutant s/MODE, 0x0010u/MODE, 0x0014u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_menu_step();
    return true;
}

SOR1_PARITY_ENTRY(0x00108Eu, call, "sor1_menu_step", 0u)
