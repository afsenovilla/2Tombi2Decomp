/* Compressed disc images in the Android launcher (Disc.unpack, LauncherActivity.copyDisc): the image inside a .7z, or a .chd,
 * written as the plain .bin the game reads.  Adapted from Tombi-Decomp's port2/android/un7z.c and port2/shims/cd_chd.c
 * (MIT, same author); the decoders are Igor Pavlov's LZMA SDK (public domain) and libchdr (BSD-3), port/third_party.
 *
 * A .7z is decoded as a stream, 1 MB at a time (the SDK's own extraction keeps a whole solid block in memory: 400 MB here).
 * A .chd holds 2448-byte frames (2352 of the sector, 96 of subcode) in compressed hunks; each track starts on a multiple of
 * four frames, and its stored pregap is not in a .bin's first track.
 *
 * nativeUnpack(fd, out, chd) -> "" when `out` is written, "noseek" (a provider that only streams: copy the file first),
 * "none" (no disc image in the .7z), "method" (a compression this does not read), "space <MB missing>", "cancelled",
 * or the reason.  Runs on the launcher's copying thread, one at a time. */
#include <errno.h>
#include <jni.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/statvfs.h>
#include <unistd.h>
#include <libchdr/cdrom.h>
#include <libchdr/chd.h>
#include "../third_party/lzma-7z/7z.h"
#include "../third_party/lzma-7z/7zCrc.h"
#include "../third_party/lzma-7z/Lzma2Dec.h"
#include "../third_party/lzma-7z/LzmaDec.h"

#define MIN_IMAGE (64u << 20)          /* smaller files of an archive are not the disc (audio tracks, .cue, texts) */

static volatile long long done, total;
static volatile int cancel;
static char why[300];

static const char *room(const char *out, unsigned long long size) {
    struct statvfs v;
    char dir[1100];
    snprintf(dir, sizeof dir, "%s", out);
    char *slash = strrchr(dir, '/');
    if (slash) *slash = 0;
    if (statvfs(dir, &v)) return NULL;
    unsigned long long have = (unsigned long long)v.f_bavail * v.f_frsize, need = size + (32u << 20);
    if (have >= need) return NULL;
    snprintf(why, sizeof why, "space %llu", ((need - have) >> 20) + 1);
    return why;
}
static const char *finish(FILE *o, const char *err) {   /* the output on the disk, or the reason it is not */
    int bad = fflush(o) || fsync(fileno(o)), e = errno;
    if (fclose(o) && !bad) { bad = 1; e = errno; }
    if (!err && bad) { snprintf(why, sizeof why, "%s", strerror(e)); err = why; }
    return err;
}

/* ---- .7z */
static void *mem_alloc(ISzAllocPtr p, size_t n) { (void)p; return n ? malloc(n) : NULL; }
static void mem_free(ISzAllocPtr p, void *a) { (void)p; free(a); }
static const ISzAlloc mem = { mem_alloc, mem_free };

typedef struct { ISeekInStream vt; FILE *f; } File7z;
static SRes file_read(ISeekInStreamPtr pp, void *buf, size_t *size) {
    const File7z *p = (const File7z *)pp;
    size_t n = *size ? fread(buf, 1, *size, p->f) : 0;
    int bad = n < *size && ferror(p->f);
    *size = n;
    return bad ? SZ_ERROR_READ : SZ_OK;
}
static SRes file_seek(ISeekInStreamPtr pp, Int64 *pos, ESzSeek origin) {
    const File7z *p = (const File7z *)pp;
    if (fseeko(p->f, (off_t)*pos, origin == SZ_SEEK_SET ? SEEK_SET : origin == SZ_SEEK_CUR ? SEEK_CUR : SEEK_END)) return SZ_ERROR_READ;
    *pos = (Int64)ftello(p->f);
    return SZ_OK;
}

