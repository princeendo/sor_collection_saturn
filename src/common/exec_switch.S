/*
 * exec_switch_stub (master plan §3.1 step 6). Copied to EXEC_STUB_ADDR
 * (0x002FF000) and entered through its cache-through alias with every
 * interrupt masked: no High WRAM reference, no CD access, only PC-relative
 * constants, so it runs wherever it is copied.
 *
 *   r4 = bytes of the staged image at 0x20250000 (rounded up to words)
 *
 * R15 = 0x002FEE00; copy to 0x26004000 (cache-through); purge and
 * re-enable the SH-2 cache (CCR, four-way); R15 = 0x06004000; jump there.
 */
        .text
        .align  2
        .global _exec_switch_stub
        .global _exec_switch_stub_end
_exec_switch_stub:
        mov.l   .Lstack, r15
        mov.l   .Lsrc, r1
        mov.l   .Ldst, r2
        add     #3, r4
        shlr2   r4
        tst     r4, r4
        bt      2f
1:      mov.l   @r1+, r0
        mov.l   r0, @r2
        dt      r4
        bf/s    1b
        add     #4, r2
2:      mov.l   .Lccr, r1
        mov     #0x00, r0
        mov.b   r0, @r1         /* cache off */
        mov     #0x10, r0
        mov.b   r0, @r1         /* purge every line */
        mov     #0x01, r0
        mov.b   r0, @r1         /* cache on, four-way */
        mov.l   .Lentry, r1
        mov     r1, r15
        jmp     @r1
        nop
        .align  2
.Lstack: .long  0x002FEE00
.Lsrc:   .long  0x20250000
.Ldst:   .long  0x26004000
.Lccr:   .long  0xFFFFFE92
.Lentry: .long  0x06004000
_exec_switch_stub_end:
