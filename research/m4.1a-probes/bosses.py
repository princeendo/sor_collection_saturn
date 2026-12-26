"""The two enemies whom the bot's rule does not beat: kind $34 of 2.1, $F6 of 6.3.

2.1: life and bars at the start, what blows do to them (the hit bit and a harm of 6 set
by hand, each time the enemy walks), and every write of life on the way to the end of
the section, walking left with punches. 6.3: kind, life and height when it appears.
"""

from bot import SLOTS, pad

from common import boot


def start(g, stage, section):
    """The first frame of play of a section."""
    lab = boot(g)
    lab.poke(0xFB02, 0, section, 0, stage)
    lab.poke(0xFB06, 0, 0)
    lab.poke(0xFB00, 0, 0x0C)
    while lab.h(0xFB00) != 0x0E:
        lab.run("4:C 36:-")
    return lab


def play(lab, until):
    """The bot plays, life held, until the condition holds or 20,000 frames passed."""
    begin = lab.f
    while not until(lab) and lab.f - begin < 20000:
        if lab.h(0xDF00) < 0x58:
            lab.poke(0xDF6C, 52)
        lab.poke(0xDF8A, 0, 2)
        lab.run("1:" + pad(lab, lab.f, 0))
    return lab.f - begin


def driver(lab):
    """The slot of kind $34, or None."""
    used = (a for a in SLOTS if lab.h(a) and lab.h(a + 0x0C) == 0x34)
    return next(used, None)


def untouched(lab):
    """The hit bit of kind $34 is clear and he can be hit."""
    return lab.b(driver(lab) + 0x58) & 0x84 == 0x80


for g in "uej":
    lab = start(g, 2, 1)
    play(lab, driver)
    a = driver(lab)
    print(g, "2.1: life", lab.b(a + 0x6C), "bars", lab.h(a + 0x8A), end="; blows:")
    first = lab.save()
    for _ in range(5):
        lab.poke(a + 0x58, lab.b(a + 0x58) | 4)
        lab.poke(a + 0x36, 0, 6)
        play(lab, lambda lab: not lab.b(driver(lab) + 0x58) & 4)
        print(f" {lab.b(a + 0x6C)} (state {lab.h(a):02X})", end="")
        play(lab, untouched)
    lab.load(first)
    lab.clr()
    lab.watch(a + 0x6C, a + 0x8B)
    frames = play(lab, lambda lab: lab.h(0xFB02) != 1)
    writes = [f"{e[1]:06X}: {e[3]} to {e[4]}" for e in lab.ev()]
    print("; over after", frames, "frames, life written by", *writes)
    lab = start(g, 6, 3)
    play(lab, lambda lab: lab.h(0xEC00) == 2)
    kind, life, height = lab.h(0xEC0C), lab.b(0xEC6C), lab.sh(0xEC3C)
    print(f"  6.3: $FFEC00 kind ${kind:02X} life {life} height {height}")