/* block `fo` decoded from its start; its bytes [from, from + size) go to `o` */
static const char *block(const CSzArEx *db, FILE *f, UInt32 fo, UInt64 from, UInt64 size, UInt32 *crc, FILE *o) {
    const CSzAr *p = &db->db;
    CSzFolder folder;
    CSzData sd;
    const Byte *data = p->CodersData + p->FoCodersOffsets[fo];
    sd.Data = data;
    sd.Size = p->FoCodersOffsets[fo + 1] - p->FoCodersOffsets[fo];
    if (SzGetNextFolderItem(&folder, &sd) != SZ_OK) return "7z: damaged archive";
    const CSzCoderInfo *c = &folder.Coders[0];
    enum { COPY = 0, LZMA2 = 0x21, LZMA = 0x030101 };
    if (folder.NumCoders != 1 || folder.NumPackStreams != 1 || (c->MethodID != COPY && c->MethodID != LZMA2 && c->MethodID != LZMA)) return "method";
    UInt32 first = p->FoStartPackStreamIndex[fo];
    UInt64 left = p->PackPositions[first + 1] - p->PackPositions[first], pos = 0, end = from + size;
    if (fseeko(f, (off_t)(db->dataPos + p->PackPositions[first]), SEEK_SET)) return "7z: damaged archive";
    enum { IN = 1 << 18, OUT = 1 << 20 };
    Byte *in = malloc(IN), *out = malloc(OUT);
    CLzmaDec l1;
    CLzma2Dec l2;
    LzmaDec_CONSTRUCT(&l1);
    Lzma2Dec_CONSTRUCT(&l2);
    const char *err = in && out ? NULL : "out of memory";
    if (!err && c->MethodID == LZMA && LzmaDec_Allocate(&l1, data + c->PropsOffset, c->PropsSize, &mem) != SZ_OK) err = "7z: not enough memory for this archive";
    if (!err && c->MethodID == LZMA2 && (c->PropsSize < 1 || Lzma2Dec_Allocate(&l2, data[c->PropsOffset], &mem) != SZ_OK)) err = "7z: not enough memory for this archive";
    if (!err && c->MethodID == LZMA) LzmaDec_Init(&l1);
    if (!err && c->MethodID == LZMA2) Lzma2Dec_Init(&l2);
    size_t have = 0, at = 0;
    *crc = CRC_INIT_VAL;
    while (!err && pos < end) {
        if (cancel) { err = "cancelled"; break; }
        if (at == have && left) {
            have = fread(in, 1, left < IN ? (size_t)left : IN, f);
            at = 0;
            if (!have) { err = "7z: the file is incomplete"; break; }
            left -= have;
        }
        SizeT n = end - pos < OUT ? (SizeT)(end - pos) : OUT, k = have - at;
        if (c->MethodID == COPY) { if (n > k) n = k; memcpy(out, in + at, n); k = n; }
        else {
            ELzmaStatus st;
            SRes r = c->MethodID == LZMA ? LzmaDec_DecodeToBuf(&l1, out, &n, in + at, &k, LZMA_FINISH_ANY, &st)
                                         : Lzma2Dec_DecodeToBuf(&l2, out, &n, in + at, &k, LZMA_FINISH_ANY, &st);
            if (r != SZ_OK) { err = "7z: damaged data"; break; }
        }
        if (!n && !k) { err = "7z: the file is incomplete"; break; }
        at += k;
        if (pos + n > from) {
            size_t skip = from > pos ? (size_t)(from - pos) : 0;
            *crc = CrcUpdate(*crc, out + skip, n - skip);
            if (fwrite(out + skip, 1, n - skip, o) != n - skip) { snprintf(why, sizeof why, "%s", strerror(errno)); err = why; }
        }
        pos += n;
        done = (long long)pos;
    }
    *crc = CRC_GET_DIGEST(*crc);
    LzmaDec_Free(&l1, &mem);
    Lzma2Dec_Free(&l2, &mem);
    free(in);
    free(out);
    return err;
}

