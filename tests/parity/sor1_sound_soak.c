/*
 * SoR1's native sound driver (src/sor1/sound) against the cartridge's at $072914,
 * frame by frame on the requests themselves, without the game. Each frame runs both
 * from the same work RAM with the same answers and compares all of work RAM and the
 * writes to the YM2612, the PSG and the Z80's RAM, in order.
 *
 * The requests are those the game can make ($81-$91, $A0-$CF, $D0-$DB, $E0, $E1):
 *   alone     each one after a stop, until the driver's memory is a state it had before
 *             since the request: from there on it only repeats, so the loop is passed
 *             and the rest of the sound is covered. That many frames is the request's length
 *   pairs     each one for its length while each other one plays, at three places in it
 *             (a song at one)
 *   mixed     each song for twice its length with one to three effects, pauses or, rarely,
 *             fades and stops asked for at random places, and again once it is off
 *   invalid   the numbers the driver ignores or takes for a stop ($01-$80, $E4-$FF) and the
 *             sample numbers past the last ($DC-$DF), in a queue with others
 * While an effect's sample plays ($A01FF6) is answered 0 in `alone`, at random elsewhere;
 * the busy flags the native driver does not poll are set at random on the cartridge's side.
 *
 * Usage: sor1_sound_soak ROM CORE.PAK
 * Prints the address of every instruction of the driver that ran ("ran $072914").
 * Exit 0 only if no frame differed.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "m68k.h"
#include "sor1_game.h"
#include "sor1_snd.h"

enum { ENTRY = 0x072914, CODE_END = 0x073C16, STACK_TOP = 0xFF00, STACK = 0x100, RAM = 0xF000, RAM_SIZE = 0x400,
       WRITES = 4096, READS = 16, LONGEST = 200000 };

typedef struct {
    uint8_t kind, value; /* kind 'y', 'p' or 'z' */
    uint16_t to;
} write_t;

static uint8_t s_ram[0x10000]; /* the cartridge's side */
static m68k_t s_cpu;
static write_t s_writes[WRITES];
static unsigned s_count, s_native; /* the frame's writes: made by the cartridge, matched by the native side */
static uint8_t s_answers[READS];
static unsigned s_asked, s_answered;
static bool s_random; /* the answers for $A01FF6 */
static bool s_ran[(CODE_END - ENTRY) / 2];
static uint32_t s_seed = 1u;
static bool s_bad;
static unsigned long s_frames, s_all_writes;
static char s_what[64];

static uint32_t chance(uint32_t n) {
    s_seed = s_seed * 1664525u + 1013904223u;
    return (s_seed >> 12) % n;
}
static void fail(const char *why, unsigned a, unsigned b, unsigned c) {
    if (!s_bad) printf("%s, frame %lu: %s %04X: native %02X, cartridge %02X\n", s_what, s_frames, why, a, b, c);
    s_bad = true;
}

/* --- the cartridge's side --- */

void mdrt_trace_insn(const m68k_t *cpu) {
    const uint32_t pc = cpu->pc & 0xFFFFFFu;
    if (pc >= ENTRY && pc < CODE_END) s_ran[(pc - ENTRY) / 2u] = true;
}
static uint8_t read8(void *c, uint32_t a) {
    (void)c;
    a &= 0xFFFFFFu;
    if (a == 0xA01FF6u) {
        const uint8_t v = s_random && chance(3u) == 0u ? 1u : 0u;
        if (s_asked == READS) abort();
        s_answers[s_asked++] = v;
        return v;
    }
    if (a == 0xA01FFDu || (a & ~3u) == 0xA04000u) return chance(8u) == 0u ? 0x80u : 0u;
    if (a != 0xA11100u) fail("the cartridge read", a & 0xFFFFu, 0u, a >> 16);
    return 0u;
}
static uint16_t read16(void *c, uint32_t a) { return (uint16_t)(read8(c, a) << 8); }
static uint32_t read32(void *c, uint32_t a) { return (uint32_t)read16(c, a) << 16; }
static void write8(void *c, uint32_t a, uint8_t v) {
    (void)c;
    a &= 0xFFFFFFu;
    if (a == 0xA11100u) return;
    if (s_count == WRITES) abort();
    s_writes[s_count++] = (write_t){ a >= 0xC00000u ? 'p' : a >= 0xA04000u ? 'y' : 'z', v, (uint16_t)a };
}
static void write16(void *c, uint32_t a, uint16_t v) {
    if ((a & 0xFFFFFFu) == 0xA11100u) return;
    write8(c, a, (uint8_t)(v >> 8));
    fail("the cartridge wrote a word", a & 0xFFFFu, 0u, a >> 16 & 0xFFu);
}
static void write32(void *c, uint32_t a, uint32_t v) { write16(c, a, (uint16_t)v); }

