/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026-2027 momo20261121 */
#include "sky.h"
#define PLACES ((int32_t)(sizeof MAP / sizeof *MAP))
#define NIGHT 0x04060Du
#define PALE 0xF0F3F8u
#define QUIET 0x96A0B4u
static const uint8_t SKY[4][2][3] = {{{76, 201, 255}, {50, 80, 220}},
                                     {{255, 104, 92}, {190, 40, 90}},
                                     {{98, 224, 152}, {30, 130, 116}},
                                     {{166, 132, 255}, {80, 76, 210}}};
static const uint32_t HEAT[6] = {0x96B8FFu, 0xBCD2FFu, 0xECF0FFu, 0xFFF4E2u, 0xFFDAA0u, 0xFFB470u};

static uint32_t hash(int32_t x, int32_t y, int32_t k) {
    uint32_t h = (uint32_t)x * 374761393u ^ (uint32_t)y * 668265263u ^ (uint32_t)k * 1274126177u;
    h = (h ^ h >> 13) * 1103515245u;
    h ^= h >> 16;
    return h * 2654435761u;
}

#define SHARE(percent) (42949673u * (percent))
#define PX16(x) ((x) * 65536)

static int32_t times(int32_t a, int32_t b) {
    return (int32_t)((int64_t)a * b >> 16);
}

static int32_t over(uint32_t a, uint32_t b, int32_t bits) {
    uint32_t q = a / b, r = a % b;
    while (bits--) {
        r <<= 1;
        q <<= 1;
        if (r >= b) {
            r -= b;
            q |= 1;
        }
    }
    return (int32_t)q;
}

static int32_t log2_(uint32_t v) {
    int32_t e = 0;
    while (v >= 131072u) {
        v >>= 1;
        e += 65536;
    }
    while (v < 65536u) {
        v <<= 1;
        e -= 65536;
    }
    for (int32_t b = 32768; b; b >>= 1) {
        v = (uint32_t)((uint64_t)v * v >> 16);
        if (v >= 131072u) {
            v >>= 1;
            e += b;
        }
    }
    return e;
}

static int32_t exp2_(int32_t x) {
    static const uint16_t UP[15] = {27146, 12400, 5932, 2902, 1435, 713, 356, 178, 89, 44, 22, 11, 6, 3, 1};
    uint32_t v = 65536;
    for (int32_t i = 0; i < 15; i++)
        if (x >> (15 - i) & 1)
            v += (uint32_t)((uint64_t)v * UP[i] >> 16);
    int32_t e = x >> 16;
    return (int32_t)(e < 0 ? v >> (e < -31 ? 31 : -e) : v << e);
}

static int32_t bell(int32_t x) {
    if (x < 0)
        x = -x;
    int32_t i = x >> 11;
    return i > 127 ? 0 : BELL[i] + ((BELL[i + 1] - BELL[i]) * (x & 2047) >> 11);
}

static int32_t warm(uint32_t h) {
    return h < SHARE(20)   ? 0
           : h < SHARE(45) ? 1
           : h < SHARE(68) ? 2
           : h < SHARE(82) ? 3
           : h < SHARE(94) ? 4
                           : 5;
}

typedef struct {
    int32_t a, b, h[4];
} Patch;

static int32_t noise(Patch *p, int32_t x, int32_t y, int32_t k) {
    int32_t a = x >> 16, b = y >> 16, f = (x & 65535) >> 1, g = (y & 65535) >> 1, *h = p->h;
    if (a != p->a || b != p->b) {
        if (b == p->b && a == p->a + 1) {
            h[0] = h[1];
            h[2] = h[3];
        } else {
            h[0] = (int32_t)(hash(a, b, k) >> 17);
            h[2] = (int32_t)(hash(a, b + 1, k) >> 17);
        }
        h[1] = (int32_t)(hash(a + 1, b, k) >> 17);
        h[3] = (int32_t)(hash(a + 1, b + 1, k) >> 17);
        p->a = a;
        p->b = b;
    }
    f = (f * f >> 15) * (98304 - 2 * f) >> 15;
    g = (g * g >> 15) * (98304 - 2 * g) >> 15;
    int32_t s = h[0] + ((h[1] - h[0]) * f >> 15), t = h[2] + ((h[3] - h[2]) * f >> 15);
    return s + ((t - s) * g >> 15);
}

#define AWAY(px) ((int32_t)((int64_t)(px) * far >> 8))
static const int32_t FINE[12] = {22795,   46730,   95796,   196382,   402584,   825296,
                                 1691857, 3468307, 7110030, 14575561, 29879901, 61253797};
static const uint16_t STRONG[12] = {32768, 24248, 17944, 13278, 9826, 7271,
                                    5381,  3982,  2947,  2180,  1613, 1194},
                      WHOLE[13] = {0,    32768, 18832, 14326, 12169, 10948, 10190,
                                   9693, 9356,  9122,  8957,  8839,  8754};

typedef struct {
    int32_t sum, bend, clump, gap;
} Noises;

static int32_t shine(const Noises *o, int32_t x, int32_t y, int32_t n) {
    int32_t v = (int32_t)((int64_t)o->sum * WHOLE[n] >> 15),
            c0 = lim((v - 16384) * 27 / 10 + 16384, 0, 32767);
    int32_t t = times(x, 27525) + times(y, 59638) + (o->bend - 16384) * 88, g = bell(t / 44),
            core = bell((x - 655360) / 42) * bell((y + 327680) / 30) >> 15;
    core = core * 5 >> 2;
    if (core > 32768)
        core = 32768;
    int32_t more = 19005 + (c0 * 9 / 25) - c0, c = c0 + (more > 0 ? core * more >> 15 : 0),
            dust = core < 32768 ? bell((t - 458752 + (o->clump - 16384) * 52) / 7) : 0;
    if (dust)
        dust = (dust * lim(o->gap * 2 - 16384, 0, 32768) >> 15) * (32768 - core) >> 15;
    return lim(3277 + c * 11 / 50 + (g * (c * 19 / 20 - 2621) >> 15) - (dust * g >> 15) * 11 / 20, 1638,
               32767);
}

