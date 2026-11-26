    /* Unrolled MOVE.L stores to contiguous RAM or the same data port. */
    if (cpu->refresh_period == 128u && cyc < budget && budget - cyc >= MAX_TIME) {
        const uint8_t *from = NULL;
        uint32_t src = cpu->a[1] & 0xffffffu;
        uint32_t dst = cpu->a[DEST_REG];
        if (READS && (src & 1u) == 0u) {
            if (AOT_WRAM_OK8(src) && (uint16_t)src <= 0x10000u - BYTES)
                from = aot_wram + (uint16_t)src;
            else if (src < cpu->bus.fast_rom_size && cpu->bus.fast_rom_size - src >= BYTES)
                from = cpu->bus.fast_rom + src;
        }
        uint32_t value = cpu->d[1];
        bool done = false;
        if ((!READS || from) && ADVANCE && AOT_WRAM_OK16(dst) &&
            (uint16_t)dst <= 0x10000u - BYTES) {
            for (unsigned i = 0; i < COUNT; i++) {
                if (READS) value = aot_be_r32(from + 4u * i);
                aot_ww32(aot_wram, dst + 4u * i, value);
            }
            cpu->a[DEST_REG] += BYTES;
            done = true;
        } else if ((!READS || from) && !ADVANCE && cpu->bus.fast_md) {
            uint32_t repeated[COUNT];
            if (!READS) {
                for (unsigned i = 0; i < COUNT; i++) aot_be_w32((uint8_t *)&repeated[i], value);
                from = (const uint8_t *)repeated;
            }
            done = md_bus_write_stream(cpu->bus.fast_md, dst, from, BYTES,
                                       (uint32_t)cpu->cycles + cyc + MAX_TIME);
            if (done && READS) value = aot_be_r32(from + BYTES - 4u);
        }
        if (done) {
            if (READS) cpu->a[1] += BYTES;
            aot_nz_l(cpu, value);
            CHARGE
            NEXT(TARGET);
        }
    }
