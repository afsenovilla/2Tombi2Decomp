/* tomba2-view: the SDL2 window of the port (copied from Tombi-Decomp's port/tools/view/tombi_view.c, MIT, same
 * author; 60 Hz NTSC frames, 320x240) (`tomba2 --window`).  A separate host-native (64-bit) process, because the
 * game binary is i386 and freestanding; see port/runtime/window.c for the protocol:
 *   stdin : frames "TBFR" u32 w, u32 h | motors << 16 (small | big << 8: the pad vibrates), w*h RGB24 bytes
 *   fd 3  : audio, s16le stereo 44100 Hz
 *   fd 4  : we write one u16 per frame: pad 1 buttons in PSX bit order, active high
 * Keyboard: arrows = d-pad, X = Cross, Z = Square, S = Triangle, D = Circle, Q/W = L1/R1, A/E = L2/R2,
 * Return = Start, Backspace or Right Shift = Select, F = toggle 2x/3x window scale, F1 = debug menu (with --debug-menu), F11 = fullscreen, F12 = screenshot
 * (tomba2_shot_NNN.bmp in the working directory: the launcher's folder), Escape = quit.
 * Tab held = fast forward (the bit PAD_TURBO of the pad word, shims/pad.c port_turbo).
 * A game controller (SDL_GameController) maps to the same buttons (R3 = fast forward; --pad-map changes it).  Can also be used alone on a recording:
 *   build/port/tomba2 --frames 1200 --pad-script 1000:start | build/port/tomba2-view   (no audio / pad pipes).
 * Options (tomba2 --viewer-arg X passes them through): --scale 1|2|3  --fullscreen  --stats (pipe / audio counters per second)
 *   --renderer direct3d|direct3d11|direct3d12|opengl|opengles2|software  (SDL's render driver; default: SDL's own
 *          choice, direct3d on Windows; `tomba2 --renderer X` passes it too)  --linear (smooth scaling; default nearest)
 *          --filter sharp|smooth|scanlines|aperture|tv (a picture tube's look, drawn over the scaled picture)
 *          --shader PRESET [--shader-params "NAME=VALUE;..."] (a RetroArch preset, with OpenGL: view_gl.inc)
 *          --shader-preview IN.png OUT.bmp WxH (one picture through --shader, no window: the launcher's previews)
 * At start the viewer prints its SDL version, video driver, render driver (and the others available), the display
 * mode and the texture format to stderr (the game's log, tomba2.log on Windows), so a report shows them.
 *   --dump DIR[:N]  (test) every Nth received frame as DIR/view_NNNNNN.ppm, to compare with the game's --dump-frames
 *   --keys up=Up,down=Down,left=Left,right=Right,cross=X,square=Z,triangle=S,circle=D,l1=Q,r1=W,l2=A,r2=E,
 *          start=Return,select=Backspace,turbo=Tab   (SDL key names, SDL_GetScancodeFromName; unnamed buttons keep the default)
 *   --pad-map cross=a,l2=lefttrigger+,up=dpup;lefty-,turbo=   the controller: SDL's names of its buttons, or an axis with
 *          + or - (past half way); `;` separates several, nothing = unused; unnamed buttons keep the default
 *   --pad-events   no window: prints what is pressed on the controllers, one `--pad-map` source per line (the launcher's
 *          Controls page asks for a button with it); ends after 30 s or when nobody reads
 * Windows: the audio and pad pipes cannot be fds 3 and 4; the game passes their handles as
 *   --audio-handle N --pad-handle N (runtime/sys_win32_i386.c), and stdin is read with ReadFile. */
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
typedef HANDLE pipe_t;
#define NO_PIPE NULL
static long rd(pipe_t h, void *buf, size_t n) { DWORD got = 0; if (!ReadFile(h, buf, (DWORD)n, &got, NULL)) return GetLastError() == ERROR_BROKEN_PIPE ? 0 : -1; return (long)got; }
static long wr(pipe_t h, const void *buf, size_t n) { DWORD put = 0; if (!WriteFile(h, buf, (DWORD)n, &put, NULL)) return -1; return (long)put; }
#else
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
typedef int pipe_t;
#define NO_PIPE (-1)
static long rd(pipe_t fd, void *buf, size_t n) { ssize_t r; do r = read(fd, buf, n); while (r < 0 && errno == EINTR); return (long)r; }
static long wr(pipe_t fd, const void *buf, size_t n) { ssize_t r = write(fd, buf, n); return r < 0 && errno == EAGAIN ? (long)n : (long)r; }
#endif

/* Every pipe read loops until the count is complete: ReadFile on an anonymous pipe (and read on a Linux pipe)
   returns as soon as any bytes are there, so a 245 KB frame arrives in pieces.  PORT_PIPE_CHUNK=N (test hook,
   both ends) caps every read at N bytes to exercise the loops. */
static size_t pipe_chunk;
static int read_all(pipe_t fd, void *buf, size_t n) {
    char *c = buf;
    while (n) {
        long r = rd(fd, c, pipe_chunk && n > pipe_chunk ? pipe_chunk : n);
        if (r <= 0) return -1;
        c += r; n -= r;
    }
    return 0;
}

static pipe_t audio_fd = NO_PIPE;
static SDL_AudioDeviceID dev;
/* Audio: the game produces samples on its own clock, 735 stereo frames per vblank (shims/audio.c), which is
   44.1 kHz only if the game paces exactly 60 vblanks a second; the device plays on its own crystal.  The pipe is
   drained unconditionally by a thread into a ring buffer (the game is never blocked on audio: a blocked write would
   stall a vblank); the SDL callback pulls from the ring through a linear resampler whose rate follows the ring's
   fill: the fill is held near AUDIO_TARGET by playing up to 2 % faster or slower (the user's Windows run paced
   59.4 vblanks/s, 1 % less audio than the device consumed: with a fixed rate the ring ran dry every few seconds,
   the music "stuttered").  An underrun (the game stalled) pads silence and re-primes to the target; more than
   AUDIO_HIGH queued (a stall of the player) skips ahead.  Underruns and skips are logged to stderr (tomba2.log
   under the launcher) with the time, so a player's log shows them. */
