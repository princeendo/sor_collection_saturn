#ifndef SOR_FIBER_H
#define SOR_FIBER_H

/*
 * Frame-wait context switch (master plan §5.1). Game logic runs on its own
 * stack and calls sor_yield_frame() wherever the 68000 code waited for
 * VBlank, however deeply nested; the main loop resumes it once a frame.
 * setjmp/longjmp cannot resume a frame that has been left, so this is a
 * real stack switch: sor_fiber.S on the SH-2, sor_fiber_host.c (arm64 and
 * x86-64) for the host parity build, with the same C interface.
 */

#include <stddef.h>
#include <stdint.h>

/* Callee-saved state: SH-2 r8-r15, PR, GBR, MACH, MACL (12 words); arm64
 * x19-x30, sp, d8-d15 (21); x86-64 rbx, rbp, r12-r15, rsp (7). */
typedef struct {
    uintptr_t regs[24];
} sor_fiber_ctx_t;

typedef void (*sor_fiber_entry_t)(void *arg);

typedef struct {
    sor_fiber_ctx_t main;  /* the scheduler's context while the fiber runs */
    sor_fiber_ctx_t fiber; /* the fiber's context while the scheduler runs */
    uint8_t *stack;
    size_t stack_size;
    sor_fiber_entry_t entry;
    void *arg;
    int finished;
} sor_fiber_t;

#define SOR_FIBER_STACK_FILL 0x5Au /* watermark (§3.2) */

/* The x86-64 host assembly uses System V registers at both boundaries.
 * Let the Windows compiler bridge the two conventions at the C calls. */
#if defined(_WIN32) && defined(__x86_64__)
void __attribute__((sysv_abi)) sor_fiber_trampoline(sor_fiber_t *fiber);
#define SOR_SWITCH_ABI __attribute__((sysv_abi))
#else
#define SOR_SWITCH_ABI
#endif

/* Save the current context in `from` and resume `to`. */
void SOR_SWITCH_ABI sor_fiber_switch(sor_fiber_ctx_t *from, const sor_fiber_ctx_t *to);
#undef SOR_SWITCH_ABI

/* Prepare `fiber` to run entry(arg) on `stack`, filled with the watermark. */
void sor_fiber_init(sor_fiber_t *fiber, void *stack, size_t stack_size,
    sor_fiber_entry_t entry, void *arg);
/* Run the fiber until it yields or returns; returns 0 once it has returned. */
int sor_fiber_resume(sor_fiber_t *fiber);
/* From inside the fiber: back to sor_fiber_resume's caller. */
void sor_fiber_yield(sor_fiber_t *fiber);
/* Bytes of the stack ever written (from the watermark). */
size_t sor_fiber_stack_used(const sor_fiber_t *fiber);

/* The game's frame wait: yields the fiber sor_fiber_resume last ran. */
void sor_yield_frame(void);

#endif