static int32_t milky(Patch *p, int32_t x, int32_t y, int32_t n) {
    Noises o = {0, noise(p + 12, x / 70 + 196608, y / 70, 40), noise(p + 13, x / 24, y / 24, 41),
                noise(p + 14, x / 34, y / 34, 42)};
    for (int32_t i = 0; i < n; i++)
        o.sum += STRONG[i] * (noise(p + i, (int32_t)((int64_t)x * FINE[i] >> 20) + i * 9 * 65536,
                                    (int32_t)((int64_t)y * FINE[i] >> 20) - i * 5 * 65536, i) >>
                              2) >>
                 13;
    return shine(&o, x, y, n);
}

typedef struct {
    int32_t x, step, a, b, g, k, left, right;
} Lane;

FAST static int32_t edge_of(const Lane *l, int32_t a) {
    int32_t h = (int32_t)(hash(a, l->b, l->k) >> 17);
    return h + (((int32_t)(hash(a, l->b + 1, l->k) >> 17) - h) * l->g >> 15);
}

FAST static int32_t next(Lane *l) {
    int32_t a = l->x >> 16, f = (l->x & 65535) >> 1;
    if (a != l->a) {
        l->left = a == l->a + 1 ? l->right : edge_of(l, a);
        l->right = edge_of(l, a + 1);
        l->a = a;
    }
    l->x += l->step;
    f = (f * f >> 15) * (98304 - 2 * f) >> 15;
    return l->left + ((l->right - l->left) * f >> 15);
}

FAST static void along_row(Lane *l, Noises *o, int32_t n, int32_t much) {
    while (n--) {
        *o++ = (Noises){0, next(l + 12), next(l + 13), next(l + 14)};
        for (int32_t i = 0; i < much; i++)
            o[-1].sum += STRONG[i] * (next(l + i) >> 2) >> 13;
    }
}

static void lane(Lane *l, int32_t x, int32_t y, int32_t step, int32_t k) {
    int32_t g = (y & 65535) >> 1;
    l->x = x;
    l->step = step;
    l->a = 0x7FFFFFF0;
    l->b = y >> 16;
    l->g = (g * g >> 15) * (98304 - 2 * g) >> 15;
    l->k = k;
}

static void glows(UiView *v, UiCam c, int32_t row) {
    static const uint8_t WIDE[3] = {70, 24, 34};
    Lane l[15];
    Noises o[UI_GLOW];
    int32_t far = v->far, n = v->fine, x0 = c.x + AWAY(-120), dx = AWAY(4);
    for (; v->rows <= row && v->rows < UI_GLOW; v->rows++) {
        int32_t y = c.y + AWAY(v->rows * 4 - 122);
        int16_t *to = v->glow + v->rows * UI_GLOW;
        for (int32_t i = 0; i < n; i++)
            lane(l + i, (int32_t)((int64_t)x0 * FINE[i] >> 20) + i * 9 * 65536,
                 (int32_t)((int64_t)y * FINE[i] >> 20) - i * 5 * 65536,
                 (int32_t)((int64_t)dx * FINE[i] >> 20), i);
        for (int32_t i = 0; i < 3; i++)
            lane(l + 12 + i, x0 / WIDE[i] + (i ? 0 : 196608), y / WIDE[i], dx / WIDE[i], 40 + i);
        along_row(l, o, UI_GLOW, n);
        for (int32_t i = 0; i < UI_GLOW; i++)
            to[i] = (int16_t)shine(o + i, x0 + dx * i, y, n);
    }
}

FAST static void dots(const UiView *v, uint8_t *o, int32_t y, const int32_t *l) {
    const int16_t *a = v->glow + (y >> 2) * UI_GLOW, *b = a + UI_GLOW;
    int32_t g = y & 3, left = a[0] * 4 + (b[0] - a[0]) * g;
    for (int32_t x = 1; x <= 60; x++) {
        int32_t next_ = a[x] * 4 + (b[x] - a[x]) * g, up = (next_ - left) >> 2, w = left;
        uint32_t q = 0;
        for (int32_t i = 0; i < 4; i++, w += up) {
            int32_t t = (w >> 2) - l[i];
            q >>= 2;
            if (t >= 0)
                q |= t < 9102 ? 64u : t < 18204 ? 128u : 192u;
        }
        *o++ = (uint8_t)q;
        left = next_;
    }
}

static void fresh(Patch *p) {
    for (int32_t i = 0; i < 15; i++)
        p[i].a = p[i].b = 0x7FFFFFFF;
}

#define PER(k) ((k) < 0 ? 4642 : 9284 << (k))

static void look(Ui *u, UiCam c, int32_t still) {
    UiView *v = u->v;
    int32_t far = over(1u << 31, (uint32_t)c.z, 9), deep = log2_((uint32_t)c.z);
    v->far = far;
    v->deep = deep;
    v->fine = 4 + ((deep + 65535) >> 16);
    v->still = still;
    v->rows = v->lines = v->stars = 0;
    for (int32_t k = -1; k < UI_AGES - 1; k++)
        v->from[k + 1] = k <= (deep + 65535) >> 16 ? times(c.y - AWAY(124), PER(k)) >> 16 : 0;
}

