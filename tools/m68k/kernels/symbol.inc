    /* Decode a table-coded nibble run. Inline escape codes use scalar AOT. */
    if (cpu->refresh_period == 128u && cyc < budget && budget - cyc >= 256u) {
        uint32_t bits = (uint16_t)cpu->d[6];
        uint32_t table = cpu->a[1];
        uint32_t input = cpu->a[0] & 0xffffffu;
        if (bits >= 8u && bits <= 16u && AOT_WRAM_OK8(table) &&
            AOT_WRAM_OK8(table + 511u) && input < cpu->bus.fast_rom_size) {
            uint32_t shift = bits - 8u;
            uint32_t buffer = (uint16_t)cpu->d[5];
            uint32_t key = (buffer >> shift) & 255u;
            uint32_t code = aot_wr8(aot_wram, table + 2u * key);
            if (key < 252u && code <= bits) {
                T(4, 4, 4);
                /* Variable LSR.W can consume a refresh during the shift. */
                AOT_REFRESH();
                if (shift != 0u && cyc + 2u * shift >= rdl) rdl += 128u;
                cyc += 6u + 2u * shift;
                insns++;
                T(8, 8, 8, 4, 14, 4, 4, 8);
                bits -= code;
                if (bits < 9u) {
                    T(8, 4, 22, 8);
                    bits += 8u;
                    AOT_DW(5) = (uint16_t)((buffer << 8) | cpu->bus.fast_rom[input]);
                    cpu->a[0]++;
                } else {
                    T(10);
                }
                T(14, 4, 8, 8, 14);
                uint32_t pair = aot_wr8(aot_wram, table + 2u * key + 1u);
                AOT_DW(0) = (uint16_t)(pair >> 4);
                AOT_DW(1) = (uint16_t)(pair & 15u);
                AOT_DW(6) = (uint16_t)bits;
                AOT_DW(7) = (uint16_t)shift;
                cpu->sr = (uint16_t)((cpu->sr & ~AOT_SR_CCR_MASK) |
                                     ((pair >> 4) == 0u ? AOT_SR_Z : 0u));
                NEXT(0x8214);
            }
        }
    }
