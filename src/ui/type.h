/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026-2027 momo20261121 */
#include "sans.h"
#define PX(x) ((x) * 256)

enum { MEDIUM, HEAVY };

enum { LEFT, CENTRE, RIGHT };

static void clip(Ui *u, int32_t up, int32_t end) {
    UiView *v = u->v;
    v->up = up > u->y0 ? up : u->y0;
    v->end = end < u->y1 ? end : u->y1;
}

FAST static void part_of(int16_t *a, int32_t c, int32_t xa, int32_t xb, int32_t d) {
    int32_t in = d * (512 - (xa + xb - c * 512)) >> 9;
    a[c] = (int16_t)(a[c] + in);
    a[c + 1] = (int16_t)(a[c + 1] + d - in);
}

FAST static void side(Ui *u, int32_t x0, int32_t y0, int32_t x1, int32_t y1) {
    UiView *v = u->v;
    int32_t way = 16, up = v->up * 256, end = v->end * 256;
    if ((y0 <= up && y1 <= up) || (y0 >= end && y1 >= end) || y0 == y1)
        return;
    if (y0 > y1) {
        int32_t t = x0;
        x0 = x1;
        x1 = t;
        t = y0;
        y0 = y1;
        y1 = t;
        way = -16;
    }
    x0 = lim(x0, 0, PX(240));
    x1 = lim(x1, 0, PX(240));
    int32_t slope = x0 == x1 ? 0 : (x1 - x0) * 16384 / (y1 - y0), y = y0 > up ? y0 : up,
            x = x0 + (slope * (y - y0) >> 14);
    if (y1 > end)
        y1 = end;
    int32_t lo = x, hi = x;
    while (y < y1) {
        int32_t next = (y | 255) + 1;
        if (next > y1)
            next = y1;
        int32_t to = x0 + (slope * (next - y0) >> 14), a = x < to ? x : to, b = x < to ? to : x, c = a >> 8,
                d = (next - y) * way;
        int16_t *row = v->cover[(y >> 8) - u->y0];
        if (b <= (c + 1) * 256)
            part_of(row, c, a, b, d);
        else {
            int32_t each = d * 4096 / (b - a), left = d;
            for (; b > (c + 1) * 256; c++) {
                int32_t e = (c + 1) * 256, n = each * (e - a) >> 12;
                part_of(row, c, a, e, n);
                left -= n;
                a = e;
            }
            part_of(row, c, a, b, left);
        }
        y = next;
        x = to;
    }
    if (x < lo)
        lo = x;
    if (x > hi)
        hi = x;
    lo >>= 8;
    hi = (hi >> 8) + 2;
    if (lo < v->lo)
        v->lo = lo;
    if (hi > v->hi)
        v->hi = hi;
}

FAST static void blend(uint16_t *p, uint32_t c, int32_t a) {
    uint32_t o = (uint16_t)(*p >> 8 | *p << 8);
    o = (o | o << 16) & 0x07E0F81Fu;
    o = (o + ((c - o) * (uint32_t)a >> 5)) & 0x07E0F81Fu;
    o |= o >> 16;
    *p = (uint16_t)((o & 0xFF00u) >> 8 | (o & 255u) << 8);
}

FAST static void fill(Ui *u, uint32_t colour) {
    UiView *v = u->v;
    uint16_t whole = dot565(u, colour);
    uint32_t c = (uint16_t)(whole >> 8 | whole << 8);
    c = (c | c << 16) & 0x07E0F81Fu;
    int32_t lo = v->lo, hi = v->hi < 240 ? v->hi : 240;
    if (lo >= v->hi)
        return;
    for (int32_t y = v->up; y < v->end; y++) {
        int16_t *a = v->cover[y - u->y0];
        uint16_t *p = u->px + (y - u->y0) * 240;
        int32_t sum = 0;
        for (int32_t x = lo; x < hi;) {
            sum += a[x];
            a[x] = 0;
            int32_t n = (sum < 0 ? -sum : sum) + 64;
            if (n < 128) {
                do
                    x++;
                while (x < hi && !a[x]);
            } else if (n >= 4096) {
                do
                    p[x++] = whole;
                while (x < hi && !a[x]);
            } else
                do
                    blend(p + x++, c, n >> 7);
                while (x < hi && !a[x]);
        }
        a[240] = a[241] = 0;
    }
    v->lo = 240;
    v->hi = 0;
}