static void see(Ui *u, int32_t end) {
    UiView *v = u->v;
    UiCam c = u->sky.sky;
    int32_t far = v->far, deep = v->deep;
    if (v->lines >= end)
        return;
    static const uint8_t BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    int32_t least[4][4];
    for (int32_t i = 0; i < 16; i++)
        least[i >> 2][i & 3] = 8520 + (31 - 2 * BAYER[i >> 2][i & 3]) * 9102 / 32;
    glows(v, c, (end + 3) >> 2);
    for (int32_t y = v->lines; y < end; y++)
        dots(v, v->mist + y * 60, y, least[y & 3]);
    v->lines = end;

    for (int32_t k = -1; k <= (deep + 65535) >> 16; k++) {
        int32_t age = deep - k * 65536, cell = k < 0 ? 236854814 : 118427407 >> k, per = PER(k), x0, x1, y1,
                fade = age < 0 ? age + 65536 : 65536;
        if (age < -64880)
            continue;
        Patch p[15];
        fresh(p);
        x0 = times(c.x - AWAY(122), per) >> 16;
        x1 = times(c.x + AWAY(122), per) >> 16;
        y1 = times(c.y + AWAY(120), per) >> 16;
        for (int32_t j = v->from[k + 1]; j <= y1; j++, v->from[k + 1]++) {
            if (PX16(122) + times((int32_t)((int64_t)(j * 65536) * cell >> 24) - c.y, c.z) > PX16(end + 2))
                break;
            for (int32_t i = x0; i <= x1; i++) {
                uint32_t some = hash(i, j, k * 7 + 52);
                if (some >= SHARE(93))
                    continue;
                int32_t x = (int32_t)((int64_t)(i * 65536 + (int32_t)(hash(i, j, k * 7 + 50) >> 16)) * cell >>
                                      24),
                        y = (int32_t)((int64_t)(j * 65536 + (int32_t)(hash(i, j, k * 7 + 51) >> 16)) * cell >>
                                      24),
                        X = PX16(120) + times(x - c.x, c.z), Y = PX16(122) + times(y - c.y, c.z);
                if (X < 0 || Y < 0 || X >= PX16(240) || Y >= PX16(240))
                    continue;
                int32_t row = ((Y >> 16) + 2) / 4, much;
                if (v->still)
                    much = milky(p, x, y, 4 + (k > 0 ? k : 0));
                else {
                    glows(v, c, row);
                    much = v->glow[row * UI_GLOW + ((X >> 16) + 2) / 4];
                }
                if ((int32_t)(some >> 17) >= much * 19 / 20 - 655 || v->stars >= UI_STARS)
                    continue;
                UiStar *s = &v->star[v->stars++];
                int32_t m = (int32_t)(hash(i, j, k * 7 + 53) >> 17),
                        light = 5243 + (age > 0 ? age * 13 / 200 : 0) + ((m * m >> 15) * m >> 15) * 21 / 50;
                uint32_t w = hash(i, j, k * 7 + 55);
                s->x = (uint8_t)(X >> 16);
                s->y = (uint8_t)(Y >> 16);
                s->heat = (uint8_t)warm(hash(i, j, k * 7 + 54));
                s->light = (uint16_t)(times(light, fade));
                s->with = w < SHARE(72) ? 0 : (uint8_t)(1 + (w - SHARE(72)) / (SHARE(28) / 6 + 1));
            }
        }
    }
}

static char *value(char *o, const UiKnob *k) {
    char *b = o;
    if (k->now_auto && !by_sound(k))
        o = add(o, "AUTO ");
    add(o, k->text);
    return b;
}

static int32_t space(const UiKnob *k) {
    char s[32];
    int32_t n = len(k->label), m = len(value(s, k));
    if (m > n)
        n = m;
    if (k->type == T_NUM) {
        m = k->how == H_PAN     ? 9
            : k->how == H_SHAPE ? 8
            : k->how == H_RATE  ? 6
                                : 3 + len(k->unit) + (k->may || k->how == H_MAIN ? 5 : 0);
        if (m > n)
            n = m;
    }
    for (int32_t i = 0; i < k->n; i++) {
        m = len(k->names[i]) + (k->may ? 5 : 0);
        if (m > n)
            n = m;
    }
    return n * 6 + 3;
}

#define TENTH(x) ((x) * 128 / 5)

static int32_t in_way(int32_t a, int32_t b, int32_t much, const int32_t *r) {
    int32_t g = much > 9 ? PX(9) : 0;
    return a > r[0] - g && a < r[1] + g && b > r[2] - PX(2) - g && b < r[2] + PX(20) + g ? much : 0;
}

static void names(Ui *u, const Place *m) {
    UiSky *s = &u->sky;
    int32_t same_ = s->laid == s->here, box_[4][3];
    for (int32_t i = 0; i < u->nk; i++) {
        int32_t w = space(&u->kn[i]);
        if (s->room[i] != w)
            same_ = 0;
        s->room[i] = w;
    }
    if (same_)
        return;
    s->laid = s->here;
    for (int32_t i = 0; i < u->nk; i++) {
        const int16_t *p = STAR[m->star + i];
        int32_t x = TENTH(p[0]), y = TENTH(p[1]), w = s->room[i] * 128, best = 0x7FFFFFFF;
        for (int32_t j = 0; j < 14; j++) {
            static const int8_t ASIDE[7] = {0, -10, 10, -20, 20, -30, 30};
            int32_t up = j & 1, dx = ASIDE[j >> 1];
            if (j > 9 && best < PX(25))
                continue;
            int32_t Y = up ? y - PX(33) : y + PX(13), X = lim(x + PX(dx), w - PX(117), PX(117) - w),
                    r[3] = {X - w, X + w, Y}, off = X < x ? x - X : X - x,
                    cost = up * 384 + off * 3 / 10 + (Y < -PX(82) || Y + PX(18) > PX(103) ? PX(200) : 0),
                    much = 0;
            for (int32_t l = 0; l < m->lines; l++) {
                int32_t e = LINE[m->line + l];
                const int16_t *a = STAR[m->star + (e >> 4)], *b = STAR[m->star + (e & 15)];
                int32_t ax = TENTH(a[0]), ay = TENTH(a[1]), bx = TENTH(b[0]) - ax, by = TENTH(b[1]) - ay,
                        n = (root((uint32_t)(bx * bx + by * by)) + 767) / 768;
                for (int32_t q = 0; q < n; q++)
                    much += in_way(ax + bx * q / n, ay + by * q / n, 1, r);
            }
            for (int32_t q = 0; q < m->stars; q++)
                if (q != i)
                    much += in_way(TENTH(STAR[m->star + q][0]), TENTH(STAR[m->star + q][1]),
                                   q < m->knobs ? 40 : 4, r);
            if (m->page == PG_EDIT && m->layer >= 0)
                for (int32_t q = 0; q < 9; q++) {
                    int32_t a = PX((q / 3 - 1) * 59 + (q % 3 - 1) * 8), b = PX(q / 3 == 1 ? -71 : -62);
                    much += in_way(a, b, 60, r);
                }
            for (int32_t q = 0; q < i; q++)
                if (r[0] < box_[q][1] && r[1] > box_[q][0] && Y < box_[q][2] + PX(21) &&
                    Y + PX(21) > box_[q][2])
                    much += 150;
            cost += PX(much);
            if (cost < best) {
                best = cost;
                s->at[i][0] = X;
                s->at[i][1] = Y;
                box_[i][0] = r[0];
                box_[i][1] = r[1];
                box_[i][2] = Y;
            }
        }
    }
}

