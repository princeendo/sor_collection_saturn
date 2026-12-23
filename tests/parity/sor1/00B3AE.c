/*
 * $00B3AE sor1_boss_57_step: the boss A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 6C 00 --set8 30 00 --set8 40 00 --set8 5D 00 --set8 18 00 --set8 19 60 --set8 1A 12 --set8 1B 34
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 6C 00 --set8 30 00 --set8 40 01 --set8 5D 01 --set8 18 00 --set8 19 60 --set8 1A 12 --set8 1B 34
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 68 01
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 68 02
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB810 01 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 FF --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 68 01
 * @sweep FFB810 -178 -174 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 10 --set8 9 00 --set8 5D 01 --set8 74 00 --set8 28 01 --set8 29 00
 * @sweep FFB810 174 178 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 10 --set8 9 00 --set8 5D 01 --set8 74 00 --set8 28 01 --set8 29 00
 * @sweep FFB814 0 112 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 00 --set8 FFB810 02 --set8 FFB811 30 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 9 00 --set8 5D 00 --set8 74 00 --set8 28 01 --set8 29 00
 * @sweep FFB814 0 112 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 00 --set8 FFB810 02 --set8 FFB811 30 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 70 --set8 9 00 --set8 5D 00 --set8 74 00 --set8 28 01 --set8 29 00
 * @sweep FFB810 -178 -174 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 10 --set8 9 02 --set8 5D 02 --set8 74 00 --set8 28 01 --set8 29 00
 * @sweep FFB810 174 178 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 10 --set8 9 02 --set8 5D 02 --set8 74 00 --set8 28 01 --set8 29 00
 * @sweep FFB814 0 112 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 00 --set8 FFB810 01 --set8 FFB811 D0 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 9 02 --set8 5D 00 --set8 74 00 --set8 28 01 --set8 29 00
 * @sweep FFB814 0 112 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 00 --set8 FFB810 01 --set8 FFB811 D0 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 70 --set8 9 02 --set8 5D 00 --set8 74 00 --set8 28 01 --set8 29 00
 * @sweep 28 78 82 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 9 00 --set8 28 00 --set8 29 00
 * @sweep 28 494 498 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 9 00 --set8 28 00 --set8 29 00
 * @sweep 28 -2 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 9 00 --set8 28 00 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 68 01 --set8 9 00 --set8 28 01 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB810 01 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 68 01 --set8 9 02 --set8 28 01 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 68 02 --set8 9 00 --set8 28 01 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB810 01 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 68 02 --set8 9 02 --set8 28 01 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 68 01 --set8 9 00 --set8 28 01 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB810 01 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 68 01 --set8 9 02 --set8 28 01 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 68 02 --set8 9 00 --set8 28 01 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB810 01 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 68 02 --set8 9 02 --set8 28 01 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 68 01 --set8 9 00 --set8 28 01 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB810 01 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 68 01 --set8 9 02 --set8 28 01 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 68 02 --set8 9 00 --set8 28 01 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB810 01 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 68 02 --set8 9 02 --set8 28 01 --set8 29 00
 * @sweep FFB810 -96 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 70 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 68 01 --set8 9 00 --set8 28 01 --set8 29 00
 * @sweep FFB810 0 96 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 70 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 68 01 --set8 9 00 --set8 28 01 --set8 29 00
 * @sweep FFB814 0 112 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 00 --set8 FFB810 02 --set8 FFB811 01 --set8 6C 00 --set8 30 02 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 68 01 --set8 9 02 --set8 28 01 --set8 29 00
 * @sweep FFB814 0 112 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 00 --set8 FFB810 02 --set8 FFB811 12 --set8 6C 00 --set8 30 02 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 68 01 --set8 9 02 --set8 28 01 --set8 29 00
 * @sweep FFB814 0 112 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 00 --set8 FFB810 02 --set8 FFB811 30 --set8 6C 00 --set8 30 02 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 70 --set8 68 01 --set8 9 02 --set8 28 01 --set8 29 00
 * @sweep FFB814 0 112 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 00 --set8 FFB810 04 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 68 01 --set8 9 02 --set8 28 01 --set8 29 00
 * @sweep FFB810 -82 -78 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 03 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 9 00 --set8 28 01 --set8 29 00 --set8 1C 00 --set8 1D 01 --set8 1E 23 --set8 1F 45 --set8 20 FF --set8 21 FE --set8 22 12 --set8 23 34
 * @sweep FFB810 78 82 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 03 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 9 00 --set8 28 01 --set8 29 00 --set8 1C 00 --set8 1D 01 --set8 1E 23 --set8 1F 45 --set8 20 FF --set8 21 FE --set8 22 12 --set8 23 34
 * @sweep FFB810 -82 -78 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 03 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 9 02 --set8 28 01 --set8 29 00 --set8 1C 00 --set8 1D 01 --set8 1E 23 --set8 1F 45 --set8 20 FF --set8 21 FE --set8 22 12 --set8 23 34
 * @sweep FFB810 78 82 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 03 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 9 02 --set8 28 01 --set8 29 00 --set8 1C 00 --set8 1D 01 --set8 1E 23 --set8 1F 45 --set8 20 FF --set8 21 FE --set8 22 12 --set8 23 34
 * @sweep FFB814 6 10 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 00 --set8 FFB810 02 --set8 FFB811 30 --set8 6C 00 --set8 30 02 --set8 67 03 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 1C 00 --set8 1D 05 --set8 1E E0 --set8 1F 00 --set8 20 FF --set8 21 FA --set8 22 20 --set8 23 00
 * @sweep FFB814 6 10 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 00 --set8 FFB810 02 --set8 FFB811 30 --set8 6C 00 --set8 30 02 --set8 67 03 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 1C 00 --set8 1D 05 --set8 1E E0 --set8 1F 01 --set8 20 FF --set8 21 FA --set8 22 1F --set8 23 FF
 * @sweep FFB814 6 10 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 00 --set8 FFB810 02 --set8 FFB811 30 --set8 6C 00 --set8 30 02 --set8 67 03 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 1C 00 --set8 1D 00 --set8 1E 00 --set8 1F 00 --set8 20 80 --set8 21 00 --set8 22 00 --set8 23 00
 * @sweep FFB814 6 10 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 00 --set8 FFB810 02 --set8 FFB811 30 --set8 6C 00 --set8 30 02 --set8 67 03 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 1C FF --set8 1D FA --set8 1E 00 --set8 1F 00 --set8 20 00 --set8 21 05 --set8 22 DF --set8 23 FF
 * @sweep 28 78 82 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 04 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 79 02 --set8 28 00 --set8 29 00 --set8 8 00 --set8 9 06
 * @sweep 28 494 498 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 04 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 79 02 --set8 28 00 --set8 29 00 --set8 8 00 --set8 9 04
 * @sweep 28 -2 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 04 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 79 02 --set8 28 00 --set8 29 00 --set8 8 00 --set8 9 06
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 04 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 79 01 --set8 28 01 --set8 29 00 --set8 8 00 --set8 9 04
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 68 02 --set8 5D 01 --set8 78 00 --set8 4B 00 --set8 FFFF18 03 --set8 FFB8FC 01
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 68 02 --set8 5D 01 --set8 78 00 --set8 4B 01 --set8 FFFF18 03 --set8 FFB8FC 01
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 6C 00 --set8 30 09 --set8 62 02 --set8 66 00 --set8 68 55 --set8 67 66 --set8 9 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 6C 00 --set8 30 03 --set8 62 05 --set8 63 00 --set8 66 00 --set8 32 00 --set8 33 01 --set8 18 00 --set8 19 60 --set8 4C 00 --set8 4D 60
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFA1A 01 --set8 FFFA1B 00 --set8 FFFA1C 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA53 00 --set8 1 00 --set8 30 00 --set8 32 00 --set8 33 10 --set8 56 00 --set8 66 01 --set8 67 02 --set8 68 03 --set8 6A 04 --set8 6C 00 --set8 54 00 --set8 55 00 --set8 70 12 --set8 71 34 --set8 76 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFA1A 01 --set8 FFFA1B 00 --set8 FFFA1C 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA53 00 --set8 1 00 --set8 30 09 --set8 32 00 --set8 33 10 --set8 56 00 --set8 66 01 --set8 67 02 --set8 68 03 --set8 6A 04 --set8 6C 00 --set8 54 00 --set8 55 00 --set8 70 12 --set8 71 34 --set8 76 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 FF --set8 FFFF02 00 --set8 FFFF03 00 --set8 30 01 --set8 5D 00 --set8 9 00 --set8 1 00 --set8 6C 00 --set8 54 00 --set8 55 02 --set8 62 05 --set8 63 01 --set8 66 00 --set8 60 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 FF --set8 FFFF02 00 --set8 FFFF03 07 --set8 30 02 --set8 5D 01 --set8 9 00 --set8 1 00 --set8 6C 00 --set8 54 00 --set8 55 02 --set8 62 05 --set8 63 01 --set8 66 00 --set8 60 01
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 83 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 68 01 --set8 9 00 --set8 28 01 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 83 --set8 FFB810 02 --set8 FFB811 04 --set8 6C 00 --set8 30 02 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 68 01 --set8 9 00 --set8 28 01 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 83 --set8 FFB810 02 --set8 FFB811 10 --set8 6C 00 --set8 30 02 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 68 01 --set8 9 00 --set8 28 01 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 01 --set8 FFB815 83 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 68 01 --set8 9 00 --set8 28 01 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 01 --set8 FFB815 83 --set8 FFB810 02 --set8 FFB811 04 --set8 6C 00 --set8 30 02 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 68 01 --set8 9 00 --set8 28 01 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 01 --set8 FFB815 83 --set8 FFB810 02 --set8 FFB811 10 --set8 6C 00 --set8 30 02 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 68 01 --set8 9 00 --set8 28 01 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 02 --set8 FFB815 83 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 68 01 --set8 9 00 --set8 28 01 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 02 --set8 FFB815 83 --set8 FFB810 02 --set8 FFB811 04 --set8 6C 00 --set8 30 02 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 68 01 --set8 9 00 --set8 28 01 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 02 --set8 FFB815 83 --set8 FFB810 02 --set8 FFB811 10 --set8 6C 00 --set8 30 02 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 68 01 --set8 9 00 --set8 28 01 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 01 --set8 FFB815 00 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 68 01 --set8 9 00 --set8 28 01 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 01 --set8 FFB815 00 --set8 FFB810 02 --set8 FFB811 04 --set8 6C 00 --set8 30 02 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 68 01 --set8 9 00 --set8 28 01 --set8 29 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 01 --set8 FFB815 00 --set8 FFB810 02 --set8 FFB811 10 --set8 6C 00 --set8 30 02 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 68 01 --set8 9 00 --set8 28 01 --set8 29 00
 * @mutant s/ \/ frames > 0x7FFFu ? depth / \/ frames > 0x8000u ? depth /
 * @mutant s/u ? depth & 0xFFFFu : depth /u ? depth \& 0x10000u : depth /
 * @mutant /^void sor1_boss_57_step(/,/^}/s/_starts(boss) || all_throw/_starts(boss) \&\& all_throw/
 * @mutant s/   if (state >= 3u) {/   if (state > 3u) {/
 * @mutant s/ if (state >= 3u) {/ if (state >= 4u) {/
 * @mutant /^void sor1_boss_57_step(/,/^}/s/common_state(boss);//
 * @mutant s/es & 0x8000u) != 0u ? 2u /es \& 0x8000u) == 0u ? 2u /
 * @mutant s/   if (frames == 0u) fram/   if (frames != 0u) fram/
 * @mutant /^static void boss_57_state_1(/,/^}/s/boss + 0x60u) != 0u;/boss + 0x60u) == 0u;/
 * @mutant s/boss + 0x67u) != 0u) {/boss + 0x67u) == 0u) {/
 * @mutant s/0x68u, 0xFFu) != 0u) retu/0x68u, 0xFFu) == 0u) retu/
 * @mutant /^static void boss_57_state_1(/,/^}/s/boss + 0x5Du) == 2u ? 0x0/boss + 0x5Du) != 2u ? 0x0/
 * @mutant s/   if (before != faces_le/   if (before == faces_le/
 * @mutant s/t to = depth < 0x50u ? 0/t to = depth <= 0x50u ? 0/
 * @mutant /^static void boss_57_state_1(/,/^}/s/boss + 0x61u) != 0u ? 0u /boss + 0x61u) == 0u ? 0u /
 * @mutant s/oss + 0x50u) >= 0xB0u) {/oss + 0x50u) > 0xB0u) {/
 * @mutant s/0x68u, 0xFFu) != 0u) {/0x68u, 0xFFu) == 0u) {/
 * @mutant s/    if (step < 3u) {/    if (step <= 3u) {/
 * @mutant s/lse if (step < 2u) {/lse if (step <= 2u) {/
 * @mutant s/+ 0x68u, step == 0u ? 5u /+ 0x68u, step != 0u ? 5u /
 * @mutant s/xt(boss, step == 0u ? 0x2/xt(boss, step != 0u ? 0x2/
 * @mutant /^static void boss_57_state_2(/,/^}/s/boss + 0x61u) != 0u ? 0u /boss + 0x61u) == 0u ? 0u /
 * @mutant /^static void boss_57_state_2(/,/^}/s/else if (step == 3u) { /else if (step != 3u) { /
 * @mutant s/     if (left != (sor1_r8/     if (left == (sor1_r8/
 * @mutant s/oss + 0x50u) >= 0x50u) {/oss + 0x50u) > 0x50u) {/
 * @mutant /^static void boss_57_state_2(/,/^}/s/0x60u) != 0u) && sor1_r16(/0x60u) != 0u) || sor1_r16(/
 * @mutant s/oss + 0x52u) >= 8u) boss_/oss + 0x52u) > 8u) boss_/
 * @mutant s/0x79u, 0xFFu) != 0u && x /0x79u, 0xFFu) == 0u \&\& x /
 * @mutant s/) != 0u && x >= 0x50 && x/) != 0u \&\& x > 0x50 \&\& x/
 * @mutant s/ 0xFFu) != 0u && x >= 0x50/ 0xFFu) != 0u || x >= 0x50/
 * @mutant s/>= 0x50 && x < 0x1F0) {/>= 0x50 \&\& x <= 0x1F0) {/
 * @mutant s/    if (state == 0u) { /    if (state != 0u) { /
 * @mutant s/    if (state == 1u) boss/    if (state != 1u) boss/
 * @mutant s/sor1_w16(boss + 8u, offset);//
 * @mutant s/6(sor1_data(0x02EF62u + offset/6(sor1_data(0x2EF63u + offset/
 * @mutant s/sor1_w8(boss + 0x0Cu, entry\[1\]);//
 * @mutant s/000u) != 0u ? 2u : 0u), 2/000u) != 0u ? 3u : 0u), 2/
 * @mutant s/frames & 0x8000u) != 0u ?/frames \& 0x8001u) != 0u ?/
 * @mutant s/s + 2u, boxes\[0\]);/s + 2u, boxes[1]);/
 * @mutant s/s + 3u, boxes\[1\]);/s + 3u, boxes[2]);/
 * @mutant s/s + 0x10u, 0x50u - (uint3/s + 0x10u, 0x51u - (uint3/
 * @mutant s/ + 0x10u, 0x1F0u - (uint3/ + 0x10u, 0x1F1u - (uint3/
 * @mutant s/: now) + 0x2000u;/: now) + 0x2001u;/
 * @mutant s/s + 0x50u) >> 1;/s + 0x50u) >> 2;/
 * @mutant s/000u) != 0u ? 0u - next :/000u) != 0u ? 1u - next :/
 * @mutant s/if (frames == 0u) frames /if (frames == 1u) frames /
 * @mutant s/s + 0x52u) << 8;/s + 0x52u) << 9;/
 * @mutant s/0u : speed << 8;/0u : speed << 9;/
 * @mutant /^static void boss_57_state_1(/,/^}/s/s + 0x60u) != 0u;/s + 0x60u) != 1u;/
 * @mutant s/s + 0x67u) != 0u) {/s + 0x67u) != 1u) {/
 * @mutant s/8u, 0xFFu) != 0u) return;/8u, 0xFFu) != 1u) return;/
 * @mutant /^static void boss_57_state_1(/,/^}/s/sor1_w8(boss + 0x67u, 0u);//
 * @mutant s/00010000u : 0x00008000u;/00010000u : 0x8001u;/
 * @mutant s/s + 0x5Du) == 2u ? 0x0001/s + 0x5Du) == 3u ? 0x0001/
 * @mutant /^static void boss_57_state_1(/,/^}/s/sor1_boss_stop(boss);//
 * @mutant /^static void boss_57_state_1(/,/^}/s/ss + 0x68u, 0x0Au);/ss + 0x68u, 0xBu);/
 * @mutant /^static void boss_57_state_1(/,/^}/s/face(boss, 0x30u);/face(boss, 0x31u);/
 * @mutant s/ = depth < 0x50u ? 0xFFFF/ = depth < 0x51u ? 0xFFFF/
 * @mutant s/0u ? 0xFFFF8000u : depth /0u ? 0xFFFF8001u : depth /
 * @mutant s/pth < 0x60u ? 0u : 0x0000/pth < 0x60u ? 1u : 0x0000/
 * @mutant s/s + 0x61u) != 0u ? 0u - t/s + 0x61u) != 1u ? 0u - t/
 * @mutant s/x61u) != 0u ? 0u - to : t/x61u) != 0u ? 1u - to : t/
 * @mutant /^static void boss_57_state_1(/,/^}/s/boss_57_moves(boss);//
 * @mutant s/sor1_w8(boss + 0x68u, 5u);//
 * @mutant s/ ? 0x26u : 0x24u);/ ? 0x26u : 0x25u);/
 * @mutant s/, before ? 0x26u : 0x24u)/, before ? 0x27u : 0x24u)/
 * @mutant /^static void boss_57_state_2(/,/^}/s/ss + 0x68u, 0xFFu) != 0u) /ss + 0x68u, 0x100u) != 0u) /
 * @mutant /^static void boss_57_state_2(/,/^}/s/8u, 0xFFu) != 0u) {/8u, 0xFFu) != 1u) {/
 * @mutant s/se if (step < 2u) {/se if (step < 3u) {/
 * @mutant s/ step == 0u ? 5u : 0x0Au)/ step == 0u ? 6u : 0x0Au)/
 * @mutant s/= 0u ? 5u : 0x0Au);/= 0u ? 5u : 0xBu);/
 * @mutant s/ep == 0u ? 0x28u : 0x2Cu)/ep == 0u ? 0x29u : 0x2Cu)/
 * @mutant s/boss_57_next(boss, step == 0u ? 0x28u : 0x2Cu);//
 * @mutant s/ound_queue(0xB6u);/ound_queue(0xB7u);/
 * @mutant s/ft ? 0xFFFE0000u : 0x0002/ft ? 0xFFFE0001u : 0x0002/
 * @mutant s/sor1_w32(boss + 0x1Cu, left ? 0xFFFE0000u : 0x00020000u);//
 * @mutant s/sor1_w32(boss + 0x20u, sor1_r8(boss + 0x61u) != 0u ? 0u - depth : depth);//
 * @mutant s/x61u) != 0u ? 0u - depth /x61u) != 0u ? 1u - depth /
 * @mutant /^static void boss_57_state_2(/,/^}/s/e if (step == 3u) { /e if (step == 4u) { /
 * @mutant s/ 0x50u) >= 0x50u) {/ 0x50u) >= 0x51u) {/
 * @mutant s/sor1_w8(boss + 0x67u, 4u);//
 * @mutant s/sor1_w8(boss + 0x79u, 0x14u);//
 * @mutant s/s + 0x52u) >= 8u) boss_57/s + 0x52u) >= 9u) boss_57/
 * @mutant s/9u, 0xFFu) != 0u && x >= /9u, 0xFFu) != 1u \&\& x >= /
 * @mutant s/50 && x < 0x1F0) {/50 \&\& x < 0x1F1) {/
 * @mutant /^static void boss_57_state_2(/,/^}/s/sor1_w8(boss + 0x74u, 0u);//
 * @mutant /^static void boss_57_state_2(/,/^}/s/sor1_w8(boss + 0x67u, 0u);//
 * @mutant /^static void boss_57_state_2(/,/^}/s/sor1_w8(boss + 0x30u, 1u);//
 * @mutant /^void sor1_boss_57_step(/,/^}/s/sor1_w32(boss + 0x4Cu, sor1_r32(boss + 0x18u));//
 * @mutant s/boss_57_animation(boss, sor1_r16(boss + 8u) & 2u);//
 * @mutant s/enters(boss, sor1_goes_for(boss), 0x02EF62u);//
 * @mutant /^void sor1_boss_57_step(/,/^}/s/sor1_w8(boss + 0x37u, sor1_r8(boss + 0x37u) & 1u);//
 * @mutant s/ if (state == 1u) boss_57/ if (state == 2u) boss_57/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_boss_57_step(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00B3AEu, call, "sor1_boss_57_step", 0u)
