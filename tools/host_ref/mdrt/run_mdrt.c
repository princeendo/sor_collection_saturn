#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

#include "md_bus.h"
#include "mdrt_profile.h"
#include "md_render.h"
#include "md_vdp.h"
#include "md_pad_script.h"

#ifdef MDRT_PORT_CHECK
/*
 * Host check of SoR2's VDP port decoder (src/sor2/render/sor2_vdp_port.c):
 * every VDP port write the reference 68000 makes goes to the decoder as
 * well, whose events build a shadow of VRAM, CRAM, VSRAM and the registers
 * (vdp_port_shadow.h); at the end of every frame the shadow and the
 * decoder's port state are compared with md_vdp's. --port-check LAST stops
 * after frame LAST (0: the whole script). The first frame that differs ends
 * the run with exit status 1. PORT_CHECK_MEMORY_ONLY=1 leaves the port
 * state out of the comparison. tools/host_ref/mdrt/vdp_port_check.sh.
 */
#include "vdp_port_shadow.h"

static const md_system_t *g_port_sys;
static vdp_shadow_t g_port_shadow;
static uint64_t g_port_status_reads;
static uint64_t g_port_data_reads;

/*
 * --port-record DIR FRAMES (RENDBENCH, saturn/rendbench/rendbench.h): for
 * each listed frame F (comma-separated), the VDP state at its start and
 * every port access the game makes in it go to DIR/port-F.bin, and the
 * host's picture of F with every sprite shown to DIR/host-F.ppm.
 */
#include "../../../saturn/rendbench/rendbench.h"

static uint8_t *g_rec; /* the file being recorded, or NULL */
static uint32_t g_rec_len;
static bool g_rec_over; /* it outgrew RB_MAX_FILE */
static void rec_word(uint32_t v);
static void rec_bytes(const void *p, uint32_t n);

/* The source as the reference VDP's DMA reads it (md_bus_dma_read16), at
 * the moment of the write. */
const uint8_t *sor2_vdp_port_source(uint32_t m68k_addr, uint32_t len) {
    static uint8_t buf[0x20000];
    const md_system_t *sys = g_port_sys;
    for (uint32_t i = 0; i < len && i < sizeof(buf); i++) {
        const uint32_t a = (m68k_addr + i) & 0xFFFFFFu;
        uint8_t b = 0u;
        if (a < 0x400000u) {
            b = a < sys->rom_size ? sys->rom[a] : 0xFFu;
        } else if (a >= 0xE00000u) {
            b = sys->wram[a & 0xFFFFu];
        }
        buf[i] = b;
    }
    if (g_rec != NULL) {
        rec_word(0x53000000u);
        rec_word(m68k_addr);
        rec_word(len);
        rec_bytes(buf, len);
        rb_put32(g_rec + 4u * RB_H_SOURCE_BYTES, rb_be32(g_rec + 4u * RB_H_SOURCE_BYTES) + len);
    }
    return buf;
}

static void rec_bytes(const void *p, uint32_t n) {
    if (g_rec_len + ((n + 3u) & ~3u) > RB_MAX_FILE) {
        g_rec_over = true;
        return;
    }
    memcpy(g_rec + g_rec_len, p, n);
    memset(g_rec + g_rec_len + n, 0, ((n + 3u) & ~3u) - n);
    g_rec_len += (n + 3u) & ~3u;
}

static void rec_word(uint32_t v) {
    uint8_t b[4];
    rb_put32(b, v);
    rec_bytes(b, 4u);
}

static void port_record_write(uint32_t addr, uint32_t value, uint8_t size) {
    if (g_rec != NULL) {
        rec_word(0x57000000u | (uint32_t)size << 16);
        rec_word(addr);
        rec_word(value);
        rb_put32(g_rec + 4u * RB_H_WRITES, rb_be32(g_rec + 4u * RB_H_WRITES) + 1u);
    }
    sor2_vdp_port_write(addr, value, size);
}

/* The state at the start of `frame`: the shadow (equal to md_vdp, checked
 * at the end of every frame) and the decoder's port state. */
static void port_record_begin(unsigned frame) {
    static uint8_t buf[RB_MAX_FILE];
    g_rec = buf;
    g_rec_over = false;
    memset(buf, 0, RB_RECORDS_OFF);
    const vdp_shadow_t *sh = &g_port_shadow;
    const sor2_vdp_port_state_t *ps = sor2_vdp_port_state();
    rb_put32(buf + 4u * RB_H_MAGIC, RB_MAGIC);
    rb_put32(buf + 4u * RB_H_VERSION, RB_VERSION);
    rb_put32(buf + 4u * RB_H_FRAME, frame);
    rb_put32(buf + 4u * RB_H_PORT_ADDR, (uint32_t)ps->addr << 16 | ps->latch);
    rb_put32(buf + 4u * RB_H_PORT_CODE,
             (uint32_t)ps->code << 24 | (uint32_t)ps->pending << 16 | (uint32_t)ps->fill_pending << 8);
    rb_put32(buf + 4u * RB_H_START_HASH, rb_state_hash(sh->vram, sh->cram, sh->vsram, sh->reg));
    memcpy(buf + RB_VRAM_OFF, sh->vram, 0x10000u);
    for (unsigned i = 0; i < 64u; i++) {
        buf[RB_CRAM_OFF + 2u * i] = (uint8_t)(sh->cram[i] >> 8);
        buf[RB_CRAM_OFF + 2u * i + 1u] = (uint8_t)sh->cram[i];
    }
    for (unsigned i = 0; i < 40u; i++) {
        buf[RB_VSRAM_OFF + 2u * i] = (uint8_t)(sh->vsram[i] >> 8);
        buf[RB_VSRAM_OFF + 2u * i + 1u] = (uint8_t)sh->vsram[i];
    }
    memcpy(buf + RB_REG_OFF, sh->reg, 24u);
    g_rec_len = RB_RECORDS_OFF;
}

/* The end of the recorded frame: the file and the host's picture. */
static bool port_record_end(const char *dir, unsigned frame, const md_vdp_t *vdp, uint8_t *rgb) {
    const vdp_shadow_t *sh = &g_port_shadow;
    rec_word(0x45000000u);
    uint8_t *buf = g_rec;
    g_rec = NULL;
    if (g_rec_over) {
        fprintf(stderr, "port-record: frame %u outgrew %u bytes\n", frame, (unsigned)RB_MAX_FILE);
        return false;
    }
    rb_put32(buf + 4u * RB_H_FILE_SIZE, g_rec_len);
    rb_put32(buf + 4u * RB_H_END_HASH, rb_state_hash(sh->vram, sh->cram, sh->vsram, sh->reg));
    char path[4096];
    snprintf(path, sizeof path, "%s/port-%u.bin", dir, frame);
    FILE *f = fopen(path, "wb");
    if (f == NULL || fwrite(buf, 1, g_rec_len, f) != g_rec_len || fclose(f) != 0) {
        perror(path);
        return false;
    }
    md_render_frame_opts(vdp, rgb, false);
    snprintf(path, sizeof path, "%s/host-%u.ppm", dir, frame);
    f = fopen(path, "wb");
    const size_t n = (size_t)md_vdp_width(vdp) * md_vdp_height(vdp) * 3u;
    if (f == NULL || fprintf(f, "P6\n%u %u\n255\n", md_vdp_width(vdp), md_vdp_height(vdp)) < 0 ||
        fwrite(rgb, 1, n, f) != n || fclose(f) != 0) {
        perror(path);
        return false;
    }
    printf("port-record: frame %u, %u bytes, %u writes, %u source bytes\n", frame, (unsigned)g_rec_len,
           (unsigned)rb_be32(buf + 4u * RB_H_WRITES), (unsigned)rb_be32(buf + 4u * RB_H_SOURCE_BYTES));
    return true;
}

/* PORT_CHECK_RUNS=1: the decoder as the Saturn slice drives it, runs on
 * and the data port's own address through sor2_vdp_port_data
 * (sor2_sat_io.c's sor2_dev_write); flushed before each frame's compare. */
static bool g_port_runs;

static void port_check_write(uint32_t addr, uint32_t value, uint8_t size) {
    if (size == 2u && (addr & 0xFFFFFFu) == 0xC00000u) {
        sor2_vdp_port_data((uint16_t)value);
    } else {
        sor2_vdp_port_write(addr, value, size);
    }
}

static void port_check_read(uint32_t addr, uint8_t size) {
    (void)size;
    if ((addr & 0x1Fu) >= 0x04u) {
        g_port_status_reads++;
        if (g_rec != NULL) rec_word(0x52000000u);
        (void)sor2_vdp_port_status();
    } else {
        g_port_data_reads++;
    }
}
#endif
#ifdef MDRT_WHOLE_RUN
/*
 * The host whole-game run of SoR2's lifted code (tests/parity/
 * sor2_native_run.c includes this file): called before each frame's step
 * (`frame` counts from 1) and once after the last; false ends the run.
 */
bool mdrt_whole_tick(md_system_t *sys, unsigned frame);
bool mdrt_whole_end(md_system_t *sys, unsigned frame);
#endif
#ifdef MDRT_ENABLE_AOT
extern uint32_t m68k_aot_run(m68k_t *cpu, uint32_t max_cycles);
/* The m68k_timing_t mode the translated code was generated for (EXP-0035). */
extern const uint8_t m68k_aot_timing;
#endif
#ifdef MDRT_NATIVE_SOR2
/* The second game's native routines (tools/host_ref/sor2_lifted_seed/sor2, EXP-0043). */
#include "../sor2_lifted_seed/sor2/sor2.h"
#ifdef MDRT_STEP_HIST
extern bool mdrt_step_hist_on;
extern uint32_t mdrt_step_hist[3][0x200000];
#endif
#endif
#ifdef MDRT_TEST_POINTS
/*
 * Static test points for transfer timing (EXP-0035): a C file written by
 * tools.host_ref.m68k.test_points for the ROM, linked in when this is defined. Without
 * it a transfer run has no static test points.
 */
extern const uint32_t mdrt_test_points[];
extern const uint32_t mdrt_test_point_count;
#endif

static bool
write_ppm(const char *run_dir, unsigned frame, const md_vdp_t *vdp, const uint8_t *rgb)
{
    char path[4096];
    int len = snprintf(path, sizeof(path), "%s/frame-%06u.ppm", run_dir, frame);
    if (len < 0 || (size_t)len >= sizeof(path)) {
        return false;
    }

    FILE *out = fopen(path, "wb");
    if (out == NULL) {
        perror(path);
        return false;
    }

    uint16_t width = md_vdp_width(vdp);
    uint16_t height = md_vdp_height(vdp);
    size_t pixel_bytes = (size_t)width * (size_t)height * 3u;
    bool ok = fprintf(out, "P6\n%u %u\n255\n", width, height) > 0;
    if (ok && fwrite(rgb, 1, pixel_bytes, out) != pixel_bytes) {
        ok = false;
    }
    if (fclose(out) != 0) {
        ok = false;
    }
    return ok;
}

static uint8_t *
load_rom(const char *path, uint32_t *out_size)
{
    struct stat st;
    if (stat(path, &st) != 0) {
        perror(path);
        return NULL;
    }
    if (!S_ISREG(st.st_mode) || st.st_size <= 0 || st.st_size > 4 * 1024 * 1024) {
        fprintf(stderr, "Unsupported ROM file size: %s\n", path);
        return NULL;
    }

    size_t size = (size_t)st.st_size;
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        perror(path);
        return NULL;
    }
    uint8_t *buf = malloc(size);
    if (buf == NULL) {
        fclose(fp);
        fputs("Out of memory loading ROM\n", stderr);
        return NULL;
    }
    if (fread(buf, 1, size, fp) != size) {
        perror(path);
        free(buf);
        fclose(fp);
        return NULL;
    }
    fclose(fp);
    *out_size = (uint32_t)size;
    return buf;
}

/*
 * Sound event log for EXP-0028: YM2612 port writes (ports 0-3) and SN76489
 * writes (port 4) as the bus makes them, merged each frame with the modelled
 * DAC writes (port 5, the value the Z80 driver writes to register $2A).
 */
typedef struct {
    int64_t mclk;
    uint32_t seq;
    uint8_t port;
    uint8_t value;
} sound_event_t;