static int32_t place(const Ui *u) {
    int32_t own = owned(u), page = u->page + (own ? 20 : 0), l = 0;
    if (own)
        while (ORDER[l] != u->tgt)
            l++;
    for (int32_t i = 0; i < PLACES; i++)
        if (MAP[i].page == page && MAP[i].sub == u->sub && (!own || MAP[i].layer == l))
            return i;
    return 0;
}

#define R2 110756
#define R4 187177

static int32_t bend(int32_t up, int32_t den) {
    int32_t b = up < 0 ? -over((uint32_t)-up, (uint32_t)den, 10) : over((uint32_t)up, (uint32_t)den, 10),
            n = b < 0 ? -b : b;
    if (n > 40000)
        n = 40000;
    int32_t l = log2_((uint32_t)(root((uint32_t)(n * n) + 1048576u) + n) << 6);
    return b < 0 ? l : -l;
}

static void leave(Ui *u, UiCam to) {
    UiSky *s = &u->sky;
    int32_t r0 = over(240u << 16, (uint32_t)s->cam.z, 7), r1 = over(240u << 16, (uint32_t)to.z, 7),
            dx = (to.x - s->cam.x) >> 9, dy = (to.y - s->cam.y) >> 9, d = root((uint32_t)(dx * dx + dy * dy));
    if (d < 1)
        d = 1;
    int32_t rr = (r1 * r1 - r0 * r0) / 2, dd = times(d * d, R4 / 2), k = times(d, R2);
    if (k < 64)
        k = 64;
    s->k0 = bend((rr + dd) >> 2, r0 * k >> 2 > 0 ? r0 * k >> 2 : 1);
    s->k1 = bend((rr - dd) >> 2, r1 * k >> 2 > 0 ? r1 * k >> 2 : 1);
    s->x0 = s->cam.x;
    s->y0 = s->cam.y;
    s->dx = to.x - s->cam.x;
    s->dy = to.y - s->cam.y;
    s->w0 = r0;
    s->pull = over((uint32_t)r0, (uint32_t)k, 16);
    s->t = 0;
    s->flying = 1;
    int32_t way = s->k1 - s->k0;
    s->len = lim(times(way, 112 * 65536) >> 16, 320, 900);
}

static void hyper(int32_t k, int32_t *c, int32_t *s) {
    int32_t a = exp2_(k), b = exp2_(-k);
    *c = (a + b) >> 1;
    *s = (a - b) >> 1;
}

static void along(UiSky *s, int32_t t) {
    int32_t c0, s0, c, h;
    hyper(s->k0, &c0, &s0);
    hyper(s->k0 + times(s->k1 - s->k0, t), &c, &h);
    int32_t th = h < 0 ? -over((uint32_t)-h, (uint32_t)c, 16) : over((uint32_t)h, (uint32_t)c, 16),
            m = (int32_t)((int64_t)s->pull * (times(c0, th) - s0) >> 16);
    s->cam.x = s->x0 + times(s->dx, m);
    s->cam.y = s->y0 + times(s->dy, m);
    uint32_t w = (uint32_t)((int64_t)s->w0 * over((uint32_t)c0, (uint32_t)c, 16) >> 7);
    s->cam.z = over(240u << 16, w ? w : 1, 16);
}

static void breathe(Ui *u, int32_t dt) {
    UiSky *s = &u->sky;
    int32_t slow = s->slow = lim((115 - live_bpm(u)) * 32768 / 55, 0, 32768),
            k = slow ? lim(part(dt, 1 + (700 * slow >> 15)), 0, 32768) : 32768;
    flashes(u, dt, 500 + (1300 * slow >> 15), 160 + (740 * slow >> 15));
    for (int32_t l = 0; l < LAYERS; l++) {
        int32_t f = u->flash[l];
        f = lim(f + ((f >> 3) * 5 * (slow >> 3) >> 12), 0, 32768);
        s->glow[l] = k == 32768 ? f : s->glow[l] + ((f - s->glow[l]) * k >> 15);
    }
    s->ago = u->flash[P_KICK] > 29491 ? 0 : lim(s->ago + dt, 0, 100000);
    int32_t calm = s->glow[P_BASS] > s->glow[P_PAD] ? s->glow[P_BASS] : s->glow[P_PAD],
            main = s->glow[P_KICK];
    if (s->ago > 2500 && calm * 4 / 5 > main)
        main = calm * 4 / 5;
    int32_t on = u->heard && u->info[0];
    if (on) {
        s->bar = (s->bar + dt * live_bpm(u) * 273 / 1000) & 65535;
        int32_t d = (int16_t)(uint16_t)(u->info[111] * 4096 + 2048 - s->bar);
        s->bar = (s->bar + d / 16) & 65535;
    }
    int32_t air = on ? (32768 - turned(s->bar + 16384)) >> 1 : 0;
    main += (air - main) * (slow >> 1) >> 14;
    s->main = k == 32768 ? main : s->main + ((main - s->main) * lim(k * 3, 0, 32768) >> 15);
}

