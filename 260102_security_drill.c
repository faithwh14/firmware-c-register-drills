#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

typedef enum {
    ST_OK        = 0,
    ST_INVALID   = 1,
    ST_OVERFLOW  = 2,
    ST_NOT_FOUND = 3,
    ST_TODO      = 99
} status_t;


/* =====================================================================
 * S1: SAFE MATH                                                  [DONE]
 * Order: check -> operate -> write OUT
 * ===================================================================== */

status_t safe_add_u32(uint32_t a, uint32_t b, uint32_t *r)
{
    if (r == NULL) {
        return ST_INVALID;
    }
    if ((UINT32_MAX - a) < b) {
        *r = UINT32_MAX;
        return ST_OVERFLOW;
    }
    
    *r = a + b;

    return ST_OK;
}

status_t safe_mul_u32(uint32_t a, uint32_t b, uint32_t *r)
{
    if (r == NULL) {
        return ST_INVALID;
    }
    
    if (a == 0 || b == 0) {
        *r = a * b;
        return ST_OK;
    }
    
    if ((UINT32_MAX / a) < b) {
        *r = UINT32_MAX;
        return ST_OVERFLOW;
    }
    
    *r = a * b;
    
    return ST_OK;
}

/* count * elem + hdr */
status_t alloc_size(uint32_t count, uint32_t elem, uint32_t hdr, uint32_t *r)
{
    status_t status;
    uint32_t BufferSize = 0;
    
    if (r == NULL) {
        return ST_INVALID;
    }

    if ((status = safe_mul_u32(count, elem, &BufferSize)) != ST_OK) {
        printf("st overflow for count * element\n");
        *r = UINT32_MAX;
        return status;
    }
    
    if ((status = safe_add_u32(BufferSize, hdr, r)) != ST_OK) {
        printf("st overflow for buffersize + header\n");
        return status;
    }
    
    return ST_OK;
}


/* =====================================================================
 * S2: TLV WALK                                                   [TODO]
 * Record: type(1) | len(2, little-endian, includes header) | value
 *
 *   type matches, record valid   -> ST_OK, *val = value, *val_len = len - 3
 *   exactly 0 bytes left         -> ST_NOT_FOUND
 *   1 or 2 bytes left            -> ST_INVALID
 *   len < 3                      -> ST_INVALID
 *   len > bytes left             -> ST_INVALID
 *   any non-OK return            -> *val = NULL, *val_len = 0
 *
 * Order: remaining -> header -> len sane -> match? -> advance
 * ===================================================================== */

// status_t tlv_find(const uint8_t *buf, size_t size, uint8_t type,
//                   const uint8_t **val, size_t *val_len)
// {
//     // uint8_t typeIdx = 0;
//     size_t typeIdx = 0;
//     uint16_t tLen = 0;
//     uint8_t tVal = 0;
//     size_t  tValLen = 0;
    
//     for (int it = 0; it < size; it++) {
//         if (it == typeIdx) {
//             tLen = buf[typeIdx + 1] | (buf[typeIdx + 2] << 8);
//             // check type
//             if (buf[typeIdx] == type) {
//                 *val = buf + typeIdx + 3;
//                 *val_len = tLen - 3;
//                 return ST_OK;
//             }
//         }
//         if (it == typeIdx + 1) {
//             // typeIdx += buf[typeIdx + 1];
//             typeIdx += tLen;
//         }
//     }
//     *val = NULL;
//     *val_len = 0;
    
//     return ST_NOT_FOUND;
// }

#define TLV_HEADER_SIZE  3

status_t tlv_find(const uint8_t *buf, size_t size, uint8_t type,
                  const uint8_t **val, size_t *val_len)
{
    size_t off = 0;

    *val = NULL;
    *val_len = 0;

    while (off < size) {
        size_t remaining = size - off;

        if (remaining < TLV_HEADER_SIZE) {                    // A: no room for a header
            return ST_INVALID;
        }

        size_t len = buf[off + 1] | (buf[off + 2] << 8);

        if (len < TLV_HEADER_SIZE) {                    // B: len smaller than the header
            return ST_INVALID;
        }
        if (len > remaining) {                    // C: record runs past the end
            return ST_INVALID;
        }

        if (buf[off] == type) {
            *val     = buf + off + TLV_HEADER_SIZE;
            *val_len = len - TLV_HEADER_SIZE;
            return ST_OK;
        }

        off += len;
    }

    return ST_NOT_FOUND;
}


/* =====================================================================
 * TESTS (do not edit)
 * ===================================================================== */

#define MAX UINT32_MAX
static int pass, total;

