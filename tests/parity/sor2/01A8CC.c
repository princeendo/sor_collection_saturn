/*
 * $01A8CC sor2_kind20_rise_from_below_state: the enemy in A2. Its callers
 * (the dispatcher, and $019A2C's jump here) read no register it leaves;
 * work RAM is compared.
 *
 * No recorded route runs state $34 (M2.2c-coverage): kind $20's state 0
 * ($019A2C) sets it only for +$CE low byte 2, which no recorded stage's
 * spawn gives. The captures are kind $20's knocked-down state ($01A0C6,
 * the same dispatcher and A2) replayed from $01A8CC (@capture-at), the
 * same captures as 01A0C6.c. Every sweep sets the state word to $34. The
 * sweeps: the height word ending at -$30, -$2F and -$2E (the Z speed's
 * high word -1, 0 and 1 onto the height $FFD08000); landed with +$49,
 * +$DE and +$0A all ones and all zeros.
 *
 * @capture-at 01A0C6
 * @every 2
 * @from 25000
 * @sweep 2E -1 1 --set8 00 00 --set8 01 34 --set8 2E 00 --set8 2F 00 --set8 30 80 --set8 31 00 --set8 5E FF --set8 5F D0 --set8 60 80 --set8 61 00
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 34 --set8 2E 00 --set8 2F 00 --set8 5E FF --set8 5F 00 --set8 49 FF --set8 DE FF --set8 0A FF --set8 0B FF
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 34 --set8 2E 00 --set8 2F 00 --set8 5E FF --set8 5F 00 --set8 49 00 --set8 DE 00 --set8 0A 00 --set8 0B 00
 * @mutant s/RISE_TOP = -0x30,/RISE_TOP = -0x2F,/
 * @mutant s/0x7FFFu));/0x3FFFu));/
 * @mutant s/| 0x80u));/| 0x40u));/
 * @mutant s/\& ~0x01u));/\& ~0x02u));/
 * @mutant s/OBJ_HEIGHT) > RISE_TOP) return;/OBJ_HEIGHT) >= RISE_TOP) return;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind20_rise_from_below_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01A8CCu, call, "sor2_kind20_rise_from_below_state", 2u)