static sound_event_t *g_sound;
static size_t g_sound_count;
static size_t g_sound_cap;

static void sound_push(int64_t mclk, uint8_t port, uint8_t value) {
    if (g_sound_count == g_sound_cap) {
        g_sound_cap = g_sound_cap ? 2u * g_sound_cap : 4096u;
        g_sound = realloc(g_sound, g_sound_cap * sizeof(*g_sound));
        if (g_sound == NULL) {
            fputs("Out of memory logging sound\n", stderr);
            exit(EXIT_FAILURE);
        }
    }
    g_sound[g_sound_count] = (sound_event_t){ mclk, (uint32_t)g_sound_count, port, value };
    g_sound_count++;
}

/* md_system_t sound_write callback; ctx is the system. */
static void sound_write(void *ctx, uint8_t port, uint8_t value) {
    if (port == MD_SOUND_DAC_REQUEST) {
        return; /* the log has the modelled DAC samples (port 5) instead */
    }
    sound_push(md_system_abs_mclk((const md_system_t *)ctx), port, value);
}

static int sound_cmp(const void *a, const void *b) {
    const sound_event_t *x = a;
    const sound_event_t *y = b;
    if (x->mclk != y->mclk) return x->mclk < y->mclk ? -1 : 1;
    /* Same time: bus writes before DAC writes, otherwise in arrival order. */
    const int xd = x->port == 5u;
    const int yd = y->port == 5u;
    if (xd != yd) return xd - yd;
    return x->seq < y->seq ? -1 : (x->seq > y->seq ? 1 : 0);
}

/* Append this frame's DAC writes, then write all events in time order. */
static void sound_flush(md_system_t *sys, FILE *out) {
    md_dac_write_t writes[512];
    size_t n;
    while ((n = md_system_dac_drain(sys, writes, 512u)) != 0u) {
        for (size_t w = 0; w < n; w++) {
            sound_push(writes[w].mclk, 5u, writes[w].value);
        }
    }
    qsort(g_sound, g_sound_count, sizeof(*g_sound), sound_cmp);
    for (size_t i = 0; i < g_sound_count; i++) {
        fprintf(out, "%lld %u %02X\n", (long long)g_sound[i].mclk,
                g_sound[i].port, g_sound[i].value);
    }
    g_sound_count = 0;
}

/*
 * Sound bus write log (EXP-0049, --bus-log FILE): every 68000 write to the
 * Z80 area ($A00000-$A0FFFF: Z80 RAM, the YM2612), the Z80 bus request and
 * reset registers ($A11100, $A11200) and the PSG ($C00010-$C00017 and its
 * mirrors), as the bus receives it. One line per frame: the frame, the
 * number of such writes, and FNV-1a 64 hashes of the sequence of (address,
 * size, value), of (address, size, value, 68000 cycle time at the access),
 * of (address, size, value, time since the frame's first such write), and
 * of the whole run's (address, size, value) sequence so far.
 * With --bus-log-frames FIRST LAST, those frames' writes are also listed,
 * one line each: "W FRAME CYCLES ADDRESS SIZE VALUE".
 */
static FILE *g_bus_fp;
static unsigned g_bus_first = 1u;
static unsigned g_bus_last;
static unsigned g_bus_frame;
static uint64_t g_bus_count;
static uint64_t g_bus_seq;
static uint64_t g_bus_timed;
static uint64_t g_bus_rel;
static uint64_t g_bus_cum = UINT64_C(14695981039346656037); /* never reset */
static uint64_t g_bus_t0;
static m68k_bus_t g_bus_inner;
static const m68k_t *g_bus_cpu;

static bool bus_is_sound(uint32_t a) {
    a &= 0xFFFFFFu;
    return (a >= 0xA00000u && a <= 0xA0FFFFu) || (a & ~1u) == 0xA11100u || (a & ~1u) == 0xA11200u ||
           ((a & 0xE700E0u) == 0xC00000u && (a & 0x18u) == 0x10u);
}

static uint64_t bus_fnv(uint64_t h, uint64_t v, unsigned bytes) {
    for (unsigned i = 0; i < bytes; i++) {
        h = (h ^ ((v >> (8u * i)) & 0xFFu)) * UINT64_C(1099511628211);
    }
    return h;
}

static void bus_note(uint32_t addr, unsigned size, uint32_t val) {
    const uint32_t a = addr & 0xFFFFFFu;
    if (!bus_is_sound(a)) return;
    const uint64_t now = m68k_now(g_bus_cpu);
    g_bus_count++;
    const uint64_t key = (uint64_t)a | ((uint64_t)size << 24) | ((uint64_t)val << 32);
    g_bus_seq = bus_fnv(g_bus_seq, key, 8u);
    g_bus_cum = bus_fnv(g_bus_cum, key, 8u);
    g_bus_timed = bus_fnv(bus_fnv(g_bus_timed, key, 8u), now, 8u);
    if (g_bus_count == 1u) g_bus_t0 = now;
    g_bus_rel = bus_fnv(bus_fnv(g_bus_rel, key, 8u), now - g_bus_t0, 8u);
    if (g_bus_frame >= g_bus_first && g_bus_frame <= g_bus_last) {
        fprintf(g_bus_fp, "W %u %llu %06X %u %0*X\n", g_bus_frame, (unsigned long long)now, a, size,
                (int)(2u * size), val);
    }
}

static void bus_frame_start(unsigned frame) {
    g_bus_frame = frame;
    g_bus_count = 0u;
    g_bus_seq = UINT64_C(14695981039346656037);
    g_bus_timed = g_bus_seq;
    g_bus_rel = g_bus_seq;
}

static void bus_frame_end(void) {
    fprintf(g_bus_fp, "%u %llu %016llx %016llx %016llx %016llx\n", g_bus_frame, (unsigned long long)g_bus_count,
            (unsigned long long)g_bus_seq, (unsigned long long)g_bus_timed, (unsigned long long)g_bus_rel,
            (unsigned long long)g_bus_cum);
}

static void bus_write8(void *ctx, uint32_t addr, uint8_t val) {
    bus_note(addr, 1u, val);
    g_bus_inner.write8(ctx, addr, val);
}

static void bus_write16(void *ctx, uint32_t addr, uint16_t val) {
    bus_note(addr, 2u, val);
    g_bus_inner.write16(ctx, addr, val);
}

static void bus_write32(void *ctx, uint32_t addr, uint32_t val) {
    bus_note(addr, 4u, val);
    g_bus_inner.write32(ctx, addr, val);
}

/*
 * Sound request soak (EXP-0049, --snd-inject FIRST EVERY COUNT): before
 * frames FIRST, FIRST + EVERY, ... (COUNT of them) are stepped, call the
 * sound driver's request entry with D0 = 0, 1, ... COUNT - 1 through
 * m68k_call, as a native routine would. The entry saves and restores every
 * other register and SR; D0 is put back afterwards, so the game's own code
 * sees no register changed. --snd-base N starts the numbers at N;
 * --snd-list FILE requests the numbers listed there (hex) in order instead.
 * Streets of Rage 1's entry takes the number in D7 (its game-side queue).
 */
enum { SND_REQUEST_ENTRY = 0x040008u, SND_REQUEST_ENTRY_SOR1 = 0x01069Eu };

#ifdef MDRT_TRACE_HOOK
/*
 * Executed-address coverage (EXP-0049, --pc-cover FILE): one bit per even
 * address below $400000 for every instruction start the interpreter's hook
 * reports, and for the instructions m68k_call runs for --snd-inject (seen
 * through a stand-in translated runner that runs nothing). Written as
 * "PC 1" lines, the format of the sizing counts files.
 */
static uint8_t *g_cover;
/* --pc-first FILE (M2.2a): the frame each instruction start first ran ("PC FRAME"). */
static uint32_t *g_first;
static unsigned g_cover_frame;
static void cover_mark(uint32_t pc) {
    pc &= 0xFFFFFFu;
    if (g_cover != NULL && pc < 0x400000u) g_cover[pc >> 4] |= (uint8_t)(1u << ((pc >> 1) & 7u));
    if (g_first != NULL && pc < 0x400000u && g_first[pc >> 1] == 0u) g_first[pc >> 1] = g_cover_frame;
}
static uint32_t cover_probe(m68k_t *cpu, uint32_t max_cycles) {
    (void)max_cycles;
    cover_mark(cpu->pc);
    return 0u;
}
#endif

#ifdef MDRT_TRACE_HOOK
/*
 * Instruction trace for EXP-0019: with MDRT_TRACE_FILE, MDRT_TRACE_FIRST and
 * MDRT_TRACE_LAST set, log "PC MCLK" per instruction for those frames.
 */
static const md_system_t *g_trace_sys;
static FILE *g_trace_fp;
static unsigned g_trace_frame;
static unsigned g_trace_first;
static unsigned g_trace_last;

/*
 * Access log for EXP-0037 (--access-log FILE FIRST LAST): 9-byte records
 * {u32 pc, u32 addr, u8 kind}, little-endian, for frames FIRST..LAST.
 * kind 0: instruction start; addr holds the low 32 bits of the 68000 cycle
 * count. kind 1/2: a data read/write at or above $A00000 (work RAM, Z80
 * area, I/O, VDP) by the instruction at pc; addr bits 0-23 hold the address
 * and bits 24-31 the access size in bytes. kind 3: frame start, pc = frame.
 * kind 4 (M2.1a): a cartridge data read, as kind 1 (inside a native
 * routine, pc is its entry); instruction fetches are not logged.
 * Work RAM accesses leave the CPU's inline path so the bus sees them all.
 * Interpreter builds only: translated code bypasses these callbacks.
 */
static FILE *g_acc_fp;
static unsigned g_acc_first;
static unsigned g_acc_last;
static uint32_t g_acc_pc;
static m68k_bus_t g_acc_bus;

static void acc_put(uint32_t pc, uint32_t addr, uint8_t kind) {
    if (g_acc_fp == NULL || g_trace_frame < g_acc_first || g_trace_frame > g_acc_last) {
        return;
    }
    const uint8_t rec[9] = {
        (uint8_t)pc, (uint8_t)(pc >> 8), (uint8_t)(pc >> 16), (uint8_t)(pc >> 24),
        (uint8_t)addr, (uint8_t)(addr >> 8), (uint8_t)(addr >> 16), (uint8_t)(addr >> 24),
        kind,
    };
    if (fwrite(rec, 1, sizeof(rec), g_acc_fp) != sizeof(rec)) {
        perror("access log");
        exit(EXIT_FAILURE);
    }
}

static void acc_data(uint32_t addr, uint32_t size, uint8_t kind) {
    const uint32_t a = addr & 0xFFFFFFu;
    if (a >= 0xA00000u) {
        acc_put(g_acc_pc, (size << 24) | a, kind);
    }
}

static uint8_t acc_read8(void *ctx, uint32_t addr) {
    acc_data(addr, 1u, 1u);
    return g_acc_bus.read8(ctx, addr);
}
static uint16_t acc_read16(void *ctx, uint32_t addr) {
    acc_data(addr, 2u, 1u);
    return g_acc_bus.read16(ctx, addr);
}
static uint32_t acc_read32(void *ctx, uint32_t addr) {
    acc_data(addr, 4u, 1u);
    return g_acc_bus.read32(ctx, addr);
}
static void acc_write8(void *ctx, uint32_t addr, uint8_t val) {
    acc_data(addr, 1u, 2u);
    g_acc_bus.write8(ctx, addr, val);
}
static void acc_write16(void *ctx, uint32_t addr, uint16_t val) {
    acc_data(addr, 2u, 2u);
    g_acc_bus.write16(ctx, addr, val);
}
static void acc_write32(void *ctx, uint32_t addr, uint32_t val) {
    acc_data(addr, 4u, 2u);
    g_acc_bus.write32(ctx, addr, val);
}

