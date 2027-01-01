/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026-2027 momo20261121 */
enum { DEEP, BOOM, PUNCH, DRIVE, KNOCK, TOCK, SOFT, ROUND, KICK_N };

static const int32_t BUSOF[LAYERS] = {0, 3, 1, 2, 2, 2, 2};

static int32_t mset(const V2 *e, int32_t l, int32_t i) {
    return e->you->mix.p[l][i];
}

static int32_t lcut(const V2 *e, int32_t l) {
    int32_t v = mset(e, l, M_CUT);
    return cl((v >= 0 ? v * 327 : l > P_BASS ? ONE : e->cutv) + e->you->mix.cutm[l], 0, ONE);
}

static int32_t lres(const V2 *e, int32_t l) {
    int32_t v = mset(e, l, M_RES);
    return v >= 0 ? v * 327 : l == P_PLUCK || l == P_BASS ? e->resv : 0;
}

static int32_t lwet(const V2 *e, int32_t l) {
    int32_t v = mset(e, l, M_WET);
    return cl((v >= 0 ? v * 327 : l == P_BASS ? 0 : e->wetv) + e->you->mix.wetm[l], 0, ONE);
}

static int32_t ldrive(const V2 *e, int32_t l) {
    static const uint8_t F[LAYERS] = {0, 51, 22, 36, 9, 9, 5};
    int32_t v = mset(e, l, M_DRIVE);
    return v >= 0 ? v
           : l == P_KICK && (e->ctl[l][F_SOUND] >= 0 ? e->ctl[l][F_SOUND] : e->ksnd) < SOFT
               ? 0
               : mq(F[l] + 1, cl((firm(e, l) - 13107) * 5 / 3, 0, ONE));
}

static int32_t lecho(const V2 *e, int32_t l) {
    int32_t v = mset(e, l, M_ECHO);
    return v >= 0 ? v * 655 : l == P_PLUCK ? three(9000, ONE, ONE, e->wetv) : 0;
}

static int32_t wetof(int32_t b, int32_t w) {
    return b == 0   ? three(1500, 20316, 30000, w)
           : b == 3 ? three(700, 9000, 13000, w)
                    : three(500, 9830, 22000, w);
}

QUICK uint32_t bent(const V2 *e, int32_t l, uint32_t inc) {
    int32_t q = e->you->mix.pm[l];
    return q ? (uint32_t)(((uint64_t)inc * (uint32_t)exp2q(q)) >> 15) : inc;
}

static void ltrig(V2 *e, int32_t l, int32_t on) {
    Mix *m = &e->you->mix;
    if (on) {
        m->trig[l]++;
        m->at[l] = (e->step - 1) & 15;
        m->stage[l] = 1;
        if (m->p[l][M_A] > 0)
            m->env[l] = 0;
    } else if (m->stage[l] && m->stage[l] < 3)
        m->stage[l] = 3;
}

static void lmove(V2 *e, int32_t l) {
    static const uint8_t LS[8] = {0, 64, 32, 16, 8, 4, 2, 1};
    Mix *m = &e->you->mix;
    const int16_t *p = m->p[l];
    int32_t vol = ONE, pm = 0, cut = 0, pan = 0, wet = 0;
    for (int32_t j = 0; j < 2; j++) {
        const int16_t *q = p + M_L1 + 6 * j;
        int32_t dep = q[1];
        if (dep <= 0) {
            m->lv[l][j] = 0;
            continue;
        }
        uint32_t o = m->lp[l][j], per = LS[q[4]] * (uint32_t)SIXT;
        if (q[4])
            m->lp[l][j] =
                (e->you->st % LS[q[4]] * SIXT + (uint32_t)cl(e->you->sub, 0, SIXT - 1)) * (0xFFFFFFFFu / per);
        else
            m->lp[l][j] += 286331u / 64u * (uint32_t)(exp2q(q[0] * 1024 * 10 / 137) >> 9);
        uint32_t ph = m->lp[l][j] + (uint32_t)q[5] * 42949672u;
        int32_t w, u = (int32_t)(ph >> 16);
        if (q[2] == 0)
            w = sine(ph);
        else if (q[2] == 1)
            w = u < 16384 ? u * 2 : u < 49152 ? 65535 - u * 2 : u * 2 - 131071;
        else if (q[2] == 2)
            w = ph >> 31 ? -ONE : ONE;
        else if (q[2] == 4)
            w = u - 32768;
        else if (q[2] == 5)
            w = 32767 - u;
        else {
            if (m->lp[l][j] < o || !m->rl[l][j])
                m->rl[l][j] = (int32_t)(noise(e) >> 16) - 32768;
            w = m->rl[l][j];
        }
        m->lv[l][j] += (w - m->lv[l][j]) / 4;
        w = m->lv[l][j];
        if (q[3] == 0)
            vol = mq(vol, ONE - (dep * 327 - w * dep / 100) / 2);
        else if (q[3] == 1)
            pm += w * dep / 100 * 85 / ONE;
        else if (q[3] == 2)
            cut += w * dep / 200;
        else if (q[3] == 3)
            pan += w * dep / 100;
        else
            wet += w * dep / 200;
    }
    m->vol[l] = vol;
    m->pm[l] = pm;
    m->cutm[l] = cut;
    m->pan[l] = cl(pan + (p[M_PAN] >= 0 ? (p[M_PAN] - 50) * 655 : 0), -ONE, ONE);
    if (m->pan[l])
        m->tail.panned = 2250;
    m->wetm[l] = wet;
}

