    /* Upload a vertical column of nametable word pairs to the VDP data port. */
    if (cpu->bus.fast_md && cpu->refresh_period == 128u && cyc < budget) {
        uint32_t count = (uint16_t)cpu->d[7] + 1u;
        uint32_t src = cpu->a[4] & 0xffffffu;
        uint16_t ctrl_hi = (uint16_t)cpu->d[4];
        if (count <= 64u && budget - cyc >= count * 58u + 8u &&
            md_bus_can_write_vram_pairs(cpu->bus.fast_md, cpu->a[0] & 0xffffffu,
                                        cpu->a[1] & 0xffffffu, ctrl_hi,
                                        (uint32_t)cpu->cycles + cyc + count * 58u + 8u)) {
            const uint8_t *from = NULL;
            if (AOT_WRAM_OK16(src) && (uint16_t)src <= 0x10000u - 4u * count)
                from = aot_wram + (uint16_t)src;
            else if ((src & 1u) == 0u && src < cpu->bus.fast_rom_size &&
                     cpu->bus.fast_rom_size - src >= 4u * count)
                from = cpu->bus.fast_rom + src;
            if (from != NULL) {
                uint32_t w0 = (uint16_t)cpu->d[0];
                uint32_t step = (uint16_t)cpu->d[2];
                uint32_t mask = (uint16_t)cpu->d[3];
                bool ok = true;
                for (uint32_t i = 0u; i < count; i++) {
                    if ((w0 & 0xc001u) != 0x4000u) { ok = false; break; }
                    w0 = (w0 + step) & mask;
                }
                if (ok) {
                    w0 = (uint16_t)cpu->d[0];
                    uint32_t sum = 0u;
                    for (uint32_t i = 0u; i < count; i++) {
                        md_bus_write_vram_pair32(cpu->bus.fast_md, (uint16_t)w0, ctrl_hi,
                                                 aot_be_r32(from + 4u * i));
                        sum = w0 + step;
                        w0 = sum & mask;
                        if (i + 1u < count) { T(8, 8, 20, 4, 4, 10); }
                        else { T(8, 8, 20, 4, 4, 14); }
                    }
                    cpu->a[4] += 4u * count;
                    AOT_DW(0) = (uint16_t)w0;
                    AOT_DW(7) = 0xffffu;
                    cpu->sr = (uint16_t)((cpu->sr & ~AOT_SR_X) | (sum > 65535u ? AOT_SR_X : 0u));
                    aot_nz_w(cpu, w0);
                    NEXT(0x19816);
                }
            }
        }
    }
