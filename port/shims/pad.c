/* From Tombi-Decomp's port/shims/pad.c (MIT, same author).
 * libpad replacement.  The game's pad driver (PadInitDirect, the _pad* SIO state machine, ...) talks to the
 * controller port registers; port/tools/gen_port.py leaves those files out (GAME_SKIP) and this file provides
 * the Psy-Q API on top of host input.  Each vblank fills the receive buffers the game registered with
 * PadInitDirect exactly like the driver does: [0] = 0 (ok), [1] = 0x41 (digital pad), [2..3] = buttons,
 * active low.  The game reads them in readPadPort / updatePadInput.
 * With vibration on (port_rumble_pct) the pad says it is a DualShock (still with its analog mode off: the game asks for
 * PadInfoMode's extended id), and the motors the game sets (f_StartControllerVibration, f_UpdateControllerVibration)
 * go to the player's controller or phone through the viewer (runtime/window.c). */
#include "port_runtime.h"

typedef unsigned char u8; typedef unsigned short u16;
static u8 *buf[2];
static int started;
static const u8 *act_data;     /* PadSetAct: the game's two motor bytes, read every vblank as the driver does */
int port_rumble_pct = -1;      /* --rumble N: strength in percent, 0 = a pad without motors; default: 100 with --window, else 0 */
static int rumble_on(void) { extern int port_window; return port_rumble_pct < 0 ? port_window : port_rumble_pct > 0; }
/* the motors now, scaled: the small one (on / off on the console) | the big one (0..255) << 8 */
static int rumble_scaled(int v) { v = v * (port_rumble_pct < 0 ? 100 : port_rumble_pct) / 100; return v > 255 ? 255 : v; }
int port_pad_motors(void) {
    if (!act_data || !started || !rumble_on()) return 0;
    return (act_data[0] & 1 ? rumble_scaled(255) : 0) | rumble_scaled(act_data[1]) << 8;
}
u16 port_pad_buttons[2];       /* active high, PSX bit order: 0 Select,3 Start,4 Up,5 Right,6 Down,7 Left,
                                  8 L2,9 R2,10 L1,11 R1,12 Triangle,13 Circle,14 Cross,15 Square */
int port_turbo;                /* fast forward while held (bit 1 of the viewer's or a script's pad word): psyq.c, audio.c */
int port_autostart;
int port_demo_takeover;        /* --demo-takeover F (test hook, see port_pad_vblank) */            /* headless test input: tap Start (and Cross) every autostart frames */

/* --pad-script "FRAME:BUTTONS[:LEN[xCOUNT/PERIOD]],...": hold BUTTONS (names joined by '+': start select up down
   left right cross circle square triangle l1 r1 l2 r2, turbo = fast forward, rewind = go back in time, or a hex mask) from vblank FRAME for LEN vblanks (default
   4); with xCOUNT/PERIOD the press repeats COUNT times, every PERIOD vblanks. */
#define MAX_SCRIPT 64
static struct { int frame, len, count, period; u16 mask; } script[MAX_SCRIPT];
static int n_script;
void port_pad_script_reset(void) { n_script = 0; port_autostart = 0; }   /* before the command line is parsed again (--load) */
static const struct { const char *n; u16 m; } pad_names[] = {
    {"select", 0x0001}, {"start", 0x0008}, {"up", 0x0010}, {"right", 0x0020}, {"down", 0x0040}, {"left", 0x0080},
    {"l2", 0x0100}, {"r2", 0x0200}, {"l1", 0x0400}, {"r1", 0x0800}, {"triangle", 0x1000}, {"circle", 0x2000},
    {"cross", 0x4000}, {"square", 0x8000}, {"turbo", 0x0002}, {"rewind", 0x0004}, {0, 0}};
static int num(const char **p, int base) {
    int v = 0;
    for (;;) {
        char c = **p; int d;
        if (c >= '0' && c <= '9') d = c - '0';
        else if (base == 16 && (c | 32) >= 'a' && (c | 32) <= 'f') d = (c | 32) - 'a' + 10;
        else return v;
        v = v * base + d; (*p)++;
    }
}
void port_pad_script(const char *s) {
    while (*s && n_script < MAX_SCRIPT) {
        int f = num(&s, 10), len = 4; u16 m = 0;
        if (*s == ':') s++;
        while (*s && *s != ':' && *s != ',') {
            if (s[0] == '0' && s[1] == 'x') { s += 2; m |= num(&s, 16); }
            else {
                int k, hit = 0;
                for (k = 0; pad_names[k].n; k++) {
                    const char *a = pad_names[k].n, *b = s;
                    while (*a && *a == (*b | 32)) { a++; b++; }
                    if (!*a && (*b == '+' || *b == ':' || *b == ',' || !*b)) { m |= pad_names[k].m; s = b; hit = 1; break; }
                }
                if (!hit) port_fatal("--pad-script: unknown button at \"%s\"", s);
            }
            if (*s == '+') s++;
        }
        int count = 1, period = 0;
        if (*s == ':') { s++; len = num(&s, 10); }
        if (*s == 'x') { s++; count = num(&s, 10); if (*s == '/') { s++; period = num(&s, 10); } }
        if (*s && *s != ',') port_fatal("--pad-script: bad entry at \"%s\"", s);
        if (*s == ',') s++;
        script[n_script].frame = f; script[n_script].len = len; script[n_script].mask = m;
        script[n_script].count = count; script[n_script].period = period > 0 ? period : (len > 0 ? len : 1); n_script++;
    }
}

