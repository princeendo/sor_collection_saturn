/*
 * Collection executables' link script: Yaul 1.0.0's ldscripts/yaul.x (MIT,
 * Joe Fenton and Israel Jacquez; pinned image
 * ijacquez/yaul@sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104)
 * with one change, recorded in M0.2: `.uncached` is placed between `.data`
 * and `.bss` instead of after `.bss`.
 *
 * Why: `.uncached` holds code (`cpu_cache_purge`, an __uncached_function)
 * that must be loaded, and objcopy -O binary writes everything up to it, so
 * under yaul.x the BIN carries all of .bss as zeros. With the §3.2 regions
 * as .bss arrays (576 KiB) a game BIN would be ~750 KiB, over the 400 KiB
 * cap and the 508 KiB staging area. Here the BIN ends at .uncached; crt0
 * still zeroes .bss (__bss_start .. __bss_end) and the heap still starts at
 * __end, now equal to __bss_end.
 */

OUTPUT_FORMAT ("elf32-sh")
OUTPUT_ARCH (sh)
EXTERN (_start)
ENTRY (_start)
SEARCH_DIR ("$YAUL_INSTALL_ROOT/$YAUL_ARCH_SH_PREFIX/$YAUL_ARCH_SH_PREFIX/lib");

MEMORY {
  boot (Wx)        : ORIGIN = 0x06000000, LENGTH = 0x00000C00
  master_stack (W) : ORIGIN = 0x06004000, LENGTH = 0x00002000
  slave_stack (W)  : ORIGIN = 0x06002000, LENGTH = 0x00001400
  ram (Wx)         : ORIGIN = 0x06004000, LENGTH = 0x000FC000
}

PROVIDE (__master_stack = ORIGIN (master_stack));
PROVIDE (__master_stack_end = ORIGIN (master_stack) - LENGTH (master_stack));
PROVIDE_HIDDEN (__slave_stack = ORIGIN (slave_stack));
PROVIDE_HIDDEN (__slave_stack_end = ORIGIN (slave_stack) - LENGTH (slave_stack));

SECTIONS
{
  .text ORIGIN (ram) :
  {
     PROVIDE_HIDDEN (__text_start = .);

     *(.text)
     *(.text.*)
     *(.gnu.linkonce.t.*)

     . = ALIGN (0x10);
     __CTOR_SECTION__ = .;
     KEEP (*(.ctor))
     SHORT (0x000B) /* RTS */
     SHORT (0x0009) /* NOP */

     . = ALIGN (0x10);
     __INIT_SECTION__ = .;
     KEEP (*(.init))

     . = ALIGN (0x10);
     __DTOR_SECTION__ = .;
     KEEP (*(.dtor))
     SHORT (0x000B) /* RTS */
     SHORT (0x0009) /* NOP */

     . = ALIGN (0x10);
     __FINI_SECTION__ = .;
     KEEP (*(.fini))

     . = ALIGN (0x10);
     __CTOR_LIST__ = .;
     ___CTOR_LIST__ = .;
     LONG (((__CTOR_END__ - __CTOR_LIST__) / 4) - 2)
     KEEP (*(SORT (.ctors.*)))
     KEEP (*(.ctors))
     LONG (0x00000000)
     __CTOR_END__ = .;

     . = ALIGN (0x10);
     __DTOR_LIST__ = .;
     ___DTOR_LIST__ = .;
     LONG (((__DTOR_END__ - __DTOR_LIST__) / 4) - 2)
     KEEP (*(SORT (.dtors.*)))
     KEEP (*(.dtors))
     LONG (0x00000000)
     __DTOR_END__ = .;

     . = ALIGN (0x10);
     PROVIDE_HIDDEN (__text_end = .);
  }

  .rodata __text_end :
  {
     . = ALIGN (0x400);

     *(.rdata)
     *(.rodata)
     *(.rodata.*)
     *(.gnu.linkonce.r.*)

     . = ALIGN (0x04);
  }

  .text_hot ALIGN(0x400) : SUBALIGN(0x400)
  {
     *(.text_hot)
     *(.text_hot.*)
  }

  .data . :
  {
     . = ALIGN (0x400);
     PROVIDE_HIDDEN (__data_start = .);

     *(.data)
     *(.data.*)
     *(.gnu.linkonce.d.*)
     SORT (CONSTRUCTORS)
     *(.sdata)
     *(.sdata.*)
     *(.gnu.linkonce.s.*)

     . = ALIGN (0x10);
     PROVIDE_HIDDEN (__data_end = .);
  }

  /* Moved (M0.2): loaded right after .data, so the binary stops here. */
  .uncached (0x20000000 | __data_end) : AT (__data_end)
  {
     PROVIDE_HIDDEN (__uncached_start = .);
     *(.uncached)
     *(.uncached.*)
     . = ALIGN (0x10);
     PROVIDE_HIDDEN (__uncached_end = .);
  }

  /* Return from the uncached alias to physical RAM. State the load
   * address too, so ld need not infer it from the preceding high VMA. */
  .bss (__data_end + SIZEOF (.uncached)) : AT (__data_end + SIZEOF (.uncached))
  {
     . = ALIGN (0x400);
     PROVIDE (__bss_start = .);

     /* Yaul 1.0.0's cdfs.o keeps its 2 KiB sector buffer in .bss._state
      * with byte alignment, and the CD block transfer stores words into it:
      * at an odd address, an address error (the M2.2b slice SOR2.BIN's
      * layout put it at 0x060A8085). It goes first, at this 1 KiB boundary
      * (vdp_sync.o's 16-aligned _state may follow it). */
     *(.bss._state .bss._state.*)
     . = ALIGN (0x10);
     *(.bss)
     *(.bss.*)
     *(.gnu.linkonce.b.*)
     *(.sbss)
     *(.sbss.*)
     *(.gnu.linkonce.sb.*)
     *(.scommon)
     *(COMMON)

     . = ALIGN (0x10);
     PROVIDE (__bss_end = .);
     __bss_end__ = .;
  }

  __end = __bss_end;
  PROVIDE (_end = __bss_end);
}
