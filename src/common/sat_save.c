#include "sat_bup.h"

#include <string.h>

#include "sat_crc32.h"

/* The pure half of SOR_COLL_01 (§6.3): defaults, checks and the v1 move. */

void
sat_save_defaults(sat_save_t *save)
{
    memset(save, 0, sizeof(*save));
    save->magic = SAT_SAVE_MAGIC;
    save->version = SAT_SAVE_VERSION;
    save->size = (uint16_t)sizeof(*save);
    for (unsigned g = 0; g < SAT_SAVE_GAMES; g++) {
        for (unsigned p = 0; p < 2u; p++) {
            for (unsigned i = 0; i < 8u; i++) {
                save->btn_map[g][p][i] = (uint8_t)(i < 6u ? i : 6u); /* 1:1, L/R Mode */
            }
        }
    }
}

int32_t
sat_save_from_record(sat_save_t *save, const void *record)
{
    const sat_save_t *v2 = record;
    if (v2->magic == SAT_SAVE_MAGIC && v2->version == SAT_SAVE_VERSION && v2->size == sizeof(*v2) &&
        v2->crc32 == sat_crc32(v2, offsetof(sat_save_t, crc32))) {
        *save = *v2;
        return 0;
    }
    const sat_save_v1_t *v1 = record;
    if (v1->magic == SAT_SAVE_MAGIC && v1->version == 1u && v1->size == sizeof(*v1) &&
        v1->crc32 == sat_crc32(v1, offsetof(sat_save_v1_t, crc32))) {
        sat_save_defaults(save);
        memcpy(&save->audio_mode, &v1->audio_mode,
            offsetof(sat_save_v1_t, scores) - offsetof(sat_save_v1_t, audio_mode));
        memcpy(save->scores, v1->scores, sizeof(v1->scores));
        memcpy(save->highest_stage, v1->highest_stage, sizeof(v1->highest_stage));
        save->sessions = v1->sessions;
        return 1;
    }
    sat_save_defaults(save);
    return -2;
}
