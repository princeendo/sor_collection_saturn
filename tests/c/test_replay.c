/*
 * Function replay harness (EXP-0036): the reference replay of a routine on
 * a synthetic ROM, its stop rule, its bus write log, and the comparison.
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define REPLAY_NO_MAIN
#include "../../tools/host_ref/mdrt/replay_run.c"

enum { ROUTINE = 0x100u, RETURN = 0x200u, SPIN = 0x300u, STACK = 0xFFFE00u };

static uint8_t g_rom[0x400];
static replay_state_t g_in;
static replay_result_t g_ref;
static replay_result_t g_got;

static void put16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}

/* A routine at ROUTINE, called with RETURN on the stack, in supervisor mode. */
static void setup(const uint16_t *code, size_t words) {
    memset(g_rom, 0, sizeof(g_rom));
    for (size_t i = 0; i < words; i++) {
        put16(g_rom + ROUTINE + 2u * i, code[i]);
    }
    put16(g_rom + SPIN, 0x60FEu); /* BRA.S * */
    memset(&g_in, 0, sizeof(g_in));
    g_in.frame = 7u;
    g_in.sr = 0x2700u;
    g_in.pc = ROUTINE;
    g_in.a[7] = STACK;
    put16(g_in.wram + (STACK & 0xFFFFu), 0x0000u);
    put16(g_in.wram + (STACK & 0xFFFFu) + 2u, RETURN);
}

static void test_increment_word(void) {
    static const uint16_t code[] = { 0x5250u, 0x4E75u }; /* ADDQ.W #1,(A0); RTS */
    setup(code, 2);
    g_in.a[0] = 0xFF1000u;
    put16(g_in.wram + 0x1000u, 0x1234u);
    replay_reference(g_rom, sizeof(g_rom), &g_in, 100u, &g_ref);
    assert(g_ref.supported);
    assert(g_ref.end.wram[0x1000u] == 0x12u && g_ref.end.wram[0x1001u] == 0x35u);
    assert(g_ref.end.pc == RETURN);
    assert(g_ref.end.a[7] == STACK + 4u);
    assert(g_ref.end.frame == 7u);
    /* ADDQ.W #1,(An) 12 + RTS 16; the first refresh is 128 cycles away. */
    assert(g_ref.cycles == 28u);
    assert(g_ref.write_count == 0u);
    assert(g_in.wram[0x1001u] == 0x34u); /* the input is not changed */
}

static void test_mmio_write_logged(void) {
    /* MOVE.W D0,$C00000; RTS */
    static const uint16_t code[] = { 0x33C0u, 0x00C0u, 0x0000u, 0x4E75u };
    setup(code, 4);
    g_in.d[0] = 0x8F02u;
    replay_reference(g_rom, sizeof(g_rom), &g_in, 100u, &g_ref);
    assert(g_ref.supported);
    assert(g_ref.write_count == 1u);
    assert(g_ref.writes[0].addr == 0xC00000u);
    assert(g_ref.writes[0].value == 0x8F02u);
    assert(g_ref.writes[0].size == 2u);
}

static void test_mmio_read_unsupported(void) {
    /* MOVE.W $C00004,D0; RTS */
    static const uint16_t code[] = { 0x3039u, 0x00C0u, 0x0004u, 0x4E75u };
    setup(code, 4);
    replay_reference(g_rom, sizeof(g_rom), &g_in, 100u, &g_ref);
    assert(!g_ref.supported);
}

static void test_no_return_unsupported(void) {
    /* ADDQ.L #4,A7; JMP (A1): drops the return address and jumps elsewhere. */
    static const uint16_t code[] = { 0x588Fu, 0x4ED1u };
    setup(code, 2);
    g_in.a[1] = SPIN;
    replay_reference(g_rom, sizeof(g_rom), &g_in, 100u, &g_ref);
    assert(!g_ref.supported);
}

