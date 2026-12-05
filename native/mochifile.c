/* mochifile — raw binary file I/O for the MochiBerry engine.
 *
 * mochifs only speaks text (writeFileSync does String(data)), so binary
 * payloads (diary.bin int8 weights, stickers before ffmpeg) could never
 * land on disk. This module works in hex strings instead, which survives
 * both directions safely:
 *
 *   readHex(path)       -> hex string of the whole file ("" if missing)
 *   writeHex(path, hex) -> 0 on success, -1 on error
 *   appendHex(path,hex) -> 0 on success, -1 on error
 *   exists(path)        -> 1/0
 *
 * Build (MinGW):
 *   gcc -shared -O2 -o mochifile.dll mochifile.c \
 *       -I<E:/shm/native> -I<E:/bcf/mochiberry>
 */
#include "mbjs_runtime.h"

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static MBJSRuntime rt;

static char *js_cstr_len(MBJSContext *ctx, MBJSValueConst v, size_t *out_len)
{
    size_t len = 0;
    const char *p = rt.ToCStringLen(ctx, &len, v);
    char *out;
    if (!p)
        return NULL;
    out = (char *)malloc(len + 1);
    if (!out) {
        rt.FreeCString(ctx, p);
        return NULL;
    }
    memcpy(out, p, len);
    out[len] = 0;
    rt.FreeCString(ctx, p);
    if (out_len)
        *out_len = len;
    return out;
}

static char *js_cstr(MBJSContext *ctx, MBJSValueConst v)
{
    return js_cstr_len(ctx, v, NULL);
}

static MBJSValue js_str(MBJSContext *ctx, const char *s, size_t len)
{
    if (!s)
        return rt.NewStringLen(ctx, "", 0);
    return rt.NewStringLen(ctx, s, len);
}

static MBJSValue js_error(MBJSContext *ctx, const char *what)
{
    rt.ThrowTypeError(ctx, "mochifile: %s", what);
    return MBJS_EXCEPTION;
}

static int hex_nibble(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static const char HEXDIG[] = "0123456789abcdef";

/** hex string -> malloc'd bytes. *out_len gets the byte count. */
static unsigned char *hex_to_bytes(const char *hex, size_t hex_len, size_t *out_len)
{
    unsigned char *out;
    size_t i, n = 0;
    if (hex_len & 1) return NULL;
    out = (unsigned char *)malloc(hex_len / 2 + 1);
    if (!out) return NULL;
    for (i = 0; i + 1 < hex_len; i += 2) {
        int hi = hex_nibble(hex[i]);
        int lo = hex_nibble(hex[i + 1]);
        if (hi < 0 || lo < 0) {
            free(out);
            return NULL;
        }
        out[n++] = (unsigned char)((hi << 4) | lo);
    }
    *out_len = n;
    return out;
}

/** bytes -> malloc'd hex string (no NUL terminator in the length). */
static char *bytes_to_hex(const unsigned char *b, size_t n)
{
    char *out = (char *)malloc(n * 2 + 1);
    size_t i;
    if (!out) return NULL;
    for (i = 0; i < n; i++) {
        out[i * 2] = HEXDIG[(b[i] >> 4) & 0xf];
        out[i * 2 + 1] = HEXDIG[b[i] & 0xf];
    }
    out[n * 2] = 0;
    return out;
}

static MBJSValue file_read_hex(MBJSContext *ctx, MBJSValueConst this_val,
                               int argc, MBJSValueConst *argv)
{
    char *path;
    FILE *f;
    long size;
    unsigned char *buf;
    char *hex;
    MBJSValue out;
    (void)this_val;
    if (argc < 1)
        return js_error(ctx, "readHex needs a path");
    path = js_cstr(ctx, argv[0]);
    if (!path)
        return js_error(ctx, "readHex path conversion failed");
    f = fopen(path, "rb");
    if (!f) {
        free(path);
        return js_str(ctx, "", 0); /* missing file = empty, never an exception */
    }
    if (fseek(f, 0, SEEK_END) != 0 || (size = ftell(f)) < 0) {
        fclose(f);
        free(path);
        return js_str(ctx, "", 0);
    }
    rewind(f);
    buf = (unsigned char *)malloc((size_t)size + 1);
    if (!buf) {
        fclose(f);
        free(path);
        return js_error(ctx, "readHex out of memory");
    }
    {
        size_t got = fread(buf, 1, (size_t)size, f);
        hex = bytes_to_hex(buf, got);
        free(buf);
    }
    fclose(f);
    free(path);
    if (!hex)
        return js_error(ctx, "readHex hex conversion failed");
    out = js_str(ctx, hex, strlen(hex));
    free(hex);
    return out;
}

static MBJSValue file_write_hex(MBJSContext *ctx, MBJSValueConst this_val,
                                int argc, MBJSValueConst *argv, int append)
{
    char *path, *hex;
    size_t hex_len = 0, byte_len = 0;
    unsigned char *bytes;
    FILE *f;
    int rc = 0;
    (void)this_val;
    if (argc < 2)
        return js_error(ctx, "writeHex needs path and hex");
    path = js_cstr(ctx, argv[0]);
    hex = js_cstr_len(ctx, argv[1], &hex_len);
    if (!path || !hex) {
        free(path);
        free(hex);
        return js_error(ctx, "writeHex conversion failed");
    }
    bytes = hex_to_bytes(hex, hex_len, &byte_len);
    free(hex);
    if (!bytes && hex_len) {
        free(path);
        return js_error(ctx, "writeHex hex decode failed");
    }
    f = fopen(path, append ? "ab" : "wb");
    if (!f) {
        free(path);
        free(bytes);
        return js_error(ctx, "writeHex could not open file");
    }
    if (byte_len && fwrite(bytes, 1, byte_len, f) != byte_len)
        rc = -1;
    if (fclose(f) != 0)
        rc = -1;
    free(path);
    free(bytes);
    return MBJS_NewInt32(ctx, rc);
}

static MBJSValue file_write_hex_fn(MBJSContext *ctx, MBJSValueConst this_val,
                                   int argc, MBJSValueConst *argv)
{
    return file_write_hex(ctx, this_val, argc, argv, 0);
}

static MBJSValue file_append_hex_fn(MBJSContext *ctx, MBJSValueConst this_val,
                                    int argc, MBJSValueConst *argv)
{
    return file_write_hex(ctx, this_val, argc, argv, 1);
}

static MBJSValue file_exists(MBJSContext *ctx, MBJSValueConst this_val,
                             int argc, MBJSValueConst *argv)
{
    char *path;
    DWORD attrs;
    int found;
    (void)this_val;
    if (argc < 1)
        return MBJS_NewInt32(ctx, 0);
    path = js_cstr(ctx, argv[0]);
    if (!path)
        return MBJS_NewInt32(ctx, 0);
    attrs = GetFileAttributesA(path);
    found = (attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY));
    free(path);
    return MBJS_NewInt32(ctx, found ? 1 : 0);
}

