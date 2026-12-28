/*
 * Host runner for the Streamed-mode sound CPU program (tools/audio/
 * scsp_drv68k.py) on the mdrt 68000 core (host only). It models what the
 * program depends on: Sound RAM, timer A's pending bit (set every 256
 * samples, one sample = 256 68000 cycles), and slots 0/1 looping over the
 * two 16-bit rings from their key-on. It plays the SH-2's part too: posts
 * the play command, then fills the FIFO once a frame (735 samples) with the
 * body in playback order (0 .. loop_end, then rejoin .. loop_end again and
 * again), at most FEED bytes a frame.
 *
 *   scsp_drv68k_run play RAM.bin BODY.bin LOOP_END REJOIN SAMPLES FEED OUT.pcm STEP
 *                        [PAUSE_AT RESUME_CYCLES STOP_AT [GAP_AT GAP]]
 *   scsp_drv68k_run bench RAM.bin SAMPLES
 *
 * RAM.bin is the 512 KiB Sound RAM image (program, table, loop head and
 * mailbox parameters, MB_TICK_STEP included, already in place). The slots
 * advance STEP/65,536 ring samples per output sample (65,536 for a 44.1 kHz
 * stream, 47,552 for 32 kHz). `play` writes each ring sample as the slots
 * pass it, as big-endian int16 left/right pairs from key-on, until SAMPLES
 * ring samples, and prints the mailbox counters. `bench` decodes SAMPLES flat out (MB_FREE) and prints the 68000
 * cycles per stereo sample. With the optional three: the pause command
 * once PAUSE_AT samples are out, resume RESUME_CYCLES 68000 cycles later,
 * the stop command once STOP_AT samples are out (0: never). While the slots
 * are keyed off nothing is written out (the output is what is heard, gaps
 * removed); a key-on starts the slots again from the rings' start. With
 * GAP: nothing is fed from GAP_AT samples out until GAP more are (the disc).
 */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "m68k.h"

enum {
    RAM_SIZE = 0x80000,
    MB = 0x0F00,
    MB_CMD_SEQ = MB + 0x00,
    MB_CMD = MB + 0x02,
    MB_ACK_SEQ = MB + 0x04,
    MB_STATUS = MB + 0x06,
    MB_FIFO_W = MB + 0x08,
    MB_FIFO_R = MB + 0x0A,
    MB_LOOP_END = MB + 0x0C,
    MB_LOOP_FLAG = MB + 0x18,
    MB_FREE = MB + 0x1A,
    MB_WRAPS = MB + 0x34,
    MB_REJOINS = MB + 0x36,
    MB_STARVES = MB + 0x38,
    MB_MIN_LEAD = MB + 0x40,
    MB_LATE = MB + 0x42,
    MB_PLAYING = MB + 0x3E,
    RING_L = 0x2000,
    RING_R = 0x4100,
    RING = 4096,
    FIFO = 0x68000, /* SAT_AUDIO_FIFO */
    CYCLES_PER_SAMPLE = 256,
};

static uint8_t g_ram[RAM_SIZE];
static uint16_t g_regs[0x800];
static m68k_t g_cpu;
static unsigned g_timer_pending;
static uint64_t g_next_overflow;
static int g_keyed; /* slots 0 and 1 keyed on */
static uint64_t g_key_cycle;
static unsigned g_keys; /* key-ons of both slots */
static unsigned g_stray;
static unsigned g_guard_misses; /* guard != sample 0 when a slot reached the last sample */

static uint16_t be16(uint32_t a) { return (uint16_t)((g_ram[a] << 8) | g_ram[a + 1u]); }
static void put16(uint32_t a, uint16_t v) { g_ram[a] = (uint8_t)(v >> 8); g_ram[a + 1u] = (uint8_t)v; }
static void put32(uint32_t a, uint32_t v) { put16(a, (uint16_t)(v >> 16)); put16(a + 2u, (uint16_t)v); }

static void timer_update(void)
{
    while (g_cpu.cycles >= g_next_overflow) {
        g_timer_pending = 1u;
        g_next_overflow += 256u * CYCLES_PER_SAMPLE;
    }
}

static uint16_t rd16(void *ctx, uint32_t addr)
{
    (void)ctx;
    addr &= 0xFFFFFFu;
    if (addr >= 0x100000u && addr < 0x101000u) {
        timer_update();
        if (addr == 0x100420u) {
            return (uint16_t)(g_timer_pending ? 0x40u : 0u);
        }
        return g_regs[(addr - 0x100000u) >> 1];
    }
    assert(addr + 1u < RAM_SIZE);
    return be16(addr);
}

static uint8_t rd8(void *ctx, uint32_t addr)
{
    const uint16_t w = rd16(ctx, addr & ~1u);
    return (addr & 1u) ? (uint8_t)w : (uint8_t)(w >> 8);
}

static uint32_t rd32(void *ctx, uint32_t addr)
{
    return ((uint32_t)rd16(ctx, addr) << 16) | rd16(ctx, addr + 2u);
}

