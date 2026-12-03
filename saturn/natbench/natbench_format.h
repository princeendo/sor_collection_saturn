/*
 * Native routine benchmark (EXP-0044): the calls file. Written on the host
 * by tools/host_ref/mdrt/natbench_pack.c from replay captures, read by the Saturn
 * program from the disc (CALLS.BIN). It is derived from the cartridge: it
 * lives on the disc image and under local/ or build/, never in version
 * control.
 *
 * Every field is a 32-bit big-endian word; every section starts on a
 * 16-byte boundary of the file.
 *
 *   header        NB_HEADER_WORDS words (below)
 *   pages         page_count records: the page's cartridge address, then
 *                 its 4,096 bytes; every 4 KiB page of [win_lo, win_hi)
 *                 the calls read, and only those
 *   base          64 KiB of 68000 work RAM: the first call's entry state
 *   calls         call_count records of NB_CALL_WORDS words
 *   diffs         per call, runs that turn base into its entry work RAM:
 *                 a word (offset << 16 | length), then `length` bytes,
 *                 padded to a multiple of 4; length 1..65535
 *
 * The reference figures come from the host interpreter (exact timing):
 * instructions from the entry to the return (the routine's RTS included),
 * instruction cycles (bus refresh delays excluded, as a native routine's
 * return value counts them, plus the RTS) and the state at the return.
 * The checksum is FNV-1a over the 16,384 big-endian 32-bit words of work
 * RAM: h = 2166136261; for each word w: h = (h ^ w) * 16777619.
 *
 * Cartridge placement on the Saturn. The code reads the cartridge through
 * one pointer (the CPU's fast_rom), so every page must sit at its own
 * offset from one base. The calls of one frame read only a few pages, but
 * spread over most of the 2 MiB cartridge (EXP-0044), more than either
 * work RAM's 1 MiB. Mednafen does not mirror Low work RAM at $00300000
 * (EXP-0044); High work RAM answers throughout $06000000-$07FFFFFF (checked
 * at boot). So the program reads this file into Low work RAM and copies
 * each page to $06000000 + shift + (address - win_lo), sets fast_rom to
 * $06000000 + shift - win_lo, and picks the shift so that every page
 * lands in free High work RAM: the window may span up to 2 MiB as long as
 * no two pages fall on the same 4 KiB of RAM (the packer checks).
 */
#ifndef NATBENCH_FORMAT_H
#define NATBENCH_FORMAT_H

#define NB_MAGIC 0x4E423434u /* "NB44" */
#define NB_VERSION 2u
#define NB_PAGE_SIZE 4096u
#define NB_MAX_PAGES 64u
#define NB_HIGH_WRAM_SIZE 0x100000u
#define NB_MIRROR_SPAN 0x200000u
#define NB_MAX_FILE 0x100000u /* Low work RAM */

enum {
    NB_H_MAGIC = 0,
    NB_H_VERSION,
    NB_H_FRAME,        /* the route frame the calls come from */
    NB_H_CALL_COUNT,
    NB_H_WIN_LO,       /* cartridge window, 4 KiB-aligned */
    NB_H_WIN_HI,
    NB_H_PAGE_COUNT,
    NB_H_PAGES_OFF,    /* file offsets of the sections */
    NB_H_BASE_OFF,
    NB_H_CALLS_OFF,
    NB_H_DIFFS_OFF,
    NB_H_FILE_SIZE,
    NB_H_ROM_SIZE,     /* the whole cartridge's size */
    NB_HEADER_WORDS = 16,
};

enum {
    NB_C_PC = 0,       /* entry address */
    NB_C_ROUTINE,      /* index 0..4 of the entry in natbench_routines */
    NB_C_SR,
    NB_C_D,            /* D0-D7 at entry */
    NB_C_A = NB_C_D + 8, /* A0-A7 at entry */
    NB_C_DIFF_OFF = NB_C_A + 8, /* from the start of the diffs section */
    NB_C_DIFF_BYTES,
    NB_C_REF_INSNS,    /* 68000 instructions, entry to return */
    NB_C_REF_CYCLES,   /* 68000 instruction cycles, RTS included */
    NB_C_REF_CHK,      /* work RAM checksum at the return */
    NB_C_END_PC,
    NB_C_END_SR,
    NB_C_END_D,        /* D0-D7 at the return */
    NB_C_END_A = NB_C_END_D + 8,
    NB_C_USED = NB_C_END_A + 8,
    NB_CALL_WORDS = 48,
};

#define NB_ROUTINES 5

#endif
