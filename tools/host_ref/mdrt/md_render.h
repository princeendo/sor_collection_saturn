#ifndef MDRT_MD_RENDER_H
#define MDRT_MD_RENDER_H

#include <stdbool.h>
#include <stdint.h>

#include "md_vdp.h"

void md_render_frame(const md_vdp_t *vdp, uint8_t *rgb);
/* line_limit false: no per-line sprite count or pixel limit, so every
 * sprite shows, as the Saturn renderer draws them (EXP-0097); the x = 0
 * masking still applies. md_render_frame is line_limit true. */
void md_render_frame_opts(const md_vdp_t *vdp, uint8_t *rgb, bool line_limit);

#endif /* MDRT_MD_RENDER_H */
