/* Discs of another version of the game (docs/PORT.md 0.11): the addresses of its program.  The tables are made by
 * tools/port_vermap.py from the player's two discs: addresses only. */
#include "port_runtime.h"

typedef struct { u32p here, usa; } PortVerAddr;
#include "version_es.inc"

int port_version;
u32p port_va_packet_cell = 0x800BF544u, port_va_packets = 0x800BFE68u;
static const PortVerAddr *code_tab, *data_tab;
static int n_code, n_data;
#define CODE_LO 0x80010000u
#define CODE_HI 0x800B0000u
static unsigned char known[(CODE_HI - CODE_LO) / 32];      /* a bit per word: nearly every call goes to a routine that is not in the table */

void port_version_set(int v) {
    port_version = v;
    if (v != PORT_VERSION_ES) return;
    code_tab = es_code; n_code = sizeof es_code / sizeof es_code[0];
    data_tab = es_data; n_data = sizeof es_data / sizeof es_data[0];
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
