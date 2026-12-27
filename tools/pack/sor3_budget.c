/*
 * M4.1e: run_mdrt, which also records what a game of SoR3 takes from the cartridge, by
 * place in the game. Built and run by sor3_budget.py, which reads what it writes.
 *
 * A place is a bit of a u64: 0 to 36 the 37 sections (modes $0C, $0E, $20 and $22: set-up,
 * play, section end), 37 battle ($30, $32), 38 the demos ($48, $4A), 39 up the other
 * modes, a bit for each pair ($00 39, $04 40, and so on; PLACES in sor3_budget.py).
 *
 * BUDGET_OUT gathers over runs: what is there is read first. Little-endian, an entry for
 * each of the cartridge's 3 MiB: u64 the instructions that ran, u64 data read, u64 bytes
 * read by the unpackers, u64 bytes sent by DMA, u32 the last reader of data, u8 1 when it
 * was read as data in mode $0E. BUDGET_OUT.txt gets a line "run NAME" (BUDGET_NAME) and one
 * for each different use: "nem", "que" (Nemesis, some tiles a frame), "eni" or "dma", the
 * place, source, target, length (dma) or added word (eni), how often, how often in mode $0E,
 * the first and the last frame, the kinds of the two players at the first; "obj", a place
 * and the kinds of its objects; "vdp", the largest demand of a place (picture() below); and
 * "cpu", what the 68000 reads there a frame (reads()).
 *
 * BUDGET_POKE="FRAME ADDR WORD ..." (FRAME decimal, the rest hex) writes words to work RAM
 * before a frame. BUDGET_JAPAN is set for Japan's cartridge. The Z80's answer to the sound
 * driver is always given, as in research/m4.1b-probes/used.c.
 */
#define main run_mdrt_main
#define mdrt_trace_insn run_mdrt_trace_insn
#include "run_mdrt.c"
#include <inttypes.h>
#undef main
#undef mdrt_trace_insn

void mdrt_trace_insn(const m68k_t *cpu);

enum { ROM_MAX = 0x300000u, USES = 1u << 16, PLACES = 64u };
typedef struct {
    char kind; /* n q e d */
    uint8_t place;
    uint32_t src, dst, len, count, play, first, last, players;
} use_t;
static md_system_t *s_sys;
static uint64_t s_ran[ROM_MAX], s_read[ROM_MAX], s_packed[ROM_MAX], s_dma[ROM_MAX];
static uint32_t s_reader[ROM_MAX];
static uint8_t s_play[ROM_MAX];
static use_t s_uses[USES];
static uint32_t s_used, s_pc, s_shift, s_frame, s_dma_frame;
static uint32_t s_vdp[PLACES][6];
enum { KINDS = 0x140u / 2u, NEAR = 0x50000u, CLASSES = 2u };
static uint8_t s_kinds[PLACES][KINDS];
/* Data that the game (not the unpackers, nor the sound driver) reads in a frame of play:
 * class 0 the program's tables below $050000, class 1 the rest. */
static uint32_t s_line[ROM_MAX / 16u], s_words[CLASSES], s_lines[CLASSES];
static struct {
    uint64_t frames, words[CLASSES], lines[CLASSES];
    uint32_t most_words[CLASSES], most_lines[CLASSES];
} s_cpu[PLACES];

static unsigned word(uint32_t at) { return (unsigned)(s_sys->wram[at] << 8 | s_sys->wram[at + 1u]); }

static unsigned place(void) {
    static const uint8_t first[8] = { 0, 3, 6, 9, 12, 20, 28, 33 };
    const unsigned pair = word(0xFB00u) / 4u, stage = word(0xFB04u) & 7u, section = word(0xFB02u);
    if (pair == 3u || pair == 8u) return first[stage] + (section < 8u ? section : 7u);
    if (pair == 12u) return 37u;
    if (pair == 18u) return 38u;
    return 39u + (pair < 24u ? pair : 24u);
}

