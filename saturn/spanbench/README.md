# The span bench on a console

Staged 2027-01-01 as `SPANBENCH` in `build/hardware-m23b-sor2/` ([record](../../research/m2.3b-hardware-signoff.md)); no console result yet. It is to confirm on a console what Mednafen said on 2026-12-31: reading *SoR3*'s data from the slower memory is fast enough ([record](../../research/m4.2b-speed.md)).

**For whoever makes the kit:** run `saturn/spanbench/build.sh` and copy the printed folder's `satiator/` to the card as `SPANBENCH`. If the source and the list are unchanged, the BIN's SHA-256 is the one in the record. If it is another, run the new image in Mednafen first and give both results. The image has addresses from a cartridge in it, so it stays off the net.

Text for the kit's `README.txt`:

```text
SPANBENCH: one screen, under a minute. No cartridge in the slot, no pad needed.

1. Switch the console off and on, and start SPANBENCH from the Satiator menu.
2. Wait until the screen shows figures. They do not change any more.
3. Take one photo of the whole screen. The figures must be readable.
4. Switch off and on, start it again, and take a second photo.

What you will see in the middle of the screen:

              Emulator    Fast enough up to
   S            232.70    258
   L             49.00     50

A little more than the emulator's figures is expected. If S or L is over its
limit, or a line says OVF or NEG, nothing is broken: send the photos, and the
work on SoR3 waits until we have talked about it.
```

**For whoever reads the photos:** the third line must be `TV 0000 0000 ED 0000 0000 SN 07 SS 03` (what `TV` reads back on a console is not established), `CAL LOOP` 4.00, `LIST` 1002 1002 0. `SEARCH COLD` must be larger than `SEARCH WARM` by about 30 cycles. Work `S` and `L` out again from the ticks, then run `python -m tools.saturn.spanbench table S L`: that decides, not the two limits in the text.