static void slab(Ui *u, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t c) {
    if (w <= 0)
        return;
    clip(u, 0, 240);
    side(u, x, y, x, y + h);
    side(u, x + w, y + h, x + w, y);
    fill(u, c);
}

static const Letter *letter(char c, int32_t heavy) {
    int32_t i = c - 32;
    return &LETTERS[!heavy][i < 0 || i > 91 ? 0 : i];
}

static int32_t length(const char *s, int32_t heavy) {
    int32_t n = 0;
    while (*s)
        n += letter(*s++, heavy)->wide;
    return n;
}

static void point(int32_t i, int32_t *x, int32_t *y, int32_t *on, int32_t *last) {
    const uint8_t *p = POINTS + i * 3;
    uint32_t q = (uint32_t)(p[0] << 16 | p[1] << 8 | p[2]);
    *x = (int32_t)(q >> 2 & 1023) - 32;
    *y = (int32_t)(q >> 12) - 240;
    *on = q >> 1 & 1;
    *last = q & 1;
}

static void curve_to(Ui *u, int32_t x0, int32_t y0, int32_t cx, int32_t cy, int32_t x1, int32_t y1) {
    int32_t bx = x0 - 2 * cx + x1, by = y0 - 2 * cy + y1, d = (bx < 0 ? -bx : bx) + (by < 0 ? -by : by),
            k = d < 80     ? 0
                : d < 320  ? 1
                : d < 1280 ? 2
                           : 3,
            n = 1 << k, px = x0, py = y0;
    int32_t up = u->v->up * 256, end = u->v->end * 256;
    if ((y0 >= end && cy >= end && y1 >= end) || (y0 <= up && cy <= up && y1 <= up))
        return;
    for (int32_t i = 1; i <= n; i++) {
        int32_t x = x0 + ((2 * (cx - x0) * i * n + bx * i * i) >> (2 * k)),
                y = y0 + ((2 * (cy - y0) * i * n + by * i * i) >> (2 * k));
        side(u, px, py, x, y);
        px = x;
        py = y;
    }
}

static void outline(Ui *u, const Letter *l, int32_t x, int32_t y, int32_t sx, int32_t sy) {
    int32_t start = 1, fx = 0, fy = 0, px = 0, py = 0, cx = 0, cy = 0, held = 0;
    for (int32_t i = l->at, n = i + l->n; i < n; i++) {
        int32_t a, b, on, last;
        point(i, &a, &b, &on, &last);
        a = x + (a * sx >> 10);
        b = y - (b * sy >> 10);
        if (start) {
            fx = px = a;
            fy = py = b;
            start = 0;
        } else if (on) {
            if (held)
                curve_to(u, px, py, cx, cy, a, b);
            else
                side(u, px, py, a, b);
            held = 0;
            px = a;
            py = b;
        } else {
            if (held) {
                int32_t mx = (cx + a) >> 1, my = (cy + b) >> 1;
                curve_to(u, px, py, cx, cy, mx, my);
                px = mx;
                py = my;
            }
            cx = a;
            cy = b;
            held = 1;
        }
        if (last) {
            if (held)
                curve_to(u, px, py, cx, cy, fx, fy);
            else
                side(u, px, py, fx, fy);
            held = 0;
            start = 1;
        }
    }
}

static void type(Ui *u, const char *s, int32_t x, int32_t y, int32_t size, uint32_t c, int32_t heavy) {
    clip(u, 0, 240);
    if (y + (size >> 2) <= PX(u->y0) || y - size + (size >> 3) >= PX(u->y1))
        return;
    for (; *s; s++) {
        const Letter *l = letter(*s, heavy);
        if (l->n)
            outline(u, l, x, y, size, size);
        x += l->wide * size >> 10;
    }
    fill(u, c);
}