static MBJSValue file_remove(MBJSContext *ctx, MBJSValueConst this_val,
                             int argc, MBJSValueConst *argv)
{
    char *path;
    int rc;
    (void)this_val;
    if (argc < 1)
        return MBJS_NewInt32(ctx, -1);
    path = js_cstr(ctx, argv[0]);
    if (!path)
        return MBJS_NewInt32(ctx, -1);
    rc = DeleteFileA(path) ? 0 : -1;
    free(path);
    return MBJS_NewInt32(ctx, rc);
}

static int mod_init(MBJSContext *ctx, MBJSModuleDef *m)
{
    const MBJSCFunctionListEntry tab[] = {
        MBJS_CFUNC_DEF("readHex", 1, file_read_hex),
        MBJS_CFUNC_DEF("writeHex", 2, file_write_hex_fn),
        MBJS_CFUNC_DEF("appendHex", 2, file_append_hex_fn),
        MBJS_CFUNC_DEF("exists", 1, file_exists),
        MBJS_CFUNC_DEF("remove", 1, file_remove),
    };
    return rt.SetModuleExportList(ctx, m, tab, 5);
}

MBJS_MODULE_EXTERN MBJSModuleDef *mbjs_init_module(MBJSContext *ctx,
                                                   const char *name)
{
    const MBJSCFunctionListEntry tab[] = {
        MBJS_CFUNC_DEF("readHex", 1, file_read_hex),
        MBJS_CFUNC_DEF("writeHex", 2, file_write_hex_fn),
        MBJS_CFUNC_DEF("appendHex", 2, file_append_hex_fn),
        MBJS_CFUNC_DEF("exists", 1, file_exists),
        MBJS_CFUNC_DEF("remove", 1, file_remove),
    };
    const char *missing = mbjs_runtime_resolve(&rt);
    MBJSModuleDef *m;
    if (missing)
        return NULL;
    m = rt.NewCModule(ctx, name ? name : "mochifile", mod_init);
    if (!m)
        return NULL;
    if (rt.AddModuleExportList(ctx, m, tab, 5) != 0)
        return NULL;
    return m;
}