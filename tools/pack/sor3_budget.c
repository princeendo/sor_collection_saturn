/*
 * M4.1e: run_mdrt, which also records what a game of SoR3 takes from the cartridge, by
 * place in the game. Built and run by sor3_budget.py, which reads what it writes.
 *
 * A place is a bit of a u64: 0 to 36 the 37 sections (modes $0C, $0E, $20 and $22: set-up,
 * play, section end; and $30, $32: a battle, in the section of its arena), 37 to 42 the six
 * demos ($48, $4A), 43 to 61 the other modes, a bit for each pair, 62 what a demo reads
 * before it has set its section
 * (PLACE in sor3_budget.py).
 *
 * BUDGET_OUT gathers over runs: what is there is read first. For each of the cartridge's
 * 3 MiB a u64, little-endian: where it was read as data, but by the unpackers and by the
 * sum at power-on ($000374), which reads everything. BUDGET_OUT.txt gets a line
 * "run NAME" (BUDGET_NAME) and one for each different use: "nem", "que" (Nemesis, some
 * tiles a frame), "eni" or "dma", the place, source, target, length (dma) or added word
 * (eni), how often, how often but for set-ups, the first and the last frame, the kinds of the
 * two players at the first; "obj", a place and the kinds of its objects, and
 * "live", those that were there in play, not left in work RAM by the place before; "vdp", the largest
 * demand of a place (picture() below); and "cpu", what the 68000 reads there a frame
 * (reads()).
 *
 * BUDGET_SPANS is a file with a u16 for each byte of the cartridge: the span of a pack that
 * holds it, 0 for none. With it "cpu" also has the searches for a span, and what the native
 * sound driver adds in each audio mode (s_sound below); "span" lines
 * say how often each was searched for and how many cache lines it gave.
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
static uint64_t s_read[ROM_MAX];
static use_t s_uses[USES];
static uint32_t s_used, s_pc, s_shift, s_frame, s_dma_frame;
static uint32_t s_vdp[PLACES][6];
enum { KINDS = 0x140u / 2u, NEAR = 0x50000u, CLASSES = 2u };
static uint8_t s_kinds[PLACES][KINDS]; /* 1 there, 2 in play */
/* Data that the game (not the unpackers, nor the sound driver) reads in a frame of play:
 * class 0 the program's tables below $050000, class 1 the rest. */
static uint32_t s_line[ROM_MAX / 16u], s_words[CLASSES], s_lines[CLASSES];
static struct {
    uint64_t frames, words[CLASSES], lines[CLASSES];
    uint32_t most_words[CLASSES], most_lines[CLASSES];
    uint64_t found[CLASSES];
    uint32_t most_found[CLASSES];
} s_cpu[PLACES];
/* Searches: sor2_data.c keeps what the last search found, from the address asked for to the
 * end of its span, and searches when a read is outside it. */
static uint16_t s_span[ROM_MAX], s_last;
static uint32_t s_last_from;
static uint32_t s_found[CLASSES], s_span_found[1u << 16], s_span_lines[1u << 16];

/* The frame with the sound driver in it: 0 Streamed, where it runs the effects only, 1
 * Synthesized. The driver's own words; the cache lines and the searches of all. Its
 * reads from no span are its jump tables: code in C. */
enum { MODES = 2u, DRIVER = 0x1A8000u };
typedef struct {
    uint32_t words, lines, found;
} count_t;
static struct {
    uint32_t line[ROM_MAX / 16u], last_from;
    uint16_t last;
    count_t now;
    struct {
        uint64_t words, lines, found;
        count_t most;
    } at[PLACES];
} s_sound[MODES];

static unsigned word(uint32_t at) { return (unsigned)(s_sys->wram[at] << 8 | s_sys->wram[at + 1u]); }

static unsigned place(void) {
    static const uint8_t first[8] = { 0, 3, 6, 9, 12, 20, 28, 33 };
    static const uint8_t demo[6][2] = { { 0, 0 }, { 0, 2 }, { 1, 1 }, { 1, 2 }, { 2, 1 }, { 4, 0 } };
    static bool cleared;
    const unsigned pair = word(0xFB00u) / 4u, stage = word(0xFB04u) & 7u, section = word(0xFB02u);
    if (pair == 3u || pair == 8u || pair == 12u) return first[stage] + (section < 8u ? section : 7u);
    if (pair == 18u) { /* its set-up clears $FFF7B0, sets the section, then $FFF7B0, its pads */
        cleared |= word(0xF7B0u) == 0u;
        for (unsigned i = 0; cleared && word(0xF7B0u) != 0u && i < 6u; i++)
            if (demo[i][0] == stage && demo[i][1] == section) return 37u + i;
        return 62u;
    }
    cleared = false;
    return 43u + (pair < 19u ? pair : 18u);
}

