/* BIN/CRD.BIN: the memory card screens (load and save). */
#include "common.h"
#include "game.h"
#include "actor.h"
#include "m2c.h"

typedef struct {
    u8 x0;
    u8 x1;
    u8 x2;
    u8 x3;
    s32 x4;
    void *x8;
    void *xC;
    u8 *x10;
    u8 *x14;
    s16 x18;
    s16 x1A;
    s32 x1C;
    s32 x20;
    s32 x24;
    s32 x28;
    s32 x2C;
    s32 x30;
    s32 x34;
    s32 x38;
    u8 x3C;
    u8 x3D;
    u8 x3E;
    u8 x3F;
    u8 x40;
    u8 x41;
    u8 x42;
    u8 x43;
    u8 x44;
    u8 x45;
    u8 x46;
    u8 x47;
    u8 x48[2];
    u8 x4A[2];
    u8 x4C[2];
    u8 x4E[2];
    u8 x50;
    u8 x51;
    u8 sel;
    u8 x53;
    s16 x54;
    s16 x56;
    s16 x58;
    u8 x5A;
    u8 x5B;
} CrdMenu;
extern CrdMenu D_800BF498;
/* The message-box refresh every menu step does: show message `id` (text msg) unless it is up already */
#define CRD_MSG(id, msg)                     \
    {                                        \
        CrdMenu *s;                          \
        s32 w, m;                            \
        w = id;                              \
        s = &D_800BF498;                     \
        m = -1;                              \
        if (s->x18 != w) {                   \
            strcpy(s->xC, msg);       \
            s->x18 = w;                      \
        }                                    \
        if (s->x1A != m) {                   \
            *s->x10 = 0;                     \
            s->x1A = m;                      \
        }                                    \
    }
/* The same for the second message line (x10 / x1A), clearing the first */
#define CRD_MSG2(id, msg)                    \
    {                                        \
        CrdMenu *s;                          \
        s32 w, m;                            \
        m = -1;                              \
        s = &D_800BF498;                     \
        w = id;                              \
        if (s->x18 != m) {                   \
            *(u8 *)s->xC = 0;                \
            s->x18 = m;                      \
        }                                    \
        if (s->x1A != w) {                   \
            strcpy(s->x10, msg);      \
            s->x1A = w;                      \
        }                                    \
    }
/* Which of the four card events (D_800BF498.x1C..x28) fired, 1..4, or 0 */
static inline u8 crd_card_event(void)
{
    if (TestEvent(D_800BF498.x1C) == 1) {
        return 1;
    }
    if (TestEvent(D_800BF498.x20) == 1) {
        return 2;
    }
    if (TestEvent(D_800BF498.x24) == 1) {
        return 3;
    }
    if (TestEvent(D_800BF498.x28) == 1) {
        return 4;
    }
    return 0;
}
/* crd_card_event, or 2 once the wait counter x43 runs out */
static inline u8 crd_card_event_wait(void)
{
    if (TestEvent(D_800BF498.x1C) == 1) {
        return 1;
    }
    if (TestEvent(D_800BF498.x20) == 1) {
        return 2;
    }
    if (TestEvent(D_800BF498.x24) == 1) {
        return 3;
    }
    if (TestEvent(D_800BF498.x28) == 1) {
        return 4;
    }
    if (++D_800BF498.x43 >= 0xFF) {
        return 2;
    }
    return 0;
}
typedef struct { s16 x; s16 y; u16 w; s16 h; } CrdRect;
/* One menu label: text at the right edge of the rect, then the rect widened to the text and filled (highlighted when
 * sel) */
static inline void crd_draw_label(u8 *str, CrdRect *r, s32 sel)
{
    s32 col, mode;
    if (sel) {
        col = 0;
        mode = 0x40;
    } else {
        col = 6;
        mode = 0x60;
    }
    f_DrawTallMenuText((s16)(r->x + r->w), r->y, col, str, 3);
    r->w *= 2;
    r->w += strlen(str) << 3;
    f_DrawUiFrame(r, mode, 0, 3);
}

extern u16 g_ButtonsHeld;

/* Asks the card in the current port for its state, one step a frame. */

/* Asks the card in the current port for its state, one step a frame. */

u8 f_PollMemoryCardPort(CrdMenu *a)
{
    s32 port = a->x3D << 4;
    s32 one = 1;
    u8 r;
    switch (a->x40) {
    case 0:
        _card_info(port);
        a->x40 = one;
        a->x43 = 0;
        a->x41 = 0xFF;
        break;
    case 1:
        r = crd_card_event_wait();
        if (r == 0) {
            break;
        }
        switch (r) {
        case 4:
            if (((u8 *)a + a->x3D)[0x4A] == 0) {
                a->x42 = 0;
                break;
            }
            TestEvent(D_800BF498.x2C);
            TestEvent(D_800BF498.x30);
            TestEvent(D_800BF498.x34);
            TestEvent(D_800BF498.x38);
            _card_clear(port);
            while (1) {
                if (TestEvent(D_800BF498.x2C) == 1) {
                    break;
                }
                if (TestEvent(D_800BF498.x30) == 1) {
                    break;
                }
                if (TestEvent(D_800BF498.x34) == 1) {
                    break;
                }
                if (TestEvent(D_800BF498.x38) == 1) {
                    break;
                }
            }
            a->x42 = 1;
            ((u8 *)a + a->x3D)[0x48] = 0;
            ((u8 *)a + a->x3D)[0x4E] = 0xFF;
            break;
        case 1:
            a->x42 = 0;
            break;
        case 2 ... 3:
            a->x42 = 0xFE;
            ((u8 *)a + a->x3D)[0x48] = 0;
            ((u8 *)a + a->x3D)[0x4E] = 0xFF;
            break;
        }
        a->x41 = a->x42;
        ((u8 *)a + a->x3D)[0x4A] = a->x41;
        a->x40 = 0;
        a->x3D = 1 - a->x3D;
        break;
    case 2:
        break;
    }
    return a->x41;
}

typedef struct { u8 *p[10]; } Tbl;
typedef struct { s32 w[8]; } Blk20;
typedef struct { s32 w[32]; } Blk80;
extern s32 D_8018A054[];
extern Tbl D_8018A02C;
extern u8 D_800BF4DF;
extern u32 D_800BF878;
extern s16 D_800BF8AA;
extern s16 D_800BF8A8;
extern Blk20 D_8018FEC4;
extern Blk80 D_8018FFE4;
extern Blk80 D_8018FF64;
extern Blk80 D_8018FEE4;
extern Blk80 D_80190164;
extern Blk80 D_801900E4;
extern Blk80 D_80190064;
static inline void PutNum(u8 *dst, s32 n, s32 w)
{
    u8 buf[32];
    Tbl tbl = D_8018A02C;
    u8 *p = buf;
    do {
        strcpy(p, tbl.p[n % 10]);
        p += 2;
        n /= 10;
    } while (n != 0);
    w *= 2;
    while (p - buf < w) {
        strcpy(p, tbl.p[0]);
        p += 2;
    }
    for (p -= 2; p >= buf; p -= 2) {
        *dst++ = p[0];
        *dst++ = p[1];
    }
}
void f_BuildSaveFileHeader(u8 *a)
{
    s32 i;
    u8 *p;
    u8 *q;
    memset(a, 0, 0x380);
    a[0] = 0x53;
    a[1] = 0x43;
    a[2] = 0x11;
    a[3] = 1;
    { s32 *d = (s32 *)(a + 4); __builtin_memcpy(d, D_8018A054, 0x3B); }
    PutNum(a + 0x14, D_800BF4DF + 1, 2);
    PutNum(a + 0x1C, D_800BF878 / 108000 % 1000, 3);
    PutNum(a + 0x24, D_800BF878 / 1800 % 60, 2);
    PutNum(a + 0x2A, D_800BF878 / 30 % 60, 2);
    PutNum(a + 0x30, D_800BF8AA, 3);
    PutNum(a + 0x38, D_800BF8A8, 3);
    i = 11;
    p = a + i;
    for (; i >= 0; i--, p--) {
        p[0x44] = 0;
    }
    *(s16 *)(a + 0x50) = 3;
    a[0x52] = 0x43;
    a[0x53] = 0x52;
    a[0x54] = 0x44;
    a[0x55] = 0x30;
    a[0x56] = 0;
    a[0x57] = 0;
    for (i = 3, q = a + i; i >= 0; i--, q--) {
        q[0x58] = 0;
    }
    *(s32 *)(a + 0x5C) = 0;
    *(Blk20 *)(a + 0x60) = D_8018FEC4;
    *(Blk80 *)(a + 0x180) = D_8018FFE4;
    *(Blk80 *)(a + 0x100) = D_8018FF64;
    *(Blk80 *)(a + 0x80) = D_8018FEE4;
    *(Blk80 *)(a + 0x300) = D_80190164;
    *(Blk80 *)(a + 0x280) = D_801900E4;
    *(Blk80 *)(a + 0x200) = D_80190064;
}

