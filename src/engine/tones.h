/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026-2027 momo20261121 */
#define FULL (1 << 24)
#define HZ(x) ((uint32_t)(x) * 178957u)

static int32_t mx(int32_t x, int32_t y, int32_t way) {
    return x + (y - x) * way / 100;
}

static int32_t fall(int32_t x, int32_t ms) {
    int32_t n = ms * 3 / 4;
    return x - x / (n > 1 ? n : 1) - (x > 0);
}

QUICK int32_t dust(Drum *d) {
    d->rs ^= d->rs << 13;
    d->rs ^= d->rs >> 17;
    d->rs ^= d->rs << 5;
    return (int32_t)(d->rs >> 16) - 32768;
}

QUICK int32_t fine(uint32_t p) {
    int32_t a = sine(p), b = sine(p + (1u << 22));
    return a + ((b - a) * (int32_t)(p >> 12 & 1023) >> 10);
}

QUICK int32_t bow_(int32_t x) {
    x = cl(x, -ONE, ONE);
    return (3 * x - m16(m16(x, x), x)) >> 1;
}

static Drum *drum_on(Drum *d, int32_t n, int32_t v) {
    Drum *b = d;
    for (int32_t i = 0; i < n; i++) {
        if (!d[i].v) {
            b = &d[i];
            break;
        }
        if (d[i].t > b->t)
            b = &d[i];
    }
    uint32_t rs = b->rs ? b->rs : 99991u;
    *b = (Drum){0};
    b->rs = rs;
    b->v = cl(v, 0, ONE);
    b->a = b->b = b->c = b->p = b->q = FULL;
    return b;
}

static const struct {
    uint8_t heavy, want[4], way, even, hz;
} KICK[KICK_N] = {{5, {99, 99, 32, 0}, 0, 46, 110},   {9, {99, 5, 99, 99}, 100, 72, 50},
                  {6, {99, 0, 99, 99}, 0, 125, 70},   {8, {99, 0, 99, 99}, 100, 92, 60},
                  {2, {99, 99, 45, 99}, 0, 150, 110}, {1, {99, 99, 50, 99}, 100, 92, 220},
                  {4, {30, 99, 0, 99}, 0, 0, 145},    {5, {0, 99, 22, 99}, 0, 0, 130}};

static int32_t floor_(const V2 *e) {
    int32_t own = e->ctl[P_KICK][F_SOUND], x = 0;
    for (int32_t s = 0; s < KICK_N; s++)
        if (KICK[s].heavy < 4)
            x += (own >= 0 ? (s == own) * ONE : e->kw[s]) / 8 * (4 - KICK[s].heavy);
    return 32768 + x;
}

#define KICK_BODY 85
#define KICK_HELD 22

static void hitkick(V2 *e, int32_t s, int32_t v) {
    Drum *d = drum_on(e->kd, 3, mq(v, lit(e, KICK[s].hz)) * KICK[s].even / 100);
    d->tone = (uint8_t)s;
    d->way = (uint8_t)cl(KICK[s].way + (ton(e, P_KICK) - 16384) / 1000, 0, 100);
    d->body = (uint8_t)(d->way - mq(KICK[s].way * KICK_BODY / 100, e->pace) *
                                     (d->way >= KICK[s].way * KICK_BODY / 100));
    d->soft = (uint8_t)((ONE - e->pace) / 328);
    d->ease = (uint8_t)gentle(e, P_KICK);
    d->rise = (uint8_t)(rise_(e, P_KICK, 20) * 3 / 4);
    d->hard = (uint8_t)cl((firm(e, P_KICK) - 25500) / 72, 0, 100);
    d->grip = (uint8_t)(grip(e) / 328);
    d->dirt = (uint8_t)(e->calm > 20000 ? 100
                                        : 5 + mq(95, e->pace ? fade(10, 90, ton(e, P_KICK))
                                                             : fade(30, 60, ton(e, P_KICK))));
    d->lift = (uint8_t)(e->calm > 20000 ? 100
                                        : 100 + (ton(e, P_KICK) - 16384) / 1300 +
                                              (s == BOOM    ? 9 + mq(11, e->pace)
                                               : s == DRIVE ? 5
                                                            : 0));
    if (e->calm <= 20000)
        d->v = cl(d->v + d->v * (100 - d->dirt) / 400, 0, ONE);
    if (e->pace)
        d->v = cl(mixq(d->v, mq(d->v / 2, exp2q(cl(16384 - ton(e, P_KICK), 0, ONE) / 108)) * 2, e->pace), 0,
                  ONE);
    if (s == DEEP)
        d->way = (uint8_t)(d->way + (100 - d->way) * d->soft / 250);
}

