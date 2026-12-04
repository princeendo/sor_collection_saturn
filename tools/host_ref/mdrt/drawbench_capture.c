/*
 * Renderer subset input for liftbench (M2.2b probe): the route runner,
 * stopped at the end of frame F, writes that frame's sprite and line scroll
 * tables (from VRAM, as the VDP shows them), the modes the converters take,
 * and the bytes the VDP's DMA moved: in frame F, and the most in any frame
 * from FIRST to LAST. Needs the cartridge: DRAW.BIN holds game data and
 * stays out of version control. Build with -DMDRT_TRACE_HOOK, as
 * natbench_capture (the record's commands).
 *
 * Usage:
 *   drawbench_capture F FIRST LAST FILE RUN_MDRT_ARGS...
 *
 * DRAW.BIN, big-endian:
 *   words 0-9   'DRAW', F, h40, line scroll mode (register 11 bits 1-0),
 *               plane X mask, DMA bytes in F, the most DMA bytes in a frame
 *               of FIRST..LAST, that frame, the 99th percentile, frames seen
 *   then        the sprite table, 320 halfwords, and the line scroll table,
 *               512 halfwords, from VRAM at registers 5 and 13
 * A frame is the instruction starts between two increments of the runner's
 * frame counter; DMA counts every VDP DMA (68000 to VRAM, CRAM and VSRAM,
 * fills and copies), so it is an upper bound on the art uploads.
 */
#define main run_mdrt_main
#define mdrt_trace_insn run_mdrt_trace_insn
#include "run_mdrt.c"
#undef main
#undef mdrt_trace_insn

void mdrt_trace_insn(const m68k_t *cpu);

enum { DB_MAX_FRAMES = 1u << 16 };

static unsigned g_db_frame, g_db_first, g_db_last;
static unsigned g_db_seen_frame;
static uint64_t g_db_dma0;
static uint32_t g_db_dma[DB_MAX_FRAMES];
static bool g_db_have;
static uint8_t g_db_out[40u + 640u + 1024u];

static void put32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static void snapshot(const md_vdp_t *vdp) {
    const uint16_t satb = (uint16_t)((vdp->reg[5] & 0x7Fu) << 9);
    const uint16_t hscb = (uint16_t)((vdp->reg[13] & 0x3Fu) << 10);
    static const uint16_t k_plane[4] = { 32u, 64u, 32u, 128u };
    put32(g_db_out + 8u, (vdp->reg[12] & 0x81u) != 0u ? 1u : 0u);
    put32(g_db_out + 12u, vdp->reg[11] & 0x03u);
    put32(g_db_out + 16u, (uint32_t)(k_plane[vdp->reg[16] & 3u] * 8u - 1u));
    for (unsigned i = 0; i < 640u; i++) g_db_out[40u + i] = vdp->vram[(uint16_t)(satb + i)];
    for (unsigned i = 0; i < 1024u; i++) g_db_out[680u + i] = vdp->vram[(uint16_t)(hscb + i)];
    g_db_have = true;
}

/* Frame `frame` ended: keep its DMA bytes, and its tables when it is F. */
static void frame_end(unsigned frame) {
    const md_vdp_t *vdp = &g_trace_sys->vdp;
    if (frame < DB_MAX_FRAMES) g_db_dma[frame] = (uint32_t)(vdp->dma_bytes_total - g_db_dma0);
    g_db_dma0 = vdp->dma_bytes_total;
    if (frame == g_db_frame) snapshot(vdp);
}

void mdrt_trace_insn(const m68k_t *cpu) {
    run_mdrt_trace_insn(cpu);
    if (g_trace_sys == NULL || g_trace_frame == g_db_seen_frame) return;
    if (g_db_seen_frame != 0u) frame_end(g_db_seen_frame);
    else g_db_dma0 = g_trace_sys->vdp.dma_bytes_total;
    g_db_seen_frame = g_trace_frame;
}

static int cmp_u32(const void *a, const void *b) {
    const uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
    return x < y ? -1 : x > y;
}

int main(int argc, char **argv) {
    if (argc < 6) {
        fprintf(stderr, "Usage: %s F FIRST LAST FILE RUN_MDRT_ARGS...\n", argv[0]);
        return EXIT_FAILURE;
    }
    g_db_frame = (unsigned)strtoul(argv[1], NULL, 10);
    g_db_first = (unsigned)strtoul(argv[2], NULL, 10);
    g_db_last = (unsigned)strtoul(argv[3], NULL, 10);
    const char *path = argv[4];
    if (g_db_last >= DB_MAX_FRAMES || g_db_first > g_db_last) {
        fprintf(stderr, "FIRST..LAST must lie below %u\n", (unsigned)DB_MAX_FRAMES);
        return EXIT_FAILURE;
    }
    argv[4] = argv[0];
    int rc = run_mdrt_main(argc - 4, argv + 4);
    if (g_db_seen_frame != 0u && g_trace_sys != NULL) frame_end(g_db_seen_frame);
    if (!g_db_have) {
        fprintf(stderr, "frame %u not reached\n", g_db_frame);
        return EXIT_FAILURE;
    }
    static uint32_t sorted[DB_MAX_FRAMES];
    uint32_t n = 0u, most = 0u, most_frame = 0u;
    for (unsigned f = g_db_first; f <= g_db_last; f++) {
        sorted[n++] = g_db_dma[f];
        if (g_db_dma[f] > most) {
            most = g_db_dma[f];
            most_frame = f;
        }
    }
    qsort(sorted, n, sizeof sorted[0], cmp_u32);
    const uint32_t p99 = sorted[(n * 99u) / 100u < n ? (n * 99u) / 100u : n - 1u];
    put32(g_db_out, 0x44524157u); /* DRAW */
    put32(g_db_out + 4u, g_db_frame);
    put32(g_db_out + 20u, g_db_dma[g_db_frame]);
    put32(g_db_out + 24u, most);
    put32(g_db_out + 28u, most_frame);
    put32(g_db_out + 32u, p99);
    put32(g_db_out + 36u, n);
    FILE *fp = fopen(path, "wb");
    if (fp == NULL || fwrite(g_db_out, 1u, sizeof g_db_out, fp) != sizeof g_db_out || fclose(fp) != 0) {
        perror(path);
        return EXIT_FAILURE;
    }
    printf("drawbench frame %u: h40 %u mode %u mask %u dma %u; frames %u-%u most %u (frame %u) p99 %u\n",
           g_db_frame, (unsigned)g_db_out[11], (unsigned)g_db_out[15],
           (unsigned)((g_db_out[18] << 8) | g_db_out[19]), (unsigned)g_db_dma[g_db_frame], g_db_first,
           g_db_last, (unsigned)most, (unsigned)most_frame, (unsigned)p99);
    return rc;
}