static void sky(Ui *u, int32_t dt, int32_t tint) {
    UiSky *s = &u->sky;
    int32_t here = place(u), start = s->here < 0 || u->ms - s->seen > 400;
    const Place *m = &MAP[here];
    UiCam to = {m->x * 256, m->y * 256, m->zoom * 65536};
    s->seen = u->ms;
    for (int32_t i = 0; i < 2; i++)
        for (int32_t j = 0; j < 3; j++) {
            int32_t c = SKY[u->s.scene][i][j] << 16;
            s->tint[i][j] =
                s->here < 0 ? c : s->tint[i][j] + (int32_t)((int64_t)(c - s->tint[i][j]) * tint >> 15);
        }

    uint32_t was = 0, now;
    breathe(u, dt);
    s->keys -= s->keys * part(dt, 400 + (800 * s->slow >> 15)) >> 15;
    for (int32_t w = 0; u->heard && w < 4; w++) {
        now = (uint32_t)(u->info[43 + w] | u->info[47 + w]);
        was |= now & ~u->held[w];
        u->held[w] = now;
    }
    if (was)
        s->keys = 32768;
    if (start) {
        s->here = here;
        s->cam = to;
        s->flying = 0;
        s->labels = 32768;
    }
    if (here != s->here) {
        s->here = here;
        leave(u, to);
        s->labels = 0;
    }
    if (s->flying) {
        s->t += dt;
        if (s->t >= s->len) {
            s->flying = 0;
            s->cam = to;
        } else {
            int32_t x = s->t * 32768 / s->len;
            along(s, ((x * x >> 15) * (98304 - 2 * x) >> 15) * 2);
        }
    } else
        s->labels = lim(s->labels + dt * 229, 0, 32768);
    if (start || s->cam.x != s->sky.x || s->cam.y != s->sky.y || s->cam.z != s->sky.z) {
        s->sky = s->cam;
        look(u, s->cam, !s->flying);
    }
    names(u, m);
}

static uint32_t lit(const Ui *u, uint32_t c, int32_t o) {
    int32_t f = u->sky.slow ? 2 : 0, n = (o * (8 << f) + 22937) >> 15;
    uint16_t v = dot565(u, n < 1 ? NIGHT : mix(NIGHT, c, n > 8 << f ? 256 : n * (32 >> f)));
    return (uint32_t)(v >> 8 | (v & 255) << 8);
}

static void glint(Ui *u, int32_t x, int32_t y, uint32_t v) {
    if (x < 0 || x > 239 || y < u->y0 || y >= u->y1)
        return;
    uint16_t *p = u->px + (y - u->y0) * 240 + x;
    uint32_t o = (uint32_t)(*p >> 8 | (*p & 255) << 8), r = (o & 0xF800u) > (v & 0xF800u) ? o : v,
             g = (o & 0x07E0u) > (v & 0x07E0u) ? o : v, b = (o & 31u) > (v & 31u) ? o : v;
    o = (r & 0xF800u) | (g & 0x07E0u) | (b & 31u);
    *p = (uint16_t)(o >> 8 | (o & 255u) << 8);
}

static void letters(Ui *u, const char *s, int32_t x, int32_t y, uint32_t c, int32_t o, int32_t al) {
    if (y - 1 >= u->y1 || y + 8 <= u->y0)
        return;
    int32_t n = len(s) * 6, up = y - 1 > u->y0 ? y - 1 : u->y0, end = y + 8 < u->y1 ? y + 8 : u->y1,
            keep = 32768 - (o * 9 / 10);
    uint32_t v = lit(u, c, o), nr = 4, ng = 6, nb = 13;
    x -= ((n - 1) * al) >> 1;
    uint8_t col[262];
    if (n > 258)
        n = 258;
    col[0] = col[1] = 0;
    for (int32_t i = 0; i < n; i++) {
        char ch = s[i / 6];
        if (ch >= 'a' && ch <= 'z')
            ch = (char)(ch - 32);
        int32_t a = i % 6, q = ch - 32;
        col[i + 2] = a > 4 || q < 0 || q > 63 ? 0 : FM1_FONT5X7[q][a];
    }
    col[n + 2] = col[n + 3] = 0;
    int32_t dim = u->s.glo.screen;
    nr = nr * (uint32_t)dim / 100 >> 3;
    ng = ng * (uint32_t)dim / 100 >> 2;
    nb = nb * (uint32_t)dim / 100 >> 3;
    for (int32_t py = up; py < end; py++) {
        int32_t row = py - y;
        uint16_t *p = u->px + (py - u->y0) * 240;
        uint32_t near = row < 0   ? 1u
                        : row > 6 ? 64u
                                  : (uint32_t)(7 << row >> 1),
                 on = row < 0 || row > 6 ? 0 : 1u << row;
        for (int32_t i = 0; i < n + 1; i++) {
            int32_t px = x - 1 + i;
            if (px < 0 || px > 239 || !((uint32_t)(col[i] | col[i + 1] | col[i + 2]) & near))
                continue;
            uint32_t q = (uint32_t)(p[px] >> 8 | (p[px] & 255) << 8), k = (uint32_t)keep >> 5, d = 1024 - k;
            q = ((q >> 11) * k + nr * d) >> 10 << 11 | ((q >> 5 & 63) * k + ng * d) >> 10 << 5 |
                ((q & 31) * k + nb * d) >> 10;
            p[px] = (uint16_t)(q >> 8 | (q & 255) << 8);
            if (col[i + 1] & on)
                glint(u, px, py, v);
        }
    }
}

