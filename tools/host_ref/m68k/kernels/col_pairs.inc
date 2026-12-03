    /* Expand a vertical column of metatile indices into 8-byte pairs in WRAM. */
    if (cpu->refresh_period == 128u && cyc < budget) {
        uint32_t count = (uint16_t)cpu->d[2] + 1u;
        int32_t stride = (int32_t)(int16_t)cpu->d[1];
        uint32_t dict = cpu->a[6] & 0xffffffu;
        uint32_t dst = cpu->a[4];
        if (count <= 32u && budget - cyc >= count * 98u + 8u &&
            AOT_WRAM_OK16(dst) && (uint16_t)dst <= 0x10000u - 8u * count) {
            const uint8_t *tiles = NULL;
            if (AOT_WRAM_OK8(dict) && (uint16_t)dict <= 0x10000u - 2048u)
                tiles = aot_wram + (uint16_t)dict;
            else if (dict < cpu->bus.fast_rom_size && cpu->bus.fast_rom_size - dict >= 2048u)
                tiles = cpu->bus.fast_rom + dict;
            bool ok = tiles != NULL;
            for (uint32_t i = 0u; ok && i < count; i++) {
                uint32_t s = (cpu->a[5] + (uint32_t)((int32_t)i * stride)) & 0xffffffu;
                if (!AOT_WRAM_OK8(s) && s >= cpu->bus.fast_rom_size) ok = false;
            }
            if (ok) {
                uint32_t src = cpu->a[5];
                uint32_t offset = 0u, lower = 0u;
                for (uint32_t i = 0u; i < count; i++) {
                    uint32_t s = src & 0xffffffu;
                    uint8_t idx = AOT_WRAM_OK8(s) ? aot_wr8(aot_wram, s) : cpu->bus.fast_rom[s];
                    offset = (uint32_t)idx * 8u;
                    aot_ww32(aot_wram, dst, aot_be_r32(tiles + offset));
                    lower = aot_be_r32(tiles + offset + 4u);
                    aot_ww32(aot_wram, dst + 4u, lower);
                    dst += 8u;
                    src += (uint32_t)stride;
                    T(4, 8, 12, 26, 26, 8);
                    if (i + 1u < count) { T(10); } else { T(14); }
                }
                cpu->a[4] = dst;
                cpu->a[5] = src;
                cpu->d[0] = offset;
                AOT_DW(2) = 0xffffu;
                cpu->sr &= (uint16_t)~AOT_SR_X;
                aot_nz_l(cpu, lower);
                NEXT(0x1956e);
            }
        }
    }
