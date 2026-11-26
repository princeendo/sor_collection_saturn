    /* Poll the busy bit until this slice ends or the transfer can finish.
     * Only the final status read has persistent side effects (the command
     * latch and the VDP's last status and HBlank fields). Bulk timing
     * (EXP-0035): an iteration costs 26 instruction cycles, and its read,
     * at the settled time of its start, is busy while that is before the
     * transfer's end. */
    if (cpu->bus.fast_md && cyc < budget &&
        (cpu->a[6] & 0xe700fdu) == 0xc00004u && cpu->bus.fast_md->dma_busy) {
        md_system_t *md = cpu->bus.fast_md;
        int32_t until = INT32_MAX;
        if (md->dma_remaining == 0u) {
            int32_t clocks = md->dma_end_mclk - md->mclk_base;
            until = (clocks + 6) / 7 - (int32_t)(uint32_t)(cpu->cycles - md->cycle_base);
        }
        uint32_t polls = 0u;
        uint32_t last = cyc;
        while (cyc < budget && budget - cyc >= 32u &&
               (int32_t)(aot_bulk_time(cpu, cyc) - (uint32_t)cpu->cycles) < until) {
            last = cyc;
            cyc += 26u;
            polls++;
        }
        if (polls != 0u) {
            insns += 3u * polls;
            aot_bulk_settle(cpu, last);
            cpu->io_cycles = last;
            (void)cpu->bus.read16(cpu->bus.bus_ctx, cpu->a[6] & 0xffffffu);
            cpu->io_cycles = 0u;
            AOT_DW(7) = 2u;
            aot_nz_w(cpu, 2u);
        }
    }