/* Writes the program may make: its rings, its mailbox status, nothing in
 * the SFX bank, loop head, FIFO or table. */
static void note_write(uint32_t addr)
{
    const int ok = (addr >= 0x0F00u && addr < 0x1000u) || (addr >= RING_L && addr < RING_R + 2u * RING + 2u) ||
        (addr >= 0x0C00u && addr < 0x0F00u) || /* stack */
        (addr >= 0x78000u && addr < 0x7C000u); /* the pause scratch */
    g_stray += !ok;
}

static void wr16(void *ctx, uint32_t addr, uint16_t v)
{
    (void)ctx;
    addr &= 0xFFFFFFu;
    if (addr >= 0x100000u && addr < 0x101000u) {
        timer_update();
        const uint32_t off = addr - 0x100000u;
        if (off == 0x422u && (v & 0x40u)) {
            g_timer_pending = 0u;
        } else if (off == 0x418u) {
            /* Timer A restarts from its count: overflows after 256 - TIMA. */
            g_next_overflow = g_cpu.cycles + (uint64_t)(256u - (v & 0xFFu)) * CYCLES_PER_SAMPLE;
        } else if (off == 0x000u && (v & 0x1000u) && (v & 0x0800u) && (g_regs[0x20u >> 1] & 0x0800u)) {
            g_keyed = 1;
            g_key_cycle = g_cpu.cycles;
            g_keys++;
        } else if (off == 0x000u && (v & 0x1000u) && !(v & 0x0800u) && !(g_regs[0x20u >> 1] & 0x0800u)) {
            g_keyed = 0; /* both slots off in one key execute */
        }
        g_regs[off >> 1] = v;
        return;
    }
    assert(addr + 1u < RAM_SIZE);
    note_write(addr);
    put16(addr, v);
}

static void wr8(void *ctx, uint32_t addr, uint8_t v)
{
    (void)ctx;
    addr &= 0xFFFFFFu;
    assert(addr < RAM_SIZE);
    note_write(addr);
    g_ram[addr] = v;
}

static void wr32(void *ctx, uint32_t addr, uint32_t v)
{
    wr16(ctx, addr, (uint16_t)(v >> 16));
    wr16(ctx, addr + 2u, (uint16_t)v);
}

static void boot(const char *ram_path)
{
    FILE *f = fopen(ram_path, "rb");
    if (f == NULL || fread(g_ram, 1, RAM_SIZE, f) != RAM_SIZE) {
        fprintf(stderr, "cannot read %s\n", ram_path);
        exit(1);
    }
    fclose(f);
    const m68k_bus_t bus = { rd8, rd16, rd32, wr8, wr16, wr32, NULL, NULL, NULL, NULL, NULL, 0u, NULL, NULL };
    m68k_init(&g_cpu, &bus);
    m68k_reset(&g_cpu);
    g_next_overflow = g_cpu.cycles + 256u * CYCLES_PER_SAMPLE;
}

static void step_until(uint64_t cycle)
{
    while (g_cpu.cycles < cycle) {
        m68k_step(&g_cpu);
        if (g_cpu.faulted) {
            fprintf(stderr, "68000 fault at pc %06x\n", (unsigned)g_cpu.pc);
            exit(1);
        }
    }
}

static void wait_status(void)
{
    const uint64_t limit = g_cpu.cycles + 4000000u;
    while (be16(MB_STATUS) != 0x5351u) {
        step_until(g_cpu.cycles + 64u);
        if (g_cpu.cycles > limit) {
            fprintf(stderr, "no 0x5351 handshake\n");
            exit(1);
        }
    }
}

static void post(uint16_t cmd)
{
    put16(MB_CMD, cmd);
    put16(MB_CMD_SEQ, (uint16_t)(be16(MB_CMD_SEQ) + 1u));
}

static int run_bench(uint32_t samples)
{
    put32(MB_LOOP_END, samples);
    put16(MB_LOOP_FLAG, 0u);
    put16(MB_FREE, 1u);
    post(1u);
    const uint64_t t0 = g_cpu.cycles;
    while (be16(MB_ACK_SEQ) != be16(MB_CMD_SEQ)) {
        step_until(g_cpu.cycles + 16u);
    }
    const uint64_t t1 = g_cpu.cycles;
    while (be16(MB_PLAYING) != 2u) {
        step_until(g_cpu.cycles + 16u);
    }
    const uint64_t t2 = g_cpu.cycles;
    printf("ack_cycles %llu\nsamples %u\ncycles %llu\ncycles_per_stereo_sample %.2f\nstray_writes %u\n",
        (unsigned long long)(t1 - t0), samples, (unsigned long long)(t2 - t1),
        (double)(t2 - t1) / samples, g_stray);
    return 0;
}

