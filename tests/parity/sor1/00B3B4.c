/*
 * $00B3B4 sor1_boss_58_step: the boss A0, the D2 before it. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFFA5A 00 --set8 6C 00 --set8 30 00 --set8 40 00 --set8 78 00 --set8 5D 00 --set8 18 00 --set8 19 60 --set8 1A 12 --set8 1B 34
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFFA5A 00 --set8 6C 00 --set8 30 00 --set8 40 00 --set8 78 01 --set8 5D 00 --set8 18 00 --set8 19 60 --set8 1A 12 --set8 1B 34
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFFA5A 01 --set8 6C 00 --set8 30 00 --set8 40 00 --set8 78 01 --set8 5D 00 --set8 18 00 --set8 19 60 --set8 1A 12 --set8 1B 34
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFFA5A 00 --set8 6C 00 --set8 30 00 --set8 40 01 --set8 78 00 --set8 5D 00 --set8 18 00 --set8 19 60 --set8 1A 12 --set8 1B 34
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFFA5A 00 --set8 6C 00 --set8 30 00 --set8 40 80 --set8 78 00 --set8 5D 00 --set8 18 00 --set8 19 60 --set8 1A 12 --set8 1B 34
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFFA5A 00 --set8 6C 00 --set8 30 00 --set8 40 81 --set8 78 00 --set8 5D 00 --set8 18 00 --set8 19 60 --set8 1A 12 --set8 1B 34
 * @sweep FFB810 86 120 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 44 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 34 55 --set8 7B 00 --set8 74 00 --set8 4B 00 --set8 78 04 --set8 8 00 --set8 9 02 --set8 FFB859 00
 * @sweep FFB810 -120 -86 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 44 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 34 55 --set8 7B 00 --set8 74 00 --set8 4B 00 --set8 78 04 --set8 8 00 --set8 9 02 --set8 FFB859 00
 * @sweep FFB810 86 120 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 44 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 34 55 --set8 7B 00 --set8 74 00 --set8 4B 00 --set8 78 04 --set8 8 00 --set8 9 02 --set8 FFB859 00
 * @sweep FFB814 0 40 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 00 --set8 FFB810 02 --set8 FFB811 60 --set8 6C 00 --set8 30 01 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 00 --set8 34 55 --set8 7B 00 --set8 74 00 --set8 4B 00 --set8 FFB859 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 44 --set8 FFB810 02 --set8 FFB811 40 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 8 00 --set8 9 03 --set8 34 55 --set8 7B 00 --set8 74 00 --set8 4B 00 --set8 FFB859 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 44 --set8 FFB810 02 --set8 FFB811 40 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 8 00 --set8 9 04 --set8 34 55 --set8 7B 00 --set8 74 00 --set8 4B 00 --set8 FFB859 00
 * @sweep 78 0 3072 --step 256 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 8 00 --set8 9 03 --set8 78 00 --set8 34 55 --set8 7B 00 --set8 74 00 --set8 4B 00
 * @sweep 78 0 3072 --step 256 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 8 00 --set8 9 04 --set8 78 00 --set8 34 55 --set8 7B 00 --set8 74 00 --set8 4B 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 5D 00 --set8 34 55 --set8 7B 00 --set8 74 00 --set8 4B 01
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 5D 00 --set8 34 55 --set8 7B 02 --set8 74 00 --set8 4B 01
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 5D 00 --set8 34 55 --set8 7B 00 --set8 74 00 --set8 4B 02
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 5D 00 --set8 34 55 --set8 7B 02 --set8 74 00 --set8 4B 02
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 5D 01 --set8 34 55 --set8 7B 00 --set8 74 00 --set8 4B 01
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 5D 01 --set8 34 55 --set8 7B 02 --set8 74 00 --set8 4B 01
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 5D 01 --set8 34 55 --set8 7B 00 --set8 74 00 --set8 4B 02
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 5D 01 --set8 34 55 --set8 7B 02 --set8 74 00 --set8 4B 02
 * @sweep 78 0 1792 --step 256 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 78 00 --set8 24 FF --set8 25 F8 --set8 26 12 --set8 27 34 --set8 34 55 --set8 7B 00 --set8 74 00 --set8 4B 00 --set8 18 00 --set8 19 50 --set8 4C 00 --set8 4D 60
 * @sweep 78 0 1792 --step 256 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 01 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 78 00 --set8 24 FF --set8 25 F8 --set8 26 12 --set8 27 34 --set8 34 55 --set8 7B 00 --set8 74 00 --set8 4B 00 --set8 18 00 --set8 19 60 --set8 4C 00 --set8 4D 60
 * @sweep 78 512 1536 --step 256 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 10 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 03 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 60 --set8 78 00 --set8 7B 02 --set8 18 00 --set8 19 50 --set8 4C 00 --set8 4D 60
 * @sweep 78 512 1536 --step 256 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 10 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 60 --set8 78 00 --set8 7B 00 --set8 18 00 --set8 19 50 --set8 4C 00 --set8 4D 60
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 5D 00 --set8 7A 00 --set8 7B 02 --set8 74 00 --set8 4B 00 --set8 4C 00 --set8 4D 60 --set8 FFB859 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 5D 00 --set8 7A 00 --set8 7B 02 --set8 74 00 --set8 4B 00 --set8 4C 00 --set8 4D 60 --set8 FFB859 02
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 5D 00 --set8 7A 01 --set8 7B 02 --set8 74 00 --set8 4B 00 --set8 4C 00 --set8 4D 60 --set8 FFB859 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 5D 00 --set8 7A 01 --set8 7B 02 --set8 74 00 --set8 4B 00 --set8 4C 00 --set8 4D 60 --set8 FFB859 02
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 5D 01 --set8 7A 00 --set8 7B 02 --set8 74 00 --set8 4B 00 --set8 4C 00 --set8 4D 60 --set8 FFB859 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 5D 01 --set8 7A 00 --set8 7B 02 --set8 74 00 --set8 4B 00 --set8 4C 00 --set8 4D 60 --set8 FFB859 02
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 5D 01 --set8 7A 01 --set8 7B 02 --set8 74 00 --set8 4B 00 --set8 4C 00 --set8 4D 60 --set8 FFB859 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 5D 01 --set8 7A 01 --set8 7B 02 --set8 74 00 --set8 4B 00 --set8 4C 00 --set8 4D 60 --set8 FFB859 02
 * @sweep FFB810 -114 -60 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 7B 02 --set8 4C 00 --set8 4D 60 --set8 FFB818 00 --set8 FFB819 60 --set8 FFB809 00 --set8 FFB81C FF --set8 FFB81D FF --set8 FFB859 00
 * @sweep FFB810 60 114 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 7B 02 --set8 4C 00 --set8 4D 60 --set8 FFB818 00 --set8 FFB819 60 --set8 FFB809 00 --set8 FFB81C FF --set8 FFB81D FF --set8 FFB859 00
 * @sweep FFB810 -114 -60 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 7B 02 --set8 4C 00 --set8 4D 60 --set8 FFB818 00 --set8 FFB819 60 --set8 FFB809 00 --set8 FFB81C 00 --set8 FFB81D 00 --set8 FFB859 00
 * @sweep FFB810 60 114 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 7B 02 --set8 4C 00 --set8 4D 60 --set8 FFB818 00 --set8 FFB819 60 --set8 FFB809 00 --set8 FFB81C 00 --set8 FFB81D 00 --set8 FFB859 00
 * @sweep FFB810 -114 -60 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 7B 02 --set8 4C 00 --set8 4D 60 --set8 FFB818 00 --set8 FFB819 70 --set8 FFB809 00 --set8 FFB81C 00 --set8 FFB81D 01 --set8 FFB859 00
 * @sweep FFB810 60 114 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 7B 02 --set8 4C 00 --set8 4D 60 --set8 FFB818 00 --set8 FFB819 70 --set8 FFB809 00 --set8 FFB81C 00 --set8 FFB81D 01 --set8 FFB859 00
 * @sweep FFB810 -114 -60 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 7B 02 --set8 4C 00 --set8 4D 60 --set8 FFB818 00 --set8 FFB819 60 --set8 FFB809 02 --set8 FFB81C FF --set8 FFB81D FF --set8 FFB859 00
 * @sweep FFB810 60 114 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 7B 02 --set8 4C 00 --set8 4D 60 --set8 FFB818 00 --set8 FFB819 60 --set8 FFB809 02 --set8 FFB81C FF --set8 FFB81D FF --set8 FFB859 00
 * @sweep FFB810 -114 -60 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 7B 02 --set8 4C 00 --set8 4D 60 --set8 FFB818 00 --set8 FFB819 60 --set8 FFB809 02 --set8 FFB81C 00 --set8 FFB81D 00 --set8 FFB859 00
 * @sweep FFB810 60 114 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 7B 02 --set8 4C 00 --set8 4D 60 --set8 FFB818 00 --set8 FFB819 60 --set8 FFB809 02 --set8 FFB81C 00 --set8 FFB81D 00 --set8 FFB859 00
 * @sweep FFB810 -114 -60 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 7B 02 --set8 4C 00 --set8 4D 60 --set8 FFB818 00 --set8 FFB819 70 --set8 FFB809 02 --set8 FFB81C 00 --set8 FFB81D 01 --set8 FFB859 00
 * @sweep FFB810 60 114 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 7B 02 --set8 4C 00 --set8 4D 60 --set8 FFB818 00 --set8 FFB819 70 --set8 FFB809 02 --set8 FFB81C 00 --set8 FFB81D 01 --set8 FFB859 00
 * @sweep FFB810 -146 -142 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 7B 02 --set8 28 01 --set8 29 20 --set8 FFB859 02 --set8 FFB809 00 --set8 FFB81C 00 --set8 FFB81D 00
 * @sweep FFB810 142 146 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 7B 02 --set8 28 01 --set8 29 20 --set8 FFB859 02 --set8 FFB809 00 --set8 FFB81C 00 --set8 FFB81D 00
 * @sweep 28 127 130 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 70 --set8 6C 00 --set8 30 01 --set8 67 01 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 7B 02 --set8 28 00 --set8 29 00 --set8 FFB859 02
 * @sweep 28 446 449 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 70 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 7B 02 --set8 28 00 --set8 29 00 --set8 FFB859 02
 * @sweep 28 -2 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 02 --set8 FFB811 70 --set8 6C 00 --set8 30 01 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 7B 02 --set8 28 00 --set8 29 00 --set8 FFB859 02
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 7B 02 --set8 C 00 --set8 D 02 --set8 A 02 --set8 18 00 --set8 19 40 --set8 4C 00 --set8 4D 60
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 7B 02 --set8 C 00 --set8 D 02 --set8 A 0C --set8 18 00 --set8 19 40 --set8 4C 00 --set8 4D 60
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 7B 02 --set8 C 00 --set8 D 01 --set8 A 0C --set8 18 00 --set8 19 40 --set8 4C 00 --set8 4D 60
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 01 --set8 67 02 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 7B 02 --set8 C 00 --set8 D 02 --set8 A 03 --set8 18 00 --set8 19 40 --set8 4C 00 --set8 4D 60
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFA1A 00 --set8 FFB864 00 --set8 FFB865 00 --set8 FFB870 00 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 00 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 00 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB87C 00 --set8 FFB859 00 --set8 2 01 --set8 3 00 --set8 30 01 --set8 66 00 --set8 7B 00 --set8 67 00 --set8 18 00 --set8 19 60 --set8 4C 00 --set8 4D 60 --set8 6C 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFA1A 00 --set8 FFB864 00 --set8 FFB865 00 --set8 FFB870 00 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 00 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 00 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB87C 00 --set8 FFB859 00 --set8 2 01 --set8 3 00 --set8 30 01 --set8 66 00 --set8 7B 02 --set8 67 00 --set8 18 00 --set8 19 60 --set8 4C 00 --set8 4D 60 --set8 6C 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFA1A 00 --set8 FFB864 00 --set8 FFB865 00 --set8 FFB870 00 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 00 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 00 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB87C 00 --set8 FFB859 00 --set8 2 01 --set8 3 00 --set8 30 01 --set8 66 00 --set8 7B 02 --set8 67 03 --set8 18 00 --set8 19 60 --set8 4C 00 --set8 4D 60 --set8 6C 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFA1A 00 --set8 FFB864 00 --set8 FFB865 00 --set8 FFB870 00 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 00 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 00 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB87C 00 --set8 FFB859 00 --set8 2 01 --set8 3 00 --set8 30 01 --set8 66 00 --set8 7B 02 --set8 67 00 --set8 18 00 --set8 19 50 --set8 4C 00 --set8 4D 60 --set8 6C 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFA1A 00 --set8 FFB864 00 --set8 FFB865 00 --set8 FFB870 00 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 00 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 00 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB87C 00 --set8 FFB818 00 --set8 FFB819 60 --set8 2 01 --set8 3 00 --set8 30 01 --set8 66 00 --set8 7B 02 --set8 67 00 --set8 18 00 --set8 19 50 --set8 4C 00 --set8 4D 60 --set8 6C 00
 * @sweep 10 -1 1 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFA1A 00 --set8 FFB864 00 --set8 FFB865 00 --set8 FFB870 00 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 00 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 00 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB87C 00 --set8 FFB810 02 --set8 FFB811 00 --set8 FFB809 00 --set8 2 01 --set8 3 00 --set8 30 01 --set8 66 00 --set8 7B 02 --set8 67 00 --set8 10 02 --set8 11 00 
 * @sweep 10 -1 1 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFA1A 00 --set8 FFB864 00 --set8 FFB865 00 --set8 FFB870 00 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 00 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 00 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB87C 00 --set8 FFB810 02 --set8 FFB811 00 --set8 FFB809 02 --set8 2 01 --set8 3 00 --set8 30 01 --set8 66 00 --set8 7B 02 --set8 67 00 --set8 10 02 --set8 11 00 
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFA1A 00 --set8 FFB864 00 --set8 FFB865 00 --set8 FFB870 00 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 00 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 00 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB87C 00 --set8 2 01 --set8 3 00 --set8 30 02 --set8 66 00 --set8 7B 00 --set8 72 B8 --set8 73 00 --set8 78 00 --set8 6C 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFA1A 00 --set8 FFB864 00 --set8 FFB865 00 --set8 FFB870 00 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 00 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 00 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB87C 00 --set8 2 01 --set8 3 00 --set8 30 02 --set8 66 00 --set8 7B 02 --set8 72 B8 --set8 73 00 --set8 78 00 --set8 6C 00
 * @sweep 78 0 11520 --step 256 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB810 01 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 72 B8 --set8 73 00 --set8 7B 00 --set8 78 00 --set8 5D 00 --set8 24 00 --set8 25 01 --set8 26 00 --set8 27 00 --set8 18 00 --set8 19 50 --set8 4C 00 --set8 4D 60
 * @sweep 78 0 11520 --step 256 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 72 B8 --set8 73 00 --set8 7B 00 --set8 78 00 --set8 5D 01 --set8 24 00 --set8 25 01 --set8 26 00 --set8 27 00 --set8 18 00 --set8 19 60 --set8 4C 00 --set8 4D 60
 * @sweep 78 0 11520 --step 256 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 72 B8 --set8 73 00 --set8 7B 00 --set8 78 00 --set8 24 00 --set8 25 00 --set8 26 00 --set8 27 00 --set8 18 00 --set8 19 60 --set8 4C 00 --set8 4D 60
 * @sweep 78 0 12288 --step 256 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 72 B8 --set8 73 00 --set8 7B 02 --set8 78 00 --set8 5D 00 --set8 79 02
 * @sweep 78 0 12288 --step 256 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 72 B8 --set8 73 00 --set8 7B 02 --set8 78 00 --set8 5D 01 --set8 79 09
 * @sweep 78 0 12288 --step 256 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 72 B8 --set8 73 00 --set8 7B 02 --set8 78 00 --set8 5D 00 --set8 79 04
 * @sweep 78 0 12288 --step 256 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB810 03 --set8 FFB811 00 --set8 6C 00 --set8 30 02 --set8 67 00 --set8 66 00 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 72 B8 --set8 73 00 --set8 7B 02 --set8 78 00 --set8 5D 01 --set8 79 03
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 02 --set8 FFB891 00 --set8 FFB87C 01 --set8 FFB8FC 01 --set8 10 01 --set8 11 80 --set8 30 01 --set8 66 00 --set8 74 00 --set8 6C 00 --set8 5D 00 --set8 7B 00 --set8 67 00 --set8 40 01 --setreg D2 0
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 02 --set8 FFB891 00 --set8 FFB87C 01 --set8 FFB8FC 01 --set8 10 01 --set8 11 80 --set8 30 01 --set8 66 00 --set8 74 00 --set8 6C 00 --set8 5D 00 --set8 7B 00 --set8 67 00 --set8 40 01 --setreg D2 100
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFB810 02 --set8 FFB811 00 --set8 FFB890 01 --set8 FFB891 00 --set8 FFB87C 01 --set8 FFB8FC 01 --set8 10 01 --set8 11 80 --set8 30 01 --set8 66 00 --set8 74 00 --set8 6C 00 --set8 5D 00 --set8 7B 00 --set8 67 00 --set8 40 01 --setreg D2 1FF
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 02 --set8 FFB891 00 --set8 FFB87C 01 --set8 FFB8FC 01 --set8 10 01 --set8 11 80 --set8 30 01 --set8 66 00 --set8 74 00 --set8 6C 00 --set8 5D 00 --set8 7B 00 --set8 67 00 --set8 40 01 --setreg D2 8000
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFA1A 00 --set8 FFFA53 04 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFB810 01 --set8 FFB811 70 --set8 FFB890 02 --set8 FFB891 10 --set8 FFB87C 01 --set8 FFB8FC 01 --set8 10 01 --set8 11 80 --set8 30 00 --set8 66 00 --set8 74 00 --set8 6C 00 --set8 5D 00 --set8 7B 00 --set8 67 00 --set8 40 01 --setreg D2 100
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFB810 01 --set8 FFB811 70 --set8 FFB890 02 --set8 FFB891 10 --set8 FFB87C 01 --set8 FFB8FC 01 --set8 10 01 --set8 11 80 --set8 30 00 --set8 66 00 --set8 74 00 --set8 6C 00 --set8 5D 00 --set8 7B 00 --set8 67 00 --set8 40 01 --setreg D2 100
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 6C 00 --set8 30 09 --set8 62 02 --set8 66 00 --set8 68 55 --set8 67 66 --set8 9 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 6C 00 --set8 30 03 --set8 62 05 --set8 63 00 --set8 66 00 --set8 32 00 --set8 33 01 --set8 18 00 --set8 19 60 --set8 4C 00 --set8 4D 60
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFA1A 00 --set8 FFB864 00 --set8 FFB865 00 --set8 FFB870 00 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 00 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 00 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB87C 00 --set8 FFB859 00 --set8 2 01 --set8 3 00 --set8 30 01 --set8 66 00 --set8 7B 02 --set8 67 01 --set8 18 00 --set8 19 60 --set8 4C 00 --set8 4D 60 --set8 6C 00 --set8 34 55
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFA1A 00 --set8 FFB864 00 --set8 FFB865 00 --set8 FFB870 00 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 00 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 00 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB87C 00 --set8 FFB859 00 --set8 2 01 --set8 3 00 --set8 30 01 --set8 66 00 --set8 7B 00 --set8 67 01 --set8 18 00 --set8 19 60 --set8 4C 00 --set8 4D 60 --set8 6C 00 --set8 34 55
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFB870 00 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 00 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 00 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB87C 00 --set8 FFB859 00 --set8 2 01 --set8 3 00 --set8 30 01 --set8 66 01 --set8 7B 02 --set8 67 01 --set8 18 00 --set8 19 60 --set8 4C 00 --set8 4D 60 --set8 6C 00 --set8 72 B8 --set8 73 80 --set8 64 B8 --set8 65 00 --set8 FFB87D 09
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFA1A 00 --set8 FFFA53 04 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 01 --set8 FFB891 F0 --set8 FFB87C 01 --set8 FFB8FC 01 --set8 10 01 --set8 11 80 --set8 30 00 --set8 66 00 --set8 74 00 --set8 6C 00 --set8 5D 00 --set8 7B 00 --set8 67 00 --set8 40 01 --setreg D2 100
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 01 --set8 FFB891 F0 --set8 FFB87C 01 --set8 FFB8FC 01 --set8 10 01 --set8 11 80 --set8 30 00 --set8 66 00 --set8 74 00 --set8 6C 00 --set8 5D 00 --set8 7B 00 --set8 67 00 --set8 40 01 --setreg D2 100
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFA1A 00 --set8 FFFA53 04 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFB810 01 --set8 FFB811 F0 --set8 FFB890 01 --set8 FFB891 00 --set8 FFB87C 01 --set8 FFB8FC 01 --set8 10 01 --set8 11 80 --set8 30 00 --set8 66 00 --set8 74 00 --set8 6C 00 --set8 5D 00 --set8 7B 00 --set8 67 00 --set8 40 01 --setreg D2 100
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFB810 01 --set8 FFB811 F0 --set8 FFB890 01 --set8 FFB891 00 --set8 FFB87C 01 --set8 FFB8FC 01 --set8 10 01 --set8 11 80 --set8 30 00 --set8 66 00 --set8 74 00 --set8 6C 00 --set8 5D 00 --set8 7B 00 --set8 67 00 --set8 40 01 --setreg D2 100
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 6C 00 --set8 30 03 --set8 62 05 --set8 63 01 --set8 8 00 --set8 9 08 --set8 24 FF --set8 25 FF --set8 26 00 --set8 27 00 --set8 66 00 --set8 32 00 --set8 33 01 --set8 18 00 --set8 19 60 --set8 1A 12 --set8 1B 34 --set8 4C 00 --set8 4D 60 --set8 4E 12 --set8 4F 34
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 6C 00 --set8 30 03 --set8 62 05 --set8 63 02 --set8 8 00 --set8 9 08 --set8 24 FF --set8 25 FF --set8 26 00 --set8 27 00 --set8 66 00 --set8 32 00 --set8 33 01 --set8 18 00 --set8 19 60 --set8 1A 12 --set8 1B 34 --set8 4C 00 --set8 4D 60 --set8 4E 12 --set8 4F 34
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 6C 00 --set8 30 03 --set8 62 05 --set8 63 01 --set8 8 00 --set8 9 08 --set8 24 FF --set8 25 FF --set8 26 00 --set8 27 00 --set8 66 00 --set8 32 00 --set8 33 01 --set8 18 00 --set8 19 60 --set8 1A 12 --set8 1B 34 --set8 4C 00 --set8 4D 61 --set8 4E 12 --set8 4F 34
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 01 --set8 FFFA54 00 --set8 6C 00 --set8 30 00 --set8 FFFA5A 00 --set8 40 00 --set8 78 01 --set8 5D 00 --set8 10 02 --set8 11 00 --set8 66 00 --set8 72 00 --set8 73 00 --set8 74 00 --set8 FFB830 00 --set8 FFB84B 00 --set8 FFB859 00 --set8 FFB8B0 00 --set8 FFB8CB 00 --set8 FFB8D9 02 --set8 FFB810 02 --set8 FFB811 40 --set8 FFB890 02 --set8 FFB891 10 --setreg D2 200
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 6C 00 --set8 30 02 --set8 37 FE --set8 77 55 --set8 72 B8 --set8 73 00 --set8 78 00 --set8 7B 00 --set8 66 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFB87C 01 --set8 FFFA1A 00 --set8 FFFA53 00 --set8 6C 00 --set8 30 01 --set8 FFB810 02 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 60 --set8 10 02 --set8 11 00 --set8 14 00 --set8 15 30 --set8 66 00 --set8 67 01 --set8 7B 00 --set8 4B 00 --set8 74 00 --set8 78 00 --set8 5D 00
 * @mutant /^static void boss_58_holds(/,/^}/s/sor1_w8(boss + 0x67u, 0u);//
 * @mutant s/sor1_w16(boss + 0x72u, (uint16_t)target);//
 * @mutant s/r8(0xFFFA53u) != 0u) abov/r8(0xFFFA53u) == 0u) abov/
 * @mutant s/or1_r8(0xFFFA53u) != 0u) /or1_r8(0xFFFA54u) != 0u) /
 * @mutant s/0xFFFA53u) != 0u) above =/0xFFFA53u) != 1u) above =/
 * @mutant /^void sor1_boss_58_step(/,/^}/s/common_state(boss);//
 * @mutant s/oss + 0x50u) >= 0x60u) re/oss + 0x50u) > 0x60u) re/
 * @mutant s/boss + 0x77u) == 0u || so/boss + 0x77u) != 0u || so/
 * @mutant s/ 0x77u) == 0u || sor1_r16(/ 0x77u) == 0u \&\& sor1_r16(/
 * @mutant s/= 0x90u || x <= 0x80 || x/= 0x90u || x < 0x80 || x/
 * @mutant s/oss + 0x50u) >= 0x90u || /oss + 0x50u) > 0x90u || /
 * @mutant s/boss + 0x60u) != 0u, goes/boss + 0x60u) == 0u, goes/
 * @mutant s/get + 0x1Cu) < 0;/get + 0x1Cu) <= 0;/
 * @mutant s/boss + 0x4Cu) != sor1_r16/boss + 0x4Cu) == sor1_r16/
 * @mutant s/rget + 0x18u) || x >= 0x70/rget + 0x18u) \&\& x >= 0x70/
 * @mutant s/    if (x >= 0x40u && /    if (x > 0x40u \&\& /
 * @mutant s/f (x >= 0x40u && (sor1_r16/f (x >= 0x40u || (sor1_r16/
 * @mutant s/   if (before == faces_le/   if (before != faces_le/
 * @mutant s/   if (frame > 4u) {/   if (frame >= 4u) {/
 * @mutant s/lse if (frame == 4u) {/lse if (frame != 4u) {/
 * @mutant /^static void boss_58_leap(/,/^}/s/boss + 0x61u) != 0u ? 0xF/boss + 0x61u) == 0u ? 0xF/
 * @mutant s/ehind = right != faces_le/ehind = right == faces_le/
 * @mutant s/ol right = x >= sor1_r16(/ol right = x > sor1_r16(/
 * @mutant s/boss + 0x5Du) != 0u) retu/boss + 0x5Du) == 0u) retu/
 * @mutant s/boss + 0x77u) != 0u;/boss + 0x77u) == 0u;/
 * @mutant s/ 0x7Bu) & 2u) == 0u) {/ 0x7Bu) \& 2u) != 0u) {/
 * @mutant s/6(boss + 8u) >= 4u;/6(boss + 8u) > 4u;/
 * @mutant /^static void boss_58_state_1(/,/^}/s/    if (touch == 1u) sor1/    if (touch != 1u) sor1/
 * @mutant s/!safe && step != 2u && de/!safe \&\& step == 2u \&\& de/
 * @mutant s/20u && depth >= 0x10u && /20u \&\& depth > 0x10u \&\& /
 * @mutant s/ 2u && depth < 0x20u && / 2u \&\& depth <= 0x20u \&\& /
 * @mutant s/    if (!safe && step != 2/    if (!safe || step != 2/
 * @mutant s/+ 0x78u, 1u) >= 0x0Au) {/+ 0x78u, 1u) > 0x0Au) {/
 * @mutant s/    if (touch == 1u) { /    if (touch != 1u) { /
 * @mutant s/!safe && step != 3u && on/!safe \&\& step == 3u \&\& on/
 * @mutant /^static void boss_58_state_1(/,/^}/s/boss + 0x4Cu) == sor1_r16/boss + 0x4Cu) != sor1_r16/
 * @mutant s/!safe && step != 3u && so/!safe \&\& step == 3u \&\& so/
 * @mutant s/ 0x7Au) & 1u) == 0u && bo/ 0x7Au) \& 1u) != 0u \&\& bo/
 * @mutant s/) & 1u) == 0u && boss_58_w/) \& 1u) == 0u || boss_58_w/
 * @mutant s/boss + 0x0Du) == 2u) {/boss + 0x0Du) != 2u) {/
 * @mutant s/boss + 0x0Au) == 2u) add1/boss + 0x0Au) != 2u) add1/
 * @mutant s/boss + 0x0Au) == 0x0Cu) a/boss + 0x0Au) != 0x0Cu) a/
 * @mutant s/   if ((frame == 0x16u &&/   if ((frame != 0x16u \&\&/
 * @mutant s/rame == 0x16u && how == 9u/rame == 0x16u || how == 9u/
 * @mutant s/&& how == 9u) || (frame ==/\&\& how == 9u) \&\& (frame ==/
 * @mutant s/lse if (frame == 2u) {/lse if (frame != 2u) {/
 * @mutant s/_t next = how == 2u ? 9u /_t next = how != 2u ? 9u /
 * @mutant s/ace(boss, how == 2u ? 0x3/ace(boss, how != 2u ? 0x3/
 * @mutant s/ 0x7Bu) & 2u) != 0u) {/ 0x7Bu) \& 2u) == 0u) {/
 * @mutant /^static void boss_58_state_2(/,/^}/s/    if (touch == 1u) sor1/    if (touch != 1u) sor1/
 * @mutant s/   if (frame < 0x0Au) re/   if (frame <= 0x0Au) re/
 * @mutant s/    if (frame == 0x2Au) {/    if (frame != 0x2Au) {/
 * @mutant s/lse if (frame == 0x2Cu) {/lse if (frame != 0x2Cu) {/
 * @mutant s/lse if (frame == 0x0Au) {/lse if (frame != 0x0Au) {/
 * @mutant /^static void boss_58_state_2(/,/^}/s/boss + 0x60u) != 0u ? 0u /boss + 0x60u) == 0u ? 0u /
 * @mutant s/    if (frame == 0x18u) s/    if (frame != 0x18u) s/
 * @mutant s/    if (frame == 0x14u) s/    if (frame != 0x14u) s/
 * @mutant s/boss + 0x24u) != 0u) {/boss + 0x24u) == 0u) {/
 * @mutant s/r8(0xFFFA5Au) != 0u) retu/r8(0xFFFA5Au) == 0u) retu/
 * @mutant s/boss + 0x40u) == 0u && !s/boss + 0x40u) != 0u \&\& !s/
 * @mutant s/ 0x40u) == 0u && !set_bit(/ 0x40u) == 0u || !set_bit(/
 * @mutant s/ 0x50u) >= 0x60u) return / 0x50u) >= 0x61u) return /
 * @mutant /^static bool boss_58_leaps(/,/^}/s/boss + 0x67u, 2u);/boss + 0x67u, 3u);/
 * @mutant s/s + 0x77u) == 0u || sor1_/s + 0x77u) == 1u || sor1_/
 * @mutant s/0u || x <= 0x80 || x >= 0/0u || x <= 0x81 || x >= 0/
 * @mutant s/sor1_w8(boss + 0x67u, 3u);//
 * @mutant s/et + 0x1Cu) < 0;/et + 0x1Cu) < 1;/
 * @mutant /^static bool boss_58_jumps(/,/^}/s/boss + 0x67u, 2u);/boss + 0x67u, 3u);/
 * @mutant s/24u, 0xFFF60000u);/24u, 0xFFF60001u);/
 * @mutant s/sor1_speed_60(boss, 3u);//
 * @mutant s/face(boss, 0x44u);/face(boss, 0x45u);/
 * @mutant /^static void boss_58_lands(/,/^}/s/sor1_boss_stop(boss);//
 * @mutant /^static void boss_58_lands(/,/^}/s/boss + 0x67u, 0u);/boss + 0x67u, 1u);/
 * @mutant /^static void boss_58_lands(/,/^}/s/sor1_boss_animation_face(boss, 0u);//
 * @mutant /^static void boss_58_falls(/,/^}/s/sor1_boss_move(boss);//
 * @mutant s/  if (frame > 4u) {/  if (frame > 5u) {/
 * @mutant /^static void boss_58_leap(/,/^}/s/0u ? 0xFFFF0000u : 0x0001/0u ? 0xFFFF0001u : 0x0001/
 * @mutant s/sor1_w32(boss + 0x24u, 0xFFF8C000u);//
 * @mutant /^static void boss_58_leap(/,/^}/s/ound_queue(0xA0u);/ound_queue(0xA1u);/
 * @mutant s/behind ? 2u : 3u;/behind ? 2u : 4u;/
 * @mutant /^static void boss_58_holds(/,/^}/s/boss + 0x67u, 0u);/boss + 0x67u, 1u);/
 * @mutant s/sor1_w8(boss + 0x79u, how);//
 * @mutant s/((behind ? 0x30u : 0x34u)/((behind ? 0x31u : 0x34u)/
 * @mutant s/(right ? 2u : 0u)));/(right ? 2u : 1u)));/
 * @mutant s/s + 0x77u) != 0u;/s + 0x77u) != 1u;/
 * @mutant /^static void boss_58_state_1(/,/^}/s/ if (touch == 1u) sor1_w8/ if (touch == 2u) sor1_w8/
 * @mutant s/& depth >= 0x10u && x < 0/\& depth >= 0x11u \&\& x < 0/
 * @mutant s/u, animated ? 9u : 0u);/u, animated ? 10u : 0u);/
 * @mutant /^static void boss_58_state_1(/,/^}/s/face(boss, 0x28u);/face(boss, 0x29u);/
 * @mutant /^static void boss_58_state_1(/,/^}/s/sor1_boss_animation_0(boss);//
 * @mutant s/sor1_speed_61(boss);//
 * @mutant s/boss, target, 0u);/boss, target, 1u);/
 * @mutant s/s, target, 0xF8u);/s, target, 0xF9u);/
 * @mutant s/ss + 0x7Au) & 1u) == 0u &/ss + 0x7Au) \& 2u) == 0u \&/
 * @mutant /^static void boss_58_state_1(/,/^}/s/sor1_boss_depth_close(boss);//
 * @mutant s/+ 0x0Au) == 0x0Cu) add16(b/+ 0x0Au) == 0xDu) add16(b/
 * @mutant /^static void boss_58_hold(/,/^}/s/boss + 0x78u, 1u);/boss + 0x78u, 2u);/
 * @mutant s/ (frame == 0x2Eu && how =/ (frame == 0x2Fu \&\& how =/
 * @mutant s/next = how == 2u ? 9u : 4/next = how == 3u ? 9u : 4/
 * @mutant s/sor1_w8(boss + 0x79u, next);//
 * @mutant s/sor1_boss_animation_face(boss, how == 2u ? 0x38u : 0x3Cu);//
 * @mutant /^static void boss_58_state_2(/,/^}/s/sor1_w8(boss + 0x37u, sor1_r8(boss + 0x37u) & 1u);//
 * @mutant /^static void boss_58_state_2(/,/^}/s/sor1_boss_target_safe(boss, target);//
 * @mutant /^static void boss_58_state_2(/,/^}/s/ if (touch == 1u) sor1_w8/ if (touch == 2u) sor1_w8/
 * @mutant s/if (frame < 0x0Au) return;/if (frame < 0xBu) return;/
 * @mutant /^static void boss_58_state_2(/,/^}/s/boss + 0x78u, 0u);/boss + 0x78u, 1u);/
 * @mutant s/f (frame == 0x0Au) {/f (frame == 0xBu) {/
 * @mutant s/sor1_w32(boss + 0x20u, (uint32_t)((int32_t)(sor1_r32(target + 0x14u) - sor1_r32(boss + 0x14u)) >> 4));//
 * @mutant s/x60u) != 0u ? 0u - 0x0002/x60u) != 0u ? 1u - 0x0002/
 * @mutant s/face(boss, 0x24u);/face(boss, 0x25u);/
 * @mutant s/ (frame == 0x18u) sor1_so/ (frame == 0x19u) sor1_so/
 * @mutant /^static void boss_58_state_2(/,/^}/s/sor1_w32(boss + 0x24u, sor1_r32(boss + 0x24u) + 0xC000u);//
 * @mutant /^static void boss_58_state_2(/,/^}/s/sor1_sound_queue(0xA1u);//
 * @mutant /^static void boss_58_state_2(/,/^}/s/face(boss, 0x28u);/face(boss, 0x29u);/
 * @mutant s/s + 0x40u, 0x80u);/s + 0x40u, 0x81u);/
 * @mutant s/or1_w8(0xFFFA5Au, 1u);/or1_w8(0xFFFA5Bu, 1u);/
 * @mutant /^static void boss_58_state_0(/,/^}/s/sor1_boss_enter(boss);//
 * @mutant s/sor1_w8(boss + 1u, 0x1Cu);//
 * @mutant s/s, 0x02DD70u, 0u, 0x2000u/s, 0x02DD70u, 1u, 0x2000u/
 * @mutant /^void sor1_boss_58_step(/,/^}/s/sor1_w8(boss + 0x34u, 0u);//
 * @mutant s/if (bounces != 0u) sor1_left_d2/if (bounces != 0u \&\& sor1_r32(boss + 0x4Cu) != sor1_r32(boss + 0x18u)) sor1_left_d2/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const uint8_t *boss = in->wram + (in->a[0] & 0xFFFFu);
    /* State 3 with bounces, not at its last frame: D2 is what it leaves for the next object. */
    const bool leaves = boss[0x30] == 3u && boss[0x62] != 1u && boss[0x63] != 0u;
    sor1_left_d2 = (uint16_t)in->d[2];
    sor1_boss_58_step(in->a[0], sor1_left_d2);
    return !leaves || sor1_left_d2 == (uint16_t)ref->end.d[2];
}

SOR1_PARITY_ENTRY(0x00B3B4u, call, "sor1_boss_58_step", 0u)