static int32_t small(Ui *u, const char *s, int32_t x, int32_t y, uint32_t c, int32_t half, int32_t al,
                     int32_t max, int32_t heavy) {
    int32_t n = length(s, heavy), w;
    while ((w = n * half >> 3) > max && half > 17)
        half--;
    type(u, s, al == LEFT ? x : al == CENTRE ? x - (w >> 1) : x - w, y, half * 128, c, heavy);
    return w;
}

static void squeeze(Ui *u, const char *s, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t c) {
    clip(u, 0, 240);
    if (y + (h >> 2) <= PX(u->y0) || y - h - (h >> 3) >= PX(u->y1) || w <= 0)
        return;
    int32_t lo = 9999, hi = -9999, at = 0, sy = h * 100 / 72;
    for (const char *q = s; *q; q++) {
        const Letter *l = letter(*q, HEAVY);
        if (q == s || !q[1])
            for (int32_t i = 0; i < l->n; i++) {
                int32_t a, b, on, last;
                point(l->at + i, &a, &b, &on, &last);
                a += at;
                if (a < lo)
                    lo = a;
                if (a > hi)
                    hi = a;
            }
        at += l->wide;
    }
    if (hi <= lo)
        return;
    int32_t sx = w * 1024 / (hi - lo);
    at = -lo;
    for (; *s; s++) {
        const Letter *l = letter(*s, HEAVY);
        outline(u, l, x + (at * sx >> 10), y, sx, sy);
        at += l->wide;
    }
    fill(u, c);
}

static void arrow(Ui *u, int32_t x, int32_t y, int32_t d, uint32_t c) {
    clip(u, 0, 240);
    int32_t b = x - d * PX(5), h = PX(4);
    if (d > 0) {
        side(u, b, y - h, b, y + h);
        side(u, b, y + h, x, y);
        side(u, x, y, b, y - h);
    } else {
        side(u, x, y, b, y + h);
        side(u, b, y + h, b, y - h);
        side(u, b, y - h, x, y);
    }
    fill(u, c);
}

static int32_t in_word(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
}

static char *lower(char *o, const char *s) {
    static Names KEEP[] = {"BPM", "LFO", "FX", "S&H", "HZ"};
    char *b = o;
    int32_t frac = 0;
    while (*s) {
        int32_t n = 0;
        if (o == b || !in_word(o[-1]))
            for (int32_t i = 0; i < 5 && !n; i++) {
                n = len(KEEP[i]);
                if (!same(s, KEEP[i], (uint32_t)n) || in_word(s[n]))
                    n = 0;
                else if (i == 4) {
                    *o++ = 'H';
                    *o++ = 'z';
                    s += 2;
                }
            }
        if (n) {
            if (o == b || o[-1] != 'z' || n > 2)
                while (n--)
                    *o++ = *s++;
            continue;
        }
        if (*s == '/')
            frac = 1;
        else if (frac && *s == ' ' && s[1] == 'T' && !in_word(s[2])) {
            *o++ = *s++;
            *o++ = *s++;
            continue;
        } else if (*s < '0' || *s > '9')
            frac = 0;
        *o++ = *s >= 'A' && *s <= 'Z' ? (char)(*s + 32) : *s;
        s++;
    }
    *o = 0;
    return b;
}

static char *low(char *o, const char *s) {
    lower(o, s);
    if (*o >= 'a' && *o <= 'z')
        *o = (char)(*o - 32);
    return o;
}

static char *cased(char *o, const char *s) {
    low(o, s);
    for (char *q = o; *q; q++)
        if (*q == ' ' && q[1] >= 'a' && q[1] <= 'z')
            q[1] = (char)(q[1] - 32);
    return o;
}

