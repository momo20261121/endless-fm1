/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026-2027 momo20261121 */
static const uint8_t OF[5] = {0, 1 << P_PLUCK, 1 << P_HATS | 1 << P_PERC, 1 << P_PAD | 1 << P_BASS,
                              1 << P_KICK | 1 << P_SNARE};
static const int16_t HIT[LAYERS][3] = {{0},         {11, 9, 420}, {26, 8, 450}, {44, 5, 240},
                                       {6, 5, 130}, {11, 7, 230}, {0}};

static int32_t noteat(int32_t m) {
    return (m * 256 / 12 - 64) & 255;
}

static void bump(UiRing *r, int32_t at, int32_t w, int32_t up, int32_t ms, int32_t key) {
    if (r->n > 8) {
        for (int32_t i = 1; i < r->n; i++)
            r->h[i - 1] = r->h[i];
        r->n--;
    }
    UiHit *h = &r->h[r->n++];
    h->at = (uint8_t)at;
    h->on = 32768;
    h->w = w;
    h->up = up;
    h->ms = ms;
    h->key = (int16_t)key;
}

static int32_t pitch(uint32_t inc, int32_t tune) {
    static const uint16_t UP[12] = {33728, 35733, 37858, 40109, 42494, 45021,
                                    47698, 50534, 53539, 56723, 60096, 63669};
    uint32_t c = 106409u * (uint32_t)tune;
    if (!inc)
        return 0;
    while (inc < c)
        inc <<= 1;
    while (inc >= 2 * c)
        inc >>= 1;
    uint32_t q = inc / (c >> 15);
    for (int32_t i = 0; i < 12; i++)
        if (q < UP[i])
            return i;
    return 0;
}

static int32_t root(uint32_t v) {
    uint32_t r = 0, b = 1u << 30;
    while (b > v)
        b >>= 2;
    while (b) {
        if (v >= r + b) {
            v -= r + b;
            r = (r >> 1) + b;
        } else
            r >>= 1;
        b >>= 2;
    }
    return (int32_t)r;
}

static int32_t turned(int32_t a) {
    int32_t i = a >> 8 & 255;
    return SIN[i] + ((SIN[(i + 1) & 255] - SIN[i]) * (a & 255) >> 8);
}

