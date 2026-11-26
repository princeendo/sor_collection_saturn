    /* A descriptor holds sixteen bits, least-significant first. On the
     * final bit the guest refills the descriptor via a word on the stack. */
    if (cpu->refresh_period == 128u && cyc < budget && budget - cyc >= 400u) {
        uint32_t left = (uint16_t)cpu->d[4];
        uint32_t bits = (uint16_t)cpu->d[5];
        uint32_t input = cpu->a[0] & 0xffffffu;
        uint32_t sp = cpu->a[7];
        if (left < 16u && input < cpu->bus.fast_rom_size &&
            cpu->bus.fast_rom_size - input >= 6u && AOT_WRAM_OK16(sp) &&
            AOT_WRAM_OK8(cpu->a[1]) && AOT_WRAM_OK8(cpu->a[1] + 1u)) {
            const uint8_t *stream = cpu->bus.fast_rom + input;
            const uint16_t control = cpu->sr & (uint16_t)~AOT_SR_CCR_MASK;
            uint32_t bit;
            uint32_t target = 0x8622u;
            TAKE_BIT_SAVE
            T(12);
            if (bit) {
                T(8, 12, 10);
                uint8_t value = *stream++;
                aot_ww8(aot_wram, cpu->a[1]++, value);
                cpu->sr = control | AOT_SR_X;
                aot_nz_b(cpu, value);
                target = 0x85aeu;
            } else {
                T(10, 4);
                TAKE_BIT_SAVE
                T(12);
                if (bit) {
                    T(10, 8, 8, 4, 4, 16, 4, 8);
                    uint8_t value = *stream++;
                    uint8_t packed = *stream++;
                    uint32_t count = packed & 7u;
                    AOT_DB(0) = value;
                    AOT_DW(1) = (uint16_t)count;
                    cpu->d[2] = 0xffffe000u | ((packed & 0xf8u) << 5) | value;
                    if (count == 0u) {
                        T(10);
                        cpu->d[3] = 0;
                        cpu->sr = control | AOT_SR_Z | AOT_SR_X;
                        target = 0x862eu;
                    } else {
                        T(8, 4, 4);
                        cpu->d[3] = count + 1u;
                        cpu->sr = control;
                    }
                } else {
                    T(8);
                    TAKE_BIT
                    uint32_t count = bit * 2u;
                    T(8);
                    TAKE_BIT
                    T(8, 4, 4, 8, 10);
                    uint8_t value = *stream++;
                    cpu->d[3] = count + bit + 1u;
                    cpu->d[2] = 0xffffff00u | value;
                    cpu->sr = control;
                    aot_nz_b(cpu, value);
                }
            }
            cpu->a[0] += (uint32_t)(stream - (cpu->bus.fast_rom + input));
            AOT_DW(4) = (uint16_t)left;
            AOT_DW(5) = (uint16_t)bits;
            if (target == 0x85aeu) NEXT(0x85ae);
            if (target == 0x862eu) NEXT(0x862e);
            NEXT(0x8622);
        }
    }