/* --- the native side --- */

static void match(uint8_t kind, uint16_t to, uint8_t v) {
    if (s_native >= s_count) {
        fail("a write more, to", to, v, 0u);
        return;
    }
    const write_t *w = &s_writes[s_native++];
    if (w->kind != kind || w->to != to || w->value != v) fail("a write", to, v, w->value);
}
static void ym(void *c, uint8_t port, uint8_t v) { (void)c; match('y', (uint16_t)(0x4000u + port), v); }
static void psg(void *c, uint8_t v) { (void)c; match('p', 0x0011u, v); }
static void z80_w8(void *c, uint16_t a, uint8_t v) { (void)c; match('z', a, v); }
static uint8_t z80_r8(void *c, uint16_t a) {
    (void)c;
    if (a != 0x1FF6u || s_answered == s_asked) {
        fail("a read more, of", a, 0u, 0u);
        return 0u;
    }
    return s_answers[s_answered++];
}
const uint8_t *sor1_fault(uint32_t addr, uint32_t len) {
    static const uint8_t zeros[64];
    (void)len;
    fail("a read outside the packs", addr & 0xFFFFu, addr >> 16, 0u);
    return zeros;
}
void sor1_outside_slice(uint32_t pc) { fail("not lifted", pc & 0xFFFFu, pc >> 16, 0u); }

/* --- the frames --- */

static void ask(unsigned slot, uint8_t request) { s_ram[0xF00A + slot] = g_wram[0xF00A + slot] = request; }

static void frame(void) {
    s_count = s_native = s_asked = s_answered = 0u;
    memset(s_cpu.d, 0, sizeof s_cpu.d);
    memset(s_cpu.a, 0, sizeof s_cpu.a);
    s_cpu.a[7] = s_cpu.ssp = 0xFFFF0000u | STACK_TOP;
    s_cpu.sr = 0x2700u;
    (void)m68k_call(&s_cpu, ENTRY);
    if (s_cpu.faulted) {
        fail("the cartridge's driver faulted at", s_cpu.fault_pc & 0xFFFFu, 0u, 0u);
        return;
    }
    memset(&s_ram[STACK_TOP - STACK], 0, STACK);
    sor1_snd_frame();
    s_frames++;
    s_all_writes += s_count;
    if (s_native != s_count) fail("writes not made, the next to", s_writes[s_native].to, 0u, s_writes[s_native].value);
    if (s_answered != s_asked) fail("a read not made", 0x1FF6u, 0u, 0u);
    if (memcmp(s_ram, g_wram, sizeof s_ram) != 0) {
        for (unsigned i = 0; i < sizeof s_ram; i++) {
            if (s_ram[i] != g_wram[i]) fail("work RAM", i, g_wram[i], s_ram[i]);
        }
    }
}
static void stop(void) {
    memset(s_ram, 0, sizeof s_ram);
    memset(g_wram, 0, sizeof s_ram);
    ask(0u, 0xE1u);
    frame();
    frame();
}
/* Frames until the state is one from before (Brent's search); their count, 0 if it never is. */
static unsigned long until_repeat(void) {
    static uint8_t seen[RAM_SIZE];
    unsigned long n = 0u, next = 1u;
    while (n < LONGEST && !s_bad) {
        if (n == next - 1u) {
            memcpy(seen, &g_wram[RAM], RAM_SIZE);
            next *= 2u;
        }
        frame();
        n++;
        if (memcmp(seen, &g_wram[RAM], RAM_SIZE) == 0) return n;
    }
    return 0u;
}

static uint8_t s_requests[96];
static unsigned s_request_count;
static unsigned long s_length[96];
static void add(unsigned from, unsigned to) {
    for (; from <= to; from++) s_requests[s_request_count++] = (uint8_t)from;
}
static bool song(uint8_t r) { return r < 0xA0u; }

static void open_core(const char *path) {
    FILE *f = fopen(path, "rb");
    if (f == NULL || fseek(f, 0, SEEK_END) != 0) {
        perror(path);
        exit(2);
    }
    const long n = ftell(f);
    rewind(f);
    void *blob = malloc((size_t)n + 1u); /* open to the end */
    if (blob == NULL || fread(blob, 1u, (size_t)n, f) != (size_t)n || sor1_open_core(blob, (uint32_t)n) != SAT_SPAK_OK) {
        fprintf(stderr, "%s: not a pack\n", path);
        exit(2);
    }
    (void)fclose(f);
}

