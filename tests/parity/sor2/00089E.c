/*
 * $00089E sor2_demo_input: no inputs. Its caller $0007C8 reads no register
 * it leaves; work RAM is compared. The route plays no demo: the sweeps
 * start one ($FFFD10) at stream offsets across both demos' streams
 * ($001226, $001332). Not swept: pad 2 at demo offset 4, whose table entry
 * is $0015F4 (code, not a stream): CORE_US.PAK does not hold those bytes
 * (2 unmapped reads), and whether $FFFD28 ever reaches 4 is not known.
 *
 * @every 8
 * @sweep FFFD22 0 266 --step 2 --set8 FFFD10 FF --set8 FFFD21 01 --set8 FFFD25 01 --set8 FFFD28 00 --set8 FFFD29 00 --set8 FFFD22 00 --set8 FFFD23 00 --max 4
 * @sweep FFFD22 0 704 --step 2 --set8 FFFD10 FF --set8 FFFD21 01 --set8 FFFD25 02 --set8 FFFD28 00 --set8 FFFD29 04 --set8 FFFD22 00 --set8 FFFD23 00 --max 2
 * @sweep FFFD21 0 3 --set8 FFFD10 FF --set8 FFFD28 00 --set8 FFFD29 04 --or8 FFFC08 80 --or8 FFFC0A 80 --or8 FFFC09 81 --or8 FFFC0B 81 --set8 FFFD20 15
 * @sweep FFFD22 0 0 --set8 FFFD10 FF --set8 FFFD21 01 --set8 FFFD25 01 --set8 FFFD28 00 --set8 FFFD29 00 --set8 FFFD20 77 --set8 FFFD22 00 --set8 FFFD23 00 --or8 FFFC0A 85
 * @mutant s/if (sor2_r8(DEMO_PLAYING) == 0u) return;//
 * @mutant s/DEMO_STREAMS2 = 0x001206u/DEMO_STREAMS2 = 0x0011E6u/
 * @mutant s/if (stream == 0u) {/if (stream == 1u) {/
 * @mutant s/sor2_w8(pad, (uint8_t)(sor2_r8(pad) \& 0x80u));/sor2_w8(pad, 0u);/
 * @mutant s/if (left != 0u) {/if (left > 1u) {/
 * @mutant s/((sor2_r8(pad) \& 0x80u) | sor2_r8(state))/sor2_r8(state)/
 * @mutant s/(uint8_t)(sor2_r8(pad + 1u) \& 0x80u)/0u/
 * @mutant s/if (buttons == DEMO_END) {/if (buttons == 0x7Fu) {/
 * @mutant s/MODE_DEMO_OVER = 0x0028u/MODE_DEMO_OVER = 0x0024u/
 * @mutant s/sor2_w8(DEMO_PLAYING, 0u);//
 * @mutant s/(before ^ buttons) \& buttons/before ^ buttons/
 * @mutant s/(uint16_t)(offset + 2u)/(uint16_t)(offset + 1u)/
 * @mutant s/sor2_data(at + 1u, 1u)/sor2_data(at, 1u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_demo_input();
    return true;
}

SOR2_PARITY_ENTRY(0x00089Eu, call, "sor2_demo_input", 2u)
