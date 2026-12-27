/*
 * The sound writes of a Streets of Rage 3 / Bare Knuckle III request, as a log
 * in the form of run_mdrt --sound-log ("MCLK PORT VALUE"; M4.1d-sound).
 *
 * Usage: sor3_sound_log ROM FRAMES OUT.snd [FRAME:REQUEST ...]
 *
 * The cartridge's own driver runs, nothing else of the game: its start at
 * $1A8008, then once a frame the tick ($1A8000), and half a frame before it the
 * requests due for it ($1A8004, all of D0 in hexadecimal: the queue's long). Not
 * right before it: at a song's start the Z80 releases all keys, then drops a block
 * that came meanwhile ($02EF). The game asks for songs early enough. The 68000 is
 * tools/host_ref/mdrt/m68k.c. Unlike run_mdrt this also has a Z80, because the
 * driver hands every FM write to it: the instructions that the driver's Z80
 * program uses, with their T-states, and a stop on any other. Writes of the
 * YM2612's register $2A are logged as port 5, like run_mdrt's samples, and each
 * sample's start as port 6 with its number; port 7 is the start of a tick's FM writes,
 * with the low byte of the tick's frame.
 * Frames count from FIRST_FRAME. Prints the DAC writes; the hand-overs that waited
 * for the Z80 and the longest wait; the mean T-states between DAC writes while no FM
 * block is copied; and how often each sample was started, by a song (command
 * $10) and by an effect ($11).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "m68k.h"

enum {
    FRAME_MCLK = 262 * 3420,
    CPU_MCLK = 7,
    Z80_MCLK = 15,
    YM_BUSY_MCLK = 32 * 6 * 7, /* after a data write */
    BANK_READ_T = 3,           /* a Z80 read of the cartridge (EXP-0061) */
    FIRST_FRAME = 4,           /* the driver's start takes the frames before it */
    COPY = 0x0331, COPY_END = 0x054B, /* the Z80 program's copy of a block */
    PLAY_SONG = 0x0490, PLAY_EFFECT = 0x04E5, /* HL: the sample's number */
};

static uint8_t *rom;
static uint32_t rom_size;
static uint8_t wram[0x10000], zram[0x2000];
static m68k_t cpu;
static FILE *out;
static int64_t now68, nowz, base68, ym_busy, last_dac;
static bool z_reset = true, z_held;
static uint8_t ym_addr[2];
static uint32_t bank;
static unsigned long dac_writes, idle_gaps;
static int64_t idle_mclk, longest;
static unsigned waits;
static long tick;
static bool idle;
static unsigned played[2][256];

static void fail(const char *what, uint32_t at) {
    fprintf(stderr, "sor3_sound_log: %s at $%06X\n", what, at);
    exit(1);
}

static void ym_write(int64_t t, unsigned port, uint8_t v) {
    if ((port & 1) == 0) {
        ym_addr[port >> 1] = v;
    } else {
        ym_busy = t + YM_BUSY_MCLK;
        if (port == 1 && ym_addr[0] == 0x2A) {
            fprintf(out, "%lld 5 %02X\n", (long long)t, v);
            if (idle && t - last_dac < 2000 * Z80_MCLK) { /* not across a silence */
                idle_gaps++;
                idle_mclk += t - last_dac;
            }
            idle = true;
            last_dac = t;
            dac_writes++;
            return;
        }
    }
    if (port == 0 && v == 0x2A) return; /* part of the DAC write */
    fprintf(out, "%lld %u %02X\n", (long long)t, port, v);
}

/* --- Z80: only what the driver's program ($1A9FAE) uses --- */

static struct { uint8_t r[8], alt[8], f, a2, f2; uint16_t pc, sp, ix, iy; } z;
enum { B, C, D, E, H, L, F_, A };
enum { FC = 1, FZ = 0x40 };

