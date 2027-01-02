#include <stdint.h>
#include <stdio.h>

typedef enum {
    ST_OK       = 0,
    ST_INVALID  = 1,
    ST_OVERFLOW = 2,
    ST_TODO     = 99
} status_t;

/* ---------- YOUR CODE ---------- */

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

/* ---------- TESTS (do not edit) ---------- */

#define MAX UINT32_MAX
static int pass, total;

static void check(const char *name, status_t s, uint32_t r,
                  status_t want_s, uint32_t want_r)
{
    int ok = (s == want_s && r == want_r);
    total++;
    pass += ok;
    printf("%s  %s\n", ok ? "PASS" : "FAIL", name);
}

int main(void)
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
    T("mul exactly MAX",    safe_mul_u32(0x55555555, 3, &r),     ST_OK, MAX);
    T("mul 2^32 wraps",     safe_mul_u32(0x10000, 0x10000, &r),  ST_OVERFLOW, MAX);

    T("alloc 10*16+32",     alloc_size(10, 16, 32, &r),          ST_OK, 192);
    T("alloc mul wraps",    alloc_size(0x10000001, 16, 0, &r),   ST_OVERFLOW, MAX);
    T("alloc add wraps",    alloc_size(0x0FFFFFFF, 16, 16, &r),  ST_OVERFLOW, MAX);

    printf("\nS1 TOTAL %d/%d\n", pass, total);
    return 0;
}
