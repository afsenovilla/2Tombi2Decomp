// CC gcc-2.8.1-nocse
// FLAGS -O2 -G0 -mno-split-addresses -fsigned-char
// AS gnu
// Source: psx_tomba src/psyq/libc2/sprintf.c (MIT), adapted to Psy-Q 4.4 (va_arg loads before it steps; the
// format pointer steps from a local copy; unsigned length byte of the `#s` form)
#include "common.h"
typedef enum { false, true } bool;
#define NULL 0
typedef char *va_list;
#define va_start(AP, LASTARG) (AP = ((char *)&(LASTARG) + sizeof(LASTARG)))
#define va_arg(AP, TYPE) (*((TYPE *)(AP))++)
#define testAndCast(n, cond, t) do {if (cond) {n = (t)n;}} while (0)
typedef struct {
    bool leftJustified : 1;
    bool prependPlus : 1;
    bool alternativeForm : 1;
    bool leadingZeros : 1;
    bool usePrecision : 1;
    bool isHalf : 1;
    bool isLong : 1;
    bool isLongLong : 1;
    char leadingChar;
    int padding;
    int precision;
} SprintfConfig;
extern SprintfConfig D_800ACF14;
extern char D_8001C960[];
extern char D_8001C974[];
extern unsigned int strlen(const char *s);
extern void *memchr(const void *s, int c, unsigned int n);
extern void *memmove(void *d, const void *s, unsigned int n);

