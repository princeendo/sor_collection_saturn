/* M4.2e-nemesis: run_mdrt on a whole recorded game. At every table that the original builds at
 * $FFF800 the C builds it too, on a copy of the block as it was, and the two are compared. Also:
 * what $01A1BA (Japan $01AFF0) counts on from, and whether the table of the queue's stream is
 * still whole each time the original goes on with it. Host only; routes.sh builds and runs it.
 *
 * TABLES_ALL: the edition's *_ALL.PAK. TABLES_JAPAN is set for Japan's cartridge.
 */
#define main run_mdrt_main
#define mdrt_trace_insn run_mdrt_trace_insn
#include "run_mdrt.c"
#undef main
#undef mdrt_trace_insn

void mdrt_trace_insn(const m68k_t *cpu);

/* tables_c.c: the C's side */
void tables_open(const char *all);
void tables_make(uint32_t stream, uint8_t *block);

enum { BLOCK = 0xF800u, BYTES = 0x200u, DEEP = 4u };
static md_system_t *s_sys;
static uint32_t s_shift, s_counter;
static uint8_t s_want[DEEP][BYTES], s_last[BYTES], s_queued[BYTES];
static bool s_queue[DEEP];
static unsigned s_deep, s_tables, s_wrong, s_nested, s_goes_on, s_damaged, s_counts, s_from_table, s_first_damage;
static uint32_t s_first;

static void begins(uint32_t stream, bool queue) {
    if (s_deep == DEEP) exit(4);
    s_nested += s_deep != 0u;
    memcpy(s_want[s_deep], s_sys->wram + BLOCK, BYTES);
    tables_make(stream, s_want[s_deep]);
    s_queue[s_deep++] = queue;
}

void mdrt_trace_insn(const m68k_t *cpu) {
    run_mdrt_trace_insn(cpu);
    if (s_sys == NULL || cpu != &s_sys->cpu) return;
    const uint32_t pc = cpu->pc & 0xFFFFFFu;
    const uint8_t *const block = s_sys->wram + BLOCK;
    if (pc == 0x1472u + s_shift || pc == 0x1790u + s_shift) {
        begins(cpu->a[0] & 0xFFFFFFu, pc == 0x1790u + s_shift);
    } else if (pc == 0x1548u + s_shift) { /* the RTS behind the table */
        if (s_deep == 0u) exit(5);
        s_deep--;
        s_tables++;
        s_wrong += memcmp(s_want[s_deep], block, BYTES) != 0;
        memcpy(s_last, s_want[s_deep], BYTES);
        if (s_queue[s_deep]) memcpy(s_queued, block, BYTES);
    } else if (pc == 0x180Cu + s_shift) { /* the queue's stream goes on */
        s_goes_on++;
        if (memcmp(s_queued, block, BYTES) != 0 && s_damaged++ == 0u)
            s_first_damage = (unsigned)(s_sys->wram[0xFB00u] << 8 | s_sys->wram[0xFB01u]);
    } else if (pc == s_counter) {
        const uint32_t from = (uint32_t)block[0] << 8 | block[1];
        if (s_counts++ == 0u) s_first = from;
        s_from_table += memcmp(block, s_last, 2u) == 0;
    }
}

bool mdrt_whole_tick(md_system_t *sys, unsigned frame) {
    if (frame == 1u) {
        const bool japan = getenv("TABLES_JAPAN") != NULL;
        s_shift = japan ? 0xFD2u : 0u;
        s_counter = japan ? 0x1AFF0u : 0x1A1BAu;
        tables_open(getenv("TABLES_ALL"));
        s_sys = sys;
    }
    if (sys->zram[0] == 0xC3u) sys->zram[4] = 0u;
    return true;
}

bool mdrt_whole_end(md_system_t *sys, unsigned frame) {
    (void)sys, (void)frame;
    printf("tables %u, %u wrong, %u in another; queue goes on %u times, %u on another table (first in mode %X); "
           "counter %u times, first from %04X, %u on a table's word\n",
           s_tables, s_wrong, s_nested, s_goes_on, s_damaged, s_first_damage, s_counts, (unsigned)s_first, s_from_table);
    return true;
}

int main(int argc, char **argv) { return run_mdrt_main(argc, argv); }
