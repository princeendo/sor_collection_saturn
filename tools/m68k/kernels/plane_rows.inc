    /* Upload two horizontal rows of metatile pairs to the VDP data port. */
    if (cpu->bus.fast_md && cpu->refresh_period == 128u && cyc < budget) {
        uint32_t count = (uint16_t)cpu->d[7] + 1u;
        uint32_t src3 = cpu->a[3] & 0xffffffu;
        uint32_t src4 = cpu->a[4] & 0xffffffu;
        uint16_t ctrl_hi = (uint16_t)cpu->d[4];
        if (count <= 64u && budget - cyc >= count * 102u + 8u &&
            md_bus_can_write_vram_pairs(cpu->bus.fast_md, cpu->a[0] & 0xffffffu,
                                        cpu->a[1] & 0xffffffu, ctrl_hi,
                                        (uint32_t)cpu->cycles + cyc + count * 102u + 8u)) {
            const uint8_t *from3 = NULL, *from4 = NULL;
            if (AOT_WRAM_OK16(src3) && (uint16_t)src3 <= 0x10000u - 4u * count)
                from3 = aot_wram + (uint16_t)src3;
            else if ((src3 & 1u) == 0u && src3 < cpu->bus.fast_rom_size &&
                     cpu->bus.fast_rom_size - src3 >= 4u * count)
                from3 = cpu->bus.fast_rom + src3;
            if (AOT_WRAM_OK16(src4) && (uint16_t)src4 <= 0x10000u - 4u * count)
                from4 = aot_wram + (uint16_t)src4;
            else if ((src4 & 1u) == 0u && src4 < cpu->bus.fast_rom_size &&
                     cpu->bus.fast_rom_size - src4 >= 4u * count)
                from4 = cpu->bus.fast_rom + src4;
            if (from3 != NULL && from4 != NULL) {
                uint32_t w1 = (uint16_t)cpu->d[1];
                uint32_t step2 = (uint16_t)cpu->d[2];
                uint32_t mask5 = (uint16_t)cpu->d[5];
                bool ok = true;
                for (uint32_t i = 0u; i < count; i++) {
                    uint32_t w6 = (w1 + step2) & 0xffffu;
                    if ((w1 & 0xc001u) != 0x4000u || (w6 & 0xc001u) != 0x4000u) {
                        ok = false;
                        break;
                    }
                    w1 = (w1 + 4u) & mask5;
                }
                if (ok) {
                    w1 = (uint16_t)cpu->d[1];
                    uint32_t w6 = 0u, sum = 0u;
                    for (uint32_t i = 0u; i < count; i++) {
                        md_bus_write_vram_pair32(cpu->bus.fast_md, (uint16_t)w1, ctrl_hi,
                                                 aot_be_r32(from3 + 4u * i));
                        w6 = (w1 + step2) & 0xffffu;
                        md_bus_write_vram_pair32(cpu->bus.fast_md, (uint16_t)w6, ctrl_hi,
                                                 aot_be_r32(from4 + 4u * i));
                        sum = w1 + 4u;
                        w1 = sum & mask5;
                        if (i + 1u < count) { T(8, 8, 20, 4, 4, 8, 8, 20, 4, 4, 10); }
                        else { T(8, 8, 20, 4, 4, 8, 8, 20, 4, 4, 14); }
                    }
                    cpu->a[3] += 4u * count;
                    cpu->a[4] += 4u * count;
                    AOT_DW(6) = (uint16_t)w6;
                    AOT_DW(1) = (uint16_t)w1;
                    AOT_DW(7) = 0xffffu;
                    cpu->sr = (uint16_t)((cpu->sr & ~AOT_SR_X) | (sum > 65535u ? AOT_SR_X : 0u));
                    aot_nz_w(cpu, w1);
                    NEXT(0x19842);
                }
            }
        }
    }
