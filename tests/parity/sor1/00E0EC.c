/*
 * $00E0EC sor1_enemy_near: the enemy A0; Z clear when its state is new.
 *
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB810 01 --set8 FFB811 00
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB870 02 --set8 FFB871 00 --set8 FFB872 02 --set8 FFB873 10 --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB810 01 --set8 FFB811 00
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB810 01 --set8 FFB811 2F
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB870 02 --set8 FFB871 00 --set8 FFB872 02 --set8 FFB873 10 --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB810 01 --set8 FFB811 2F
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB810 01 --set8 FFB811 30
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB870 02 --set8 FFB871 00 --set8 FFB872 02 --set8 FFB873 10 --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB810 01 --set8 FFB811 30
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB810 01 --set8 FFB811 31
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB870 02 --set8 FFB871 00 --set8 FFB872 02 --set8 FFB873 10 --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB810 01 --set8 FFB811 31
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB810 00 --set8 FFB811 D1
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB870 02 --set8 FFB871 00 --set8 FFB872 02 --set8 FFB873 10 --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB810 00 --set8 FFB811 D1
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB810 00 --set8 FFB811 D0
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB870 02 --set8 FFB871 00 --set8 FFB872 02 --set8 FFB873 10 --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB810 00 --set8 FFB811 D0
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB810 00 --set8 FFB811 CF
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB870 02 --set8 FFB871 00 --set8 FFB872 02 --set8 FFB873 10 --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB810 00 --set8 FFB811 CF
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB810 81 --set8 FFB811 00
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB870 02 --set8 FFB871 00 --set8 FFB872 02 --set8 FFB873 10 --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB810 81 --set8 FFB811 00
 * @mutant s/int16_t)((apart & 0x8000u) != 0u ? 0u - apart : apart) >/int16_t)((apart \& 0x8000u) == 0u ? 0u - apart : apart) >/
 * @mutant s/t) >= 0x/t) > 0x/
 * @mutant s/ + 0x10u) -/ + 0x11u) -/
 * @mutant s/ ((int16_t)((apart & 0x8000u) != 0u ? 0u - apart / ((int16_t)((apart \& 0x8001u) != 0u ? 0u - apart /
 * @mutant s/t)((apart & 0x8000u) != 0u ? 0u - apart : apart) >/t)((apart \& 0x8000u) != 1u ? 0u - apart : apart) >/
 * @mutant s/t & 0x8000u) != 0u ? 0u - apart : apart) >= /t \& 0x8000u) != 0u ? 1u - apart : apart) >= /
 * @mutant s/>= 0x30) r/>= 0x31) r/
 * @mutant s/u, 0x0700u);/u, 0x701u);/
 * @mutant s/my) + 0x1/my) - 0x1/
 * @mutant s/0u) - sor/0u) + sor/
 * @mutant s/x8000u) != 0u ? 0u - apart : apart) >= /x8000u) != 0u ? 0u + apart : apart) >= /
 * @mutant s/^    sor1_w16(enemy + 0x30u, 0x0700u);$//
 * @mutant s/ + 0x10u));/ + 0x12u));/
 * @mutant s/emy + 0x30u, 0x07/emy + 0x32u, 0x07/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_enemy_near(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x00E0ECu, call, "sor1_enemy_near", 0u)
