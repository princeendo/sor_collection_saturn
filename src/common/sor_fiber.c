#include "sor_fiber.h"

#include <string.h>

/* Machine-specific: build the first context so that switching to it calls
 * sor_fiber_trampoline(fiber) on the fiber's stack. */
void sor_fiber_ctx_make(sor_fiber_ctx_t *ctx, void *stack_top, sor_fiber_t *fiber);

static sor_fiber_t *s_current;

/* The first code a fiber runs (entered from the machine context). */
void
sor_fiber_trampoline(sor_fiber_t *fiber)
{
    fiber->entry(fiber->arg);
    fiber->finished = 1;
    for (;;) {
        sor_fiber_switch(&fiber->fiber, &fiber->main);
    }
}

void
sor_fiber_init(sor_fiber_t *fiber, void *stack, size_t stack_size,
    sor_fiber_entry_t entry, void *arg)
{
    memset(fiber, 0, sizeof(*fiber));
    memset(stack, SOR_FIBER_STACK_FILL, stack_size);
    fiber->stack = (uint8_t *)stack;
    fiber->stack_size = stack_size;
    fiber->entry = entry;
    fiber->arg = arg;
    /* 16-byte aligned top (arm64 requires it; harmless on the SH-2). */
    uintptr_t top = ((uintptr_t)stack + stack_size) & ~(uintptr_t)15u;
    sor_fiber_ctx_make(&fiber->fiber, (void *)top, fiber);
}

int
sor_fiber_resume(sor_fiber_t *fiber)
{
    if (fiber->finished) {
        return 0;
    }
    sor_fiber_t *const outer = s_current;
    s_current = fiber;
    sor_fiber_switch(&fiber->main, &fiber->fiber);
    s_current = outer;
    return !fiber->finished;
}

void
sor_fiber_yield(sor_fiber_t *fiber)
{
    sor_fiber_switch(&fiber->fiber, &fiber->main);
}

void
sor_yield_frame(void)
{
    sor_fiber_yield(s_current);
}

size_t
sor_fiber_stack_used(const sor_fiber_t *fiber)
{
    size_t untouched = 0;
    while (untouched < fiber->stack_size && fiber->stack[untouched] == SOR_FIBER_STACK_FILL) {
        untouched++;
    }
    return fiber->stack_size - untouched;
}