#define FRAME_BYTES (44100 * 4 / 60)
#define RING_BYTES (1 << 18)                 /* 1.5 s; a power of two, so the byte counters may wrap */
#define AUDIO_TARGET (6 * 735)               /* stereo frames queued: 100 ms */
#define AUDIO_HIGH (24 * 735)                /* 400 ms: skip back to the target */
static unsigned char ring[RING_BYTES];
static volatile unsigned ring_r, ring_w;      /* byte positions, modulo RING_BYTES; w - r = fill */
static SDL_mutex *ring_lock;
static unsigned audio_dropped, audio_padded;  /* bytes, for --stats */
static unsigned audio_underruns, audio_skips;
static unsigned long audio_in, audio_out;      /* bytes received, frames played (for --stats: the two clocks) */
static unsigned audio_gap_max, audio_fill_min = ~0u;   /* --stats: longest wait for the game's audio (ms), lowest fill */
static int ring_started;                      /* playing: set once AUDIO_TARGET is queued, cleared by an underrun */
static double rs_frac;                        /* resampler position past ring_r, in source frames (0..1) */
static double rs_fill = AUDIO_TARGET;         /* smoothed fill, in frames */
static double rs_integ;                       /* the controller's integral term (rate offset) */
static Uint32 audio_t0;
static void audio_log(const char *what, unsigned n, unsigned fill) {
    if (n <= 20 || n % 100 == 0)
        fprintf(stderr, "tomba2-view: audio %s #%u at %.1f s (queued %u ms)\n", what, n,
                (SDL_GetTicks() - audio_t0) / 1000.0, fill * 1000 / 44100);
}
static inline const Sint16 *ring_frame(unsigned i) { return (const Sint16 *)(ring + ((ring_r + i * 4) % RING_BYTES)); }
static void audio_cb(void *ud, Uint8 *out, int len) {
    (void)ud;
    Sint16 *o = (Sint16 *)out;
    int m = len / 4;
    SDL_LockMutex(ring_lock);
    unsigned fill = (ring_w - ring_r) / 4;
    if (ring_started && fill < audio_fill_min) audio_fill_min = fill;
    if (!ring_started) {
        if (fill < AUDIO_TARGET) { SDL_UnlockMutex(ring_lock); memset(out, 0, len); return; }   /* priming */
        ring_started = 1; rs_frac = 0; rs_fill = fill;
    }
    if (fill > AUDIO_HIGH) {   /* the player stalled (or the game ran ahead): back to the target */
        audio_skips++; audio_log("skip", audio_skips, fill);
        audio_dropped += (fill - AUDIO_TARGET) * 4; ring_r = (ring_w & ~3u) - AUDIO_TARGET * 4; fill = AUDIO_TARGET; rs_fill = fill;
    }
    rs_fill += (fill - rs_fill) * 0.05;   /* smoothed over ~20 callbacks (~230 ms at 512-frame buffers) */
    double e = (rs_fill - AUDIO_TARGET) / AUDIO_TARGET;
    /* proportional (1 % at a quarter of the target off) + integral (the steady clock difference, e.g. 59.4 against
       60 vblanks/s, without a standing offset of the fill); at most 2 % faster or slower */
    rs_integ += e * 0.0005;
    rs_integ = rs_integ > 0.02 ? 0.02 : rs_integ < -0.02 ? -0.02 : rs_integ;
    double err = e * 0.04 + rs_integ;
    double ratio = 1.0 + (err > 0.02 ? 0.02 : err < -0.02 ? -0.02 : err);   /* source frames per output frame */
    int i = 0;
    double pos = rs_frac;
    for (; i < m; i++) {
        unsigned k = (unsigned)pos;
        if (k + 1 >= fill) break;
        const Sint16 *a = ring_frame(k), *b = ring_frame(k + 1);
        double t = pos - k;
        o[2 * i] = (Sint16)(a[0] + (b[0] - a[0]) * t);
        o[2 * i + 1] = (Sint16)(a[1] + (b[1] - a[1]) * t);
        pos += ratio;
    }
    audio_out += (unsigned long)m;
    unsigned adv = (unsigned)pos;
    if (adv > fill) adv = fill;
    ring_r += adv * 4; rs_frac = pos - adv;
    if (i < m) {   /* underrun: the game did not deliver in time (a stalled vblank): silence, re-prime */
        ring_started = 0;
        audio_underruns++; audio_log("underrun", audio_underruns, fill);
        memset(o + 2 * i, 0, (size_t)(m - i) * 4); audio_padded += (m - i) * 4;
    }
    SDL_UnlockMutex(ring_lock);
}
static int audio_thread(void *arg) {
    (void)arg;
    unsigned char buf[FRAME_BYTES];
    for (;;) {
        Uint32 t = SDL_GetTicks();
        long r = rd(audio_fd, buf, pipe_chunk && pipe_chunk < sizeof buf ? pipe_chunk : sizeof buf);
        if (r <= 0) break;
        if (SDL_GetTicks() - t > audio_gap_max) audio_gap_max = SDL_GetTicks() - t;
        SDL_LockMutex(ring_lock);
        unsigned fill = ring_w - ring_r;
        if (fill + (unsigned)r > RING_BYTES) { audio_dropped += fill + (unsigned)r - RING_BYTES; ring_r = (ring_w + (unsigned)r - RING_BYTES + 3) & ~3u; }
        for (long i = 0; i < r; i++) ring[(ring_w + i) % RING_BYTES] = buf[i];
        ring_w += (unsigned)r; audio_in += (unsigned long)r;
        SDL_UnlockMutex(ring_lock);
    }
    return 0;
}

/* Video: a thread reads frames from the game and leaves the newest one in a mailbox; the main loop presents it.
   SDL_RenderPresent with vsync blocks for up to a display period (16.7 ms at 60 Hz), so a loop that reads a frame
   and then presents it paced the game by the display, not by its own 50 Hz schedule (and a 1 MB pipe only hides
   that for four frames).  The reader never waits for the presenter: a frame that is not presented in time is
   replaced by the next one (latest wins). */
