/*
 * $009278 sor1_credits_mode: no argument. No result.
 *
 * @through-waits
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 04
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 06
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 08
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 0A
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 0C
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 0E
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 10
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 12
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 14
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 16
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 18
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 1A
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 1C
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 1E
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 20
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 22
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 24
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 26
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 28
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 2A
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 2C
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 2E
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 30
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 08 --set8 FFF91A 00 --set8 FFF91B 07 --set8 FFF912 00 --set8 FFF913 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 08 --set8 FFF91A 00 --set8 FFF91B 07 --set8 FFF912 00 --set8 FFF913 01
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 08 --set8 FFF91A 00 --set8 FFF91B 07 --set8 FFF912 00 --set8 FFF913 02
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 08 --set8 FFF91A 00 --set8 FFF91B 07 --set8 FFF912 00 --set8 FFF913 05
 * @mutant / sor1_credits_mode(/,/^}/s/^    sor1_objects_frame();/    ;/
 * @mutant / sor1_credits_mode(/,/^}/s/letter_start(0x0089A8u)/letter_start(0x00898Eu)/
 * @mutant / sor1_credits_mode(/,/^}/s/letter_fade(0x0089A8u)/letter_fade(0x00898Eu)/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x20u: //
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x22u: //
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x00u:/case 0x01u:/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x02u:/case 0x03u:/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x04u:/case 0x05u:/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x06u:/case 0x07u:/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x08u:/case 0x09u:/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x0Au:/case 0x0Bu:/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x0Cu:/case 0x0Du:/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x0Eu:/case 0x0Fu:/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x10u:/case 0x11u:/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x12u:/case 0x13u:/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x14u:/case 0x15u:/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x16u:/case 0x17u:/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x18u:/case 0x19u:/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x1Au:/case 0x1Bu:/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x1Cu:/case 0x1Du:/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x1Eu:/case 0x1Fu:/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x24u:/case 0x25u:/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x26u:/case 0x27u:/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x28u:/case 0x29u:/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x2Au:/case 0x2Bu:/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x2Cu:/case 0x2Du:/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x2Eu:/case 0x2Fu:/
 * @mutant / sor1_credits_mode(/,/^}/s/case 0x30u:/case 0x31u:/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_credits_mode();
    return true;
}

SOR1_PARITY_ENTRY(0x009278u, call, "sor1_credits_mode", 0u)
