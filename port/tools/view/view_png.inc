/* PNG files for the shaders' pictures: read_png_rgba() from Tombi-Decomp's port2/shims/texpack.c (MIT, same author). */
static const u16 len_base[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 };
static const u8 len_extra[29] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 };
static const u16 dist_base[30] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 };
static const u8 dist_extra[30] = { 0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13 };
/* ------------------------------------------------------------------ PNG in (inflate) */
typedef struct { const u8 *p; size_t n, pos; u32 bits; int nb; int err; } BitR;
/* the next n bits, LSB first (0 and err set past the end) */
static int getb(BitR *r, int n) {
    while (r->nb < n) {
        if (r->pos >= r->n) {
            r->err = 1;
            return 0;
        }
        r->bits |= (u32)r->p[r->pos++] << r->nb;
        r->nb += 8;
    }
    int v = (int)(r->bits & ((1u << n) - 1));
    r->bits >>= n;
    r->nb -= n;
    return v;
}
/* a canonical Huffman code: the number of codes of each length, the symbols in code order */
typedef struct { short count[16], sym[320]; } Huff;
static void huff_build(Huff *h, const u8 *len, int n) {
    short offs[16];
    memset(h->count, 0, sizeof h->count);
    for (int i = 0; i < n; i++) h->count[len[i]]++;
    h->count[0] = 0;
    offs[1] = 0;
    for (int i = 1; i < 15; i++) offs[i + 1] = (short)(offs[i] + h->count[i]);
    for (int i = 0; i < n; i++)
        if (len[i]) h->sym[offs[len[i]]++] = (short)i;
}
static int huff_dec(BitR *r, const Huff *h) {
    int code = 0,
        first = 0,
        idx = 0;
    for (int l = 1; l < 16; l++) {
        code |= getb(r, 1);
        int c = h->count[l];
        if (code - c < first) return h->sym[idx + (code - first)];
        idx += c;
        first += c;
        first <<= 1;
        code <<= 1;
        if (r->err) return -1;
    }
    r->err = 1;
    return -1;
}
/* a zlib stream (n bytes, the 2-byte header skipped, the checksum not checked) into a new buffer of outcap bytes;
   *outn: the bytes it holds.  0 on bad data */