static void middle(Ui *u, const char *s, int32_t x, int32_t y, uint32_t c, int32_t o) {
    letters(u, s, (x - width(s) * 128 + 128) >> 8, y, c, o, 0);
}

#define NEAREST(x) (((x) + 32768) >> 16)

static void thin(Ui *u, const int32_t *a, const int32_t *b, int32_t ga, int32_t gb, uint32_t v) {
    int32_t x = a[0], y = a[1], dx = (b[0] - x) >> 8, dy = (b[1] - y) >> 8, ax = dx < 0 ? -dx : dx,
            ay = dy < 0 ? -dy : dy, n = ((ax > ay ? ax : ay) + 255) >> 8, lo = y < b[1] ? y : b[1],
            hi = y < b[1] ? b[1] : y;
    if (n < 2 || hi < PX16(u->y0 - 1) || lo > PX16(u->y1 + 1))
        return;
    while (ax > 20000 || ay > 20000) {
        ax >>= 1;
        ay >>= 1;
        ga >>= 1;
        gb >>= 1;
    }
    int32_t d = root((uint32_t)(ax * ax + ay * ay));
    if (d < 1)
        return;
    int32_t from = (ga * n + d - 1) / d, to = n - (gb * n + d - 1) / d, sx = (b[0] - x) / n,
            sy = (b[1] - y) / n;
    if (from < 0)
        from = 0;
    for (int32_t i = from; i <= to; i++)
        glint(u, NEAREST(x + sx * i), NEAREST(y + sy * i), v);
}

static void sparkle(Ui *u, int32_t x, int32_t y, int32_t v, int32_t p, uint32_t c, int32_t s) {
    x = NEAREST(x);
    y = NEAREST(y);
    int32_t n = (((49152 + v * 7) >> 7) * (s >> 7) + (1 << 15)) >> 16;
    if (y + n < u->y0 || y - n >= u->y1)
        return;
    c = mix(mix(c, NIGHT, (32768 - v) >> 8), PALE, lim(p * 7 / 10 + v * 3 / 10, 0, 32768) >> 7);
    if (n < 1) {
        glint(u, x, y, lit(u, c, 16384 + v * 2 / 5 + p * 3 / 10));
        return;
    }
    int32_t a = (s > 32768 ? n * 64 + 100 : n * 90 + 100) / 200 - 1;
    uint32_t k = lit(u, c, 32768);
    if (a < 0)
        a = 0;
    for (int32_t j = -a; j <= a; j++)
        for (int32_t i = -a; i <= a; i++)
            if (a < 2 || (i < 0 ? -i : i) + (j < 0 ? -j : j) < a * 2)
                glint(u, x + i, y + j, k);
    for (int32_t i = 1; i <= n; i++) {
        uint32_t q = lit(u, c, 32768 - 22938 * i / (n + 1) * i / (n + 1));
        glint(u, x + i, y, q);
        glint(u, x - i, y, q);
        glint(u, x, y + i, q);
        glint(u, x, y - i, q);
    }
    if (p > 8192) {
        uint32_t q = lit(u, c, p);
        int32_t h = n >> 1;
        glint(u, x - h, y - h, q);
        glint(u, x + h, y - h, q);
        glint(u, x - h, y + h, q);
        glint(u, x + h, y + h, q);
    }
}

static void speck(Ui *u, int32_t x, int32_t y, int32_t m, int32_t p, uint32_t c) {
    x = NEAREST(x);
    y = NEAREST(y);
    if (y + 1 < u->y0 || y > u->y1)
        return;
    glint(u, x, y, lit(u, mix(c, PALE, m >> 8), 9830 + m * 13 / 20 + p * 3 / 10));
    if (m > 16384) {
        uint32_t q = lit(u, c, (m - 9830) * 31 / 50 + p / 5);
        glint(u, x + 1, y, q);
        glint(u, x - 1, y, q);
        glint(u, x, y + 1, q);
        glint(u, x, y - 1, q);
    }
}

static void place_name(const Ui *u, char *o) {
    const Page *p = PG(u);
    const char *who = p->dom == D_KEY ? "KEYS" : sound_of(u),
               *s = p->n && u->page != PG_EDIT ? p->sub[u->sub] : "";
    *o = 0;
    if (u->page == PG_HOME)
        return;
    const char *t = *who && same(p->title, p->btn, (uint32_t)len(p->btn)) ? p->btn : p->title;
    int32_t n = len(t), again = same(s, t, (uint32_t)n) && s[n] == ' ';
    if (*who)
        o = add(add(o, who), " ");
    if (!again) {
        o = add(o, t);
        if (*s)
            o = add(o, ": ");
    }
    add(o, s);
}

