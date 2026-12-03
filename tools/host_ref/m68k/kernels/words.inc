    /* Consecutive 16-bit port writes end on DBRA's untaken iteration. */
    if (cpu->bus.fast_md && cpu->refresh_period == 128u && cyc < budget) {
        uint32_t words = (uint16_t)cpu->d[3] + 1u;
        uint32_t src = cpu->a[1] & 0xffffffu;
        uint32_t bytes = words * 2u;
        if (words <= 128u && budget - cyc >= words * 26u + 4u &&
            AOT_WRAM_OK16(src) && (uint16_t)src <= 0x10000u - bytes) {
            const uint8_t *p = aot_wram + (uint16_t)src;
            if (md_bus_write_stream(cpu->bus.fast_md, cpu->a[3], p, bytes,
                                    (uint32_t)cpu->cycles + cyc + words * 26u + 4u)) {
                for (unsigned i = 1; i < words; i++) {
                    T(12, 10);
                }
                T(12, 14);
                aot_nz_w(cpu, aot_be_r16(p + bytes - 2u));
                AOT_DW(3) = 0xffffu;
                cpu->a[1] += bytes;
                NEXT(0x8084);
            }
        }
    }
