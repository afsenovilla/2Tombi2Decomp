/* Discs of another version of the game (docs/PORT.md 0.11): the addresses of its program.  The tables are made by
 * tools/port_vermap.py from the player's two discs: addresses only. */
#include "port_runtime.h"

typedef struct { u32p here, usa; } PortVerAddr;
#include "version_es.inc"
#include "version_jpdemo.inc"

int port_version;
u32p port_va_packet_cell = 0x800BF544u, port_va_packets = 0x800BFE68u;
static const PortVerAddr *code_tab, *data_tab;
static int n_code, n_data;
#define CODE_LO 0x80010000u
#define CODE_HI 0x800B0000u
static unsigned char known[(CODE_HI - CODE_LO) / 32];      /* a bit per word: nearly every call goes to a routine that is not in the table */

void port_version_set(int v) {
    port_version = v;
    if (v == PORT_VERSION_ES) {
        code_tab = es_code; n_code = sizeof es_code / sizeof es_code[0];
        data_tab = es_data; n_data = sizeof es_data / sizeof es_data[0];
    } else if (v == PORT_VERSION_JPDEMO) {
        code_tab = jpdemo_code; n_code = sizeof jpdemo_code / sizeof jpdemo_code[0];
        data_tab = jpdemo_data; n_data = sizeof jpdemo_data / sizeof jpdemo_data[0];
    } else return;
    for (int i = 0; i < n_code; i++) { u32p k = (code_tab[i].here - CODE_LO) / 4; known[k / 8] |= 1 << (k & 7); }
    port_va_packet_cell = port_version_here(0x800BF544u);
    port_va_packets = port_version_here(0x800BFE68u);
}
u32p port_version_usa(u32p here) {
    u32p k = (here - CODE_LO) / 4;
    if (here < CODE_LO || here >= CODE_HI || !(known[k / 8] >> (k & 7) & 1)) return 0;
    int lo = 0, hi = n_code - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        if (code_tab[m].here == here) return code_tab[m].usa;
        if (code_tab[m].here < here) lo = m + 1; else hi = m - 1;
    }
    return 0;
}
u32p port_version_here(u32p usa) {
    for (int i = 0; i < n_data; i++) if (data_tab[i].usa == usa) return data_tab[i].here;
    for (int i = 0; i < n_code; i++) if (code_tab[i].usa == usa) return code_tab[i].here;
    port_fatal("no address for %08x in this version of the game (tools/port_vermap.py)", usa);
}

/* The demo's Krom2RawAdd2 (0x8007F2A8): a Shift-JIS character in the font of the console's BIOS, 16 x 15, one bit a
 * pixel, the left byte first.  Here from kanji_font.inc; both callers copy it before they ask for the next. */
static const struct { unsigned short code, row[15]; } kanji[] = {
#include "kanji_font.inc"
};
static unsigned char *kanji_glyph(unsigned int code) {
    static unsigned char out[30];
    int lo = 0, hi = sizeof kanji / sizeof kanji[0] - 1, m = 0;
    code &= 0xFFFF;
    while (lo <= hi) {
        m = (lo + hi) / 2;
        if (kanji[m].code == code) break;
        if (kanji[m].code < code) lo = m + 1; else hi = m - 1;
    }
    for (int y = 0; y < 15; y++) {
        unsigned short v = kanji[m].code == code ? kanji[m].row[y] : 0;
        out[2 * y] = v >> 8; out[2 * y + 1] = v & 0xFF;
    }
    return out;
}
void *port_version_own(u32p here) { return port_version == PORT_VERSION_JPDEMO && here == 0x8007F2A8u ? (void *)kanji_glyph : 0; }
