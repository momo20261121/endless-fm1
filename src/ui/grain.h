/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026-2027 momo20261121 */
#define GX 56
#define FX 111
#define GTOP 30
static const int16_t ROUND[258] = {
    4096, 3970, 3848, 3729, 3615, 3503, 3396, 3291, 3190, 3092, 2997, 2904, 2815, 2729, 2645, 2563, 2484,
    2408, 2334, 2262, 2192, 2125, 2060, 1996, 1935, 1875, 1818, 1762, 1707, 1655, 1604, 1555, 1507, 1460,
    1416, 1372, 1330, 1289, 1249, 1211, 1174, 1137, 1102, 1069, 1036, 1004, 973,  943,  914,  886,  859,
    832,  807,  782,  758,  734,  712,  690,  669,  648,  628,  609,  590,  572,  554,  537,  521,  505,
    489,  474,  460,  445,  432,  418,  406,  393,  381,  369,  358,  347,  336,  326,  316,  306,  297,
    288,  279,  270,  262,  254,  246,  238,  231,  224,  217,  210,  204,  198,  192,  186,  180,  174,
    169,  164,  159,  154,  149,  145,  140,  136,  132,  128,  124,  120,  116,  113,  109,  106,  103,
    99,   96,   93,   90,   88,   85,   82,   80,   77,   75,   73,   70,   68,   66,   64,   62,   60,
    58,   57,   55,   53,   52,   50,   48,   47,   46,   44,   43,   41,   40,   39,   38,   37,   35,
    34,   33,   32,   31,   30,   29,   28,   28,   27,   26,   25,   24,   24,   23,   22,   21,   21,
    20,   20,   19,   18,   18,   17,   17,   16,   16,   15,   15,   14,   14,   13,   13,   13,   12,
    12,   12,   11,   11,   10,   10,   10,   10,   9,    9,    9,    8,    8,    8,    8,    7,    7,
    7,    7,    7,    6,    6,    6,    6,    6,    5,    5,    5,    5,    5,    5,    5,    4,    4,
    4,    4,    4,    4,    4,    4,    3,    3,    3,    3,    3,    3,    3,    3,    3,    3,    2,
    2,    2,    2,    2,    2,    2,    2,    2,    2,    2,    2,    2,    2,    2,    2,    2,    1,
    1,    0,    0};
static const int16_t CREASED[258] = {
    4096, 3621, 3425, 3276, 3151, 3041, 2942, 2851, 2767, 2688, 2613, 2542, 2475, 2411, 2349, 2289, 2232,
    2176, 2122, 2070, 2019, 1970, 1921, 1874, 1829, 1784, 1740, 1697, 1655, 1614, 1573, 1534, 1495, 1457,
    1419, 1382, 1346, 1310, 1275, 1241, 1207, 1173, 1140, 1107, 1075, 1044, 1012, 981,  951,  921,  891,
    862,  833,  805,  777,  749,  722,  694,  668,  641,  615,  589,  564,  539,  514,  489,  465,  441,
    417,  394,  371,  348,  325,  303,  281,  260,  238,  217,  197,  176,  156,  137,  117,  98,   80,
    62,   44,   28,   12,   0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0};

static int32_t look_up(const int16_t *t, int32_t q) {
    if (q >= 65536)
        return 0;
    int32_t i = q >> 8;
    return t[i] + ((t[i + 1] - t[i]) * (q & 255) >> 8);
}

static int32_t wave_(uint32_t turn) {
    int32_t i = (int32_t)(turn >> 24), a = SIN[i];
    return a + ((SIN[(i + 1) & 255] - a) * (int32_t)(turn >> 16 & 255) >> 8);
}

static int32_t zigzag(uint32_t turn) {
    int32_t a = (int32_t)(turn + 0x40000000u) >> 15;
    return (a < 0 ? -a : a) - 32768;
}

static int32_t square(int32_t d) {
    d = lim(d, -30000, 30000);
    return d * d >> 11;
}

