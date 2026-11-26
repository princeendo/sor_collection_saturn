    /* The source may overlap the destination. A forward byte copy lets
     * a short match expand into a repeated run, including across RAM mirrors. */
    if (cpu->refresh_period == 128u && cyc < budget) {
        uint32_t count = (uint16_t)cpu->d[3] + 1u;
        uint32_t dst = cpu->a[1];
        uint32_t src = dst + (uint32_t)(int32_t)(int16_t)cpu->d[2];
        if (count <= 256u && budget - cyc >= 38u * count + 16u &&
            AOT_WRAM_OK8(src) && AOT_WRAM_OK8(src + count - 1u) &&
            AOT_WRAM_OK8(dst) && AOT_WRAM_OK8(dst + count - 1u)) {
            uint32_t value;
            for (uint32_t i = 1u; i < count; i++) {
                value = aot_wr8(aot_wram, src++);
                aot_ww8(aot_wram, dst++, value);
                T(14, 8, 10);
            }
            value = aot_wr8(aot_wram, src);
            aot_ww8(aot_wram, dst, value);
            T(14, 8, 14, 10);
            cpu->a[1] = dst + 1u;
            AOT_DB(0) = (uint8_t)value;
            AOT_DW(3) = 0xffffu;
            aot_nz_b(cpu, value);
            NEXT(0x85ae);
        }
    }