static void hitsnare(V2 *e, int32_t v, int32_t kind, int32_t soft_) {
    Drum *d = drum_on(e->sd, 2, mq(v, lit(e, kind ? 900 : 1800)) * 17 / 10);
    d->tone = (uint8_t)kind;
    d->way = (uint8_t)cl((ton(e, P_SNARE) - 16384) / 1000 + 6, 0, 16);
    d->soft = (uint8_t)soft_;
}

static int32_t begun(const Drum *d, int32_t t, int32_t *v) {
    if (t >= d->rise)
        return 0;
    int32_t a = d->v * t / d->rise, b = d->v * (t + 1) / d->rise;
    *v = a;
    return b - a;
}

STAGE static void kicked(V2 *e, Drum *d, int32_t *L, int32_t *R) {
    int32_t w = d->way, t = d->t++, a0 = d->a >> 9, c0 = d->c >> 9, deep = d->tone <= BOOM, v = d->v,
            z = d->lp;
    if (!t)
        ltrig(e, P_KICK, 1);
    int32_t f = (deep ? mx(58, 43, w) : mx(63, 54, d->body)) * d->lift / 100,
            s1 = (int32_t)HZ(deep ? 62 : 120), s2 = (int32_t)HZ((deep ? 230 : 480) * (200 - d->ease) / 200),
            up = deep ? mx(20, 38, w) : mx(28, 110, w), lp = deep ? mx(9000, 14000, w) : mx(16000, 24000, w),
            cg = (deep ? mx(6000, 9000, w) : mx(11000, 15000, w)) * (100 - d->ease * 2 / 3) / 100,
            i0 = (int32_t)HZ(f) + mq(s1, d->p >> 9) + mq(s2, d->q >> 9),
            end = deep ? mx(120, 380, w) : mx(38, 85, d->body) * 16 / (16 + (w - d->body) * KICK_HELD / 100),
            most = 15000 / e->bpm;
    if (d->tone != DEEP)
        s1 = s1 / 128 * (128 - d->ease / 2);
    if (d->hard) {
        up += up * d->hard / 200;
        cg += cg * d->hard / 250;
        s2 += s2 / 256 * d->hard;
    }
    up = up > 12 ? 12 + (up - 12) * d->dirt / 100 : up;
    cg = cg * (d->dirt + 20) / 120;
    if (d->dirt < 100)
        s2 = s2 / 128 * (40 + d->dirt * 88 / 100);
    most = mx(400, most, (100 - d->soft));
    if (end > most)
        end = most;
    end = mx(end, 45 + end / 8, d->grip);
    if (!deep)
        end -= end * d->dirt / 100 * (100 - d->soft) / 250;
    if (end < 26)
        end = 26;
    if (t > (deep ? mx(24, 14, d->grip) : 12))
        d->a = fall(d->a, end);
    d->p = fall(d->p, deep ? 42 : 17);
    d->q = fall(d->q, deep ? 8 : 5);
    d->c = fall(d->c, deep ? 5 : 4);
    int32_t i1 = (int32_t)HZ(f) + mq(s1, d->p >> 9) + mq(s2, d->q >> 9), da = (d->a >> 9) - a0,
            dc = (d->c >> 9) - c0, di = (i1 - i0) / BLK, qa = 0, qc = 0;
    uint32_t ph = d->ph[0];
    if (up > 12)
        up -= (up - 12) * d->ease / 100;
    int32_t dv = begun(d, t, &v);
    FRAMES {
        ph += bent(e, P_KICK, (uint32_t)i0);
        i0 += di;
        int32_t x = bow_(m16(fine(ph), a0 + qa / BLK) * up / 16);
        z += m16(m16(dust(d), c0 + qc / BLK) - z, lp);
        qa += da;
        qc += dc;
        x = mq(m16(x, 27000) + m16(z, cg), v + dv * n / BLK) * 8;
        L[n] += x;
        R[n] += x;
    }
    d->ph[0] = ph;
    d->lp = z;
    if (d->a < 9000)
        d->v = 0;
}

