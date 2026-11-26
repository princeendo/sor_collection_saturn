    /* Five optional attributes consume one bit each from the pattern word.
     * The lower three use OR while the palette fields use word addition. */
    if (cpu->refresh_period == 128u && cyc < budget && budget - cyc >= 256u) {
        uint32_t flags = (uint8_t)cpu->d[4];
        uint32_t value = (uint16_t)cpu->a[3];
        uint32_t bits = (uint16_t)cpu->d[6];
        uint32_t source = cpu->d[5];
        T(4, 4);
        for (unsigned i = 0u; i < 5u; i++) {
            uint32_t carry = flags & 0x80u;
            flags = (uint8_t)(flags << 1);
            if (carry) {
                T(4, 8, 4, 6);
                bits = (uint16_t)(bits - 1u);
                if (source & (1u << (bits & 31u))) {
                    T(8, 8);
                    uint32_t mask = 0x8000u >> i;
                    value = (i == 1u || i == 2u) ? (uint16_t)(value + mask) : value | mask;
                } else {
                    T(10);
                }
            } else {
                T(4, 10);
            }
        }
        /* Continue through the following MOVE/MOVE/SUB: SUB writes all CCR
         * bits, so none of the intermediate flags escape this path. */
        T(4, 4, 4);
        AOT_DW(1) = (uint16_t)source;
        AOT_DW(3) = (uint16_t)value;
        AOT_DW(6) = (uint16_t)bits;
        AOT_DW(7) = (uint16_t)aot_sub_w(cpu, bits, cpu->a[5]);
        NEXT(0x83e4);
    }
