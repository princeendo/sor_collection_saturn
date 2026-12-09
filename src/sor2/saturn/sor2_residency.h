#ifndef SOR2_RESIDENCY_H
#define SOR2_RESIDENCY_H

/*
 * Which SoR2 packs are resident, from the game's work RAM (INV-005's rule,
 * research/inv-005-residency-contract.md): the stage region (508 KiB) and
 * two player areas (160 KiB each). No Yaul: the host native run uses it
 * too. The platform supplies the reads (sor2_res_platform_*).
 */
#include <stdbool.h>
#include <stdint.h>

#include "sat_pak.h"

enum {
    SOR2_RES_MENU,
    SOR2_RES_COMMON,
    SOR2_RES_STG1,                       /* ..STG8: +n-1 */
    SOR2_RES_OBJ1 = SOR2_RES_STG1 + 8,   /* ..OBJ7 */
    SOR2_RES_P_MAX = SOR2_RES_OBJ1 + 7,  /* + kind / 2: MAX, AXEL, BLAZE, SKATE */
    SOR2_RES_ENDING = SOR2_RES_P_MAX + 4,
    SOR2_RES_PACKS,
};

extern const char *const g_sor2_res_names[SOR2_RES_PACKS]; /* "MENU.PAK", ... */

typedef struct {
    uint32_t loads;     /* packs read from the disc */
    uint32_t copies;    /* packs copied from another resident place */
    uint32_t bytes;     /* bytes read */
    uint32_t misses;    /* lookups that found nothing and ran the rule (sor2_pack_miss) */
    uint32_t failures;  /* a wanted pack that could not be placed, read or opened */
    uint32_t last_fail; /* its pack and why, (pack << 8) | why */
    uint32_t requests;  /* packs read over frames (object packs during play) */
    uint32_t waits;     /* of those, finished at once by a miss */
    uint32_t slot_hits; /* streams unpacked from the map-block slot */
} sor2_res_stats_t;

/* sizes: each pack's byte size (0: none). region/area: the stage region
 * (SAT_LOW_STAGE_SIZE) and the two player areas (160 KiB each). */
void sor2_res_init(const uint32_t sizes[SOR2_RES_PACKS], uint8_t *region, uint8_t *area0, uint8_t *area1);
/* Brings residency up to the work RAM's state; true when a pack changed. */
bool sor2_res_update(void);
/* The map-block slot (M2.3-load): copies up to 4 KiB more of the next
 * area's map block into a 32 KiB buffer, which sor2_unpacked then serves
 * from. Call it in frames with that much slack; true when it copied. */
bool sor2_res_slot_step(void);
const sor2_res_stats_t *sor2_res_stats(void);
/* Where a pack is resident, or NULL. */
const uint8_t *sor2_res_where(unsigned pack);

/* The platform's: read a pack whole into dst (whole sectors); after the
 * update's reads and copies, make them visible to the CPU (cache). */
bool sor2_res_platform_read(unsigned pack, void *dst, uint32_t size);
void sor2_res_platform_sync(void);
/* A read over frames, for a pack the game reads later (the next section's
 * objects): request (false: read it now instead), poll (1 in flight, 0
 * done, -1 failed), wait (finish now; true when read), cancel. */
bool sor2_res_platform_request(unsigned pack, void *dst, uint32_t size);
int sor2_res_platform_poll(void);
bool sor2_res_platform_wait(void);
void sor2_res_platform_cancel(void);

#endif
