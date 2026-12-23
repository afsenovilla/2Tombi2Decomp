#include "common.h"
#include "game.h"
#include "m2c.h"

typedef struct { u8 pad[0x48]; u16 a48, a4A, a4C, a4E; u16 a50; u8 pad2[0x16]; u8 b68; u8 b69, b6A; u8 b6B; u8 b6C, b6D, b6E; } DSt;
typedef struct { s16 x, y, w, h; } DRect;
extern DSt *D_1F800138_67bf;
extern u8 D_800BE0E4;
extern u16 D_800E7E68;
extern u16 D_800ECF54[];
extern u8 D_1F80019A;
extern u8 D_1F80019D;
extern u8 D_80108F9C[];
extern u8 D_80044F58[];
extern u8 D_800BF84A;
extern u8 D_1F800134;
extern u8 D_800BF808[];
extern u16 D_1F800198;
void func_80106690(void);

void func_801062E4(void)
{
    DRect r;
    DSt *p;
    DSt *q;
    s32 k;

    r.x = 0;
    r.y = 0;
    r.w = 0x140;
    r.h = 0x200;
    func_800810F0(&r, 0, 0, 0);
    p = D_1F800138_67bf;
    D_800BE0E4 = 0;
    D_800E7E68 = 0;
    D_800ECF54[0] = 0;
    D_800ECF54[1] = 0;
    D_1F80019A = 0;
    D_1F80019D = 0;
    p->a48 = 0;
    p->b6E = 0;
    func_8005082C(0, 0, 0);
    while (1) {
        switch (D_1F800138_67bf->a48) {
        case 0:
            { DSt *p0 = D_1F800138_67bf;
            p0->b68 = 0;
            p0->a48++; }
            D_1F800138_67bf->a4A = 0;
            func_80045080(D_80108F9C, 2);
            func_80044BD4(D_80044F58, 2, 0, 0);
            func_8007982C();
            func_80075240();
            func_8001CF00(1);
        case 1:
            if (func_80106F80(0) != 0) {
                DSt *pa = D_1F800138_67bf;
                pa->a4A = 0;
                pa->a48++;
            } else if (D_800E7E68 != 0) {
                D_1F80019D = 1;
            }
            break;
        case 2:
            { s32 r2 = func_8010696C();
            if (r2 == 1) {
                DSt *p1 = D_1F800138_67bf;
                p1->a48 = 7;
                p1->a4A = 0;
                p1->a4C = 0;
            } else if (r2 == 2) {
                DSt *p2 = D_1F800138_67bf;
                if (p2->b68 == 0) {
                    p2->a48 = 3;
                    p2->b68 = 2;
                } else {
                    DSt *q2;
                    p2->b68 = 0;
                    q2 = D_1F800138_67bf;
                    p2->a48 = 4;
                    q2->a50 = 0;
                    q2->b6B = 0;
                    D_800BF84A = 0;
                    func_8001CF2C();
                }
                D_1F800138_67bf->a4A = 0;
            }
            }
            func_80075A80();
            break;
        case 3:
            { s32 r3 = func_80106AC4();
            if (r3 == 1) {
                DSt *p1 = D_1F800138_67bf;
                p1->a48 = 7;
                p1->a4A = 0;
                p1->a4C = 0;
            } else if (r3 == 2) {
                DSt *p2 = D_1F800138_67bf;
                if (p2->b68 == 2) {
                    p2->a48 = 5;
                    p2->b68 = 0;
                    D_1F800134 = 0;
                } else {
                    DSt *q2;
                    p2->b68 = 0;
                    q2 = D_1F800138_67bf;
                    p2->a48 = 6;
                    q2->b6B = 0;
                    D_1F800138_67bf->a50 = 0;
                    D_800BF808[0] = 0;
                    func_800750D8(0xC, 1);
                }
            } else if (r3 == 3) {
                DSt *p3 = D_1F800138_67bf;
                p3->a48 = 2;
                p3->b68 = 0;
            }
            }
            func_80075A80();
            break;
        case 4: {
            DSt *p4;
            func_8007BF20(0, 0);
            p4 = D_1F800138_67bf;
            if (p4->b6B == 1) {
                p4->a48 = 2;
                p4->b68 = 1;
                func_8001CF2C();
            } else if (p4->b6B == 2) {
                p4->a48 = 2;
                p4->b68 = 0;
                func_8001CF2C();
            } else if (p4->b6B == 7) {
                p4->a48 = 5;
                D_1F800134 = 1;
                func_8001CF2C();
            }
            func_80075A80();
            break;
        }
        case 5:
            func_80052078(2);
            break;
        case 6: {
            DSt *p6;
            func_8007B45C();
            if (D_1F800138_67bf->a50 == 3) {
                func_80106824(1, 1);
                ((void (*)())func_80106690)(1);
            }
            p6 = D_1F800138_67bf;
            if (p6->b6B == 1) {
                p6->a48 = 3;
                p6->b68 = 3;
                func_8001CF2C();
            } else if ((k = p6->b6B) == 2) {
                p6->a48 = 3;
                p6->b68 = k;
                func_8001CF2C();
            }
            func_80075A80();
            break;
        }
        case 7:
            func_80106C24();
            break;
        }
        D_1F800198++;
        func_80051F80(1);
    }
}

