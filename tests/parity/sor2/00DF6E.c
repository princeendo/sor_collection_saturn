/*
 * $00DF6E sor2_enemy_script: the script position in A4 and D3.B. Its
 * callers ($00DEE4, $00DEF0) store A4 at $FFFCD2 or $FFFCD6, and
 * $00DE6A leaves D3.B to the enemy pass; A4 and D3.B are compared.
 *
 * @every 450
 *
 * Sections are even: the sweeps that move to the next section add 2 to
 * $FFFC44. --max 640 runs a sweep on every capture, for the records
 * spread over the stage.
 * @sweep FFFCD0 -1 1 --set8 FFFCD0 00 --set8 FFFCD1 00
 * @sweep FFFC44 -1 1 --set8 FFFCD0 00 --set8 FFFCD1 00
 * @sweep FFFC6A -4 6 --step 2 --set8 FFFCD0 00 --set8 FFFCD1 00 --set8 FFEF20 FF --set8 FFF020 FF --set8 FFFC3C FF --set8 FFF100 00 --set8 FFF101 00 --set8 FFF200 00 --set8 FFF201 00 --set8 FFF300 00 --set8 FFF301 00 --set8 FFF400 00 --set8 FFF401 00 --set8 FFF500 00 --set8 FFF501 00 --set8 FFF600 00 --set8 FFF601 00 --max 640
 * @sweep FFFC6A -4 6 --step 2 --poke FFFC44 2 --set8 FFFCD0 00 --set8 FFFCD1 00 --set8 FFEF20 FF --set8 FFF020 FF --set8 FFFC3C FF --set8 FFF100 00 --set8 FFF101 00 --set8 FFF200 00 --set8 FFF201 00 --set8 FFF300 00 --set8 FFF301 00 --set8 FFF400 00 --set8 FFF401 00 --set8 FFF500 00 --set8 FFF501 00 --set8 FFF600 00 --set8 FFF601 00 --max 640
 * @sweep FFFC6A -4 6 --step 2 --poke FFFC44 2 --set8 FFFCD0 00 --set8 FFFCD1 00 --set8 FFEF20 FF --set8 FFF020 FF --set8 FFFC3C FF
 * @sweep FFFC6A -4 6 --step 2 --poke FFFC44 2 --set8 FFFCD0 00 --set8 FFFCD1 00 --set8 FFEF20 FF --set8 FFF020 FF --set8 FFFC3C FF --set8 FFF100 00 --set8 FFF101 00 --set8 FFF200 00 --set8 FFF201 00 --set8 FFF300 00 --set8 FFF301 00 --set8 FFF400 00 --set8 FFF401 00 --set8 FFF500 00 --set8 FFF501 00 --set8 FFF600 00 --set8 FFF601 00 --set8 FFF000 00 --set8 FFF001 00
 * @sweep FFFC3C -4096 4096 --step 256 --set8 FFFC3D 00 --set8 FFFCD0 00 --set8 FFFCD1 00 --max 640
 * @sweep FFFC3C -4096 4096 --step 256 --set8 FFFC3D 00 --poke FFFC44 2 --set8 FFFCD0 00 --set8 FFFCD1 00 --max 640
 * @sweep FFFC3C -4096 4096 --step 256 --set8 FFFC3D 00 --poke FFFC44 2 --set8 FFFCD0 00 --set8 FFFCD1 00 --set8 FFF100 00 --set8 FFF101 00 --set8 FFF200 00 --set8 FFF201 00 --set8 FFF300 00 --set8 FFF301 00 --set8 FFF400 00 --set8 FFF401 00 --set8 FFF500 00 --set8 FFF501 00 --set8 FFF600 00 --set8 FFF601 00
 * @sweep FFFC44 0 2 --step 2 --set8 FFFCD0 80 --set8 FFF100 00 --set8 FFF101 00 --set8 FFF200 00 --set8 FFF201 00 --set8 FFF300 00 --set8 FFF301 00 --set8 FFF400 00 --set8 FFF401 00 --set8 FFF500 00 --set8 FFF501 00 --set8 FFF600 00 --set8 FFF601 00 --max 640
 * @sweep FFF020 -64 64 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFFCD0 00 --set8 FFFCD1 00 --set8 FFF100 00 --set8 FFF101 00 --set8 FFF200 00 --set8 FFF201 00 --set8 FFF300 00 --set8 FFF301 00 --set8 FFF400 00 --set8 FFF401 00 --set8 FFF500 00 --set8 FFF501 00 --set8 FFF600 00 --set8 FFF601 00 --max 640
 * @mutant s/if ((int16_t)delay > 0) {/if ((int16_t)delay > 1) {/
 * @mutant s/if (head\[0\] == SCRIPT_END) return rec;//
 * @mutant s/if (section < head\[1\]) return rec;/if (section > head[1]) return rec;/
 * @mutant s/need = (uint16_t)(need - 2u)/need = (uint16_t)(need - 1u)/
 * @mutant s/if (need > sor2_r16(PLAYERS)) continue;/if (need >= sor2_r16(PLAYERS)) continue;/
 * @mutant s/if ((int16_t)sor2_r16(DELAY) < 0) return rec;//
 * @mutant s/if (t == WAIT) return rec;/if (t == WAIT) continue;/
 * @mutant s/if (sor2_be16(r + 6) != 0u) at = /if (sor2_be16(r + 6) == 0u) at = /
 * @mutant s/if (!spawn_enemy(r, at)) return rec;/if (!spawn_enemy(r, at)) continue;/
 * @mutant s/arg < sor2_r16(PLAYER1_X)) return FIRE;/arg <= sor2_r16(PLAYER1_X)) return FIRE;/
 * @mutant s/return arg < sor2_r16(PLAYER2_X) ? FIRE : WAIT;/return arg <= sor2_r16(PLAYER2_X) ? FIRE : WAIT;/
 * @mutant s/if (arg < 7u)/if (arg < 0x8000u)/
 * @mutant s/>= sor2_r16(CAMERA_LIMIT)) return FIRE;/> sor2_r16(CAMERA_LIMIT)) return FIRE;/
 * @mutant s/<= (uint16_t)(arg \& 0x00FFu) ? FIRE/< (uint16_t)(arg \& 0x00FFu) ? FIRE/
 * @mutant s/(uint16_t)(arg \* 2u)/(uint16_t)(arg * 3u)/
 * @mutant s/(r\[2\] \& 0x08u) != 0u ||/(r[2] \& 0x10u) != 0u ||/
 * @mutant s/(r\[4\] \& 0x80u) != 0u)/(r[4] \& 0x40u) != 0u)/
 * @mutant s/(r\[0x0C\] >> 4) \* 12u/(r[0x0C] >> 4) * 10u/
 * @mutant s/case 0u: health = (uint16_t)(health >> 1)/case 0u: health = (uint16_t)(health >> 2)/
 * @mutant s/case 2u: health = (uint16_t)(health - (health >> 2))/case 2u: health = (uint16_t)(health - (health >> 1))/
 * @mutant s/case 6u: health = (uint16_t)(health + (health >> 2))/case 6u: health = (uint16_t)(health + (health >> 1))/
 * @mutant s/case 8u: health = (uint16_t)(health + (health >> 1))/case 8u: health = (uint16_t)(health + (health >> 2))/
 * @mutant s/default: health = (uint16_t)(health \* 2u)/default: health = (uint16_t)(health * 3u)/
 * @mutant s/if (lives != 0u \&\& rest == 0u) {/if (rest == 0u) {/
 * @mutant s/if (lives > 4u) lives = 4u;/if (lives > 3u) lives = 3u;/
 * @mutant s/if (level == 5u) level = 0x14u;/if (level == 4u) level = 0x14u;/
 * @mutant s/(uint8_t)(level + 2u)/(uint8_t)(level + 1u)/
 * @mutant s/(uint32_t)sor2_be16(r + 0x10) << 12/(uint32_t)sor2_be16(r + 0x10) << 8/
 * @mutant s/((r\[3\] \& 0x30u) << 9)/((r[3] \& 0x30u) << 8)/
 * @mutant s/(sor2_r16(o + 0x90u) + 1u) << 3/(sor2_r16(o + 0x90u) + 1u) << 2/
 * @mutant s/sor2_w8(o + 0x9Au, 0xFFu);/sor2_w8(o + 0x9Au, 0x01u);/
 * @mutant s/sor2_w32(o + 0x7Cu, sor2_be32(anim + 4));/sor2_w32(o + 0x7Cu, sor2_be32(anim));/
 * @mutant s/if ((int16_t)sor2_r16(DELAY) >= 0) sor2_w16(DELAY, ENEMY_DELAY);/sor2_w16(DELAY, ENEMY_DELAY);/
 * @mutant s/ENEMY_DELAY = 0x32u/ENEMY_DELAY = 0x31u/
 * @mutant s/for (;; rec += ENEMY_RECORD)/for (;; rec += 22u)/
 * @mutant s/d3 = (uint8_t)arg;/d3 = (uint8_t)(arg >> 8);/
 * @mutant s/\*d3 = (uint8_t)arg;//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    uint8_t d3 = (uint8_t)in->d[3];
    return sor2_enemy_script(in->a[4], &d3) == ref->end.a[4] && d3 == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x00DF6Eu, call, "sor2_enemy_script", 4u)