STAGE static void chorus(Mod *y, uint32_t ci, const int32_t *cs, int32_t *dl, int32_t *dr) {
    int32_t s0 = sine(y->cph), s1 = sine(y->cph + (1u << 30));
    y->cph += ci;
    int32_t d0 = sine(y->cph) - s0, d1 = sine(y->cph + (1u << 30)) - s1, q0 = 0, q1 = 0, at = y->cat;
    int16_t *b = y->cho;
    FRAMES {
        at = (at + 1) & 1023;
        b[at] = sat(cs[n] >> 3);
        dl[n] += tap(b, 1024, at, 70000 + (s0 + q0 / BLK) * 5 / 8) * 8;
        dr[n] += tap(b, 1024, at, 76000 + (s1 + q1 / BLK) * 5 / 8) * 8;
        q0 += d0;
        q1 += d1;
    }
    y->cat = at;
}

STAGE static void phaser(int32_t *ap, int32_t *fb_, int32_t p0, int32_t p1, const int32_t *in, int32_t *out) {
    int32_t d = p1 - p0, q = 0, fb = *fb_, z0 = ap[0], z1 = ap[1], z2 = ap[2], z3 = ap[3];
    FRAMES {
        int32_t g = (p0 + q / BLK) * 3 / 8 + 16500, x = in[n] + mq(fb, 11000), o;
        q += d;
        o = z0 - mq(g, x);
        z0 = x + mq(g, o);
        x = o;
        o = z1 - mq(g, x);
        z1 = x + mq(g, o);
        x = o;
        o = z2 - mq(g, x);
        z2 = x + mq(g, o);
        x = o;
        o = z3 - mq(g, x);
        z3 = x + mq(g, o);
        x = o;
        fb = cl(x, -400000, 400000);
        out[n] += x;
    }
    *fb_ = fb;
    ap[0] = z0;
    ap[1] = z1;
    ap[2] = z2;
    ap[3] = z3;
}

STAGE static void modfx(Mod *y, int32_t crate, int32_t prate, const int32_t *cs, const int32_t *pl,
                        const int32_t *pr, int32_t *dl, int32_t *dr) {
    uint32_t ci = 286331u / 64u * (uint32_t)(exp2q(crate * 1024 / 17) >> 9),
             pi = 286331u / 64u * (uint32_t)(exp2q(prate * 1024 / 17) >> 9);
    int32_t p0 = sine(y->pph), p1 = sine(y->pph + (1u << 30));
    y->pph += pi;
    chorus(y, ci, cs, dl, dr);
    phaser(y->ap, &y->fb[0], p0, sine(y->pph), pl, dl);
    phaser(y->ap + 4, &y->fb[1], p1, sine(y->pph + (1u << 30)), pr, dr);
}

enum { LOW, BAND, HIGH, PEAK };