static void heading(Ui *u, uint32_t a) {
    const Place *m = &MAP[u->sky.here];
    int32_t o = u->sky.labels, x = 9;
    char t[24], b[48];
    if (u->y0 >= 41)
        return;
    if (!u->playing) {
        uint32_t v = lit(u, QUIET, 32768);
        for (int32_t y = 9; y < 16; y++) {
            glint(u, 9, y, v);
            glint(u, 10, y, v);
            glint(u, 13, y, v);
            glint(u, 14, y, v);
        }
        x = 19;
    }
    for (int32_t i = 0; i < 2; i++) {
        int32_t s = u->s.glo.bar[i];
        slot(u, s, s == SL_BATTERY ? add(t, "BAT ") : t);
        if (*t)
            letters(u, t, i ? 120 : x, 9, QUIET, 32768, i);
    }
    if (u->hold)
        letters(u, "HOLD", lstate(u) == L_EMPTY ? 231 : 188 - 6 * (loop_bars(u) > 9), 9, GOLD, 32768, 2);
    if (*loop_word(u, b)) {
        uint32_t c = loop_ink(u, QUIET);
        int32_t n = loop_bars(u), by = n < 6 ? 8 : n < 9 ? 6 : 3;
        letters(u, b, 231, 9, c, 32768, 2);
        for (int32_t i = 0; i < n; i++) {
            int32_t on = loop_in(u, i, 32768), sx = 229 - (n - 1 - i) * by;
            glint(u, sx, 19, lit(u, on ? c : QUIET, on ? 32768 : 19661));
            if (on && by > 3) {
                uint32_t q = lit(u, c, on * 4 / 5);
                glint(u, sx - 1, 19, q);
                glint(u, sx + 1, 19, q);
                glint(u, sx, 18, q);
                glint(u, sx, 20, q);
            }
        }
    }
    if (toasting(u)) {
        letters(u, u->ta, 9, 22, a, 32768, 0);
        letters(u, u->tb, 9, 32, PALE, 32768, 0);
        return;
    }
    place_name(u, b);
    if (!*b || o < 3277)
        return;
    letters(u, b, 9, 22, a, o, 0);
    if (u->page == PG_SAVE) {
        letters(u, saving(u).name, 231, 22, PALE, o, 2);
        letters(u, save_says(u), 9, 32, PALE, o, 0);
        return;
    }
    if (m->dom == 1)
        letters(u, PRESET[u->s.preset], 231, 22, QUIET, o, 2);
    letters(u, loop_says(u, b), 9, 32, PALE, o, 0);
}

static void footing(Ui *u, uint32_t a) {
    int32_t o = u->sky.labels;
    const Page *p = PG(u);
    if (u->y1 < 227 || o < 3277)
        return;
    if (u->page == PG_SAVE) {
        letters(u, SAVE_AGAIN, 9, 229, a, o, 0);
        letters(u, SAVE_LEAVE, 231, 229, QUIET, o, 2);
    }
    if (p->n) {
        letters(u, p->sub[u->sub], 120, 229, a, o, 1);
        for (int32_t d = -1; d < 2; d += 2) {
            if (!*beside(u, p, d))
                continue;
            letters(u, beside(u, p, d), 120 + d * 70, 229, QUIET, o, 1);
            letters(u, d < 0 ? "<" : ">", d < 0 ? 9 : 231, 229, a, o, d + 1);
        }
    }
}

static uint32_t belongs(const Ui *u, const Place *m) {
    return m->dom == 1 ? GOLD : m->dom == 2 ? PALE : rgb(u->sky.tint[0]);
}

static void backdrop(Ui *u) {
    const UiView *v = u->v;
    uint32_t c = rgb(u->sky.tint[0]), deep = rgb(u->sky.tint[1]);
    const uint32_t M[3] = {deep, mix(deep, c, 90), mix(mix(deep, c, 128), 0xFFE2BEu, 90)};
    uint32_t level[4], two[16], star[6][17];
    int32_t beat[7], f = u->sky.slow ? 1 : 0, top = 8 << f;
    for (int32_t i = 0; i < 4; i++) {
        uint32_t w = lit(u, i ? M[i - 1] : NIGHT, i * 4096);
        level[i] = (w >> 8 | (w & 255) << 8);
    }
    for (int32_t i = 0; i < 16; i++)
        two[i] = level[i & 3] | level[i >> 2] << 16;
    uint32_t *o = (uint32_t *)(void *)u->px;
    for (const uint8_t *p = v->mist + u->y0 * 60, *e = v->mist + u->y1 * 60; p < e; p++) {
        *o++ = two[*p & 15];
        *o++ = two[*p >> 4];
    }
    for (int32_t i = 0; i < 6; i++)
        for (int32_t j = 0; j <= top; j++)
            star[i][j] = lit(u, HEAT[i], j * (4096 >> f));
    beat[0] = 32768 + u->sky.main * 3 / 10;
    static const uint8_t ON[6] = {P_PAD, P_PLUCK, P_BASS, P_SNARE, P_HATS, P_PERC};
    for (int32_t i = 0; i < 6; i++)
        beat[i + 1] = 32768 + u->sky.glow[ON[i]] * 3 / 4;
    for (const UiStar *s = v->star, *e = s + v->stars; s < e; s++) {
        int32_t y = s->y;
        if (y + 1 < u->y0 || y > u->y1)
            continue;
        int32_t l = (int32_t)((uint32_t)s->light * (uint32_t)(beat[s->with] >> 3) >> 12),
                n = ((l > 31130 ? 31130 : l) * top + 22937) >> 15;
        const uint32_t *h = star[s->heat];
        if (n > 0)
            glint(u, s->x, y, h[n]);
        if (l > 20316) {
            n = ((l - 16384) * 7 / 10 * top + 22937) >> 15;
            if (n > top)
                n = top;
            glint(u, s->x + 1, y, h[n]);
            glint(u, s->x - 1, y, h[n]);
            glint(u, s->x, y + 1, h[n]);
            glint(u, s->x, y - 1, h[n]);
        }
    }
}

static void options(Ui *u, const UiKnob *k, int32_t x, int32_t y, int32_t up, uint32_t c) {
    int32_t n = k->n, by = n < 6 ? 7301 : 41722 / n;
    uint32_t dull = lit(u, c, 19661), white = lit(u, PALE, 32768);
    for (int32_t j = 0; j < n; j++) {
        int32_t a = up * (16384 - (2 * j - n + 1) * by / 2), X = NEAREST(x + turned(a + 16384) * 20),
                Y = NEAREST(y + turned(a) * 20),
                on = k->now_auto ? j == k->live : j == k->part && !(k->how == H_KEYMOVES && *k->p == 4);
        glint(u, X, Y, on ? white : dull);
        if (on) {
            glint(u, X + 1, Y, white);
            glint(u, X, Y + 1, white);
            glint(u, X + 1, Y + 1, white);
        }
    }
}

