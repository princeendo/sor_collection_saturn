/*
 * $018C22 sor1_front_step: the plane A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 00 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE004 11 --set8 FFE005 22 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFFA56 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 00 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE004 11 --set8 FFE005 22 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFFA56 01 --set8 FFE006 00 --set8 FFE007 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 01 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE004 11 --set8 FFE005 22 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFFA56 01 --set8 FFE006 00 --set8 FFE007 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 02 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE004 11 --set8 FFE005 22 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFE006 00 --set8 FFE007 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 01 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE004 11 --set8 FFE005 22 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFFA0D 01 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 01 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE004 11 --set8 FFE005 22 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFFA1B 01 --set8 FFE08C 01 --set8 FFE08D 02 --set8 FFE08E 03 --set8 FFE08F 04 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 03 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE004 11 --set8 FFE005 22 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFE006 00 --set8 FFE007 00 --set8 FFE00E 01 --set8 FFE00F 23 --set8 FFE012 00 --set8 FFE013 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 03 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE004 11 --set8 FFE005 22 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFFA0D 01 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 04 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE08C 06 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFD100 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 04 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE08C 06 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 03 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFD100 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 04 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE08C 06 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFD100 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 04 --set8 FFE002 05 --set8 FFE003 00 --set8 FFE08C 06 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFD100 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 04 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE08C 06 --set8 FFE08D 00 --set8 FFFA1D 01 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFD100 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 06 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE08C 06 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFD100 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 06 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE08C 06 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 03 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFD100 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 06 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE08C 06 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFD100 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 06 --set8 FFE002 05 --set8 FFE003 00 --set8 FFE08C 06 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFD100 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 06 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE08C 06 --set8 FFE08D 00 --set8 FFFA1D 01 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFD100 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 05 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE004 11 --set8 FFE005 22 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFD100 00 --set8 FFE006 00 --set8 FFE007 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 04 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE004 11 --set8 FFE005 22 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFD100 01 --set8 FFD180 00 --set8 FFD190 12 --set8 FFD191 34 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 07 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE004 11 --set8 FFE005 22 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFE00E 00 --set8 FFE00F 12 --set8 FFE0A6 01 --set8 FFE022 00 --set8 FFE023 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 07 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE004 11 --set8 FFE005 22 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFE00E 00 --set8 FFE00F 04 --set8 FFE0A6 01 --set8 FFE022 00 --set8 FFE023 00 --set8 FFE10E 00 --set8 FFE10F 02 --set8 FFE110 00 --set8 FFE111 00 --set8 FFE112 00 --set8 FFE113 02 --set8 FFE114 00 --set8 FFE115 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 07 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE004 11 --set8 FFE005 22 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFE00E 00 --set8 FFE00F 04 --set8 FFE0A6 00 --set8 FFE10E 00 --set8 FFE10F 03 --set8 FFE110 00 --set8 FFE111 00 --set8 FFE112 00 --set8 FFE113 02 --set8 FFE114 00 --set8 FFE115 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 07 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE004 11 --set8 FFE005 22 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFE00E 00 --set8 FFE00F 05 --set8 FFE0A6 01 --set8 FFE022 01 --set8 FFE023 00 --set8 FFE026 00 --set8 FFE027 00 --set8 FFE10E 00 --set8 FFE10F 02 --set8 FFE110 00 --set8 FFE111 00 --set8 FFE112 00 --set8 FFE113 02 --set8 FFE114 00 --set8 FFE115 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 07 --set8 FFE002 04 --set8 FFE003 00 --set8 FFE004 11 --set8 FFE005 22 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFE00E 00 --set8 FFE00F 08 --set8 FFE0A6 01 --set8 FFE022 01 --set8 FFE023 00 --set8 FFE026 00 --set8 FFE027 00 --set8 FFE10E 00 --set8 FFE10F 02 --set8 FFE110 00 --set8 FFE111 00 --set8 FFE112 00 --set8 FFE113 02 --set8 FFE114 00 --set8 FFE115 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 08 --set8 FFE002 07 --set8 FFE003 F8 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFD100 00 --set8 FFE094 00 --set8 FFE095 02 --set8 FFE096 11 --set8 FFE097 11 --set8 FFE0A4 22 --set8 FFE0A5 22 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 08 --set8 FFE002 07 --set8 FFE003 00 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFD100 00 --set8 FFE094 00 --set8 FFE095 02 --set8 FFE096 11 --set8 FFE097 11 --set8 FFE0A4 22 --set8 FFE0A5 22 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 08 --set8 FFE002 08 --set8 FFE003 00 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 01 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 01 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFD100 00 --set8 FFE094 00 --set8 FFE095 02 --set8 FFE096 11 --set8 FFE097 11 --set8 FFE0A4 22 --set8 FFE0A5 22 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 09 --set8 FFE002 07 --set8 FFE003 F8 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFD100 00 --set8 FFE094 00 --set8 FFE095 02 --set8 FFE096 11 --set8 FFE097 11 --set8 FFE0A4 22 --set8 FFE0A5 22 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 09 --set8 FFE002 07 --set8 FFE003 00 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFD100 00 --set8 FFE094 00 --set8 FFE095 02 --set8 FFE096 11 --set8 FFE097 11 --set8 FFE0A4 22 --set8 FFE0A5 22 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 09 --set8 FFE002 08 --set8 FFE003 00 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 01 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 01 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFD100 00 --set8 FFE094 00 --set8 FFE095 02 --set8 FFE096 11 --set8 FFE097 11 --set8 FFE0A4 22 --set8 FFE0A5 22 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 0A --set8 FFE002 07 --set8 FFE003 F8 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFD100 00 --set8 FFE094 00 --set8 FFE095 02 --set8 FFE096 11 --set8 FFE097 11 --set8 FFE0A4 22 --set8 FFE0A5 22 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 0A --set8 FFE002 07 --set8 FFE003 00 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFD100 00 --set8 FFE094 00 --set8 FFE095 02 --set8 FFE096 11 --set8 FFE097 11 --set8 FFE0A4 22 --set8 FFE0A5 22 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 0A --set8 FFE002 08 --set8 FFE003 00 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 01 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 01 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFD100 00 --set8 FFE094 00 --set8 FFE095 02 --set8 FFE096 11 --set8 FFE097 11 --set8 FFE0A4 22 --set8 FFE0A5 22 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 08 --set8 FFE002 07 --set8 FFE003 F0 --set8 FFE08C 08 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFD100 00 --set8 FFE01A 0F --set8 FFE01B FF --set8 FFE01E 00 --set8 FFE01F 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 01 --set8 FFE002 04 --set8 FFE003 00 --set8 FFFA0D 00 --set8 FFFA1B 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF18 00 --set8 FFFA44 01 --set8 FFFA45 05 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 03 --set8 FFE002 04 --set8 FFE003 00 --set8 FFFA0D 00 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFF18 00 --set8 FFFA14 01 --set8 FFFA12 05 --set8 FFFA13 05 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 04 --set8 FFE002 04 --set8 FFE003 10 --set8 FFE004 00 --set8 FFE005 00 --set8 FFE01A 0F --set8 FFE01B FF --set8 FFE01E 00 --set8 FFE01F 00 --set8 FFE08C 06 --set8 FFE08D 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFD100 00 --setreg A1 FFFFE000
 * @mutant /^void sor1_front_step(/,/^}/s/^        sor1_part_next(plane);$//
 * @mutant /^void sor1_front_step(/,/^}/s/^        sor1_camera_release(plane);$//
 * @mutant /^void sor1_front_step(/,/^}/s/^        sor1_camera_shake(plane);$//
 * @mutant /^void sor1_front_step(/,/^}/{/case 2:/,/return/s/^        sor1_camera_follow(plane);$//;}
 * @mutant /^void sor1_front_step(/,/^}/{/case 3:/,/return/s/^        sor1_camera_follow(plane);$//;}
 * @mutant s/state == 0u \&\& sor1_r8(0xFFFA56u)/sor1_r8(0xFFFA56u)/
 * @mutant s/0xFFFC0000u/0xFFFB0000u/
 * @mutant s/if (state == 0u) sor1_bands/if (state <= 1u) sor1_bands/
 * @mutant s/^        sor1_floor_shake(plane);$//
 * @mutant s/^        sor1_part_next_lift();$//
 * @mutant s/^        sor1_camera_follow_y(plane);$//
 * @mutant s/^        sor1_camera_move_y(plane);$//
 * @mutant s/plane + 0x50u, sor1_r16(plane + 2u)/plane + 0x50u, sor1_r16(plane + 6u)/
 * @mutant s/plane + 0x52u, sor1_r16(plane + 6u)/plane + 0x52u, sor1_r16(plane + 2u)/
 * @mutant s/plane + 0x54u, sor1_r16(plane + 0x0Eu)/plane + 0x54u, sor1_r16(plane + 0x12u)/
 * @mutant s/plane + 0x56u, sor1_r16(plane + 0x12u)/plane + 0x56u, sor1_r16(plane + 0x0Eu)/
 * @mutant /^void sor1_front_step(/,/^}/{/case 4:/,/return/s/0xFFF00000u/0xFFF10000u/;}
 * @mutant /^void sor1_front_step(/,/^}/{/case 5:/,/return/s/0xFFF00000u/0xFFF10000u/;}
 * @mutant /^void sor1_front_step(/,/^}/{/case 8:/,/return/s/0x00100000u/0x00110000u/;}
 * @mutant /^void sor1_front_step(/,/^}/{/case 10:/,/return/s/0x00100000u/0x00110000u/;}
 * @mutant /^void sor1_front_step(/,/^}/{/case 4:/,/return/s/make_5(plane);//;}
 * @mutant /^void sor1_front_step(/,/^}/{/case 5:/,/return/s/make_5(plane);//;}
 * @mutant s/- 0x200u);/- 0x210u);/
 * @mutant s/0xFFFA1Du) != 0u || x </0xFFFA1Du) == 0u || x </
 * @mutant s/|| x < sor1_r16/|| x <= sor1_r16/
 * @mutant s/sor1_fill128(object, 0u);/object;/
 * @mutant s/sor1_w8(object, 5u)/sor1_w8(object, 6u)/
 * @mutant s/stage == 3u ? 0x20u : 0x40u/stage == 4u ? 0x20u : 0x40u/
 * @mutant s/0x20u : 0x40u/0x20u : 0x41u/
 * @mutant s/0x5A8u - /0x5A9u - /
 * @mutant s/: 0xA8u);/: 0xA9u);/
 * @mutant s/0xFFFA1Du, 1u/0xFFFA1Du, 2u/
 * @mutant s/(x - 0x140u)/(x - 0x141u)/
 * @mutant s/0xFFC0u : x/0xFFC1u : x/
 * @mutant s/0xFFFA1Cu) != 0u ? 0x0Du/0xFFFA1Cu) == 0u ? 0x0Du/
 * @mutant s/0x0Du : 0x0Eu/0x0Du : 0x0Fu/
 * @mutant s/object + 0x10u, sor1_r16(plane + 2u)/object + 0x10u, sor1_r16(plane + 6u)/
 * @mutant /^static void scroll_end/,/^}/s/!= 0u) sor1_patterns_next(plane)/== 0u) sor1_patterns_next(plane)/
 * @mutant s/plane + 0x8Cu) > sor1_r16(plane + 2u)/plane + 0x8Cu) >= sor1_r16(plane + 2u)/
 * @mutant s/i < 16u; i += 4u) sor1_w32(plane + 0x1Au/i < 12u; i += 4u) sor1_w32(plane + 0x1Au/
 * @mutant s/plane + 0x96u + i/plane + 0x9Au + i/
 * @mutant /^static void scroll_end/,/^}/s/plane + 0x94u/plane + 0x92u/
 * @mutant s/sor1_r32(PLANE_B + 2u) - sor1_r32(PLANE_B + 6u)/sor1_r32(PLANE_B + 2u)/
 * @mutant s/sor1_r32(PLANE_B + 0x0Eu) - sor1_r32(PLANE_B + 0x12u)/sor1_r32(PLANE_B + 0x0Eu)/
 * @mutant /^void sor1_front_step(/,/^}/s/plane + 0xA6u) == 0u/plane + 0xA6u) != 0u/
 * @mutant /^void sor1_front_step(/,/^}/s/>= 8u) return/>= 4u) return/
 * @mutant /^void sor1_front_step(/,/^}/s/plane + 0xA6u, 0u/plane + 0xA6u, 2u/
 * @mutant /^void sor1_front_step(/,/^}/s/plane + 0x22u, 0u/plane + 0x22u, 1u/
 * @mutant /^void sor1_front_step(/,/^}/s/plane + 0x0Eu, 0u/plane + 0x0Eu, 1u/
 * @mutant /^void sor1_front_step(/,/^}/s/PLANE_A, 3u/PLANE_A, 4u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_front_step(in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x018C22u, call, "sor1_front_step", 0u)