static void rings(Ui *u, int32_t dt, uint32_t a, uint32_t b, uint32_t bg) {
    int32_t e = u->smooth[0] / 200, br = u->smooth[1] >> 8, tx = u->smooth[2] / 200, ev = u->smooth[3] >> 8,
            fine = tx * (root((uint32_t)tx << 15)) >> 15, t = (int32_t)(u->ms & 0x7FFFFFFF);
    uint32_t go_ = (uint32_t)(dt * (280 + (ev * ev >> 16) * 53 / 100));
    u->acc[0] += go_ << 8;
    u->acc[1] += go_ * 1010u;
    u->acc[2] += go_ * 750u;
    u->acc[3] += go_ * 652u;
    u->pulse -= u->pulse * part(dt, 160) >> 15;
    int32_t beat = u->pulse;
    if (u->heard) {
        const int32_t *I = u->info;
        int32_t slow = part(dt, 900), pads = part(dt, 1200);
        for (int32_t i = 0; i < 5; i++) {
            UiRing *r = &u->ring[i];
            int32_t most = 0;
            if (u->playing)
                r->quiet += dt;
            if (r->quiet > 1000000)
                r->quiet = 1000000;
            for (int32_t l = 0; l < LAYERS; l++)
                if (OF[i] >> l & 1) {
                    int32_t v = live_layer(u, l, 0);
                    if (v > most)
                        most = v;
                    if (u->hits_ok && (uint32_t)I[94 + l] > u->hits[l]) {
                        int32_t x = I[101 + l], at = l == P_PLUCK || l == P_BASS
                                                         ? noteat(pitch((uint32_t)x, u->s.glo.tune))
                                                         : (x * 16 - 64) & 255;
                        r->quiet = 0;
                        if (HIT[l][0])
                            bump(r, at, HIT[l][0], HIT[l][1], HIT[l][2], -1);
                        else if (l == P_SNARE)
                            for (int32_t d = -11; d <= 11; d += 11)
                                bump(r, (at + d) & 255, 6, d ? 6 : 10, 150, -1);
                    }
                    u->hits[l] = (uint32_t)I[94 + l];
                }
            int32_t to = !i || (most > 4 && (i == 3 || r->quiet < 12000)) ? 32768 : 0;
            r->on += (to - r->on) * slow >> 15;
        }
        u->hits_ok = 1;
        for (int32_t m = 0; m < 12; m++) {
            int32_t to = I[108] >> m & 1 && live_layer(u, P_PAD, 0) > 4 ? 32768 : 0;
            u->pad_has[m] += (to - u->pad_has[m]) * pads >> 15;
        }
        for (int32_t w = 0; w < 4; w++) {
            uint32_t now = (uint32_t)(I[43 + w] | I[47 + w]), more = now & ~u->held[w];
            u->held[w] = now;
            for (int32_t j = 0; more; j++, more >>= 1)
                if (more & 1)
                    bump(&u->ring[0], noteat((w * 32 + j) % 12), 13, 7, 420, w * 32 + j);
        }
    }
    int32_t sum = 0;
    for (int32_t i = 0; i < 5; i++) {
        UiRing *r = &u->ring[i];
        int32_t n = 0;
        for (int32_t j = 0; j < r->n; j++) {
            UiHit h = r->h[j];
            if (h.key >= 0 && u->held[h.key >> 5] >> (h.key & 31) & 1)
                h.on += (24576 - h.on) * part(dt, 300) >> 15;
            else {
                h.key = -1;
                h.on -= h.on * part(dt, h.ms) >> 15;
            }
            if (h.on > 983)
                r->h[n++] = h;
        }
        r->n = (uint8_t)n;
        if (r->on > 655)
            sum += r->on;
    }
    int32_t all = sum - 32768 > 32768 ? sum - 32768 : 32768, core = 2304 + (e * 2048 >> 15),
            gap = 1510 + (e * 870 >> 15), at = 0, k = 0;
    int32_t peak = (br * 35 / 100 + (br * br >> 8) * 65 / 10000) >> 8;
    for (int32_t i = 0; i < 5; i++) {
        UiRing *g = &u->ring[i];
        if (g->on <= 655)
            continue;
        if (k)
            at += g->on;
        int32_t f = lim((int32_t)(((uint32_t)at << 14) / ((uint32_t)all >> 1)), 0, 32768), way = i * 77;
        int32_t r =
            core + (at * gap >> 15) +
            (((128 + (e * 768 >> 15)) * (13107 + (f * 19661 >> 15)) >> 15) * SIN[((t >> 5) - k * 14) & 255] >>
             15) +
            ((beat * (328 + (e * 1966 >> 15)) >> 15) * (i == 4 ? 26214 : 4915 + (f * 9830 >> 15)) >> 15);
        int32_t cx = 120 * 256 + ((f * 1280 >> 15) * SIN[((u->acc[1] >> 24) + (uint32_t)way) & 255] >> 15),
                cy = 101 * 256 +
                     ((f * 1024 >> 15) * SIN[((u->acc[2] >> 24) + (uint32_t)(i * 132 + 41)) & 255] >> 15);
        int32_t amp = (2304 + (br * 18 >> 8)) * (r < 6656 ? r : 6656) / 6656,
                ph = ((int32_t)(u->acc[0] >> 24) + k * 11 +
                      (16 * SIN[((u->acc[3] >> 24) + (uint32_t)way) & 255] >> 15)) &
                     255,
                rip = ((f * (f >> 1) >> 14) * fine >> 15) * 870 >> 15, ft = (t / 28) * (k & 1 ? 1 : -1);

        struct {
            int32_t at, w, up;
        } hit[22];

        int32_t nh = 0, big = i ? (16384 + (f >> 1)) * (24576 + (e >> 1)) >> 15 : 32768;
        for (int32_t j = 0; j < g->n; j++) {
            hit[nh].at = g->h[j].at;
            hit[nh].w = g->h[j].w;
            hit[nh++].up = ((g->h[j].up * 256 * (g->h[j].on >> 3) >> 12) * (big >> 3)) >> 12;
        }
        if (i == 3)
            for (int32_t m = 0; m < 12; m++)
                if (u->pad_has[m] > 983) {
                    hit[nh].at = noteat(m);
                    hit[nh].w = 13;
                    hit[nh++].up = ((4 * 256 * (u->pad_has[m] >> 3) >> 12) * (big >> 3)) >> 12;
                }
        for (int32_t j = 0; j <= 256; j++) {
            int32_t w1 = SIN[(j * 3 + ph) & 255], w2 = SIN[(j * 5 - ph + 64) & 255], w = (w1 * 2 + w2) / 3,
                    s = SIN[((j * 7 + ph) >> 1) & 255], p = 30000 - (s < 0 ? -s : s);
            p = ((p * p >> 15) * 5 + p * 3) / 8 * (22000 + w2 / 3) >> 15;
            int32_t q =
                r + (amp * ((w / 2 * (100 - peak) + (p * 2 - 13000) * peak) / 100) >> 15) +
                (rip * (SIN[(j * 18 + ft) & 255] * ((SIN[(j * 3 - (ft >> 2)) & 255] + 32767) >> 1) >> 15) >>
                 15);
            for (int32_t n = 0; n < nh; n++) {
                int32_t d = ((j - hit[n].at + 384) & 255) - 128;
                if (d < 0)
                    d = -d;
                if (d < hit[n].w)
                    q += hit[n].up * ((32767 + SIN[(64 + d * 128 / hit[n].w) & 255]) >> 1) >> 15;
            }
            u->v->pt[k][j][0] = (int16_t)((cx + (SIN[(j + 64) & 255] * q >> 15)) >> 4);
            u->v->pt[k][j][1] = (int16_t)((cy + (SIN[j & 255] * q >> 15)) >> 4);
        }
        u->rcol[k] = k ? mix(bg, b, (31130 - (f * 9830 >> 15)) * (g->on >> 7) >> 15) : a;
        k++;
    }
    u->shown = (uint8_t)k;
}
