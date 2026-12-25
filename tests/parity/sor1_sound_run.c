/*
 * sor1_native_run.c with SoR1's native sound driver (src/sor1/sound) in place of the
 * cartridge's on the native side. Its work RAM is then compared with the reference's
 * after every tick as before, and here every write the reference's driver makes to the
 * YM2612, the PSG and the Z80's RAM, call by call and in order. The native driver gets
 * the reference's answers for $A01FF6; the other reads of the reference's driver (the
 * Z80 bus and the busy flags) are left out.
 *
 * In a file of its own, so that sor1_native_run.sh's reports keep their source line.
 * m68k.c is built with -Dmdrt_trace_insn=sound_trace_insn.
 * Usage: as sor1_native_run. Its last line counts the calls and writes compared.
 */
#define sor1_sound_driver cartridge_sound_driver
#include "sor1_native_run.c"
#undef sor1_sound_driver

#include "sor1_snd.h"

enum { DRIVER = 0x072914, DRIVER_END = 0x073C16, WRITE_QUEUE = 1 << 14 };

static struct {
    uint32_t call, addr;
    uint8_t value;
} s_writes[WRITE_QUEUE];
static uint32_t s_write_head, s_write_tail;
static uint32_t s_read_call[READ_QUEUE]; /* of each of s_reads: the driver's call, 0 for the game's */
static uint32_t s_ref_calls, s_calls;
static bool s_in_driver, s_hooked;
static unsigned long s_compared;
static m68k_bus_t s_reads_bus; /* sor1_native_run.c's callbacks */

static void sound_bad(const char *why, uint32_t addr, unsigned native, unsigned reference) {
    if (!s_bad) {
        printf("tick %lu, sound call %u: %s $%06X: native %02X, reference %02X\n", s_ticks, (unsigned)s_calls, why,
               (unsigned)addr, native, reference);
    }
    s_bad = true;
}

/* --- the reference --- */

static void tag_reads(uint32_t before) {
    for (; before != s_tail; before++) s_read_call[before % READ_QUEUE] = s_in_driver ? s_ref_calls : 0u;
}
static uint8_t sound_read8(void *c, uint32_t a) {
    const uint32_t before = s_tail;
    const uint8_t v = s_reads_bus.read8(c, a);
    tag_reads(before);
    return v;
}
static uint16_t sound_read16(void *c, uint32_t a) {
    const uint32_t before = s_tail;
    const uint16_t v = s_reads_bus.read16(c, a);
    tag_reads(before);
    return v;
}
static uint32_t sound_read32(void *c, uint32_t a) {
    const uint32_t before = s_tail;
    const uint32_t v = s_reads_bus.read32(c, a);
    tag_reads(before);
    return v;
}
static void note_write(uint32_t addr, uint8_t value) {
    addr &= 0xFFFFFFu;
    if (!s_in_driver || addr < 0xA00000u || addr >= 0xFF0000u || addr == 0xA11100u) return;
    if (s_write_tail - s_write_head == WRITE_QUEUE) {
        sound_bad("no room for a write to", addr, 0u, value);
        return;
    }
    s_writes[s_write_tail % WRITE_QUEUE].call = s_ref_calls;
    s_writes[s_write_tail % WRITE_QUEUE].addr = addr;
    s_writes[s_write_tail++ % WRITE_QUEUE].value = value;
}
static void sound_write8(void *c, uint32_t a, uint8_t v) {
    note_write(a, v);
    s_reads_bus.write8(c, a, v);
}
static void sound_write16(void *c, uint32_t a, uint16_t v) {
    note_write(a, (uint8_t)(v >> 8)); /* the driver writes words to $A11100 only */
    s_reads_bus.write16(c, a, v);
}

void sound_trace_insn(const m68k_t *cpu);
void sound_trace_insn(const m68k_t *cpu) {
    mdrt_trace_insn(cpu);
    if (s_ref == NULL || cpu != &s_ref->cpu) return;
    if (!s_hooked) {
        s_hooked = true;
        s_reads_bus = s_ref->cpu.bus;
        s_ref->cpu.bus.read8 = sound_read8;
        s_ref->cpu.bus.read16 = sound_read16;
        s_ref->cpu.bus.read32 = sound_read32;
        s_ref->cpu.bus.write8 = sound_write8;
        s_ref->cpu.bus.write16 = sound_write16;
    }
    const uint32_t pc = cpu->pc & 0xFFFFFFu;
    s_in_driver = pc >= DRIVER && pc < DRIVER_END;
    if (pc != DRIVER) return;
    if (s_ref_calls != s_calls) sound_bad("calls not made before", pc, s_calls & 0xFFu, s_ref_calls & 0xFFu);
    s_ref_calls++;
}

/* --- the native driver --- */

static void match(uint32_t addr, uint8_t value) {
    if (s_write_head == s_write_tail || s_writes[s_write_head % WRITE_QUEUE].call != s_calls) {
        sound_bad("a write more, to", addr, value, 0u);
        return;
    }
    const uint32_t want = s_writes[s_write_head % WRITE_QUEUE].addr;
    const uint8_t v = s_writes[s_write_head++ % WRITE_QUEUE].value;
    if (want != addr || v != value) sound_bad("a write to", addr, value, v);
    s_compared++;
}
static void native_ym(void *c, uint8_t part, uint8_t reg, uint8_t v) {
    (void)c;
    match(0xA04000u + 2u * part, reg);
    match(0xA04001u + 2u * part, v);
}
static void native_psg(void *c, uint8_t v) { (void)c; match(0xC00011u, v); }
static void native_z80_w8(void *c, uint16_t a, uint8_t v) { (void)c; match(0xA00000u + a, v); }

/* The call's next read that the native driver must make, or none. */
static bool read_waits(void) {
    for (; s_head != s_tail && s_read_call[s_head % READ_QUEUE] == s_calls; s_head++) {
        if (s_reads[s_head % READ_QUEUE].addr == 0xA01FF6u) return true;
    }
    return false;
}
static uint8_t native_z80_r8(void *c, uint16_t a) {
    (void)c;
    if (a == 0x1FF6u && read_waits()) return (uint8_t)s_reads[s_head++ % READ_QUEUE].value;
    sound_bad("a read more, of", 0xA00000u + a, 0u, 0u);
    return 0u;
}

static void show_count(void) {
    printf("sound: %u calls, %lu writes compared, %s\n", (unsigned)s_calls, s_compared,
           s_bad ? "one differs" : "0 differ");
}

#ifndef SOR1_SAT_SOUND_RUN /* sor1_sat_sound_run.c has its own */
void sor1_sound_driver(uint32_t entry);
void sor1_sound_driver(uint32_t entry) {
    static const sor1_snd_io_t io = { native_ym, native_psg, native_z80_w8, native_z80_r8, NULL };
    if (entry != DRIVER) {
        sor1_outside_slice(entry);
        return;
    }
    if (s_calls++ == 0u) {
        sor1_snd_set_io(&io);
        (void)atexit(show_count);
    }
    sor1_snd_frame();
    if (read_waits()) sound_bad("a read not made, of", 0xA01FF6u, 0u, 0u);
    if (s_write_head != s_write_tail && s_writes[s_write_head % WRITE_QUEUE].call == s_calls) {
        sound_bad("a write not made, to", s_writes[s_write_head % WRITE_QUEUE].addr, 0u,
                  s_writes[s_write_head % WRITE_QUEUE].value);
    }
}
#endif