extern char D_8018A090[];
extern char D_8018A0A0[];
s32 f_WriteSaveFile(u8 *buf, s32 port, u8 *st)
{
    char name[0x20];
    s32 fd, i;
    u8 sum;
    u8 *p;
    u8 slot;
    port &= 0xFF;
    if (port == 0xFF || st[0] >= 0xF) {
        return 0;
    }
    slot = port << 4;
    sprintf(name, D_8018A090, slot, D_8018A0A0, st[0]);
    if (st[2] == 0) {
        fd = open(name, 0x10200);
        D_800BF498.x4 = fd;
        if (fd == -1) {
            goto fail;
        }
        close(fd);
        st[2] = 1;
        return 2;
    }
    buf[0x97E] = 3;
    p = buf + 0x380;
    sum = 0;
    for (i = 0; i < 0x5FF; i++) {
        sum ^= *p++;
    }
    buf[0x97F] = sum;
    D_800BF498.x4 = open(name, 0x8002);
    if (D_800BF498.x4 == -1) {
        goto fail;
    }
    TestEvent(D_800BF498.x1C);
    TestEvent(D_800BF498.x20);
    TestEvent(D_800BF498.x24);
    TestEvent(D_800BF498.x28);
    write(D_800BF498.x4, buf, 0x980);
    return 1;
fail:
    close(D_800BF498.x4);
    return 0;
}

/* Opens the save file of the selected slot and reads its 0x600 bytes of game data. */
void f_ReadSelectedSaveBlock(CrdMenu *a)
{
    char name[0x20];
    s32 ok;
    s32 i;
    u8 *dst;
    u8 *e;
    s32 k;
    char *n;
    ok = 0;
    if (a->x51++ < 7) {
        return;
    }
    e = a->x8;
    if (a->x46 != 0xFF) {
        k = a->x47 * 0x3C;
        sprintf(name, D_8018A090, a->x46 << 4, D_8018A0A0, (e + k)[4]);
        n = name;
        dst = a->x14;
        for (i = 0; i < 7; i++) {
            a->x4 = open(n, 0x8001);
            if (a->x4 != -1) {
                if (lseek(a->x4, 0x380, 0) != -1) {
                    TestEvent(D_800BF498.x1C);
                    TestEvent(D_800BF498.x20);
                    TestEvent(D_800BF498.x24);
                    TestEvent(D_800BF498.x28);
                    read(a->x4, dst, 0x600);
                    ok = 1;
                    goto done;
                }
                close(a->x4);
            }
        }
        ok = 0;
    }
done:
    if (ok == 0) {
        f_ResetMemoryCardStatusSlots(a, a->x46);
        a->x3E = 2;
        a->x3F = 0;
        a->x40 = 0;
        return;
    }
    a->x2 = 0;
    a->x3F = 3;
}

typedef struct { u8 b[0x5F4]; } CrdSaveBlk;
extern u8 D_1F8001FF;
extern u16 D_1F800278;
void f_FinishSaveFileLoad(CrdMenu *a)
{
    u8 *p, *b;
    s32 i;
    u8 sum;
    u8 port;
    s32 ff;
    a->x3E = crd_card_event();
    if (a->x3E == 0) {
        return;
    }
    close(a->x4);
    if (a->x3E == 1 && (p = a->x14)[0x5FE] == 3) {
        b = p;
        sum = 0;
        for (i = 0; i < 0x5FF; i++) {
            sum ^= *p++;
        }
        if (b[0x5FF] == sum) {
            D_1F8001FF = g_GameState.area;
            D_1F800278 = *(u16 *)((u8 *)&g_GameState + 0x5E6);
            *(CrdSaveBlk *)&g_GameState = *(CrdSaveBlk *)a->x14;
            a->x3F = 0;
            a->x40 = 0;
            return;
        }
    }
    ff = 0xFF;
    port = ff;
    if (a->x46 != ff) {
        port = a->x46 << 4;
    }
    if (a->x3E == 4 && port != ff) {
        TestEvent(D_800BF498.x2C);
        TestEvent(D_800BF498.x30);
        TestEvent(D_800BF498.x34);
        TestEvent(D_800BF498.x38);
        _card_clear(port);
        while (1) {
            if (TestEvent(D_800BF498.x2C) == 1) {
                break;
            }
            if (TestEvent(D_800BF498.x30) == 1) {
                break;
            }
            if (TestEvent(D_800BF498.x34) == 1) {
                break;
            }
            if (TestEvent(D_800BF498.x38) == 1) {
                break;
            }
        }
    } else {
        a->x5A = 0x32;
    }
    if (++a->x5A < 0x33) {
        a->x3E = 0;
        a->x51 = 0;
        a->x2 = 0;
        a->x3F = 2;
        return;
    }
    a->x3E = 2;
    a->x3F = 0;
    a->x40 = 0;
}

void f_StartSaveFileWrite(CrdMenu *a)
{
    u8 *e;
    if (a->x51++ < 7) {
        return;
    }
    e = a->x8;
    memset(a->x14, 0, 0x980);
    f_BuildSaveFileHeader(a->x14);
    g_GameState.pad1[0x17A] = 0;
    *(CrdSaveBlk *)(a->x14 + 0x380) = *(CrdSaveBlk *)&g_GameState;
    switch (f_WriteSaveFile(a->x14, a->x46, e + (a->x47 * 0x3C + 4))) {
    case 0:
        if (a->x46 == 0xFF || ++a->x5A >= 3) {
            f_ResetMemoryCardStatusSlots(a, a->x46);
            a->x3E = 2;
            a->x3F = 0;
            a->x40 = 0;
            break;
        }
        a->x51 = 0;
        a->x2 = 0;
        break;
    case 1:
        a->x2 = 0;
        a->x3F = 6;
        break;
    case 2:
        a->x5A = 0;
        a->x51 = 0;
        a->x2 = 0;
        break;
    }
}

/* Opens the save file of the selected slot and reads its 0x600 bytes of game data. */
void f_ReadSelectedSaveBlock2(CrdMenu *a)
{
    char name[0x20];
    s32 ok;
    s32 i;
    u8 *dst;
    u8 *e;
    s32 k;
    char *n;
    ok = 0;
    if (a->x51++ < 7) {
        return;
    }
    e = a->x8;
    if (a->x46 != 0xFF) {
        k = a->x47 * 0x3C;
        sprintf(name, D_8018A090, a->x46 << 4, D_8018A0A0, (e + k)[4]);
        n = name;
        dst = a->x14;
        for (i = 0; i < 7; i++) {
            a->x4 = open(n, 0x8001);
            if (a->x4 != -1) {
                if (lseek(a->x4, 0x380, 0) != -1) {
                    TestEvent(D_800BF498.x1C);
                    TestEvent(D_800BF498.x20);
                    TestEvent(D_800BF498.x24);
                    TestEvent(D_800BF498.x28);
                    read(a->x4, dst, 0x600);
                    ok = 1;
                    goto done;
                }
                close(a->x4);
            }
        }
        ok = 0;
    }
done:
    if (ok == 0) {
        f_ResetMemoryCardStatusSlots(a, a->x46);
        a->x3E = 2;
        a->x3F = 0;
        a->x40 = 0;
        return;
    }
    a->x2 = 0;
    a->x3F = 9;
}

void f_FinishSaveFileVerification(CrdMenu *a)
{
    char name[0x20];
    u8 *e, *p, *b;
    s32 i, k;
    u8 sum;
    u8 port;
    u8 t;
    a->x3E = crd_card_event();
    if (a->x3E == 0) {
        return;
    }
    e = a->x8;
    close(a->x4);
    if (a->x3E == 1 && (p = a->x14)[0x5FE] == 3) {
        b = p;
        sum = 0;
        for (i = 0; i < 0x5FF; i++) {
            sum ^= *p++;
        }
        if (b[0x5FF] == sum) {
            goto done;
        }
    }
    port = 0xFF;
    if (a->x46 != 0xFF) {
        port = a->x46 << 4;
    }
    if (port == 0xFF) {
        a->x3E = 2;
        goto done;
    }
    t = a->x5B;
    if ((t & 0xF) == a->x3E) {
        a->x5B = t + 0x10;
    } else {
        a->x5B = a->x3E;
    }
    if (a->x3E == 4) {
        TestEvent(D_800BF498.x2C);
        TestEvent(D_800BF498.x30);
        TestEvent(D_800BF498.x34);
        TestEvent(D_800BF498.x38);
        _card_clear(port);
        while (1) {
            if (TestEvent(D_800BF498.x2C) == 1) {
                break;
            }
            if (TestEvent(D_800BF498.x30) == 1) {
                break;
            }
            if (TestEvent(D_800BF498.x34) == 1) {
                break;
            }
            if (TestEvent(D_800BF498.x38) == 1) {
                break;
            }
        }
        a->x5B &= 0xF;
    }
    if (port == 0xFF) {
        goto two;
    }
    if ((a->x5B & 0xF0) < 0x20) {
        goto small;
    }
    k = a->x47 * 0x3C;
    sprintf(name, D_8018A090, port, D_8018A0A0, (e + k)[4]);
    erase(name);
two:
    a->x3E = 2;
    goto done;
small:
    a->x3E = 0;
    a->x51 = 0;
    a->x2 = 0;
    a->x3F = 5;
    return;
done:
    a->x3F = 0;
    a->x40 = 0;
}

typedef struct { s32 w[15]; } CrdEntry;
typedef struct {
    u8 idx;
    u8 used;
    u8 x2;
    char path[0x21];
    s16 x24;
    u8 pad26[0xE];
    u32 x34;
    u32 x38;
} CrdEnt;
extern CrdEntry D_800BED90[][15];
extern char D_8018A0B0[];
extern char D_8018A0BC[];
typedef struct {
    char name[20];
    s32 attr;
    s32 size;
    void *next;
    s32 head;
    char system[4];
} CrdDir;
/* Lists the 15 blocks of a memory card in D_800BED90[port]: this game's saves with their header, then the free
 * blocks. The card's own directory is read with firstfile / nextfile. */
