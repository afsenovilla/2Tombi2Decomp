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
/* ten instructions as one number: the port carries none of the disc's code, not even to look for it (tools/scan_game_data.py) */
static u32p ins_hash(u32p a) {
    u32p h = 0x811C9DC5u;
    for (int i = 0; i < 10; i++) h = (h ^ INS(a + 4 * i)) * 0x01000193u;
    return h;
}
/* f_TestActorVisibilityAndQueueForRender: `slti rt, rs, 8xx`; f_TestEffectVisibility: a distance x 856 made of shifts,
   here a multiplication */
void port_ws_patch_main(void) {
    int n = 0;
    if (!port_version || !port_ws_pad) return;
    u32p f = port_version_here(0x8007712Cu), a;
    for (a = f; a < f + 0x580; a += 4) if (SLTI(INS(a)) && IMM(INS(a)) >= 800 && IMM(INS(a)) < 900) { SET_IMM(a, (u32p)port_ws_cone((int)IMM(INS(a)))); n++; }
    f = port_version_here(0x8002B278u);
    for (a = f; a < f + 0x12C; a += 4) {
        if (ins_hash(a) != 0x5DDCD6A5u) continue;             /* a distance x 856 */
        INS(a) = 0x24030000u | (u32p)port_ws_cone(856);      /* addiu $v1, $zero, N */
        INS(a + 12) = 0x00A30018u;                           /* mult $a1, $v1 */
        for (int k = 4; k < 9; k++) INS(a + 4 * k) = 0;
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

/* The faces next to the camera.  The game's model drawers (f_DrawModelGt3Batch, f_DrawModelGt4Batch and the copies of
   every area) leave out a whole face when the GTE cannot project one of its corners: nearer than half the projection
   distance, or more than 1024 pixels away from the middle; and the GPU leaves out a triangle of more than 1023 x 511
   pixels.  In the 4:3 picture what is left of such a face is off
   screen; in the wider one it is a hole in the ground, in the lower corners.  So those faces are cut into smaller ones
   (same record, corners half way), until what the picture shows of them can be projected, and the drawer gets the
   pieces after its own list: gen_t2.py puts port_ws_near before its loop and port_ws_more in the loop's condition;
   mips_interp.c ws_near does it for the drawers it runs.  (A03's f_DrawTrolleyMeshQuads cuts its near faces itself.) */
#define CUT_MAX 2048                 /* pieces per list */
#define CUT_FRAME 4096               /* and per picture: the packet buffer has room for them */
#define CUT_DEPTH 5
typedef struct { short p[3]; unsigned char t[2], c[3]; float x, y, z; } Corner;
extern int port_gte_C[32];
void port_gte_op(unsigned long op);
void port_gte_mtc2(int reg, unsigned long v);
unsigned long port_gte_mfc2(int reg);
unsigned long port_gte_cfc2(int reg);
static u32p cut[CUT_MAX * 11];
static int cut_n, cut_frame, cut_total;
static u32p *cut_back;
static const u32p *cut_src;
static float cam_m[3][3], cam_t[3], cam_h, cam_x, cam_y;

static void cut_camera(void) {
    static const unsigned char reg[9] = { 0, 0, 1, 1, 2, 2, 3, 3, 4 };
    for (int i = 0; i < 9; i++) cam_m[i / 3][i % 3] = (float)(short)((u32p)port_gte_C[reg[i]] >> (i & 1 ? 16 : 0)) / 4096;
    for (int i = 0; i < 3; i++) cam_t[i] = (float)port_gte_C[5 + i];
    cam_x = (float)port_gte_C[24] / 65536; cam_y = (float)port_gte_C[25] / 65536; cam_h = (float)(port_gte_C[26] & 0xFFFF);
}
static void cut_view(Corner *c) {
    float v[3];
    for (int i = 0; i < 3; i++) v[i] = cam_m[i][0] * c->p[0] + cam_m[i][1] * c->p[1] + cam_m[i][2] * c->p[2] + cam_t[i];
    c->x = v[0]; c->y = v[1]; c->z = v[2];
}
/* 0: nothing of it in the picture; 1: the game's drawer takes it; 2: it is in the picture and the drawer leaves it out */
static int cut_test(const Corner *c, int k) {
    int l = 0, r = 0, t = 0, b = 0, near = 0, far = 0;
    const float x0 = -port_ws_pad - cam_x, x1 = 320 + port_ws_pad - cam_x, y0 = -cam_y, y1 = 240 - cam_y;
    for (int i = 0; i < k; i++) {
        const float x = c[i].x * cam_h, y = c[i].y * cam_h, z = c[i].z;
        near += z <= 0;
        l += x < x0 * z; r += x >= x1 * z; t += y < y0 * z; b += y >= y1 * z;
        far += z <= cam_h / 2 + 2 || x < (-1020 - cam_x) * z || x > (1020 - cam_x) * z || y < (-1020 - cam_y) * z || y > (1020 - cam_y) * z;
    }
    if (near == k || l == k || r == k || t == k || b == k) return 0;
    /* the drawer also wants one corner between the left and right edges and one between the top and the bottom */
    if (far || l + r == k || t + b == k) return 2;
    for (int j = 0; j < k - 2; j++) {
        float lo[2], hi[2];
        for (int i = j; i < j + 3; i++) {
            const float s[2] = { c[i].x * cam_h / c[i].z, c[i].y * cam_h / c[i].z };
            for (int a = 0; a < 2; a++) { if (i == j || s[a] < lo[a]) lo[a] = s[a]; if (i == j || s[a] > hi[a]) hi[a] = s[a]; }
        }
        if (hi[0] - lo[0] > 1020 || hi[1] - lo[1] > 508) return 2;
    }
    return 1;
}
/* is a whole face drawn as it is?  The drawer's own test, with the GTE's own rounding, then the GPU's.  A see-through quad
   with one triangle drawn stays so: its pieces would be drawn over it */
static int cut_drawn(const Corner *c, int k) {
    int x = 0, y = 0, big = 0;
    short px[4], py[4];
    for (int i = 0; i < k; i++) {
        port_gte_mtc2(0, (u32p)(unsigned short)c[i].p[0] | (u32p)(unsigned short)c[i].p[1] << 16);
        port_gte_mtc2(1, (u32p)(unsigned short)c[i].p[2]);
        port_gte_op(0x4A180001);                             /* RTPS */
        if ((u32p)port_gte_cfc2(31) >> 31) return 0;
        u32p s = (u32p)port_gte_mfc2(14);
        px[i] = (short)s; py[i] = (short)(s >> 16);
        x |= (unsigned short)(s + port_ws_pad) < 320 + 2 * port_ws_pad; y |= s >> 16 < 240;
    }
    for (int j = 0; j < k - 2; j++) {
        int x0 = 1024, x1 = -1024, y0 = 1024, y1 = -1024;
        for (int i = j; i < j + 3; i++) {
            x0 = px[i] < x0 ? px[i] : x0; x1 = px[i] > x1 ? px[i] : x1;
            y0 = py[i] < y0 ? py[i] : y0; y1 = py[i] > y1 ? py[i] : y1;
        }
        big += x1 - x0 > 1023 || y1 - y0 > 511;
    }
    return x && y && (!big || (big < k - 2 && cut_src[0] >> 25 & 1));
}
static void cut_emit(const Corner *c, int k) {
    if (cut_n >= CUT_MAX || cut_total >= CUT_FRAME) return;
    u32p *o = cut + cut_n++ * (k == 3 ? 9 : 11), col[4];
    cut_total++;
#define XY(i) ((u32p)(unsigned short)c[i].p[0] | (u32p)(unsigned short)c[i].p[1] << 16)
#define Z(i) ((u32p)(unsigned short)c[i].p[2])
#define UV(i) ((u32p)c[i].t[0] | (u32p)c[i].t[1] << 8)
    for (int i = 0; i < k; i++) {        /* four bits a channel, as the game's */
        col[i] = 0;
        for (int j = 0; j < 3; j++) { int v = (c[i].c[j] + 8) >> 4; col[i] |= (u32p)(v > 15 ? 15 : v) << (8 * j + 4); }
    }
    o[2] = (cut_src[2] & 0xFFFF0000u) | UV(0); o[3] = (cut_src[3] & 0xFFFF0000u) | UV(1);
    if (k == 3) {
        o[0] = (cut_src[0] & 0xFF000000u) | col[0]; o[1] = (cut_src[1] & 0xFF000000u) | col[1] | col[2] >> 4;
        o[4] = XY(0); o[5] = Z(0) | Z(1) << 16; o[6] = XY(1); o[7] = XY(2); o[8] = Z(2) | UV(2) << 16;
    } else {
        o[0] = (cut_src[0] & 0xFF000000u) | col[0] | col[1] >> 4; o[1] = (cut_src[1] & 0xFF000000u) | col[2] | col[3] >> 4;
        o[4] = UV(2) | UV(3) << 16;
        o[5] = XY(0); o[6] = Z(0) | Z(1) << 16; o[7] = XY(1); o[8] = XY(2); o[9] = Z(2) | Z(3) << 16; o[10] = XY(3);
    }
}
static Corner cut_half(const Corner *a, const Corner *b) {
    Corner r;
    for (int i = 0; i < 3; i++) { r.p[i] = (short)((a->p[i] + b->p[i]) >> 1); r.c[i] = (unsigned char)((a->c[i] + b->c[i]) >> 1); }
    for (int i = 0; i < 2; i++) r.t[i] = (unsigned char)((a->t[i] + b->t[i]) >> 1);
    cut_view(&r);
    return r;
}
static void cut_face(const Corner *c, int k, int depth) {
    int w = cut_test(c, k);
    if (w == 1) cut_emit(c, k);
    if (w != 2 || depth == CUT_DEPTH) return;
    Corner m01 = cut_half(&c[0], &c[1]), m02 = cut_half(&c[0], &c[2]), m12 = cut_half(&c[1], &c[2]);
    if (k == 3) {
        const Corner q[4][3] = { { c[0], m01, m02 }, { m01, c[1], m12 }, { m02, m12, c[2] }, { m12, m02, m01 } };
        for (int i = 0; i < 4; i++) cut_face(q[i], 3, depth + 1);
    } else {                             /* a quad is the triangles 012 and 123: its middle is on the side they share */
        Corner m13 = cut_half(&c[1], &c[3]), m23 = cut_half(&c[2], &c[3]);
        const Corner q[4][4] = { { c[0], m01, m02, m12 }, { m01, c[1], m12, m13 }, { m02, m12, c[2], m23 }, { m12, m13, m23, c[3] } };
        for (int i = 0; i < 4; i++) cut_face(q[i], 4, depth + 1);
    }
}
/* before a drawer's loop over n faces of kind corners at f */
void port_ws_near(const u32p *f, int n, int kind) {
    const int words = kind == 3 ? 9 : 11;
    cut_n = 0; cut_back = 0;
    if (!port_ws_pad || n <= 0) return;
    if (cut_frame != port_frame) { cut_frame = port_frame; cut_total = 0; }
    cut_camera();
    for (; n-- > 0; f += words) {
        static const unsigned char at[2][4] = { { 4, 6, 7 }, { 5, 7, 8, 10 } };
        Corner c[4];
        cut_src = f;
        for (int i = 0; i < kind; i++) {
            u32p xy = f[at[kind - 3][i]], z = f[at[kind - 3][0] + (i < 2 ? 1 : 4)] >> (i & 1 ? 16 : 0);
            c[i].p[0] = (short)xy; c[i].p[1] = (short)(xy >> 16); c[i].p[2] = (short)z;
            cut_view(&c[i]);
        }
        if (cut_test(c, kind) != 2 || cut_drawn(c, kind)) continue;
        /* seen from behind (the sign of NCLIP, which holds behind the camera too) */
        if (c[0].x * (c[1].y * c[2].z - c[1].z * c[2].y) - c[0].y * (c[1].x * c[2].z - c[1].z * c[2].x)
            + c[0].z * (c[1].x * c[2].y - c[1].y * c[2].x) <= 0) continue;
        for (int i = 0; i < kind; i++) {
            u32p uv = i == 0 ? f[2] : i == 1 ? f[3] : kind == 3 ? f[8] >> 16 : f[4] >> (i == 3 ? 16 : 0);
            u32p col = kind == 3 ? (i == 0 ? f[0] : i == 1 ? f[1] : f[1] << 4) : f[i >> 1] << (i & 1 ? 4 : 0);
            c[i].t[0] = (unsigned char)uv; c[i].t[1] = (unsigned char)(uv >> 8);
            for (int j = 0; j < 3; j++) c[i].c[j] = (unsigned char)(col >> (8 * j)) & 0xF0;
        }
        cut_face(c, kind, 0);
    }
}
/* the drawer's own list is done: 1 when it goes on with the pieces; then its pointer goes back to where the list ended */
int port_ws_more(u32p **f, int *n) {
    if (cut_back) { *f = cut_back; cut_back = 0; return 0; }
    if (!cut_n) return 0;
    cut_back = *f; *f = cut; *n = cut_n - 1; cut_n = 0;
    return 1;
}
/* the same for a drawer the interpreter runs: the pieces as a list (1: there are some) */
int port_ws_pieces(u32p **f, int *n) { *f = cut; *n = cut_n; cut_n = 0; return *n > 0; }