STAGE static void knocked(V2 *e, Drum *d, int32_t *L, int32_t *R) {
    int32_t w = d->way, a0 = d->a >> 9, b0 = d->b >> 9, c0 = d->c >> 9, f = mx(115, 235, w),
            g = f * mx(160, 276, w) / 100, amt = mx(5000, 19000, w), lp = mx(5000, 20000, w),
            cg = mx(8000, 12000, w), v = d->v, z = d->lp;
    if (!d->t++)
        ltrig(e, P_KICK, 1);
    d->a = fall(d->a, mx(62, 26, w));
    d->b = fall(d->b, mx(25, 14, w));
    d->c = fall(d->c, 4);
    int32_t da = (d->a >> 9) - a0, db = (d->b >> 9) - b0, dc = (d->c >> 9) - c0, qa = 0, qb = 0, qc = 0;
    uint32_t ph = d->ph[0], ph2 = d->ph[1], j = bent(e, P_KICK, HZ(f)), j2 = bent(e, P_KICK, HZ(g));
    int32_t up_ = begun(d, d->t - 1, &v);
    FRAMES {
        ph += j;
        ph2 += j2;
        z += m16(m16(dust(d), c0 + qc / BLK) - z, lp);
        int32_t x =
            (m16(fine(ph), a0 + qa / BLK) >> 1) + m16(m16(sine(ph2), b0 + qb / BLK), amt) / 2 + m16(z, cg);
        qa += da;
        qb += db;
        qc += dc;
        x = mq(x, v + up_ * n / BLK) * 8;
        L[n] += x;
        R[n] += x;
    }
    d->ph[0] = ph;
    d->ph[1] = ph2;
    d->lp = z;
    if (d->a < 9000)
        d->v = 0;
}

STAGE static void snared(V2 *e, Drum *d, int32_t *L, int32_t *R) {
    int32_t w = d->way, t = d->t++, clap = !d->tone, a0 = d->a >> 9, b0 = d->b >> 9, c0 = d->c >> 9,
            less = 100 - d->soft,
            f = clap ? mx(9500, 11500, w) : mx(13500, 16500, w) * (100 - d->soft / 2) / 100,
            q = clap ? 17000 : 34000, far_ = clap ? mx(2000, 30000, w) : mx(14000, 5000, w), v = d->v;
    if (!t)
        ltrig(e, P_SNARE, 1);
    int32_t i0 = (int32_t)HZ(mx(165, 185, w)) + (d->p >> 9) * 330;
    d->p = fall(d->p, 9);
    int32_t di = ((int32_t)HZ(mx(165, 185, w)) + (d->p >> 9) * 330 - i0) / BLK;
    if (clap) {
        if (t && t <= 18 && t % 6 == 0)
            d->a = t == 18 ? FULL / 8 * 7 : FULL;
        else
            d->a = fall(d->a, t < 18 ? 4 : mx(28, 120, w));
    } else {
        int32_t in = mx(7, 1, w);
        d->a = t < in ? FULL / in * (t + 1) : fall(d->a, mx(105, 72, w));
        if (!t && in > 1)
            a0 = 0;
        d->c = fall(d->c, 7);
        d->b = fall(d->b, mx(26, 38, w));
    }
    int32_t da = (d->a >> 9) - a0, db = (d->b >> 9) - b0, dc = (d->c >> 9) - c0, qa = 0, qb = 0, qc = 0,
            body_ = clap ? 0 : mx(7000, 13000, w), crack = clap ? 0 : mx(5000, 26000, w) * less / 100,
            top_ = mx(15000, 32000, w) * less / 100;
    uint32_t ph = d->ph[0];
    FRAMES {
        int32_t o[2], x, y;
        ph += bent(e, P_SNARE, (uint32_t)i0);
        i0 += di;
        x = m16(m16(sine(ph), b0 + qb / BLK), body_);
        y = cl(m16(a0 + qa / BLK, clap ? ONE : 22000) + m16(c0 + qc / BLK, crack), 0, ONE);
        qa += da;
        qb += db;
        qc += dc;
        for (int32_t s = 0; s < 2; s++) {
            int32_t z = dust(d);
            d->lo[s] = cl(d->lo[s] + mq(f, d->ba[s]), -90000, 90000);
            int32_t hi = cl(z - d->lo[s] - mq(q, d->ba[s]), -120000, 120000);
            d->ba[s] = cl(d->ba[s] + mq(f, hi), -90000, 90000);
            o[s] = mq(clap ? d->ba[s] + hi / 5 + d->lo[s] / 5 : d->ba[s] + mq(hi, top_) / 5, y);
        }
        int32_t mid = (o[0] + o[1]) / 2;
        L[n] += mq(mid + mq(o[0] - mid, far_) + x, v * 8);
        R[n] += mq(mid + mq(o[1] - mid, far_) + x, v * 8);
    }
    d->ph[0] = ph;
    if (t > 18 && d->a < 9000)
        d->v = 0;
}

static void drumsynth(V2 *e, int32_t *kl, int32_t *kr, int32_t *sl, int32_t *sr) {
    for (int32_t i = 0; i < 3; i++)
        if (e->kd[i].v) {
            if (e->kd[i].tone >= KNOCK)
                knocked(e, &e->kd[i], kl, kr);
            else
                kicked(e, &e->kd[i], kl, kr);
        }
    for (int32_t i = 0; i < 2; i++)
        if (e->sd[i].v)
            snared(e, &e->sd[i], sl, sr);
}

