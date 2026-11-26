    /* Copy work RAM to ordinary Z80 RAM in runs. Stop before the DAC request
     * mailbox and either memory boundary. Wait states are part of MOVE.B. */
    if (cpu->bus.fast_md && cpu->refresh_period == 128u && cyc < budget) {
        md_system_t *md = cpu->bus.fast_md;
        uint32_t src = cpu->a[2];
        uint32_t dst = cpu->a[1] & 0xffffffu;
        uint32_t count = (uint16_t)cpu->d[2];
        if (count >= 16u && dst >= 0xa00000u && dst <= 0xa03fefu &&
            (dst & 0x1fffu) <= 0x1fefu && AOT_WRAM_OK8(src) &&
            (src & 0xffffu) <= 0xfff0u && budget - cyc >= 400u) {
            const uint8_t *from = aot_wram + (src & 0xffffu);
            memcpy(md->zram + (dst & 0x1fffu), from, 16u);
            md->z80_ram_writes += 16u;
            cpu->a[1] += 16u;
            cpu->a[2] += 16u;
            AOT_DW(2) = (uint16_t)(count - 16u);
            aot_nz_b(cpu, from[15]);
            if (md->z80_busreq && !md->z80_reset) {
                for (unsigned i = 0; i < 16u; i++) {
                    T(13, 10);
                }
            } else {
                for (unsigned i = 0; i < 16u; i++) {
                    T(12, 10);
                }
            }
            NEXT(0x10658);
        }
    }