static void use(char kind, uint32_t src, uint32_t dst, uint32_t len) {
    const uint8_t here = (uint8_t)place();
    const unsigned mode = word(0xFB00u);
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
            u->play += mode == 0x0Eu || mode == 0x20u || mode == 0x22u || mode == 0x32u || mode == 0x4Au;
            u->last = s_frame;
            return;
        }
    }
}

/* Whether the driver reads for an effect: its two tracks (A6), or its entry in the table
 * at a request. A song's start still has the A6 of the tick before. */
static bool for_effect(const m68k_t *cpu) {
    const uint32_t track = cpu->a[6] & 0xFFFFu;
    if (s_pc >= 0x1A84F8u && s_pc < 0x1A8634u) return false;
    return track == 0xA4B8u || track == 0xA55Cu || s_pc == 0x1A863Eu || s_pc == 0x1A86A2u;
}

static void on_read_with_sound(const m68k_t *cpu, uint32_t addr, uint32_t size) {
    const uint16_t span = s_span[addr];
    const bool driver = s_pc >= DRIVER;
    if (driver && span == 0u) return;
    for (unsigned m = driver && !for_effect(cpu); m < MODES; m++) {
        if (driver) s_sound[m].now.words += (size + 1u) / 2u;
        if (span != 0u && (span != s_sound[m].last || addr < s_sound[m].last_from)) {
            s_sound[m].now.found++;
            s_sound[m].last = span;
            s_sound[m].last_from = addr;
        }
        for (uint32_t l = addr / 16u; l <= (addr + size - 1u) / 16u; l++) {
            s_sound[m].now.lines += s_sound[m].line[l] != s_frame;
            s_sound[m].line[l] = s_frame;
        }
    }
}

static void on_read(const m68k_t *cpu, uint32_t addr, uint32_t size) {
    const uint32_t pc = s_pc - s_shift; /* the unpackers, at the USA's addresses */
    const bool packed = (pc >= 0x1452u && pc < 0x1710u) || (pc >= 0x1786u && pc < 0x1860u);
    const uint64_t bit = UINT64_C(1) << place();
    const bool play = word(0xFB00u) == 0x0Eu;
    if (play && !packed && addr < ROM_MAX) on_read_with_sound(cpu, addr, size);
    if (play && !packed && s_pc < DRIVER && addr < ROM_MAX) {
        const unsigned k = addr >= NEAR;
        s_words[k] += (size + 1u) / 2u;
        const uint16_t span = s_span[addr];
        if (span != 0u && (span != s_last || addr < s_last_from)) {
            s_found[k]++;
            s_last_from = addr;
            s_span_found[s_last = span]++;
        }
        for (uint32_t l = addr / 16u; l <= (addr + size - 1u) / 16u; l++) {
            s_lines[k] += s_line[l] != s_frame;
            s_span_lines[span] += s_line[l] != s_frame;
            s_line[l] = s_frame;
        }
    }
    if (packed || s_pc == 0x374u) return;
    for (uint32_t i = 0; i < size && addr + i < ROM_MAX; i++) s_read[addr + i] |= bit;
}

static void on_dma(uint32_t src, uint32_t bytes, uint8_t code, uint16_t dst) {
    if (src >= ROM_MAX) return;
    const uint32_t left = 0x20000u - (src & 0x1FFFFu), to = (uint32_t)code << 16 | dst;
    use('d', src, to, bytes < left ? bytes : left);
    if (bytes > left) use('d', src & ~0x1FFFFu, to, bytes - left); /* it wraps in 128 KiB */
    s_dma_frame += bytes;
}

