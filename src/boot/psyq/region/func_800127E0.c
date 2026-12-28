// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
// Unidentified licensed-region boot module [0x80011A0C, 0x80012D2C): draws a message string (Krom2RawAdd kanji or the
// BIOS 8x15 font), built with the library compiler; written from the retail asm.
#include "psyq_all.h"
extern s32 D_800384A4;
s32 func_80012B08();
void func_80012954();
u32 Krom2RawAdd();
s32 strlen();

// Unidentified licensed-region boot module [0x80011A0C, 0x80012D2C): BIOS region byte check and a message screen
// (Krom2RawAdd / libgpu), built with the library compiler; not a known Psy-Q library (no signature covers it).

void func_800127E0(u8 *text, RECT *r, s32 color)
{
    s32 len;
    s32 x0;
    u8 *start;
    u8 *font;
    u32 w;

    len = strlen(text);
    start = text;
    x0 = r->x;
    for (; text < start + len; text++) {
        if (*text == '\n') {
            r->x = x0;
            r->y += 0x12;
            continue;
        }
        if (D_800384A4 == 0) {
            s32 c = *(volatile u8 *)text;
            text++;
            c = *text | (c << 8);
            func_80012954(r, Krom2RawAdd(c), color, 7);
            r->x += r->w + 1;
        } else if (*text == ' ') {
            r->x += 8;
        } else {
            { register s32 i __asm__("$2"); i = (*(volatile u8 *)text - 0x21) * 15; font = (u8 *)0xBFC7F8DE + i; }
            w = func_80012B08(font);
            r->w = w - (w >> 16) + 1;
            func_80012954(r, font, color, w);
            r->x += r->w + 2;
        }
    }
}