static int32_t sway_(const V2 *e, uint32_t rate, uint32_t at) {
    return sine(e->tick * rate + at);
}

static int32_t breathing(const V2 *e, int32_t i, int32_t pad) {
    int32_t deep = pad == HAZE ? 13000 : pad == STRINGS ? 9000 : pad == PULSE ? 5000 : 0;
    deep = mq(deep, cl((ONE - e->calm) * 3 / 2, 0, ONE));
    if (!deep)
        return ONE;
    int32_t b = 16384 + (sine(e->air) >> 2) +
                (sway_(e, 470000u + (uint32_t)(i * 5 % 7) * 40000u, (uint32_t)i * 2700000003u) >> 2);
    return ONE - deep + mq(deep, b);
}

QUICK int32_t saw(uint32_t p, uint32_t inc) {
    int32_t w = (int32_t)(p >> 17) - 16384;
    uint32_t r = (inc >> 15) + 1;
    if (p < inc) {
        int32_t t = ONE - cl((int32_t)(p / r), 0, ONE);
        w += m16(t, t) >> 1;
    } else if (p > 0u - inc) {
        int32_t t = ONE - cl((int32_t)((0u - p) / r), 0, ONE);
        w -= m16(t, t) >> 1;
    }
    return w;
}

static uint32_t cents_(uint32_t inc, int32_t c) {
    return inc + (uint32_t)((int32_t)(inc >> 12) * c * 100 / 4227);
}

STAGE static void strings(V2 *e, Bed *v, int32_t i, int32_t a0, int32_t d, int32_t *A, int32_t *B) {
    static const int8_t C[4] = {-9, 5, 9, -5};
    uint32_t inc = bent(e, P_PAD, P(e, v->midi));
    for (int32_t k = 0; k < 4; k++) {
        uint32_t j = cents_(inc, C[k] + sway_(e, 700000u + (uint32_t)k * 170000u,
                                              (uint32_t)i * 900000001u + (uint32_t)k * 1100000000u) /
                                            8000),
                 q = v->ph[k];
        int32_t *o = k >> 1 ? B : A, *o2 = k >> 1 ? A : B, z = a0 * BLK;
        FRAMES {
            q += j;
            int32_t x = mq(saw(q, j), z / BLK);
            z += d;
            o[n] += x;
            o2[n] += mq(x, 5000);
        }
        v->ph[k] = q;
    }
}

STAGE static void section(V2 *e, int32_t *x, int32_t c, int32_t *o) {
    int32_t o_ = 16384 + (sine(e->air) >> 1), hz = 700 + mq(3000, mq(o_, o_));
    for (int32_t s = 0; s < 2; s++) {
        int32_t f = cl(hz * (s ? 5 : 4) / 4 * 43 / 5, 200, 30000), q = s ? 27000 : 30000, lo = e->st[c][s][0],
                ba = e->st[c][s][1];
        FRAMES {
            lo += mq(f, ba);
            int32_t hi = (x[n] >> 3) - lo - mq(q, ba);
            ba += mq(f, hi);
            x[n] = lo * 8;
        }
        e->st[c][s][0] = lo;
        e->st[c][s][1] = ba;
    }
    int32_t h = e->sthp[c];
    FRAMES {
        h += mq(x[n] - h, 1460);
        o[n] += (x[n] - h) / 2;
    }
    e->sthp[c] = h;
}

STAGE static void pulse_(V2 *e, Bed *v, int32_t a0, int32_t d, int32_t *L, int32_t *R) {
    uint32_t inc = bent(e, P_PAD, P(e, v->midi));
    for (int32_t c = 0; c < 2; c++) {
        uint32_t q = v->ph[c], j = cents_(inc, c ? 3 : -3);
        int32_t s = 16384 + (c ? -1 : 1) * (sine(e->bph) >> 1), *o = c ? R : L;
        s = mq(s, s);
        int32_t f = 3000 + mq(s, 15000), g0 = v->pa[c], dg, z = a0 * BLK, y = 0;
        s = 1800 + mq(s, 30900);
        s += mq(ONE - s, of_(e, PULSE_HOLD));
        if (!g0)
            g0 = s;
        dg = s - g0;
        v->pa[c] = s;
        FRAMES {
            q += j;
            int32_t x =
                m16(sine(q + (uint32_t)m16(sine(q * 2u), f) * 60000u), 17000) + m16(sine(q * 4u), 1500);
            o[n] += mq(mq(x, g0 + y / BLK), z / BLK);
            y += dg;
            z += d;
        }
        v->ph[c] = q;
    }
}