static uint8_t zr(uint16_t a) {
    if (a < 0x4000) return zram[a & 0x1FFF];
    if (a < 0x6000) return nowz < ym_busy ? 0x80 : 0;
    if (a < 0x8000) fail("Z80 read", a);
    nowz += BANK_READ_T * Z80_MCLK;
    const uint32_t at = (bank << 15) | (a & 0x7FFF);
    return at < rom_size ? rom[at] : 0xFF;
}
static void zw(uint16_t a, uint8_t v) {
    if (a < 0x4000) zram[a & 0x1FFF] = v;
    else if (a < 0x6000) ym_write(nowz, a & 3, v);
    else if (a < 0x6100) bank = (bank >> 1) | ((uint32_t)(v & 1) << 8);
    else fail("Z80 write", a);
}
static uint16_t rp(int p) { return p == 3 ? z.sp : (uint16_t)(z.r[2 * p] << 8 | z.r[2 * p + 1]); }
static void set_rp(int p, uint16_t v) {
    if (p == 3) z.sp = v;
    else { z.r[2 * p] = v >> 8; z.r[2 * p + 1] = (uint8_t)v; }
}
static uint8_t imm(void) { return zr(z.pc++); }
static uint16_t imm16(void) { const uint8_t lo = imm(); return (uint16_t)(imm() << 8 | lo); }
static uint8_t get(int r) { return r == 6 ? zr(rp(2)) : z.r[r]; }
static void put(int r, uint8_t v) { if (r == 6) zw(rp(2), v); else z.r[r] = v; }
static void push(uint16_t v) { zw(--z.sp, v >> 8); zw(--z.sp, (uint8_t)v); }
static uint16_t pop(void) { const uint8_t lo = zr(z.sp++); return (uint16_t)(zr(z.sp++) << 8 | lo); }
static bool cond(int c) {
    const bool set = z.f & (c < 2 ? FZ : FC);
    if (c > 3) fail("Z80 condition", z.pc);
    return set == (c & 1);
}
static void zero(uint8_t v, bool carry) { z.f = (uint8_t)((v ? 0 : FZ) | (carry ? FC : 0)); }
static void alu(int op, uint8_t v) {
    const int a = z.r[A];
    int n = a;
    switch (op) {
    case 0: n = a + v; break;
    case 2: case 7: n = a - v; break;
    case 4: n = a & v; break;
    case 5: n = a ^ v; break;
    case 6: n = a | v; break;
    default: fail("Z80 arithmetic", z.pc);
    }
    zero((uint8_t)n, n < 0 || n > 255);
    if (op != 7) z.r[A] = (uint8_t)n;
}

/* One instruction; returns its T-states (the waits for the cartridge are added in zr). */
static int z80_step(void) {
    const uint16_t at = z.pc;
    const uint8_t op = imm();
    const int y = op >> 3 & 7, x = op & 7;
    if (op >= 0x40 && op < 0x80 && op != 0x76) {
        put(y, get(x));
        return x == 6 || y == 6 ? 7 : 4;
    }
    if (op >= 0x80 && op < 0xC0) {
        alu(y, get(x));
        return x == 6 ? 7 : 4;
    }
    if (op < 0x40) {
        switch (x) {
        case 0:
            if (y == 0) return 4;
            if (y == 1) {
                uint8_t t = z.r[A]; z.r[A] = z.a2; z.a2 = t;
                t = z.f; z.f = z.f2; z.f2 = t;
                return 4;
            }
            {
                const int8_t e = (int8_t)imm();
                const bool take = y == 2 ? --z.r[B] != 0 : y == 3 || cond(y - 4);
                if (take) z.pc = (uint16_t)(z.pc + e);
                return (take ? 12 : 7) + (y == 2);
            }
        case 1:
            if (y & 1) { set_rp(2, (uint16_t)(rp(2) + rp(y >> 1))); return 11; } /* C is not used after it */
            set_rp(y >> 1, imm16());
            return 10;
        case 2: {
            if (y < 4) break;
            const uint16_t a = imm16();
            if (y == 4) { zw(a, z.r[L]); zw(a + 1, z.r[H]); return 16; }
            if (y == 5) { z.r[L] = zr(a); z.r[H] = zr(a + 1); return 16; }
            if (y == 6) zw(a, z.r[A]); else z.r[A] = zr(a);
            return 13;
        }
        case 3: set_rp(y >> 1, (uint16_t)(rp(y >> 1) + (y & 1 ? -1 : 1))); return 6;
        case 4: case 5: {
            const uint8_t v = (uint8_t)(get(y) + (x == 4 ? 1 : -1));
            put(y, v);
            zero(v, z.f & FC);
            return y == 6 ? 11 : 4;
        }
        case 6: put(y, imm()); return y == 6 ? 10 : 7;
        case 7:
            if (y > 1) break;
            z.f = (uint8_t)((z.f & FZ) | (y ? z.r[A] & 1 : z.r[A] >> 7));
            z.r[A] = (uint8_t)(y ? z.r[A] >> 1 | z.r[A] << 7 : z.r[A] << 1 | z.r[A] >> 7);
            return 4;
        default: break;
        }
        fail("Z80 instruction", at);
    }
    switch (op) {
    case 0xC9: z.pc = pop(); return 10;
    case 0xC3: z.pc = imm16(); return 10;
    case 0xCD: { const uint16_t a = imm16(); push(z.pc); z.pc = a; return 17; }
    case 0xD9:
        for (int i = 0; i < 6; i++) { const uint8_t t = z.r[i]; z.r[i] = z.alt[i]; z.alt[i] = t; }
        return 4;
    case 0xEB:
        for (int i = 0; i < 2; i++) { const uint8_t t = z.r[D + i]; z.r[D + i] = z.r[H + i]; z.r[H + i] = t; }
        return 4;
    case 0xF3: return 4;
    case 0xCB: {
        const uint8_t b = imm();
        if (b >> 6 != 1) break;
        zero((uint8_t)(get(b & 7) & 1 << (b >> 3 & 7)), z.f & FC);
        return (b & 7) == 6 ? 12 : 8;
    }
    case 0xDD: case 0xFD: {
        uint16_t *i = op == 0xDD ? &z.ix : &z.iy;
        const uint8_t o = imm();
        if (o == 0x21) { *i = imm16(); return 14; }
        const uint16_t a = (uint16_t)(*i + (int8_t)imm());
        if (o == 0xCB) {
            const uint8_t b = imm();
            nowz += 16 * Z80_MCLK; /* the read is in the instruction's last part */
            if (b >> 6 != 1) break;
            zero((uint8_t)(zr(a) & 1 << (b >> 3 & 7)), z.f & FC);
            return 20 - 16;
        }
        nowz += 16 * Z80_MCLK;
        if (o == 0x36) zw(a, imm());
        else if (o >= 0x70 && o < 0x78 && o != 0x76) zw(a, z.r[o & 7]);
        else break;
        return 19 - 16;
    }
    default:
        if (op >= 0xC0 && x == 6) { alu(y, imm()); return 7; }
        if (op >= 0xC0 && x == 2) { const uint16_t a = imm16(); if (cond(y)) z.pc = a; return 10; }
        if (op >= 0xC0 && x == 4) {
            const uint16_t a = imm16();
            if (!cond(y)) return 10;
            push(z.pc);
            z.pc = a;
            return 17;
        }
        if (op >= 0xC0 && (x == 1 || x == 5) && !(y & 1) && y < 6) {
            if (x == 1) set_rp(y >> 1, pop()); else push(rp(y >> 1));
            return x == 1 ? 10 : 11;
        }
    }
    fail("Z80 instruction", at);
    return 0;
}

