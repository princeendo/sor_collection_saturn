    /* Expand metatile indices into the two rows they address in work RAM. */
    if (cpu->refresh_period == 128u && cyc < budget) {
        uint32_t count = (uint16_t)cpu->d[1] + 1u;
        uint32_t src = cpu->a[5] & 0xffffffu;
        uint32_t dict = cpu->a[6] & 0xffffffu;
        uint32_t dst = cpu->a[3];
        if (count <= 32u && budget - cyc >= 102u * count + 4u &&
            AOT_WRAM_OK16(dst) && (uint16_t)dst <= 0x10000u - 128u - 4u * count) {
            const uint8_t *indices = NULL, *tiles = NULL;
            if (AOT_WRAM_OK8(src) && (uint16_t)src <= 0x10000u - count) indices = aot_wram + (uint16_t)src;
            else if (src < cpu->bus.fast_rom_size && cpu->bus.fast_rom_size - src >= count) indices = cpu->bus.fast_rom + src;
            if (AOT_WRAM_OK16(dict) && (uint16_t)dict <= 0xf800u) tiles = aot_wram + (uint16_t)dict;
            else if ((dict & 1u) == 0u && dict < cpu->bus.fast_rom_size && cpu->bus.fast_rom_size - dict >= 2048u) tiles = cpu->bus.fast_rom + dict;
            if (indices && tiles) {
                uint32_t offset = 0u, lower = 0u;
                for (unsigned i = 0; i < count; i++) {
                    offset = (uint32_t)indices[i] * 8u;
                    aot_ww32(aot_wram, dst, aot_be_r32(tiles + offset));
                    lower = aot_be_r32(tiles + offset + 4u);
                    aot_ww32(aot_wram, dst + 128u, lower);
                    dst += 4u;
                    T(4, 8, 12, 26, 30);
                    if (i + 1u < count) { T(10); } else { T(14); }
                }
                cpu->a[3] = dst;
                cpu->a[5] += count;
                cpu->d[0] = offset;
                AOT_DW(1) = 0xffffu;
                cpu->sr &= (uint16_t)~AOT_SR_X;
                aot_nz_l(cpu, lower);
                NEXT(0x19b48);
            }
        }
    }