static pipe_t video_fd;
static SDL_mutex *frame_lock;
static SDL_sem *frame_sem;
static unsigned char *mbox_rgb; static size_t mbox_cap; static int mbox_w, mbox_h, mbox_new, mbox_again, mbox_motors, video_eof;
static unsigned frames_in, frames_shown, frames_skipped;
static const char *dump_dir; static unsigned dump_every = 1;   /* --dump DIR[:N]: every Nth received frame as DIR/view_NNNNNN.ppm */
static void dump_frame(unsigned idx, const unsigned char *rgb, int w, int h) {
    char path[1024];
    snprintf(path, sizeof path, "%s/view_%06u.ppm", dump_dir, idx);
    FILE *f = fopen(path, "wb");
    if (!f) { fprintf(stderr, "tomba2-view: cannot write %s\n", path); return; }
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    fwrite(rgb, 1, (size_t)w * h * 3, f);
    fclose(f);
}
static int video_thread(void *arg) {
    (void)arg;
    unsigned char *rgb = NULL; size_t rgb_cap = 0;
    unsigned resyncs = 0;
    for (;;) {
        Uint32 hdr[3];
        if (read_all(video_fd, hdr, 12) < 0) break;
        if (hdr[0] != 0x52464254u) {   /* not at a frame boundary: slide byte by byte to the next "TBFR" */
            unsigned char b[12]; memcpy(b, hdr, 12);
            long skipped = 0; int eof = 0;
            while (!(b[0] == 'T' && b[1] == 'B' && b[2] == 'F' && b[3] == 'R')) {
                memmove(b, b + 1, 11);
                if (read_all(video_fd, b + 11, 1) < 0) { eof = 1; break; }
                skipped++;
            }
            if (eof) break;
            memcpy(hdr, b, 12);
            if (++resyncs <= 10) fprintf(stderr, "tomba2-view: frame stream out of step: %ld bytes skipped to the next header\n", skipped);
        }
        int motors = (int)(hdr[2] >> 16);
        hdr[2] &= 0xFFFF;
        if (hdr[1] == 0 && hdr[2] == 0) {      /* the last frame again (still a sample of the pad) */
            SDL_LockMutex(frame_lock);
            mbox_motors = motors; frames_in++;
            if (mbox_new) frames_skipped++; else mbox_again = 1;
            SDL_UnlockMutex(frame_lock);
            SDL_SemPost(frame_sem);
            continue;
        }
        if (hdr[1] == 0 || hdr[1] > 4096 || hdr[2] == 0 || hdr[2] > 2048) {
            fprintf(stderr, "tomba2-view: bad frame header %ux%u\n", hdr[1], hdr[2]); break;
        }
        int w = (int)hdr[1], h = (int)hdr[2];
        size_t n = (size_t)w * h * 3;
        if (n > rgb_cap) { rgb = realloc(rgb, n); rgb_cap = n; }
        if (read_all(video_fd, rgb, n) < 0) break;
        if (dump_dir && (frames_in + 1) % dump_every == 0) dump_frame(frames_in + 1, rgb, w, h);   /* numbered like the game: its first vblank is frame 1 */
        SDL_LockMutex(frame_lock);
        if (n > mbox_cap) { mbox_rgb = realloc(mbox_rgb, n); mbox_cap = n; }
        memcpy(mbox_rgb, rgb, n); mbox_w = w; mbox_h = h; mbox_motors = motors;
        if (mbox_new) frames_skipped++;
        mbox_new = 1; frames_in++;
        SDL_UnlockMutex(frame_lock);
        SDL_SemPost(frame_sem);
    }
    video_eof = 1;
    SDL_SemPost(frame_sem);
    return 0;
}

/* --filter: how the picture is brought to the window's size.  The picture tube looks are a mask of the window's own
   pixels multiplied over the scaled picture, after the picture was made brighter by what the mask takes away; plain SDL
   drawing, so it is the same with every render driver, on the PC and on Android. */
enum { F_NONE, F_SCANLINES, F_APERTURE, F_TV };
static int filter;
static int parse_filter(const char *s) {       /* returns: smooth scaling */
    filter = !strcmp(s, "scanlines") ? F_SCANLINES : !strcmp(s, "aperture") ? F_APERTURE : !strcmp(s, "tv") ? F_TV : F_NONE;
    return !strcmp(s, "smooth") || filter == F_TV;
}
static SDL_Texture *make_mask(SDL_Renderer *ren, int w, int h, double *mean) {
    SDL_Texture *t = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STATIC, w, h);
    Uint32 *p = malloc((size_t)w * h * 4);
    double sum = 0;
    if (!t || !p) { if (t) SDL_DestroyTexture(t); free(p); return NULL; }
    double lines = h / 240.0;                                  /* window pixels per line of the picture */
    int fine = lines >= 2 ? 1 : 0, col = lines >= 6 ? 2 : 1;   /* under two pixels a line there is no room for the gaps; the colour stripes' width */
    for (int y = 0; y < h; y++) {
        double at = (y + 0.5) / lines, d = (at - (int)at - 0.5) * 2;                  /* -1..1 across the line */
        double beam = fine ? 1 - (filter == F_TV ? 0.3 : filter == F_APERTURE ? 0.35 : 0.6) * d * d : 1;
        for (int x = 0; x < w; x++) {
            double c[3] = { beam, beam, beam };
            if (filter != F_SCANLINES) {
                int stripe = x / col % 3;
                double dark = filter == F_APERTURE ? 0.7 : 0.82;
                for (int k = 0; k < 3; k++) if (k != stripe) c[k] *= dark;
                if (filter == F_TV) {
                    int cell = x / (col * 3) & 1, slot = 4 * col;                      /* the slots' ends, every other column shifted */
                    if ((y + cell * slot / 2) % slot < col) for (int k = 0; k < 3; k++) c[k] *= 0.8;
                    double u = 2 * (x + 0.5) / w - 1, v = 2 * (y + 0.5) / h - 1, e = 1 - 0.22 * (u * u * u * u + v * v * v * v);   /* darker corners */
                    for (int k = 0; k < 3; k++) c[k] *= e;
                }
            }
            Uint32 o = 0;
            for (int k = 0; k < 3; k++) { sum += c[k]; o = o << 8 | (Uint32)(c[k] * 255 + 0.5); }
            p[(size_t)y * w + x] = o;
        }
    }
    *mean = sum / ((double)w * h * 3);
    SDL_UpdateTexture(t, NULL, p, w * 4);
    free(p);
    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_MOD);
    return t;
}
static SDL_Texture *mask;
static void draw_picture(SDL_Renderer *ren, SDL_Texture *tex, int base_w) {
    SDL_RenderCopy(ren, tex, NULL, NULL);
    if (!filter || !tex) return;
    static int mw, mh; static double mean;
    float sx, sy;
    SDL_RenderGetScale(ren, &sx, &sy);
    int w = (int)(base_w * sx + 0.5f), h = (int)(240 * sy + 0.5f);
    if (w < 1 || h < 1) return;
    if (!mask || w != mw || h != mh) {
        if (mask) SDL_DestroyTexture(mask);
        mask = make_mask(ren, w, h, &mean); mw = w; mh = h;
    }
    if (!mask) return;
    double more = 1 / mean - 1;                                /* the picture once more, added, for the light the mask takes */
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_ADD);
    SDL_SetTextureAlphaMod(tex, (Uint8)(more > 1 ? 255 : more * 255));
    SDL_RenderCopy(ren, tex, NULL, NULL);
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_NONE);
    SDL_SetTextureAlphaMod(tex, 255);
    SDL_RenderCopy(ren, mask, NULL, NULL);
}