static void use(char kind, uint32_t src, uint32_t dst, uint32_t len) {
    const uint8_t here = (uint8_t)place();
    uint32_t h = (src * 2654435761u ^ dst * 40503u ^ len * 97u ^ here * 7919u ^ (uint32_t)kind) & (USES - 1u);
    for (;; h = (h + 1u) & (USES - 1u)) {
        use_t *u = &s_uses[h];
        if (u->count == 0u) {
            if (++s_used > USES / 2u) {
                fputs("too many uses\n", stderr);
                exit(2);
            }
            *u = (use_t){ kind, here, src, dst, len, 0u, 0u, s_frame, 0u, word(0xDF0Cu) << 16 | word(0xE00Cu) };
        }
        if (u->kind == kind && u->place == here && u->src == src && u->dst == dst && u->len == len) {
            u->count++;
            u->play += word(0xFB00u) == 0x0Eu;
            u->last = s_frame;
            return;
        }
    }
}

static void on_read(const m68k_t *cpu, uint32_t addr, uint32_t size) {
    (void)cpu;
    const uint32_t pc = s_pc - s_shift; /* the unpackers, at the USA's addresses */
    const bool packed = (pc >= 0x1452u && pc < 0x1710u) || (pc >= 0x1786u && pc < 0x1860u);
    const uint64_t bit = UINT64_C(1) << place();
    const bool play = word(0xFB00u) == 0x0Eu;
    if (play && !packed && s_pc < 0x1A8000u && addr < ROM_MAX) {
        const unsigned k = addr >= NEAR;
        s_words[k] += (size + 1u) / 2u;
        for (uint32_t l = addr / 16u; l <= (addr + size - 1u) / 16u; l++) {
            s_lines[k] += s_line[l] != s_frame;
            s_line[l] = s_frame;
        }
    }
    for (uint32_t i = 0; i < size && addr + i < ROM_MAX; i++) {
        if (packed) {
            s_packed[addr + i] |= bit;
            continue;
        }
        s_read[addr + i] |= bit;
        s_reader[addr + i] = s_pc;
        s_play[addr + i] |= play;
    }
}

static void on_dma(uint32_t src, uint32_t bytes, uint8_t code, uint16_t dst) {
    if (src >= ROM_MAX) return;
    const uint64_t bit = UINT64_C(1) << place();
    for (uint32_t i = 0; i < bytes; i++) s_dma[(src & ~0x1FFFFu) | ((src + i) & 0x1FFFFu)] |= bit; /* it wraps in 128 KiB */
    use('d', src, (uint32_t)code << 16 | dst, bytes);
    s_dma_frame += bytes;
}

void mdrt_trace_insn(const m68k_t *cpu) {
    run_mdrt_trace_insn(cpu);
    if (s_sys == NULL || cpu != &s_sys->cpu) return;
    s_pc = cpu->pc & 0xFFFFFFu;
    if (s_pc < ROM_MAX) s_ran[s_pc] |= UINT64_C(1) << place();
    const uint32_t pc = s_pc - s_shift;
    if (pc == 0x1472u) { /* Nemesis; A4 is the VDP's port, or the target in work RAM */
        const uint32_t to = cpu->a[4] & 0xFFFFFFu;
        use('n', cpu->a[0] & 0xFFFFFFu, to == 0xC00000u ? s_sys->vdp.addr : to, 0u);
    } else if (pc == 0x1790u) {
        use('q', cpu->a[0] & 0xFFFFFFu, word(0xF494u), 0u);
    } else if (pc == 0x1592u) {
        use('e', cpu->a[0] & 0xFFFFFFu, cpu->a[1] & 0xFFFFFFu, cpu->d[0] & 0xFFFFu);
    }
}

static void most(uint32_t *a, uint32_t b) {
    if (b > *a) *a = b;
}

