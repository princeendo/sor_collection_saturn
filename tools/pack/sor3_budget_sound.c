/*
 * M4.1e: sor3_sound_log, which also prints what the driver reads from the cartridge as
 * data: "read ADDRESS LENGTH", its start ($1A8008) left out. Built and run by
 * sor3_budget.py; its arguments are sor3_sound_log's.
 */
#define main sound_log_main
#include "../audio/sor3_sound_log.c"
#undef main

static bool s_seen[0x400001];

static void on_read(const m68k_t *c, uint32_t addr, uint32_t size) {
    (void)c;
    for (uint32_t i = 0; tick != 0 && i < size; i++) s_seen[addr + i] = true;
}

/* The hook sees a read only where the interpreter knows the cartridge itself. */
void mdrt_trace_insn(const m68k_t *c) {
    (void)c;
    if (cpu.bus.fast_rom != NULL) return;
    cpu.bus.fast_rom = rom;
    cpu.bus.fast_rom_size = rom_size;
    mdrt_trace_rom_read = on_read;
}

int main(int argc, char **argv) {
    const int status = sound_log_main(argc, argv);
    for (uint32_t i = 0; i < 0x400000; i++) {
        if (!s_seen[i]) continue;
        const uint32_t from = i;
        while (s_seen[i]) i++;
        printf("read %X %u\n", from, i - from);
    }
    return status;
}