typedef struct { u32 tag; u8 r, g, b, code; s16 x, y; u8 u, v; u16 clut; s16 w, h; } DSprt;
extern u8 *D_800BF544;
extern u32 *D_800ED8C8;
void func_80106690(void)
{
    DSprt *s;
    u32 *m;

    s = (DSprt *)D_800BF544;
    D_800BF544 = (u8 *)(s + 1);
    s->code = 0x65;
    s->x = 0;
    s->y = -8;
    s->u = 0;
    s->v = 0;
    s->w = 0x100;
    s->h = 0xF0;
    s->clut = 0x7FE8;
    do {
        s->tag = D_800ED8C8[0x7FF] | 0x04000000;
        D_800ED8C8[0x7FF] = (u32)s;
    } while (0);
    m = (u32 *)D_800BF544;
    D_800BF544 = (u8 *)(m + 3);
    func_80083DE0(m, 0, 0, 0x9A, 0);
    do {
        u32 *ot = D_800ED8C8;
        *m = ot[0x7FF] | 0x02000000;
        ot[0x7FF] = (u32)m;
    } while (0);
    s = (DSprt *)D_800BF544;
    D_800BF544 = (u8 *)(s + 1);
    s->code = 0x65;
    s->x = 0x100;
    s->y = -8;
    s->u = 0;
    s->v = 0;
    s->w = 0x40;
    s->h = 0xF0;
    s->clut = 0x7FE8;
    do {
        s->tag = D_800ED8C8[0x7FF] | 0x04000000;
        D_800ED8C8[0x7FF] = (u32)s;
    } while (0);
    m = (u32 *)D_800BF544;
    D_800BF544 = (u8 *)(m + 3);
    func_80083DE0(m, 0, 0, 0x9C, 0);
    do {
        u32 *ot = D_800ED8C8;
        *m = ot[0x7FF] | 0x02000000;
        ot[0x7FF] = (u32)m;
    } while (0);
}

typedef struct { u8 b0; u8 b1; s16 h2; } DAttr;
typedef struct { s16 x; s16 y; s16 z; s16 w; } DPos;
extern s16 D_80107704[][2];
extern void *D_80017334[];
extern void *D_800ECF58;
void func_80106824(s32 a, s32 b)
{
    DAttr q;
    DPos pos;
    s32 i0, i1, f0, f1;
    void *t;

    if (a == 0) {
        i0 = 0x8E;
        i1 = 0x8F;
    } else {
        i0 = 0x90;
        i1 = 0x91;
    }
    f0 = 0x50;
    if (b == 0) {
        f0 = 0;
        f1 = 0x50;
    } else {
        f1 = 0;
    }
    t = D_800ECF58;
    func_8007E998(D_80107704[a][b], 0xB0, 4);
    q.b1 = 4;
    q.b0 = f0;
    q.h2 = 0;
    pos.x = 0x5A;
    pos.y = 0xB4;
    pos.z = 0;
    pos.w = 0;
    func_8007E1B8(&pos, D_80017334[i0], t, &q);
    q.b1 = 4;
    pos.x = 0xE6;
    q.b0 = f1;
    q.h2 = 0;
    pos.y = 0xB4;
    pos.z = 0;
    pos.w = 0;
    func_8007E1B8(&pos, D_80017334[i1], t, &q);
}

