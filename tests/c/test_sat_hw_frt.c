/* sat_hw.c's timer: libyaul reads its two bytes with one shared latch, and the VBlank handler
 * reads it too, so every read must have interrupts masked, and leave the mask as it was. */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#pragma GCC diagnostic ignored "-Wint-to-pointer-cast"
#pragma GCC diagnostic ignored "-Wpointer-to-int-cast"
#pragma GCC diagnostic ignored "-Wunused-variable" /* the SH-2 assembly's */
#ifdef __clang__
#pragma GCC diagnostic ignored "-Wvoid-pointer-to-int-cast"
#endif

#include "sat_hw.h"

static uint32_t g_mask, g_reads, g_status_after;
static uint16_t g_time;
static uint32_t cpu_intc_mask_get(void) { return g_mask; }
static void cpu_intc_mask_set(uint32_t mask) { g_mask = mask; }
static uint16_t cpu_frt_count_get(void) {
    assert(g_mask == 15u);
    g_reads++;
    return g_time += 100u;
}
static uint32_t bus_read(uint32_t at) {
    return at == 0x25A00000u + SAT_SOUND_STATUS && g_status_after != 0u && g_reads >= g_status_after ? SAT_SOUND_MAGIC : 0u;
}

/* only what sat_hw.c names; nothing else of it runs here */
#define HOST_YAUL_H
#define MEMORY_READ(size, at)     bus_read((uint32_t)(at))
#define MEMORY_WRITE(size, at, v) ((void)(at), (void)(v))
#define __asm__
#define volatile(...)
#define smpc_smc_sndoff_call() 0
#define smpc_smc_sndon_call() 0
#define smpc_smc_sshoff_call() 0
#define smpc_peripheral_intback_issue() 0
#define smpc_peripheral_init() 0
#define vdp2_tvmd_vblank_in_next_wait(n) ((void)(n))
#define vdp_sync_vblank_out_set(f, c) ((void)(f), (void)(c))
#define cd_block_init() 0
#define cd_block_cmd_file_abort() 0
#define cd_block_cmd_data_transfer_end() 0
#define cd_block_cmd_selector_reset(a, b) 0
#define cd_block_cmd_cd_system_init(a) 0
#define cpu_frt_init(a) ((void)0)
#define dram_cart_init() ((void)0)
#define dram_cart_id_get() 0
#define dram_cart_area_get() NULL
#define dram_cart_size_get() 4
#define DRAM_CART_ID_4MIB 0x5C
#define DRAM_CART_ID_1MIB 0x5A
#define scu_dma_stop() ((void)0)
#define cpu_dmac_stop() ((void)0)
#include "../../src/common/sat_hw.c"

static void load(void *ctx) { ++*(unsigned *)ctx; }

int main(void) {
    static const uint32_t k_masks[] = { 0u, 7u, 15u };
    for (unsigned i = 0; i < 3u; i++) {
        g_mask = k_masks[i];
        const uint16_t was = g_time;
        assert(sat_hw_frt() == (uint16_t)(was + 100u) && g_mask == k_masks[i]);
    }

    /* The sound CPU's start: it signs at once, on the second try, or never. */
    g_mask = 0u;
    unsigned loads = 0u;
    g_status_after = 1u;
    assert(sat_hw_sound_start_with(load, &loads) == 1u && loads == 1u);
    loads = 0u;
    g_status_after = g_reads + START_WAIT_TICKS / 100u + 10u;
    assert(sat_hw_sound_start_with(load, &loads) == 2u && loads == 2u);
    loads = 0u;
    g_status_after = 0u;
    const uint32_t reads = g_reads;
    assert(sat_hw_sound_start_with(load, &loads) == 0u && loads == SAT_SOUND_START_TRIES);
    assert(g_reads - reads == SAT_SOUND_START_TRIES * (1u + START_WAIT_TICKS / 100u) && g_mask == 0u); /* the whole wait, each time */
    puts("sat_hw frt: ok");
    return 0;
}