enum { P_SELECT = 1, P_START = 8, P_UP = 0x10, P_RIGHT = 0x20, P_DOWN = 0x40, P_LEFT = 0x80, P_L2 = 0x100, P_R2 = 0x200,
       P_L1 = 0x400, P_R1 = 0x800, P_TRI = 0x1000, P_CIRCLE = 0x2000, P_CROSS = 0x4000, P_SQUARE = 0x8000,
       PAD_TURBO = 2, PAD_REWIND = 4 };   /* no PS1 buttons: fast forward, going back in time (with --rewind-mb), while held */

/* key map: two scancodes per button (the second is a fixed alternative) */
#define N_KEYS 16
static const char *const button_names[N_KEYS] = { "select", "start", "up", "right", "down", "left", "l2", "r2", "l1", "r1", "triangle", "circle", "cross", "square", "turbo", "rewind" };
static const Uint16 button_bits[N_KEYS] = { P_SELECT, P_START, P_UP, P_RIGHT, P_DOWN, P_LEFT, P_L2, P_R2, P_L1, P_R1, P_TRI, P_CIRCLE, P_CROSS, P_SQUARE, PAD_TURBO, PAD_REWIND };
static SDL_Scancode keymap[N_KEYS][2] = {
    { SDL_SCANCODE_BACKSPACE, SDL_SCANCODE_RSHIFT }, { SDL_SCANCODE_RETURN, SDL_SCANCODE_UNKNOWN },
    { SDL_SCANCODE_UP, SDL_SCANCODE_UNKNOWN }, { SDL_SCANCODE_RIGHT, SDL_SCANCODE_UNKNOWN },
    { SDL_SCANCODE_DOWN, SDL_SCANCODE_UNKNOWN }, { SDL_SCANCODE_LEFT, SDL_SCANCODE_UNKNOWN },
    { SDL_SCANCODE_A, SDL_SCANCODE_UNKNOWN }, { SDL_SCANCODE_E, SDL_SCANCODE_UNKNOWN },
    { SDL_SCANCODE_Q, SDL_SCANCODE_UNKNOWN }, { SDL_SCANCODE_W, SDL_SCANCODE_UNKNOWN },
    { SDL_SCANCODE_S, SDL_SCANCODE_UNKNOWN }, { SDL_SCANCODE_D, SDL_SCANCODE_UNKNOWN },
    { SDL_SCANCODE_X, SDL_SCANCODE_UNKNOWN }, { SDL_SCANCODE_Z, SDL_SCANCODE_UNKNOWN },
    { SDL_SCANCODE_TAB, SDL_SCANCODE_UNKNOWN }, { SDL_SCANCODE_C, SDL_SCANCODE_UNKNOWN },
};
static Uint16 key_mask(SDL_Scancode k) {
    Uint16 m = 0;
    if (k == SDL_SCANCODE_UNKNOWN) return 0;
    for (int i = 0; i < N_KEYS; i++) if (keymap[i][0] == k || keymap[i][1] == k) m |= button_bits[i];
    return m;
}
/* --keys up=Up,cross=X,...: SDL key names (SDL_GetScancodeFromName) */
static void parse_keys(const char *spec) {
    char buf[512]; strncpy(buf, spec, sizeof buf - 1); buf[sizeof buf - 1] = 0;
    for (char *tok = strtok(buf, ","); tok; tok = strtok(NULL, ",")) {
        char *eq = strchr(tok, '=');
        if (!eq) continue;
        *eq = 0;
        SDL_Scancode sc = SDL_GetScancodeFromName(eq + 1);
        if (sc == SDL_SCANCODE_UNKNOWN) { fprintf(stderr, "tomba2-view: unknown key '%s' for %s\n", eq + 1, tok); continue; }
        for (int i = 0; i < N_KEYS; i++) if (!strcmp(tok, button_names[i])) { keymap[i][0] = sc; keymap[i][1] = SDL_SCANCODE_UNKNOWN; }
    }
}
/* the controller: up to four sources per button, a controller button or an axis past half way */
typedef struct { signed char kind, id; } source_t;                 /* kind: 0 none, 1 button, 2 axis +, 3 axis - */
#define N_SOURCES 4
static source_t padmap[N_KEYS][N_SOURCES];
static const char default_pad[] = "select=back,start=start,up=dpup;lefty-,right=dpright;leftx+,down=dpdown;lefty+,left=dpleft;leftx-,"
    "l2=lefttrigger+,r2=righttrigger+,l1=leftshoulder,r1=rightshoulder,triangle=y,circle=b,cross=a,square=x,turbo=rightstick,rewind=leftstick";