static void stars(Ui *u) {
    const UiSky *s = &u->sky;
    const Place *here = &MAP[s->here];
    int32_t z = s->cam.z, wide = lim((z - 78643) / 3, 0, 65536) >> 1;
    char b[32];
    see(u, u->y1);
    backdrop(u);
    for (int32_t pass = 0; pass < 2; pass++)
        for (int32_t i = 0; i < PLACES; i++) {
            const Place *m = &MAP[i];
            int32_t is = m == here, near = m->zoom == 1 ? z : z / m->zoom,
                    x0 = PX16(120) + times(m->x * 256 - s->cam.x, z),
                    y0 = PX16(122) + times(m->y * 256 - s->cam.y, z),
                    reach = times(PX16(92), near) + PX16(14);
            if (y0 + reach < PX16(u->y0) || y0 - reach > PX16(u->y1) || x0 + reach < 0 ||
                x0 - reach > PX16(240))
                continue;
#define AT(o, j)                                                          \
    int32_t o[2] = {x0 + times(STAR[m->star + (j)][0] * 32768 / 5, near), \
                    y0 + times(STAR[m->star + (j)][1] * 32768 / 5, near)}
            uint32_t own = belongs(u, m);
            int32_t faint = near < 16384, small_ = near < 65536 ? near >> 1 : 32768;
#define SIZE(j)                                                                                           \
    (faint               ? 384                                                                            \
     : is && (j) < u->nk ? 512 + ((amount(&u->kn[j]) ? 640 + 1792 * u->kn[j].part / u->kn[j].of : 1024) * \
                                      3 / 2 * (small_ >> 5) >>                                            \
                                  10)                                                                     \
     : (j) < m->knobs    ? 1280                                                                           \
                         : 640)
            if (!pass) {
                int32_t show = lim((near - 14418) * 3, 0, 65536) >> 1, o;
                if (!show || i == 0 ||
                    (!is && s->labels > 29491 && m->zoom == here->zoom &&
                     root((uint32_t)((m->x - here->x) * (m->x - here->x) +
                                     (m->y - here->y) * (m->y - here->y))) < 17 * 256))
                    continue;
                o = ((show * 23 / 50) * (wide >> 3)) >> 12;
                o = is ? (int32_t)((int64_t)o * (37683 + s->main * 7 / 20) >> 15)
                       : ((o >> 3) * ((32768 - s->labels) >> 3) >> 9) * 4 / 5;
                if (o < 1230)
                    continue;
                uint32_t v = lit(u, mix(own, 0xAAB4C8u, 115), o);
                for (int32_t l = 0; l < m->lines; l++) {
                    int32_t e = LINE[m->line + l];
                    AT(p, e >> 4);
                    AT(q, e & 15);
                    thin(u, p, q, SIZE(e >> 4), SIZE(e & 15), v);
                }
                continue;
            }
            if (m->zoom == 45 && near < (m->sub ? 16384 : 6554))
                continue;
            for (int32_t j = 0; j < m->stars; j++) {
                AT(p, j);
                int32_t y = p[1] >> 16;
                if (y + 22 < u->y0 || y - 22 > u->y1)
                    continue;
                static const uint8_t WITH[6] = {P_PAD, P_PLUCK, P_BASS, P_SNARE, P_HATS, P_PERC};
                int32_t hot =
                    (is && j < 4) || hash(i, j, 5) < SHARE(70) ? s->main
                    : m->dom == 1
                        ? s->keys
                        : s->glow[m->layer >= 0 ? ORDER[m->layer] : WITH[(hash(i, j, 6) >> 16) * 6 >> 16]];
                const UiKnob *k = is && j < u->nk ? &u->kn[j] : 0;
                uint32_t c =
                    is && j < 4 ? own : mix(HEAT[warm(hash(i, j, 8))], own, m->page == here->page ? 128 : 77);
                if (faint) {
                    static const uint16_t MAIN[7] = {31130, 13107, 22938, 9830, 18022, 26214, 11469};
                    if (j == m->main)
                        speck(u, p[0], p[1], MAIN[i % 7], hot, c);
                    else
                        glint(u, p[0] >> 16, p[1] >> 16, lit(u, c, j < m->knobs ? 13107 + hot / 4 : 11469));
                } else if (!k) {
                    int32_t h = (int32_t)(hash(i, j, 7) >> 17);
                    speck(u, p[0], p[1], j < m->knobs ? 9830 + h / 2 : 6554 + h * 3 / 10, hot * 7 / 10, c);
                } else {
                    int32_t large = small_ * 3 / 2;
                    if (k->type == T_FIXED)
                        sparkle(u, p[0], p[1], 0, hot * 2 / 5, mix(c, NIGHT, 77), large * 3 / 5);
                    else if (amount(k))
                        sparkle(u, p[0], p[1], 8520 + 24248 * k->part / k->of, hot, c, large);
                    else {
                        sparkle(u, p[0], p[1], 9830, hot, c, large);
                        if (near >= 39322 && k->names)
                            options(u, k, p[0], p[1], s->at[j][1] > TENTH(STAR[m->star + j][1]) ? -1 : 1, c);
                    }
                }
            }
        }
    if (s->labels > 3277) {
        for (int32_t i = 0; i < u->nk; i++) {
            const UiKnob *k = &u->kn[i];
            int32_t n = 120 * 256 + s->at[i][0], y = (s->at[i][1] + 122 * 256 + 128) >> 8;
            middle(u, k->label, n, y, QUIET, s->labels);
            middle(u, value(b, k), n, y + 10, k->type == T_FIXED ? QUIET : PALE, s->labels);
        }
    }
    heading(u, belongs(u, here));
    footing(u, belongs(u, here));
}