void f_ReadMemoryCardDirectory(CrdMenu *a)
{
    char path[0x20];
    u8 hdr[0x80];
    CrdEnt ent[15];
    CrdDir dir;
    u8 port = a->x46 << 4;
    s32 i;
    s32 j;
    s32 fd;
    s32 ok;
    s32 n;
    s32 total;
    u8 free;
    u8 *e;
    u8 *tbl;
    char *pp;
    char *nm;
    u8 *h;
    CrdEnt *pe;

    switch (a->x2) {
    case 0:
        /* Empty both lists. */
        for (i = 0; i < 15; i++) {
            tbl = (u8 *)&D_800BED90[a->x46][i];
            memset(tbl, 0, 0x3C);
            tbl = (u8 *)ent;
            e = tbl + i * 0x3C;
            memset(e, 0, 0x3C);
            e[0] = i;
            e[1] = 0;
        }
        total = 0;
        ((u8 *)a + a->x46)[0x4E] = 0;
        sprintf(path, D_8018A0B0, port);
        n = 0xF;
        if (firstfile(path, &dir) != 0) {
            nm = (char *)&dir;
            do {
                /* One of ours: read its header, seven tries at most. */
                if (strncmp(D_8018A0A0, nm, 0xF) == 0) {
                    ((u8 *)a + a->x46)[0x4E]++;
                    sprintf(path, D_8018A0BC, port, nm);
                    pp = path;
                    for (i = 0; i < 7; i++) {
                        fd = open(pp, 1);
                        if (fd != -1) {
                            if (lseek(fd, 0x380, 0) != -1) {
                                if (read(fd, hdr, 0x80) != -1) {
                                    close(fd);
                                    ok = 1;
                                    goto done;
                                }
                            }
                            close(fd);
                        }
                    }
                    ok = 0;
                done:
                    /* Unreadable: result 2. */
                    if (ok == 0) {
                        f_ResetMemoryCardStatusSlots(a, a->x46);
                        a->x3E = 2;
                        a->x3F = 0;
                        a->x40 = 0;
                        a->x2 = 0;
                        a->x1 = 0;
                        return;
                    }
                    h = hdr;
                    /* The last two characters of the name are the number of the save. */
                    if (nm[n] == '0') {
                        e = tbl + atoi(&nm[n + 1]) * 0x3C;
                    } else {
                        e = tbl + atoi(&nm[n]) * 0x3C;
                    }
                    /* Copy what the list shows from the header. */
                    e[1] = 1;
                    e[2] = 1;
                    strcpy(e + 3, path);
                    S16_AT(e, 0x24) = U16_AT(h, 0x2E);
                    e[0x21] = h[0x11];
                    e[0x22] = h[0];
                    e[0x23] = h[1];
                    e[0x27] = h[0x13];
                    for (i = 0; i < 8; i++) {
                        (e + i)[0x28] = (h + i)[0x14];
                    }
                    S16_AT(e, 0x30) = U16_AT(h, 0x3A);
                    S16_AT(e, 0x32) = U16_AT(h, 0x38);
                    S32_AT(e, 0x34) = S32_AT(h, 8);
                    S32_AT(e, 0x38) = S32_AT(h, 4);
                }
                total += dir.size;
            } while (nextfile(&dir) != 0);
        }
        /* Every block nobody uses is offered as an empty save. */
        free = 0xF - total / 0x2000;
        for (i = 0, pe = ent; i < free; pe++) {
            if (pe->used == 0) {
                i++;
                pe->used = 1;
                pe->x2 = 0;
            }
        }
        ((u8 *)a + a->x46)[0x4E] += free;
        /* Pack the used entries together. */
        e = (u8 *)D_800BED90[a->x46];
        for (i = 0; i < 15; i++) {
            if (ent[i].used == 1) {
                *(CrdEnt *)e = ent[i];
                e += 0x3C;
            }
        }
        a->x2++;
        break;
    case 1: /* ask for the card again, to see that it was not changed meanwhile */
        _card_info(port);
        a->x43 = 0;
        a->x2++;
        break;
    case 2: /* 0 still waiting, 1 fine */
        a->x3E = crd_card_event_wait();
        if (a->x3E == 0) {
            break;
        }
        if (a->x3E != 1) {
            f_ResetMemoryCardStatusSlots(a, a->x46);
            a->x3E = 2;
        }
        a->x3F = 0;
        a->x40 = 0;
        a->x2 = 0;
        a->x1 = 0;
        break;
    }
}

extern s32 D_800A2928;
/* Checks the card in the current port and reads its state: _card_info, _card_clear for a new card, then
 * _card_load. The result goes in +0x3E. */
void f_CheckMemoryCard(u8 *a)
{
    u8 port = a[0x46] << 4;
    s32 one = 1;
    u8 r;

    switch (a[2]) {
    case 0: /* ask */
        _card_info(port);
        a[0x43] = 0;
        (a + a[0x46])[0x4C] = 0;
        a[2]++;
        break;
    case 1: /* answer */
        if ((a[0x3E] = crd_card_event_wait()) == 0) {
            break;
        }
        switch (a[0x3E]) {
        case 1: /* the same card as before: done */
            if ((a + a[0x46])[0x4E] != 0xFF) {
                break;
            }
        case 4: /* a new card: clear its "changed" flag */
            TestEvent(D_800BF498.x2C);
            TestEvent(D_800BF498.x30);
            TestEvent(D_800BF498.x34);
            TestEvent(D_800BF498.x38);
            _card_clear(port);
            while (1) {
                if (TestEvent(D_800BF498.x2C) == 1) {
                    break;
                }
                if (TestEvent(D_800BF498.x30) == 1) {
                    break;
                }
                if (TestEvent(D_800BF498.x34) == 1) {
                    break;
                }
                if (TestEvent(D_800BF498.x38) == 1) {
                    break;
                }
            }
            if (a[0x3E] != 1) {
                (a + a[0x46])[0x48] = 0;
            }
            (a + a[0x46])[0x4E] = 0xFF;
            a[0x3E] = 0;
            a[2]++;
            return;
        case 2: /* read error: message, and start again */
            a[0x3F] = 0;
            a[0x40] = 0;
            CRD_MSG(0x35, D_800A2928);
            a[0x50] = 0x1E;
            a[0x44] = 0;
            a[0x4B] = 0xFC;
            a[0x4A] = 0xFC;
            (a + a[0x46])[0x48] = 0;
            (a + a[0x46])[0x4E] = 0xFF;
            a[0x46] = 0xFF;
            a[0x47] = 0;
            a[0x52] = 0;
            S16_AT(a, 0x54) = 0;
            S16_AT(a, 0x56) = 0;
            a[3] = 0;
            a[2] = 0;
            a[1] = 0;
            a[0] = 0xF;
            return;
        default:
            f_ResetMemoryCardStatusSlots(a, a[0x46]);
            a[0x3E] = 2;
            break;
        }
        a[0x3F] = 0;
        a[0x40] = 0;
        break;
    case 2: /* read its directory */
        TestEvent(D_800BF498.x1C);
        TestEvent(D_800BF498.x20);
        TestEvent(D_800BF498.x24);
        TestEvent(D_800BF498.x28);
        _card_load(port);
        a[0x43] = 0;
        a[2]++;
        break;
    case 3: /* answer */
        if ((a[0x3E] = crd_card_event_wait()) == 0) {
            break;
        }
        switch (a[0x3E]) {
        case 4: /* not formatted? ask once more before believing it */
            if ((a + a[0x46])[0x4C] == 0) {
                a[0x3E] = 0;
                _card_info(port);
                a[0x43] = 0;
                (a + a[0x46])[0x4C]++;
                a[2] = 1;
                return;
            }
            break;
        case 2: /* read error */
            CRD_MSG(0x35, D_800A2928);
            a[0x50] = 0x1E;
            a[0x44] = 0;
            a[0x4B] = 0xFC;
            a[0x4A] = 0xFC;
            (a + a[0x46])[0x48] = 0;
            (a + a[0x46])[0x4E] = 0xFF;
            a[0x46] = 0xFF;
            a[0x47] = 0;
            a[0x52] = 0;
            S16_AT(a, 0x54) = 0;
            S16_AT(a, 0x56) = 0;
            a[3] = 0;
            a[2] = 0;
            a[1] = 0;
            a[0] = 0xF;
            break;
        case 3: /* no card */
            (a + a[0x46])[0x4A] = 0xFC;
            break;
        }
        a[0x3F] = 0;
        a[0x40] = 0;
        break;
    }
}

typedef struct {
    u8 b0;
    u8 b1;
    s16 h2;
    s32 pad;
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} Prim_C4B4;
typedef struct {
    s16 v[10];
} Pos_C4B4;
extern Pos_C4B4 D_8018A0C8;
extern s32 D_80017334[];
extern s32 g_FileTable;
static inline void DrawIconB_C4B4(s16 x, s16 y, s16 id, s32 kind)
{
    Prim_C4B4 pr;
    s32 *e;
    s32 idx;

    /* the three parameters are written in the original (a branch that is dead for kind 5) */
    if (kind == 0) {
        x = 0;
        y = 0;
        id = 0;
    }
    if (id & 0x8000) {
        pr.b0 = 0x20;
    } else {
        pr.b0 = 0;
    }
    idx = id & 0xFFF;
    pr.b1 = kind;
    pr.h2 = 0;
    pr.h = 0;
    pr.w = 0;
    pr.x = x;
    pr.y = y;
    f_DrawPackedUiSpriteFrame(&pr.x, D_80017334[idx], g_FileTable, &pr);
}
static inline void DrawIcon_C4B4(s16 id, s16 x, s16 y, s32 mode)
{
    if (mode == 1) {
        id |= 0x8000;
    }
    DrawIconB_C4B4(x, y, id, 5);
}
void f_DrawSaveFileProgressIcons(u8 *a0, s32 mode, s32 x, s32 y)
{
    s16 ids[8];
    Pos_C4B4 pos = D_8018A0C8;
    s32 n;
    s32 i;

    n = 0;
    if (a0[0x21] & 8) {
        ids[n++] = 0xD1;
    }
    if (a0[0x21] & 2) {
        ids[n++] = 0x39;
    }
    if (a0[0x21] & 1) {
        ids[n++] = 0x3A;
    }
    if (a0[0x21] & 4) {
        ids[n++] = 0x3B;
    }
    if (*(u16 *)(a0 + 0x24) & 0x200) {
        ids[n++] = 0xD0;
    }
    if (*(s32 *)(a0 + 0x20) & 0x3000) {
        ids[n++] = 0x115;
    }
    if (n == 0) {
        DrawIcon_C4B4(0x38, x + 0xF8, y + 0x10, mode);
    } else {
        for (i = n - 1; i >= 0; i--) {
            DrawIcon_C4B4(ids[i], pos.v[i * 2] + x, pos.v[i * 2 + 1] + y, mode);
        }
    }
}