static int parse_source(char *t, source_t *out) {
    size_t n = strlen(t);
    if (n && (t[n - 1] == '+' || t[n - 1] == '-')) {
        out->kind = t[n - 1] == '+' ? 2 : 3;
        t[n - 1] = 0;
        out->id = (signed char)SDL_GameControllerGetAxisFromString(t);
        return out->id != SDL_CONTROLLER_AXIS_INVALID;
    }
    out->kind = 1;
    out->id = (signed char)SDL_GameControllerGetButtonFromString(t);
    return out->id != SDL_CONTROLLER_BUTTON_INVALID;
}
static void parse_pad(const char *spec) {
    char name[16], src[32];
    while (*spec) {
        size_t n = strcspn(spec, "=,");
        int t = -1, k = 0;
        for (int i = 0; i < N_KEYS; i++) if (strlen(button_names[i]) == n && !strncmp(spec, button_names[i], n)) t = i;
        snprintf(name, sizeof name, "%.*s", (int)n, spec);
        if (t < 0) fprintf(stderr, "tomba2-view: --pad-map: no button '%s'\n", name);
        else memset(padmap[t], 0, sizeof padmap[t]);
        spec += n;
        while (*spec && *spec != ',') {
            spec++;                                                 /* '=' or ';' */
            n = strcspn(spec, ";,");
            snprintf(src, sizeof src, "%.*s", (int)n, spec);
            spec += n;
            if (t < 0 || !n || k == N_SOURCES) continue;
            if (parse_source(src, &padmap[t][k])) k++;
            else { padmap[t][k].kind = 0; fprintf(stderr, "tomba2-view: --pad-map: unknown source '%.*s' for %s\n", (int)n, spec - n, name); }
        }
        if (*spec) spec++;
    }
}
static Uint16 ctrl_mask(SDL_GameController *c) {                    /* what is held on it now */
    Uint16 m = 0;
    if (!c) return 0;
    for (int i = 0; i < N_KEYS; i++)
        for (int k = 0; k < N_SOURCES && padmap[i][k].kind; k++) {
            source_t s = padmap[i][k];
            int v = s.kind == 1 ? 0 : SDL_GameControllerGetAxis(c, (SDL_GameControllerAxis)s.id);
            if (s.kind == 1 ? SDL_GameControllerGetButton(c, (SDL_GameControllerButton)s.id) : s.kind == 2 ? v > 16000 : v < -16000) m |= button_bits[i];
        }
    return m;
}
static Uint16 ctrl_tap(int button) {                               /* a press, even one shorter than a frame */
    Uint16 m = 0;
    for (int i = 0; i < N_KEYS; i++) for (int k = 0; k < N_SOURCES; k++) if (padmap[i][k].kind == 1 && padmap[i][k].id == button) m |= button_bits[i];
    return m;
}

#ifndef __ANDROID__
/* --pad-events */
static int pad_events(void) {
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");    /* the launcher has the focus */
    SDL_SetHint(SDL_HINT_JOYSTICK_THREAD, "1");                     /* Windows: no window of ours pumps messages */
    if (SDL_Init(SDL_INIT_GAMECONTROLLER) < 0) { printf("error %s\n", SDL_GetError()); return 1; }
    signed char held[SDL_CONTROLLER_AXIS_MAX] = { 0 };
    int bad = 0;
    for (Uint32 t0 = SDL_GetTicks(); !bad && SDL_GetTicks() - t0 < 30000;) {
        SDL_Event e;
        if (!SDL_WaitEventTimeout(&e, 100)) continue;
        if (e.type == SDL_CONTROLLERDEVICEADDED) {
            SDL_GameController *c = SDL_GameControllerOpen(e.cdevice.which);
            const char *n = c ? SDL_GameControllerName(c) : NULL;
            printf("controller %s\n", n ? n : "?");
        } else if (e.type == SDL_CONTROLLERBUTTONDOWN) {
            const char *n = SDL_GameControllerGetStringForButton((SDL_GameControllerButton)e.cbutton.button);
            if (n) printf("source %s\n", n);
        } else if (e.type == SDL_CONTROLLERAXISMOTION && e.caxis.axis < SDL_CONTROLLER_AXIS_MAX) {
            int v = e.caxis.value, a = e.caxis.axis;
            if (v > -10000 && v < 10000) held[a] = 0;
            else if ((v > 20000 || v < -20000) && !held[a]) {
                held[a] = 1;
                printf("source %s%c\n", SDL_GameControllerGetStringForAxis((SDL_GameControllerAxis)a), v > 0 ? '+' : '-');
            }
        }
        bad = fflush(stdout) != 0;
    }
    SDL_Quit();
    return 0;
}
#endif

#include "view_gl.inc"

/* a window with an OpenGL context for the preset, or NULL (then the plain renderer draws, without it) */
static SDL_Window *gl_window(int w, int h, Uint32 flags, SDL_GLContext *ctx) {
#ifdef __ANDROID__
    int es = 1;
#else
    int es = getenv("PORT_GL_ES") != NULL;
#endif
    if (es) {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    }
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 0);
    SDL_Window *win = SDL_CreateWindow("Tomba! 2 (PC port)", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, flags | SDL_WINDOW_OPENGL);
    *ctx = win ? SDL_GL_CreateContext(win) : NULL;
    if (*ctx && gl_start(SDL_GL_GetProcAddress)) { SDL_GL_SetSwapInterval(1); return win; }
    fprintf(stderr, "tomba2-view: no OpenGL for the shader (%s): plain picture\n", SDL_GetError());
    if (*ctx) SDL_GL_DeleteContext(*ctx);
    if (win) SDL_DestroyWindow(win);
    *ctx = NULL;
    SDL_GL_ResetAttributes();
    return NULL;
}
#ifndef __ANDROID__
static int shader_preview(const char *in, const char *out, const char *size) {
    int w, h, W = 0, H = 0, ok = 0;
    SDL_GLContext ctx;
    sscanf(size, "%dx%d", &W, &H);
    if (W < 16 || H < 16 || W > 4096 || H > 4096 || SDL_Init(SDL_INIT_VIDEO) < 0) return 2;
    u8 *src = port_png_rgba(in, &w, &h), *dst = malloc((size_t)W * H * 4);
    if (!src || !dst || !gl_window(64, 64, SDL_WINDOW_HIDDEN, &ctx)) return 2;
    ok = gl_preview(src, w, h, dst, W, H);
    SDL_Surface *sf = SDL_CreateRGBSurfaceWithFormatFrom(dst, W, H, 32, W * 4, SDL_PIXELFORMAT_RGBA32);
    if (sf) sf = SDL_ConvertSurfaceFormat(sf, SDL_PIXELFORMAT_RGB24, 0);
    if (!sf || SDL_SaveBMP(sf, out) != 0) return 2;
    SDL_Quit();
    return ok ? 0 : 1;                                  /* 1: the preset did not load, the picture is the plain one */
}
#endif

/* TOMBA2_STILL=FILE: every 20 s the picture on the screen (width and height, then RGB) for the Android launcher's shader
   previews; not a dark one, and not the first ones, which are the title */
