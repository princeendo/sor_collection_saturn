/*
 * $00E20A sor1_enemy_go: the enemy A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 00 --set8 000010 01 --set8 000011 10 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 00 --set8 FFFF41 01 --set8 FFFF42 00 --set8 FFFF43 01 --set8 FFFB09 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 00 --set8 000010 01 --set8 000011 11 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 12 --set8 FFFF41 34 --set8 FFFF42 56 --set8 FFFF43 78 --set8 FFFB09 01 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 00 --set8 000010 01 --set8 000011 12 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 0B --set8 FFFF41 AD --set8 FFFF42 F0 --set8 FFFF43 0D --set8 FFFB09 02 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 00 --set8 000010 01 --set8 000011 13 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 7E --set8 FFFF41 57 --set8 FFFF42 AB --set8 FFFF43 CD --set8 FFFB09 03 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 00 --set8 000010 01 --set8 000011 10 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 31 --set8 FFFF41 41 --set8 FFFF42 59 --set8 FFFF43 26 --set8 FFFB09 04 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 00 --set8 000010 01 --set8 000011 11 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 00 --set8 FFFF41 00 --set8 FFFF42 00 --set8 FFFF43 00 --set8 FFFB09 05 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 00 --set8 000010 01 --set8 000011 12 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 C0 --set8 FFFF41 DE --set8 FFFF42 12 --set8 FFFF43 34 --set8 FFFB09 06 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 00 --set8 000010 01 --set8 000011 13 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 55 --set8 FFFF41 AA --set8 FFFF42 33 --set8 FFFF43 CC --set8 FFFB09 07 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 02 --set8 000010 01 --set8 000011 10 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 00 --set8 FFFF41 01 --set8 FFFF42 00 --set8 FFFF43 01 --set8 FFFB09 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 02 --set8 000010 01 --set8 000011 11 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 12 --set8 FFFF41 34 --set8 FFFF42 56 --set8 FFFF43 78 --set8 FFFB09 01 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 02 --set8 000010 01 --set8 000011 12 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 0B --set8 FFFF41 AD --set8 FFFF42 F0 --set8 FFFF43 0D --set8 FFFB09 02 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 02 --set8 000010 01 --set8 000011 13 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 7E --set8 FFFF41 57 --set8 FFFF42 AB --set8 FFFF43 CD --set8 FFFB09 03 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 02 --set8 000010 01 --set8 000011 10 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 31 --set8 FFFF41 41 --set8 FFFF42 59 --set8 FFFF43 26 --set8 FFFB09 04 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 02 --set8 000010 01 --set8 000011 11 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 00 --set8 FFFF41 00 --set8 FFFF42 00 --set8 FFFF43 00 --set8 FFFB09 05 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 02 --set8 000010 01 --set8 000011 12 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 C0 --set8 FFFF41 DE --set8 FFFF42 12 --set8 FFFF43 34 --set8 FFFB09 06 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 02 --set8 000010 01 --set8 000011 13 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 55 --set8 FFFF41 AA --set8 FFFF42 33 --set8 FFFF43 CC --set8 FFFB09 07 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 00 --set8 000010 01 --set8 000011 10 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 00 --set8 FFFF41 01 --set8 FFFF42 00 --set8 FFFF43 01 --set8 FFFB09 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 00 --set8 000010 01 --set8 000011 11 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 12 --set8 FFFF41 34 --set8 FFFF42 56 --set8 FFFF43 78 --set8 FFFB09 01 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 00 --set8 000010 01 --set8 000011 12 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 0B --set8 FFFF41 AD --set8 FFFF42 F0 --set8 FFFF43 0D --set8 FFFB09 02 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 00 --set8 000010 01 --set8 000011 13 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 7E --set8 FFFF41 57 --set8 FFFF42 AB --set8 FFFF43 CD --set8 FFFB09 03 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 00 --set8 000010 01 --set8 000011 10 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 31 --set8 FFFF41 41 --set8 FFFF42 59 --set8 FFFF43 26 --set8 FFFB09 04 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 00 --set8 000010 01 --set8 000011 11 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 00 --set8 FFFF41 00 --set8 FFFF42 00 --set8 FFFF43 00 --set8 FFFB09 05 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 00 --set8 000010 01 --set8 000011 12 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 C0 --set8 FFFF41 DE --set8 FFFF42 12 --set8 FFFF43 34 --set8 FFFB09 06 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 00 --set8 000010 01 --set8 000011 13 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 55 --set8 FFFF41 AA --set8 FFFF42 33 --set8 FFFF43 CC --set8 FFFB09 07 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 02 --set8 000010 01 --set8 000011 10 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 00 --set8 FFFF41 01 --set8 FFFF42 00 --set8 FFFF43 01 --set8 FFFB09 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 02 --set8 000010 01 --set8 000011 11 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 12 --set8 FFFF41 34 --set8 FFFF42 56 --set8 FFFF43 78 --set8 FFFB09 01 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 02 --set8 000010 01 --set8 000011 12 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 0B --set8 FFFF41 AD --set8 FFFF42 F0 --set8 FFFF43 0D --set8 FFFB09 02 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 02 --set8 000010 01 --set8 000011 13 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 7E --set8 FFFF41 57 --set8 FFFF42 AB --set8 FFFF43 CD --set8 FFFB09 03 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 02 --set8 000010 01 --set8 000011 10 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 31 --set8 FFFF41 41 --set8 FFFF42 59 --set8 FFFF43 26 --set8 FFFB09 04 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 02 --set8 000010 01 --set8 000011 11 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 00 --set8 FFFF41 00 --set8 FFFF42 00 --set8 FFFF43 00 --set8 FFFB09 05 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 02 --set8 000010 01 --set8 000011 12 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 C0 --set8 FFFF41 DE --set8 FFFF42 12 --set8 FFFF43 34 --set8 FFFB09 06 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 02 --set8 000010 01 --set8 000011 13 --set8 000014 00 --set8 000015 30 --set8 000001 00 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB800 01 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 55 --set8 FFFF41 AA --set8 FFFF42 33 --set8 FFFF43 CC --set8 FFFB09 07 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 09 --set8 00000A 01 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 00
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 09 --set8 00000A 01 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 01
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 09 --set8 00000A 01 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 02
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 09 --set8 00000A 01 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 03
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 09 --set8 00000A 01 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 04
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 09 --set8 00000A 01 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 05
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 09 --set8 00000A 01 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 06
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 09 --set8 00000A 01 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 07
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 09 --set8 00000A 01 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 00
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 09 --set8 00000A 01 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 01
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 09 --set8 00000A 01 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 02
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 09 --set8 00000A 01 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 03
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 09 --set8 00000A 01 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 04
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 09 --set8 00000A 01 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 05
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 09 --set8 00000A 01 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 06
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 09 --set8 00000A 01 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 07
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 01 --set8 00000A 01 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 03
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 01 --set8 00000A 00 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 03
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 01 --set8 00000A 02 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 03
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 09 --set8 00000A 02 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 03
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 09 --set8 00000A 00 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 03
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 F7 --set8 00000A 01 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 03
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 01 --set8 00000A 01 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 03
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 01 --set8 00000A 00 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 03
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 01 --set8 00000A 02 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 03
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 09 --set8 00000A 02 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 03
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 09 --set8 00000A 00 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 03
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 F7 --set8 00000A 01 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFFB09 03
 * @sweep FFFF00 0 0 --set8 000000 20 --set8 000031 09 --set8 00000A 01 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFFB09 03
 * @sweep FFFF00 0 0 --set8 000000 27 --set8 000031 09 --set8 00000A 01 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFFB09 03
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000002 00 --set8 000003 01 --set8 000028 01 --set8 000029 00 --set8 000032 00 --set8 000033 20 --set8 000000 20 --set8 000031 09 --set8 00000A 01 --set8 000042 B8 --set8 000043 00 --set8 FFFB22 00 --set8 FFFB23 01 --set8 FFFB24 B9 --set8 FFFB25 00 --set8 FFFF18 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --set8 FFB900 20
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000002 00 --set8 000003 01 --set8 000028 01 --set8 000029 00 --set8 000032 00 --set8 000033 20 --set8 000000 27 --set8 000031 09 --set8 00000A 01 --set8 000042 B8 --set8 000043 00 --set8 FFFB22 00 --set8 FFFB23 01 --set8 FFFB24 B9 --set8 FFFB25 00 --set8 FFFF18 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --set8 FFB900 20
 * @sweep FFFF00 0 0 --set8 FFB97F 00 --set8 FFB980 20 --set8 FFB981 08 --set8 FFB988 00 --set8 FFB989 04 --set8 FFB9B1 00 --set8 FFB990 01 --set8 FFB991 10 --set8 FFB994 00 --set8 FFB995 30 --set8 FFB9C2 B8 --set8 FFB9C3 00 --set8 FFB800 01 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFFF40 00 --set8 FFFF41 01 --set8 FFFF42 00 --set8 FFFF43 01 --set8 FFFB09 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB814 00 --set8 FFB815 30 --setreg A0 FFFFB980
 * @mutant s/y) == 0x/y) != 0x/
 * @mutant s/(sor1_enemy_hit(enemy, &kind) < 0) return;/(sor1_enemy_hit(enemy, \&kind) <= 0) return;/
 * @mutant s/wn && so/wn || so/
 * @mutant s/u) != 1u/u) == 1u/
 * @mutant s/& 8u) != 0u) {/\& 8u) == 0u) {/
 * @mutant s/== 0x27u;/== 0x28u;/
 * @mutant s/    if (once(enemy, 1u)) {/    if (once(enemy, 2u)) {/
 * @mutant s/        sor1_w8(enemy + 1u, sor1_r8(enemy + 1u) | 4u);/        sor1_w8(enemy + 1u, sor1_r8(enemy + 1u) | 5u);/
 * @mutant s/   (void)sor1_animation_face(enemy, 0u);/   (void)sor1_animation_face(enemy, 1u);/
 * @mutant s/u, 1u);/u, 2u);/
 * @mutant s/Fu) \* 2u;/Fu) * 3u;/
 * @mutant s/ ? 0x0102F2u : / ? 0x102F3u : /
 * @mutant s/ : 0x01033Au) +/ : 0x1033Bu) +/
 * @mutant s/ & 7u), / \& 8u), /
 * @mutant s/ta(0x01031Au + /ta(0x1031Bu + /
 * @mutant s/ ? 0x0102FAu : / ? 0x102FBu : /
 * @mutant s/ : 0x010342u) +/ : 0x10343u) +/
 * @mutant s/0u) & 3u) \* 4u/0u) \& 4u) * 4u/
 * @mutant s/0u) & 3u) \* 4u, 4u);/0u) \& 3u) * 5u, 4u);/
 * @mutant s/!= 1u) {/!= 2u) {/
 * @mutant s/ & 8u) !/ \& 9u) !/
 * @mutant s/!= 0u) {/!= 1u) {/
 * @mutant s/ ? 0x01030Au : / ? 0x1030Bu : /
 * @mutant s/ : 0x010352u) +/ : 0x10353u) +/
 * @mutant s/9u) & 7u) \* 2u/9u) \& 8u) * 2u/
 * @mutant s/7u) \* 2u;/7u) * 3u;/
 * @mutant s/        sor1_w8(enemy + 1u, sor1_r8(enemy + 1u) | 4u);/        sor1_w8(enemy - 1u, sor1_r8(enemy + 1u) | 4u);/
 * @mutant s/        sor1_w8(enemy + 1u, sor1_r8(enemy + 1u) | 4u);/        sor1_w8(enemy + 1u, sor1_r8(enemy - 1u) | 4u);/
 * @mutant s/Au) + (so/Au) - (so/
 * @mutant s/1Au + by,/1Au - by,/
 * @mutant s/0u) + (ui/0u) - (ui/
 * @mutant s/2u) + (ui/2u) - (ui/
 * @mutant s/0342u) + (sor1_/0342u) - (sor1_/
 * @mutant s/        sor1_w16(enemy + 0x0Cu, sor1_be16(pace + 2));/        sor1_w16(enemy + 0x0Cu, sor1_be16(pace - 2));/
 * @mutant s/0352u) + (sor1_/0352u) - (sor1_/
 * @mutant s/^        (void)sor1_animation_face(enemy, 0u);$//
 * @mutant s/^        sor1_w8(enemy + 0x0Au, 1u);$//
 * @mutant s/^        sor1_w8(enemy + 0x50u, sor1_data((own ? 0x0102F2u : 0x01033Au) + (sor1_r8(0xFFFB09u) & 7u), 1u)\[0\]);$//
 * @mutant s/^        sor1_place_by_target(enemy, &x);$//
 * @mutant s/^        sor1_w16(enemy + 0x60u, (uint16_t)(sor1_r16(enemy + 0x60u) + (uint32_t)(int32_t)(int8_t)off\[0\]));$//
 * @mutant s/^        sor1_w16(enemy + 0x62u, (uint16_t)(sor1_r16(enemy + 0x62u) + (uint32_t)(int32_t)(int8_t)off\[1\]));$//
 * @mutant s/^        sor1_w16(enemy + 0x64u, sor1_be16(pace));$//
 * @mutant s/^        (void)sor1_go_to_place(enemy);$//
 * @mutant s/^        sor1_w16(enemy + 0x30u, sor1_be16(sor1_data(next, 2u)));$//
 * @mutant s/        sor1_w8(enemy + 1u, sor1_r8(enemy + 1u) | 4u);/        sor1_w8(enemy + 3u, sor1_r8(enemy + 1u) | 4u);/
 * @mutant s/        sor1_w8(enemy + 1u, sor1_r8(enemy + 1u) | 4u);/        sor1_w8(enemy + 1u, sor1_r8(enemy + 3u) | 4u);/
 * @mutant s/ + 0x0Au, 1/ + 0xCu, 1/
 * @mutant s/or1_w8(enemy + 0x50u, sor1_data((ow/or1_w8(enemy + 0x52u, sor1_data((ow/
 * @mutant s/(sor1_r8(0xFFFB09u) & 7u), /(sor1_r8(0xFFFB0Bu) \& 7u), /
 * @mutant s/ + 0x60u, (/ + 0x62u, (/
 * @mutant s/ + 0x60u) +/ + 0x62u) +/
 * @mutant s/ + 0x62u, (/ + 0x64u, (/
 * @mutant s/ + 0x62u) +/ + 0x64u) +/
 * @mutant s/ + 0x10u) &/ + 0x12u) \&/
 * @mutant s/ + 0x64u, s/ + 0x66u, s/
 * @mutant s/        sor1_w16(enemy + 0x0Cu, sor1_be16(pace + 2));/        sor1_w16(enemy + 0xEu, sor1_be16(pace + 2));/
 * @mutant s/ + 0x0Au) !/ + 0xCu) !/
 * @mutant s/emy + 0x31u) & 8u/emy + 0x33u) \& 8u/
 * @mutant s/ + (sor1_r8(0xFFFB09u) & 7u) \* 2u/ + (sor1_r8(0xFFFB0Bu) \& 7u) * 2u/
 * @mutant s/ + 0x30u, s/ + 0x32u, s/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_enemy_go(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00E20Au, call, "sor1_enemy_go", 0u)