typedef struct {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} Rect_C790;
extern char D_801003B8[];
extern char D_8018A0DC[];
extern char D_8018A0E4[];
extern char D_8018A0F4[];
extern char D_8018A0FC[];
extern char D_8018A104[];
extern char D_8018A10C[];
extern char D_8018A110[];
char *f_GetWarpSectionDisplayName();
void f_DrawSaveFileEntry(s32 x, s32 y, s32 mode, u8 *e)
{
    Rect_C790 r;
    s32 col;
    s32 c2;
    s16 cnt;
    s32 i;
    u32 t;
    u32 h;
    s32 y8;

    col = 0;
    c2 = 0;
    if (mode == 1) {
        col = 6;
    }
    sprintf(D_801003B8, D_8018A0DC, e[0] + 1);
    c2 = col;
    f_DrawTallMenuText((s16)(x + 4), (s16)(y + 0xA), c2, D_801003B8, 5);
    if (e[2] == 1) {
        t = *(u32 *)(e + 0x34);
        h = t / 108000;
        sprintf(D_801003B8, D_8018A0E4, h % 1000, t / 1800 - h * 60, t / 30 - (t / 1800) * 60);
        f_DrawTallMenuText((s16)(x + 0x18), (s16)(y + 2), c2, D_801003B8, 5);
        sprintf(D_801003B8, D_8018A0F4, *(s32 *)(e + 0x38));
        f_DrawSmallMenuText((s16)(x + 0x18), (s16)(y + 0x14), c2, D_801003B8, 5);
        f_DrawSmallMenuText((s16)(x + 0xB0), (s16)y, c2, D_8018A0FC, 5);
        sprintf(D_801003B8, D_8018A104, (u16)(*(u16 *)(e + 0x30) % 1000U), (u16)(*(u16 *)(e + 0x32) % 1000U));
        y8 = y + 8;
        f_DrawSmallMenuText((s16)(x + 0xB0), (s16)y8, c2, D_801003B8, 5);
        f_DrawSaveFileProgressIcons(e, mode, x, y);
        if (e[0x27] != 0) {
            DrawIcon_C4B4(0xDB, x + 0x70, y8, mode);
            cnt = 0;
            sprintf(D_801003B8, D_8018A10C, e[0x27]);
            f_DrawTallMenuText((s16)(x + 0x7C), (s16)(y + 2), col, D_801003B8, 5);
            for (i = 0; i < 8; i++) {
                if ((e + i)[0x28] & 0x80) {
                    cnt++;
                }
            }
            if (cnt != 0) {
                DrawIcon_C4B4(0x13D, x + 0x94, y + 8, mode);
                sprintf(D_801003B8, D_8018A10C, cnt);
                f_DrawTallMenuText((s16)(x + 0xA0), (s16)(y + 2), col, D_801003B8, 5);
            }
        }
        f_DrawSmallMenuText((s16)(x + 0x78), (s16)(y + 0x10), col, f_GetWarpSectionDisplayName(e[0x22], e[0x23]), 5);
    } else {
        f_DrawTallMenuText((s16)(x + 0x78), (s16)(y + 0xA), c2, D_8018A110, 5);
    }
    r.x = x;
    r.y = y;
    r.w = 0x108;
    r.h = 0x20;
    f_DrawUiFrame(&r, mode == 1 ? 0x60 : 0x40, 0, 5);
}

extern u8 *D_800A2854[];
void f_DrawMemoryCardSlotChoice(u8 *a)
{
    s16 ids[2] = { 0x2E, 0x2F };
    CrdRect r;
    s32 i, col, mode;
    u8 *str;
    if (*(u8 *)D_800BF498.xC != 0) {
        return;
    }
    r.h = 0x10;
    r.w = 0;
    r.y = 0x64;
    for (i = 0; i < 2; i++) {
        if ((a + i)[0x4A] >= 3) {
            continue;
        }
        str = D_800A2854[ids[i]];
        r.x = 0x50 - strlen(str) * 4;
        if (i != 0) {
            r.x += 0xA0;
        }
        r.y = 0x64;
        r.w = 0;
        if (a[0x44] == i + 1) {
            col = 0;
            mode = 0x40;
        } else {
            col = 6;
            mode = 0x60;
        }
        f_DrawTallMenuText((s16)(r.x + r.w), r.y, col, str, 3);
        r.w *= 2;
        r.w += strlen(str) << 3;
        f_DrawUiFrame(&r, mode, 0, 3);
    }
}

typedef struct { s16 x, y, w, h; } Rect_CE40;
typedef struct { u8 b0; u8 b1; s16 h2; s32 pad; s16 x, y, w, h; } Prim_CE40;
typedef struct { u8 pad[0x52]; u8 sel; u8 x53; s16 x54; s16 x56; s16 x58; } CrdMenu_CE40;
extern u32 *g_UiPrimitiveCursor;
extern u32 *g_RenderOrderingTables;
extern u8 D_1F800135;
extern CrdMenu_CE40 D_800BF498_CrdMenu;
extern s32 D_800174AC[];
extern s32 D_800174B0[];
/* Draws the list of saves, three at a time, and scrolls it. +0x47 is the chosen one, +0x56 the scroll position
 * while it moves, +0x54 where it moves to and +0x58 its speed, 8 at most. */
void f_DrawSaveSlotList(u8 *a)
{
    Rect_CE40 r;
    Prim_CE40 pr;
    Prim_CE40 *pp;
    u32 *p;
    u32 *ot;
    s16 *m;
    s32 n;
    u8 *e;
    s16 x;
    u8 *d;
    u8 sel;
    s32 t;
    Prim_CE40 *pp_f;

    /* Packets are drawn last to first: this one gives the whole screen back. */
    r.w = 0x140;
    r.h = 0xF0;
    p = g_UiPrimitiveCursor;
    r.x = 0;
    g_UiPrimitiveCursor = p + 3;
    r.y = D_1F800135 << 8;
    SetDrawArea(p, &r);
    ot = g_RenderOrderingTables;
    *p = ot[5] | 0x02000000;
    ot[5] = (u32)p;
    m = *(s16 **)(a + 8);
    __asm__ volatile("");
    /* Moving: stop on arrival, or go on if the button is still held. */
    if (*(s16 *)(a + 0x56) != 0) {
        ++*(s16 *)(a + 0x58);
        if (*(s16 *)(a + 0x58) >= 9) {
            *(s16 *)(a + 0x58) = 8;
        }
        if (*(s16 *)(a + 0x56) < *(s16 *)(a + 0x54)) {
            *(s16 *)(a + 0x56) += *(u16 *)(a + 0x58);
            if (*(s16 *)(a + 0x56) >= *(s16 *)(a + 0x54)) {
                a[0x47]--;
                if ((g_ButtonsHeld & PAD_UP) && a[0x47] != 0) {
                    f_PlaySoundEffect(0x15, 0, 0);
                    D_800BF498_CrdMenu.sel = a[0x47] - 1;
                    D_800BF498_CrdMenu.x56 = 0x20;
                    D_800BF498_CrdMenu.x54 = 0x50;
                } else {
                    goto zero;
                }
            }
        } else {
            *(s16 *)(a + 0x56) -= *(u16 *)(a + 0x58);
            if (*(s16 *)(a + 0x54) >= *(s16 *)(a + 0x56)) {
                a[0x47]++;
                if ((g_ButtonsHeld & PAD_DOWN) && a[0x47] < m[0] - 1) {
                    f_PlaySoundEffect(0x15, 0, 0);
                    D_800BF498_CrdMenu.sel = a[0x47];
                    D_800BF498_CrdMenu.x56 = 0x50;
                    D_800BF498_CrdMenu.x54 = 0x20;
                } else {
                zero:
                    *(s16 *)(a + 0x54) = 0;
                    *(s16 *)(a + 0x56) = 0;
                }
            }
        }
    }
    /* Four boxes while moving, three when still. */
    if (*(s16 *)(a + 0x56) != 0) {
        n = m[0] - a[0x52];
        e = (u8 *)m + (a[0x52] * 0x3C + 4);
        x = *(s16 *)(a + 0x56);
        if (n >= 4) {
            n = 4;
        }
    } else {
        n = m[0] - a[0x47];
        e = (u8 *)m + (a[0x47] * 0x3C + 4);
        x = 0x50;
        if (n >= 3) {
            n = 3;
        }
    }
    /* Boxes are 48 lines apart; the chosen one is lit. */
    while (--n != -1) {
        sel = 1;
        if (*(s16 *)(a + 0x56) == 0) {
            sel = e != (u8 *)m + (a[0x47] * 0x3C + 4);
        }
        f_DrawSaveFileEntry(0x20, x, sel, e);
        e += 0x3C;
        x += 0x30;
    }
    /* And this one keeps the list inside its window. */
    r.x = 0x18;
    r.w = 0x118;
    r.h = 0x8D;
    p = g_UiPrimitiveCursor;
    g_UiPrimitiveCursor = p + 3;
    r.y = (D_1F800135 << 8) + 0x4B;
    SetDrawArea(p, &r);
    ot = g_RenderOrderingTables;
    *p = ot[5] | 0x02000000;
    ot[5] = (u32)p;
    /* Arrows when there is more above or below. */
    if (a[0x47] != 0) {
        pr.b1 = 5;
        pp = &pr;
        pr.b0 = 0;
        pr.h2 = 0;
        pr.h = 0;
        pr.w = 0;
        pp->x = 0xE;
        pp->y = 0x62;
        f_DrawPackedUiSpriteFrame(&pr.x, D_800174AC[0], g_FileTable, pp);
    }
    if (m[0] - a[0x47] >= 2) {
        pr.b1 = 5;
        pp_f = &pr;
        pr.b0 = 0;
        pr.h2 = 0;
        pr.h = 0;
        pr.w = 0;
        pp_f->x = 0xE;
        pp_f->y = 0xC2;
        f_DrawPackedUiSpriteFrame(&pr.x, D_800174B0[0], g_FileTable, pp_f);
    }
}

