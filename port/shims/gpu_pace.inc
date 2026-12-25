/* The game's speed comes before its picture (docs/PORT.md 0.2.10), part of gpu.c.  The software renderer draws on the
 * game's own thread, so on a slow machine (a phone) --internal-res 4 or --fps60 made every vblank late: the game in slow
 * motion.  When a paced game keeps missing its vblanks, the picture gets cheaper one step at a time: --internal-res
 * down to 2, then no --fps60, then --internal-res 1; and dearer again when there has been room for it for a while.
 * What was asked for is the upper limit.  --no-auto-res: leave it as asked. */
#define PACE_N 120                     /* vblanks looked at together */
#define PACE_LATE 16                   /* so many of them more than a whole vblank late: too slow */
int port_auto_res = 1;
static int pace_res, pace_60;          /* what was asked for; pace_res 0: not started */
static int pace_n, pace_late, pace_good, pace_ups, pace_up_frame;
static unsigned pace_busy;             /* us of work a vblank, smoothed */

static void pace_set(int res, int f60, const char *why) {
    port_printf("[port] frame %d: %s (%u.%u ms of work a vblank): internal resolution %dx -> %dx%s\n", port_frame, why,
                pace_busy / 1000, pace_busy / 100 % 10, port_internal_res, res,
                f60 == port_fps60 ? "" : f60 ? ", 60 pictures a second on" : ", 60 pictures a second off");
    port_internal_res = res; port_fps60 = f60;
    f60_drop();
    hd_sync(0, 0, 320, 512);           /* the frame buffers at the new size, from VRAM */
    if (port_ws_pad) hd_sync_side(0, 512);
    pace_n = pace_late = pace_good = 0;
}
/* every paced vblank, before its picture goes to the window: the work since the last one, and whether it came too late */
void port_gpu_pace(unsigned busy, int late, unsigned period) {
    if (!pace_res) { pace_res = port_internal_res; pace_60 = port_fps60; }
    pace_busy += ((int)(busy > 200000 ? 200000 : busy) - (int)pace_busy) / 16;
    if (!port_auto_res || (pace_res == 1 && !pace_60)) return;
    static int lists, drawn;           /* a movie or a loading screen draws nothing: a smaller picture would not help it */
    if (lists != gpu_lists) { lists = gpu_lists; drawn = port_frame; }
    if (port_frame - drawn > 4) return;
    pace_late += late;
    if (pace_late >= PACE_LATE) {
        if (port_internal_res == 1 && !port_fps60) { pace_n = pace_late = pace_good = 0; return; }
        if (pace_ups && port_frame - pace_up_frame < 1800) pace_ups = 100;       /* the last step up was wrong: no more of them */
        if (port_internal_res > 2) pace_set(port_internal_res - 1, port_fps60, "too slow");
        else if (port_fps60) pace_set(port_internal_res, 0, "too slow");
        else pace_set(1, 0, "too slow");
        return;
    }
    if (++pace_n >= PACE_N) {
        pace_good = pace_late ? 0 : pace_good + 1;
        pace_n = pace_late = 0;
        if (pace_good < 5 || pace_ups >= 4) return;
        /* the next step up, in the reverse order; its cost at most as the pixels grow */
        int r = port_internal_res, f = port_fps60, k = 2;
        if (r == 1 && pace_res > 1) { r = 2; k = 4; }
        else if (!f && pace_60) f = 1;
        else if (r < pace_res) r++;
        else return;
        if (pace_busy * k > period * 7 / 10) return;
        pace_ups++; pace_up_frame = port_frame;
        pace_set(r, f, "there is room");
    }
}
unsigned port_gpu_pace_busy(void) { return pace_busy; }