/* What the picture asks for at the end of a frame: 0 sprites, 1 their cells (VDP1 wants a
 * pattern of all cells of a piece in a row, so this many are the most it needs), 2 different
 * tiles in them, 3 different tiles in the name tables of both planes and the window (every
 * eighth frame), 4 either, 5 bytes sent by DMA from the cartridge in the frame. */
static void picture(void) {
    const md_vdp_t *v = &s_sys->vdp;
    uint32_t *top = s_vdp[place()];
    most(&top[5], s_dma_frame);
    s_dma_frame = 0u;
    if ((v->reg[1] & 0x40u) == 0u) return; /* the display is off */
    static uint8_t seen[2048];
    memset(seen, 0, sizeof seen);
    const uint32_t table = md_vdp_satb(v), last = (v->reg[12] & 1u) ? 80u : 64u;
    uint32_t at = 0u, n = 0u, cells = 0u, tiles[3] = { 0u };
    do {
        const uint8_t *e = v->vram + ((table + at * 8u) & 0xFFFFu);
        const uint32_t many = (((e[2] >> 2) & 3u) + 1u) * ((e[2] & 3u) + 1u);
        const uint32_t y = (uint32_t)(e[0] & 3u) << 8 | e[1];
        if (y != 0u) { /* one at 0 is not in use */
            n++;
            cells += many;
            for (uint32_t t = 0; t < many; t++) seen[(((e[4] & 7u) << 8 | e[5]) + t) & 0x7FFu] |= 1u;
        }
        at = e[3] & 0x7Fu;
    } while (at != 0u && at < last && n < last);
    if (s_frame % 8u == 0u) {
        const uint32_t w = (uint32_t[]){ 32u, 64u, 32u, 128u }[v->reg[16] & 3u];
        const uint32_t h = (uint32_t[]){ 32u, 64u, 32u, 128u }[(v->reg[16] >> 4) & 3u];
        const uint32_t base[2] = { (v->reg[2] & 0x38u) << 10, (v->reg[4] & 7u) << 13 };
        for (unsigned p = 0; p < 2u; p++)
            for (uint32_t i = 0; i < w * h; i++) {
                const uint8_t *c = v->vram + ((base[p] + 2u * i) & 0xFFFFu);
                seen[(c[0] & 7u) << 8 | c[1]] |= 2u;
            }
    }
    for (uint32_t t = 0; t < 2048u; t++) {
        tiles[0] += seen[t] & 1u;
        tiles[1] += seen[t] >> 1;
        tiles[2] += seen[t] != 0u;
    }
    most(&top[0], n);
    most(&top[1], cells);
    for (unsigned k = 0; k < 3u; k++) most(&top[2u + k], tiles[k]);
}

/* The six planes, to or from the open file. */
static bool planes(FILE *f, size_t (*move)(void *, size_t, size_t, FILE *)) {
    return move(s_ran, sizeof s_ran, 1, f) == 1 && move(s_read, sizeof s_read, 1, f) == 1 &&
           move(s_packed, sizeof s_packed, 1, f) == 1 && move(s_dma, sizeof s_dma, 1, f) == 1 &&
           move(s_reader, sizeof s_reader, 1, f) == 1 && move(s_play, sizeof s_play, 1, f) == 1;
}

static size_t put(void *p, size_t size, size_t n, FILE *f) { return fwrite(p, size, n, f); }

/* The frame before: which kinds of object were there, and what the 68000 read. */
static void reads(void) {
    const unsigned here = place();
    if (word(0xFB00u) != 0x0Eu) {
        memset(s_words, 0, sizeof s_words);
        memset(s_lines, 0, sizeof s_lines);
        return;
    }
    for (uint32_t at = 0xDF00u; at < 0xF200u; at += at < 0xE700u ? 0x100u : 0x80u)
        if (word(at) != 0u && word(at + 12u) < 2u * KINDS) s_kinds[here][word(at + 12u) / 2u] = 1u;
    s_cpu[here].frames++;
    for (unsigned k = 0; k < CLASSES; k++) {
        s_cpu[here].words[k] += s_words[k];
        s_cpu[here].lines[k] += s_lines[k];
        most(&s_cpu[here].most_words[k], s_words[k]);
        most(&s_cpu[here].most_lines[k], s_lines[k]);
        s_words[k] = s_lines[k] = 0u;
    }
}

