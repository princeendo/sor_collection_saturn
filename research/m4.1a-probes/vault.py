"""6.4: C while holding kind $4A, and what gives the enemy its +$58 bit 7 back.

For each edition: a hold is found, then C is pressed at several frames of it for each
of the eight values of +$DF; then, after such a C, 6,000 frames with life held, and one
lost life, with the writes that set bit 7.
"""

from bot import pad

from common import boot

A = 0xE100
HELD = 0x16, 0x1A


def step(lab, buttons):
    """One frame with lives held and the enemy's bars full, so that the hold recurs."""
    lab.poke(0xDF8A, 0, 2)
    if lab.h(A + 0x8A) < 5:
        lab.poke(A + 0x8A, 0, 3)
    return lab.run("1:" + buttons)


def hold(g):
    """The first frame in which the player holds the enemy of 6.4."""
    lab = boot(g)
    lab.poke(0xFB02, 0, 4, 0, 6)
    lab.poke(0xFB06, 0, 0)
    lab.poke(0xFB00, 0, 0x0C)
    while lab.f < 100000:
        if lab.h(0xFB00) != 0x0E:
            lab.run("4:C 36:-")
            continue
        if lab.h(A + 0x0C) == 0x4A and lab.h(A) == 0x0C and lab.h(0xDF00) in HELD:
            return lab
        lab.poke(0xDF6C, 52)
        x, y = lab.sh(A + 0x40) - lab.sh(0xDF40), lab.sh(A + 0x44) - lab.sh(0xDF44)
        walk = "D" * (y > 1) + "U" * (y < -1) + ("R" if x > 0 else "L")
        step(lab, pad(lab, lab.f, 0) if lab.f // 600 % 2 else walk)
    raise SystemExit(f"{g}: no hold")


def press(lab, at, frames):
    """C at frame `at` of the hold (None: never); the frame and state that ended it."""
    end = None
    for i in range(frames):
        lab.poke(0xDF6C, 52)
        step(lab, "C" if at is not None and at <= i < at + 3 else "-")
        if end is None and lab.h(A) != 0x0C:
            end = f"{i}:{lab.h(A):02X}"
    return f"{end} bit7={lab.b(A + 0x58) >> 7}"


def writes(lab):
    """The writes seen: frame, address of the instruction, field, new value."""
    return [
        f"{f}:{pc:06X} ${a & 0xFFFF:04X}={new:02X}" for f, pc, a, _, new in lab.ev()
    ]


for g in "uej":
    lab = hold(g)
    print(g, "hold at frame", lab.f, "+$DF", lab.b(A + 0xDF), "+$95", lab.b(A + 0x95))
    start = lab.save()
    for df in range(8):
        out = []
        for at in (0, 6, 12, 20, None):
            lab.load(start)
            lab.poke(A + 0xDF, df)
            out.append(f"C at {at}: {press(lab, at, 300)}")
        print("  +$DF", df, "|", " | ".join(out))
    lab.load(start)
    lab.poke(A + 0xDF, 0)
    lab.watch(A + 0x58, 0xDF58)
    lab.clr()
    press(lab, 0, 40)
    print("  a whole vault, writes", writes(lab))
    lab.load(start)
    print("  C at 0, 6,000 frames, life held:", press(lab, 0, 6000))
    lab.poke(0xDF6C, 1)
    lab.clr()
    lab.watch(A + 0x58)
    begin = lab.f
    while lab.f - begin < 6000 and not lab.b(A + 0x58) >> 7:
        step(lab, "-")
    print("  then life 1: bit 7 back after", lab.f - begin, "frames")
    print("  writes", writes(lab)[-4:])