static void result(const char *name, int ok)
{
    total++;
    pass += ok;
    printf("%s  %s\n", ok ? "PASS" : "FAIL", name);
}

static void summary(const char *drill)
{
    printf("%s TOTAL %d/%d\n\n", drill, pass, total);
    pass = total = 0;
}

/* ---------- S1 tests ---------- */

static void check(const char *name, status_t s, uint32_t r,
                  status_t want_s, uint32_t want_r)
{
    result(name, s == want_s && r == want_r);
}

static void test_s1(void)
{
    uint32_t r;
    status_t s;

#define T(name, call, ws, wr) \
    do { r = 0xDEADBEEF; s = (call); check(name, s, r, ws, wr); } while (0)

    T("add 2+3",            safe_add_u32(2, 3, &r),              ST_OK, 5);
    T("add exactly MAX",    safe_add_u32(MAX - 1, 1, &r),        ST_OK, MAX);
    T("add MAX+1 wraps",    safe_add_u32(MAX, 1, &r),            ST_OVERFLOW, MAX);
    T("add MAX+0",          safe_add_u32(MAX, 0, &r),            ST_OK, MAX);

    T("mul 6*7",            safe_mul_u32(6, 7, &r),              ST_OK, 42);
    T("mul by zero",        safe_mul_u32(5, 0, &r),              ST_OK, 0);
    T("mul zero first",     safe_mul_u32(0, 5, &r),              ST_OK, 0);
    T("mul exactly MAX",    safe_mul_u32(0x55555555, 3, &r),     ST_OK, MAX);
    T("mul 2^32 wraps",     safe_mul_u32(0x10000, 0x10000, &r),  ST_OVERFLOW, MAX);

    T("alloc 10*16+32",     alloc_size(10, 16, 32, &r),          ST_OK, 192);
    T("alloc count 0",      alloc_size(0, 16, 32, &r),           ST_OK, 32);
    T("alloc mul wraps",    alloc_size(0x10000001, 16, 0, &r),   ST_OVERFLOW, MAX);
    T("alloc add wraps",    alloc_size(0x0FFFFFFF, 16, 16, &r),  ST_OVERFLOW, MAX);

    summary("S1");
}

/* ---------- S2 tests ---------- */

static void t2(const char *name, const uint8_t *buf, size_t size, uint8_t type,
               status_t want_s, const uint8_t *want_val, size_t want_len)
{
    static const uint8_t garbage = 0;
    const uint8_t *val = &garbage;
    size_t len = 0xDEAD;
    status_t s = tlv_find(buf, size, type, &val, &len);
    result(name, s == want_s && val == want_val && len == want_len);
}

static void test_s2(void)
{
    static const uint8_t good[] = { 0x01, 5,0, 0xAA,0xBB,
                                    0x02, 4,0, 0xCC,
                                    0x03, 3,0 };
    static const uint8_t dup[]  = { 0x07, 4,0, 0x11,   0x07, 4,0, 0x22 };
    static const uint8_t tail[] = { 0x01, 4,0, 0xAA,   0x02, 4 };
    static const uint8_t len0[] = { 0x01, 0,0, 0xAA };
    static const uint8_t len2[] = { 0x02, 2,0, 0xAA };
    static const uint8_t over[] = { 0x02, 5,0, 0xAA };
    static const uint8_t big[300] = { 0x01, 0x2A,0x01 };   /* len = 0x012A = 298 */

    t2("1  first record",          good, sizeof good, 0x01, ST_OK, good + 3, 2);
    t2("2  second record",         good, sizeof good, 0x02, ST_OK, good + 8, 1);
    t2("3  last, empty value",     good, sizeof good, 0x03, ST_OK, good + 12, 0);
    t2("4  not found, clean end",  good, sizeof good, 0x09, ST_NOT_FOUND, NULL, 0);
    t2("5  empty buffer",          good, 0,           0x01, ST_NOT_FOUND, NULL, 0);
    t2("6  duplicate: first wins", dup,  sizeof dup,  0x07, ST_OK, dup + 3, 1);
    t2("7  two-byte length",       big,  298,         0x01, ST_OK, big + 3, 295);
    t2("8  2 stray bytes at end",  tail, sizeof tail, 0x02, ST_INVALID, NULL, 0);
    t2("9  match but len too big", over, sizeof over, 0x02, ST_INVALID, NULL, 0);
    t2("10 match but len < 3",     len2, sizeof len2, 0x02, ST_INVALID, NULL, 0);
    t2("11 len = 0 (hang = bug)",  len0, sizeof len0, 0x02, ST_INVALID, NULL, 0);

    summary("S2");
}

/* ---------- main ---------- */

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);

    test_s1();
    test_s2();

    return 0;
}