static void loop_line(Ui *u, int32_t w, int32_t y, int32_t h, uint32_t c, uint32_t dull) {
    int32_t n = loop_bars(u), gap = n > 8 ? PX(1) / 2 : PX(1);
    for (int32_t i = 0; i < n; i++) {
        int32_t x = PX(230) - w + (w + gap) * i / n, l = (w + gap) / n - gap, on = loop_in(u, i, l);
        slab(u, x, y, l, h, dull);
        slab(u, x, y, on, h, c);
    }
}

static void top_bar(Ui *u, uint32_t ink, uint32_t bg) {
    int32_t half = 0,
            hold = lstate(u) == L_EMPTY ? 230
                   : loop_bars(u) > 9   ? 171
                                        : 178,
            most = u->hold && hold < 230 ? 2 * (hold - 150) : 80;
    if (u->y0 >= 25)
        return;
    if (u->playing) {
        clip(u, 0, 240);
        side(u, PX(8), PX(7), PX(15), PX(23) / 2);
        side(u, PX(15), PX(23) / 2, PX(8), PX(16));
        side(u, PX(8), PX(16), PX(8), PX(7));
        fill(u, ink);
    } else {
        box(u, 8, 7, 2, 9, ink);
        box(u, 12, 7, 2, 9, ink);
    }
    for (int32_t i = 1; i >= 0; i--) {
        int32_t sl = u->s.glo.bar[i], icon = sl == SL_BATTERY ? PX(18) : 0,
                x = i ? PX(120) + icon / 2 : PX(20) + icon;
        char a[24], s[24];
        slot(u, sl, a);
        if (!*a)
            continue;
        cased(s, a);
        int32_t w = small(u, s, x, PX(16), ink, 24, i, (i ? PX(most) : PX(94) - half) - icon, HEAVY);
        if (i)
            half = (w + icon) / 2;
        if (icon) {
            int32_t q = ((i ? x - w / 2 : x) - icon + 128) >> 8;
            box(u, q, 8, 12, 7, ink);
            box(u, q + 12, 10, 1, 3, ink);
            box(u, q + 1, 9, 10, 5, bg);
            box(u, q + 2, 10, (lim(u->battery, 0, 100) * 8 + 50) / 100, 3, ink);
        }
    }
    if (u->hold)
        small(u, "Hold", PX(hold), PX(16), ink, 24, RIGHT, PX(220), HEAVY);
}

static void message(Ui *u, uint32_t back, uint32_t ink) {
    char s[32];
    if (!toasting(u))
        return;
    box(u, 0, 92, 240, 52, back);
    small(u, low(s, u->ta), PX(120), PX(*u->tb ? 116 : 124), ink, 40, CENTRE, PX(216), HEAVY);
    if (*u->tb)
        small(u, low(s, u->tb), PX(120), PX(134), ink, 24, CENTRE, PX(216), MEDIUM);
}

static void beside_row(Ui *u, const Page *p, int32_t y, int32_t half, uint32_t c, uint32_t dull,
                       uint32_t tip) {
    char s[24];
    small(u, low(s, p->n ? p->sub[u->sub] : p->title), PX(120), y, c, half, CENTRE, PX(84), HEAVY);
    for (int32_t d = -1; d < 2; d += 2) {
        if (!*beside(u, p, d))
            continue;
        small(u, low(s, beside(u, p, d)), PX(120 + d * 69), y, dull, half - 4, CENTRE, PX(62), MEDIUM);
        arrow(u, PX(120 + d * 112), y - PX(4), d, tip);
    }
}

static void whose(Ui *u, const Page *p, int32_t y, uint32_t c, uint32_t layer, int32_t half, int32_t max) {
    char s[24];
    if (p->dom == D_KEY)
        small(u, cased(s, PRESET[u->s.preset]), PX(230), y, c, half, RIGHT, max, MEDIUM);
    else if (*sound_of(u))
        small(u, low(s, sound_of(u)), PX(230), y, layer, 24, RIGHT, PX(220), HEAVY);
}