extern u8 D_8018A114[];
static inline void crd_measure(u8 *s, s32 *w, s32 *n)
{
    s32 c = 0;
    *n = 1;
    *w = 0;
    while (*s != 0) {
        if (*s == '\n') {
            if (*w < c) {
                *w = c;
            }
            c = 0;
            (*n)++;
        } else {
            c++;
        }
        s++;
    }
    if (*w < c) {
        *w = c;
    }
}
void f_DrawMemoryCardMessage(CrdMenu *unused)
{
    CrdRect r;
    s32 w, n, y;
    u8 *s;
    if (*D_800BF498.x10 != 0) {
        f_DrawTallMenuText(0x64, 8, 0, D_800BF498.x10, 4);
        f_DrawUiFrame(D_8018A114, 0x40, 0, 4);
    }
    s = D_800BF498.xC;
    if (*s != 0) {
        crd_measure(s, &w, &n);
        r.x = 0xA0 - w * 4;
        r.w = w * 8;
        r.h = n * 16;
        switch (D_800BF498.x18) {
        case 0x39:
        case 0x3A:
        case 0x40:
            y = 0x8C;
            y -= n * 8;
            r.y = y;
            break;
        default:
            r.y = 0x52;
            break;
        }
        f_DrawTallMenuText(r.x, r.y, 0, D_800BF498.xC, 4);
        f_DrawUiFrame(&r, 0x40, 0, 4);
    }
}

typedef struct {
    u32 w[4];
} Tile_D418;
typedef struct {
    u32 w[3];
} Mode_D418;
extern u8 *D_800A3A4C[];
extern s16 D_8018A124[];
extern u8 D_8018A11C[];
static inline void DrawTile_D418(s16 x, s16 y, s32 id, s16 flag, u8 kind)
{
    Prim_C4B4 pr;

    if (flag) {
        pr.b0 = 0x20;
    } else {
        pr.b0 = 0;
    }
    pr.b1 = kind;
    pr.h2 = 0;
    pr.h = 0;
    pr.w = 0;
    pr.x = x;
    pr.y = y;
    id = D_80017334[id];
    f_DrawPackedUiSpriteFrame(&pr.x, id, g_FileTable, &pr);
}
void f_DrawMemoryCardMenuTitle(u8 *a)
{
    s16 id;
    s32 row;
    s16 id2;
    s16 sel;
    s32 col;
    s32 x;
    s32 y;
    u8 *p;
    u32 *q;
    u32 *ot;
    u32 *ot_f;

    { register s32 k __asm__("$3") = 0x34;
    Prim_C4B4 pr;
    if (a[0x3C] & 1) {
        k = 0x35;
    }
    { register s32 r __asm__("$5") = k; __asm__("" : "+r"(r)); pr.b0 = 0; __asm__ volatile("");
    { s16 *px = &pr.x; __asm__("" : "+r"(px));
    pr.b1 = 5;
    pr.x = 0x30;
    pr.y = 0x18;
    { register s32 t __asm__("$2"); u8 *tb = (u8 *)D_80017334; __asm__ volatile(""); t = r << 2;
    pr.h2 = 0;
    pr.h = 0;
    pr.w = 0;
    f_DrawPackedUiSpriteFrame(px, *(s32 *)(tb + t), g_FileTable, &pr); } } } }
    f_DrawUiFrame(D_8018A11C, 0x40, 0, 5);
    f_DrawPauseMenuButtonIcon(0x4000, 0x14, 0x3C, 5);
    f_DrawPauseMenuButtonIcon(0x8000, 0x60, 0x3C, 5);
    f_DrawPauseMenuButtonIcon(0x2000, 0xAC, 0x3C, 5);
    f_DrawPauseMenuButtonIcon(0x1000, 0xF8, 0x3C, 5);
    f_DrawSmallMenuText(0x1C, 0x38, 0x12, D_800A2854[0x2A], 5);
    f_DrawSmallMenuText(0x68, 0x38, 0x12, D_800A3A4C[6], 5);
    f_DrawSmallMenuText(0xB4, 0x38, 0x12, D_800A2854[0x29], 5);
    if (a[0] == 1) {
        f_DrawSmallMenuText(0x100, 0x38, 0x12, D_800A2854[0x2B], 5);
    } else {
        f_DrawSmallMenuText(0x100, 0x38, 0x12, D_800A3A4C[6], 5);
    }
    p = (u8 *)(*(Tile_D418 **)&g_UiPrimitiveCursor)++;
    p[3] = 3;
    *(u32 *)(p + 4) = 0x10101;
    p[7] = 0x62;
    *(s16 *)(p + 8) = D_8018A124[0];
    *(s16 *)(p + 0xA) = D_8018A124[1];
    *(s16 *)(p + 0xC) = D_8018A124[2];
    *(s16 *)(p + 0xE) = D_8018A124[3];
    do {
        ot = g_RenderOrderingTables;
        *(u32 *)p = ot[5] | 0x03000000;
        ot[5] = (u32)p;
    } while (0);
    q = (u32 *)(*(Mode_D418 **)&g_UiPrimitiveCursor)++;
    SetDrawMode(q, 0, 0, 0, 0);
    ot_f = g_RenderOrderingTables;
    *q = ot_f[5] | 0x02000000;
    ot_f[5] = (u32)q;
    id2 = 0xEE;
    if (a[0x3C] & 1) {
        id2 = 0xEF;
    }
    sel = 0;
    for (row = 0; row < 5; row++) {
        for (col = 0; col < 7; col++) {
            DrawTile_D418(col * 0x30 + 0x18, row * 0x30 + 0x18, id2, sel, 6);
        }
    }
}

typedef struct { s16 n; s16 pad; CrdEntry e[15]; } CrdList;
extern u8 *D_800A2930;
extern u8 *D_800A2934_u8Ptr;
extern u8 *D_800A294C;
extern u8 *D_800A2950_u8Ptr;
void f_CollectMenuSaveFiles(u8 *a)
{
    CrdList *list = *(CrdList **)(a + 8);
    s32 i;
    s32 n;
    CrdEntry *e;

    list->n = 0;
    for (i = 0; i < 15; i++) {
        memset(&list->e[i], 0, 0x3C);
    }
    e = D_800BED90[a[0x46]];
    if (!(a[0x3C] & 1)) {
        for (i = 0; i < (a + a[0x46])[0x4E]; i++, e++) {
            if ((*(s32 *)e & 0xFFFF00) == 0x10100) {
                list->e[list->n] = *e;
                list->n++;
            }
        }
        if (list->n != 0) {
            CRD_MSG2(0x3F, D_800A2950_u8Ptr);
            n = 0xA;
        } else {
            CRD_MSG(0x3E, D_800A294C);
            a[3] = 1;
            n = 0xE;
        }
    } else {
        for (i = 0; i < (a + a[0x46])[0x4E]; i++, e++) {
            if (((u8 *)e)[1] == 1) {
                list->e[list->n] = *e;
                list->n++;
            }
        }
        if (list->n != 0) {
            CRD_MSG2(0x38, D_800A2934_u8Ptr);
            n = 6;
        } else {
            CRD_MSG(0x37, D_800A2930);
            a[3] = 1;
            n = 0xE;
        }
    }
    a[0] = n;
    a[2] = 0;
    a[1] = 0;
    a[0x47] = 0;
    for (i = 0; i < list->n; i++) {
        if ((a + a[0x46])[0x48] == ((u8 *)&list->e[i])[0]) {
            a[0x47] = i;
            break;
        }
    }
}

void f_ScrollSaveFileList(u8 *a)
{
    s16 *n = *(s16 **)(a + 8);
    if (D_800BF498.x56 != 0) {
        return;
    }
    if ((g_ButtonsHeld & PAD_UP) && a[0x47] != 0) {
        f_PlaySoundEffect(0x15, 0, 0);
        D_800BF498.sel = a[0x47] - 1;
        D_800BF498.x56 = 0x20;
        D_800BF498.x54 = 0x50;
        D_800BF498.x58 = 0;
    }
    if (D_800BF498.x56 == 0 && (g_ButtonsHeld & PAD_DOWN) && a[0x47] < *n - 1) {
        f_PlaySoundEffect(0x15, 0, 0);
        D_800BF498.sel = a[0x47];
        D_800BF498.x56 = 0x50;
        D_800BF498.x54 = 0x20;
        D_800BF498.x58 = 0;
    }
}