static int run_play(const char *body_path, uint32_t loop_end, uint32_t rejoin, uint32_t samples,
    uint32_t feed, const char *out_path, uint32_t step, uint32_t pause_at, uint64_t resume_cycles,
    uint32_t stop_at, uint32_t gap_at, uint32_t gap)
{
    FILE *f = fopen(body_path, "rb");
    if (f == NULL) {
        perror(body_path);
        return 1;
    }
    uint8_t *body = malloc(loop_end);
    if (body == NULL || fread(body, 1, loop_end, f) != loop_end) {
        fprintf(stderr, "short body\n");
        return 1;
    }
    fclose(f);
    FILE *out = fopen(out_path, "wb");
    if (out == NULL) {
        perror(out_path);
        return 1;
    }
    post(1u);
    uint32_t src = 0u; /* next body byte to feed */
    uint16_t w = be16(MB_FIFO_W);
    uint64_t slot_cycle = 0u;
    uint64_t slot_pos = 0u; /* 16.16 ring samples since key-on */
    uint32_t emitted = 0u;
    uint64_t next_frame = g_cpu.cycles;
    uint64_t resume_cycle = 0u;
    unsigned keys_seen = 0u;
    while (emitted < samples) {
        if (pause_at != 0u && emitted >= pause_at) {
            post(3u);
            pause_at = 0u;
            resume_cycle = g_cpu.cycles + resume_cycles;
        }
        if (resume_cycle != 0u && g_cpu.cycles >= resume_cycle) {
            post(4u);
            resume_cycle = 0u;
        }
        if (stop_at != 0u && emitted >= stop_at) {
            post(2u);
            stop_at = 0u;
        }
        if (g_cpu.cycles >= next_frame) {
            next_frame += 735u * CYCLES_PER_SAMPLE;
            const uint16_t r = be16(MB_FIFO_R);
            uint32_t room = 65535u - (uint16_t)(w - r);
            if (room > feed) room = feed;
            if (emitted >= gap_at && emitted - gap_at < gap) room = 0u;
            while (room-- > 0u) {
                g_ram[FIFO + w] = body[src];
                w = (uint16_t)(w + 1u);
                if (++src == loop_end) src = rejoin;
            }
            put16(MB_FIFO_W, w);
        }
        step_until(g_cpu.cycles + 8u);
        if (g_keyed) {
            if (g_keys != keys_seen) { /* (again) from the rings' start */
                keys_seen = g_keys;
                slot_cycle = g_key_cycle + CYCLES_PER_SAMPLE;
                slot_pos = 0u;
            }
            while (slot_cycle <= g_cpu.cycles && emitted < samples) {
                const uint64_t from = slot_pos >> 16;
                slot_pos += step;
                for (uint64_t k = from; k < (slot_pos >> 16) && emitted < samples; k++) {
                    const uint32_t at = (uint32_t)(k % RING);
                    if (at == RING - 1u) {
                        /* The slot interpolates toward the sample at LEA. */
                        g_guard_misses += be16(RING_L + 2u * RING) != be16(RING_L);
                        g_guard_misses += be16(RING_R + 2u * RING) != be16(RING_R);
                    }
                    const uint16_t l = be16(RING_L + 2u * at), rr = be16(RING_R + 2u * at);
                    const uint8_t pair[4] = { (uint8_t)(l >> 8), (uint8_t)l, (uint8_t)(rr >> 8), (uint8_t)rr };
                    fwrite(pair, 1, 4, out);
                    emitted++;
                }
                slot_cycle += CYCLES_PER_SAMPLE;
            }
        }
    }
    fclose(out);
    printf("wraps %u\nrejoins %u\nstarves %u\nlate %u\nmin_lead %u\nstray_writes %u\nguard_misses %u\n"
        "keys %u\nbehind %lld\n",
        be16(MB_WRAPS), be16(MB_REJOINS), be16(MB_STARVES), be16(MB_LATE), be16(MB_MIN_LEAD), g_stray,
        g_guard_misses, g_keys,
        /* the slots' true position less the one the program reckons with (d5) */
        (long long)(slot_pos >> 16) - (long long)(g_cpu.d[5] >> 16));
    free(body);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 4 && strcmp(argv[1], "bench") == 0) {
        boot(argv[2]);
        wait_status();
        return run_bench((uint32_t)strtoul(argv[3], NULL, 0));
    }
    if ((argc == 10 || argc == 13 || argc == 15) && strcmp(argv[1], "play") == 0) {
        boot(argv[2]);
        wait_status();
        return run_play(argv[3], (uint32_t)strtoul(argv[4], NULL, 0), (uint32_t)strtoul(argv[5], NULL, 0),
            (uint32_t)strtoul(argv[6], NULL, 0), (uint32_t)strtoul(argv[7], NULL, 0), argv[8],
            (uint32_t)strtoul(argv[9], NULL, 0), argc >= 13 ? (uint32_t)strtoul(argv[10], NULL, 0) : 0u,
            argc >= 13 ? strtoull(argv[11], NULL, 0) : 0u, argc >= 13 ? (uint32_t)strtoul(argv[12], NULL, 0) : 0u,
            argc == 15 ? (uint32_t)strtoul(argv[13], NULL, 0) : 0u, argc == 15 ? (uint32_t)strtoul(argv[14], NULL, 0) : 0u);
    }
    fprintf(stderr, "usage: see the header comment\n");
    return 2;
}