/*
 * Cartridge census for M2.1a (--rom-map PREFIX BOOT_FRAMES). Every cartridge
 * byte gets, per context, a byte of how it was used:
 *   ROMAP_FETCH  instruction fetch            ROMAP_READ   other data read
 *   ROMAP_LZ     read by the LZ decompressor  ROMAP_SND    read by the sound
 *                ($0030C0-$003160)                         driver ($040000-$04FFFF)
 *   ROMAP_DMA    VDP DMA source               ROMAP_DAC    DAC sample (bank window)
 *   ROMAP_SUM    read by the boot checksum loop ($000320-$000343: every
 *                word from $000200 summed against the header's $00018E)
 * The context is 0 up to frame BOOT_FRAMES (boot, title, menus), then the
 * stage from work RAM $FC42 (stage index * 2) as 1-8; 9 when out of range.
 * DMA and LZ events end with the section word ($FC44). PREFIX.map holds the ROMAP_CONTEXTS planes of ROM-size bytes, one after
 * the other. PREFIX.reader holds, per byte, the 24-bit PC of the last data
 * read (0 when none) as a 32-bit little-endian word. PREFIX.events lists
 * DMA from the 68000 bus, DAC plays and LZ calls with their frame and
 * context. Data reads are also access-log records of kind 4 (address below
 * $400000).
 * Streets of Rage 1 (M3.1b-census) differs: the addresses above are SoR2's.
 * Its context is the stage in $FFFF02 plus 1 while the mode ($FFFF00) is $28 or
 * $2A (the stage's art is loaded) or $14 to $1A, 9 in the two endings ($1C-$1E, $24-$26) and 0 in any other;
 * BOOT_FRAMES is not used. Its unpackers are ROMAP_LZ and log one event per
 * stream started, "nem", "eni" or "kos", with the frame, context, source and
 * destination ($0 for Nemesis) and Enigma's added word; "snd" logs each sound
 * number the driver takes from its queue ($072D26). "vint" logs a VBlank
 * handler that took 100,000 cycles or more, or that found $FFFA00 clear and
 * skipped the game's work: its cycles (hex) and 1 for a skip.
 */
enum {
    ROMAP_FETCH = 0x01u, ROMAP_READ = 0x02u, ROMAP_LZ = 0x04u, ROMAP_SND = 0x08u,
    ROMAP_DMA = 0x10u, ROMAP_DAC = 0x20u, ROMAP_SUM = 0x40u,
    SUM_FIRST = 0x000320u, SUM_END = 0x000344u,
    ROMAP_CONTEXTS = 10u,
    LZ_ENTRY = 0x0030C0u, LZ_RTS = 0x003160u,
    SND_FIRST = 0x040000u, SND_END = 0x050000u,
    S1_NEM = 0x0081AEu, S1_NEM_END = 0x0082D2u, S1_ENI = 0x0082D6u, S1_ENI_END = 0x008454u,
    S1_CUE = 0x0084D0u, S1_CUE_END = 0x008592u, S1_KOS = 0x0085A2u, S1_KOS_END = 0x008642u,
    S1_SUM = 0x000336u, S1_SUM_END = 0x00034Au,
    S1_REQUEST = 0x072D26u, S1_VINT = 0x019D16u, S1_VINT_END = 0x01A0AEu, S1_VINT_LONG = 100000u, S1_SND_FIRST = 0x072800u,
    STAGE_WORD = 0xFC42u,
    SECTION_WORD = 0xFC44u,
};
static uint8_t *g_romap;      /* ROMAP_CONTEXTS * g_romap_size */
static uint32_t *g_romap_reader;
static uint32_t g_romap_size;
static unsigned g_romap_boot;
static FILE *g_romap_events;
static const md_system_t *g_romap_sys;
static uint32_t g_lz_a0, g_lz_a1, g_lz_sp;
static bool g_lz_open;
static bool g_romap_sor1;
static uint64_t g_vint_start;
static bool g_vint_skips;

static unsigned romap_context(void) {
    if (g_romap_sor1) {
        const uint8_t *w = g_romap_sys->wram;
        const unsigned mode = w[0xFF01];
        if ((mode >= 0x14u && mode <= 0x1Au) || mode == 0x28u || mode == 0x2Au) return w[0xFF03] < 8u ? w[0xFF03] + 1u : 9u;
        return mode == 0x1Cu || mode == 0x1Eu || mode == 0x24u || mode == 0x26u ? 9u : 0u;
    }
    if (g_trace_frame <= g_romap_boot) return 0u;
    const uint8_t *w = g_romap_sys->wram;
    const unsigned stage = ((unsigned)w[STAGE_WORD] << 8 | w[STAGE_WORD + 1u]) / 2u + 1u;
    return stage >= 1u && stage <= 8u ? stage : 9u;
}

static unsigned romap_section(void) {
    const uint8_t *w = g_romap_sys->wram;
    return (unsigned)w[SECTION_WORD] << 8 | w[SECTION_WORD + 1u];
}

static void romap_mark(uint32_t addr, uint32_t size, uint8_t kind) {
    const unsigned ctx = romap_context();
    for (uint32_t i = 0; i < size; i++) {
        const uint32_t a = addr + i;
        if (a < g_romap_size) g_romap[ctx * g_romap_size + a] |= kind;
    }
}

static void romap_rom_read(const m68k_t *cpu, uint32_t addr, uint32_t size) {
    /* A native routine's reads count as its entry's; 68000 code's as the
     * instruction's own PC (cpu->pc is past the extension words by now). */
    const uint32_t at = cpu->native_active != 0u ? cpu->native_active : g_acc_pc;
    if (g_acc_fp != NULL) acc_put(at, (size << 24) | (addr & 0xFFFFFFu), 4u);
    if (g_romap == NULL) return;
    uint8_t kind = ROMAP_READ;
    if (g_romap_sor1) {
        if ((at >= S1_NEM && at < S1_NEM_END) || (at >= S1_ENI && at < S1_ENI_END) ||
            (at >= S1_CUE && at < S1_CUE_END) || (at >= S1_KOS && at < S1_KOS_END)) {
            kind = ROMAP_LZ;
        } else if (at >= S1_SND_FIRST) {
            kind = ROMAP_SND;
        } else if (at >= S1_SUM && at < S1_SUM_END) {
            kind = ROMAP_SUM;
        }
    } else if (at >= SUM_FIRST && at < SUM_END) {
        kind = ROMAP_SUM;
    } else if (at >= LZ_ENTRY && at <= LZ_RTS) {
        kind = ROMAP_LZ;
    } else if (at >= SND_FIRST && at < SND_END) {
        kind = ROMAP_SND;
    }
    romap_mark(addr, size, kind);
    for (uint32_t i = 0; kind != ROMAP_SUM && i < size; i++) {
        if (addr + i < g_romap_size) g_romap_reader[addr + i] = at;
    }
}

static void romap_rom_fetch(uint32_t addr, uint32_t size) {
    romap_mark(addr, size, ROMAP_FETCH);
}

/*
 * Per-frame check of the sprite table (link order) for a dynamic art window:
 * the cells the sprites there draw against the distinct tiles they use. A
 * frame whose pieces share tiles would need more VDP1 pattern bytes than
 * its art. Window 0 is VRAM $3000 (player 1's frame art: "sat" events and
 * "sat-total", M2.1a), window 1 $AA00 (the large objects' art: "sat2" and
 * "sat2-total", M2.1b). An event is written when the two differ.
 */
enum { ROMAP_ART_VRAM = 0x3000u, ROMAP_OBJ_VRAM = 0xAA00u };
typedef struct {
    uint16_t vram;
    const char *name;
    uint32_t art_tiles; /* tiles of the last DMA to the window */
    uint64_t frames, cells, tiles, shared_frames;
} romap_window_t;
static romap_window_t g_sat_win[2] = { { ROMAP_ART_VRAM, "sat", 0u, 0u, 0u, 0u, 0u },
                                       { ROMAP_OBJ_VRAM, "sat2", 0u, 0u, 0u, 0u, 0u } };

static void romap_window(const md_system_t *sys, romap_window_t *win) {
    if (win->art_tiles == 0u) return;
    const md_vdp_t *vdp = &sys->vdp;
    const uint16_t satb = md_vdp_satb(vdp);
    const unsigned max_sat = (vdp->reg[12] & 0x01u) ? 80u : 64u;
    const unsigned first = win->vram / 32u;
    uint8_t used[256] = {0};
    unsigned idx = 0u, count = 0u, cells = 0u, tiles = 0u;
    do {
        const uint8_t *e = vdp->vram + ((satb + idx * 8u) & 0xFFFFu);
        const unsigned w = ((e[2] >> 2) & 3u) + 1u, h = (e[2] & 3u) + 1u;
        const unsigned tile = ((unsigned)(e[4] & 7u) << 8) | e[5];
        if (tile >= first && tile < first + win->art_tiles) {
            cells += w * h;
            for (unsigned t = tile; t < tile + w * h; t++) {
                const unsigned k = t - first;
                if (k < 256u && !used[k]) {
                    used[k] = 1u;
                    tiles++;
                }
            }
        }
        idx = e[3] & 0x7Fu;
    } while (idx != 0u && idx < max_sat && ++count < max_sat);
    if (cells == 0u) return;
    win->frames++;
    win->cells += cells;
    win->tiles += tiles;
    if (cells != tiles) {
        win->shared_frames++;
        fprintf(g_romap_events, "%s %u %u %u %u\n", win->name, g_trace_frame, romap_context(), cells, tiles);
    }
}

static void romap_frame(const md_system_t *sys) {
    if (g_romap_events == NULL || g_romap_sor1) return; /* the windows are SoR2's */
    for (unsigned i = 0; i < 2u; i++) romap_window(sys, &g_sat_win[i]);
}

static void romap_dma(uint32_t src, uint32_t bytes, uint8_t code, uint16_t dst) {
    for (unsigned i = 0; i < 2u; i++) {
        if (dst == g_sat_win[i].vram && (code & 0x0Fu) == 0x01u) g_sat_win[i].art_tiles = bytes / 32u;
    }
    if (g_romap_events != NULL) {
        fprintf(g_romap_events, "dma %u %u %06X %u %02X %04X %u\n", g_trace_frame, romap_context(),
                (unsigned)src, (unsigned)bytes, (unsigned)code, (unsigned)dst, romap_section());
    }
    if (src >= 0x400000u || g_romap == NULL) return;
    /* The source steps within its 128 KiB window. */
    const uint32_t window = src & ~0x1FFFFu;
    uint32_t lo = src & 0x1FFFFu;
    for (uint32_t left = bytes; left != 0u;) {
        uint32_t run = 0x20000u - lo;
        if (run > left) run = left;
        romap_mark(window | lo, run, ROMAP_DMA);
        left -= run;
        lo = 0u;
    }
}

static void romap_dac(uint32_t addr, uint32_t len) {
    if (g_romap_events != NULL) {
        fprintf(g_romap_events, "dac %u %u %06X %u\n", g_trace_frame, romap_context(), (unsigned)addr,
                (unsigned)len);
    }
    if (g_romap != NULL) romap_mark(addr, len, ROMAP_DAC);
}

static void romap_lz_done(const m68k_t *cpu) {
    fprintf(g_romap_events, "lz %u %u %06X %u %06X %u %u\n", g_trace_frame, romap_context(),
            (unsigned)(g_lz_a0 & 0xFFFFFFu), (unsigned)(cpu->a[0] - g_lz_a0),
            (unsigned)(g_lz_a1 & 0xFFFFFFu), (unsigned)(cpu->a[1] - g_lz_a1), romap_section());
    g_lz_open = false;
}

static void romap_native(const m68k_t *cpu, uint32_t entry, bool done) {
    if (g_romap_events == NULL || entry != LZ_ENTRY) return;
    if (!done) {
        /* The native's entry is the call's: the 68000 RTS, if it hands off,
         * runs with the stack as it was before the call pushed. */
        g_lz_a0 = cpu->a[0];
        g_lz_a1 = cpu->a[1];
        g_lz_sp = cpu->a[7] - 4u;
        g_lz_open = true;
    } else if (g_lz_open) {
        romap_lz_done(cpu);
    }
}