STAGE static void svf(int32_t *lo_, int32_t *ba_, int32_t f, int32_t q, int32_t in, int32_t what, int32_t res,
                      int32_t *b) {
    int32_t lo = *lo_, ba = *ba_, hi;
#define TURN                                    \
    lo = cl(lo + mq(f, ba), -3000000, 3000000); \
    hi = xi - lo - mq(q, ba);                   \
    ba = cl(ba + mq(f, hi), -3000000, 3000000);
#define RUN(o)                            \
    for (int32_t n = 0; n < BLK; n++) {   \
        int32_t x = b[n], xi = mq(x, in); \
        TURN TURN b[n] = o;               \
    }
    if (what == PEAK) {
        RUN(x + mq(ba, res) / 2)
    } else if (what == BAND) {
        RUN(ba)
    } else if (what == HIGH) {
        RUN(hi)
    } else
        RUN(lo)
    *lo_ = lo;
    *ba_ = ba;
}

typedef struct {
    int32_t r[2], up[2], mk[2], mix[2];
} Over;

STAGE static void overdrive(int32_t *b, const Over *q) {
    int32_t r = q->r[0], up = q->up[0], mk = q->mk[0], in = q->mix[0];
    const int32_t dr = (q->r[1] - r) / BLK, du = (q->up[1] - up) / BLK, dm = (q->mk[1] - mk) / BLK,
                  di = (q->mix[1] - in) / BLK;
    FRAMES {
        r += dr;
        up += du;
        mk += dm;
        in += di;
        int32_t v = b[n], x = cl(mq(mq(v, r), up * 32), -ONE, ONE);
        b[n] = mixq(v, mq(curve(x), mk), in);
    }
}

static int32_t span(int32_t v) {
    return exp2q(v * 1024 / 11) >> 13;
}

