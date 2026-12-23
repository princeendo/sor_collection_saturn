/*
 * $0115CC sor1_panel_join: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 01 --set8 FFFA22 01 --set8 FFFC08 00 --set8 FFFF1E 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 01 --set8 FFFA22 FE --set8 FFFC08 00 --set8 FFFF1E 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 02 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 00 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 01 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 01 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 01 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 01 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 01 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 01 --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 01 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 01 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 01 --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 80 --set8 FFFC0A 01 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 01 --set8 FFFC0A 01 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 01 --set8 FFFA22 01 --set8 FFFC08 00 --set8 FFFF1E 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 02 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 FD --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 0F --set8 FFB880 00 --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 0F --set8 FFB880 0F --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 0F --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 01 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 01 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 01 --set8 FFFF25 01 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 80 --set8 FFFF1E 00 --set8 FFB8D0 00 --set8 FFB8D1 00 --set8 FFB8D9 00 --set8 FFB881 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 7F --set8 FFFF1E 00 --set8 FFB8D0 00 --set8 FFB8D1 00 --set8 FFB8D9 00 --set8 FFB881 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 80 --set8 FFFF1E 01 --set8 FFB8D0 00 --set8 FFB8D1 00 --set8 FFB8D9 00 --set8 FFB881 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 7F --set8 FFFF1E 01 --set8 FFB8D0 00 --set8 FFB8D1 00 --set8 FFB8D9 00 --set8 FFB881 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 80 --set8 FFFF1E 02 --set8 FFB8D0 00 --set8 FFB8D1 00 --set8 FFB8D9 00 --set8 FFB881 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 01 --set8 FFFA22 00 --set8 FFFC08 7F --set8 FFFF1E 02 --set8 FFB8D0 00 --set8 FFB8D1 00 --set8 FFB8D9 00 --set8 FFB881 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 01 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 05 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00 --set8 FFFA23 01
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 01 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 05 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00 --set8 FFFA23 02
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 01 --set8 FFFF25 00 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 05 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00 --set8 FFFA23 03
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 01 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 05 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00 --set8 FFFA25 01
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 01 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 05 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00 --set8 FFFA25 02
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF22 00 --set8 FFFF25 01 --set8 FFFF2A 00 --set8 FFFC0A 00 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00 --set8 FFFA21 05 --set8 FFFA22 00 --set8 FFFC08 00 --set8 FFFF1E 00 --set8 FFFA25 03
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 01 --set8 FFFA1B 00 --set8 FFFF22 01 --set8 FFFF25 00 --set8 FFFA23 05 --set8 FF600A 00 --set8 FF600B 00 --set8 FF6012 00 --set8 FF6013 00
 * @mutant /^static void panel_lines(/,/^}/s/0xFF6038u/0xFF603Au/
 * @mutant /^static void panel_lines(/,/^}/s/i < 3u/i < 2u/
 * @mutant /^static void panel_lines(/,/^}/s/at.to += 2u/at.to += 4u/
 * @mutant /^static bool panel_second(/,/^}/s/sor1_r16(0xFFFA1Au) != 0u/sor1_r16(0xFFFA1Au) == 1u/
 * @mutant /^static bool panel_second(/,/^}/s/sor1_r16(0xFFFA1Au) != 0u/sor1_r8(0xFFFA1Bu) != 0u/
 * @mutant /^static bool panel_second(/,/^}/s/0xFFFF25u) != 0u/0xFFFF25u) == 2u/
 * @mutant /^static bool panel_second(/,/^}/s/== 7u) return/== 8u) return/
 * @mutant /^static bool panel_second(/,/^}/s/0xFFFF2Au) == 0u/0xFFFF2Au) != 1u/
 * @mutant /^static bool panel_second(/,/^}/s/0xFFFC0Au) != 0u/0xFFFC0Au) == 0u/
 * @mutant /^static bool panel_second(/,/^}/s/0xFFB880u) != 0u) return false/0xFFB880u) == 1u) return true/
 * @mutant /^static bool panel_second(/,/^}/s/0xFFB880u) != 0u) return false/0xFFB880u) != 1u) return false/
 * @mutant /^static bool panel_second(/,/^}/s/0xFFFF18u) \& 2u/0xFFFF18u) \& 1u/
 * @mutant /^static bool panel_second(/,/^}/s/0xFFB800u) == 0x0Fu/0xFFB800u) == 0x0Eu/
 * @mutant /^static bool panel_second(/,/^}/s/^        if (sor1_r8(0xFFB880u) == 0x0Fu) return true;$//
 * @mutant /^static bool panel_second(/,/^}/s/^    if (sor1_r8(0xFFB880u) == 0x0Fu) return true;$//
 * @mutant /^static bool panel_second(/,/^}/s/^        sor1_panel_cells_off_2();$//
 * @mutant /^static bool panel_second(/,/^}/s/0xFFFA21u) - 1u/0xFFFA21u) - 2u/
 * @mutant /^static bool panel_second(/,/^}/s/0xFFFA21u, wait/0xFFFA21u, 9u/
 * @mutant /^static bool panel_second(/,/^}/s/wait != 0u/wait == 9u/
 * @mutant /^static bool panel_second(/,/^}/s/0xFFFA21u, 8u/0xFFFA21u, 7u/
 * @mutant /^static bool panel_second(/,/^}/s/0xFFFC08u) \& 0x80u/0xFFFC08u) \& 0xFFu/
 * @mutant /^static bool panel_second(/,/^}/s/before ^ 1u/before | 1u/
 * @mutant /^static bool panel_second(/,/^}/s/(before \& 1u) != 0u/(before \& 1u) == 0u/
 * @mutant /^static bool panel_second(/,/^}/s/0x01167Eu/0x01167Fu/
 * @mutant /^static bool panel_second(/,/^}/s/0xFFFF18u, 2u/0xFFFF18u, 4u/
 * @mutant /^static bool panel_second(/,/^}/s/0xFFB8D0u, who/0xFFB8D0u, 7u/
 * @mutant /^static bool panel_second(/,/^}/s/0xFFFF1Fu, who/0xFFFF1Fu, 7u/
 * @mutant /^static bool panel_second(/,/^}/s/0xFFFF24u, 2u/0xFFFF24u, 3u/
 * @mutant /^static bool panel_second(/,/^}/s/0xFFB880u, 1u/0xFFB880u, 2u/
 * @mutant /^static bool panel_second(/,/^}/s/0xFFB8D9u, 4u/0xFFB8D9u, 8u/
 * @mutant /^static bool panel_second(/,/^}/s/0xFFB881u, 1u/0xFFB881u, 2u/
 * @mutant /^static bool panel_second(/,/^}/s/^    panel_lines(0x011738u);$/    panel_lines(0x01171Cu);/
 * @mutant /^static bool panel_second(/,/^}/s/^        panel_lines(0x011738u);$/        panel_lines(0x01171Cu);/
 * @mutant /^static bool panel_second(/,/^}/s/: 0x01171Cu/: 0x011738u/
 * @mutant /^void sor1_panel_join(/,/^}/s/!panel_second()/panel_second()/
 * @mutant /^void sor1_panel_join(/,/^}/s/0xFFFF22u) != 0u/0xFFFF22u) == 0u/
 * @mutant /^void sor1_panel_join(/,/^}/s/0xFFFF25u) != 0u/0xFFFF25u) == 0u/
 * @mutant /^void sor1_panel_join(/,/^}/s/^        sor1_score_cells_1();$//
 * @mutant /^void sor1_panel_join(/,/^}/s/^        sor1_player_label(0xFFFFB800u);$//
 * @mutant /^void sor1_panel_join(/,/^}/s/0xFFFA23u, 0xFF605Au/0xFFFA23u, 0xFF605Cu/
 * @mutant /^void sor1_panel_join(/,/^}/s/0xFFFA23u/0xFFFA25u/
 * @mutant /^void sor1_panel_join(/,/^}/s/^        sor1_score_cells(0xFFFFB880u);$//
 * @mutant /^void sor1_panel_join(/,/^}/s/^        sor1_player_label(0xFFFFB880u);$//
 * @mutant /^void sor1_panel_join(/,/^}/s/0xFFFA25u, 0xFF608Eu/0xFFFA25u, 0xFF6090u/
 * @mutant /^void sor1_panel_join(/,/^}/s/0xFFFA25u/0xFFFA23u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_panel_join();
    return true;
}

SOR1_PARITY_ENTRY(0x0115CCu, call, "sor1_panel_join", 0u)
