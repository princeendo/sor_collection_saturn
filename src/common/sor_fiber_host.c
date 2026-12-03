/*
 * Host twin of sor_fiber.S for the parity build (master plan §5.1): the same
 * switch on arm64 (AAPCS64: x19-x30, sp, d8-d15) and x86-64 (System V:
 * rbx, rbp, r12-r15, rsp, with the return address on the stack).
 */
#include "sor_fiber.h"

void sor_fiber_trampoline(sor_fiber_t *fiber);

#if defined(__APPLE__)
#define SYM(name) "_" #name
#else
#define SYM(name) #name
#endif

#if defined(__aarch64__)
/* ctx: x19..x28 [0..9], x29 [10], x30 [11], sp [12], d8..d15 [13..20] */
__asm__(
    ".text\n"
    ".p2align 2\n"
    ".globl " SYM(sor_fiber_switch) "\n"
    SYM(sor_fiber_switch) ":\n"
    "  stp x19, x20, [x0, #0]\n"
    "  stp x21, x22, [x0, #16]\n"
    "  stp x23, x24, [x0, #32]\n"
    "  stp x25, x26, [x0, #48]\n"
    "  stp x27, x28, [x0, #64]\n"
    "  stp x29, x30, [x0, #80]\n"
    "  mov x9, sp\n"
    "  str x9, [x0, #96]\n"
    "  stp d8, d9, [x0, #104]\n"
    "  stp d10, d11, [x0, #120]\n"
    "  stp d12, d13, [x0, #136]\n"
    "  stp d14, d15, [x0, #152]\n"
    "  ldp x19, x20, [x1, #0]\n"
    "  ldp x21, x22, [x1, #16]\n"
    "  ldp x23, x24, [x1, #32]\n"
    "  ldp x25, x26, [x1, #48]\n"
    "  ldp x27, x28, [x1, #64]\n"
    "  ldp x29, x30, [x1, #80]\n"
    "  ldr x9, [x1, #96]\n"
    "  mov sp, x9\n"
    "  ldp d8, d9, [x1, #104]\n"
    "  ldp d10, d11, [x1, #120]\n"
    "  ldp d12, d13, [x1, #136]\n"
    "  ldp d14, d15, [x1, #152]\n"
    "  ret\n"
    ".p2align 2\n"
    "sor_fiber_host_start:\n"
    "  mov x0, x19\n"
    "  bl " SYM(sor_fiber_trampoline) "\n"
    "  brk #0\n");

void sor_fiber_host_start(void) __asm__("sor_fiber_host_start");

void
sor_fiber_ctx_make(sor_fiber_ctx_t *ctx, void *stack_top, sor_fiber_t *fiber)
{
    for (unsigned i = 0; i < 24u; i++) {
        ctx->regs[i] = 0;
    }
    ctx->regs[0] = (uintptr_t)fiber;               /* x19 */
    ctx->regs[11] = (uintptr_t)sor_fiber_host_start; /* x30 */
    ctx->regs[12] = (uintptr_t)stack_top;          /* sp */
}

#elif defined(__x86_64__)
/* ctx: rbx [0], rbp [1], r12..r15 [2..5], rsp [6] */
__asm__(
    ".text\n"
    ".globl " SYM(sor_fiber_switch) "\n"
    SYM(sor_fiber_switch) ":\n"
    "  movq %rbx, 0(%rdi)\n"
    "  movq %rbp, 8(%rdi)\n"
    "  movq %r12, 16(%rdi)\n"
    "  movq %r13, 24(%rdi)\n"
    "  movq %r14, 32(%rdi)\n"
    "  movq %r15, 40(%rdi)\n"
    "  movq %rsp, 48(%rdi)\n"
    "  movq 0(%rsi), %rbx\n"
    "  movq 8(%rsi), %rbp\n"
    "  movq 16(%rsi), %r12\n"
    "  movq 24(%rsi), %r13\n"
    "  movq 32(%rsi), %r14\n"
    "  movq 40(%rsi), %r15\n"
    "  movq 48(%rsi), %rsp\n"
    "  ret\n"
    "sor_fiber_host_start:\n"
    "  movq %rbx, %rdi\n"
    "  call " SYM(sor_fiber_trampoline) "\n"
    "  ud2\n");

void sor_fiber_host_start(void) __asm__("sor_fiber_host_start");

void
sor_fiber_ctx_make(sor_fiber_ctx_t *ctx, void *stack_top, sor_fiber_t *fiber)
{
    for (unsigned i = 0; i < 24u; i++) {
        ctx->regs[i] = 0;
    }
    /* The switch's `ret` pops the start address, leaving rsp 16-byte
     * aligned, so its `call` enters the trampoline as the ABI expects. */
    uintptr_t *sp = (uintptr_t *)stack_top;
    *--sp = 0;                                 /* alignment slots: after */
    *--sp = 0;                                 /* the pop, rsp is 16-aligned */
    *--sp = (uintptr_t)sor_fiber_host_start;   /* popped by ret */
    ctx->regs[0] = (uintptr_t)fiber;           /* rbx */
    ctx->regs[6] = (uintptr_t)sp;              /* rsp */
}

#else
#error "sor_fiber_host.c supports arm64 and x86-64"
#endif