STAGE static void lfx(V2 *e, int32_t l, int32_t *L, int32_t *R) {
    Mix *m = &e->you->mix;
    const int16_t *p = m->p[l];
    int32_t dr = ldrive(e, l), type = p[M_TYPE], *S[2] = {L, R};
    int32_t was = m->drv[l], now = m->drv[l] = near(was, dr * 256, 8);
    if (was || now) {
        int32_t pk = 0, two = 0, before = m->peak[l];
        FRAMES two |= L[n] ^ R[n];
        for (int32_t c = 0; c < (two ? 2 : 1); c++) {
            const int32_t *b = S[c];
            FRAMES {
                int32_t a = b[n] < 0 ? -b[n] : b[n];
                if (a > pk)
                    pk = a;
            }
        }
        if (before < 0)
            before = pk > -before ? pk : -before;
        m->peak[l] = pk > before ? pk : before - before / 400;
        Over q;
        for (int32_t i = 0; i < 2; i++) {
            int32_t d = i ? now : was, p = cl(i ? m->peak[l] : before, 3000, 1 << 24);
            q.r[i] = 1073741824 / p;
            q.up[i] = 1024 + cl(d * 26 / 100 - 128, 0, 1 << 20);
            q.mk[i] = mq(29000 - d * 110 / 256, p);
            q.mix[i] = cl(d * 8, 0, ONE);
        }
        if (pk) {
            overdrive(L, &q);
            if (two)
                overdrive(R, &q);
            else
                FRAMES R[n] = L[n];
        } else
            m->peak[l] = -m->peak[l] - 1;
    }
    int32_t c0 = lcut(e, l), res = m->res[l] = near(m->res[l], lres(e, l), 6), own = type <= 0 && l <= P_BASS,
            line = l == P_PLUCK && e->ac.mix > 16384;
    int32_t kind = !(!own ? type > 0 || c0 < 32400 : l != P_BASS && !line && p[M_RES] > 0) ? 0
                   : own                                                                   ? 1 + PEAK
                   : type == 1                                                             ? 1 + BAND
                   : type == 2                                                             ? 1 + HIGH
                                                                                           : 1 + LOW,
            old = m->kind[l];
    m->kind[l] = kind;
    if (kind | old) {
        int32_t oct = own ? 1500 + c0 * 4 / 25 : c0 * 7168 / ONE;
        m->fc[l] += (oct - m->fc[l]) / 6;
        int32_t f = cl((257 * (exp2q(m->fc[l]) >> 5)) >> 10, 200, 31000), q = 36000 - res / 327 * 290,
                in = ONE - mq(mq(res, res), 17000);
        for (int32_t c = 0; c < 2; c++) {
            if (kind == old) {
                svf(&m->lo[l][c], &m->ba[l][c], f, q, in, kind - 1, res, S[c]);
                continue;
            }
            int32_t a[BLK], *b = S[c], s = m->lo[l][c], t = m->ba[l][c];
            FRAMES a[n] = b[n];
            if (old)
                svf(&s, &t, f, q, in, old - 1, res, a);
            if (kind)
                svf(&m->lo[l][c], &m->ba[l][c], f, q, in, kind - 1, res, b);
            FRAMES b[n] = a[n] + (b[n] - a[n]) / BLK * (n + 1);
        }
    } else
        m->fc[l] = own ? 1500 + c0 * 4 / 25 : c0 * 7168 / ONE;
    int32_t gc = m->cho[l], gp = m->pha[l], gc1 = m->cho[l] = near(gc, p[M_CHO] > 0 ? p[M_CHO] * 300 : 0, 8),
            gp1 = m->pha[l] = near(gp, p[M_PHA] > 0 ? p[M_PHA] * 320 : 0, 8);
    if (gc | gp | gc1 | gp1) {
        int32_t cs[BLK], a[2][BLK];
        gc1 = (gc1 - gc) / BLK;
        gp1 = (gp1 - gp) / BLK;
        FRAMES {
            gc += gc1;
            gp += gp1;
            cs[n] = mq((L[n] + R[n]) >> 1, gc);
            a[0][n] = mq(L[n], gp);
            a[1][n] = mq(R[n], gp);
        }
        modfx(&m->mod[l], p[M_CRATE] < 0 ? 25 : p[M_CRATE], p[M_PRATE] < 0 ? 20 : p[M_PRATE], cs, a[0], a[1],
              L, R);
    }
    int32_t g = m->vol[l], w_ = with_(e, l);
    if (w_ < ONE || w_ > ONE + 1)
        g = mq(g, w_);
    if (l != P_PAD && (p[M_A] >= 0 || p[M_D] >= 0 || p[M_S] >= 0 || p[M_R] >= 0)) {
        int32_t s = p[M_S] < 0 ? (p[M_D] < 0 ? ONE : 0) : p[M_S] * p[M_S] * 3276 / 1000;
        if (m->stage[l] == 1) {
            if (p[M_A] <= 0)
                m->env[l] = ONE;
            else
                m->env[l] += ONE / span(p[M_A]) + 1;
            if (m->env[l] >= ONE) {
                m->env[l] = ONE;
                m->stage[l] = 2;
            }
        } else if (m->stage[l] == 2)
            m->env[l] += (s - m->env[l]) / (span(p[M_D] < 0 ? 60 : p[M_D]) / 3 + 1);
        else if (m->stage[l] == 3 && p[M_R] >= 0)
            m->env[l] -= m->env[l] / (span(p[M_R]) / 3 + 1) + (m->env[l] > 0);
        g = mq(g, m->env[l]);
    }
    int32_t pan = m->pan[l], gl = pan > 0 ? mq(g, ONE - pan) : g, gr = pan < 0 ? mq(g, ONE + pan) : g,
            w0 = m->wid[l], w = m->wid[l] = near(w0, (p[M_WIDTH] < 0 ? ONE : p[M_WIDTH] * 655) - ONE, 8),
            l0 = m->gl[l], r0 = m->gr[l];
    m->gl[l] = gl;
    m->gr[l] = gr;
    if (gl == ONE && gr == ONE && l0 == ONE && r0 == ONE && !w && !w0)
        return;
    if (w | w0) {
        int32_t dw = (w - w0) / BLK;
        w = w0 + ONE;
        FRAMES {
            w += dw;
            int32_t a = L[n], b = R[n], mid = (a + b) >> 1, sd = mq((a - b) >> 1, w);
            L[n] = mid + sd;
            R[n] = mid - sd;
        }
    }
    int32_t dl = gl - l0, d_ = gr - r0, ql = 0, qr = 0;
    FRAMES {
        L[n] = mq(L[n], l0 + ql / BLK);
        R[n] = mq(R[n], r0 + qr / BLK);
        ql += dl;
        qr += d_;
    }
}

