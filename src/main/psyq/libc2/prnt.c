// CC gcc-2.8.1-nocse
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
// Source: written from the retail code in the shape of 4.3BSD _doprnt (psx_tomba libc2 prnt, MIT, as the start)
#include "common.h"
/* Sony's assembler (an old GNU as) expanded the div / divu / rem / remu macros as `div; bnez; nop; break 7; ...;
   mflo`; today's GNU as puts the div in the first branch's delay slot. Redefine the macros (div and divu purge
   themselves to reach the real instruction, then define themselves again). */
__asm__(".macro olddiv_def\n.macro div rd, rs, rt\n.purgem div\n.ifc \\rd,$0\ndiv $0,\\rs,\\rt\n.else\n"
        ".set push\n.set noreorder\n.set noat\ndiv $0,\\rs,\\rt\nbnez \\rt,1f\nnop\nbreak 7\n1:\nli $1,-1\n"
        "bne \\rt,$1,2f\nlui $1,0x8000\nbne \\rs,$1,2f\nnop\nbreak 6\n2:\nmflo \\rd\n.set pop\n.endif\n"
        "olddiv_def\n.endm\n.endm\nolddiv_def\n"
        ".macro olddivu_def\n.macro divu rd, rs, rt\n.purgem divu\n.ifc \\rd,$0\ndivu $0,\\rs,\\rt\n.else\n"
        ".set push\n.set noreorder\ndivu $0,\\rs,\\rt\nbnez \\rt,1f\nnop\nbreak 7\n1:\nmflo \\rd\n.set pop\n.endif\n"
        "olddivu_def\n.endm\n.endm\nolddivu_def\n"
        ".macro rem rd, rs, rt\n.set push\n.set noreorder\n.set noat\ndiv $0,\\rs,\\rt\nbnez \\rt,1f\nnop\nbreak 7\n"
        "1:\nli $1,-1\nbne \\rt,$1,2f\nlui $1,0x8000\nbne \\rs,$1,2f\nnop\nbreak 6\n2:\nmfhi \\rd\n.set pop\n.endm\n"
        ".macro remu rd, rs, rt\n.set push\n.set noreorder\ndivu $0,\\rs,\\rt\nbnez \\rt,1f\nnop\nbreak 7\n1:\n"
        "mfhi \\rd\n.set pop\n.endm");

extern unsigned char D_800ACE75[];
extern int _putchar(int c);
extern void _putchar_flash(void);
extern char D_8001C740[];
extern char D_8001C754[];
extern char D_8001C75C[];
extern void *memchr(const void *s, int c, unsigned int n);
extern unsigned int strlen(const char *s);
#define isdigit(c) (D_800ACE75[c] & 4)
/* The character is tested as an int that the result then replaces (retail loads it again for isdigit). */
#define isascii(v, c) (v = (c), v = (unsigned)v <= 0177)
#define to_digit(c) ((c) - '0')
#define LONGINT   0x01
#define LONGDBL   0x02
#define SHORTINT  0x04
#define ALT       0x08
#define LADJUST   0x10
#define ZEROPAD   0x20
#define HEXPREFIX 0x40
#define BUF 40
#define va_arg(ap, t) (ap += sizeof(t), *(t *)(ap - sizeof(t)))
#define ARG() \
    (flags & LONGINT ? va_arg(args, long) : \
     flags & SHORTINT ? (long)(short)va_arg(args, int) : \
     (long)va_arg(args, int))
