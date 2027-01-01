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

/* A disc of another version (runtime/version.c) runs its own code, where gen_t2.py's changes to the C do not reach: the
   view cones and the tiled backdrops are changed in the instructions in RAM instead (the culls: mips_interp.c ws_cull) */
#define INS(a) (*(u32p *)(a))
#define SLTI(w) ((w) >> 26 == 0x0A)
#define IMM(w) ((w) & 0xFFFF)
#define SET_IMM(a, v) (INS(a) = (INS(a) & 0xFFFF0000u) | ((v) & 0xFFFF))
static int pending;
/* f_TestActorVisibilityAndQueueForRender: `slti rt, rs, 8xx`; f_TestEffectVisibility: a distance x 856 made of shifts,
   here a multiplication */
void port_ws_patch_main(void) {
    static const u32p by856[10] = { 0x00051880, 0x00001012, 0x00822021, 0x00051140, 0x00431023, 0x00021080, 0x00431023, 0x00021080, 0x00431023, 0x000210C0 };
    int n = 0;
    if (!port_version || !port_ws_pad) return;
    u32p f = port_version_here(0x8007712Cu), a;
    for (a = f; a < f + 0x580; a += 4) if (SLTI(INS(a)) && IMM(INS(a)) >= 800 && IMM(INS(a)) < 900) { SET_IMM(a, (u32p)port_ws_cone((int)IMM(INS(a)))); n++; }
    f = port_version_here(0x8002B278u);
    for (a = f; a < f + 0x12C; a += 4) {
        int k = 0;
        while (k < 10 && INS(a + 4 * k) == by856[k]) k++;
        if (k < 10) continue;
        INS(a) = 0x24030000u | (u32p)port_ws_cone(856);      /* addiu $v1, $zero, N */
        INS(a + 12) = 0x00A30018u;                           /* mult $a1, $v1 */
        for (k = 4; k < 9; k++) INS(a + 4 * k) = 0;
        INS(a + 36) = 0x00001012u;                           /* mflo $v0 */
        n++;
    }
    port_printf("[port] widescreen: %d view cones of this version's MAIN.EXE changed\n", n);
}
void port_ws_ovl_loaded(void) { if (port_version && port_ws_pad) pending = 250; }
/* every vblank while an overlay may still be coming in.  What was changed no longer looks like what is searched for */
void port_ws_vblank(void) {
    if (!pending) return;
    pending--;
    const u32p tiles = 16 * ((port_ws_pad + 15) / 16);
    for (u32p a = 0x80106000u; a < 0x80150000u; a += 4) {
        u32p w = INS(a);
        if (w >> 26 == 9 && IMM(w) == 0x160) {
            /* f_DrawA00WrappedTilemapLayer and its copies: x0 = sx - 160 (176 in some, 16 added later), y0 = sy - 128 (144),
               ... x < x0 + 0x160 */
            u32p b, x = 0, y = 0;
            for (b = a - 92 * 4; b < a; b += 4) if (INS(b) >> 26 == 9) {
                u32p i = IMM(INS(b));
                if (i == 0xFF60 || i == 0xFF50) x++; else if (i == 0xFF80 || i == 0xFF70) y++;
            }
            if (!x || !y) continue;
            for (b = a - 92 * 4; b < a; b += 4) if (INS(b) >> 26 == 9 && (IMM(INS(b)) == 0xFF60 || IMM(INS(b)) == 0xFF50)) SET_IMM(b, IMM(INS(b)) - tiles);
            SET_IMM(a, 0x160 + 2 * tiles);
            port_printf("[port] frame %d: widescreen: the backdrop drawn at %08x widened\n", port_frame, a);
        } else if (SLTI(w) && IMM(w) == 0x358) {             /* f_TestEvilPigCaptureActorVisible: a quotient < 856 */
            for (u32p b = a - 48; b < a; b += 4) if ((INS(b) & 0xFC00FFFFu) == 0x1A) { SET_IMM(a, (u32p)port_ws_cone(856)); break; }
        }
    }
}
void port_ws_rw(void) { PORT_RW(pending); }