static void z80_to(int64_t t) {
    if (z_reset || z_held) {
        if (nowz < t) nowz = t;
        return;
    }
    while (nowz < t) {
        if (z.pc == COPY) fprintf(out, "%lld 7 %02lX\n", (long long)nowz, tick & 0xFF);
        if (z.pc >= COPY && z.pc < COPY_END) idle = false;
        if (z.pc == PLAY_SONG || z.pc == PLAY_EFFECT) {
            const uint8_t n = zram[rp(2) & 0x1FFF];
            played[z.pc == PLAY_EFFECT][n]++;
            fprintf(out, "%lld 6 %02X\n", (long long)nowz, n);
        }
        nowz += z80_step() * Z80_MCLK;
    }
}

/* --- the 68000's bus --- */

static uint8_t r8(void *c, uint32_t a) {
    (void)c;
    a &= 0xFFFFFF;
    if (a < rom_size) return rom[a];
    if (a >= 0xE00000) return wram[a & 0xFFFF];
    if (a >= 0xA00000 && a < 0xA04000) return zram[a & 0x1FFF];
    if (a >= 0xA04000 && a < 0xA06000) return now68 < ym_busy ? 0x80 : 0;
    if (a == 0xA11100 || a == 0xA11101) return a & 1 ? 0 : !(z_held || z_reset);
    fail("68000 read", a);
    return 0;
}
static uint16_t r16(void *c, uint32_t a) { return (uint16_t)(r8(c, a) << 8 | r8(c, a + 1)); }
static uint32_t r32(void *c, uint32_t a) { return (uint32_t)r16(c, a) << 16 | r16(c, a + 2); }
static void w8(void *c, uint32_t a, uint8_t v) {
    (void)c;
    a &= 0xFFFFFF;
    if (a >= 0xE00000) wram[a & 0xFFFF] = v;
    else if (a >= 0xA00000 && a < 0xA04000) zram[a & 0x1FFF] = v;
    else if (a >= 0xA04000 && a < 0xA06000) ym_write(now68, a & 3, v);
    else if (a == 0xC00011) fprintf(out, "%lld 4 %02X\n", (long long)now68, v);
    else fail("68000 write", a);
}