static void test_compare(void) {
    static const uint16_t code[] = { 0x33C0u, 0x00C0u, 0x0000u, 0x4E75u };
    setup(code, 4);
    replay_reference(g_rom, sizeof(g_rom), &g_in, 100u, &g_ref);
    assert(g_ref.supported);

    g_got = g_ref;
    assert(replay_compare(&g_ref, &g_got) == 0u);
    g_got.end.wram[0x1234u] ^= 0x01u;
    assert(replay_compare(&g_ref, &g_got) == 4u);

    g_got = g_ref;
    g_got.cycles++;
    assert(replay_compare(&g_ref, &g_got) == 8u);

    g_got = g_ref;
    g_got.writes[0].value ^= 1u;
    assert(replay_compare(&g_ref, &g_got) == 16u);

    g_got = g_ref;
    g_got.end.d[3] = 1u;
    assert(replay_compare(&g_ref, &g_got) == 1u);

    g_got = g_ref;
    g_got.end.sr ^= 0x0001u;
    assert(replay_compare(&g_ref, &g_got) == 2u);
}

static void test_poke(void) {
    memset(&g_in, 0, sizeof(g_in));
    g_in.a[2] = 0xFFFF1000u;
    g_in.wram[0x1049u] = 0x41u;
    assert(replay_poke("FC42=0004 a2+49|=20 a2+40=12345678 E0=AB", &g_in) == 4);
    assert(g_in.wram[0xFC42u] == 0x00u && g_in.wram[0xFC43u] == 0x04u);
    assert(g_in.wram[0x1049u] == 0x61u);
    assert(g_in.wram[0x1040u] == 0x12u && g_in.wram[0x1043u] == 0x78u);
    assert(g_in.wram[0x00E0u] == 0xABu);
    /* A malformed list changes nothing. */
    assert(replay_poke("FC40=0001 FC42=004", &g_in) == -1);
    assert(replay_poke("FC40=0001 FC42", &g_in) == -1);
    assert(g_in.wram[0xFC41u] == 0x00u);
    g_in.a[3] = 0x00001000u;
    assert(replay_poke("a3+0=01", &g_in) == -1);
    assert(replay_poke("", &g_in) == 0);
}

/* Task 7: the reference marks the entry slot and each slot a BSR or JSR pushed. */
static void test_return_slots(void) {
    /* BSR.S +2 (to the RTS after the next word); RTS; RTS */
    static const uint16_t code[] = { 0x6102u, 0x4E75u, 0x4E75u };
    setup(code, 3);
    replay_reference(g_rom, sizeof(g_rom), &g_in, 100u, &g_ref);
    assert(g_ref.supported);
    for (uint32_t i = 0u; i < 0x10000u; i++) {
        const bool marked = (g_ref.ret_slots[i >> 3] & (1u << (i & 7u))) != 0u;
        const uint32_t at = STACK & 0xFFFFu;
        assert(marked == (i >= at - 4u && i < at + 4u)); /* the BSR's slot and the entry slot */
    }
}

/* Task 7: device reads and writes are one sequence; their order counts. */
static void test_device_sequence(void) {
    /* MOVE.B D0,$A10003; MOVE.B $A10003,D1; RTS */
    static const uint16_t code[] = { 0x13C0u, 0x00A1u, 0x0003u, 0x1239u, 0x00A1u, 0x0003u, 0x4E75u };
    setup(code, 7);
    replay_device_reads = true;
    replay_read_seed = 1u;
    replay_reference(g_rom, sizeof(g_rom), &g_in, 100u, &g_ref);
    assert(g_ref.supported);
    assert(g_ref.write_count == 2u && g_ref.read_count == 1u);
    assert(g_ref.writes[0].read == 0u && g_ref.writes[1].read == 1u);
    assert((g_ref.end.d[1] & 0xFFu) == g_ref.writes[1].value);
    const uint32_t first = g_ref.writes[1].value;
    g_got = g_ref;
    g_got.writes[0] = g_ref.writes[1];
    g_got.writes[1] = g_ref.writes[0];
    assert(replay_compare(&g_ref, &g_got) == 16u); /* read before the write */
    /* Another capture number gives other values; seed % 4 == 3 equal ones. */
    replay_read_seed = 2u;
    replay_reference(g_rom, sizeof(g_rom), &g_in, 100u, &g_ref);
    replay_read_seed = 3u;
    replay_reference(g_rom, sizeof(g_rom), &g_in, 100u, &g_got);
    assert(g_got.writes[1].value <= 0x3Fu);
    assert(g_ref.writes[1].value != first || g_got.writes[1].value != first);
    replay_device_reads = false;
}

int main(void) {
    test_return_slots();
    test_device_sequence();
    test_increment_word();
    test_mmio_write_logged();
    test_mmio_read_unsupported();
    test_no_return_unsupported();
    test_compare();
    test_poke();
    puts("test_replay: ok");
    return 0;
}