static const uint8_t WHO[LAYERS] = {3, 1, 3, 4, 2, 2, 4};
static const int16_t LAST[LAYERS + 1] = {1400, 500, 400, 300, 300, 300, 300, 600},
                                   STAY[LAYERS + 1] = {7000, 2500, 2000, 1100, 650, 1100, 1100, 3000};

static void dent(UiGrain *g, int32_t l, int32_t at) {
    if (g->n == UI_DENTS) {
        for (int32_t i = 1; i < g->n; i++)
            g->d[i - 1] = g->d[i];
        g->n--;
    }
    UiDent *d = &g->d[g->n++];
    d->l = (uint8_t)l;
    d->at = (int16_t)at;
    d->rise = d->fall = 32767;
    d->t = 0;
}

static void listen(Ui *u, int32_t dt) {
    UiGrain *g = &u->grain;
    int32_t n = 0;
    for (int32_t i = 0; i < g->n; i++) {
        UiDent d = g->d[i];
        int32_t t = d.t + dt;
        d.rise = (int16_t)(d.rise - (d.rise * part(dt, 60) >> 15));
        d.fall = (int16_t)(d.fall - (d.fall * part(dt, LAST[d.l]) >> 15));
        d.t = (int16_t)t;
        if (t < STAY[d.l])
            g->d[n++] = d;
    }
    g->n = (uint8_t)n;
    if (!u->heard)
        return;
    for (int32_t l = 0; l < LAYERS; l++) {
        uint32_t c = (uint32_t)u->info[94 + l];
        int32_t x = u->info[101 + l];
        if (u->hits_ok && c > u->hits[l])
            dent(g, l,
                 l == P_PLUCK || l == P_BASS ? (pitch((uint32_t)x, u->s.glo.tune) * 2 + 1) * 1365
                 : l == P_PAD                ? (int32_t)(c * 40503u >> 1 & 32767)
                                             : ((x & 15) * 2 + 1) * 1024);
        u->hits[l] = c;
    }
    u->hits_ok = 1;
    for (int32_t w = 0; w < 4; w++) {
        uint32_t now = (uint32_t)(u->info[43 + w] | u->info[47 + w]), more = now & ~u->held[w];
        u->held[w] = now;
        for (int32_t j = 0; more; j++, more >>= 1)
            if (more & 1)
                dent(g, LAYERS, ((w * 32 + j) % 12 * 2 + 1) * 1365);
    }
}

static int32_t risen(int32_t tall) {
    return (tall >> 8) * 9728 / 100 >> 8;
}

static int32_t halfway(int32_t z, int32_t a, int32_t b, int32_t c) {
    return (9 * (a + b) - z - c + 8) >> 4;
}

