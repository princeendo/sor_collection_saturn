/*
 * $012576 sor1_boxes_send: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFDE0E 00 --set8 FFDE02 00 --set8 FFDE03 00 --set8 FFFF44 00 --set8 FFDE60 00 --set8 FFDE61 00 --set8 FFDE62 00 --set8 FFDE63 00 --set8 FFDEA0 00 --set8 FFDEA1 00 --set8 FFDEA2 00 --set8 FFDEA3 00 --set8 FF8000 41 --set8 FF8001 00 --set8 FF8002 00 --set8 FF8003 03 --set8 FF8004 00 --set8 FF8005 01 --set8 FF8006 00 --set8 FF8007 01 --set8 FF8008 11 --set8 FF8009 11 --set8 FF800A 22 --set8 FF800B 22 --set8 FF800C 33 --set8 FF800D 33 --set8 FF800E 44 --set8 FF800F 44
 * @sweep FFFF00 0 0 --set8 FFDE0E 01 --set8 FFDE02 00 --set8 FFDE03 00 --set8 FFFF44 00 --set8 FFDE60 00 --set8 FFDE61 00 --set8 FFDE62 00 --set8 FFDE63 00 --set8 FFDEA0 00 --set8 FFDEA1 00 --set8 FFDEA2 00 --set8 FFDEA3 00 --set8 FF8000 41 --set8 FF8001 00 --set8 FF8002 00 --set8 FF8003 03 --set8 FF8004 00 --set8 FF8005 01 --set8 FF8006 00 --set8 FF8007 01 --set8 FF8008 11 --set8 FF8009 11 --set8 FF800A 22 --set8 FF800B 22 --set8 FF800C 33 --set8 FF800D 33 --set8 FF800E 44 --set8 FF800F 44
 * @sweep FFFF00 0 0 --set8 FFDE0E 01 --set8 FFDE02 00 --set8 FFDE03 00 --set8 FFFF44 80 --set8 FFDE60 00 --set8 FFDE61 00 --set8 FFDE62 00 --set8 FFDE63 00 --set8 FFDEA0 00 --set8 FFDEA1 00 --set8 FFDEA2 00 --set8 FFDEA3 00 --set8 FF8000 41 --set8 FF8001 00 --set8 FF8002 00 --set8 FF8003 03 --set8 FF8004 00 --set8 FF8005 01 --set8 FF8006 00 --set8 FF8007 01 --set8 FF8008 11 --set8 FF8009 11 --set8 FF800A 22 --set8 FF800B 22 --set8 FF800C 33 --set8 FF800D 33 --set8 FF800E 44 --set8 FF800F 44
 * @sweep FFFF00 0 0 --set8 FFDE0E 02 --set8 FFDE02 00 --set8 FFDE03 00 --set8 FFFF44 00 --set8 FFDE60 00 --set8 FFDE61 00 --set8 FFDE62 00 --set8 FFDE63 00 --set8 FFDEA0 00 --set8 FFDEA1 00 --set8 FFDEA2 00 --set8 FFDEA3 00 --set8 FF8000 41 --set8 FF8001 00 --set8 FF8002 00 --set8 FF8003 03 --set8 FF8004 00 --set8 FF8005 01 --set8 FF8006 00 --set8 FF8007 01 --set8 FF8008 11 --set8 FF8009 11 --set8 FF800A 22 --set8 FF800B 22 --set8 FF800C 33 --set8 FF800D 33 --set8 FF800E 44 --set8 FF800F 44
 * @sweep FFFF00 0 0 --set8 FFDE0E FF --set8 FFDE02 00 --set8 FFDE03 00 --set8 FFFF44 7F --set8 FFDE60 00 --set8 FFDE61 00 --set8 FFDE62 00 --set8 FFDE63 00 --set8 FFDEA0 00 --set8 FFDEA1 00 --set8 FFDEA2 00 --set8 FFDEA3 00 --set8 FF8000 41 --set8 FF8001 00 --set8 FF8002 00 --set8 FF8003 03 --set8 FF8004 00 --set8 FF8005 01 --set8 FF8006 00 --set8 FF8007 01 --set8 FF8008 11 --set8 FF8009 11 --set8 FF800A 22 --set8 FF800B 22 --set8 FF800C 33 --set8 FF800D 33 --set8 FF800E 44 --set8 FF800F 44
 * @sweep FFFF00 0 0 --set8 FFDE0E 00 --set8 FFDE02 00 --set8 FFDE03 01 --set8 FFFF44 00 --set8 FFDE60 00 --set8 FFDE61 00 --set8 FFDE62 00 --set8 FFDE63 00 --set8 FFDEA0 00 --set8 FFDEA1 00 --set8 FFDEA2 00 --set8 FFDEA3 00 --set8 FF8000 41 --set8 FF8001 00 --set8 FF8002 00 --set8 FF8003 03 --set8 FF8004 00 --set8 FF8005 01 --set8 FF8006 00 --set8 FF8007 01 --set8 FF8008 11 --set8 FF8009 11 --set8 FF800A 22 --set8 FF800B 22 --set8 FF800C 33 --set8 FF800D 33 --set8 FF800E 44 --set8 FF800F 44
 * @sweep FFFF00 0 0 --set8 FFDE0E 00 --set8 FFDE02 00 --set8 FFDE03 02 --set8 FFFF44 00 --set8 FFDE60 00 --set8 FFDE61 00 --set8 FFDE62 00 --set8 FFDE63 00 --set8 FFDEA0 00 --set8 FFDEA1 00 --set8 FFDEA2 00 --set8 FFDEA3 00 --set8 FF8000 41 --set8 FF8001 00 --set8 FF8002 00 --set8 FF8003 03 --set8 FF8004 00 --set8 FF8005 01 --set8 FF8006 00 --set8 FF8007 01 --set8 FF8008 11 --set8 FF8009 11 --set8 FF800A 22 --set8 FF800B 22 --set8 FF800C 33 --set8 FF800D 33 --set8 FF800E 44 --set8 FF800F 44
 * @sweep FFFF00 0 0 --set8 FFDE0E 00 --set8 FFDE02 00 --set8 FFDE03 00 --set8 FFDE60 00 --set8 FFDE61 00 --set8 FFDE62 00 --set8 FFDE63 00 --set8 FFDEA0 00 --set8 FFDEA1 00 --set8 FFDEA2 00 --set8 FFDEA3 00 --set8 FFDE60 52 --set8 FFDE61 82 --set8 FFDE62 00 --set8 FFDE63 03 --set8 FFDE64 00 --set8 FFDE65 01 --set8 FFDE66 00 --set8 FFDE67 02 --set8 FFDE68 AA --set8 FFDE69 AA --set8 FFDE6A BB --set8 FFDE6B BB --set8 FFDE6C CC --set8 FFDE6D CC --set8 FFDE6E DD --set8 FFDE6F DD --set8 FFDE70 EE --set8 FFDE71 EE --set8 FFDE72 12 --set8 FFDE73 34
 * @sweep FFFF00 0 0 --set8 FFDE0E 00 --set8 FFDE02 00 --set8 FFDE03 00 --set8 FFDE60 00 --set8 FFDE61 00 --set8 FFDE62 00 --set8 FFDE63 00 --set8 FFDEA0 00 --set8 FFDEA1 00 --set8 FFDEA2 00 --set8 FFDEA3 00 --set8 FFDEA0 52 --set8 FFDEA1 82 --set8 FFDEA2 00 --set8 FFDEA3 03 --set8 FFDEA4 00 --set8 FFDEA5 01 --set8 FFDEA6 00 --set8 FFDEA7 02 --set8 FFDEA8 AA --set8 FFDEA9 AA --set8 FFDEAA BB --set8 FFDEAB BB --set8 FFDEAC CC --set8 FFDEAD CC --set8 FFDEAE DD --set8 FFDEAF DD --set8 FFDEB0 EE --set8 FFDEB1 EE --set8 FFDEB2 12 --set8 FFDEB3 34
 * @mutant s/(blank \& 1u) != 0u/(blank \& 4u) != 0u/
 * @mutant s/0x52100003u, 0x18u/0x52100003u, 0x17u/
 * @mutant s/0x52100003u/0x52000003u/
 * @mutant s/\& 0x80u) != 0u ? 7u : 3u/\& 0xFFu) != 0u ? 7u : 3u/
 * @mutant s/? 7u : 3u, 0x86D7u/? 7u : 2u, 0x86D7u/
 * @mutant s/? 7u : 3u, 0x86D7u/? 6u : 3u, 0x86D7u/
 * @mutant s/0x52820003u, 4u, 2u/0x52820003u, 3u, 2u/
 * @mutant s/0x52C40003u, 4u, 2u/0x52C40003u, 4u, 3u/
 * @mutant s/(blank \& 2u) != 0u/(blank \& 3u) != 0u/
 * @mutant s/blank \& 0xFCu/blank \& 0xFDu/
 * @mutant s/map == 1u) sor1/map == 2u) sor1/
 * @mutant s/0xFFDE02u, 0u/0xFFDE02u, 1u/
 * @mutant s/sor1_tilemap_waiting(0xFFDE60u)/(void)0/
 * @mutant s/sor1_tilemap_waiting(0xFFDEA0u)/(void)0/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_boxes_send();
    return true;
}

SOR1_PARITY_ENTRY(0x012576u, call, "sor1_boxes_send", 0u)