static void keep_still(const unsigned char *rgb, int w, int h) {
    static const char *path;
    static int n, kept;
    char tmp[1024];
    unsigned long long sum = 0;
    Uint32 head[2] = { (Uint32)w, (Uint32)h };
    if (!n++) path = getenv("TOMBA2_STILL");
    if (!path || n % (kept ? 1200 : 300)) return;
    for (size_t i = 0; i < (size_t)w * h * 3; i += 97) sum += rgb[i];
    sum = sum * 97 / ((size_t)w * h * 3);
    if (sum < 50 || sum > 200) return;                       /* a fade; the white logo movie */
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *f = fopen(tmp, "wb");
    if (!f) return;
    int ok = fwrite(head, 4, 2, f) == 2 && fwrite(rgb, 3, (size_t)w * h, f) == (size_t)w * h;
    if (fclose(f) == 0 && ok && !rename(tmp, path)) kept = 1;
}
static void shot(const unsigned char *rgb, int w, int h) {   /* F12: tomba2_shot_NNN.bmp */
    static int n;
    char path[64];
    for (; n < 1000; n++) {
        snprintf(path, sizeof path, "tomba2_shot_%03d.bmp", n);
        FILE *f = fopen(path, "rb");
        if (!f) break;
        fclose(f);
    }
    SDL_Surface *sf = SDL_CreateRGBSurfaceWithFormatFrom((void *)rgb, w, h, 24, w * 3, SDL_PIXELFORMAT_RGB24);
    if (sf && SDL_SaveBMP(sf, path) == 0) fprintf(stderr, "tomba2-view: screenshot %s\n", path);
    else fprintf(stderr, "tomba2-view: screenshot failed: %s\n", SDL_GetError());
    if (sf) SDL_FreeSurface(sf);
    n++;
}

#ifdef __ANDROID__
/* In the Android app (port/android) the viewer runs in the game's process, on SDL's thread: port_view_main with the ends of
 * the three pipes.  The controller and the touch controls come from the activity (view_pad); in the background the audio
 * stops and nothing is drawn (the game waits: port/wasm/host.c port_host_pause). */