static void grain(Ui *u, int32_t dt) {
    UiGrain *g = &u->grain;
    UiView *v = u->v;
    int32_t e = u->smooth[0] / 200, br = u->smooth[1] / 200, tx = u->smooth[2] / 200, ev = u->smooth[3] / 200,
            loud[5] = {0}, most = 0;
    listen(u, dt);
    uint32_t go_ = (uint32_t)dt * (68359u + (uint32_t)(ev * ev >> 19) * 668u);
    g->turn[0] += go_;
    g->turn[1] += go_ / 2;
    g->turn[2] += go_ / 5 * 3;
    for (int32_t i = 0; i < 4; i++) {
        g->tall[i] += (int32_t)((int64_t)(live_home(u, i) - g->tall[i]) * part(dt, 70) >> 15);
        if (g->tall[i] > most)
            most = g->tall[i];
    }
    int32_t end = PX(204) - risen(most), h = end - PX(GTOP), rows = (h + 1023) / 1024 + 1;
    v->low = end;
    v->rows_ = rows;
    int32_t soft[UI_DENTS];
    for (int32_t i = 0; i < g->n; i++) {
        const UiDent *d = &g->d[i];
        int32_t who = d->l < LAYERS ? WHO[d->l] : 0;
        soft[i] = (32767 - d->rise) * d->fall >> 15;
        loud[who] = lim(loud[who] + soft[i], 0, 32768);
    }
    int16_t isle[258];
    int32_t c = br * 23 / 33;
    for (int32_t i = 0; i < 258; i++)
        isle[i] = (int16_t)(ROUND[i] + ((CREASED[i] - ROUND[i]) * c >> 15));
    int32_t A = 1556 + (e * 1229 >> 15), n = 1024 + (tx * 1152 >> 15);

    const struct {
        int32_t x, y, w, k, by;
    } I[4] = {{-1720 + (wave_(g->turn[1]) * 328 >> 15), -655, 778 + (loud[4] * 82 >> 15),
               A + (A * (loud[3] * 3 / 10) >> 15), 1393},
              {1802 + (wave_(g->turn[2] + 683565276u) * 328 >> 15), 614, 819,
               -A - (A * (loud[1] * 3 / 10) >> 15), 1475},
              {3277, -1720, 532, A * 7 / 10, 1229},
              {-3277, 1720, 532, -A * 7 / 10, 1229}};

    int32_t across[4][GX], wide[4][GX], cut = br * 5 / 8 >> 8, x = -4096;
    for (int32_t i = 0; i < 4; i++) {
        int32_t f = I[i].by * 256 / I[i].w;
        for (int32_t j = 0; j < GX; j++) {
            int32_t d = lim((x + j * 8192 / 55 - I[i].x) * f >> 8, -30000, 30000);
            across[i][j] = square(d);
            wide[i][j] = d < 0 ? -d : d;
        }
    }
    for (int32_t i = 0; i < rows * GX; i++)
        v->bent[i] = 0;
    int32_t step = 5140 * 1024 / h;
#define ROW(r) ((r) * (5140 * 1024) / h - 2570)
    for (int32_t i = 0; i < g->n; i++) {
        const UiDent *d = &g->d[i];
        int32_t who = d->l < LAYERS ? WHO[d->l] : 0,
                k = who == 4   ? 0
                    : who == 2 ? soft[i] * 2 / 5
                               : soft[i],
                px_ = (d->at * 6963 >> 15) - 3482, py = (who * 2 - 3) * 573;
        if (k < 200)
            continue;
        int32_t a = lim((px_ + 4096 - 1832) * 55 / 8192, 0, GX - 1),
                b = lim((px_ + 4096 + 1832) * 55 / 8192 + 1, 0, GX - 1),
                top = lim((py + 2570 - 1832) / step, 0, rows - 1),
                low_ = lim((py + 2570 + 1832) / step + 1, 0, rows - 1);
        int32_t gx[GX];
        for (int32_t j = a; j <= b; j++)
            gx[j] = look_up(ROUND, square((x + j * 8192 / 55 - px_) * 5)) * (k >> 3) >> 12;
        for (int32_t r = top; r <= low_; r++) {
            int32_t gy = look_up(ROUND, square((ROW(r) - py) * 5));
            if (!gy)
                continue;
            int16_t *o = v->bent + r * GX;
            for (int32_t j = a; j <= b; j++)
                o[j] = (int16_t)(o[j] + (gx[j] * gy >> 12));
        }
    }
    int32_t m = 410 + (e * 1331 >> 15);
    for (int32_t r = 0; r < rows; r++) {
        int32_t y = ROW(r), up[4], high[4];
        for (int32_t i = 0; i < 4; i++) {
            int32_t d = lim((y - I[i].y) * (1048576 / I[i].w) >> 8, -30000, 30000);
            up[i] = square(d);
            high[i] = (d < 0 ? -d : d) * cut >> 7;
        }
        uint32_t turn = g->turn[0] + (uint32_t)(y * 2 - 11469) * 166886u;
        int16_t *o = v->net + r * 2 * FX;
        const int16_t *b = v->bent + r * GX;
        for (int32_t j = 0; j < GX; j++, o += 2, turn += 69599800u) {
            int32_t s = 0;
            for (int32_t i = 0; i < 4; i++) {
                int32_t q = up[i] + across[i][j];
                if (q < 65536)
                    q += high[i] * wide[i][j] >> 10;
                if (q < 65536)
                    s += I[i].k * look_up(isle, q) >> 12;
            }
            int32_t k = b[j] < 5325 ? b[j] : 5325;
            *o = (int16_t)(((y * 1382 >> 10) +
                            ((wave_(turn) * (160 - cut) + zigzag(turn) * cut) / 160 * 287 >> 15) + s) *
                               n >>
                           10);
            *o = (int16_t)(*o + (k * m >> 12));
        }
        o = v->net + r * 2 * FX;
        for (int32_t j = 1; j < FX; j += 2)
            o[j] = (int16_t)halfway(j > 1 ? o[j - 3] : 2 * o[0] - o[2], o[j - 1], o[j + 1],
                                    j < FX - 2 ? o[j + 3] : 2 * o[j + 1] - o[j - 1]);
    }
    for (int32_t r = 1; r < rows * 2 - 1; r += 2) {
        int16_t *o = v->net + r * FX, *a = o - FX, *b = o + FX, *z = r > 1 ? a - 2 * FX : a,
                *c_ = r < rows * 2 - 3 ? b + 2 * FX : b;
        for (int32_t j = 0; j < FX; j++)
            o[j] = (int16_t)halfway(z[j], a[j], b[j], c_[j]);
    }
}

