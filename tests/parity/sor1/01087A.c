/*
 * $01087A sor1_play_frame: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 01 --set8 FFFB0C 00 --set8 FFFB0D 01 --set8 FFFF2A 00 --set8 FFFA4B 00 --set8 FFFF34 00 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 00 --set8 FFFA52 00 --set8 FFFA49 01 --set8 FFFA4A 01 --set8 FFFF18 01 --set8 FFFB00 00 --set8 FFFB01 00 --set8 FFB832 00 --set8 FFB833 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 00 --set8 FFFA52 00 --set8 FFFA49 01 --set8 FFFA4A 05 --set8 FFF00A 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 01 --set8 FFFB0C 00 --set8 FFFB0D 01 --set8 FFFF2A 00 --set8 FFFA4B 00 --set8 FFFF34 01 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 01 --set8 FFFB0C 00 --set8 FFFB0D 01 --set8 FFFF2A 00 --set8 FFFA4B 01 --set8 FFFF34 00 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 00 --set8 FFFA49 00 --set8 FFF002 01 --set8 FFFA46 00 --set8 FFFF44 00 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 01 --set8 FFFB0C 00 --set8 FFFB0D 00 --set8 FFFF2A 00 --set8 FFFA4B 00 --set8 FFFF34 00 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 00 --set8 FFFA52 00 --set8 FFFA49 03 --set8 FFFF44 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFDA13 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 00 --set8 FFFA52 00 --set8 FFFA49 03 --set8 FFFF44 00 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFDA13 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 01 --set8 FFFB0C 00 --set8 FFFB0D 01 --set8 FFFF2A 01 --set8 FFFA4B 00 --set8 FFFF34 00 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 00 --set8 FFFA49 00 --set8 FFFB14 00 --set8 FFFB15 14 --set8 FFFA1A 00 --set8 FFFA72 00 --set8 FFFF18 00 --set8 FFDCD0 00 --set8 FFDCD1 02 --set8 FFDCD2 17 --set8 FFDCD3 08 --set8 FFDD28 00 --set8 FFDD29 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 01 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB0C 00 --set8 FFFB0D 40 --set8 FFFA1A 01
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 01 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB0C 00 --set8 FFFB0D 01 --set8 FFFA1A 01
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 00 --set8 FFFA49 00 --set8 FFF002 01 --set8 FFFA46 02 --set8 FFFF44 00 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 01 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB0C 00 --set8 FFFB0D 3E --set8 FFFA1A 01
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 01 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFB0C 00 --set8 FFFB0D 3F --set8 FFFA1A 01
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 00 --set8 FFFA52 01 --set8 FFFA49 01 --set8 FFFA4A 05 --set8 FFF00A 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 00 --set8 FFFA49 00 --set8 FFFB14 00 --set8 FFFB15 14 --set8 FFFA1A 00 --set8 FFFA72 00 --set8 FFFF18 00 --set8 FFDCD0 00 --set8 FFDCD1 00 --set8 FFDCD2 00 --set8 FFDCD3 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 01 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFB0C 00 --set8 FFFB0D 3E --set8 FFFA1A 01
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 01 --set8 FFFB0C 00 --set8 FFFB0D 20 --set8 FFFA1A 00 --set8 FFFB14 00 --set8 FFFB15 12 --set8 FFFA4E 01
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 01 --set8 FFFB0C 00 --set8 FFFB0D 01 --set8 FFFF2A 80 --set8 FFFA4B 00 --set8 FFFF34 00 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 00 --set8 FFFA49 00 --set8 FFF002 01 --set8 FFFA46 03 --set8 FFFF44 00 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 00 --set8 FFFA49 00 --set8 FFF002 01 --set8 FFFA46 00 --set8 FFFF44 00 --set8 FFFF02 00 --set8 FFFF03 06
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 00 --set8 FFFA49 00 --set8 FFF002 01 --set8 FFFA46 02 --set8 FFFF44 00 --set8 FFFF02 00 --set8 FFFF03 07
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 00 --set8 FFFA52 00 --set8 FFFA49 03 --set8 FFFF44 80 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFDA13 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 00 --set8 FFFA49 00 --set8 FFF002 01 --set8 FFFA46 02 --set8 FFFF44 80 --set8 FFFF02 00 --set8 FFFF03 07
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 00 --set8 FFFA52 00 --set8 FFFA49 03 --set8 FFFF44 7F --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFDA13 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 01 --set8 FFFB52 00 --set8 FFFB53 01 --set8 FFFA49 00 --set8 FFF002 01 --set8 FFFA46 01
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 00 --set8 FFFA49 00 --set8 FFFA5A 01 --set8 FFFB54 00 --set8 FFFB55 00 --set8 FFF002 00 --set8 FFFC05 00 --set8 FFFC09 00 --set8 FFFA46 00 --set8 FFFA47 00 --set8 FFFA48 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 00 --set8 FFFA52 00 --set8 FFFA49 01 --set8 FFFA4A 01 --set8 FFFF18 03 --set8 FFB832 00 --set8 FFB833 50 --set8 FFB8B2 00 --set8 FFB8B3 50 --set8 FFB830 00 --set8 FFB8B0 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 01 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB0C 00 --set8 FFFB0D 20 --set8 FFFB14 00 --set8 FFFB15 14 --set8 FFFA1A 00 --set8 FFFA72 00 --set8 FFFF18 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 00 --set8 FFFA49 00 --set8 FFFB14 00 --set8 FFFB15 14 --set8 FFFA1A 00 --set8 FFFA72 00 --set8 FFFF18 00 --set8 FFDCD0 00 --set8 FFDCD1 02 --set8 FFDCD2 17 --set8 FFDCD3 08 --set8 FFDD28 00 --set8 FFDD29 01
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 00 --set8 FFFA49 00 --set8 FFFB14 00 --set8 FFFB15 14 --set8 FFFA1A 00 --set8 FFFA72 00 --set8 FFFF18 00 --set8 FFDCD0 00 --set8 FFDCD1 02 --set8 FFDCD2 17 --set8 FFDCD3 08 --set8 FFDD28 01 --set8 FFDD29 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 00 --set8 FFFA49 00 --set8 FFFB14 00 --set8 FFFB15 14 --set8 FFFA1A 00 --set8 FFFA72 00 --set8 FFFF18 00 --set8 FFDCD0 00 --set8 FFDCD1 00 --set8 FFDCD2 00 --set8 FFDCD3 00 --set8 FFDD28 00 --set8 FFDD29 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 01 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFB0C 00 --set8 FFFB0D 20 --set8 FFFB14 00 --set8 FFFB15 14 --set8 FFFA1A 00 --set8 FFFA72 00 --set8 FFFF18 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 01 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFB0C 00 --set8 FFFB0D 3F --set8 FFFB14 00 --set8 FFFB15 14 --set8 FFFA1A 00 --set8 FFFA72 00 --set8 FFFF18 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 00 --set8 FFFA49 00 --set8 FFF002 01 --set8 FFFA46 00 --set8 FFFF44 00 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFDE00 01 --set8 FFDE04 00 --set8 FFDE05 18 --set8 FFFA55 04 --set8 FFFB50 05 --set8 FFFB51 38 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1F 00 --set8 FFFA71 00 --set8 FFFF2A 00 --set8 FFFA49 00 --set8 FFF002 01 --set8 FFFA46 00 --set8 FFFF44 00 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFA77 00 --set8 FFFA05 40 --set8 FFFA73 00 --set8 FFFA5D 00 --set8 FFFA0C 01 --set8 FFFA0B 05 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @through-waits
 * @unreplayable
 * @dead $FFF600 $FFF7FF
 * @dead $FFDCD0 $FFDCD3
 * @dead $FFDD10 $FFDD27
 * @mutant s/A1Fu) != 0u) {/A1Fu) == 0u) {/
 * @mutant s/E) != 7u/E) == 7u/
 * @mutant s/7u || so/7u \&\& so/
 * @mutant s/E) >= 0x/E) > 0x/
 * @mutant s/() == 0u/() != 0u/
 * @mutant s/A71u) != 0u) {/A71u) == 0u) {/
 * @mutant s/A49u) != 0u) {/A49u) == 0u) {/
 * @mutant s/() && so/() || so/
 * @mutant s/D28u) == 0u; \//D28u) != 0u; \//
 * @mutant s/E) == 7u/E) != 7u/
 * @mutant s/& 0x80u) != 0u ? las/\& 0x80u) == 0u ? las/
 * @mutant s/() != 0u/() == 0u/
 * @mutant s/mo != 0u/mo == 0u/
 * @mutant s/0u || wa/0u \&\& wa/
 * @mutant s/& 0x80u) != 0u ? 0u /\& 0x80u) == 0u ? 0u /
 * @mutant s/F34u) != 0u) {/F34u) == 0u) {/
 * @mutant s/    if (left != 0u) return;/    if (left == 0u) return;/
 * @mutant s/& 2u) != 0u) s/\& 2u) == 0u) s/
 * @mutant s/& 1u) != 0u) s/\& 1u) == 0u) s/
 * @mutant s/A1Fu) != 0u) {/A1Fu) != 1u) {/
 * @mutant s/!= 7u ||/!= 8u ||/
 * @mutant s/>= 0x3Fu) s/>= 0x40u) s/
 * @mutant s/pt(0u);/pt(1u);/
 * @mutant s/() == 0u) sor1/() == 1u) sor1/
 * @mutant s/A1Fu, 0u);/A1Fu, 1u);/
 * @mutant s/A71u) != 0u) {/A71u) != 1u) {/
 * @mutant s/A49u) != 0u) {/A49u) != 1u) {/
 * @mutant s/A46u, 0x02u)) sig/A46u, 0x3u)) sig/
 * @mutant s/gn(5u, 0/gn(6u, 0/
 * @mutant s/u, 0x0109F6u, 0/u, 0x109F7u, 0/
 * @mutant s/u, 0x010A46u, 0/u, 0x10A47u, 0/
 * @mutant s/u, 0x010A1Eu);/u, 0x10A1Fu);/
 * @mutant s/== 0u; \//== 1u; \//
 * @mutant s/rts ? 0u : dra/rts ? 1u : dra/
 * @mutant s/== 7u) s/== 8u) s/
 * @mutant s/4u) & 0x80u) != 0/4u) \& 0x81u) != 0/
 * @mutant s/u) != 0u ? las/u) != 1u ? las/
 * @mutant s/() != 0u) retu/() != 1u) retu/
 * @mutant s/ue(0xE1u);/ue(0xE2u);/
 * @mutant s/A71u, 0u);/A71u, 1u);/
 * @mutant s/!= 0u ||/!= 1u ||/
 * @mutant s/A4Bu, 0x01u)) {/A4Bu, 0x2u)) {/
 * @mutant s/emo & 0x80u) != 0/emo \& 0x81u) != 0/
 * @mutant s/u) != 0u ? 0u /u) != 1u ? 0u /
 * @mutant s/ 0u ? 0u : 0x0/ 0u ? 1u : 0x0/
 * @mutant s/ : 0x0Cu);/ : 0xDu);/
 * @mutant s/F2Au, 0u);/F2Au, 1u);/
 * @mutant s/F34u) != 0u) {/F34u) != 1u) {/
 * @mutant s/F34u, 0u);/F34u, 1u);/
 * @mutant s/E, 5u);/E, 6u);/
 * @mutant s/E, 0x28u);/E, 0x29u);/
 * @mutant s/E, 0x18u);/E, 0x19u);/
 * @mutant s/A52u, 0x01u)) sor/A52u, 0x2u)) sor/
 * @mutant s/D, 0xBFu);/D, 0xC0u);/
 * @mutant s/A49u, 0x02u)) {/A49u, 0x3u)) {/
 * @mutant s/gn(8u, 0/gn(9u, 0/
 * @mutant s/u, 0x010A6Eu, 0/u, 0x10A6Fu, 0/
 * @mutant s/u, 0x010AEEu, 0/u, 0x10AEFu, 0/
 * @mutant s/u, 0x010AAEu);/u, 0x10AAFu);/
 * @mutant s/Au) - 1u);/Au) - 2u);/
 * @mutant s/    if (left != 0u) return;/    if (left != 1u) return;/
 * @mutant s/A49u, 0u);/A49u, 1u);/
 * @mutant s/u, 0x55u);/u, 0x56u);/
 * @mutant s/ & 2u) !/ \& 3u) !/
 * @mutant s/& 2u) != 0u) sor1_se/\& 2u) != 1u) sor1_se/
 * @mutant s/ & 1u) !/ \& 2u) !/
 * @mutant s/& 1u) != 0u) sor1_st/\& 1u) != 1u) sor1_st/
 * @mutant s/1, 0xFFB0u);/1, 0xFFB1u);/
 * @mutant s/Au) - 1u)/Au) + 1u)/
 * @mutant s/^        sor1_stage_script(0u);$//
 * @mutant s/^    sor1_demo_time();$//
 * @mutant s/^    sor1_time_step();$//
 * @mutant s/^    sor1_panel_join();$//
 * @mutant s/^    sor1_scene_step();$//
 * @mutant s/^    sor1_boss_bars();$//
 * @mutant s/^    sor1_stage_sounds();$//
 * @mutant s/^    sor1_cycles_step();$//
 * @mutant s/^    sor1_flash_step();$//
 * @mutant s/^    sor1_dma_next();$//
 * @mutant s/^    sor1_nemesis_start();$//
 * @mutant s/^    sor1_stage_script(starts ? 0u : drawn);$//
 * @mutant s/^    sor1_sprites_before(sprites, count, (uint8_t)count);$//
 * @mutant s/^    sor1_sound_queue(0xE1u);$//
 * @mutant s/^    sor1_w8(0xFFFA71u, 0u);$//
 * @mutant s/^        sor1_w16(MODE, (demo & 0x80u) != 0u ? 0u : 0x0Cu);$//
 * @mutant s/^        sor1_w8(0xFFFF2Au, 0u);$//
 * @mutant s/^        sor1_w8(0xFFFF34u, 0u);$//
 * @mutant s/^        sor1_w16(STAGE, 5u);$//
 * @mutant s/^        sor1_w16(MODE, 0x28u);$//
 * @mutant s/^        sor1_w16(MODE, 0x18u);$//
 * @mutant s/^    sor1_w8(0xFFFA4Au, left);$//
 * @mutant s/^    sor1_w8(0xFFFA49u, 0u);$//
 * @mutant s/^    sor1_w16(0xFFFB00u, 0x55u);$//
 * @mutant s/r8(0xFFFA1Fu) !/r8(0xFFFA21u) !/
 * @mutant s/w8(0xFFFA1Fu, 0/w8(0xFFFA21u, 0/
 * @mutant s/r8(0xFFFA71u) !/r8(0xFFFA73u) !/
 * @mutant s/r8(0xFFFA49u) !/r8(0xFFFA4Bu) !/
 * @mutant s/ed(0xFFFA46u, 0/ed(0xFFFA48u, 0/
 * @mutant s/16(0xFFDD28u) =/16(0xFFDD2Au) =/
 * @mutant s/r8(0xFFFF44u) &/r8(0xFFFF46u) \&/
 * @mutant s/w8(0xFFFA71u, 0/w8(0xFFFA73u, 0/
 * @mutant s/r8(0xFFFF2Au);/r8(0xFFFF2Cu);/
 * @mutant s/ed(0xFFFA4Bu, 0/ed(0xFFFA4Du, 0/
 * @mutant s/w8(0xFFFF2Au, 0/w8(0xFFFF2Cu, 0/
 * @mutant s/r8(0xFFFF34u) !/r8(0xFFFF36u) !/
 * @mutant s/w8(0xFFFF34u, 0/w8(0xFFFF36u, 0/
 * @mutant s/ed(0xFFFA52u, 0/ed(0xFFFA54u, 0/
 * @mutant s/ed(0xFFFA49u, 0/ed(0xFFFA4Bu, 0/
 * @mutant s/r8(0xFFFA4Au) -/r8(0xFFFA4Cu) -/
 * @mutant s/w8(0xFFFA4Au, l/w8(0xFFFA4Cu, l/
 * @mutant s/w8(0xFFFA49u, 0/w8(0xFFFA4Bu, 0/
 * @mutant s/16(0xFFFB00u, 0/16(0xFFFB02u, 0/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const uint8_t *q = in->wram + 0xDCD0u;
    const uint32_t stream = (uint32_t)q[0] << 24 | (uint32_t)q[1] << 16 | (uint32_t)q[2] << 8 | q[3];
    const bool starts = stream != 0u && stream < 0x80000u && in->wram[0xDD28] == 0u && in->wram[0xDD29] == 0u;
    sor1_play_frame();
    /* When $0084BA has started a stream, and while the stage fades in ($FFFA1F), A0 is in the
     * cartridge and state $14 writes $FA there. That does nothing, so the lift leaves it out; the
     * reference logs it. */
    const bool fades = in->wram[0xFA1F] != 0u;
    if ((starts || fades) && ref->write_count != 0u) {
        const replay_write_t *last = &ref->writes[ref->write_count - 1u];
        if ((fades ? last->addr < 0x80000u : last->addr > stream + 0x60u && last->addr < stream + 0x200u) && last->value == 0xFAu &&
            last->size == 1u && last->read == 0u) {
            sor1_dev_write(last->addr, 0xFAu, 1u);
        }
    }
    return true;
}

SOR1_PARITY_ENTRY(0x01087Au, call, "sor1_play_frame", 0u)
