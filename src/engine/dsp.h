/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026-2027 momo20261121 */
#ifndef STAGE
#define STAGE __attribute__((noinline))
#endif

#define FRAMES _Pragma("clang loop unroll_count(4)") for (int32_t n = 0; n < BLK; n++)
#define KEEP(x) __asm__("" : "+r"(x));

#ifdef __PI32V2__
QUICK int64_t wide(int32_t a, int32_t b) {
    int64_t p;
    __asm__("%0 = %1 * %2 (s)" : "=r"(p) : "r"(a), "r"(b));
    return p;
}

QUICK int64_t plus(int64_t p, int32_t a, int32_t b) {
    __asm__("%0 += %1 * %2 (s)" : "+r"(p) : "r"(a), "r"(b));
    return p;
}

QUICK int32_t mq(int32_t a, int32_t b) {
    int64_t p;
    __asm__("%0 = %1 * %2 (s)\n\t%0 >>= 15" : "=r"(p) : "r"(a), "r"(b));
    return (int32_t)p;
}
#else
QUICK int64_t wide(int32_t a, int32_t b) {
    return (int64_t)a * b;
}

QUICK int64_t plus(int64_t p, int32_t a, int32_t b) {
    return p + (int64_t)a * b;
}

QUICK int32_t mq(int32_t a, int32_t b) {
    return (int32_t)(((int64_t)a * b) >> 15);
}
#endif
#define BY(name, m, s)                                           \
    QUICK int32_t name(int32_t x) {                              \
        return ((int32_t)(wide(x, m) >> 32) >> (s)) - (x >> 31); \
    }

BY(by3, 0x55555556, 0)
BY(by5, 0x66666667, 1) BY(by6, 0x2AAAAAAB, 0) BY(by9, 0x38E38E39, 1) BY(by10, 0x66666667, 2)
    BY(by1000, 0x10624DD3, 6) QUICK int32_t by7(int32_t x) {
    return (((int32_t)(wide(x, (int32_t)0x92492493) >> 32) + x) >> 2) - (x >> 31);
}

QUICK int32_t m16(int32_t a, int32_t b) {
    return (a * b) >> 15;
}

QUICK int32_t rd(const int16_t *t, uint32_t ph) {
    uint32_t i = ph >> 19;
    int32_t f = (int32_t)((ph >> 4) & 32767), a = t[i], b = t[(i + 1) & 8191];
    return a + (((b - a) * f) >> 15);
}

QUICK int32_t tap(const int16_t *b, int32_t len, int32_t at, int32_t d) {
    int32_t i = at - (d >> 8);
    if (i < 0)
        i += len;
    int32_t j = i ? i - 1 : len - 1;
    return b[i] + (((b[j] - b[i]) * (d & 255)) >> 8);
}

QUICK int32_t curve(int32_t x) {
    return (x * 3 - m16(m16(x, x), x)) >> 1;
}

STAGE static void lp1(Bq *f, const int32_t *c, int32_t *b) {
    int32_t x1 = f->x1, x2 = f->x2, y1 = f->y1, y2 = f->y2, r = f->r, *z = b + BLK;
    const int32_t c0 = c[0], c1 = c[1], c2 = c[2];
    do {
        int64_t y;
        int32_t x = b[0];
        x2 += x + 2 * x1;
        y = plus(plus(plus(r, c1, y1), c2, y2), c0, x2);
        x2 = x;
        r = (int32_t)y & 0xFFFFFFF;
        b[0] = y2 = (int32_t)(y >> 28);
        x = b[1];
        x1 += x + 2 * x2;
        y = plus(plus(plus(r, c1, y2), c2, y1), c0, x1);
        x1 = x;
        r = (int32_t)y & 0xFFFFFFF;
        b[1] = y1 = (int32_t)(y >> 28);
        b += 2;
    } while (b != z);
    f->x1 = x1;
    f->x2 = x2;
    f->y1 = y1;
    f->y2 = y2;
    f->r = r;
}

QUICK void lp4(Bq *f, const int32_t *c, int32_t *b) {
    lp1(f, c, b);
    lp1(f + 1, c, b);
}