extern u8 *D_1F800138;
s32 func_8010696C(void)
{
    u8 *p;
    u16 b;
    u16 st; s32 one;

    st = *(u16 *)(D_1F800138 + 0x4A);
    do {
        do {
            one = 1;
        } while (0);
    } while (0);
    if (st == 0) {
        *(s16 *)(D_1F800138 + 0x4A) = one;
        *(s16 *)(D_1F800138 + 0x5A) = 450;
    } else if (st != one) {
        return 0;
    }
    {
        ((void (*)())func_80106690)(0);
        if (D_1F800138[0x68] == 0) {
            func_80106824(0, 0);
        } else {
            func_80106824(0, 1);
        }
        p = D_1F800138;
        if (--*(s16 *)(p + 0x5A) == 0) {
            return 1;
        }
        b = D_800E7E68;
        if (b & 0x20) {
            if (p[0x68] != 1) {
                func_80074590(0x15, 0, 0);
            }
            D_1F800138[0x68] = 1;
            *(s16 *)(D_1F800138 + 0x4A) = 0;
        } else if (b & 0x80) {
            if (p[0x68] != 0) {
                func_80074590(0x15, 0, 0);
            }
            D_1F800138[0x68] = 0;
            *(s16 *)(D_1F800138 + 0x4A) = 0;
        } else {
            if (b & 0x4008) {
                func_80074590(0x11, 0, 0);
                return 2;
            }
            return 0;
        }
        return 0;
    }
}

void func_80106690();
s32 func_80106AC4(void)
{
    u8 *p;
    u16 b;
    u16 st; s32 one;
    s32 k;

    st = *(u16 *)(D_1F800138 + 0x4A);
    do {
        do {
            one = 1;
        } while (0);
    } while (0);
    if (st == 0) {
        *(s16 *)(D_1F800138 + 0x4A) = one;
        *(s16 *)(D_1F800138 + 0x5A) = 450;
    } else if (st != one) {
        return 0;
    }
    {
        ((void (*)())func_80106690)(0);
        if (D_1F800138[0x68] == 2) {
            func_80106824(1, 0);
        } else {
            func_80106824(1, 1);
        }
        p = D_1F800138;
        if (--*(s16 *)(p + 0x5A) == 0) {
            return 1;
        }
        b = D_800E7E68;
        if (b & 0x20) {
            k = 3;
            if (p[0x68] != k) {
                func_80074590(0x15, 0, 0);
            }
            D_1F800138[0x68] = k;
            *(s16 *)(D_1F800138 + 0x4A) = 0;
        } else if (b & 0x80) {
            k = 2;
            if (p[0x68] != k) {
                func_80074590(0x15, 0, 0);
            }
            D_1F800138[0x68] = k;
            *(s16 *)(D_1F800138 + 0x4A) = 0;
        } else {
            if (b & 0x4008) {
                func_80074590(0x11, 0, 0);
                return 2;
            }
            if (b & 0x2000) {
                func_80074590(0x14, -9, 0);
                return 3;
            }
            return 0;
        }
        return 0;
    }
}

#define G ((u8 *)&D_800BF870)
#define W(o) (*(u16 *)(D_1F800138 + (o)))
extern u16 D_1F80017C;
extern u8 D_8010770C[];
extern u8 D_800452C0[];
extern u8 D_8010624C[];
void func_80106C24(void)
{
    u8 *p;
    s32 one;

    p = D_1F800138;
    one = 1;
    switch (*(u16 *)(p + 0x4A)) {
    case 0:
        *(u16 *)(p + 0x4A) = one;
        *(u16 *)(p + 0x5A) = 0x384;
        func_8007A8E0();
        G[0] = D_8010770C[D_1F800138[0x6E] << 2];
        G[0x2C] = 4;
        func_80044BD4(D_800452C0, G[0], 1, 2);
        func_8007B18C();
        func_800796DC();
        func_800263E8();
        func_80072A78();
        func_80075240();
        func_800783DC();
        func_80078610();
        func_80079464(D_1F800138[0x6E]);
        D_1F80019A = one;
        if (++D_1F800138[0x6E] >= 3) {
            D_1F800138[0x6E] = 0;
        }
        break;
    case 1:
        if (D_1F80017C & 0x10) {
            func_80079374(0x100, 0x20, 0, D_8010624C, 0);
        }
        if (G[0] == 3) {
            func_80106EE4();
        } else {
            func_80106E28();
        }
        if (--*(s16 *)(D_1F800138 + 0x5A) == 0 || (s16)func_800524B4(0) != 0) {
            W(0x4A)++;
        }
        break;
    case 2:
        func_80074BC4();
        D_1F80019A = 0;
        W(0x48) = 0;
        break;
    }
}