extern u16 g_ButtonsPressedThisFrame;
extern u8 *g_CurrentCooperativeWorker_s8Array;
void f_WaitForMemoryCardCheck(u8 *a)
{
    u16 k;

    switch (a[1]) {
    case 0:
        a[0x50] = 0;
        a[1]++;
        break;
    case 1:
        if (++a[0x50] >= 11) {
            a[1]++;
        }
        break;
    case 2:
        if (a[0x4A] != 0xFC && a[0x4A] != 1 && a[0x4B] != 0xFC && a[0x4B] != 1) {
            a[2] = 0;
            a[1] = 0;
            a[0] = 1;
        }
        break;
    }
    k = g_ButtonsPressedThisFrame;
    if (k & 0x2000) {
        if (!(a[0x3C] & 1)) {
            *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x50) = 2;
            return;
        }
        *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x50) = 3;
    } else if (k & 0x1000) {
        *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x50) = 3;
    }
}

extern s32 D_800A2914;
extern s32 D_800A2918;
extern s32 D_800A292C;
void f_ChooseMemoryCardSlot(u8 *a)
{
    u8 mask;
    u16 p;
    mask = a[0x4A] < 3;
    if (a[0x4B] < 3) {
        mask |= 2;
    }
    if (mask != 0) {
        if (a[0x44] == 0) {
            a[0x44] = 1;
        }
        if ((g_ButtonsPressedThisFrame & PAD_LEFT) && (mask & 1) && a[0x44] != 1) {
            f_PlaySoundEffect(0x15, 0, 0);
            a[0x44] = 1;
        }
        if ((g_ButtonsPressedThisFrame & PAD_RIGHT) && (mask & 2) && a[0x44] != 2) {
            f_PlaySoundEffect(0x15, 0, 0);
            a[0x44] = 2;
        }
        if (!(a[0x44] & mask)) {
            a[0x44] = mask;
        }
        CRD_MSG2(0x36, D_800A292C);
    } else {
        a[0x44] = 0;
        CRD_MSG(0x31, D_800A2918);
    }
    p = g_ButtonsPressedThisFrame;
    if (p & 0x2000) {
        if (!(a[0x3C] & 1)) {
            *(u16 *)(g_CurrentCooperativeWorker_s8Array + 0x50) = 2;
            return;
        }
        *(u16 *)(g_CurrentCooperativeWorker_s8Array + 0x50) = 3;
        return;
    }
    if (p & 0x1000) {
        *(u16 *)(g_CurrentCooperativeWorker_s8Array + 0x50) = 3;
        return;
    }
    if ((p & 0x4000) && a[0x44] != 0) {
        f_PlaySoundEffect(0x11, 0, 0);
        a[0x45] = a[0x44];
        a[0x46] = a[0x44] - 1;
        CRD_MSG(0x30, D_800A2914);
        a[0] = 2;
        a[2] = 0;
        a[1] = 0;
        a[0x3F] = 0x10;
    }
}

extern s32 D_800A291C;
extern s32 D_800A2920;
void f_CheckMemoryCardContents(u8 *a)
{
    s32 k;
    s16 j;
    k = a[0x3E];
    j = k;
    if (k == 0) {
        return;
    }
    switch (j) {
    case 1:
        if ((a + a[0x46])[0x4E] == 0xFF) {
            CRD_MSG(0x30, D_800A2914);
            a[0] = 3;
            a[2] = 0;
            a[1] = 0;
            a[0x3F] = 0xC;
        } else {
            f_CollectMenuSaveFiles(a);
        }
        break;
    case 4:
        if (!(a[0x3C] & 1)) {
            CRD_MSG(0x32, D_800A291C);
            a[3] = 1;
            a[0] = 0xE;
        } else {
            {
                CrdMenu *s;
                s32 w, w2;
                w = 0x33;
                s = &D_800BF498;
                w2 = 0x32;
                if (s->x18 != w) {
                    strcpy(s->xC, D_800A2920);
                    s->x18 = w;
                }
                if (s->x1A != w2) {
                    strcpy(s->x10, D_800A291C);
                    s->x1A = w2;
                }
            }
            a[0x53] = 1;
            a[0] = 4;
        }
        a[2] = 0;
        a[1] = 0;
        break;
    case 2:
        CRD_MSG(0x35, D_800A2928);
        a[0x50] = 0x1E;
        a[0x44] = 0;
        a[0x4B] = 0xFC;
        a[0x4A] = 0xFC;
        (a + a[0x46])[0x48] = 0;
        (a + a[0x46])[0x4E] = 0xFF;
        a[0x46] = 0xFF;
        a[0x47] = 0;
        a[0x52] = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x56) = 0;
        a[3] = 0;
        a[2] = 0;
        a[1] = 0;
        a[0] = 0xF;
        break;
    default:
        a[0x50] = 0;
        a[0x44] = 0;
        a[0x4B] = 0xFC;
        a[0x4A] = 0xFC;
        (a + a[0x46])[0x48] = 0;
        (a + a[0x46])[0x4E] = 0xFF;
        a[0x46] = 0xFF;
        a[0x47] = 0;
        a[0x52] = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x56) = 0;
        a[3] = 0;
        a[2] = 0;
        a[1] = 0;
        a[0] = 0xF;
        break;
    }
}

extern s32 D_800A297C;
void f_AskToFormatMemoryCard(u8 *a)
{
    s32 c;
    if ((a + a[0x46])[0x4A] != 0) {
        CRD_MSG(0x30, D_800A2914);
        a[0x50] = 0x1E;
        a[0x44] = 0;
        a[0x4B] = 0xFC;
        a[0x4A] = 0xFC;
        (a + a[0x46])[0x48] = 0;
        (a + a[0x46])[0x4E] = 0xFF;
        a[0x46] = 0xFF;
        a[0x47] = 0;
        a[0x52] = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x56) = 0;
        a[3] = 0;
        a[2] = 0;
        a[1] = 0;
        a[0] = 0xF;
        return;
    }
    if ((g_ButtonsPressedThisFrame & PAD_LEFT) && a[0x53] != 0) {
        f_PlaySoundEffect(0x15, 0, 0);
        a[0x53] = 0;
    }
    if ((g_ButtonsPressedThisFrame & PAD_RIGHT) && a[0x53] == 0) {
        f_PlaySoundEffect(0x15, 0, 0);
        a[0x53] = 1;
    }
    c = -1;
    if (g_ButtonsPressedThisFrame & PAD_CROSS) {
        c = a[0x53];
    } else if (g_ButtonsPressedThisFrame & PAD_CIRCLE) {
        c = 1;
    }
    switch (c) {
    case 0:
        f_PlaySoundEffect(0x11, 0, 0);
        CRD_MSG(0x4A, D_800A297C);
        a[0] = 5;
        a[2] = 0;
        a[1] = 0;
        a[0x3F] = 0xA;
        break;
    case 1:
        f_PlaySoundEffect(0x14, 0, 0);
        a[0x4B] = 0xFC;
        a[0x4A] = 0xFC;
        a[0x46] = 0xFF;
        a[0x50] = 0;
        a[0x47] = 0;
        a[0x52] = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x56) = 0;
        a[3] = 0;
        a[2] = 0;
        a[1] = 0;
        a[0] = 0xF;
        a[0x44] = a[0x45];
        break;
    }
}

extern s32 D_800A2924;
extern s32 D_800A2980;
void f_WaitForMemoryCardFormat(u8 *a)
{
    s32 k;
    u8 j;
    k = a[0x3E];
    j = k;
    if (k == 0) {
    } else if (j == 1) {
        CRD_MSG(0x34, D_800A2924);
        a[0] = 0x10;
        a[2] = 0;
        a[1] = 0;
        a[0x3F] = 0xE;
    } else {
        CRD_MSG(0x4B, D_800A2980);
        a[0x50] = 0x1E;
        a[0x44] = 0;
        a[0x4B] = 0xFC;
        a[0x4A] = 0xFC;
        (a + a[0x46])[0x48] = 0;
        (a + a[0x46])[0x4E] = 0xFF;
        a[0x46] = 0xFF;
        a[0x47] = 0;
        a[0x52] = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x56) = 0;
        a[3] = 0;
        a[2] = 0;
        a[1] = 0;
        a[0] = 0xF;
    }
}

extern s32 D_800A293C;
extern s32 D_800A2938;
void f_ChooseSaveFileToWrite(u8 *a)
{
    u8 *e;
    s32 k;
    u16 p;
    e = *(u8 **)(a + 8);
    if ((a + a[0x46])[0x4A] != 0) {
        CRD_MSG(0x30, D_800A2914);
        a[0x50] = 0;
        a[0x44] = 0;
        a[0x4B] = 0xFC;
        a[0x4A] = 0xFC;
        (a + a[0x46])[0x48] = 0;
        (a + a[0x46])[0x4E] = 0xFF;
        a[0x46] = 0xFF;
        a[0x47] = 0;
        a[0x52] = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x56) = 0;
        a[3] = 0;
        a[2] = 0;
        a[1] = 0;
        a[0] = 0xF;
        return;
    }
    f_ScrollSaveFileList(a);
    p = g_ButtonsPressedThisFrame;
    if (p & 0x2000) {
        f_PlaySoundEffect(0x14, 0, 0);
        CRD_MSG(0x30, D_800A2914);
        a[0x4B] = 0xFC;
        a[0x4A] = 0xFC;
        a[0x46] = 0xFF;
        a[0x50] = 0;
        a[0x47] = 0;
        a[0x52] = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x56) = 0;
        a[3] = 0;
        a[2] = 0;
        a[1] = 0;
        a[0] = 0xF;
        a[0x44] = a[0x45];
        return;
    }
    if (S16_AT(a, 0x56) == 0 && (p & 0x4000)) {
        f_PlaySoundEffect(0x11, 0, 0);
        k = a[0x47] * 0x3C;
        if ((e + k)[6] == 1) {
            CRD_MSG(0x3A, D_800A293C);
        } else {
            CRD_MSG(0x39, D_800A2938);
        }
        a[0x53] = 1;
        a[2] = 0;
        a[1] = 0;
        a[0] = 7;
    }
}

