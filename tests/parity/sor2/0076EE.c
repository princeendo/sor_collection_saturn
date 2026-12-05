/*
 * $0076EE sor2_floor_push: no register input. Its callers ($005DE0,
 * $007666, $007A02) read none of the registers it leaves; work RAM is
 * compared. Stage 1 never takes it past its first test: the sweeps set
 * stage $0C and its sections, which runs $00772C (lifted inside it) on
 * the route's objects.
 *
 * @every 234
 * @sweep FFFC22 0 0 --set8 FFFC42 00 --set8 FFFC43 0C --set8 FFFC44 00 --set8 FFFC45 00 --max 640
 * @sweep FFFC22 0 0 --set8 FFFC42 00 --set8 FFFC43 0C --set8 FFFC44 00 --set8 FFFC45 04 --max 640
 * @sweep FFFC22 0 0 --set8 FFFC42 00 --set8 FFFC43 0C --set8 FFFC44 00 --set8 FFFC45 06 --max 640
 * @sweep FFEF24 -96 96 --step 4 --set8 FFFC42 00 --set8 FFFC43 0C --set8 FFFC44 00 --set8 FFFC45 02 --max 64
 * @sweep FFEF20 -256 256 --step 8 --set8 FFFC42 00 --set8 FFFC43 0C --set8 FFFC44 00 --set8 FFFC45 02 --max 64
 * @mutant s/!= PUSH_STAGE/!= 0x0Au/
 * @mutant s/PUSH_LAST_SECTION = 0x04u/PUSH_LAST_SECTION = 0x06u/
 * @mutant s/LARGE_COUNT = 8u/LARGE_COUNT = 7u/
 * @mutant s/ITEM_COUNT = 6u/ITEM_COUNT = 5u/
 * @mutant s/\& 0x30u) != 0u ||/\& 0x10u) != 0u ||/
 * @mutant s/|| sor2_r16(obj + OBJ_HEIGHT) != 0u) return;/) return;/
 * @mutant s/if (y < 0xC0u)/if (y < 0xB0u)/
 * @mutant s/y - 0xA0u/y - 0x90u/
 * @mutant s/n = 5u;/n = 4u;/
 * @mutant s/(y \* 2u)/(y * 3u)/
 * @mutant s/sor2_w32(obj + OBJ_PUSH, speed);/sor2_w32(obj + OBJ_PUSH, speed + 1u);/
 * @mutant s/<= (int16_t)sor2_r16(obj + OBJ_SHADOW_X)) return;/< (int16_t)sor2_r16(obj + OBJ_SHADOW_X)) return;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_floor_push();
    return true;
}

SOR2_PARITY_ENTRY(0x0076EEu, call, "sor2_floor_push", 5u)
