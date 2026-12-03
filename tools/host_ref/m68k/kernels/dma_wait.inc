    /* Poll the busy bit until this slice ends or the transfer can finish.
     * Only the final status read has persistent side effects (the command
     * latch and the VDP's last status and HBlank fields). */
    if (cpu->bus.fast_md && cpu->refresh_period == 128u && cyc < budget &&
        (cpu->a[6] & 0xe700fdu) == 0xc00004u) {
        md_system_t *md = cpu->bus.fast_md;
        uint32_t stop = budget;
        if (md->dma_busy && md->dma_remaining == 0u) {
            int32_t clocks = md->dma_end_mclk - md->mclk_base;
            int32_t until = (clocks + 6) / 7 - (int32_t)(uint32_t)(cpu->cycles - md->cycle_base);
            if (until <= 0) stop = 0;
            else if ((uint32_t)until < stop) stop = (uint32_t)until;
        }
        if (md->dma_busy && stop > cyc && stop - cyc >= 32u) {
            while (stop - cyc >= 460u) {
                uint32_t phase = rdl > cyc ? rdl - cyc : 0u;
                if (phase > 128u) break;
                rdl = cyc + k_poll_time[phase][1];
                cyc += k_poll_time[phase][0];
                insns += 48u;
            }
            uint32_t last;
            do {
                last = cyc + (cyc >= rdl ? 2u : 0u);
                T(8, 8, 10);
            } while (stop > cyc && stop - cyc >= 32u);
            cpu->io_cycles = last;
            (void)cpu->bus.read16(cpu->bus.bus_ctx, cpu->a[6] & 0xffffffu);
            cpu->io_cycles = 0u;
            AOT_DW(7) = 2u;
            aot_nz_w(cpu, 2u);
            lim = rdl < budget ? rdl : budget;
        }
    }