extern s32 D_800A2940;
extern s32 D_800A2934;
void f_ConfirmSaveFileWrite(u8 *a)
{
    s32 c;
    if ((a + a[0x46])[0x4A] != 0) {
        CRD_MSG(0x30, D_800A2914);
        a[0x50] = 0;
        a[0x44] = 0;
        a[0x4B] = 0xFC;
        a[0x4A] = 0xFC;
        (a + a[0x46])[0x48] = 0;
        (a + a[0x46])[0x4E] = 0xFF;
        a[0x46] = 0xFF;
        a[0x47] = 0;
        a[0x52] = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x56) = 0;
        a[3] = 0;
        a[2] = 0;
        a[1] = 0;
        a[0] = 0xF;
        return;
    }
    if ((g_ButtonsPressedThisFrame & PAD_LEFT) && a[0x53] != 0) {
        f_PlaySoundEffect(0x15, 0, 0);
        a[0x53] = 0;
    }
    if ((g_ButtonsPressedThisFrame & PAD_RIGHT) && a[0x53] == 0) {
        f_PlaySoundEffect(0x15, 0, 0);
        a[0x53] = 1;
    }
    c = -1;
    if (g_ButtonsPressedThisFrame & PAD_CROSS) {
        c = a[0x53];
    } else if (g_ButtonsPressedThisFrame & PAD_CIRCLE) {
        c = 1;
    }
    switch (c) {
    case 0:
        f_PlaySoundEffect(0x11, 0, 0);
        CRD_MSG(0x3B, D_800A2940);
        a[0] = 8;
        a[2] = 0;
        a[1] = 0;
        a[0x3F] = 4;
        break;
    case 1:
        f_PlaySoundEffect(0x14, 0, 0);
        CRD_MSG2(0x38, D_800A2934);
        a[2] = 0;
        a[1] = 0;
        a[0] = 6;
        break;
    }
}

extern s32 D_800A2948;
extern s32 D_800A2944;
void f_WaitForSaveFileWrite(u8 *a)
{
    u8 *e;
    s32 k;
    s32 one;
    if (a[0x3E] == 0) {
        return;
    }
    e = *(u8 **)(a + 8);
    one = 1;
    if (a[0x3E] == one) {
        CRD_MSG(0x3D, D_800A2948);
        k = a[0x47] * 0x3C;
        a[2] = 0;
        a[1] = 0;
        a[0] = 9;
        (a + a[0x46])[0x48] = (e + k)[4];
    } else {
        CRD_MSG(0x3C, D_800A2944);
        a[0x50] = 0x1E;
        a[0x44] = 0;
        a[0x4B] = 0xFC;
        a[0x4A] = 0xFC;
        (a + a[0x46])[0x48] = 0;
        (a + a[0x46])[0x4E] = 0xFF;
        a[0x46] = 0xFF;
        a[0x47] = 0;
        a[0x52] = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x56) = 0;
        a[3] = 0;
        a[2] = 0;
        a[1] = 0;
        a[0] = 0xF;
    }
}

extern s32 D_800A2954;
void f_ChooseSaveFileToLoad(u8 *a)
{
    u16 p;
    if ((a + a[0x46])[0x4A] != 0) {
        CRD_MSG(0x30, D_800A2914);
        a[0x50] = 0;
        a[0x44] = 0;
        a[0x4B] = 0xFC;
        a[0x4A] = 0xFC;
        (a + a[0x46])[0x48] = 0;
        (a + a[0x46])[0x4E] = 0xFF;
        a[0x46] = 0xFF;
        a[0x47] = 0;
        a[0x52] = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x56) = 0;
        a[3] = 0;
        a[2] = 0;
        a[1] = 0;
        a[0] = 0xF;
        return;
    }
    f_ScrollSaveFileList(a);
    p = g_ButtonsPressedThisFrame;
    if (p & 0x2000) {
        f_PlaySoundEffect(0x14, 0, 0);
        CRD_MSG(0x30, D_800A2914);
        a[0x4B] = 0xFC;
        a[0x4A] = 0xFC;
        a[0x46] = 0xFF;
        a[0x50] = 0;
        a[0x47] = 0;
        a[0x52] = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x56) = 0;
        a[3] = 0;
        a[2] = 0;
        a[1] = 0;
        a[0] = 0xF;
        a[0x44] = a[0x45];
        return;
    }
    if (S16_AT(a, 0x56) == 0 && (p & 0x4000)) {
        f_PlaySoundEffect(0x11, 0, 0);
        CRD_MSG(0x40, D_800A2954);
        a[0x53] = 0;
        a[2] = 0;
        a[1] = 0;
        a[0] = 0xB;
    }
}

extern s32 D_800A2970;
extern s32 D_800A2950;
void f_ConfirmSaveFileLoad(u8 *a)
{
    s32 c;
    if ((a + a[0x46])[0x4A] != 0) {
        CRD_MSG(0x30, D_800A2914);
        a[0x50] = 0;
        a[0x44] = 0;
        a[0x4B] = 0xFC;
        a[0x4A] = 0xFC;
        (a + a[0x46])[0x48] = 0;
        (a + a[0x46])[0x4E] = 0xFF;
        a[0x46] = 0xFF;
        a[0x47] = 0;
        a[0x52] = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x56) = 0;
        a[3] = 0;
        a[2] = 0;
        a[1] = 0;
        a[0] = 0xF;
        return;
    }
    if ((g_ButtonsPressedThisFrame & PAD_LEFT) && a[0x53] != 0) {
        f_PlaySoundEffect(0x15, 0, 0);
        a[0x53] = 0;
    }
    if ((g_ButtonsPressedThisFrame & PAD_RIGHT) && a[0x53] == 0) {
        f_PlaySoundEffect(0x15, 0, 0);
        a[0x53] = 1;
    }
    c = -1;
    if (g_ButtonsPressedThisFrame & PAD_CROSS) {
        c = a[0x53];
    } else if (g_ButtonsPressedThisFrame & PAD_CIRCLE) {
        c = 1;
    }
    switch (c) {
    case 0:
        f_PlaySoundEffect(0x11, 0, 0);
        CRD_MSG(0x47, D_800A2970);
        a[0] = 0xC;
        a[2] = 0;
        a[1] = 0;
        a[0x3F] = 1;
        break;
    case 1:
        f_PlaySoundEffect(0x14, 0, 0);
        CRD_MSG2(0x3F, D_800A2950);
        a[2] = 0;
        a[1] = 0;
        a[0] = 0xA;
        break;
    }
}

extern s32 D_800A2978;
extern s32 D_800A2974;
void f_WaitForSaveFileLoad(u8 *a)
{
    u8 *e;
    s32 k;
    s32 one;
    if (a[0x3E] == 0) {
        return;
    }
    e = *(u8 **)(a + 8);
    one = 1;
    if (a[0x3E] == one) {
        CRD_MSG(0x49, D_800A2978);
        k = a[0x47] * 0x3C;
        a[2] = 0;
        a[1] = 0;
        a[0] = 0xD;
        (a + a[0x46])[0x48] = (e + k)[4];
    } else {
        CRD_MSG(0x48, D_800A2974);
        a[0x50] = 0x1E;
        a[0x44] = 0;
        a[0x4B] = 0xFC;
        a[0x4A] = 0xFC;
        (a + a[0x46])[0x48] = 0;
        (a + a[0x46])[0x4E] = 0xFF;
        a[0x46] = 0xFF;
        a[0x47] = 0;
        a[0x52] = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x56) = 0;
        a[3] = 0;
        a[2] = 0;
        a[1] = 0;
        a[0] = 0xF;
    }
}

void f_CheckMemoryCardStillPresent(u8 *a)
{
    CrdMenu *s;
    s32 w, m, ff;
    ff = 0xFF;
    if (a[0x46] != ff && (a + a[0x46])[0x4A] != 0) {
        w = 0x30;
        s = &D_800BF498;
        m = -1;
        if (s->x18 != w) {
            strcpy(s->xC, D_800A2914);
            s->x18 = w;
        }
        if (s->x1A != m) {
            *s->x10 = 0;
            s->x1A = m;
        }
        a[0x50] = 0;
        a[0x44] = 0;
        a[0x4B] = 0xFC;
        a[0x4A] = 0xFC;
        (a + a[0x46])[0x48] = 0;
        (a + a[0x46])[0x4E] = ff;
        a[0x46] = ff;
        a[0x47] = 0;
        a[0x52] = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x56) = 0;
        a[3] = 0;
        a[2] = 0;
        a[1] = 0;
        a[0] = 0xF;
    } else if (g_ButtonsPressedThisFrame & (PAD_CIRCLE | PAD_CROSS)) {
        f_PlaySoundEffect(0x11, 0, 0);
        a[2] = 0;
        a[1] = 0;
        a[0] = a[3];
    }
}

