    if (cpu->bus.fast_md && cpu->refresh_period == 128u && cyc < budget) {
        uint32_t words = (uint16_t)cpu->d[3] + 1u;
        uint32_t src = cpu->a[1] & 0xffffffu;
        uint32_t bytes = words * 2u;
        if (words <= 64u && budget - cyc >= words * 38u + 4u) {
            const uint8_t *p = NULL;
            if (AOT_WRAM_OK16(src) && (uint16_t)src <= 0x10000u - bytes)
                p = aot_wram + (uint16_t)src;
            else if ((src & 1u) == 0u && src < cpu->bus.fast_rom_size && cpu->bus.fast_rom_size-src >= bytes)
                p = cpu->bus.fast_rom + src;
            if (p != NULL) {
                uint16_t buffer[64];
                uint32_t bias = (uint16_t)cpu->d[6], value = 0u, sum = 0u;
                for (unsigned i = 0; i < words; i++) {
                    value = aot_be_r16(p + 2u * i);
                    sum = value + bias;
                    aot_be_w16((uint8_t *)&buffer[i], (uint16_t)sum);
                }
                if (md_bus_write_stream(cpu->bus.fast_md, cpu->a[3], (const uint8_t *)buffer, bytes,
                                        (uint32_t)cpu->cycles + cyc + words * 38u + 4u)) {
                    for (unsigned i = 1; i < words; i++) {
                        T(8, 4, 8, 10);
                    }
                    T(8, 4, 8, 14);
                    cpu->a[1] += bytes;
                    AOT_DW(5) = (uint16_t)sum;
                    AOT_DW(3) = 0xffffu;
                    cpu->sr = (uint16_t)((cpu->sr & ~AOT_SR_X) | (sum > 65535u ? AOT_SR_X : 0u));
                    aot_nz_w(cpu, sum);
                    NEXT(0xb9fa);
                }
            }
        }
    }
