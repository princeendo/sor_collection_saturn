    /* Consume a literal or a back-reference descriptor. Descriptor refills
     * write a stack word, so leave the refill boundary to normal translation. */
    if (cpu->refresh_period == 128u && cyc < budget && budget - cyc >= 256u) {
        uint32_t left = (uint16_t)cpu->d[4];
        uint32_t bits = (uint16_t)cpu->d[5];
        uint32_t input = cpu->a[0] & 0xffffffu;
        uint32_t needed = (bits & 1u) ? 1u : (bits & 2u) ? 2u : 4u;
        if (left >= needed && input < cpu->bus.fast_rom_size &&
            cpu->bus.fast_rom_size - input >= 2u && AOT_WRAM_OK8(cpu->a[1])) {
            uint16_t control = cpu->sr & (uint16_t)~AOT_SR_CCR_MASK;
            uint8_t value = cpu->bus.fast_rom[input];
            T(8, 6, 10, 12);
            if (bits & 1u) {
                T(8, 12, 10);
                AOT_DW(6) = control | AOT_SR_C | AOT_SR_X | (bits < 2u ? AOT_SR_Z : 0u);
                AOT_DW(5) = (uint16_t)(bits >> 1);
                AOT_DW(4) = (uint16_t)(left - 1u);
                aot_ww8(aot_wram, cpu->a[1], value);
                cpu->a[1]++;
                cpu->a[0]++;
                cpu->sr = control | AOT_SR_X;
                aot_nz_b(cpu, value);
                NEXT(0x85ae);
            }
            T(10, 4, 8, 6, 10, 12);
            AOT_DW(6) = control | ((bits & 2u) ? AOT_SR_C | AOT_SR_X : 0u) |
                        (bits < 4u ? AOT_SR_Z : 0u);
            if (bits & 2u) {
                T(10, 8, 8, 4, 4, 16, 4, 8);
                uint8_t packed = cpu->bus.fast_rom[input + 1u];
                uint32_t count = packed & 7u;
                cpu->a[0] += 2u;
                AOT_DW(5) = (uint16_t)(bits >> 2);
                AOT_DW(4) = (uint16_t)(left - 2u);
                AOT_DB(0) = value;
                AOT_DW(1) = (uint16_t)count;
                cpu->d[2] = 0xffffe000u | ((packed & 0xf8u) << 5) | value;
                if (count == 0u) {
                    T(10);
                    cpu->d[3] = 0;
                    cpu->sr = control | AOT_SR_Z | AOT_SR_X;
                    NEXT(0x862e);
                }
                T(8, 4, 4);
                cpu->d[3] = count + 1u;
                cpu->sr = control;
            } else {
                T(8, 8, 10, 8, 8, 10, 8, 4, 4, 8, 10);
                AOT_DW(5) = (uint16_t)(bits >> 4);
                AOT_DW(4) = (uint16_t)(left - 4u);
                cpu->d[3] = ((bits & 4u) >> 1) + ((bits & 8u) >> 3) + 1u;
                cpu->d[2] = 0xffffff00u | value;
                cpu->a[0]++;
                cpu->sr = control;
                aot_nz_b(cpu, value);
            }
            NEXT(0x8622);
        }
    }