/*
 * The driver hands a tick's FM writes over at the tick's end. If the Z80 still
 * copies the ones before, they go a frame late, from then on until a tick
 * happens to find it done; after a block of a frame's length a tick is lost.
 * Which ticks, hangs on some 100 T-states of 59,736, so that passes of a song
 * differ (research/m4.1d-sor3-sound.md, section 6). Here the 68000 waits
 * instead: every pass is alike and FM and PSG keep together.
 */
static void wait_for_z80(void) {
    if (zram[4] == 0 || z_reset || z_held) return;
    const int64_t from = now68;
    while (zram[4] != 0) z80_to(nowz + 1);
    now68 = nowz;
    base68 += now68 - from;
    waits++;
    if (now68 - from > longest) longest = now68 - from;
}
static void w16(void *c, uint32_t a, uint16_t v) {
    a &= 0xFFFFFF;
    if (a == 0xA11100) {
        if (v >> 8 & 1) wait_for_z80();
        z_held = v >> 8 & 1;
    }
    else if (a == 0xA11200) {
        z_reset = !(v >> 8 & 1);
        if (z_reset) z.pc = 0;
    } else { w8(c, a, (uint8_t)(v >> 8)); w8(c, a + 1, (uint8_t)v); }
}
static void w32(void *c, uint32_t a, uint32_t v) { w16(c, a, (uint16_t)(v >> 16)); w16(c, a + 2, (uint16_t)v); }

static void call(uint32_t pc, uint32_t d0) {
    cpu.d[0] = d0;
    cpu.a[7] = 0xFFFFF7F0;
    w32(NULL, 0xFFF7F0, 0x200);
    cpu.pc = pc;
    base68 = now68 - (int64_t)cpu.cycles * CPU_MCLK;
    while (cpu.pc != 0x200) {
        if (cpu.faulted) fail("68000 fault", cpu.fault_pc);
        m68k_run(&cpu, 1);
        now68 = base68 + (int64_t)cpu.cycles * CPU_MCLK;
        z80_to(now68);
    }
}

int main(int argc, char **argv) {
    FILE *in = argc > 3 ? fopen(argv[1], "rb") : NULL;
    if (in == NULL) {
        fprintf(stderr, "Usage: %s ROM FRAMES OUT.snd [FRAME:REQUEST ...]\n", argv[0]);
        return 2;
    }
    rom = malloc(0x400000);
    rom_size = (uint32_t)fread(rom, 1, 0x400000, in);
    fclose(in);
    if (rom_size < 0x200000 || memcmp(rom + 0x1A8010, "Ancient Music", 13) != 0) {
        fprintf(stderr, "%s: no SoR3 sound driver at $1A8000\n", argv[1]);
        return 1;
    }
    out = fopen(argv[3], "w");
    if (out == NULL) {
        perror(argv[3]);
        return 1;
    }
    const m68k_bus_t bus = {.read8 = r8, .read16 = r16, .read32 = r32, .write8 = w8, .write16 = w16, .write32 = w32};
    m68k_init(&cpu, &bus);
    cpu.sr = 0x2700;
    cpu.refresh_period = 128; /* the bus refresh, as md_bus.c */
    call(0x1A8008, 0);
    if (now68 > FIRST_FRAME * (int64_t)FRAME_MCLK) fail("a long start", 0x1A8008);
    const long frames = atol(argv[2]);
    for (long f = FIRST_FRAME; f < frames; f++) {
        const int64_t t = f * (int64_t)FRAME_MCLK;
        for (int i = 4; i < argc; i++) {
            char *end;
            if (strtol(argv[i], &end, 10) != f || *end != ':') continue;
            if (now68 < t - FRAME_MCLK / 2) now68 = t - FRAME_MCLK / 2;
            z80_to(now68);
            call(0x1A8004, (uint32_t)strtoul(end + 1, NULL, 16));
        }
        /* A request that had to wait for the Z80's bus may end after t: the tick is late then. */
        if (now68 > t + FRAME_MCLK * 3 / 4) fail("a tick longer than its frame", 0x1A8000);
        if (now68 < t) now68 = t;
        z80_to(now68);
        tick = f;
        call(0x1A8000, 0);
    }
    z80_to(frames * (int64_t)FRAME_MCLK);
    if (fclose(out) != 0) {
        perror(argv[3]);
        return 1;
    }
    printf("dac_writes %lu\nwaits %u\nlongest_wait_t %lld\nidle_t %.2f\n", dac_writes, waits, (long long)(longest / Z80_MCLK), idle_gaps ? (double)idle_mclk / (double)idle_gaps / Z80_MCLK : 0.0);
    for (int e = 0; e < 2; e++)
        for (int n = 0; n < 256; n++)
            if (played[e][n]) printf("%s_%02X %u\n", e ? "effect" : "song", n, played[e][n]);
    return 0;
}