static void romap_sor1_insn(const m68k_t *cpu, uint32_t pc) {
    const char *name = NULL;
    uint32_t dst = 0u, base = 0u;
    if (pc == S1_REQUEST) {
        fprintf(g_romap_events, "snd %u %u %02X\n", g_trace_frame, romap_context(), (unsigned)(cpu->d[0] & 0xFFu));
        return;
    }
    if (pc == S1_VINT) {
        g_vint_start = cpu->cycles;
        g_vint_skips = g_romap_sys->wram[0xFA00] == 0u;
        return;
    }
    if (pc == S1_VINT_END) {
        const uint64_t took = cpu->cycles - g_vint_start;
        if (took >= S1_VINT_LONG || g_vint_skips) {
            fprintf(g_romap_events, "vint %u %u %X %u\n", g_trace_frame, romap_context(), (unsigned)took,
                    g_vint_skips ? 1u : 0u);
        }
        return;
    }
    if (pc == S1_NEM || pc == S1_CUE) {
        name = "nem";
    } else if (pc == S1_ENI) {
        name = "eni";
        base = cpu->d[0] & 0xFFFFu;
    } else if (pc == S1_KOS) {
        name = "kos";
    }
    if (name == NULL) return;
    if (name[0] != 'n') dst = cpu->a[1] & 0xFFFFFFu;
    fprintf(g_romap_events, "%s %u %u %06X %06X %04X\n", name, g_trace_frame, romap_context(),
            (unsigned)(cpu->a[0] & 0xFFFFFFu), (unsigned)dst, (unsigned)base);
}

static void romap_insn(const m68k_t *cpu) {
    if (g_romap_events == NULL) return;
    const uint32_t pc = cpu->pc & 0xFFFFFFu;
    if (g_romap_sor1) {
        romap_sor1_insn(cpu, pc);
        return;
    }
    if (pc == LZ_ENTRY) {
        if (g_lz_open && cpu->a[0] != g_lz_a0) { /* not a declined native's own call */
            fprintf(g_romap_events, "lz-nested %u %u %06X\n", g_trace_frame, romap_context(),
                    (unsigned)(g_lz_a0 & 0xFFFFFFu));
        }
        g_lz_a0 = cpu->a[0];
        g_lz_a1 = cpu->a[1];
        g_lz_sp = cpu->a[7];
        g_lz_open = true;
    } else if (pc == LZ_RTS && g_lz_open && cpu->a[7] == g_lz_sp) {
        romap_lz_done(cpu);
    }
}

static bool romap_write(const char *prefix) {
    char path[4096];
    bool ok = true;
    snprintf(path, sizeof(path), "%s.map", prefix);
    FILE *f = fopen(path, "wb");
    if (f == NULL || fwrite(g_romap, 1u, (size_t)ROMAP_CONTEXTS * g_romap_size, f) !=
                         (size_t)ROMAP_CONTEXTS * g_romap_size) {
        perror(path);
        ok = false;
    }
    if (f != NULL && fclose(f) != 0) ok = false;
    snprintf(path, sizeof(path), "%s.reader", prefix);
    f = fopen(path, "wb");
    for (uint32_t a = 0; f != NULL && a < g_romap_size; a++) {
        const uint32_t v = g_romap_reader[a];
        const uint8_t le[4] = {(uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24)};
        if (fwrite(le, 1u, 4u, f) != 4u) {
            perror(path);
            ok = false;
            break;
        }
    }
    if (f == NULL || fclose(f) != 0) ok = false;
    if (g_romap_events != NULL) {
        for (unsigned i = 0; i < 2u; i++) {
            const romap_window_t *w = &g_sat_win[i];
            fprintf(g_romap_events, "%s-total %llu frames %llu cells %llu tiles %llu shared\n", w->name,
                    (unsigned long long)w->frames, (unsigned long long)w->cells,
                    (unsigned long long)w->tiles, (unsigned long long)w->shared_frames);
        }
        if (fclose(g_romap_events) != 0) ok = false;
    }
    return ok;
}

void mdrt_trace_insn(const m68k_t *cpu) {
    if (g_trace_fp != NULL && g_trace_frame >= g_trace_first && g_trace_frame <= g_trace_last) {
        fprintf(g_trace_fp, "%06X %lld\n", cpu->pc & 0xFFFFFFu,
                (long long)md_system_frame_mclk(g_trace_sys));
    }
    g_acc_pc = cpu->pc & 0xFFFFFFu;
    acc_put(g_acc_pc, (uint32_t)m68k_now(cpu), 0u);
    cover_mark(cpu->pc);
    romap_insn(cpu);
}
#endif

#ifdef MDRT_PROFILE
/* Host profiling counts events only; the Saturn port supplies a clock. */
uint16_t mdrt_profile_now(void) { return 0u; }
#endif

/*
 * EXP-0097: sprites in the link order (from VRAM at the sprite table base)
 * with x position 0 and a y position on screen, the Genesis's sprite
 * masking case.
 */
static unsigned census_sat_x0(const md_vdp_t *vdp) {
    const uint16_t satb = md_vdp_satb(vdp);
    const unsigned max_sat = (vdp->reg[12] & 0x01u) ? 80u : 64u;
    unsigned idx = 0u, count = 0u;
    for (unsigned step = 0u; step < max_sat; step++) {
        const uint16_t e = (uint16_t)(satb + idx * 8u);
        const uint16_t y = (uint16_t)(((vdp->vram[e] << 8) | vdp->vram[(uint16_t)(e + 1u)]) & 0x03FFu);
        const uint16_t link = (uint16_t)(vdp->vram[(uint16_t)(e + 3u)] & 0x7Fu);
        const uint16_t x = (uint16_t)(((vdp->vram[(uint16_t)(e + 6u)] << 8) | vdp->vram[(uint16_t)(e + 7u)]) & 0x01FFu);
        if (x == 0u && y >= 128u && y < 352u) count++;
        if (link == 0u || link >= max_sat) break;
        idx = link;
    }
    return count;
}

/* --pad-log: "frame mclk" for each frame's first pad data port read. */
static FILE *s_pad_log;

static void pad_log_write(uint64_t frame, int32_t mclk) {
    fprintf(s_pad_log, "%llu %ld\n", (unsigned long long)frame, (long)mclk);
}