void mdrt_trace_insn(const m68k_t *cpu) {
    run_mdrt_trace_insn(cpu);
    if (s_sys == NULL || cpu != &s_sys->cpu) return;
    s_pc = cpu->pc & 0xFFFFFFu;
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

static bool plane(FILE *f, size_t (*move)(void *, size_t, size_t, FILE *)) {
    return move(s_read, sizeof s_read, 1, f) == 1;
}

static size_t put(void *p, size_t size, size_t n, FILE *f) { return fwrite(p, size, n, f); }

/* The frame before: which kinds of object were there, and what the 68000 read. */
static void reads(void) {
    const unsigned here = place();
    const unsigned mode = word(0xFB00u);
    const uint8_t mark = mode == 0x0Eu || mode == 0x32u || mode == 0x4Au ? 3u : 1u;
    for (uint32_t at = 0xDF00u; at < 0xF200u; at += at < 0xE700u ? 0x100u : 0x80u)
        if (word(at) != 0u && word(at + 12u) < 2u * KINDS) s_kinds[here][word(at + 12u) / 2u] |= mark;
    if (mode != 0x0Eu) {
        memset(s_words, 0, sizeof s_words);
        memset(s_lines, 0, sizeof s_lines);
        memset(s_found, 0, sizeof s_found);
        for (unsigned m = 0; m < MODES; m++) s_sound[m].now = (count_t){ 0 };
        return;
    }
    s_cpu[here].frames++;
    for (unsigned k = 0; k < CLASSES; k++) {
        s_cpu[here].words[k] += s_words[k];
        s_cpu[here].lines[k] += s_lines[k];
        most(&s_cpu[here].most_words[k], s_words[k]);
        most(&s_cpu[here].most_lines[k], s_lines[k]);
        s_cpu[here].found[k] += s_found[k];
        most(&s_cpu[here].most_found[k], s_found[k]);
        s_words[k] = s_lines[k] = s_found[k] = 0u;
    }
    for (unsigned m = 0; m < MODES; m++) {
        const count_t now = s_sound[m].now;
        s_sound[m].at[here].words += now.words;
        s_sound[m].at[here].lines += now.lines;
        s_sound[m].at[here].found += now.found;
        most(&s_sound[m].at[here].most.words, now.words);
        most(&s_sound[m].at[here].most.lines, now.lines);
        most(&s_sound[m].at[here].most.found, now.found);
        s_sound[m].now = (count_t){ 0 };
    }
}

bool mdrt_whole_tick(md_system_t *sys, unsigned frame) {
    if (frame == 1u) {
        s_sys = sys;
        mdrt_trace_rom_read = on_read;
        mdrt_trace_dma = on_dma;
        s_shift = getenv("BUDGET_JAPAN") != NULL ? 0xFD2u : 0u;
        FILE *before = fopen(getenv("BUDGET_OUT"), "rb");
        if (before != NULL && (!plane(before, fread) || fclose(before) != 0)) {
            fputs("BUDGET_OUT cannot be read\n", stderr);
            exit(2);
        }
        const char *spans = getenv("BUDGET_SPANS");
        FILE *f = spans != NULL ? fopen(spans, "rb") : NULL;
        if (spans != NULL && (f == NULL || fread(s_span, sizeof s_span, 1, f) != 1 || fclose(f) != 0)) {
            fputs("BUDGET_SPANS cannot be read\n", stderr);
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
    const bool ok = out != NULL && plane(out, put) && fclose(out) == 0;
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
        if (s_cpu[p].frames != 0u) {
            fprintf(list, "cpu %u %" PRIu64, p, s_cpu[p].frames);
            for (unsigned k = 0; k < CLASSES; k++)
                fprintf(list, " %" PRIu64 " %u %" PRIu64 " %u", s_cpu[p].words[k], s_cpu[p].most_words[k],
                        s_cpu[p].lines[k], s_cpu[p].most_lines[k]);
            for (unsigned k = 0; k < CLASSES; k++)
                fprintf(list, " %" PRIu64 " %u", s_cpu[p].found[k], s_cpu[p].most_found[k]);
            for (unsigned m = 0; m < MODES; m++)
                fprintf(list, " %" PRIu64 " %u %" PRIu64 " %u %" PRIu64 " %u", s_sound[m].at[p].words,
                        s_sound[m].at[p].most.words, s_sound[m].at[p].lines, s_sound[m].at[p].most.lines,
                        s_sound[m].at[p].found, s_sound[m].at[p].most.found);
            fputc('\n', list);
        }
        for (unsigned play = 0; play < 2u; play++) {
            fprintf(list, "%s %u", play ? "live" : "obj", p);
            for (unsigned k = 0; k < KINDS; k++)
                if (s_kinds[p][k] > 2u * play) fprintf(list, " %X", 2u * k);
            fputc('\n', list);
        }
    }
    for (uint32_t i = 1; i < 1u << 16; i++)
        if (s_span_lines[i] != 0u) fprintf(list, "span %u %u %u\n", i, s_span_found[i], s_span_lines[i]);
    return fclose(list) == 0 && ok;
}

int main(int argc, char **argv) {
    if (getenv("BUDGET_OUT") == NULL) {
        fputs("BUDGET_OUT is not set\n", stderr);
        return 2;
    }
    return run_mdrt_main(argc, argv);
}
