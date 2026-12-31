/*
 * Yaul's __vdp_init with the loading screen left up (sat_loading.h). The Makefile links the
 * library's own vdp_init.o with two names changed: it is vdp_init_yaul here, and its calls
 * of cpu_dmac_memset, which clear the VDPs' memory, come to vdp_init_clear.
 */
#include "sat_loading.h"

#define VDP2_TVMD   0x25F80000UL
#define VDP2_TVSTAT 0x25F80004UL
#define IN_VBLANK() ((MEMORY_READ(16, VDP2_TVSTAT) & 0x0008u) != 0u)

void __vdp_init(void);
void vdp_init_yaul(void);
void vdp_init_clear(cpu_dmac_channel_t ch, void *dst, uint32_t value, size_t len);

static bool s_keep;

void
__vdp_init(void)
{
    s_keep = MEMORY_READ(32, SAT_LOADING_NOTE) == SAT_LOADING_MAGIC;
    if (s_keep) { /* it turns the display off: only as a VBlank begins, until vdp_init_clear */
        while (IN_VBLANK()) {
        }
        while (!IN_VBLANK()) {
        }
    }
    vdp_init_yaul();
}

void
vdp_init_clear(cpu_dmac_channel_t ch, void *dst, uint32_t value, size_t len)
{
    if (s_keep && (uint32_t)dst >= VDP2_VRAM_ADDR(0, 0)) { /* VDP2 VRAM, then CRAM */
        MEMORY_WRITE(16, VDP2_TVMD, 0x8000u); /* display on, 320 x 224 */
        return;
    }
    cpu_dmac_memset(ch, dst, value, len);
}