static u8 *inflate_z(const u8 *in, size_t n, size_t outcap, size_t *outn) {
    BitR r = { in + 2, n > 2 ? n - 2 : 0, 0, 0, 0, 0 };
    u8 *dst = malloc(outcap ? outcap : 1);
    size_t dst_len = 0;
    int last;
    if (!dst) return 0;
    do {
        last = getb(&r, 1);
        int type = getb(&r, 2);
        if (type == 0) {
            /* a stored block */
            r.bits = 0;
            r.nb = 0;
            if (r.pos + 4 > r.n) {
                r.err = 1;
                break;
            }
            int len = r.p[r.pos] | r.p[r.pos + 1] << 8;
            r.pos += 4;
            if (r.pos + len > r.n || dst_len + len > outcap) {
                r.err = 1;
                break;
            }
            memcpy(dst + dst_len, r.p + r.pos, len);
            dst_len += len;
            r.pos += len;
            continue;
        }
        Huff lit_huff, dist_huff;
        u8 lens[320];
        if (type == 1) {
            for (int i = 0; i < 288; i++) lens[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
            huff_build(&lit_huff, lens, 288);
            for (int i = 0; i < 30; i++) lens[i] = 5;
            huff_build(&dist_huff, lens, 30);
        } else if (type == 2) {
            /* dynamic Huffman codes: the code-length code first, then the literal and distance code lengths */
            static const u8 ord[19] = { 16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15 };
            int n_lit = getb(&r, 5) + 257,
                n_dist = getb(&r, 5) + 1,
                n_codelen = getb(&r, 4) + 4;
            u8 codelen_lens[19] = { 0 };
            Huff codelen_huff;
            for (int i = 0; i < n_codelen; i++) codelen_lens[ord[i]] = (u8)getb(&r, 3);
            huff_build(&codelen_huff, codelen_lens, 19);
            int i = 0;
            while (i < n_lit + n_dist && !r.err) {
                int s = huff_dec(&r, &codelen_huff);
                if (s < 16)
                    lens[i++] = (u8)s;
                else {
                    int rep = 0;
                    u8 v = 0;
                    if (s == 16) {
                        if (!i) {
                            r.err = 1;
                            break;
                        }
                        v = lens[i - 1];
                        rep = 3 + getb(&r, 2);
                    } else if (s == 17)
                        rep = 3 + getb(&r, 3);
                    else
                        rep = 11 + getb(&r, 7);
                    if (i + rep > n_lit + n_dist) {
                        r.err = 1;
                        break;
                    }
                    while (rep--) lens[i++] = v;
                }
            }
            if (r.err) break;
            huff_build(&lit_huff, lens, n_lit);
            huff_build(&dist_huff, lens + n_lit, n_dist);
        } else {
            r.err = 1;
            break;
        }
        for (;;) {
            int s = huff_dec(&r, &lit_huff);
            if (r.err || s < 0) {
                r.err = 1;
                break;
            }
            if (s < 256) {
                if (dst_len >= outcap) {
                    r.err = 1;
                    break;
                }
                dst[dst_len++] = (u8)s;
                continue;
            }
            if (s == 256) break;
            s -= 257;
            if (s >= 29) {
                r.err = 1;
                break;
            }
            int len = len_base[s] + getb(&r, len_extra[s]);
            int d = huff_dec(&r, &dist_huff);
            if (d < 0 || d >= 30) {
                r.err = 1;
                break;
            }
            size_t dist = dist_base[d] + getb(&r, dist_extra[d]);
            if (dist > dst_len || dst_len + len > outcap) {
                r.err = 1;
                break;
            }
            for (int k = 0; k < len; k++, dst_len++) dst[dst_len] = dst[dst_len - dist];
        }
    } while (!last && !r.err);
    if (r.err) {
        free(dst);
        return 0;
    }
    *outn = dst_len;
    return dst;
}
static u32 rd32(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
static u8 *read_png_rgba(const char *path, int *pw, int *ph) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    long file_len = ftell(f);
    fseek(f, 0, SEEK_SET);
    u8 *buf = file_len > 8 ? malloc((size_t)file_len) : 0;
    if (!buf || fread(buf, 1, (size_t)file_len, f) != (size_t)file_len) {
        fclose(f);
        free(buf);
        return 0;
    }
    fclose(f);
    u8 *idat = 0, *out = 0, *raw = 0;
    size_t in_n = 0;
    int w = 0,
        h = 0,
        color_type = -1,
        bit_depth = 0,
        interlace_method = 0;
    u8 pal[256][4];
    int npal = 0;
    for (int i = 0; i < 256; i++) {
        pal[i][0] = pal[i][1] = pal[i][2] = 0;
        pal[i][3] = 255;
    }
    if (memcmp(buf, "\x89PNG\r\n\x1a\n", 8)) goto done;
    for (size_t off = 8; off + 12 <= (size_t)file_len;) {
        u32 n = rd32(buf + off);
        const u8 *t = buf + off + 4, *d = buf + off + 8;
        if (off + 12 + n > (size_t)file_len) break;
        if (!memcmp(t, "IHDR", 4) && n >= 13) {
            w = (int)rd32(d);
            h = (int)rd32(d + 4);
            bit_depth = d[8];
            color_type = d[9];
            interlace_method = d[12];
        } else if (!memcmp(t, "PLTE", 4)) {
            npal = (int)(n / 3);
            for (int i = 0; i < npal && i < 256; i++) {
                pal[i][0] = d[i * 3];
                pal[i][1] = d[i * 3 + 1];
                pal[i][2] = d[i * 3 + 2];
            }
        } else if (!memcmp(t, "tRNS", 4) && color_type == 3) {
            for (u32 i = 0; i < n && i < 256; i++) pal[i][3] = d[i];
        } else if (!memcmp(t, "IDAT", 4)) {
            u8 *grown = realloc(idat, in_n + n);
            if (!grown) goto done;
            idat = grown;
            memcpy(idat + in_n, d, n);
            in_n += n;
        } else if (!memcmp(t, "IEND", 4))
            break;
        off += 12 + n;
    }
    int n_channels = color_type == 0   ? 1
                     : color_type == 2 ? 3
                     : color_type == 3 ? 1
                     : color_type == 4 ? 2
                     : color_type == 6 ? 4
                                       : 0;
    /* palette PNGs may pack 2/4/16 colours per byte */
    int low_depth = color_type == 3 && (bit_depth == 1 || bit_depth == 2 || bit_depth == 4);
    if (!idat || w <= 0 || h <= 0 || w > 16384 || h > 16384 || (bit_depth != 8 && !low_depth) || !n_channels
        || interlace_method) {
        port_printf("[shader] %s: unsupported PNG (needs 8 bits per channel, not interlaced)\n", path);
        goto done;
    }
    size_t stride = low_depth ? ((size_t)w * bit_depth + 7) / 8 : (size_t)w * n_channels,
           rn;
    raw = inflate_z(idat, in_n, (stride + 1) * h, &rn);
    if (!raw || rn != (stride + 1) * h) {
        port_printf("[shader] %s: bad PNG data\n", path);
        goto done;
    }
    for (int y = 0; y < h; y++) {                   /* unfilter in place */
        /* c: this row, p: the row above (0 for the first) */
        u8 *r = raw + y * (stride + 1),
           filter_type = r[0],
           *c = r + 1,
           *p = y ? raw + (y - 1) * (stride + 1) + 1 : 0;
        for (size_t x = 0; x < stride; x++) {
            int a = x >= (size_t)n_channels ? c[x - n_channels] : 0,
                b = p ? p[x] : 0,
                up_left = p && x >= (size_t)n_channels ? p[x - n_channels] : 0;
            switch (filter_type) {
            case 1:
                c[x] = (u8)(c[x] + a);
                break;
            case 2:
                c[x] = (u8)(c[x] + b);
                break;
            case 3:
                c[x] = (u8)(c[x] + ((a + b) >> 1));
                break;
            case 4: {
                int paeth = a + b - up_left,
                    pa = abs(paeth - a),
                    pb = abs(paeth - b),
                    pc = abs(paeth - up_left);
                c[x] = (u8)(c[x] + (pa <= pb && pa <= pc ? a : pb <= pc ? b : up_left));
                break;
            }
            default:
                break;
            }
        }
    }
    /* expand to one index byte per pixel, rows keep their filter byte slot */
    if (low_depth) {
        u8 *ex = malloc(((size_t)w + 1) * h);
        if (!ex) goto done;
        for (int y = 0; y < h; y++) {
            const u8 *r = raw + y * (stride + 1) + 1;
            u8 *o = ex + (size_t)y * (w + 1) + 1;
            for (int x = 0; x < w; x++) {
                int bit = x * bit_depth;
                o[x] = (u8)((r[bit >> 3] >> (8 - bit_depth - (bit & 7))) & ((1 << bit_depth) - 1));
            }
        }
        free(raw);
        raw = ex;
        stride = (size_t)w;
    }
    out = malloc((size_t)w * h * 4);
    if (!out) goto done;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            const u8 *s = raw + y * (stride + 1) + 1 + (size_t)x * n_channels;
            u8 *o = out + ((size_t)y * w + x) * 4;
            switch (color_type) {
            case 0:
                o[0] = o[1] = o[2] = s[0];
                o[3] = 255;
                break;
            case 2:
                o[0] = s[0];
                o[1] = s[1];
                o[2] = s[2];
                o[3] = 255;
                break;
            case 3:
                memcpy(o, pal[s[0]], 4);
                break;
            case 4:
                o[0] = o[1] = o[2] = s[0];
                o[3] = s[1];
                break;
            default:
                memcpy(o, s, 4);
                break;
            }
        }
    *pw = w;
    *ph = h;
done:
    free(buf);
    free(idat);
    free(raw);
    return out;
}
