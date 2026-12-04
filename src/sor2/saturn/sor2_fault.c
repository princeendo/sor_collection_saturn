/*
 * The Saturn's answer to a read no pack holds (sor2_data.c): halt on the
 * diagnostic screen (master plan §1.2 rule 2: a trap is a failure report,
 * never a fallback). Saturn only; the host parity tests define their own.
 */
#include <stdint.h>

#include "sat_video.h"

const uint8_t *sor2_fault(uint32_t addr, uint32_t len);

const uint8_t *sor2_fault(uint32_t addr, uint32_t len) {
    sat_video_text_init();
    sat_video_text_clear();
    sat_video_text_printf("SOR2: no pack holds $%06lX (%lu bytes)\n", (unsigned long)addr,
                          (unsigned long)len);
    for (;;) {
    }
}