void f_WaitForMemoryCardRecheck(u8 *a)
{
    CrdMenu *s;
    s32 w, m;
    s32 k;
    u8 j;
    k = a[0x3E];
    j = k;
    if (k == 0) {
    } else if (j == 1) {
        w = 0x30;
        s = &D_800BF498;
        m = -1;
        if (s->x18 != w) {
            strcpy(s->xC, D_800A2914);
            s->x18 = w;
        }
        if (s->x1A != m) {
            *s->x10 = 0;
            s->x1A = m;
        }
        a[0] = 2;
        a[2] = 0;
        a[1] = 0;
        a[0x3F] = 0x10;
    } else {
        a[0x50] = 0;
        a[0x44] = 0;
        a[0x4B] = 0xFC;
        a[0x4A] = 0xFC;
        (a + a[0x46])[0x48] = 0;
        (a + a[0x46])[0x4E] = 0xFF;
        a[0x46] = 0xFF;
        a[0x47] = 0;
        a[0x52] = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x56) = 0;
        a[3] = 0;
        a[2] = 0;
        a[1] = 0;
        a[0] = 0xF;
    }
}

void f_RunMemoryCardOperation(CrdMenu *a)
{
    if (a->x41 == 0xFF) {
        return;
    }
    switch (a->x3F) {
    case 1:
    case 4:
        a->x5A = 0;
        a->x5B = 0xF;
    case 7:
    case 10:
    case 12:
    case 16:
        a->x51 = 0;
        a->x40 = 2;
        a->x3F++;
        break;
    case 14:
        a->x40 = 0;
        a->x3F++;
        a->x3D = a->x46;
        break;
    case 2:
        f_ReadSelectedSaveBlock(a);
        break;
    case 5:
        f_StartSaveFileWrite(a);
        break;
    case 8:
        f_ReadSelectedSaveBlock2(a);
        break;
    case 3:
        f_FinishSaveFileLoad(a);
        break;
    case 6:
        if (crd_card_event() != 0) {
            close(a->x4);
            a->x3F = 7;
        }
        break;
    case 9:
        f_FinishSaveFileVerification(a);
        break;
    case 11:
        if (_card_format(a->x46 << 4) == 0) {
            f_ResetMemoryCardStatusSlots(a, a->x46);
            a->x3E = 2;
        } else {
            a->x3E = 1;
        }
        a->x3F = 0;
        a->x40 = 0;
        break;
    case 13:
        f_ReadMemoryCardDirectory(a);
        break;
    case 17:
        f_CheckMemoryCard(a);
        break;
    case 15:
        if (a->x41 == 0) {
            a->x3E = 1;
        } else {
            a->x3E = 2;
        }
        a->x3F = 0;
        break;
    }
}

extern u8 *D_800A2904;
extern u8 *D_800A2908;
void f_DrawMemoryCardMenu(CrdMenu *a)
{
    u8 *e;
    s32 dy;
    CrdRect r;
    e = a->x8;
    dy = 0;
    f_DrawMemoryCardMenuTitle(a);
    f_DrawMemoryCardMessage(a);
    switch (a->x0) {
    case 1:
        f_DrawMemoryCardSlotChoice(a);
        break;
    case 6:
    case 10:
        f_DrawSaveSlotList(a);
        break;
    case 7:
    case 11:
        f_DrawSaveFileEntry(0x20, 0x50, 0, e + (a->x47 * 0x3C + 4));
        dy = 0x32;
    case 4:
        r.x = 0x78;
        r.y = dy + 0x78;
        r.w = 0;
        r.h = 0x10;
        crd_draw_label(D_800A2904, &r, a->x53 == 0);
        r.x = 0xB0;
        r.y = dy + 0x78;
        r.w = 4;
        r.h = 0x10;
        crd_draw_label(D_800A2908, &r, a->x53 == 1);
        break;
    }
}

extern u8 D_800E7AD8[];
extern u8 D_800D34E0[];
void f_InitializeMemoryCardMenu(u8 n)
{
    s32 i, w, m;
    CrdMenu *s;
    u8 *b;
    D_800BF498.x46 = 0xFF;
    D_800BF498.x41 = 0xFF;
    D_800BF498.x47 = 0;
    D_800BF498.x45 = 0;
    D_800BF498.x44 = 0;
    D_800BF498.x3C = n;
    D_800BF498.x3D = 0;
    D_800BF498.x3F = 0;
    D_800BF498.x40 = 0;
    D_800BF498.x3 = 0;
    D_800BF498.x2 = 0;
    D_800BF498.x1 = 0;
    D_800BF498.x0 = 0;
    D_800BF498.x8 = D_800E7AD8;
    b = D_800D34E0;
    D_800BF498.xC = b - 0x5B;
    D_800BF498.x14 = b;
    D_800BF498.x10 = b - 0xB6;
    b[-0x5B] = 0;
    b[-0xB6] = 0;
    D_800BF498.x18 = -2;
    D_800BF498.x1A = -2;
    D_800BF498.x53 = 0;
    D_800BF498.sel = 0;
    D_800BF498.x56 = 0;
    D_800BF498.x54 = 0;
    *(u16 *)(g_CurrentCooperativeWorker_s8Array + 0x50) = 1;
    for (i = 0; i < 2; i++) {
        D_800BF498.x4A[i] = 0xFC;
        D_800BF498.x4C[i] = 0;
    }
    w = 0x30;
    s = &D_800BF498;
    m = -1;
    if (s->x18 != w) {
        strcpy(s->xC, D_800A2914);
        s->x18 = w;
    }
    if (s->x1A != m) {
        *s->x10 = 0;
        s->x1A = m;
    }
}

/* The memory card screens, one call per frame. x0 is the step, x46 the port in use, x3E the result of the last
 * card operation (0 none yet, 1 fine, 2 error, 3 no answer, 4 new or not formatted), x3C bit 0 set while
 * saving. */
void f_UpdateMemoryCardMenu(void)
{
    CrdMenu *a = &D_800BF498;

    s32 k;
    u8 j;
    a->x3E = 0;
    f_RunMemoryCardOperation(a);
    f_PollMemoryCardPort(a);
    switch (D_800BF498.x0) {
    case 0: /* wait until both ports have answered */
        f_WaitForMemoryCardCheck(a);
        break;
    case 1: /* choose a port */
        f_ChooseMemoryCardSlot(a);
        break;
    case 2: /* is there a card? reading it */
        f_CheckMemoryCardContents(a);
        break;
    case 3: /* the list of saves has been read */
        k = a->x3E;
        j = k;
        if (k == 0) {
            break;
        }
        if (j == 1) {
            f_CollectMenuSaveFiles(a);
            break;
        }
        a->x50 = 0;
        a->x44 = 0;
        a->x4A[1] = 0xFC;
        a->x4A[0] = 0xFC;
        ((u8 *)a + a->x46)[0x48] = 0;
        ((u8 *)a + a->x46)[0x4E] = 0xFF;
        a->x46 = 0xFF;
        a->x47 = 0;
        a->sel = 0;
        a->x54 = 0;
        a->x56 = 0;
        a->x3 = 0;
        a->x2 = 0;
        a->x1 = 0;
        a->x0 = 0xF;
        break;
    case 4: /* format the card? */
        f_AskToFormatMemoryCard(a);
        break;
    case 5: /* formatting */
        f_WaitForMemoryCardFormat(a);
        break;
    case 6: /* saving: choose a block */
        f_ChooseSaveFileToWrite(a);
        break;
    case 7: /* write over it? */
        f_ConfirmSaveFileWrite(a);
        break;
    case 8: /* writing */
        f_WaitForSaveFileWrite(a);
        break;
    case 9: /* saved: after half a second or a button, go on or leave */
        switch (a->x1) {
        case 0:
            a->x50 = 0x1E;
            a->x1++;
        case 1:
            if (a->x50 != 0) {
                a->x50--;
                if (g_ButtonsPressedThisFrame & (PAD_CIRCLE | PAD_CROSS)) {
                    a->x50 = 0;
                }
                break;
            }
            if (!(a->x3C & 0x80)) {
                a->x0 = 3;
                a->x2 = 0;
                a->x1 = 0;
                a->x3F = 0xC;
                break;
            }
            f_ResetMemoryCardStatusSlots(a, a->x46);
            *(u16 *)(g_CurrentCooperativeWorker_s8Array + 0x50) = 5;
            break;
        }
        break;
    case 10: /* loading: choose a save */
        f_ChooseSaveFileToLoad(a);
        break;
    case 11: /* load it? */
        f_ConfirmSaveFileLoad(a);
        break;
    case 12: /* loading */
        f_WaitForSaveFileLoad(a);
        break;
    case 13: /* loaded: after half a second or a button, start the game */
        switch (a->x1) {
        case 0:
            a->x50 = 0x1E;
            a->x1++;
        case 1:
            if (a->x50 != 0) {
                a->x50--;
                if (g_ButtonsPressedThisFrame & (PAD_CIRCLE | PAD_CROSS)) {
                    a->x50 = 0;
                }
                break;
            }
            *(u16 *)(g_CurrentCooperativeWorker_s8Array + 0x50) = 4;
            break;
        }
        break;
    case 14: /* a message to dismiss */
        f_CheckMemoryCardStillPresent(a);
        break;
    case 15: /* start again once the ports answer */
        if (a->x50 != 0) {
            a->x50--;
            break;
        }
        if (a->x41 != 0xFF) {
            a->x2 = 0;
            a->x1 = 0;
            a->x0 = a->x3;
        }
        break;
    case 16: /* formatted: check the card again */
        f_WaitForMemoryCardRecheck(a);
        break;
    }
    f_DrawMemoryCardMenu(a);
}