void port_pad_vblank(void) {
    if (n_script) {
        u16 m = 0;
        for (int i = 0; i < n_script; i++) {
            int d = port_frame - script[i].frame;
            if (d >= 0 && d / script[i].period < script[i].count && d % script[i].period < script[i].len) m |= script[i].mask;
        }
        port_pad_buttons[0] = m;
    }
    {   /* --window: the viewer's keyboard / game controller state (merged with a script, if any) */
        extern int port_window_poll_pad(u16 *out);
        u16 w;
        if (port_window_poll_pad(&w)) { if (n_script) port_pad_buttons[0] |= w; else port_pad_buttons[0] = w; }
    }
    if (((port_pad_buttons[0] >> 1) & 1) != port_turbo) {
        port_turbo ^= 1;
        port_printf("[port] frame %d: fast forward %s\n", port_frame, port_turbo ? "on" : "off");
    }
    { extern int port_rewind_held; port_rewind_held = (port_pad_buttons[0] >> 2) & 1; }      /* runtime/rewind.c */
    port_pad_buttons[0] &= ~6;
    if (port_autostart && port_frame % port_autostart < 4)
        port_pad_buttons[0] = (port_frame / port_autostart) & 1 ? 0x4000 : 0x0008;
    else if (port_autostart)
        port_pad_buttons[0] = 0;
    if (port_demo_takeover && port_frame >= port_demo_takeover && *(volatile u8 *)0x1F80019Au == 1) {
        /* --demo-takeover F: from vblank F on the attract demo's input replay (f_UpdateDemoInputPlayback: u16 pairs
           buttons, game frames at D_800BED88, count D_800BED8C) plays the pad script instead: the demo's own
           place and state (e.g. A00's net wall at frame 2550) with scripted input; the real pad reads idle */
        u16 *p = *(u16 **)PORT_VA(0x800BED88u);
        if (((unsigned)p & 0xFFE00000u) == 0x80000000u) { p[0] = port_pad_buttons[0]; p[1] = 1; *(u16 *)PORT_VA(0x800BED8Cu) = 1; }
        port_pad_buttons[0] = 0;
    }
    {   /* --debug-menu (runtime/debugmenu.c): input, live cheats; inert without the option */
        extern int port_debug_menu;
        extern void port_debug_pad(u16 *);
        if (port_debug_menu) port_debug_pad(&port_pad_buttons[0]);
    }
    if (!started) return;
    for (int i = 0; i < 2; i++) {
        if (!buf[i]) continue;
        if (i == 1) { buf[i][0] = 0xFF; continue; }         /* port 2: nothing connected */
        u16 b = (u16)~port_pad_buttons[i];
        buf[i][0] = 0; buf[i][1] = 0x41; buf[i][2] = b & 0xFF; buf[i][3] = b >> 8;
    }
}

void PadInitDirect(u8 *a, u8 *b) {
    if (port_verbose) port_printf("[port] PadInitDirect(%p, %p) frame %d\n", a, b, port_frame);
    buf[0] = a; buf[1] = b; if (a) a[0] = 0xFF; if (b) b[0] = 0xFF;
}
void PadStartCom(void) { if (port_verbose) port_printf("[port] PadStartCom frame %d\n", port_frame); started = 1; }
void PadStopCom(void) { if (port_verbose) port_printf("[port] PadStopCom frame %d\n", port_frame); started = 0; }
int PadChkVsync(void) { return 0; }
int PadGetState(int port) { return port == 0 ? 6 /* PadStateStable */ : 0 /* PadStateDiscon */; }
int PadInfoMode(int port, int term, int offs) {
    if (port_verbose > 1 && port == 0 && buf[0])
        port_printf("[pad] frame %d: game reads %04x\n", port_frame, (~(buf[0][2] | buf[0][3] << 8)) & 0xFFFF);
    if (term == 1) return 4;      /* InfoModeCurID: standard digital pad */
    if (term == 2 && port == 0 && rumble_on()) return 7;      /* InfoModeCurExID: a DualShock */
    return 0;                      /* no analog modes, no actuators */
}
int PadInfoAct(int port, int act, int term) { return 0; }
int PadInfoComb(int port, int a, int b) { return 0; }
int PadSetAct(int port, u8 *data, int len) {
    if (port_verbose) port_printf("[pad] frame %d: motors %d, %d\n", port_frame, data[0], data[1]);
    if (port == 0 && len >= 2) act_data = data;
    return 1;
}
int PadSetActAlign(int port, u8 *data) { return 1; }
int PadSetMainMode(int port, int offs, int lock) { return 1; }
int PadChkMtap(void) { return 0; }
void port_pad_rw(void) { PORT_RW(buf); PORT_RW(started); PORT_RW(act_data); }      /* runtime/rewind.c */