STAGE static void rumble(V2 *e, const int32_t *k, int32_t *L, int32_t *R) {
    Mix *m = &e->you->mix;
    int32_t len = 360000 / e->bpm;
    while (len > 3999)
        len /= 2;
    int32_t c = 1500 + ton(e, P_BASS) / 26, dk = mq(e->duck, e->duck),
            g1 = mq(mq(e->pace, dk),
                    mq(three(8800, 7500, 6200, ton(e, P_BASS)) + mq(5000, fade(40, 100, hard(e, P_KICK))),
                       cl(e->livel[P_BASS] * 5 / 4, 0, ONE))) *
                     up_(e) >>
                 12,
            g0 = m->rum.g;
    m->rum.g = g1;
    int32_t at = m->rum.at, l1 = m->rum.l1, l2 = m->rum.l2, h = m->rum.h, dg = g1 - g0, qg = 0;
    int16_t *b = m->rum.b;
    FRAMES {
        if (at >= len)
            at = 0;
        l1 += m16(b[at] - l1, c);
        l2 += m16(l1 - l2, c);
        b[at++] = sat((k[n] >> 3) + m16(l1, 23000));
        int32_t y = curve(cl(l2 * 5, -ONE, ONE));
        h += m16(y - h, 620);
        y = mq(y - h, g0 + qg / BLK) * 4;
        qg += dg;
        L[n] += y;
        R[n] += y;
    }
    m->rum.at = at;
    m->rum.l1 = l1;
    m->rum.l2 = l2;
    m->rum.h = h;
}

static void hitride(V2 *e, int32_t v, uint32_t a, uint32_t b, int32_t ring) {
    Mix *m = &e->you->mix;
    m->ride.v = cl(mq(v, lit(e, (int32_t)a * 24)), 0, ONE);
    m->ride.t = 0;
    m->ride.w[0] = a * 699u;
    m->ride.w[1] = b * 699u;
    m->ride.ring = ring;
}

STAGE static void ride(V2 *e, int32_t *L, int32_t *R, int32_t *HL, int32_t *HR, int32_t far_) {
    Mix *m = &e->you->mix;
    if (!m->ride.v)
        return;
    if (!m->ride.t++)
        ltrig(e, P_HATS, 1);
    static const uint16_t F[4] = {3170, 5230, 4410, 7390};
    int32_t a0 = m->ride.a, c = 4000 + ton(e, P_HATS) / 5;
    if (m->ride.t <= 8)
        m->ride.a = cl(a0 + ONE / 8, 0, ONE);
    else
        m->ride.a -= m->ride.a / m->ride.ring + 6;
    if (m->ride.a <= 0) {
        m->ride.v = 0;
        return;
    }
    uint32_t p0 = m->ride.p[0], p1 = m->ride.p[1], p2 = m->ride.p[2], p3 = m->ride.p[3];
    int32_t da = m->ride.a - a0, qa = 0, l = m->ride.l, h = m->ride.h, v = m->ride.v;
    uint32_t i0 = F[0] * m->ride.w[0], i1 = F[1] * m->ride.w[0], i2 = F[2] * m->ride.w[1],
             i3 = F[3] * m->ride.w[1];
    FRAMES {
        p0 += i0;
        p1 += i1;
        p2 += i2;
        p3 += i3;
        int32_t a = a0 + qa / BLK, x = by3(sine(p0 + (uint32_t)sine(p1) * 50000u)) +
                                       by3(sine(p2 + (uint32_t)sine(p3) * 60000u)) +
                                       (int32_t)(noise(e) >> 18) - 8192;
        qa += da;
        l += m16(x - l, c);
        h += m16(l - h, 4000);
        x = m16(m16(l - h, a), v) * 8;
        L[n] += x >> 2;
        R[n] += x >> 2;
        x = mq(x, far_) >> 2;
        HL[n] += x;
        HR[n] += x;
    }
    m->ride.p[0] = p0;
    m->ride.p[1] = p1;
    m->ride.p[2] = p2;
    m->ride.p[3] = p3;
    m->ride.l = l;
    m->ride.h = h;
}