static int image_name(const UInt16 *s, size_t n) {      /* n: with the final 0 */
    static const char ext[4][5] = { ".bin", ".img", ".iso", ".chd" };
    if (n < 5) return 0;
    for (int e = 0; e < 4; e++) {
        int k = 0;
        while (k < 4 && (s[n - 5 + k] >= 'A' && s[n - 5 + k] <= 'Z' ? s[n - 5 + k] + 32 : s[n - 5 + k]) == ext[e][k]) k++;
        if (k == 4) return 1;
    }
    return 0;
}

static const char *un7z(FILE *f, const char *to) {
    File7z file = { { file_read, file_seek }, f };
    CLookToRead2 look;
    CSzArEx db;
    const char *err = NULL;
    CrcGenerateTable();
    LookToRead2_CreateVTable(&look, 0);
    look.buf = malloc(1 << 16);
    look.bufSize = 1 << 16;
    look.realStream = &file.vt;
    LookToRead2_INIT(&look);
    SzArEx_Init(&db);
    SRes r = look.buf ? SzArEx_Open(&db, &look.vt, &mem, &mem) : SZ_ERROR_MEM;
    if (r != SZ_OK) err = r == SZ_ERROR_UNSUPPORTED ? "method" : r == SZ_ERROR_INPUT_EOF ? "7z: the file is incomplete" : r == SZ_ERROR_MEM ? "out of memory" : "7z: damaged archive";
    int image = -1;
    for (UInt32 i = 0; !err && i < db.NumFiles; i++) {          /* the largest image is the disc's data track */
        UInt64 size = SzArEx_GetFileSize(&db, i);
        if (SzArEx_IsDir(&db, i) || size < MIN_IMAGE || (image >= 0 && size <= SzArEx_GetFileSize(&db, image))) continue;
        size_t n = SzArEx_GetFileNameUtf16(&db, i, NULL);
        UInt16 *name = malloc(n * sizeof *name);
        if (!name) { err = "out of memory"; break; }
        SzArEx_GetFileNameUtf16(&db, i, name);
        if (image_name(name, n)) image = (int)i;
        free(name);
    }
    if (!err && image < 0) err = "none";
    if (!err) {
        UInt64 size = SzArEx_GetFileSize(&db, image);
        UInt32 fo = db.FileToFolder[image], crc = 0;
        UInt64 from = db.UnpackPositions[image] - db.UnpackPositions[db.FolderToFile[fo]];
        total = (long long)(from + size);
        err = room(to, size);
        FILE *o = err ? NULL : fopen(to, "wb");
        if (!err && !o) { snprintf(why, sizeof why, "%s", strerror(errno)); err = why; }
        if (o) {
            err = finish(o, block(&db, f, fo, from, size, &crc, o));
            if (!err && SzBitWithVals_Check(&db.CRCs, image) && crc != db.CRCs.Vals[image]) err = "7z: damaged data";
        }
    }
    SzArEx_Free(&db, &mem);
    free(look.buf);
    return err;
}

