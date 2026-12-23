/* --widescreen W:H (docs/PORT.md 0.7): the 320-column picture plus port_ws_pad columns on each side, at the same scale
 * and the same height.  The game keeps its own coordinates (0..319 is the 4:3 picture, whose pixels go to VRAM as
 * always); shims/gpu.c keeps the side columns apart, and the culls the game does on screen X and on the camera's view
 * cone are widened (gen_t2.py for native C, mips_interp.c for retail code). */
#include "port_runtime.h"

int port_ws_pad;

/* "16:9" or "2560x1080": the columns that shape needs, 0 for 4:3 or narrower, -1 when it is not a shape */
int port_ws_parse(const char *s) {
    int v[2] = { 0, 0 }, k = 0;
    for (; *s; s++) {
        if (*s >= '0' && *s <= '9') { if (v[k] > 99999) return -1; v[k] = v[k] * 10 + *s - '0'; }
        else if ((*s == ':' || *s == 'x') && k == 0) k = 1;
        else return -1;
    }
    if (!v[0] || !v[1]) return -1;
    int pad = (240 * v[0] / v[1] - 320) / 2;
    return pad < 0 ? 0 : pad > PORT_WS_MAX ? PORT_WS_MAX : pad;
}

/* a view-cone limit (cosine x 1024 between the camera's axis and the actor): the angle grows by what the corner of
   the picture moved, at the game's projection distance 350 */
int port_ws_cone(int c) {
    if (!port_ws_pad) return c;
    float w = 160 + port_ws_pad, h = 350, a = __builtin_sqrtf(h * h + 160 * 160 + 120 * 120), b = __builtin_sqrtf(h * h + w * w + 120 * 120);
    float d1 = 200, d2 = __builtin_sqrtf(w * w + 120 * 120);          /* half diagonals */
    float cd = (h * h + d1 * d2) / (a * b), sd = (d2 * h - d1 * h) / (a * b);   /* cos, sin of the difference */
    float r = c / 1024.0f;
    return (int)((r * cd - __builtin_sqrtf(1 - r * r) * sd) * 1024);
}