int prnt(void *unused, char *control, char *args)
{
    signed char buf[BUF];
    int ret;
    int dprec;
    int fprec;
    int width;
    char *digs;
    unsigned char *fmt;
    signed char *cp;
    int ch;
    int c2;
    int c3;
    int c4;
    signed char sign;
    int n;
    int size;
    int flags;
    int prec;
    int realsz;
    int fieldsz;
    int base;
    unsigned long _ulong;
    signed char *p;

    if (control == 0) {
        return 0;
    }

    fmt = (unsigned char *)control;
    digs = D_8001C740;
    ret = 0;

    for (;; fmt++) {
        ch = *fmt;
        if (ch == 0) {
            goto done;
        }

        if (ch == '%') {
            flags = 0;
            prec = -1;
            sign = '\0';
            dprec = 0;
            fprec = 0;
            width = 0;

rflag:
            switch (*++fmt) {

            case ' ':
                if (!sign) {
                    sign = ' ';
                }
                goto rflag;

            case '#':
                flags |= ALT;
                goto rflag;

            case '*':
                width = va_arg(args, int);
                if (width >= 0) {
                    goto rflag;
                }
                width = -width;
                case '-':
                flags |= LADJUST;
                goto rflag;

            case '+':
                sign = '+';
                goto rflag;

            case '.':
                if ((c4 = *++fmt) == '*') {
                    n = va_arg(args, int);
                } else {
                    n = 0;
                    while (isascii(c2, *fmt) && isdigit(*fmt)) {
                        n = 10 * n + to_digit(*fmt++);
                    }
                    --fmt;
                }
                prec = n < 0 ? -1 : n;
                goto rflag;

            case '0':
                flags |= ZEROPAD;
                goto rflag;

            case '1': case '2': case '3': case '4': case '5':
            case '6': case '7': case '8': case '9':
                n = 0;
                do {
                    n = 10 * n + to_digit(*fmt);
                } while (isascii(c3, *++fmt) && isdigit(*fmt));
                width = n;
                --fmt;
                goto rflag;

            case 'L':
                flags |= LONGDBL;
                goto rflag;

            case 'h':
                flags |= SHORTINT;
                goto rflag;

            case 'l':
                flags |= LONGINT;
                goto rflag;

            case 'c':
                cp = buf;
                *cp = va_arg(args, int);
                size = 1;
                sign = '\0';
                goto pforw;

            case 'D':
                flags |= LONGINT;
                case 'd':
            case 'i':
                _ulong = ARG();
                if ((long)_ulong < 0) {
                    _ulong = -_ulong;
                    sign = '-';
                }
                base = 10;
                goto number;

            case 'n':
                if (flags & LONGINT) {
                    *va_arg(args, long *) = ret;
                } else if (flags & SHORTINT) {
                    *va_arg(args, short *) = ret;
                } else {
                    *va_arg(args, int *) = ret;
                }
                break;

            case 'O':
                flags |= LONGINT;
                case 'o':
                _ulong = ARG();
                base = 8;
                goto nosign;

            case 'p':
                _ulong = (unsigned long)va_arg(args, void *);
                base = 16;
                goto nosign;

            case 's':
                cp = va_arg(args, signed char *);
                if (cp == 0) {
                    cp = (signed char *)D_8001C754;
                }
                if (prec >= 0) {
                    p = memchr(cp, 0, prec);
                    if (p != 0) {
                        size = p - cp;
                        if (size > prec) {
                            size = prec;
                        }
                    } else {
                        size = prec;
                    }
                } else {
                    size = strlen(cp);
                }
                sign = '\0';
                goto pforw;

            case 'U':
                flags |= LONGINT;
                case 'u':
                _ulong = ARG();
                base = 10;
                goto nosign;

            case 'X':
                digs = D_8001C75C;
                case 'x':
                _ulong = ARG();
                base = 16;
                if (flags & ALT && _ulong != 0) {
                    flags |= HEXPREFIX;
                }
nosign:
                sign = '\0';
number:
                if ((dprec = prec) >= 0) {
                    flags &= ~ZEROPAD;
                }
                cp = buf + BUF;
                if (_ulong != 0 || prec != 0) {
                    do {
                        *--cp = digs[_ulong % base];
                        _ulong /= base;
                    } while (_ulong);
                    digs = D_8001C740;
                    if (flags & ALT && base == 8 && *cp != '0') {
                        *--cp = '0';
                    }
                }
                size = buf + BUF - cp;

pforw:
                /* Two more references: sign gets the last saved register, width stays in the frame. */
                __asm__("" : : "r"(sign));
                __asm__("" : : "r"(sign));
                fieldsz = size + fprec;
                if (sign) {
                    fieldsz++;
                }
                if (flags & HEXPREFIX) {
                    fieldsz += 2;
                }
                realsz = dprec;
                if (realsz < fieldsz) {
                    realsz = fieldsz;
                }

                    if ((flags & (LADJUST | ZEROPAD)) == 0 && width) {
                    for (n = realsz; n < width; n++) {
                        _putchar(' ');
                    }
                }

                    if (sign) {
                    _putchar(sign);
                }
                if (flags & HEXPREFIX) {
                    _putchar('0');
                    _putchar((signed char)*fmt);
                }

                    if ((flags & (LADJUST | ZEROPAD)) == ZEROPAD) {
                    for (n = realsz; n < width; n++) {
                        _putchar('0');
                    }
                }

                    for (n = fieldsz; n < dprec; n++) {
                    _putchar('0');
                }

                    for (n = size; --n >= 0;) {
                    _putchar(*cp++);
                }

                    while (--fprec >= 0) {
                    _putchar('0');
                }

                    if (flags & LADJUST) {
                    for (n = realsz; n < width; n++) {
                        _putchar(' ');
                    }
                }

                {
                    int t = width;
                    if (t < realsz) {
                        t = realsz;
                    }
                    ret += t;
                }
                break;

            case '\0':
            done:
                _putchar_flash();
                return ret;

            default:
                ret++;
                _putchar((signed char)*fmt);
            }
        } else {
            _putchar(ch);
        }
    }
}
