/*
 * SH-2 frame-wait context switch (master plan §5.1).
 *
 * void sor_fiber_switch(sor_fiber_ctx_t *from (r4), const sor_fiber_ctx_t *to (r5))
 * ctx words: r8 r9 r10 r11 r12 r13 r14 r15 pr gbr mach macl
 *
 * void sor_fiber_ctx_make(sor_fiber_ctx_t *ctx (r4), void *stack_top (r5),
 *     sor_fiber_t *fiber (r6))
 * builds a context whose first switch enters sor_fiber_trampoline(fiber)
 * on the new stack (r8 carries the argument across the switch).
 */
        .text
        .align  2
        .global _sor_fiber_switch
        .type   _sor_fiber_switch, @function
_sor_fiber_switch:
        add     #48, r4
        sts.l   macl, @-r4
        sts.l   mach, @-r4
        stc.l   gbr, @-r4
        sts.l   pr, @-r4
        mov.l   r15, @-r4
        mov.l   r14, @-r4
        mov.l   r13, @-r4
        mov.l   r12, @-r4
        mov.l   r11, @-r4
        mov.l   r10, @-r4
        mov.l   r9, @-r4
        mov.l   r8, @-r4
        mov.l   @r5+, r8
        mov.l   @r5+, r9
        mov.l   @r5+, r10
        mov.l   @r5+, r11
        mov.l   @r5+, r12
        mov.l   @r5+, r13
        mov.l   @r5+, r14
        mov.l   @r5+, r15
        lds.l   @r5+, pr
        ldc.l   @r5+, gbr
        lds.l   @r5+, mach
        lds.l   @r5+, macl
        rts
        nop
        .size   _sor_fiber_switch, . - _sor_fiber_switch

        .align  2
        .type   _sor_fiber_start, @function
_sor_fiber_start:
        mov.l   .Ltrampoline, r0
        jsr     @r0
        mov     r8, r4          /* delay slot: the fiber argument */
1:      bra     1b              /* the trampoline never returns */
        nop
        .align  2
.Ltrampoline:
        .long   _sor_fiber_trampoline
        .size   _sor_fiber_start, . - _sor_fiber_start

        .align  2
        .global _sor_fiber_ctx_make
        .type   _sor_fiber_ctx_make, @function
_sor_fiber_ctx_make:
        mov     #0, r0
        mov     r4, r1
        mov     #12, r2
2:      mov.l   r0, @r1         /* zero the 12 words */
        dt      r2
        bf/s    2b
        add     #4, r1
        mov.l   r6, @r4         /* r8 = fiber */
        mov.l   r5, @(28, r4)   /* r15 = stack top */
        mov.l   .Lstart, r1
        mov.l   r1, @(32, r4)   /* pr = sor_fiber_start */
        stc     gbr, r1
        rts
        mov.l   r1, @(36, r4)   /* delay slot: gbr = the caller's */
        .align  2
.Lstart:
        .long   _sor_fiber_start
        .size   _sor_fiber_ctx_make, . - _sor_fiber_ctx_make