FAST static void grains(Ui *u, uint32_t colour) {
    const UiView *v = u->v;
    int32_t y = u->y0 > GTOP ? u->y0 : GTOP, end = (v->low + 255) >> 8;
    if (end > u->y1)
        end = u->y1;
    if (y >= end)
        return;
    uint16_t whole = dot565(u, colour), shade[33];
    uint32_t c = (uint16_t)(whole >> 8 | whole << 8), two = (uint32_t)whole << 16 | whole;
    c = (c | c << 16) & 0x07E0F81Fu;
    for (int32_t i = 0; i < 32; i++) {
        shade[i] = u->px[(y - u->y0) * 240 + 10];
        blend(shade + i, c, i);
    }
    shade[32] = whole;
    for (; y < end; y++) {
        int32_t r = (y - GTOP) >> 1, b = (y - GTOP) & 1, edge = v->low - y * 256;
        const int16_t *p = v->net + r * FX, *q = p + FX;
        uint16_t *o = u->px + (y - u->y0) * 240 + 10;
        if (r + 1 > v->rows_ * 2 - 2)
            break;
        if (edge > 256)
            edge = 256;
        uint32_t full = two;
        if (edge < 256) {
            full = shade[edge >> 3];
            full |= full << 16;
        }
        int32_t l = b ? p[0] + q[0] : p[0] * 2, d = q[0] - p[0], e, d1;
        for (int32_t i = 1; i < FX; i++, l = e, d = d1, o += 2) {
            int32_t p1 = p[i], q1 = q[i];
            e = b ? p1 + q1 : p1 * 2;
            d1 = q1 - p1;
            int32_t dx = e - l, dy = d + d1, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy,
                    far = ax > ay ? ax : ay, near = ax > ay ? ay : ax;
            int32_t f = (l & 2047) - 1024;
            if (f < 0)
                f = -f;
            int32_t slope = (far * 15 >> 4) + (near * 15 >> 5);
            if (slope < far)
                slope = far;
            f = 553 - f;
            if (f > slope) {
                *(Pair *)(void *)o = full;
                continue;
            }
            if (-f > slope)
                continue;
            int32_t inv = 65536 / (slope + 4);
            for (int32_t j = 0, h = l * 2; j < 2; j++, h += dx) {
                f = (h & 4095) - 2048;
                if (f < 0)
                    f = -f;
                f = ((1106 - f) * inv >> 11) + 16;
                if (f <= 0)
                    continue;
                if (f > 32)
                    f = 32;
                if (edge < 256)
                    f = f * edge >> 8;
                o[j] = shade[f];
            }
        }
    }
}