int main(int argc, char **argv) {
    static uint8_t rom[1u << 20];
    FILE *f = argc < 3 ? NULL : fopen(argv[1], "rb");
    if (f == NULL) {
        fprintf(stderr, "Usage: %s ROM CORE.PAK\n", argv[0]);
        return 2;
    }
    const size_t size = fread(rom, 1u, sizeof rom, f);
    (void)fclose(f);
    open_core(argv[2]);
    m68k_bus_t bus = { .read8 = read8, .read16 = read16, .read32 = read32,
                       .write8 = write8, .write16 = write16, .write32 = write32,
                       .fast_rom = rom, .fast_rom_size = (uint32_t)size, .fast_wram = s_ram };
    m68k_init(&s_cpu, &bus);
    const sor1_snd_io_t io = { ym, psg, z80_w8, z80_r8, NULL };
    sor1_snd_set_io(&io);
    add(0x81u, 0x91u);
    add(0xA0u, 0xCFu);
    add(0xD0u, 0xDBu);
    add(0xE0u, 0xE1u);

    unsigned long longest = 0u, frames = 0u;
    for (unsigned i = 0; i < s_request_count; i++) {
        snprintf(s_what, sizeof s_what, "$%02X alone", s_requests[i]);
        stop();
        ask(0u, s_requests[i]);
        const unsigned long n = until_repeat();
        if (n == 0u) fail("the state never came back", 0u, 0u, 0u);
        s_length[i] = n;
        if (n > longest) longest = n;
        printf("%s: repeats within %lu frames\n", s_what, n);
        if (s_bad) return 1;
    }
    printf("alone: %u requests, %lu frames, each until its state came back (at most %lu)\n", s_request_count,
           s_frames, longest);
    frames = s_frames;

    s_random = true;
    for (unsigned i = 0; i < s_request_count; i++) {
        for (unsigned k = 0; k < s_request_count; k++) {
            for (unsigned at = 0; at < (song(s_requests[k]) ? 1u : 3u); at++) {
                snprintf(s_what, sizeof s_what, "$%02X while $%02X plays", s_requests[k], s_requests[i]);
                stop();
                ask(0u, s_requests[i]);
                for (uint32_t n = 1u + chance(song(s_requests[i]) ? 600u : 30u); n != 0u; n--) frame();
                ask(0u, s_requests[k]);
                for (unsigned long n = 0; n < s_length[k]; n++) frame();
                if (s_bad) return 1;
            }
        }
    }
    printf("pairs: %u, %lu frames\n", s_request_count * s_request_count, s_frames - frames);
    frames = s_frames;

    for (unsigned i = 0; song(s_requests[i]); i++) {
        snprintf(s_what, sizeof s_what, "$%02X mixed", s_requests[i]);
        stop();
        ask(0u, s_requests[i]);
        for (unsigned long n = 0; n < 2u * s_length[i]; n++) {
            frame();
            if (s_bad) return 1;
            if (chance(24u) == 0u) {
                for (uint32_t slot = 0u, last = chance(3u); slot <= last; slot++) {
                    uint8_t r = chance(24u) == 0u ? 0xBDu : s_requests[17u + chance(60u)]; /* $BD pauses */
                    if (chance(400u) == 0u) r = (uint8_t)(0xE0u + chance(2u));
                    ask(slot, r);
                }
            } else if ((g_wram[0xF040] & 0x80u) == 0u) {
                ask(0u, s_requests[i]);
            }
        }
    }
    printf("mixed: %lu frames\n", s_frames - frames);
    frames = s_frames;

    for (unsigned r = 1u; r < 0x100u; r++) {
        if ((r > 0x80u && r < 0xDCu) || (r >= 0xE0u && r < 0xE4u)) continue;
        for (unsigned slot = 0; slot < 3u; slot++) {
            snprintf(s_what, sizeof s_what, "$%02X, invalid", r);
            stop();
            ask(0u, 0x81u);
            for (unsigned n = 0; n < 20u; n++) frame();
            ask(0u, 0xA0u);
            ask(1u, 0xB2u);
            ask(2u, 0xD0u);
            ask(slot, (uint8_t)r);
            for (unsigned n = 0; n < 60u; n++) frame();
            if (s_bad) return 1;
        }
    }
    printf("invalid: %lu frames\n", s_frames - frames);
    printf("soak pass: %lu frames, %lu writes, 0 differ\n", s_frames, s_all_writes);
    for (uint32_t pc = ENTRY; pc < CODE_END; pc += 2u) {
        if (s_ran[(pc - ENTRY) / 2u]) printf("ran $%06X\n", (unsigned)pc);
    }
    return 0;
}