bool mdrt_whole_tick(md_system_t *sys, unsigned frame) {
    if (frame == 1u) {
        s_sys = sys;
        mdrt_trace_rom_read = on_read;
        mdrt_trace_dma = on_dma;
        s_shift = getenv("BUDGET_JAPAN") != NULL ? 0xFD2u : 0u;
        FILE *before = fopen(getenv("BUDGET_OUT"), "rb");
        if (before != NULL && (!planes(before, fread) || fclose(before) != 0)) {
            fputs("BUDGET_OUT cannot be read\n", stderr);
            exit(2);
        }
    } else {
        picture(); /* the frame before */
        reads();
    }
    s_frame = frame;
    if (sys->zram[0] == 0xC3u) sys->zram[4] = 0u;
    const char *at = getenv("BUDGET_POKE");
    unsigned when, addr, value;
    int n;
    for (; at != NULL && sscanf(at, "%u %x %x%n", &when, &addr, &value, &n) == 3; at += n) {
        if (when != frame) continue;
        sys->wram[addr & 0xFFFFu] = (uint8_t)(value >> 8);
        sys->wram[(addr + 1u) & 0xFFFFu] = (uint8_t)value;
    }
    return true;
}

bool mdrt_whole_end(md_system_t *sys, unsigned frame) {
    (void)sys;
    (void)frame;
    const char *name = getenv("BUDGET_OUT");
    char text[4096];
    snprintf(text, sizeof text, "%s.txt", name);
    FILE *out = fopen(name, "wb");
    const bool ok = out != NULL && planes(out, put) && fclose(out) == 0;
    FILE *list = fopen(text, "a");
    if (list == NULL) return false;
    const char *run = getenv("BUDGET_NAME");
    fprintf(list, "run %s\n", run != NULL ? run : "-");
    for (uint32_t i = 0; i < USES; i++) {
        const use_t *u = &s_uses[i];
        if (u->count == 0u) continue;
        const char *kind = u->kind == 'n' ? "nem" : u->kind == 'q' ? "que" : u->kind == 'e' ? "eni" : "dma";
        fprintf(list, "%s %u %X %X %X %u %u %u %u %X\n", kind, u->place, u->src, u->dst, u->len, u->count, u->play, u->first,
                u->last, u->players);
    }
    for (unsigned p = 0; p < PLACES; p++) {
        const uint32_t *t = s_vdp[p];
        if (t[0] | t[3] | t[5]) fprintf(list, "vdp %u %u %u %u %u %u %u\n", p, t[0], t[1], t[2], t[3], t[4], t[5]);
        if (s_cpu[p].frames == 0u) continue;
        fprintf(list, "cpu %u %" PRIu64, p, s_cpu[p].frames);
        for (unsigned k = 0; k < CLASSES; k++)
            fprintf(list, " %" PRIu64 " %u %" PRIu64 " %u", s_cpu[p].words[k], s_cpu[p].most_words[k],
                    s_cpu[p].lines[k], s_cpu[p].most_lines[k]);
        fprintf(list, "\nobj %u", p);
        for (unsigned k = 0; k < KINDS; k++)
            if (s_kinds[p][k]) fprintf(list, " %X", 2u * k);
        fputc('\n', list);
    }
    return fclose(list) == 0 && ok;
}

int main(int argc, char **argv) {
    if (getenv("BUDGET_OUT") == NULL) {
        fputs("BUDGET_OUT is not set\n", stderr);
        return 2;
    }
    return run_mdrt_main(argc, argv);
}
