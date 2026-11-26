    /* Pack a run up to the end of this output row or the next symbol. */
    if (cpu->refresh_period == 128u && cyc < budget && budget - cyc >= 400u) {
        uint32_t room = (uint16_t)cpu->d[3];
        uint32_t run = (uint16_t)cpu->d[0] + 1u;
        if (room >= 1u && room <= 8u) {
            uint32_t count = room < run ? room : run;
            uint32_t row = cpu->d[4];
            uint32_t color = (uint8_t)cpu->d[1];
            for (uint32_t i = 1u; i < count; i++) {
                T(16, 4, 4, 10, 10);
                row = (row << 4) | color;
            }
            cpu->d[4] = (row << 4) | color;
            AOT_DW(3) = (uint16_t)(room - count);
            cpu->sr &= (uint16_t)~AOT_SR_CCR_MASK;
            if (count == room) {
                T(16, 4, 4, 8);
                cpu->sr |= AOT_SR_Z;
                AOT_DW(0) = (uint16_t)(run - count);
                NEXT(0x821c);
            }
            T(16, 4, 4, 10, 14, 10);
            AOT_DW(0) = 0xffffu;
            NEXT(0x81dc);
        }
    }