/* ---- .chd */
static const char *unchd(FILE *f, const char *to) {
    chd_file *chd = NULL;
    chd_error e = chd_open_file(f, CHD_OPEN_READ, NULL, &chd);
    if (e != CHDERR_NONE) { snprintf(why, sizeof why, "chd: %s", chd_error_string(e)); return why; }
    const chd_header *h = chd_get_header(chd);
    unsigned per = h->hunkbytes / CD_FRAME_SIZE;
    if (!per || h->hunkbytes % CD_FRAME_SIZE) { chd_close(chd); return "chd: not a CD image"; }
    /* track 1, the only one with the game's files */
    char meta[256] = "", type[32] = "MODE2_RAW", sub[32] = "", pgtype[32] = "", pgsub[32] = "";
    int no = 0, frames = 0, pregap = 0, postgap = 0;
    uint32_t len = 0, tag = 0;
    uint8_t flags = 0;
    if (chd_get_metadata(chd, CDROM_TRACK_METADATA2_TAG, 0, meta, sizeof meta - 1, &len, &tag, &flags) == CHDERR_NONE)
        sscanf(meta, "TRACK:%d TYPE:%31s SUBTYPE:%31s FRAMES:%d PREGAP:%d PGTYPE:%31s PGSUB:%31s POSTGAP:%d", &no, type, sub, &frames, &pregap, pgtype, pgsub, &postgap);
    else if (chd_get_metadata(chd, CDROM_TRACK_METADATA_TAG, 0, meta, sizeof meta - 1, &len, &tag, &flags) == CHDERR_NONE)
        sscanf(meta, "TRACK:%d TYPE:%31s SUBTYPE:%31s FRAMES:%d", &no, type, sub, &frames);
    if (frames <= 0) frames = (int)(h->logicalbytes / CD_FRAME_SIZE);
    int first = pgtype[0] == 'V' ? pregap : 0;          /* a pregap stored in the image */
    int size = !strcmp(type, "MODE1") || !strcmp(type, "MODE2_FORM1") ? 2048 : 2352;
    total = (long long)(frames - first) * size;
    const char *err = room(to, (unsigned long long)total);
    unsigned char *hunk = malloc(h->hunkbytes), *out = malloc((size_t)per * 2352);
    if (!err && (!hunk || !out)) err = "out of memory";
    FILE *o = err ? NULL : fopen(to, "wb");
    if (!err && !o) { snprintf(why, sizeof why, "%s", strerror(errno)); err = why; }
    for (int at = first; !err && at < frames; ) {
        if (cancel) { err = "cancelled"; break; }
        e = chd_read(chd, (unsigned)at / per, hunk);
        if (e != CHDERR_NONE) { snprintf(why, sizeof why, "chd: %s", chd_error_string(e)); err = why; break; }
        size_t n = 0;
        do { memcpy(out + n, hunk + (unsigned)at % per * CD_FRAME_SIZE, size); n += size; at++; } while (at < frames && (unsigned)at % per);
        if (fwrite(out, 1, n, o) != n) { snprintf(why, sizeof why, "%s", strerror(errno)); err = why; }
        done += (long long)n;
    }
    if (o) err = finish(o, err);
    free(hunk);
    free(out);
    chd_close(chd);
    return err;
}

const char *unpack(int fd, const char *to, int is_chd) {
    done = total = 0;
    int own = dup(fd);
    if (own < 0 || lseek(own, 0, SEEK_END) <= 0 || lseek(own, 0, SEEK_SET) != 0) { if (own >= 0) close(own); return "noseek"; }
    FILE *f = fdopen(own, "rb");
    if (!f) { close(own); return "noseek"; }
    const char *err = is_chd ? unchd(f, to) : un7z(f, to);
    fclose(f);
    return err ? err : "";
}

JNIEXPORT jstring JNICALL Java_io_github_tomba2_port_Disc_nativeUnpack(JNIEnv *env, jclass c, jint fd, jstring to, jboolean is_chd) {
    (void)c;
    const char *p = (*env)->GetStringUTFChars(env, to, NULL);
    const char *r = unpack(fd, p, is_chd);
    (*env)->ReleaseStringUTFChars(env, to, p);
    return (*env)->NewStringUTF(env, r);
}
JNIEXPORT void JNICALL Java_io_github_tomba2_port_Disc_nativeCancel(JNIEnv *env, jclass c, jboolean on) { (void)env; (void)c; cancel = on; }
/* 0..100 */
JNIEXPORT jint JNICALL Java_io_github_tomba2_port_Disc_nativePercent(JNIEnv *env, jclass c) { (void)env; (void)c; return total > 0 ? (jint)(done * 100 / total) : 0; }
