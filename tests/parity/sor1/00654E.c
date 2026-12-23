/*
 * $00654E sor1_napalm: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD90B 00 --set8 FFD901 00 --set8 FFE002 01 --set8 FFE003 04 --set8 FFE006 01 --set8 FFE007 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD90B 01 --set8 FFD901 00 --set8 FFE002 01 --set8 FFE003 04 --set8 FFE006 01 --set8 FFE007 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD90B FF --set8 FFD901 00 --set8 FFE002 01 --set8 FFE003 04 --set8 FFE006 01 --set8 FFE007 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFE002 01 --set8 FFE003 04 --set8 FFE006 01 --set8 FFE007 00 --set8 FFD950 00 --set8 FFD951 01 --set8 FFD901 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFE002 01 --set8 FFE003 04 --set8 FFE006 01 --set8 FFE007 00 --set8 FFD950 00 --set8 FFD951 02 --set8 FFD901 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 11 --set8 FFD801 01 --set8 FFD812 00 --set8 FFD813 A0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 01 --set8 FFD919 00 --set8 FFD930 02 --set8 FFD908 00 --set8 FFD909 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFE006 01 --set8 FFE007 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFD924 00 --set8 FFD925 00 --set8 FFD91C 00 --set8 FFD91D 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 11 --set8 FFD801 01 --set8 FFD812 00 --set8 FFD813 A0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 00 --set8 FFD919 50 --set8 FFD930 02 --set8 FFD908 00 --set8 FFD909 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFE006 01 --set8 FFE007 00 --set8 FFFF02 00 --set8 FFFF03 03 --set8 FFD924 00 --set8 FFD925 00 --set8 FFD91C 00 --set8 FFD91D 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 11 --set8 FFD801 00 --set8 FFD812 10 --set8 FFD813 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 00 --set8 FFD919 50 --set8 FFD930 02 --set8 FFD908 00 --set8 FFD909 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFE006 01 --set8 FFE007 00 --set8 FFFF02 00 --set8 FFFF03 03 --set8 FFD924 00 --set8 FFD925 00 --set8 FFD91C 00 --set8 FFD91D 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 11 --set8 FFD801 00 --set8 FFD812 10 --set8 FFD813 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 00 --set8 FFD919 50 --set8 FFD930 02 --set8 FFD908 00 --set8 FFD909 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFE006 01 --set8 FFE007 00 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFD924 00 --set8 FFD925 00 --set8 FFD91C 00 --set8 FFD91D 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFE002 01 --set8 FFE003 04 --set8 FFE006 01 --set8 FFE007 00 --set8 FFD950 00 --set8 FFD951 02 --set8 FFD956 00 --set8 FFD957 00 --set8 FFD90B 00 --set8 FFFA51 00 --set8 FFD100 00 --set8 FFD180 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFE002 01 --set8 FFE003 04 --set8 FFE006 01 --set8 FFE007 00 --set8 FFD950 00 --set8 FFD951 01 --set8 FFD956 00 --set8 FFD957 00 --set8 FFD90B 00 --set8 FFFA51 00 --set8 FFD100 00 --set8 FFD180 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFE002 01 --set8 FFE003 04 --set8 FFE006 01 --set8 FFE007 00 --set8 FFD950 00 --set8 FFD951 01 --set8 FFD956 00 --set8 FFD957 03 --set8 FFD90B 01 --set8 FFFA51 02 --set8 FFD100 00 --set8 FFD180 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFE002 01 --set8 FFE003 04 --set8 FFE006 01 --set8 FFE007 00 --set8 FFD950 00 --set8 FFD951 01 --set8 FFD956 00 --set8 FFD957 0E --set8 FFD90B FF --set8 FFFA51 01 --set8 FFD100 00 --set8 FFD180 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFE002 01 --set8 FFE003 04 --set8 FFE006 01 --set8 FFE007 00 --set8 FFD950 00 --set8 FFD951 01 --set8 FFD956 00 --set8 FFD957 0F --set8 FFD90B 01 --set8 FFFA51 00 --set8 FFD100 00 --set8 FFD180 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFE002 01 --set8 FFE003 04 --set8 FFE006 01 --set8 FFE007 00 --set8 FFD950 00 --set8 FFD951 01 --set8 FFD956 00 --set8 FFD957 10 --set8 FFD90B 00 --set8 FFFA51 00 --set8 FFD100 00 --set8 FFD180 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --set8 FFE002 01 --set8 FFE003 04 --set8 FFE006 01 --set8 FFE007 00 --set8 FFD953 02 --set8 FFD952 02 --set8 FFD954 00 --set8 FFD955 00 --set8 FFD956 00 --set8 FFD957 00 --set8 FFD908 00 --set8 FFD909 0C --set8 FFD914 00 --set8 FFD915 40 --set8 FFFA41 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --set8 FFE002 01 --set8 FFE003 04 --set8 FFE006 01 --set8 FFE007 00 --set8 FFD953 01 --set8 FFD952 02 --set8 FFD954 00 --set8 FFD955 00 --set8 FFD956 00 --set8 FFD957 0B --set8 FFD908 00 --set8 FFD909 0C --set8 FFD914 00 --set8 FFD915 40 --set8 FFFA41 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --set8 FFE002 01 --set8 FFE003 04 --set8 FFE006 01 --set8 FFE007 00 --set8 FFD953 01 --set8 FFD952 02 --set8 FFD954 00 --set8 FFD955 03 --set8 FFD956 00 --set8 FFD957 0A --set8 FFD908 00 --set8 FFD909 0C --set8 FFD914 00 --set8 FFD915 40 --set8 FFFA41 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --set8 FFE002 01 --set8 FFE003 04 --set8 FFE006 01 --set8 FFE007 00 --set8 FFD953 01 --set8 FFD952 02 --set8 FFD954 00 --set8 FFD955 06 --set8 FFD956 00 --set8 FFD957 0B --set8 FFD908 00 --set8 FFD909 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFFA41 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --set8 FFE002 01 --set8 FFE003 04 --set8 FFE006 01 --set8 FFE007 00 --set8 FFD953 01 --set8 FFD952 02 --set8 FFD954 00 --set8 FFD955 06 --set8 FFD956 00 --set8 FFD957 0A --set8 FFD908 00 --set8 FFD909 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFFA41 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --set8 FFE002 01 --set8 FFE003 04 --set8 FFE006 01 --set8 FFE007 00 --set8 FFD953 01 --set8 FFD952 02 --set8 FFD954 00 --set8 FFD955 0A --set8 FFD956 00 --set8 FFD957 0B --set8 FFD908 00 --set8 FFD909 08 --set8 FFD914 00 --set8 FFD915 40 --set8 FFFA41 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --set8 FFE002 01 --set8 FFE003 04 --set8 FFE006 01 --set8 FFE007 00 --set8 FFD953 01 --set8 FFD952 02 --set8 FFD954 00 --set8 FFD955 0B --set8 FFD956 00 --set8 FFD957 0E --set8 FFD908 00 --set8 FFD909 0C --set8 FFD914 00 --set8 FFD915 40 --set8 FFFA41 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --set8 FFE002 01 --set8 FFE003 04 --set8 FFE006 01 --set8 FFE007 00 --set8 FFD953 01 --set8 FFD952 02 --set8 FFD954 00 --set8 FFD955 0B --set8 FFD956 00 --set8 FFD957 0F --set8 FFD908 00 --set8 FFD909 0C --set8 FFD914 00 --set8 FFD915 40 --set8 FFFA41 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --set8 FFE002 01 --set8 FFE003 04 --set8 FFE006 01 --set8 FFE007 00 --set8 FFD953 01 --set8 FFD952 02 --set8 FFD954 00 --set8 FFD955 0B --set8 FFD956 00 --set8 FFD957 10 --set8 FFD908 00 --set8 FFD909 0C --set8 FFD914 00 --set8 FFD915 40 --set8 FFFA41 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 05 --set8 FFE002 01 --set8 FFE003 04 --set8 FFE006 01 --set8 FFE007 00 --set8 FFD950 00 --set8 FFD951 01 --set8 FFFA1A FF --set8 FFFA1B FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 05 --set8 FFE002 01 --set8 FFE003 04 --set8 FFE006 01 --set8 FFE007 00 --set8 FFD950 00 --set8 FFD951 02 --set8 FFFA1A FF --set8 FFFA1B FF --setreg A0 FFFFD900
 * @mutant / sor1_napalm(/,/^}/s/case 0u: napalm_start(object); break;/case 0u: napalm_wait(object); break;/
 * @mutant / sor1_napalm(/,/^}/s/case 1u: napalm_wait(object); break;/case 1u: napalm_fall(object); break;/
 * @mutant / sor1_napalm(/,/^}/s/case 2u: napalm_fall(object); break;/case 2u: napalm_spread(object); break;/
 * @mutant / sor1_napalm(/,/^}/s/case 3u: napalm_spread(object); break;/case 3u: napalm_burn(object); break;/
 * @mutant / sor1_napalm(/,/^}/s/case 4u: napalm_burn(object); break;/case 4u: special_end(object); break;/
 * @mutant / sor1_napalm(/,/^}/s/case 5u: special_end(object); break;/case 5u: napalm_burn(object); break;/
 * @mutant s/0xFFFA1Au, 0u/0xFFFA1Au, 1u/
 * @mutant s/^    with_camera(object);$/    ;/
 * @mutant s/sor1_r16(0xFFE002u) - sor1_r16(0xFFE006u)/sor1_r16(0xFFE006u) - sor1_r16(0xFFE002u)/
 * @mutant s/0x50u, 0x28u/0x50u, 0x29u/
 * @mutant s/0x50u, 2u/0x50u, 3u/
 * @mutant s/STATE, 3u/STATE, 2u/
 * @mutant s/set(object, 0x01E78Cu, 4u, 6u)/set(object, 0x01E78Cu, 2u, 6u)/
 * @mutant s/0x10u, 0x80u/0x10u, 0x81u/
 * @mutant s/0x14u, 0x60u/0x14u, 0x61u/
 * @mutant s/0x18u, 0u/0x18u, 1u/
 * @mutant s/next_0(object, 0x01E78Cu, 6u)/next_0(object, 0x01E78Cu, 7u)/
 * @mutant s/0xAAu/0xABu/
 * @mutant s/0x24u, 0x10u/0x24u, 0x11u/
 * @mutant s/0x1Cu, 3u/0x1Cu, 4u/
 * @mutant s/object + 0x18u, height/object + 0x18u, 0u/
 * @mutant s/0x50u, 3u/0x50u, 4u/
 * @mutant s/(object + 8u) + 4u/(object + 8u) + 2u/
 * @mutant s/== 3u \&\& height/== 2u \&\& height/
 * @mutant s/ \&\& height == 0x1000u//
 * @mutant s/0x14u, 0x40u/0x14u, 0x41u/
 * @mutant s/hit | 2u/hit | 4u/
 * @mutant s/(hit \& 2u) == 0u/(hit \& 1u) == 0u/
 * @mutant s/0xADu/0xAEu/
 * @mutant s/0x0201u/0x0202u/
 * @mutant s/0x54u, 0u/0x54u, 1u/
 * @mutant s/>= 0x0Fu/>= 0x10u/
 * @mutant s/if (side != 0u) {/if (side == 1u) {/
 * @mutant s/object, 1u);$/object, 2u);/
 * @mutant s/object, 0xFFu);$/object, 0xFEu);/
 * @mutant s/0x006720u/0x006721u/
 * @mutant s/== 0x0Cu) {/== 8u) {/
 * @mutant s/- 0x0Cu));/- 0x0Bu));/
 * @mutant s/== 0x0Bu) sor1/== 0x0Au) sor1/
 * @mutant s/0x56u) < 0x0Fu/0x56u) < 0x0Eu/
 * @mutant s/0x50u, 0x18u/0x50u, 0x19u/
 * @mutant s/sor1_w8(object + 0x53u, sor1_r8(object + 0x52u));/;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_napalm(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00654Eu, call, "sor1_napalm", 0u)