int
main(int argc, char **argv)
{
    const char *wram_trace_path = NULL;
    const char *dac_log_path = NULL;
    const char *frame_stats_path = NULL;
    /* --vdp-census FILE: per-frame VDP use (EXP-0097). */
    const char *vdp_census_path = NULL;
    const char *sound_log_path = NULL;
    const char *timing_stats_path = NULL;
    m68k_timing_t timing = M68K_TIMING_EXACT;
    const char *timing_name = "exact";
    bool cpu_trace = false;
    const char *frame_hash_path = NULL;
    const char *natives_name = NULL;
    bool no_ppm = false;
    /* --ppm-all-sprites: pictures without the per-line sprite limit (EXP-0097). */
    bool ppm_line_limit = true;
    /* --ppm-every N: write one picture every N frames (1: every frame). */
    unsigned ppm_every = 1u;
    /* --wram-final FILE: 64 KiB of work RAM after the last frame. */
    const char *wram_final_path = NULL;
    const char *zram_final_path = NULL; /* M2.1b: the Z80 RAM at the end (DAC tables) */
    const char *vdp_final_path = NULL;
    /* --hold-life: both players' life held full (coverage runs, EXP-0062; P2 M2.2a; SoR1 M3.1b, SoR3 M4.1a). */
    bool hold_life = false;
    /* --script FILE (M2.2a): two-port spans (pad_script.h), run before any on the command line. */
    const char *script_path = NULL;
    /* --lag-free (M2.2a): every logic tick completes inside its video frame (md_system_t). */
    bool lag_free = false;
    bool six_button = false; /* --six-button: such pads in both ports (M4.1a) */
    /* --hold-byte OFFSET FILL (EXP-0070): work RAM byte OFFSET back to FILL
     * after each frame while it is 1 to FILL-1; 0x10000: none. */
    uint32_t hold_byte_off = 0x10000u;
    /* --start-stage N (M2.3-user): after tick 1 (the cold start), SoR2's
     * first-stage option word $FFFD0E = N - 1, as the Saturn's launcher
     * start stage does. SoR1's stage word $FFFF02 whenever its menu opens
     * from the title (M3.3-user, src/sor1/saturn/sor1_sat_user.c); SoR3's stage
     * and section words when its menu's set-up starts (md_start_stage). */
    unsigned start_stage = 0u, stage_mode = 0u;
    uint8_t hold_byte_fill = 0u;
    /* --frame-extra FILE OFFSETS (EXP-0070): per frame, the VDP registers,
     * that frame's YM, PSG and Z80 RAM writes and the listed work RAM bytes. */
    const char *frame_extra_path = NULL;
    /* --frame-lit FILE (INV-005): per frame, how many CRAM colours are not black. */
    const char *frame_lit_path = NULL;
    uint32_t extra_off[16];
    unsigned extra_n = 0u;
    /* Work RAM offset of the lowest stack address (--frame-hash); 0x10000: none. */
    uint32_t stack_floor = 0x10000u;
    /* Work RAM offset the second --frame-hash work RAM hash leaves out; 0x10000: none. */
    uint32_t hash_skip = 0x10000u;
    /* --snd-inject FIRST EVERY COUNT (EXP-0049); COUNT 0: none. */
    unsigned inject_first = 0u;
    unsigned inject_every = 1u;
    unsigned inject_count = 0u;
    unsigned inject_base = 0u; /* --snd-base N: the first number is N */
    /* --snd-list FILE: the numbers to request, in order (hex), instead of a range */
    static uint16_t inject_list[0x10000];
    unsigned inject_list_n = 0u;
    const char *bus_log_path = NULL;
    const char *pad_log_path = NULL;
    /*
     * --no-refresh (EXP-0049): exact timing without the bus refresh delays.
     * A native routine charges each refresh at its deadline, not at the
     * original's next instruction start (m68k.h, EXP-0063), so its device
     * accesses come a few cycles off the 68000 code's, and the timed sound
     * write sequences of a plain and a native run cannot be compared with
     * them on.
     */
    bool no_refresh = false;
#ifdef MDRT_PORT_CHECK
    unsigned port_last = 0u;
    uint64_t port_bytes = 0u;
    const char *rec_dir = NULL;
    unsigned rec_frames[64];
    unsigned rec_n = 0u;
    bool rec_now = false;
#endif
#ifdef MDRT_TRACE_HOOK
    const char *cover_path = NULL;
    const char *first_path = NULL;
    const char *romap_prefix = NULL;
#endif
    for (;;) {
        if (argc > 2 && strcmp(argv[1], "--script") == 0) {
            script_path = argv[2];
            argc -= 2;
            argv += 2;
            continue;
        }
        if (argc > 1 && strcmp(argv[1], "--six-button") == 0) {
            six_button = true;
            argc -= 1;
            argv += 1;
            continue;
        }
        if (argc > 1 && strcmp(argv[1], "--lag-free") == 0) {
            lag_free = true;
            argc -= 1;
            argv += 1;
            continue;
        }
        if (argc > 4 && strcmp(argv[1], "--snd-inject") == 0) {
            inject_first = (unsigned)atoi(argv[2]);
            inject_every = (unsigned)atoi(argv[3]);
            inject_count = (unsigned)atoi(argv[4]);
            if (inject_every == 0u) {
                fputs("--snd-inject: EVERY must be at least 1\n", stderr);
                return EXIT_FAILURE;
            }
            argc -= 4;
            argv += 4;
            continue;
        }
        if (argc > 2 && strcmp(argv[1], "--snd-base") == 0) {
            inject_base = (unsigned)strtoul(argv[2], NULL, 0);
            argc -= 2;
            argv += 2;
            continue;
        }
        if (argc > 2 && strcmp(argv[1], "--snd-list") == 0) {
            FILE *list = fopen(argv[2], "r");
            if (list == NULL) {
                perror(argv[2]);
                return EXIT_FAILURE;
            }
            unsigned v;
            while (inject_list_n < 0x10000u && fscanf(list, "%x", &v) == 1) {
                inject_list[inject_list_n++] = (uint16_t)v;
            }
            fclose(list);
            argc -= 2;
            argv += 2;
            continue;
        }
        if (argc > 1 && strcmp(argv[1], "--no-refresh") == 0) {
            no_refresh = true;
            argc -= 1;
            argv += 1;
            continue;
        }
        if (argc > 2 && strcmp(argv[1], "--pad-log") == 0) {
            pad_log_path = argv[2];
            argc -= 2;
            argv += 2;
            continue;
        }
        if (argc > 2 && strcmp(argv[1], "--bus-log") == 0) {
            bus_log_path = argv[2];
            argc -= 2;
            argv += 2;
            continue;
        }
        if (argc > 3 && strcmp(argv[1], "--bus-log-frames") == 0) {
            g_bus_first = (unsigned)atoi(argv[2]);
            g_bus_last = (unsigned)atoi(argv[3]);
            argc -= 3;
            argv += 3;
            continue;
        }
#ifdef MDRT_TRACE_HOOK
        if (argc > 2 && strcmp(argv[1], "--pc-first") == 0) {
            first_path = argv[2];
            argc -= 2;
            argv += 2;
            continue;
        }
        if (argc > 2 && strcmp(argv[1], "--pc-cover") == 0) {
            cover_path = argv[2];
            argc -= 2;
            argv += 2;
            continue;
        }
#endif
        if (argc > 2 && strcmp(argv[1], "--wram-trace") == 0) {
            wram_trace_path = argv[2];
            argc -= 2;
            argv += 2;
        } else if (argc > 2 && strcmp(argv[1], "--frame-hash") == 0) {
            frame_hash_path = argv[2];
            argc -= 2;
            argv += 2;
        } else if (argc > 1 && strcmp(argv[1], "--ppm-all-sprites") == 0) {
            ppm_line_limit = false;
            argv += 1;
            argc -= 1;
        } else if (argc > 1 && strcmp(argv[1], "--no-ppm") == 0) {
            no_ppm = true;
            argc -= 1;
            argv += 1;
        } else if (argc > 1 && strcmp(argv[1], "--hold-life") == 0) {
            hold_life = true;
            argc -= 1;
            argv += 1;
        } else if (argc > 2 && strcmp(argv[1], "--start-stage") == 0) {
            start_stage = (unsigned)strtoul(argv[2], NULL, 10);
            argc -= 2;
            argv += 2;
        } else if (argc > 3 && strcmp(argv[1], "--hold-byte") == 0) {
            hold_byte_off = (uint32_t)strtoul(argv[2], NULL, 16) & 0xFFFFu;
            hold_byte_fill = (uint8_t)strtoul(argv[3], NULL, 0);
            argc -= 3;
            argv += 3;
        } else if (argc > 3 && strcmp(argv[1], "--frame-extra") == 0) {
            frame_extra_path = argv[2];
            for (char *p = argv[3]; *p != '\0' && extra_n < 16u;) {
                char *end = NULL;
                extra_off[extra_n++] = (uint32_t)strtoul(p, &end, 16) & 0xFFFFu;
                if (end == p) break;
                p = *end == ',' ? end + 1 : end;
            }
            argc -= 3;
            argv += 3;
        } else if (argc > 2 && strcmp(argv[1], "--frame-lit") == 0) {
            frame_lit_path = argv[2];
            argc -= 2;
            argv += 2;
        } else if (argc > 2 && strcmp(argv[1], "--wram-final") == 0) {
            wram_final_path = argv[2];
            argc -= 2;
            argv += 2;
        } else if (argc > 2 && strcmp(argv[1], "--zram-final") == 0) {
            zram_final_path = argv[2];
            argc -= 2;
            argv += 2;
        } else if (argc > 2 && strcmp(argv[1], "--vdp-final") == 0) {
            vdp_final_path = argv[2];
            argc -= 2;
            argv += 2;
        } else if (argc > 2 && strcmp(argv[1], "--ppm-every") == 0) {
            char *end = NULL;
            unsigned long every = strtoul(argv[2], &end, 10);
            if (end == argv[2] || *end != '\0' || every == 0 || every > 1000000ul) {
                fputs("--ppm-every takes a frame count from 1 to 1000000\n", stderr);
                return EXIT_FAILURE;
            }
            ppm_every = (unsigned)every;
            argc -= 2;
            argv += 2;
        } else if (argc > 2 && strcmp(argv[1], "--hash-skip") == 0) {
            hash_skip = (uint32_t)strtoul(argv[2], NULL, 16) & 0xFFFFu;
            argc -= 2;
            argv += 2;
        } else if (argc > 2 && strcmp(argv[1], "--stack-floor") == 0) {
            stack_floor = (uint32_t)strtoul(argv[2], NULL, 16) & 0xFFFFu;
            argc -= 2;
            argv += 2;
        } else if (argc > 2 && strcmp(argv[1], "--natives") == 0) {
            natives_name = argv[2];
            argc -= 2;
            argv += 2;
        } else if (argc > 2 && strcmp(argv[1], "--dac-log") == 0) {
            dac_log_path = argv[2];
            argc -= 2;
            argv += 2;
        } else if (argc > 2 && strcmp(argv[1], "--vdp-census") == 0) {
            vdp_census_path = argv[2];
            argc -= 2;
            argv += 2;
        } else if (argc > 2 && strcmp(argv[1], "--frame-stats") == 0) {
            frame_stats_path = argv[2];
            argc -= 2;
            argv += 2;
        } else if (argc > 2 && strcmp(argv[1], "--sound-log") == 0) {
            sound_log_path = argv[2];
            argc -= 2;
            argv += 2;
        } else if (argc > 2 && strcmp(argv[1], "--timing-stats") == 0) {
            timing_stats_path = argv[2];
            argc -= 2;
            argv += 2;
        } else if (argc > 2 && strcmp(argv[1], "--timing") == 0) {
            timing_name = argv[2];
            if (strcmp(timing_name, "exact") == 0) {
                timing = M68K_TIMING_EXACT;
            } else if (strcmp(timing_name, "bulk") == 0) {
                timing = M68K_TIMING_BULK;
            } else if (strcmp(timing_name, "transfer") == 0) {
                timing = M68K_TIMING_TRANSFER;
            } else {
                fprintf(stderr, "--timing takes exact, bulk or transfer\n");
                return EXIT_FAILURE;
            }
            argc -= 2;
            argv += 2;

#ifdef MDRT_TRACE_HOOK
        } else if (argc > 3 && strcmp(argv[1], "--rom-map") == 0) {
            romap_prefix = argv[2];
            g_romap_boot = (unsigned)atoi(argv[3]);
            argc -= 3;
            argv += 3;
        } else if (argc > 4 && strcmp(argv[1], "--access-log") == 0) {
            g_acc_fp = fopen(argv[2], "wb");
            if (g_acc_fp == NULL) {
                perror(argv[2]);
                return EXIT_FAILURE;
            }
            g_acc_first = (unsigned)atoi(argv[3]);
            g_acc_last = (unsigned)atoi(argv[4]);
            argc -= 4;
            argv += 4;
#endif
#ifdef MDRT_PORT_CHECK
        } else if (argc > 2 && strcmp(argv[1], "--port-check") == 0) {
            port_last = (unsigned)strtoul(argv[2], NULL, 10);
            argc -= 2;
            argv += 2;
        } else if (argc > 3 && strcmp(argv[1], "--port-record") == 0) {
            rec_dir = argv[2];
            for (char *p = argv[3]; *p != '\0' && rec_n < 64u;) {
                rec_frames[rec_n++] = (unsigned)strtoul(p, &p, 10);
                if (*p != ',') break;
                p++;
            }
            argc -= 3;
            argv += 3;
#endif
        } else if (argc > 1 && strcmp(argv[1], "--cpu-trace") == 0) {
            cpu_trace = true;
            argc -= 1;
            argv += 1;
        } else {
            break;
        }
    }
    if (argc < 4 || (argc == 4 && script_path == NULL) ||
        (strcmp(argv[1], "ntsc-u") != 0 && strcmp(argv[1], "ntsc-j") != 0 &&
         strcmp(argv[1], "pal") != 0)) {
        fprintf(stderr,
            "Usage: %s [--script FILE] [--lag-free] [--six-button] [--wram-trace FILE] [--wram-final FILE] [--zram-final FILE] [--vdp-final FILE] [--hold-life] [--start-stage N] [--hold-byte HEX FILL] [--frame-extra FILE HEX,...] [--frame-lit FILE] [--frame-hash FILE [--stack-floor HEX] [--hash-skip HEX]] [--no-ppm | --ppm-every N] [--ppm-all-sprites] [--natives sor2] [--dac-log FILE] [--frame-stats FILE] [--vdp-census FILE] [--timing {exact|bulk|transfer}] [--timing-stats FILE] [--cpu-trace] [--snd-inject FIRST EVERY COUNT [--snd-base N | --snd-list FILE]] [--bus-log FILE [--bus-log-frames FIRST LAST]] [--pad-log FILE] [--pc-cover FILE] [--pc-first FILE] [--rom-map PREFIX BOOT_FRAMES] {ntsc-u|ntsc-j|pal} ROM NEW_RUN_DIR [TICKS:P1[/P2] ...]\n",
            argv[0]);
        return EXIT_FAILURE;
    }
#ifdef MDRT_ENABLE_AOT
    if (m68k_aot_timing != (uint8_t)timing) {
        fprintf(stderr, "translated code was generated for timing %u\n", (unsigned)m68k_aot_timing);
        return EXIT_FAILURE;
    }
#endif

    if (natives_name != NULL) {
#ifdef MDRT_NATIVE_SOR2
        if (strcmp(natives_name, "sor2") != 0) {
            fprintf(stderr, "--natives takes sor2\n");
            return EXIT_FAILURE;
        }
#else
        fputs("--natives needs a -DMDRT_NATIVE_SOR2 build\n", stderr);
        return EXIT_FAILURE;
#endif
    }
    FILE *frame_hash = NULL;
    if (frame_hash_path != NULL) {
        frame_hash = fopen(frame_hash_path, "w");
        if (frame_hash == NULL) {
            perror(frame_hash_path);
            return EXIT_FAILURE;
        }
    }

    bool is_japan = strcmp(argv[1], "ntsc-j") == 0;
    const char *rom_path = argv[2];
    const char *run_dir = argv[3];
    FILE *wram_trace = NULL;
    FILE *dac_log = NULL;
    FILE *frame_stats = NULL;
    if (frame_stats_path != NULL) {
#ifdef MDRT_PROFILE
        frame_stats = fopen(frame_stats_path, "w");
        if (frame_stats == NULL) {
            perror(frame_stats_path);
            return EXIT_FAILURE;
        }
        /* Per-frame event counts for cost attribution (EXP-0025). */
        fputs("frame,insns,cycles,runs,aot_calls,idle_calls,step_calls,irqs,"
              "aot_insns,idle_insns,step_insns,vdp_data,vdp_ctrl,vdp_active,dma_bytes,"
              "native_calls,call_interp_insns,call_aot_insns\n", frame_stats);
#else
        fputs("--frame-stats needs a -DMDRT_PROFILE build\n", stderr);
        return EXIT_FAILURE;
#endif
    }
    FILE *timing_stats = NULL;
    if (timing_stats_path != NULL) {
#ifdef MDRT_ENABLE_AOT
        fputs("--timing-stats needs the interpreter build\n", stderr);
        return EXIT_FAILURE;
#else
        timing_stats = fopen(timing_stats_path, "w");
        if (timing_stats == NULL) {
            perror(timing_stats_path);
            return EXIT_FAILURE;
        }
#endif
    }
    FILE *sound_log = NULL;
    if (sound_log_path != NULL) {
        if (dac_log_path != NULL) {
            fputs("--sound-log and --dac-log both drain the DAC writes\n", stderr);
            return EXIT_FAILURE;
        }
        sound_log = fopen(sound_log_path, "w");
        if (sound_log == NULL) {
            perror(sound_log_path);
            return EXIT_FAILURE;
        }
    }
    if (dac_log_path != NULL) {
        dac_log = fopen(dac_log_path, "w");
        if (dac_log == NULL) {
            perror(dac_log_path);
            return EXIT_FAILURE;
        }
    }
    if (wram_trace_path != NULL) {
        wram_trace = fopen(wram_trace_path, "wb");
        if (wram_trace == NULL) {
            perror(wram_trace_path);
            return EXIT_FAILURE;
        }
    }

    uint32_t rom_size = 0;
    uint8_t *rom = load_rom(rom_path, &rom_size);
    const md_hold_life_fn hold_life_fn = rom == NULL ? NULL : md_hold_life_for(rom, rom_size);
    if (rom != NULL && hold_life && hold_life_fn == NULL) {
        fputs("--hold-life: SoR1, SoR2 and SoR3 cartridges only\n", stderr);
        free(rom);
        return EXIT_FAILURE;
    }
    /* Both read or call the game's own addresses, known for SoR1 and SoR2. */
    bool own_addresses = inject_count != 0u;
#ifdef MDRT_TRACE_HOOK
    own_addresses = own_addresses || romap_prefix != NULL;
#endif
    if (rom != NULL && own_addresses && !md_rom_is(rom, rom_size, MD_CODE_SOR1) &&
        !md_rom_is(rom, rom_size, MD_CODE_SOR2)) {
        fputs("--snd-inject and --rom-map: SoR1 and SoR2 cartridges only\n", stderr);
        free(rom);
        return EXIT_FAILURE;
    }
    if (rom != NULL && ((start_stage != 0u && hold_life_fn == NULL) ||
                        (natives_name != NULL && !md_rom_is(rom, rom_size, MD_CODE_SOR2)))) {
        fputs("--start-stage: SoR1, SoR2 and SoR3 cartridges only; --natives sor2: SoR2 only\n", stderr);
        free(rom);
        return EXIT_FAILURE;
    }
    if (rom == NULL) {
        return EXIT_FAILURE;
    }

#ifdef _WIN32
    if (_mkdir(run_dir) != 0) {
#else
    if (mkdir(run_dir, 0700) != 0) {
#endif
        perror(run_dir);
        free(rom);
        return EXIT_FAILURE;
    }

    md_system_t *sys = calloc(1, sizeof(*sys));
    uint8_t *wram = malloc(MD_WRAM_SIZE);
    uint8_t *rgb = calloc(320u * 240u, 3u);
    if (sys == NULL || wram == NULL || rgb == NULL) {
        free(rgb);
        free(wram);
        free(sys);
        free(rom);
        fputs("Out of memory allocating md_system_t\n", stderr);
        return EXIT_FAILURE;
    }

    static uint8_t vram[MD_VRAM_SIZE];
    md_system_init(sys, wram, vram, rom, rom_size, is_japan);
    if (strcmp(argv[1], "pal") == 0) md_system_set_pal(sys);
    sys->six_button = six_button;
    md_system_set_timing(sys, timing);
    md_system_set_no_lag(sys, lag_free);
    static md_vdp_census_t vdp_census;
    FILE *vdp_census_fp = NULL;
    if (vdp_census_path != NULL) {
        vdp_census_fp = fopen(vdp_census_path, "w");
        if (vdp_census_fp == NULL) {
            perror(vdp_census_path);
            return EXIT_FAILURE;
        }
        fputs("frame,vram_reads,vsram_reads,cram_reads,hint_on,sat_x0,r0,r1,r11,r12,r16,r17,r18,vs_a,vs_b,stage,area\n", vdp_census_fp);
        sys->vdp.census = &vdp_census;
    }
    if (no_refresh) sys->cpu.refresh_period = 0u;
#ifdef MDRT_TEST_POINTS
    if (timing == M68K_TIMING_TRANSFER) {
        m68k_set_test_points(&sys->cpu, mdrt_test_points, mdrt_test_point_count);
    }
#endif
    if (sound_log != NULL) {
        sys->sound_write = sound_write;
        sys->sound_ctx = sys;
    }
#ifdef MDRT_TRACE_HOOK
    g_trace_sys = sys;
    if (getenv("MDRT_TRACE_FILE") != NULL) {
        g_trace_fp = fopen(getenv("MDRT_TRACE_FILE"), "w");
        g_trace_first = (unsigned)atoi(getenv("MDRT_TRACE_FIRST"));
        g_trace_last = (unsigned)atoi(getenv("MDRT_TRACE_LAST"));
    }
    if (g_acc_fp != NULL) {
        g_acc_bus = sys->cpu.bus;
        sys->cpu.bus.read8 = acc_read8;
        sys->cpu.bus.read16 = acc_read16;
        sys->cpu.bus.read32 = acc_read32;
        sys->cpu.bus.write8 = acc_write8;
        sys->cpu.bus.write16 = acc_write16;
        sys->cpu.bus.write32 = acc_write32;
        sys->cpu.bus.fast_wram = NULL;
        sys->cpu.bus.fast_md = NULL;
    }
    if (g_acc_fp != NULL || romap_prefix != NULL) {
        mdrt_trace_rom_read = romap_rom_read;
    }
    if (romap_prefix != NULL) {
        char path[4096];
        g_romap_sys = sys;
        g_romap_sor1 = md_rom_is(rom, rom_size, MD_CODE_SOR1);
        g_romap_size = rom_size;
        g_romap = calloc((size_t)ROMAP_CONTEXTS * rom_size, 1u);
        g_romap_reader = calloc(rom_size, sizeof(uint32_t));
        snprintf(path, sizeof(path), "%s.events", romap_prefix);
        g_romap_events = fopen(path, "w");
        if (g_romap == NULL || g_romap_reader == NULL || g_romap_events == NULL) {
            fputs("--rom-map: out of memory or cannot write events\n", stderr);
            return EXIT_FAILURE;
        }
        mdrt_trace_rom_fetch = romap_rom_fetch;
        mdrt_trace_dma = romap_dma;
        mdrt_trace_dac = romap_dac;
        mdrt_trace_native = romap_native;
    }
#endif
    if (pad_log_path != NULL) {
        s_pad_log = fopen(pad_log_path, "w");
        if (s_pad_log == NULL) {
            perror(pad_log_path);
            return EXIT_FAILURE;
        }
        g_md_pad_read_hook = pad_log_write;
    }
    if (bus_log_path != NULL) {
        g_bus_fp = fopen(bus_log_path, "w");
        if (g_bus_fp == NULL) {
            perror(bus_log_path);
            return EXIT_FAILURE;
        }
        g_bus_cpu = &sys->cpu;
        g_bus_inner = sys->cpu.bus;
        sys->cpu.bus.write8 = bus_write8;
        sys->cpu.bus.write16 = bus_write16;
        sys->cpu.bus.write32 = bus_write32;
        sys->cpu.bus.fast_md = NULL;
    }
#ifdef MDRT_TRACE_HOOK
    if (cover_path != NULL) {
        g_cover = calloc(0x400000u >> 4, 1u);
        if (g_cover == NULL) {
            fputs("Out of memory for --pc-cover\n", stderr);
            return EXIT_FAILURE;
        }
    }
    if (first_path != NULL) {
        g_first = calloc(0x400000u >> 1, sizeof(uint32_t));
        if (g_first == NULL) {
            fputs("Out of memory for --pc-first\n", stderr);
            return EXIT_FAILURE;
        }
    }
#endif
#ifdef MDRT_ENABLE_AOT
    m68k_set_aot(&sys->cpu, m68k_aot_run);
#endif
#ifdef MDRT_NATIVE_SOR2
    if (natives_name != NULL) {
        m68k_set_natives(&sys->cpu, sor2_natives, sor2_native_count);
    }
#endif

    FILE *frame_extra = NULL;
    if (frame_extra_path != NULL) {
        frame_extra = fopen(frame_extra_path, "w");
        if (frame_extra == NULL) {
            perror(frame_extra_path);
            return EXIT_FAILURE;
        }
    }
    FILE *frame_lit = NULL;
    if (frame_lit_path != NULL) {
        frame_lit = fopen(frame_lit_path, "w");
        if (frame_lit == NULL) {
            perror(frame_lit_path);
            return EXIT_FAILURE;
        }
    }
#ifdef MDRT_PORT_CHECK
    {
        g_port_sys = sys;
        const sor2_vdp_sink_t sink = vdp_shadow_sink(&g_port_shadow);
        sor2_vdp_port_init(&sink);
        g_port_runs = rec_dir == NULL && getenv("PORT_CHECK_RUNS") != NULL &&
                      strcmp(getenv("PORT_CHECK_RUNS"), "1") == 0;
        sor2_vdp_port_set_runs(g_port_runs);
        mdrt_port_write = rec_dir != NULL ? port_record_write : g_port_runs ? port_check_write : sor2_vdp_port_write;
        mdrt_port_read = port_check_read;
    }
#endif
    unsigned frame = 0;
    bool ok = true;
    pad_span_t *spans = NULL;
    size_t span_n = 0u;
    size_t span_cap = 0u;
    if (script_path != NULL && !pad_script_load(script_path, &spans, &span_n, &span_cap)) {
        ok = false;
    }
    for (int arg = 4; ok && arg < argc; arg++) {
        pad_span_t span;
        if (!pad_span_parse(argv[arg], &span) || !pad_script_push(&spans, &span_n, &span_cap, span)) {
            ok = false;
        }
    }
    for (size_t si = 0; ok && si < span_n; si++) {
        const unsigned count = spans[si].ticks;
        if (!md_pad_apply(sys, &spans[si])) {
            ok = false;
            break;
        }
        for (unsigned i = 0; i < count; i++) {
            frame++;
#ifdef MDRT_PORT_CHECK
            rec_now = false;
            for (unsigned k = 0; k < rec_n; k++) rec_now |= rec_frames[k] == frame;
            if (rec_now) port_record_begin(frame);
#endif
#ifdef MDRT_TRACE_HOOK
            g_trace_frame = frame;
            g_cover_frame = frame;
            if (g_trace_fp != NULL && frame >= g_trace_first && frame <= g_trace_last) {
                fprintf(g_trace_fp, "F %u\n", frame);
            }
            acc_put(frame, 0u, 3u);
#endif
#ifdef MDRT_PROFILE
            const mdrt_profile_t prof0 = mdrt_profile;
            const uint64_t insns0 = sys->cpu.instructions;
            const uint64_t cycles0 = sys->cpu.cycles;
            const uint64_t dma0 = sys->vdp.dma_bytes_total;
            const uint64_t native0 = sys->cpu.native_calls_total;
            const uint64_t call_interp0 = sys->cpu.call_interp_insns_total;
            const uint64_t call_aot0 = sys->cpu.call_aot_insns_total;
#endif
#ifdef MDRT_STEP_HIST
            {
                /* EXP-0071: count from frame MDRT_STEP_HIST_FROM on. */
                const char *from = getenv("MDRT_STEP_HIST_FROM");
                if (from != NULL && frame == (unsigned)strtoul(from, NULL, 10)) {
                    memset(mdrt_step_hist, 0, sizeof(mdrt_step_hist));
                }
                /* EXP-0100: MDRT_STEP_HIST_FRAMES names a file of frame
                 * numbers (ascending, one a line); only those frames count. */
                static FILE *hist_frames;
                static unsigned hist_next;
                static bool hist_frames_open;
                if (!hist_frames_open) {
                    hist_frames_open = true;
                    const char *path = getenv("MDRT_STEP_HIST_FRAMES");
                    hist_frames = path != NULL ? fopen(path, "r") : NULL;
                    if (hist_frames != NULL && fscanf(hist_frames, "%u", &hist_next) != 1) {
                        hist_next = UINT32_MAX;
                    }
                }
                if (hist_frames != NULL) {
                    /* frame counts from 1 here, as the bench's frame records */
                    mdrt_step_hist_on = frame == hist_next;
                    if (mdrt_step_hist_on && fscanf(hist_frames, "%u", &hist_next) != 1) {
                        hist_next = UINT32_MAX;
                    }
                }
            }
#endif
            const uint64_t delay0 = sys->cpu.delay_cycles_total;
            const uint64_t insn_cyc0 = sys->cpu.insn_cycles_total;
            const uint64_t idle0 = sys->cpu.idle_skips_total;
            const uint64_t ym0 = sys->ym_writes;
            const uint64_t psg0 = sys->psg_writes;
            const uint64_t zw0 = sys->z80_ram_writes;
            if (g_bus_fp != NULL) bus_frame_start(frame);
            if (inject_count != 0u && frame >= inject_first && (frame - inject_first) % inject_every == 0u &&
                (frame - inject_first) / inject_every < inject_count) {
                const uint32_t index = (frame - inject_first) / inject_every;
                const uint32_t number = inject_list_n != 0u
                    ? (index < inject_list_n ? inject_list[index] : 0xFFFFFFFFu)
                    : (inject_base + index) & 0xFFFFu;
                if (number == 0xFFFFFFFFu) goto stepped; /* past the list */
                const bool sor1 = md_rom_is(rom, rom_size, MD_CODE_SOR1);
                uint32_t *const arg = &sys->cpu.d[sor1 ? 7 : 0];
                const uint32_t d0 = *arg;
                *arg = number;
#ifdef MDRT_TRACE_HOOK
                m68k_aot_run_fn aot = sys->cpu.aot_run;
                if (g_cover != NULL) sys->cpu.aot_run = cover_probe;
#endif
                (void)m68k_call(&sys->cpu, sor1 ? SND_REQUEST_ENTRY_SOR1 : SND_REQUEST_ENTRY);
#ifdef MDRT_TRACE_HOOK
                sys->cpu.aot_run = aot;
#endif
                *arg = d0;
                if (sys->cpu.faulted) {
                    fprintf(stderr, "CPU FAULT in sound request %04X at frame %u: pc=0x%06X\n",
                            (unsigned)number, frame, sys->cpu.fault_pc);
                    ok = false;
                    break;
                }
            }
        stepped:
#ifdef MDRT_WHOLE_RUN
            if (!mdrt_whole_tick(sys, frame)) {
                ok = false;
                break;
            }
#endif
            {
                const uint64_t giveups0 = sys->no_lag_giveups;
                md_system_step_frame(sys);
                if (sys->no_lag_giveups != giveups0) {
                    fprintf(stderr, "lag-free giveup frame %u pc %06X\n", frame,
                            (unsigned)sys->no_lag_pc);
                }
            }
#ifdef MDRT_TRACE_HOOK
            romap_frame(sys);
#endif
#ifdef MDRT_PORT_CHECK
            {
                if (g_port_runs) sor2_vdp_port_flush();
                const uint32_t diff = vdp_shadow_diff(&g_port_shadow, &sys->vdp);
                const sor2_vdp_port_state_t *ps = sor2_vdp_port_state();
                /* PORT_CHECK_MEMORY_ONLY=1: compare the memories and registers alone. */
                static int memory_only = -1;
                if (memory_only < 0) {
                    memory_only = getenv("PORT_CHECK_MEMORY_ONLY") != NULL &&
                                  strcmp(getenv("PORT_CHECK_MEMORY_ONLY"), "1") == 0;
                }
                const bool state_ok = memory_only ||
                                      (ps->addr == sys->vdp.addr && ps->code == sys->vdp.code &&
                                       ps->pending == sys->vdp.pending &&
                                       ps->fill_pending == sys->vdp.dma_fill_pending &&
                                       (!ps->pending || ps->latch == sys->vdp.cmd_latch));
                port_bytes += VDP_SHADOW_BYTES;
                if (diff != 0u || !state_ok) {
                    fprintf(stderr, "port-check: frame %u: %u bytes differ; port state %s "
                            "(decoder addr %04X code %02X pending %d fill %d, md_vdp %04X %02X %d %d)\n",
                            frame, (unsigned)diff, state_ok ? "same" : "differs", ps->addr, ps->code,
                            ps->pending, ps->fill_pending, sys->vdp.addr, sys->vdp.code,
                            sys->vdp.pending, sys->vdp.dma_fill_pending);
                    for (uint32_t i = 0, shown = 0; i < MD_VRAM_SIZE && shown < 8u; i++) {
                        if (g_port_shadow.vram[i] != sys->vdp.vram[i]) {
                            fprintf(stderr, "  VRAM %04X: decoder %02X md_vdp %02X\n", (unsigned)i,
                                    g_port_shadow.vram[i], sys->vdp.vram[i]);
                            shown++;
                        }
                    }
                    for (uint32_t i = 0; i < 64u; i++) {
                        if (g_port_shadow.cram[i] != sys->vdp.cram[i]) {
                            fprintf(stderr, "  CRAM %02X: decoder %04X md_vdp %04X\n", (unsigned)i,
                                    g_port_shadow.cram[i], sys->vdp.cram[i]);
                        }
                    }
                    for (uint32_t i = 0; i < 40u; i++) {
                        if (g_port_shadow.vsram[i] != sys->vdp.vsram[i]) {
                            fprintf(stderr, "  VSRAM %02X: decoder %04X md_vdp %04X\n", (unsigned)i,
                                    g_port_shadow.vsram[i], sys->vdp.vsram[i]);
                        }
                    }
                    for (uint32_t i = 0; i < 24u; i++) {
                        if (g_port_shadow.reg[i] != sys->vdp.reg[i]) {
                            fprintf(stderr, "  reg %u: decoder %02X md_vdp %02X\n", (unsigned)i,
                                    g_port_shadow.reg[i], sys->vdp.reg[i]);
                        }
                    }
                    ok = false;
                    break;
                }
                if (rec_now && !port_record_end(rec_dir, frame, &sys->vdp, rgb)) {
                    ok = false;
                    break;
                }
                if (port_last != 0u && frame >= port_last) {
                    goto port_check_done;
                }
            }
#endif
            if (hold_life) {
                /* Coverage runs only (EXP-0062, as bot_server.c): md_pad_script.h. */
                hold_life_fn(wram);
            }
            md_start_stage(wram, rom, rom_size, frame, start_stage, &stage_mode);
            if (hold_byte_off < 0x10000u && wram[hold_byte_off] >= 1u &&
                wram[hold_byte_off] < hold_byte_fill) {
                /* Coverage runs only (EXP-0070: the third game's player 1 life, $FFDF6C). */
                wram[hold_byte_off] = hold_byte_fill;
            }
            if (frame_extra != NULL) {
                fprintf(frame_extra, "%u ", frame);
                for (unsigned r = 0; r < 24u; r++) fprintf(frame_extra, "%02X", sys->vdp.reg[r]);
                fprintf(frame_extra, " %llu %llu %llu", (unsigned long long)(sys->ym_writes - ym0),
                        (unsigned long long)(sys->psg_writes - psg0),
                        (unsigned long long)(sys->z80_ram_writes - zw0));
                for (unsigned k = 0; k < extra_n; k++) fprintf(frame_extra, " %02X", wram[extra_off[k]]);
                fputc('\n', frame_extra);
            }
            if (frame_lit != NULL) {
                unsigned lit = 0u;
                for (unsigned c = 0; c < 64u; c++) lit += (sys->vdp.cram[c] & 0x0EEEu) != 0u;
                fprintf(frame_lit, "%u %u\n", frame, lit);
            }
            if (g_bus_fp != NULL) bus_frame_end();
            if (vdp_census_fp != NULL) {
                /* vs_a / vs_b: how many of the 20 columns' VSRAM differ from column 0's (M2.3-video). */
                unsigned vs_a = 0u, vs_b = 0u;
                for (unsigned c = 1u; c < 20u; c++) {
                    vs_a += sys->vdp.vsram[2u * c] != sys->vdp.vsram[0];
                    vs_b += sys->vdp.vsram[2u * c + 1u] != sys->vdp.vsram[1];
                }
                const uint8_t *r = sys->vdp.reg;
                fprintf(vdp_census_fp, "%u,%lu,%lu,%lu,%lu,%u,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%u,%u,%02X%02X,%02X%02X\n", frame,
                    (unsigned long)vdp_census.vram_reads, (unsigned long)vdp_census.vsram_reads,
                    (unsigned long)vdp_census.cram_reads, (unsigned long)vdp_census.hint_on,
                    census_sat_x0(&sys->vdp), r[0], r[1], r[11], r[12], r[16], r[17], r[18], vs_a, vs_b,
                    sys->wram[0xFC42u], sys->wram[0xFC43u], sys->wram[0xFC44u], sys->wram[0xFC45u]);
                memset(&vdp_census, 0, sizeof(vdp_census));
            }
            if (timing_stats != NULL) {
                /* lag: no idle loop was fast-forwarded this frame. */
                fprintf(timing_stats, "%u %llu %llu %d\n", frame,
                    (unsigned long long)(sys->cpu.delay_cycles_total - delay0),
                    (unsigned long long)(sys->cpu.insn_cycles_total - insn_cyc0),
                    sys->cpu.idle_skips_total == idle0 ? 1 : 0);
            }
#ifdef MDRT_PROFILE
            if (frame_stats != NULL) {
                fprintf(frame_stats, "%u,%llu,%llu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%llu,%llu,%llu,%llu\n",
                    frame,
                    (unsigned long long)(sys->cpu.instructions - insns0),
                    (unsigned long long)(sys->cpu.cycles - cycles0),
                    (unsigned long)(mdrt_profile.count[MDRT_PROF_RUN] - prof0.count[MDRT_PROF_RUN]),
                    (unsigned long)(mdrt_profile.count[MDRT_PROF_AOT] - prof0.count[MDRT_PROF_AOT]),
                    (unsigned long)(mdrt_profile.count[MDRT_PROF_IDLE] - prof0.count[MDRT_PROF_IDLE]),
                    (unsigned long)(mdrt_profile.count[MDRT_PROF_STEP] - prof0.count[MDRT_PROF_STEP]),
                    (unsigned long)(mdrt_profile.count[MDRT_PROF_IRQ] - prof0.count[MDRT_PROF_IRQ]),
                    (unsigned long)(mdrt_profile.events[MDRT_EV_AOT_INSNS] - prof0.events[MDRT_EV_AOT_INSNS]),
                    (unsigned long)(mdrt_profile.events[MDRT_EV_IDLE_INSNS] - prof0.events[MDRT_EV_IDLE_INSNS]),
                    (unsigned long)(mdrt_profile.events[MDRT_EV_STEP_INSNS] - prof0.events[MDRT_EV_STEP_INSNS]),
                    (unsigned long)(mdrt_profile.events[MDRT_EV_VDP_DATA] - prof0.events[MDRT_EV_VDP_DATA]),
                    (unsigned long)(mdrt_profile.events[MDRT_EV_VDP_CTRL] - prof0.events[MDRT_EV_VDP_CTRL]),
                    (unsigned long)(mdrt_profile.events[MDRT_EV_VDP_ACTIVE] - prof0.events[MDRT_EV_VDP_ACTIVE]),
                    (unsigned long long)(sys->vdp.dma_bytes_total - dma0),
                    (unsigned long long)(sys->cpu.native_calls_total - native0),
                    (unsigned long long)(sys->cpu.call_interp_insns_total - call_interp0),
                    (unsigned long long)(sys->cpu.call_aot_insns_total - call_aot0));
            }
#endif
            if (sys->cpu.faulted) {
                fprintf(stderr,
                    "CPU FAULT at frame %u: pc=0x%06X opcode=0x%04X sr=0x%04X native=0x%06X\n",
                    frame, sys->cpu.fault_pc, sys->cpu.fault_opcode, sys->cpu.sr,
                    (unsigned)sys->cpu.fault_native);
                ok = false;
                break;
            }
            if (cpu_trace) {
                /* One line per frame on stderr: frame, PC, SR, D0-D7, A0-A7, cycles, instructions. */
                fprintf(stderr, "cpu %u %06X %04X", frame, sys->cpu.pc & 0xFFFFFFu, sys->cpu.sr);
                for (unsigned r = 0; r < 8u; r++) fprintf(stderr, " %08X", sys->cpu.d[r]);
                for (unsigned r = 0; r < 8u; r++) fprintf(stderr, " %08X", sys->cpu.a[r]);
                fprintf(stderr, " %llu %llu\n", (unsigned long long)sys->cpu.cycles,
                        (unsigned long long)sys->cpu.instructions);
            }
            if (sound_log != NULL) {
                sound_flush(sys, sound_log);
            }
            if (dac_log != NULL) {
                /*
                 * Modelled DAC writes as "FRAME MCLK VALUE", frames 1-based;
                 * a play's first write adds its request byte.
                 */
                md_dac_write_t writes[512];
                size_t n;
                const int64_t frame_mclk = 262 * 3420;
                while ((n = md_system_dac_drain(sys, writes, 512u)) != 0u) {
                    for (size_t w = 0; w < n; w++) {
                        fprintf(dac_log, "%lld %lld %02X",
                                (long long)(writes[w].mclk / frame_mclk + 1),
                                (long long)(writes[w].mclk % frame_mclk), writes[w].value);
                        if (writes[w].request != 0u) {
                            fprintf(dac_log, " %02X", writes[w].request);
                        }
                        fputc('\n', dac_log);
                    }
                }
            }
            if (frame_hash != NULL) {
                /*
                 * One line per frame (EXP-0043): frame, PC and A7 at the end
                 * of the frame, the FNV-1a 64 of work RAM with the dead stack
                 * (from the --stack-floor offset up to, not including, A7)
                 * read as zero, the FNV-1a 64 of the picture rendered now, and
                 * the work RAM hash again with the byte at the --hash-skip
                 * offset also read as zero (task 7: native_parity.sh's
                 * settling frames).
                 */
                const uint32_t sp = sys->cpu.a[7] & 0xFFFFu;
                const bool in_stack = (sys->cpu.a[7] & 0xFF0000u) == 0xFF0000u && sp > stack_floor;
                uint64_t live = UINT64_C(14695981039346656037);
                uint64_t live_skip = live;
                for (size_t i = 0; i < MD_WRAM_SIZE; i++) {
                    const bool dead = in_stack && i >= stack_floor && i < sp;
                    live = (live ^ (dead ? 0u : wram[i])) * UINT64_C(1099511628211);
                    live_skip = (live_skip ^ (dead || i == hash_skip ? 0u : wram[i])) * UINT64_C(1099511628211);
                }
                md_render_frame_opts(&sys->vdp, rgb, ppm_line_limit);
                const size_t pixel_bytes = (size_t)md_vdp_width(&sys->vdp) * md_vdp_height(&sys->vdp) * 3u;
                uint64_t picture = UINT64_C(14695981039346656037) ^ md_vdp_width(&sys->vdp);
                for (size_t i = 0; i < pixel_bytes; i++) {
                    picture = (picture ^ rgb[i]) * UINT64_C(1099511628211);
                }
                fprintf(frame_hash, "%u %06X %08X %016llx %016llx %016llx\n", frame,
                        (unsigned)(sys->cpu.pc & 0xFFFFFFu), (unsigned)sys->cpu.a[7],
                        (unsigned long long)live, (unsigned long long)picture,
                        (unsigned long long)live_skip);
            }
            /* Append 64 KiB of 68000 work RAM in big-endian bus order. */
            if (wram_trace != NULL &&
                fwrite(wram, 1, MD_WRAM_SIZE, wram_trace) != MD_WRAM_SIZE) {
                fprintf(stderr, "Failed writing WRAM trace at frame %u\n", frame);
                ok = false;
                break;
            }
        }
        if (ok && !no_ppm && frame % ppm_every == 0) {
            md_render_frame_opts(&sys->vdp, rgb, ppm_line_limit);
            if (!write_ppm(run_dir, frame, &sys->vdp, rgb)) {
                fprintf(stderr, "Failed writing frame %u PPM\n", frame);
                ok = false;
            }
        }
    }
#ifdef MDRT_WHOLE_RUN
    if (ok && !mdrt_whole_end(sys, frame)) {
        ok = false;
    }
#endif
#ifdef MDRT_PORT_CHECK
port_check_done:
    {
        const sor2_vdp_port_stats_t *st = sor2_vdp_port_stats();
        printf("port-check %s: %u frames, %llu bytes compared, DMA 68k->VRAM %u, 68k->CRAM %u, "
               "68k->VSRAM %u, 68k->none %u, fill %u, copy %u, %llu DMA source bytes, "
               "%u data words, %u control words, %llu status reads, %llu data reads\n",
               ok ? "pass" : "FAIL", frame, (unsigned long long)port_bytes, st->dma_vram, st->dma_cram,
               st->dma_vsram, st->dma_none, st->fill, st->copy, (unsigned long long)st->dma_bytes,
               st->data_writes, st->ctrl_writes, (unsigned long long)g_port_status_reads,
               (unsigned long long)g_port_data_reads);
    }
#endif

    if (ok && wram_final_path != NULL) {
        FILE *final = fopen(wram_final_path, "wb");
        if (final == NULL || fwrite(wram, 1, MD_WRAM_SIZE, final) != MD_WRAM_SIZE) {
            perror(wram_final_path);
            ok = false;
        }
        if (final != NULL && fclose(final) != 0) {
            perror(wram_final_path);
            ok = false;
        }
    }

    if (ok && zram_final_path != NULL) {
        FILE *zf = fopen(zram_final_path, "wb");
        if (zf == NULL || fwrite(sys->zram, 1, sizeof(sys->zram), zf) != sizeof(sys->zram)) {
            perror(zram_final_path);
            ok = false;
        }
        if (zf != NULL && fclose(zf) != 0) {
            perror(zram_final_path);
            ok = false;
        }
    }

    /* EXP-0099: the final VDP state, big-endian words: 24 registers (one
     * byte each), 40 VSRAM words, 64 CRAM words, then the 64 KiB of VRAM. */
    if (ok && vdp_final_path != NULL) {
        FILE *vf = fopen(vdp_final_path, "wb");
        uint8_t head[24 + 80 + 128];
        memcpy(head, sys->vdp.reg, 24);
        for (size_t i = 0; i < 40u; i++) {
            head[24 + 2 * i] = (uint8_t)(sys->vdp.vsram[i] >> 8);
            head[25 + 2 * i] = (uint8_t)sys->vdp.vsram[i];
        }
        for (size_t i = 0; i < 64u; i++) {
            head[104 + 2 * i] = (uint8_t)(sys->vdp.cram[i] >> 8);
            head[105 + 2 * i] = (uint8_t)sys->vdp.cram[i];
        }
        if (vf == NULL || fwrite(head, 1, sizeof(head), vf) != sizeof(head) ||
            fwrite(vram, 1, MD_VRAM_SIZE, vf) != MD_VRAM_SIZE) {
            perror(vdp_final_path);
            ok = false;
        }
        if (vf != NULL && fclose(vf) != 0) {
            perror(vdp_final_path);
            ok = false;
        }
    }

    /* FNV-1a digest of the final VDP memories: VRAM, CRAM, VSRAM and the
     * sprite table cache (EXP-0025). */
    uint32_t vdp_digest = UINT32_C(2166136261);
    for (size_t i = 0; i < MD_VRAM_SIZE; i++) {
        vdp_digest = (vdp_digest ^ vram[i]) * UINT32_C(16777619);
    }
    for (size_t i = 0; i < 64u; i++) {
        vdp_digest = (vdp_digest ^ sys->vdp.cram[i]) * UINT32_C(16777619);
    }
    for (size_t i = 0; i < 40u; i++) {
        vdp_digest = (vdp_digest ^ sys->vdp.vsram[i]) * UINT32_C(16777619);
    }
    for (size_t i = 0; i < 512u; i++) {
        vdp_digest = (vdp_digest ^ sys->vdp.sat[i]) * UINT32_C(16777619);
    }
    printf(
        "mdrt %s, %u frames, %llu insns, %llu cycles, %llu DMA B, "
        "zram_r=%llu zram_w=%llu ym_w=%llu psg_w=%llu, vdp=%08lX, timing=%s, faulted=%d",
        argv[1],
        frame,
        (unsigned long long)sys->cpu.instructions,
        (unsigned long long)sys->cpu.cycles,
        (unsigned long long)sys->vdp.dma_bytes_total,
        (unsigned long long)sys->z80_ram_reads,
        (unsigned long long)sys->z80_ram_writes,
        (unsigned long long)sys->ym_writes,
        (unsigned long long)sys->psg_writes,
        (unsigned long)vdp_digest,
        timing_name,
        sys->cpu.faulted ? 1 : 0);
    if (timing != M68K_TIMING_EXACT) {
        /* Complete only in the interpreter build (see m68k_t). */
        printf(", lateness_max=%lu", (unsigned long)sys->cpu.lateness_max);
    }
    if (timing == M68K_TIMING_TRANSFER) {
        printf(", irq_lost=%llu, held=%llu",
               (unsigned long long)sys->cpu.irq_deferred_lost_total,
               (unsigned long long)sys->cpu.held_insns_total);
    }
    if (lag_free) {
        printf(", lag_free_catchups=%llu, lag_free_cycles=%llu, lag_free_giveups=%llu, lag_free_last=%llu",
               (unsigned long long)sys->no_lag_catchups, (unsigned long long)sys->no_lag_cycles,
               (unsigned long long)sys->no_lag_giveups, (unsigned long long)sys->no_lag_last);
    }
    if (natives_name != NULL) {
        printf(", native_calls=%llu, native_declines=%llu", (unsigned long long)sys->cpu.native_calls_total,
               (unsigned long long)sys->cpu.native_declines_total);
    }
    printf("\n");

#ifdef MDRT_PROFILE
    static const char *const k_names[MDRT_PROF_SLOTS] = { "frame", "run", "aot", "idle", "step", "irq",
        "vdpw", "sound", "sndw", "nativ", "vdpd", "dma" };
    for (unsigned i = 0; i < MDRT_PROF_SLOTS; i++) {
        printf("profile %-5s calls %10lu  per frame %8.1f\n", k_names[i],
               (unsigned long)mdrt_profile.count[i], frame ? (double)mdrt_profile.count[i] / frame : 0.0);
    }
#endif
#ifdef MDRT_STEP_HIST
    {
        /* EXP-0071: "kind pc count" lines to the file MDRT_STEP_HIST names. */
        const char *path = getenv("MDRT_STEP_HIST");
        FILE *fp = path != NULL ? fopen(path, "w") : NULL;
        if (fp != NULL) {
            for (unsigned k = 0u; k < 3u; k++) {
                for (uint32_t i = 0u; i < 0x200000u; i++) {
                    if (mdrt_step_hist[k][i] != 0u) {
                        fprintf(fp, "%u %06X %u\n", k, (unsigned)(i << 1), (unsigned)mdrt_step_hist[k][i]);
                    }
                }
            }
            fclose(fp);
        }
    }
#endif
    if (frame_extra != NULL && fclose(frame_extra) != 0) {
        perror(frame_extra_path);
        ok = false;
    }
    if (frame_lit != NULL && fclose(frame_lit) != 0) {
        perror(frame_lit_path);
        ok = false;
    }
    if (vdp_census_fp != NULL && fclose(vdp_census_fp) != 0) {
        perror(vdp_census_path);
        ok = false;
    }
    if (frame_stats != NULL && fclose(frame_stats) != 0) {
        perror(frame_stats_path);
        ok = false;
    }
    if (timing_stats != NULL && fclose(timing_stats) != 0) {
        perror(timing_stats_path);
        ok = false;
    }
    if (sound_log != NULL && fclose(sound_log) != 0) {
        perror(sound_log_path);
        ok = false;
    }
    if (dac_log != NULL && fclose(dac_log) != 0) {
        perror(dac_log_path);
        ok = false;
    }
    if (frame_hash != NULL && fclose(frame_hash) != 0) {
        perror(frame_hash_path);
        ok = false;
    }
    if (wram_trace != NULL && fclose(wram_trace) != 0) {
        perror(wram_trace_path);
        ok = false;
    }
    if (g_bus_fp != NULL && fclose(g_bus_fp) != 0) {
        perror(bus_log_path);
        ok = false;
    }
    if (s_pad_log != NULL && fclose(s_pad_log) != 0) {
        perror(pad_log_path);
        ok = false;
    }
#ifdef MDRT_TRACE_HOOK
    if (g_cover != NULL) {
        FILE *cover = fopen(cover_path, "w");
        if (cover == NULL) {
            perror(cover_path);
            ok = false;
        } else {
            for (uint32_t pc = 0u; pc < 0x400000u; pc += 2u) {
                if ((g_cover[pc >> 4] & (1u << ((pc >> 1) & 7u))) != 0u) fprintf(cover, "%06X 1\n", pc);
            }
            if (fclose(cover) != 0) {
                perror(cover_path);
                ok = false;
            }
        }
        free(g_cover);
    }
    if (g_first != NULL) {
        FILE *fp = fopen(first_path, "w");
        if (fp == NULL) {
            perror(first_path);
            ok = false;
        } else {
            for (uint32_t i = 0u; i < (0x400000u >> 1); i++) {
                if (g_first[i] != 0u) fprintf(fp, "%06X %u\n", (unsigned)(i << 1), (unsigned)g_first[i]);
            }
            if (fclose(fp) != 0) {
                perror(first_path);
                ok = false;
            }
        }
        free(g_first);
    }
    if (g_romap != NULL) {
        if (!romap_write(romap_prefix)) ok = false;
        free(g_romap);
        free(g_romap_reader);
    }
#endif
    free(spans);
    free(rgb);
    free(wram);
    free(sys);
    free(rom);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