extern u8 D_1F800136;
void func_80106E28(void)
{
    D_1F80017C++;
    if (D_1F800136 == 0) {
        func_80059D28();
        func_80069B28();
        func_80026368();
        func_8007A904();
        func_80025588();
        func_8004FE84();
        func_80026C88();
        func_80022A80();
        func_8006EC44();
        func_80050DE4();
        func_8001CAC0();
    }
    if (D_1F800136 < 2) {
        func_8003F9A8();
    }
    func_80077D8C();
    func_80075A80();
}

void func_80106EE4(void)
{
    D_1F80017C++;
    if (D_1F800136 == 0) {
        func_80026368();
        func_8007A904();
        func_80059D28();
        func_80025588();
        func_8004FE84();
        func_8006EC44();
        func_80050DE4();
    }
    if (D_1F800136 < 2) {
        func_8010B328();
    }
    func_80077D8C();
    func_80075A80();
}

typedef struct {
    s16 x, y, w, h;
} Rect16;
typedef struct {
    u32 *vlcbuf[2];
    s32 vlcid;
    u16 *imgbuf[2];
    s32 imgid;
    Rect16 rect[2];
    s32 rectid;
    Rect16 slice;
    s32 isdone;
} DecEnv;
typedef struct {
    u32 unk0;
    u8 *buf;
    u32 unk8;
} MovieDef;
extern MovieDef D_80107718[];
extern DecEnv D_1F800000;
extern u8 D_1F800135;
extern u8 D_1F80019C;
extern s32 D_1F800034;
extern s16 D_800E809C;
extern u8 D_7FFFFF[];
extern char D_80106264[];
extern char D_8010627C[];
extern char D_801062A8[];
void func_801072F4(void);
s32 func_80106F80(s32 idx)
{
    u8 buf[0x18];
    u8 c;
    s32 n;
    u8 *p;
    u16 t;
    u8 *p_f;

    if (D_1F80019D != 0) {
        *(s16 *)(D_1F800138 + 0x4A) = 7;
    }
    switch (*(u16 *)(D_1F800138 + 0x4A)) {
    case 0:
        p = D_1F800138;
        p[0x69] = idx;
        c = 0x80;
        (MEMBER_AT(s16, p, 0x4A))++;
        do {
        } while (func_80089BAC(0xE, &c, 0) == 0);
        break;
    case 1:
    case 2:
    case 3:
        (*(s16 *)(D_1F800138 + 0x4A))++;
        break;
    case 4:
        func_8008B8F0(buf, D_80107718[idx].unk0);
        p_f = D_1F800138;
        t = *(u16 *)(p_f + 0x4A);
        D_1F80019C = 1;
        *(s16 *)(p_f + 0x4A) = t + 1;
        func_80075A30();
        break;
    case 5:
        func_80107400(&D_1F800000, 0, 0, 0, 0x100);
        func_801074BC((s32)buf, (s32)func_801072F4);
        if (func_8010755C(&D_1F800000, (s16)D_80107718[idx].unk8) == -1) {
            func_8009A730(D_80106264);
            *(s16 *)(D_1F800138 + 0x4A) = 7;
            return 0;
        }
        (*(s16 *)(D_1F800138 + 0x4A))++;
    case 6:
        func_8009C784(D_1F800000.vlcbuf[D_1F800000.vlcid], 0);
        func_8009C800(D_1F800000.imgbuf[D_1F800000.imgid], D_1F800000.slice.w * D_1F800000.slice.h / 2);
        if (func_8010755C(&D_1F800000, (s16)D_80107718[idx].unk8) == -1) {
            func_8009A730(D_8010627C);
            *(s16 *)(D_1F800138 + 0x4A) = 7;
        }
        n = 0x800000;
        while (D_1F800000.isdone == 0) {
            if (--n == 0) {
                func_8009A730(D_801062A8);
                D_1F800000.isdone = 1;
                D_1F800000.rectid = D_1F800135;
                D_1F800000.slice.x = D_1F800000.rect[D_1F800000.rectid].x;
                D_1F800000.slice.y = D_1F800000.rect[D_1F800000.rectid].y;
            }
        }        D_1F800034 = 0;
        D_1F80019C = 2;
        *(volatile s16 *)&D_800E809C = 1;
        break;
    case 7:
        func_8001CF00(0);
        func_8009C820(0);
        func_8009C8BC(0);
        func_8008CD40();
        func_8008CCE0();
        do {
        } while (func_80089E1C(9, 0, 0) == 0);
        D_1F80019C = 0;
        D_1F80019D = 0;
        return 1;
    }
    return 0;
}

