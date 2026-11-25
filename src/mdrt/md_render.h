#ifndef MDRT_MD_RENDER_H
#define MDRT_MD_RENDER_H

#include <stdint.h>

#include "md_vdp.h"

void md_render_frame(const md_vdp_t *vdp, uint8_t *rgb);

#endif /* MDRT_MD_RENDER_H */