int sprintf(char* out, char* f, ...) {
    char buf[0x200] __attribute__((used));
    register SprintfConfig s;
    va_list args;
    char* hexChars;
    int written;
    register int num;
    register int len;
    register char* bufPtr;
    register int ch;
    char *p;

    va_start(args, f);
    ch = *f;
    written = 0;
    for (; ch = *f, ch != 0; ++f) {
        if (ch != '%') {
            out[written++] = ch;
            continue;
        }
#ifdef MIPSEL
        /* Sony's compiler copied the three words in one block-move insn with v0 / v1 / a0 as its scratch registers
           (gcc 2.8.1's reload takes unused t registers for them). */
        {
        register SprintfConfig *src __asm__("$5") = &D_800ACF14;
        __asm__("lw $2,0(%3)\n\tlw $3,4(%3)\n\tlw $4,8(%3)\n\tsw $2,%0\n\tsw $3,%1\n\tsw $4,%2"
                : "=m"(((int *)&s)[0]), "=m"(((int *)&s)[1]), "=m"(((int *)&s)[2])
                : "r"(src)
                : "$2", "$3", "$4");
        }
#else
        s = D_800ACF14;
#endif

        while (true) {
            p = f;
            f = p + 1;
            ch = p[1];
            if (ch == '-') {
                s.leftJustified = true;
            } else if (ch == '+') {
                s.prependPlus = true;
            } else if (ch == ' ') {
                s.leadingChar = ' ';
            } else if (ch == '#') {
                s.alternativeForm = true;
            } else if (ch == '0') {
                s.leadingZeros = true;
            } else {
                break;
            }
        }

        if (ch == '*') {
            s.padding = va_arg(args, int);
            if (s.padding < 0) {
                s.padding = -s.padding;
                s.leftJustified = true;
            }
            f = p + 2;
            ch = p[2];
        } else {
            while (ch >= '0' && ch <= '9') {
                s.padding = (s.padding * 10) + (ch - '0');
                ch = *++f;
            }
        }
        if (ch == '.') {
            char *q = f;
            f = q + 1;
            ch = q[1];
            if (ch == '*') {
                s.precision = va_arg(args, int);
                f = q + 2;
                ch = q[2];
            } else {
                while (ch >= '0' && ch <= '9') {
                    s.precision = (s.precision * 10) + (ch - '0');
                    ch = *++f;
                }
            }
            if (s.precision >= 0) {
                s.usePrecision = true;
            }
        }

        bufPtr = (char*) (&args) - sizeof(typeof(s)) - sizeof(int);

        if (s.leftJustified) {
            s.leadingZeros = false;
        }
        
loop_30:
        switch (ch) {
        case 'h':
            s.isHalf = true;
            ch = *++f;
            goto loop_30;

        case 'l':
            s.isLong = true;
            ch = *++f;
            goto loop_30;

        case 'L':
            s.isLongLong = true;
            ch = *++f;
            goto loop_30;

        case 'd':
        case 'i':
            num = va_arg(args, int);
            testAndCast(num, s.isHalf, short);

            if (num < 0) {
                num = -num;
                s.leadingChar = '-';
            } else {
          
                if (s.prependPlus ) {
                    s.leadingChar = '+';
                }
          
            }
            goto block_44;

        case 'u':
            num = va_arg(args, u32);
            testAndCast(num, s.isHalf, u16);

            s.leadingChar = '\0';
block_44:
            if (!s.usePrecision) {
                if (s.leadingZeros) {
                    s.precision = s.padding;
                    if (s.leadingChar != '\0') {
                        s.precision = s.padding - 1;
                    }
                }
                if (s.precision <= 0) {
                    s.precision = 1;
                }
            }
            len = 0;
            while (num != 0) {
                *--bufPtr = (num % 10U) + '0';
                num /= 10U;
                len++;
            }
            while (len < s.precision) {
                *--bufPtr = '0';
                len++;
            }
            if (s.leadingChar != '\0') {
                *--bufPtr = s.leadingChar;
                len++;
            }
            break;

        case 'o':
            num = va_arg(args, u32);
            testAndCast(num, s.isHalf, u16);

            if (!s.usePrecision) {
                if (s.leadingZeros) {
                    s.precision = s.padding;
                }
                if (s.precision <= 0) {
                    s.precision = 1;
                }
            }
            len = 0;
            while (num != 0) {
                *--bufPtr = (num % 8U) + '0';
                num /= 8U;
                len++;
            }
            if (s.alternativeForm && (len != 0) && (*bufPtr != '0')) {
                *--bufPtr = '0';
                len++;
            }
            while (len < s.precision) {
                *--bufPtr = '0';
                len++;
            }
            break;

        case 'p':
            s.precision = 8;
            s.usePrecision = true;
            s.isLong = true;
             
        case 'X':
            hexChars = D_8001C960;
            goto block_79;
        case 'x':
            hexChars = D_8001C974;
block_79:
            num = va_arg(args, u32);
            testAndCast(num, s.isHalf, u16);

            if (!s.usePrecision) {
                if (s.leadingZeros) {
                    s.precision = s.padding;
                    if (s.alternativeForm) {
                        s.precision = s.padding - 2;
                    }
                }
                if (s.precision <= 0) {
                    s.precision = 1;
                }
            }
            len = 0;
            while (num != 0) {
                *--bufPtr = hexChars[num % 16U];
                num /= 16U;
                len++;
            }
            while (len < s.precision) {
                *--bufPtr = '0';
                len++;
            }
            if (s.alternativeForm) {
                *--bufPtr = ch;
                *--bufPtr = '0';
                len += 2;
            }
            break;

        case 'c':
            *--bufPtr = va_arg(args, int);
            len = 1;
            break;

        case 's':
            bufPtr = va_arg(args, char*);
            if (s.alternativeForm) {
                len = *(unsigned char *)bufPtr++;
                if (s.usePrecision) {
                    if (s.precision < len) {
                        len = s.precision;
                    }
                }
            } else if (!s.usePrecision) {
                len = strlen(bufPtr);
            } else {
                char* ptr = memchr(bufPtr, 0, s.precision);
                len = ptr - bufPtr;
                if (ptr == NULL) {
                    len = s.precision;
                }
            }
            break;

        case 'n':
            bufPtr = va_arg(args, void*);
            
            if (s.isHalf) {
                *((short*) bufPtr) = written;
            } else if (s.isLong) {
                *((int*) bufPtr) = written;
            } else if (s.isLongLong) {
                *((int*) bufPtr) = written;
            } else {
                *((int*) bufPtr) = written;
            }
            continue;

        default:
            if (ch == '%') {
                out[written++] = ch;
                continue;
            } else {
                goto end;
            }
        }
        if (len < s.padding && !s.leftJustified) {
            while (len < s.padding) {
                out[written++] = ' ';
                s.padding--;
            }
        }
        memmove(&out[written], bufPtr, len);
        written += len;
        while (len < s.padding) {
            out[written++] = ' ';
            len++;
        }
    }
end:
    out[written] = 0;
    return written;
}
