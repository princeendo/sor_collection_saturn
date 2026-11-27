/*
 * $020DF4: one animation tick for one object (EXP-0043).
 *
 * Input: A5 the object. Clears flag 0 (last frame shown). An object with a
 * script event pending (flag 5) is left alone; one that is not visible
 * (flag 4 clear) gets current animation $FFFF, so a request is always new
 * once it shows again.
 *
 * A visible object whose requested animation (+$0E, bit 0 ignored) differs
 * from the current one (+$10) starts it: the animation set at +$0C selects
 * a table of script offsets (the long table at $020EAC, indexed by set * 2),
 * the request selects an offset in it, and the script there begins with
 * its frame count; position 2 is its first frame. Otherwise, unless the
 * game is paused ($FFFC3F) or the animation is held (flag 1), the frame
 * timer (+$16) counts down; at zero the next frame starts, and after the
 * last frame (+$18 reaches zero) the animation starts again.
 *
 * Starting a frame: the script entry at the position is
 *   +0 word timer, +2 long frame pointer (020D0E), [+6 event data]
 * so the position is stored as the frame offset (+$1C) and its timer loaded.
 * Objects below $FFFA00 also clear bit 1 of +$49. With flag 7 the frame has
 * event data: its address goes to +$3C, the position skips it, and flag 5
 * is set.
 *
 * Needs: the object in work RAM; otherwise the CPU faults.
 *
 * Leaves: D2-D7, A0, A2-A5, A7 unchanged.
 * Scratch: D0, D1, A1, A6 (the original leaves the request, the set index
 * and script pointers in them; no caller reads them after the call).
 *
 * Cycles: the original's instruction times summed per path.
 */
#include "../native.h"
#include "sor2.h"

enum {
    PAUSED = 0xFC3Fu,
    ANIMATION_SETS = 0x00020EACu, /* in the cartridge, beside the code */
    SMALL_OBJECTS = 0xFFFFFA00u,
};

/* Start the frame at the object's script position; returns its cycles. */
static uint32_t start_frame(m68k_t *cpu, uint8_t *ram, uint32_t obj, uint32_t script) {
    uint32_t cycles = 60u;
    const uint16_t position = nat_ram_r16(ram, obj + 0x1Au);
    nat_ram_w16(ram, obj + 0x1Cu, position);
    const uint32_t entry = script + nat_sx16(position);
    nat_ram_w16(ram, obj + 0x16u, nat_r16(cpu, entry));
    if (obj < SMALL_OBJECTS) {
        nat_ram_w8(ram, obj + 0x49u, (uint8_t)(nat_ram_r8(ram, obj + 0x49u) & ~0x02u));
        cycles += 28u;
    } else {
        cycles += 10u;
    }
    if ((nat_ram_r8(ram, obj + 0x1Eu) & 0x80u) != 0u) {
        nat_ram_w32(ram, obj + 0x3Cu, entry + 6u);
        nat_ram_w16(ram, obj + 0x1Au, (uint16_t)(nat_ram_r16(ram, obj + 0x1Au) + 6u));
        nat_ram_w8(ram, obj + 0x1Eu, (uint8_t)(nat_ram_r8(ram, obj + 0x1Eu) | 0x20u));
        cycles += 88u;
    } else {
        cycles += 26u;
    }
    return cycles;
}

/* Start animation `request` of the object's set; returns its cycles. */
static uint32_t start_animation(m68k_t *cpu, uint8_t *ram, uint32_t obj, uint16_t request) {
    const uint16_t set = (uint16_t)((nat_ram_r16(ram, obj + 0x0Cu) & 0xFFFEu) * 2u);
    const uint32_t offsets = nat_r32(cpu, ANIMATION_SETS + nat_sx16(set));
    nat_ram_w16(ram, obj + 0x10u, request);
    const uint32_t slot = offsets + nat_sx16(request);
    const uint32_t script = slot + nat_sx16(nat_r16(cpu, slot));
    nat_ram_w32(ram, obj + 0x12u, script);
    nat_ram_w16(ram, obj + 0x18u, nat_r16(cpu, script));
    nat_ram_w16(ram, obj + 0x1Au, 2u);
    return 136u + start_frame(cpu, ram, obj, script);
}

uint32_t sor2_020df4_animate(m68k_t *cpu) {
    uint8_t *const ram = nat_wram(cpu);
    const uint32_t obj = cpu->a[5];
    if (ram == 0 || !nat_in_wram(obj)) {
        return nat_fault(cpu);
    }
    const uint8_t flags = (uint8_t)(nat_ram_r8(ram, obj + 0x1Eu) & ~0x01u);
    nat_ram_w8(ram, obj + 0x1Eu, flags);
    if ((flags & 0x20u) != 0u) {
        return 46u; /* an event is pending */
    }
    if ((flags & 0x10u) == 0u) {
        nat_ram_w16(ram, obj + 0x10u, 0xFFFFu); /* hidden: forget the animation */
        return 84u;
    }

    const uint16_t request = (uint16_t)(nat_ram_r16(ram, obj + 0x0Eu) & 0xFFFEu);
    if (request != nat_ram_r16(ram, obj + 0x10u)) {
        return 112u + start_animation(cpu, ram, obj, request);
    }
    if (nat_ram_r8(ram, PAUSED) != 0u) {
        return 136u;
    }
    if ((nat_ram_r8(ram, obj + 0x1Eu) & 0x02u) != 0u) {
        return 164u; /* held */
    }
    const uint16_t timer = (uint16_t)(nat_ram_r16(ram, obj + 0x16u) - 1u);
    nat_ram_w16(ram, obj + 0x16u, timer);
    if (timer != 0u) {
        return 192u;
    }
    const uint16_t frames_left = (uint16_t)(nat_ram_r16(ram, obj + 0x18u) - 1u);
    nat_ram_w16(ram, obj + 0x18u, frames_left);
    if (frames_left == 0u) {
        return 216u + start_animation(cpu, ram, obj, request); /* loop */
    }
    const uint32_t script = nat_ram_r32(ram, obj + 0x12u);
    nat_ram_w16(ram, obj + 0x1Au, (uint16_t)(nat_ram_r16(ram, obj + 0x1Au) + 6u));
    return 250u + start_frame(cpu, ram, obj, script);
}