typedef struct {
    u16 id;
    u16 type;
    u16 secCount;
    u16 nSectors;
    u32 frameCount;
    u32 bsHeadSize;
    u16 width;
    u16 height;
} StHeader;
void func_801072F4(void)
{
    Rect16 r;
    s32 id;
    r = D_1F800000.slice;
    id = D_1F800000.imgid;
    D_1F800000.imgid = 1 - id;
    D_1F800000.slice.x += 16;
    if (D_1F800000.slice.x < D_1F800000.rect[D_1F800000.rectid].x + D_1F800000.rect[D_1F800000.rectid].w) {
        func_8009C800(D_1F800000.imgbuf[D_1F800000.imgid], D_1F800000.slice.w * D_1F800000.slice.h / 2);
    } else {
        D_1F800000.isdone = 1;
        D_1F800000.rectid = D_1F800135;
        D_1F800000.slice.x = D_1F800000.rect[D_1F800000.rectid].x;
        D_1F800000.slice.y = D_1F800000.rect[D_1F800000.rectid].y;
    }
    func_80081218(&r, D_1F800000.imgbuf[id]);
}

void func_80107400(DecEnv *d, s16 x0, s16 y0, s16 x1, s16 y1)
{
    u8 *b;
    s32 i;
    b = D_80107718[D_1F800138[0x69]].buf;
    d->vlcid = 0;
    d->imgid = 0;
    d->rect[0].x = x0;
    d->rect[0].y = y0;
    d->rect[1].x = x1;
    d->rect[1].y = y1;
    d->isdone = 0;
    i = 1 - D_1F800135;
    d->vlcbuf[0] = (u32 *)b;
    d->rectid = i;
    d->vlcbuf[1] = (u32 *)(b + 0xA000);
    d->imgbuf[0] = (u16 *)(b + 0x14000);
    d->imgbuf[1] = (u16 *)(b + 0x16000);
    d->slice.x = d->rect[i].x;
    d->slice.y = d->rect[i].y;
    d->slice.w = 0x10;
    d->slice.h = 0xF0;
}

void func_801074BC(s32 a, s32 b)
{
    u8 *buf = D_80107718[D_1F800138[0x69]].buf;

    func_8009C620(0);
    func_8009C8BC(b);
    func_80089870(buf + 0x18000, 0x20);
    func_8008CEB0(0, 1, -1, 0, 0);
    func_801076B0(a);
}

typedef struct {
    u32 *vlcbuf[2];
    s32 vlcid;
} VlcEnv;
s32 func_8010755C(VlcEnv *dec, s32 b)
{
    s32 cnt = 2000;
    u32 *next;

    while ((next = (u32 *)func_801075F8(dec, b)) == NULL) {
        if (--cnt == 0) {
            return -1;
        }
    }
    dec->vlcid = 1 - dec->vlcid;
    func_8009CCE0(next, dec->vlcbuf[dec->vlcid]);
    func_8008CF40(next);
    return 0;
}

u32 *func_801075F8(DecEnv *dec, u32 limit)
{
    u32 *addr;
    StHeader *sector;
    s32 cnt = 2000;

    while (func_8008D030(&addr, &sector)) {
        if (--cnt == 0) {
            return 0;
        }
    }
    if (sector->frameCount >= limit) {
        *(s16 *)(D_1F800138 + 0x4A) = 7;
    }
    dec->rect[0].w = dec->rect[1].w = sector->width;
    dec->rect[0].h = dec->rect[1].h = sector->height;
    dec->slice.h = sector->height;
    return addr;
}

void func_801076B0(s32 a)
{
    s32 n = 0x1C0;

    do {
        while (func_80089BAC(2, a, 0) == 0) {
        }
    } while (func_8008CC30(n) == 0);
}