static SDL_atomic_t app_pad, app_tapped;
void port_view_pad(int bits) { SDL_AtomicSet(&app_pad, bits); int o; do o = SDL_AtomicGet(&app_tapped); while (!SDL_AtomicCAS(&app_tapped, o, o | bits)); }
extern void port_host_pause(int on);
static int SDLCALL app_events(void *u, SDL_Event *e) {   /* called on the activity's thread, before SDL blocks this one */
    (void)u;
    if (e->type == SDL_APP_WILLENTERBACKGROUND) { port_host_pause(1); if (dev) SDL_PauseAudioDevice(dev, 1); return 0; }
    if (e->type == SDL_APP_DIDENTERFOREGROUND) { if (dev) SDL_PauseAudioDevice(dev, 0); port_host_pause(0); return 0; }
    return 1;
}
extern void port_app_rumble(int small, int big);          /* app_main.c: the activity vibrates the controller or the phone */
static void rumble(SDL_GameController *c, int small, int big) { (void)c; port_app_rumble(small, big); }
int port_view_main(int argc, char **argv, int video, int audio, int pad_fd) {
#else
/* 2 s at most, in case the game stops there; SDL's low frequency motor is the big one */
static void rumble(SDL_GameController *c, int small, int big) { if (c) SDL_GameControllerRumble(c, (Uint16)(big * 257), (Uint16)(small * 257), small || big ? 2000 : 0); }
int main(int argc, char **argv) {
#endif
    int scale = 2, fullscreen = 0, stats = 0, linear = 0, base_w = 320;
    const char *renderer = NULL;
    const char *preview[3] = { NULL, NULL, NULL };
#ifdef __ANDROID__
    video_fd = video; audio_fd = audio; fullscreen = 1;
#else
    pipe_t pad_fd = NO_PIPE;
#ifdef _WIN32
    video_fd = GetStdHandle(STD_INPUT_HANDLE);
#else
    video_fd = 0;
    pad_fd = fcntl(4, F_GETFD) >= 0 ? 4 : -1;
    audio_fd = fcntl(3, F_GETFD) >= 0 ? 3 : -1;
#endif
#endif
    parse_pad(default_pad);
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--scale") && i + 1 < argc) { scale = atoi(argv[++i]); if (scale < 1) scale = 1; if (scale > 6) scale = 6; }
        else if (!strcmp(argv[i], "--fullscreen")) fullscreen = 1;
        else if (!strcmp(argv[i], "--wide") && i + 1 < argc) base_w = 320 + 2 * atoi(argv[++i]);   /* the game's --widescreen */
        else if (!strcmp(argv[i], "--stats")) stats = 1;   /* every second: frames received / shown / skipped, audio fill, drops, pads */
        else if (!strcmp(argv[i], "--renderer") && i + 1 < argc) renderer = argv[++i];
        else if (!strcmp(argv[i], "--linear")) linear = 1;
        else if (!strcmp(argv[i], "--filter") && i + 1 < argc) { linear = parse_filter(argv[++i]); }
        else if (!strcmp(argv[i], "--shader") && i + 1 < argc) { port_shader_path = argv[++i]; if (!*port_shader_path) port_shader_path = NULL; }
        else if (!strcmp(argv[i], "--shader-params") && i + 1 < argc) shader_params(argv[++i]);
        else if (!strcmp(argv[i], "--shader-preview") && i + 3 < argc) { preview[0] = argv[++i]; preview[1] = argv[++i]; preview[2] = argv[++i]; }
        else if (!strcmp(argv[i], "--keys") && i + 1 < argc) parse_keys(argv[++i]);
        else if (!strcmp(argv[i], "--pad-map") && i + 1 < argc) parse_pad(argv[++i]);
#ifndef __ANDROID__
        else if (!strcmp(argv[i], "--pad-events")) return pad_events();
#endif
        else if (!strcmp(argv[i], "--dump") && i + 1 < argc) {   /* DIR[:N]: every Nth received frame as DIR/view_NNNNNN.ppm (test: compare with --dump-frames) */
            static char d[1024]; strncpy(d, argv[++i], sizeof d - 1);
            char *c = strrchr(d, ':'); if (c && c[1] >= '0' && c[1] <= '9') { dump_every = (unsigned)atoi(c + 1); *c = 0; }
            if (!dump_every) dump_every = 1;
            dump_dir = d;
        }
#ifdef _WIN32
        else if (!strcmp(argv[i], "--audio-handle") && i + 1 < argc) audio_fd = (HANDLE)(uintptr_t)strtoul(argv[++i], NULL, 10);
        else if (!strcmp(argv[i], "--pad-handle") && i + 1 < argc) pad_fd = (HANDLE)(uintptr_t)strtoul(argv[++i], NULL, 10);
#endif
        else fprintf(stderr, "tomba2-view: unknown option %s\n", argv[i]);
    }
#ifndef __ANDROID__
    if (preview[0]) return shader_preview(preview[0], preview[1], preview[2]);
#endif
    { const char *e = getenv("PORT_PIPE_CHUNK"); if (e) pipe_chunk = (size_t)atol(e); }
    if (renderer && *renderer) SDL_SetHint(SDL_HINT_RENDER_DRIVER, renderer);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, linear ? "1" : "0");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) < 0) {
        fprintf(stderr, "tomba2-view: SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
#ifdef __ANDROID__
    SDL_SetEventFilter(app_events, NULL);
#endif
    Uint32 win_flags = SDL_WINDOW_RESIZABLE | (fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
    SDL_GLContext gl = NULL;
    SDL_Window *win = port_shader_path ? gl_window(base_w * scale, 240 * scale, win_flags | SDL_WINDOW_ALLOW_HIGHDPI, &gl) : NULL;
    if (!win) win = SDL_CreateWindow("Tomba! 2 (PC port)", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, base_w * scale, 240 * scale, win_flags);
    if (!win) { fprintf(stderr, "tomba2-view: SDL_CreateWindow: %s\n", SDL_GetError()); return 1; }
    SDL_Renderer *ren = NULL;
    if (!gl) {
        ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
        if (!ren) ren = SDL_CreateRenderer(win, -1, 0);
        if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
        if (!ren && renderer) {   /* the asked driver failed: SDL's own choice */
            fprintf(stderr, "tomba2-view: render driver %s failed (%s); trying the default\n", renderer, SDL_GetError());
            SDL_SetHint(SDL_HINT_RENDER_DRIVER, "");
            ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
            if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
        }
        if (!ren) { fprintf(stderr, "tomba2-view: SDL_CreateRenderer: %s\n", SDL_GetError()); return 1; }
        /* the picture (4:3, or the --widescreen shape) keeps its shape in any window size (bars instead of stretching) */
        SDL_RenderSetLogicalSize(ren, base_w, 240);
        {   /* what this machine gave us, for tomba2.log */
            SDL_version v; SDL_GetVersion(&v);
            SDL_RendererInfo ri; SDL_GetRendererInfo(ren, &ri);
            char avail[256] = "";
            for (int i = 0; i < SDL_GetNumRenderDrivers(); i++) {
                SDL_RendererInfo di;
                if (SDL_GetRenderDriverInfo(i, &di) == 0 && strlen(avail) + strlen(di.name) + 2 < sizeof avail) {
                    if (avail[0]) strcat(avail, " ");
                    strcat(avail, di.name);
                }
            }
            SDL_DisplayMode dm; int have_dm = SDL_GetCurrentDisplayMode(SDL_GetWindowDisplayIndex(win), &dm) == 0;
            fprintf(stderr, "tomba2-view: SDL %d.%d.%d, video driver %s, renderer %s (%s%s; max texture %dx%d; available: %s)\n",
                    v.major, v.minor, v.patch, SDL_GetCurrentVideoDriver(), ri.name,
                    ri.flags & SDL_RENDERER_ACCELERATED ? "accelerated" : "software",
                    ri.flags & SDL_RENDERER_PRESENTVSYNC ? ", vsync" : "", ri.max_texture_width, ri.max_texture_height, avail);
            if (have_dm) fprintf(stderr, "tomba2-view: display %dx%d at %d Hz, %s; window %dx%d%s, scaling %s\n", dm.w, dm.h,
                                 dm.refresh_rate, SDL_GetPixelFormatName(dm.format), base_w * scale, 240 * scale,
                                 fullscreen ? " (fullscreen)" : "", linear ? "linear" : "nearest");
        }
    }
    SDL_Texture *tex = NULL; int tw = 0, th = 0;

    if (audio_fd != NO_PIPE) {
        SDL_AudioSpec want, have;
        memset(&want, 0, sizeof want);
        want.freq = 44100; want.format = AUDIO_S16LSB; want.channels = 2; want.samples = 512; want.callback = audio_cb;
        ring_lock = SDL_CreateMutex();
        audio_t0 = SDL_GetTicks();
        dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
        if (dev) SDL_PauseAudioDevice(dev, 0); else fprintf(stderr, "tomba2-view: no audio device: %s\n", SDL_GetError());
        SDL_CreateThread(audio_thread, "audio", NULL);   /* drains the pipe even without a device */
    }
    SDL_GameController *ctrl = NULL;
    for (int i = 0; i < SDL_NumJoysticks(); i++) if (SDL_IsGameController(i)) { ctrl = SDL_GameControllerOpen(i); break; }

    Uint16 keys = 0, tapped = 0;   /* tapped: pressed since the last sample, so a tap shorter than a frame is still sent once */
    frame_lock = SDL_CreateMutex(); frame_sem = SDL_CreateSemaphore(0);
    SDL_CreateThread(video_thread, "video", NULL);
    unsigned char *rgb = NULL; size_t rgb_cap = 0;
    int running = 1, motors_now = 0;
    Uint32 motors_t0 = 0;
    Uint32 stats_t0 = SDL_GetTicks(); unsigned stats_in = 0, stats_shown = 0, stats_skipped = 0;
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            switch (e.type) {
            case SDL_QUIT: running = 0; break;
            case SDL_KEYDOWN:
                if (e.key.keysym.scancode == SDL_SCANCODE_ESCAPE) running = 0;
                else if (e.key.keysym.scancode == SDL_SCANCODE_F && !e.key.repeat) {
                    scale = scale == 2 ? 3 : 2;
                    SDL_SetWindowSize(win, base_w * scale, 240 * scale);
                } else if (e.key.keysym.scancode == SDL_SCANCODE_F12 && !e.key.repeat) {
                    if (rgb && tw) shot(rgb, tw, th);
                } else if (e.key.keysym.scancode == SDL_SCANCODE_F1 && !e.key.repeat) {
                    tapped |= 0x0C01;   /* Select+L1+R1 for one sample: the --debug-menu toggle (inert without it) */
                } else if (e.key.keysym.scancode == SDL_SCANCODE_F11 && !e.key.repeat) {
                    fullscreen = !fullscreen;
                    SDL_SetWindowFullscreen(win, fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
                } else { keys |= key_mask(e.key.keysym.scancode); tapped |= key_mask(e.key.keysym.scancode); }
                break;
            case SDL_RENDER_DEVICE_RESET:
                tex = mask = NULL;
                if (gl) { gl = SDL_GL_GetCurrentContext(); gl_forget(); gl_frame_tex = 0; gl_frame_w = 0; if (gl) gl_start(SDL_GL_GetProcAddress); }
                break;      /* Direct3D, a new GL context: the textures are gone */
            case SDL_KEYUP: keys &= ~key_mask(e.key.keysym.scancode); break;
            case SDL_CONTROLLERBUTTONDOWN: tapped |= ctrl_tap(e.cbutton.button); break;
            case SDL_CONTROLLERDEVICEREMOVED:
                if (ctrl && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(ctrl)) == e.cdevice.which) { SDL_GameControllerClose(ctrl); ctrl = NULL; }
                break;
            case SDL_CONTROLLERDEVICEADDED: if (!ctrl) ctrl = SDL_GameControllerOpen(e.cdevice.which); break;
            }
        }
        if (!running) break;
        /* the newest frame from the reader thread (waits for one: at most one vblank) */
        if (SDL_SemWaitTimeout(frame_sem, 100) != 0 && !video_eof) continue;
        SDL_LockMutex(frame_lock);
        int w = mbox_w, h = mbox_h, fresh = mbox_new, again = mbox_again, motors = mbox_motors;
        mbox_again = 0;
        size_t n = (size_t)w * h * 3;
        if (fresh) { if (n > rgb_cap) { rgb = realloc(rgb, n); rgb_cap = n; } memcpy(rgb, mbox_rgb, n); mbox_new = 0; }
        SDL_UnlockMutex(frame_lock);
        if (!fresh && !(again && (gl ? gl_frame_w : tex != NULL))) { if (video_eof) break; continue; }
        frames_shown++;
        if (fresh) keep_still(rgb, w, h);
        if (motors != motors_now || (motors && SDL_GetTicks() - motors_t0 >= 1000)) {   /* told again before the 2 s run out */
            motors_now = motors; motors_t0 = SDL_GetTicks();
            rumble(ctrl, motors & 255, motors >> 8);
        }
        if (gl) {
            int W, H;
            if (tw != w || th != h) { tw = w; th = h; if (!fullscreen) SDL_SetWindowSize(win, base_w * scale, 240 * scale); }
            if (fresh) gl_upload(rgb, w, h, 0);
            SDL_GL_GetDrawableSize(win, &W, &H);
            if (W > 0 && H > 0) gl_draw(W, H, base_w, 240);
            SDL_GL_SwapWindow(win);
        } else {
        if (!tex || tw != w || th != h) {
            if (tex) SDL_DestroyTexture(tex);
            /* XRGB8888: the native format of the Direct3D / OpenGL / software renderers (RGB24 is converted by SDL on
               every upload, a path that differs between drivers); the frame is converted here */
            tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STREAMING, w, h);
            if (!tex) fprintf(stderr, "tomba2-view: SDL_CreateTexture %dx%d: %s\n", w, h, SDL_GetError());
            tw = w; th = h;
            /* keep the shape: 320x240 and 512x240 both fill the same window */
            if (!fullscreen) SDL_SetWindowSize(win, base_w * scale, 240 * scale);
        }
        if (fresh) {
            static Uint32 *x; static size_t xcap;
            if ((size_t)w * h > xcap) { x = realloc(x, (size_t)w * h * 4); xcap = (size_t)w * h; }
            for (int i = 0; i < w * h; i++) x[i] = (Uint32)rgb[i * 3] << 16 | (Uint32)rgb[i * 3 + 1] << 8 | rgb[i * 3 + 2];
            if (tex) SDL_UpdateTexture(tex, NULL, x, w * 4);
        }
        SDL_RenderClear(ren);
        draw_picture(ren, tex, base_w);
        SDL_RenderPresent(ren);
        }
        if (pad_fd != NO_PIPE) {
            Uint16 p = keys | ctrl_mask(ctrl) | tapped;
            tapped = 0;
#ifdef __ANDROID__
            p |= (Uint16)(SDL_AtomicGet(&app_pad) | SDL_AtomicSet(&app_tapped, 0));
#endif
            if (wr(pad_fd, &p, 2) != 2) break;
        }
        if (stats && SDL_GetTicks() - stats_t0 >= 1000) {
            unsigned fill = ring_w - ring_r;
            fprintf(stderr, "tomba2-view: %u frames in, %u shown, %u skipped; audio queued %u ms, dropped %u ms, padded %u ms, "
                    "%u underruns, %u skips; %lu frames in, %lu played; longest wait %u ms, lowest %u ms\n",
                    frames_in - stats_in, frames_shown - stats_shown, frames_skipped - stats_skipped,
                    fill / (44100 * 4 / 1000), audio_dropped / (44100 * 4 / 1000), audio_padded / (44100 * 4 / 1000),
                    audio_underruns, audio_skips, audio_in / 4, audio_out, audio_gap_max,
                    audio_fill_min == ~0u ? 0 : audio_fill_min * 1000 / 44100);
            audio_gap_max = 0; audio_fill_min = ~0u;
            stats_t0 = SDL_GetTicks(); stats_in = frames_in; stats_shown = frames_shown; stats_skipped = frames_skipped;
        }
    }
    if (audio_fd != NO_PIPE)
        fprintf(stderr, "tomba2-view: audio: %u underruns, %u skips, %u ms padded, %u ms dropped\n", audio_underruns,
                audio_skips, audio_padded / (44100 * 4 / 1000), audio_dropped / (44100 * 4 / 1000));
    SDL_Quit();
    return 0;
}
