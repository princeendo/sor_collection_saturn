#ifndef SOR2_SAT_V1_H
#define SOR2_SAT_V1_H

/* For sor2_sat_main.c and sor1_sat_main.c, which hold s_ring, s_v1 and g_sor2_probe: include it after them. */
enum {
    FRAME_LINES = 263, /* NTSC */
    VBLANK_LINE = 224, /* VCNT at VBlank-in (224-line display) */
};

/*
 * When each frame's VDP1 list was first plotted to its end: the first
 * sprite draw end after the list's commit began. v1_commit_note keeps the
 * frame's place (the plot end count and the VBlank-in count then); at
 * each frame start v1_ends_note fills in the records of frames whose end
 * has come, as a VCNT and VBlank-in pair (sor2_frame_rec_t.v1_end) and as
 * lines from the first VBlank-in after the commit began (s_v1).
 */
enum { V1_PENDING = 4 };
static struct {
    uint32_t frame;  /* 0: free */
    uint32_t ends;   /* v1_ends before the commit */
    uint32_t vblank; /* vblank_in before the commit */
} s_v1_pending[V1_PENDING];

static void v1_commit_note(uint32_t frame) {
    const sat_video_stats_t *const v = sat_video_stats();
    for (unsigned i = 0; i < V1_PENDING; i++) {
        if (s_v1_pending[i].frame == 0u || frame - s_v1_pending[i].frame >= V1_PENDING) {
            s_v1_pending[i].frame = frame;
            s_v1_pending[i].ends = v->v1_ends;
            s_v1_pending[i].vblank = v->vblank_in;
            return;
        }
    }
}

/* The frame's list was dropped (sat_video): no plot of its own to wait for. */
static void v1_commit_drop(uint32_t frame) {
    for (unsigned i = 0; i < V1_PENDING; i++) {
        if (s_v1_pending[i].frame == frame) s_v1_pending[i].frame = 0u;
    }
}

static void v1_ends_note(uint32_t frame) {
    const sat_video_stats_t *const v = sat_video_stats();
    for (unsigned i = 0; i < V1_PENDING; i++) {
        const uint32_t f = s_v1_pending[i].frame;
        if (f == 0u) continue;
        if (frame - f > V1_PENDING) { /* none seen in time */
            s_v1_pending[i].frame = 0u;
            continue;
        }
        const uint32_t first = s_v1_pending[i].ends + 1u;
        if (v->v1_ends < first) continue;
        s_v1_pending[i].frame = 0u;
        if (v->v1_ends - first >= SAT_VIDEO_V1_ENDS) continue; /* its mark is overwritten */
        const sat_video_mark_t m = v->v1_end[first % SAT_VIDEO_V1_ENDS];
        /* NTSC 224-line VCNT jumps inside the VBlank (to $1E5-$1FF, the
         * field's last lines): count those as lines up to 262. */
        const uint32_t raw = m.vcnt & 0x3FFu;
        const uint32_t line = raw >= 0x100u ? FRAME_LINES - (0x200u - raw) : raw;
        /* A line from VBLANK_LINE on, before the VBlank-in callback's own
         * line, came before that callback counted it. */
        const uint32_t vb = m.vblank + (line >= VBLANK_LINE && line < v->vin_vcnt ? 1u : 0u);
        const int32_t rel = (int32_t)(vb - (s_v1_pending[i].vblank + 1u)) * FRAME_LINES +
                            (int32_t)(line >= VBLANK_LINE ? line - VBLANK_LINE : line + FRAME_LINES - VBLANK_LINE);
        const uint32_t delta = m.vblank - s_v1_pending[i].vblank;
        s_ring[(f - 1u) % SOR2_FRAME_RING].v1_end = (uint16_t)(line | (delta < 7u ? delta : 7u) << 12);
        if (-rel < g_sor2_probe.v1_slack_min) {
            g_sor2_probe.v1_slack_min = -rel;
            g_sor2_probe.v1_slack_min_frame = f;
        }
        if (rel > 0) g_sor2_probe.v1_overruns++;
        if (f <= SOR2_LOAD_FRAMES) {
            const int32_t half = rel / 2;
            s_v1[f - 1u] = (int8_t)(half < -127 ? -127 : half > 127 ? 127 : half);
        }
    }
}

#endif
