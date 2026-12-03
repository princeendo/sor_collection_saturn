/*
 * Cold translated code in Low WRAM (EXP-0066). This script follows Yaul's
 * yaul.x on the link line and its SECTIONS adds to that script's (INSERT
 * does not work there). The regions tools/host_ref/m68k/aot_recomp.py marks
 * AOT_COLD, and their tables, are linked at __aot_cold_addr; the Makefile
 * leaves the section out of the program's binary and writes it to the disc
 * as COLD.BIN, which main.c reads to that address at boot and checks
 * against the tags of .aot_cold_head and .aot_cold_tail. The section is a
 * whole number of CD sectors. (C names lose one leading underscore.)
 */
SECTIONS
{
  .aot_cold __aot_cold_addr : AT (__aot_cold_addr)
  {
     __aot_cold_start = .;
     KEEP (*(.aot_cold_head))
     *(.aot_cold)
     *(.aot_cold.*)
     *(.aot_cold_data)
     *(.aot_cold_data.*)
     . = ALIGN (4);
     __aot_cold_tail_at = .;
     KEEP (*(.aot_cold_tail))
     . = ALIGN (2048);
     __aot_cold_end = .;
  }
}

ASSERT (__aot_cold_end <= __aot_cold_limit, "cold translated code overflows its Low WRAM")
