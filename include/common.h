#ifndef COMMON_H
#define COMMON_H

/* Shared by every C file of the decomp. INCLUDE_ASM keeps a not-yet-decompiled function as its splat assembly
 * (asm/<prog>/nonmatchings/...), passed through maspsx untouched. */

#ifndef INCLUDE_ASM
#define INCLUDE_ASM(FOLDER, NAME)                                                   \
    __asm__(".text                                      # maspsx-keep\n"           \
            "\t.align\t2                                # maspsx-keep\n"           \
            "\t.set noreorder                           # maspsx-keep\n"           \
            "\t.set noat                                # maspsx-keep\n"           \
            ".include \"" FOLDER "/" #NAME ".s\"        # maspsx-keep\n"           \
            "\t.set reorder                             # maspsx-keep\n"           \
            "\t.set at                                  # maspsx-keep\n")
#endif
#ifndef INCLUDE_RODATA
#define INCLUDE_RODATA(FOLDER, NAME)                                                \
    __asm__(".section .rodata                           # maspsx-keep\n"           \
            ".include \"" FOLDER "/" #NAME ".s\"        # maspsx-keep\n"           \
            ".text                                      # maspsx-keep\n")
#endif

__asm__(".include \"macro.inc\"                         # maspsx-keep\n");

#ifndef NULL
#define NULL ((void *)0)
#endif

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

/* The field of type T at byte offset o of p as a struct member (gcc 2.8: a non-QImode struct-member access never
 * aliases a fixed scalar global, a `*(T *)(p + o)` cast access may; AGENTS.md "Aliasing"). */
#define MEMBER_AT(T, p, o) (((struct { u8 pad[o]; T v; } *)(p))->v)

/* The value of a type at byte offset o of p, for records that have no struct yet. */
#define S8_AT(p, o) (*(s8 *)((u8 *)(p) + (o)))
#define U8_AT(p, o) (*(u8 *)((u8 *)(p) + (o)))
#define S16_AT(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U16_AT(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define S32_AT(p, o) (*(s32 *)((u8 *)(p) + (o)))
#define U32_AT(p, o) (*(u32 *)((u8 *)(p) + (o)))
#define PTR_AT(p, o) (*(u8 **)((u8 *)(p) + (o)))
#define VOIDP_AT(p, o) (*(void **)((u8 *)(p) + (o)))

/* The buttons in g_ButtonsHeld and g_ButtonsPressedThisFrame (the pad's own bit order). */
#define PAD_UP 0x10
#define PAD_RIGHT 0x20
#define PAD_DOWN 0x40
#define PAD_LEFT 0x80
#define PAD_DIRECTIONS 0xF0
#define PAD_L2 0x100
#define PAD_R2 0x200
#define PAD_L1 0x400
#define PAD_R1 0x800
#define PAD_TRIANGLE 0x1000
#define PAD_CIRCLE 0x2000
#define PAD_CROSS 0x4000
#define PAD_SQUARE 0x8000

#endif
