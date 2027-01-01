/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026-2027 momo20261121 */
#define MARK(i)

enum { D_KICK, D_HATS, D_PERC, D_SNARE };

static struct {
    int32_t bus[4][2][BLK];
    int32_t drum[4][2][BLK], bass[2][BLK];
    int32_t key[2][BLK], keywet[2][BLK];
    int32_t out[2][BLK], hall[2][BLK], echo[2][BLK], room[BLK], drumecho[2][BLK];
    int32_t tail[2][BLK];
    int32_t ear[1128];
    int32_t x[8][BLK];
} W;

STAGE static void clear(int32_t *p, uint32_t n) {
    for (; n >= 8; n -= 8, p += 8)
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = p[6] = p[7] = 0;
    while (n--)
        *p++ = 0;
}

#define CLEAR(a) clear((int32_t *)(void *)(a), sizeof(a) / 4)

STAGE static void beds(V2 *e) {
    uint32_t beat = 5726623u / 60u * (uint32_t)e->bpm;
    int32_t A[2][BLK], any = 0;
    e->bph += beat;
    e->air += flows(e) ? 0xFFFFFFFFu / (uint32_t)sec(three(14000, 10000, 8000, e->k[ENERGY])) : beat / 16;
    for (int32_t i = 0; i < 14; i++) {
        Bed *v = &e->bed[i];
        if (!v->on)
            continue;
        v->g += (int32_t)(((int64_t)((v->to << 8) - v->g) * v->k) >> 24);
        int32_t g = v->g >> 8;
        if (v->on == 2 && g < 160) {
            g -= 1 + g / 24;
            v->g = g << 8;
        }
        if (v->on == 2 && g < 4) {
            v->on = 0;
            continue;
        }
        v->m += (ONE - v->m) / 9;
        g = mq(g, v->m);
        if (v->hold > 0)
            v->hold--;
        else if (v->way) {
            v->in = cl(v->in + v->way, 0, ALL_IN);
            if (!v->in && v->way < 0) {
                v->on = 0;
                continue;
            }
            if (v->in == ALL_IN)
                v->way = 0;
        }
        if (v->in < ALL_IN)
            g = mq(g, come(v));
        if (v->pad == DRIFT) {
            partials(e, v, g, W.bus[0][0], W.bus[0][1]);
            continue;
        }
        if (v->pad == CLOUD)
            g /= 3;
        int32_t br = breathing(e, i, v->pad);
        if (br != ONE)
            g = mq(g, br);
        if (v->pad == STRINGS || v->pad == PULSE) {
            int32_t a = v->last * 8, d = (g - v->last) * 8 / BLK;
            v->last = g;
            if (P(e, v->midi) < 100 * 178957u) {
                a = a * 2 / 5;
                d = d * 2 / 5;
            }
            if (v->pad == PULSE)
                pulse_(e, v, a * 8 / 5, d * 8 / 5, W.bus[0][0], W.bus[0][1]);
            else {
                if (!any)
                    CLEAR(A);
                any = 1;
                strings(e, v, i, a, d, A[0], A[1]);
            }
            continue;
        }
        int32_t a = v->last, d = ((g << 8) - (a << 8)) / BLK, pn = 1000 - v->pan;
        v->last = g;
        for (int32_t c = 0; c < 2; c++, pn = 1000 + v->pan) {
            const int16_t *t = v->t;
            uint32_t *ph = v->ph + 2 * c, p0 = ph[0], p1 = ph[1], i0 = bent(e, P_PAD, v->inc[2 * c]),
                     i1 = bent(e, P_PAD, v->inc[2 * c + 1]);
            int32_t z = a << 8, *o = W.bus[0][c];
            ph[0] = p0 + i0 * BLK;
            ph[1] = p1 + i1 * BLK;
            if (pn == 1000)
                FRAMES {
                    z += d;
                    o[n] += mq((rd(t, p0) + rd(t, p1)) * 23 >> 5, z >> 5);
                    p0 += i0;
                    p1 += i1;
                }
            else
                FRAMES {
                    z += d;
                    o[n] += by1000(mq((rd(t, p0) + rd(t, p1)) * 23 >> 5, z >> 5) * pn);
                    p0 += i0;
                    p1 += i1;
                }
        }
    }
    if (any || e->sthp[0] || e->sthp[1]) {
        if (!any)
            CLEAR(A);
        section(e, A[0], 0, W.bus[0][0]);
        section(e, A[1], 1, W.bus[0][1]);
    }
}

STAGE static void hits(V2 *e) {
    static const uint8_t DB[LAYERS] = {0, 0, 0, D_KICK, D_HATS, D_PERC, D_SNARE};
    for (int32_t i = 0; i < 20; i++) {
        Hit *h = &e->hit[i];
        if (!h->s)
            continue;
        if (h->wait > 0) {
            h->wait--;
            continue;
        }
        if (--h->off == 0) {
            h->to = 0;
            h->k = tc(h->rel ? h->rel : h->k < (1 << 20) ? 500 : 50);
        }
        h->g += (int32_t)(((int64_t)(h->to - h->g) * h->k) >> 24);
        if (h->to && h->g < h->to)
            h->g++;
        const Smp *s = &SMP[h->s - 1];
        int32_t g0 = h->last, dg = ((h->g - g0) << 8) / BLK, q = g0 << 8;
        if (!g0) {
            q = h->g << 8;
            dg = 0;
        }
        h->last = h->g;
        if (h->off < 0 && h->g < 6) {
            h->s = 0;
            continue;
        }
        if (!h->pos && !h->frac)
            ltrig(e, h->ly, 1);
        uint32_t inc = bent(e, h->ly, h->inc), pos = h->pos, frac = h->frac, last = s->n - 1;
        const int16_t *d = s->d;
        int32_t y[BLK], n = 0, lpk = h->lpk;
#define READ                                        \
    const int16_t *w = d + pos;                     \
    int32_t a = w[0];                               \
    a += ((w[1] - a) * (int32_t)(frac >> 1)) >> 15; \
    frac += inc;                                    \
    pos += frac >> 16;                              \
    frac &= 65535;                                  \
    q += dg;
#define SOFTER                  \
    z += ((a - z) * lpk) >> 15; \
    y[n] = (z * (q >> 8)) >> 12;
        if (pos + ((frac + inc * BLK) >> 16) < last) {
            if (lpk) {
                int32_t z = h->lps;
                FRAMES{READ SOFTER} h->lps = z;
            } else
                FRAMES {
                    READ y[n] = (a * (q >> 8)) >> 12;
                }
            n = BLK;
        } else if (lpk) {
            int32_t z = h->lps;
            for (; n < BLK && pos < last; n++) {
                READ SOFTER
            }
            h->lps = z;
        } else
            for (; n < BLK && pos < last; n++) {
                READ y[n] = (a * (q >> 8)) >> 12;
            }
        if (n < BLK)
            h->s = 0;
        h->pos = pos;
        h->frac = frac;
        int32_t pan = h->pan, near = 1000 - (pan < 0 ? -pan : pan), *L = W.drum[DB[h->ly]][pan > 0],
                *R = W.drum[DB[h->ly]][pan <= 0];
        for (; n < BLK; n++)
            y[n] = 0;
        if (!pan)
            FRAMES {
                L[n] += y[n];
                R[n] += y[n];
            }
        else
            FRAMES {
                L[n] += y[n];
                R[n] += by1000(y[n] * near);
            }
    }
}

STAGE static void clouds(V2 *e) {
    for (int32_t i = 0; i < 14; i++) {
        Grain *g = &e->gr[i];
        if (!g->on)
            continue;
        const int16_t *t = g->t;
        uint32_t ph = g->ph, inc = g->inc, w = g->w, winc = g->winc;
        int32_t lv = g->g, pl = 1000 - g->pan, pr = 1000 + g->pan, *L = W.bus[0][0], *R = W.bus[0][1];
        FRAMES {
            int32_t s = sine(w >> 1), y = m16(rd(t, ph), m16(m16(s, s), lv)) * 8;
            ph += inc;
            uint32_t o = w;
            w += winc;
            if (w < o) {
                g->on = 0;
                break;
            }
            L[n] += by1000(y * pl);
            R[n] += by1000(y * pr);
        }
        g->ph = ph;
        g->w = w;
    }
}

STAGE static void drums(V2 *e, const int32_t *wet, const int32_t *echo, int32_t v2) {
    static const uint8_t DL[4] = {P_KICK, P_HATS, P_PERC, P_SNARE};
    int32_t *BL = W.bus[2][0], *BR = W.bus[2][1], *M = W.room;
    for (int32_t i = 0; i < 4; i++) {
        int32_t *L = W.drum[i][0], *R = W.drum[i][1], l = DL[i], w = wet[l], ec = echo[l];
        Look *q = i || !e->two ? 0 : e->kof ? &e->ahead : &e->behind;
        if (q)
            wear(e, q);
        lfx(e, l, L, R);
        if (q)
            wear(e, q);
        LOW_SEND(i, L, R)
        FRAMES {
            int32_t a = L[n], b = R[n];
            BL[n] += a;
            BR[n] += b;
            M[n] += mq(a + b, w);
        }
        if (ec)
            FRAMES {
                W.drumecho[0][n] += mq(L[n], ec);
                W.drumecho[1][n] += mq(R[n], ec);
            }
    }
    FRAMES M[n] = mq(M[n], v2);
}

STAGE static void hears(V2 *e, int32_t z, int32_t c, int32_t *b, int32_t *all, int32_t *high) {
    int32_t lo = e->ear[z].lo[c][0], under = e->ear[z].lo[c][1], a = 0, h = 0;
    const int32_t t = e->ear[z].tilt, k = z ? 8850 : 3260;
    FRAMES {
        int32_t v = b[n];
        lo += mq(v - lo, k);
        int32_t up = v - lo;
        h += up < 0 ? -up : up;
        b[n] = v += mq(up, t);
        under += mq(v - under, 1010);
        v -= under;
        a += v < 0 ? -v : v;
        if (z) {
            up += mq(up, t);
            a += up < 0 ? -up : up;
        }
    }
    e->ear[z].lo[c][0] = lo;
    e->ear[z].lo[c][1] = under;
    *all += a;
    *high += h;
}

static int32_t padduck(const V2 *e, int32_t d) {
    return e->pace < 300 ? d : mixq(d, mq(ONE - cl((ONE - d) * 180 / 100, 0, 27000), 135 * 327), e->pace);
}

STAGE static int32_t mix_pad(V2 *e, int32_t c, int32_t v0, int32_t w0, int32_t e0, int32_t from,
                             int32_t *high) {
    int32_t *a = W.bus[0][c], *y = W.out[c], *s = W.hall[c], *t = W.echo[c], sum = 0;
    const int32_t d0 = e->dry[0], dv = v0 - from;
    int32_t q = from * BLK;
    lp4(e->f[0][c], e->cn[0], a);
    hears(e, 0, c, a, &sum, high);
    FRAMES {
        int32_t v = a[n];
        q += dv;
        a[n] = v = mq(v, q / BLK) * 4;
        y[n] = mq(v, d0);
        s[n] = mq(v, w0);
    }
    if (e0)
        FRAMES t[n] = mq(a[n], e0);
    else
        FRAMES t[n] = 0;
    return sum;
}

STAGE static void mix_drums(V2 *e, int32_t c, int32_t v2, int32_t from) {
    int32_t *b = W.bus[2][c], *y = W.out[c], q = from * BLK;
    const int32_t d2 = e->dry[2], dv = v2 - from;
    lp4(e->f[1][c], e->cn[2], b);
    FRAMES {
        q += dv;
        y[n] += mq(mq(b[n], q / BLK), d2);
        LOW_HALL(W.hall[c][n], q / BLK)
    }
    {
        const int32_t h = of_(e, SMALL_HALL), *a = W.drum[D_HATS][c], *o = W.drum[D_PERC][c];
        int32_t *s = W.hall[c];
        if (h > 60)
            FRAMES s[n] += mq(mq(a[n] + o[n], v2), h);
    }
}

STAGE static void mix_plucks(V2 *e, int32_t c, int32_t v3, int32_t w3, int32_t e3, int32_t from, int32_t *all,
                             int32_t *high) {
    int32_t *p = W.bus[3][c], *y = W.out[c], *s = W.hall[c], *t = W.echo[c];
    const int32_t d3 = e->dry[3], dip = e->pace ? mq(ONE - e->duck, e->pace) / 2 : 0, dv = v3 - from;
    int32_t g = from * BLK;
    lp4(e->f[2][c], e->cn[3], p);
    if (e->ear[1].tilt || e->said_.ask)
        hears(e, 1, c, p, all, high);
    if (dip)
        FRAMES {
            g += dv;
            int32_t v = mq(p[n], g / BLK), q = mq(v, dip);
            y[n] += mq(v, d3) - q;
            v -= q;
            s[n] += mq(v, w3);
            t[n] += mq(v, e3);
        }
    else
        FRAMES {
            g += dv;
            int32_t v = mq(p[n], g / BLK);
            y[n] += mq(v, d3);
            s[n] += mq(v, w3);
            t[n] += mq(v, e3);
        }
}

STAGE static void mix_bass(V2 *e, int32_t c, int32_t mg, int32_t v2, int32_t wet, int32_t echo) {
    int32_t *k = W.bass[c], *y = W.out[c], *s = W.hall[c], *t = W.echo[c], *M = W.room;
    const int32_t *key = W.key[c], *kw = W.keywet[c], *de = W.drumecho[c], gr = grip(e),
                  h1 = ((ONE + e->duck) >> 1) - mq((ONE - e->duck) >> 1, gr),
                  h0 = ((ONE + e->you->mix.was[4]) >> 1) - mq((ONE - e->you->mix.was[4]) >> 1, gr),
                  dh = h1 - h0;
    int32_t q = h0 * BLK;
    FRAMES {
        q += dh;
        int32_t v = mq(k[n], q / BLK);
        if (mg != ONE)
            v = mq(v, mg);
        k[n] = v;
        y[n] += key[n] + v;
        s[n] += kw[n];
    }
    FRAMES t[n] += mq(de[n], v2) + mq(k[n], echo);
    if (wet)
        FRAMES M[n] += mq(k[n], wet);
}

STAGE static void echoes(V2 *e, int32_t eg) {
    int32_t at = e->eat, len = e->elen, l0 = e->elp[0], l1 = e->elp[1], h0 = e->ehp[0], h1 = e->ehp[1],
            fb = e->hback >= 0 ? e->hback * 290 : three(9000, 19000, 21000, e->wetv), *Y0 = W.out[0],
            *Y1 = W.out[1], *S0 = W.hall[0], *S1 = W.hall[1];
    const int32_t *T0 = W.echo[0], *T1 = W.echo[1];
    FRAMES {
        int16_t *p = &e->echo[0][at], *q = &e->echo[1][at];
        l0 += ((*p - l0) * 11000) >> 15;
        h0 += (l0 - h0) >> 5;
        l1 += ((*q - l1) * 11000) >> 15;
        h1 += (l1 - h1) >> 5;
        int32_t a = l0 - h0, b = l1 - h1;
        if (eg != ONE) {
            a = mq(a, eg);
            b = mq(b, eg);
        }
        *p = sat((T0[n] >> 3) + m16(b, fb));
        *q = sat((T1[n] >> 5) + m16(a, fb));
        Y0[n] += a * 3;
        Y1[n] += b * 3;
        S0[n] += a >> 1;
        S1[n] += b >> 1;
        if (++at >= len)
            at = 0;
    }
    e->eat = (uint16_t)at;
    e->elp[0] = l0;
    e->elp[1] = l1;
    e->ehp[0] = h0;
    e->ehp[1] = h1;
}

#define RING(p, base, len, j, body)     \
    do {                                \
        int32_t left_ = BLK;            \
        do {                            \
            int32_t run_ = (len) - (j); \
            if (run_ > left_)           \
                run_ = left_;           \
            left_ -= run_;              \
            p = (base) + (j);           \
            (j) += run_;                \
            do {                        \
                body                    \
            } while (--run_);           \
            if ((j) >= (len))           \
                (j) = 0;                \
        } while (left_);                \
    } while (0)

STAGE static void hall_in(V2 *e) {
    int32_t in = e->hin, open = three(5200, 7800, 14000, e->k[BRIGHT]);
    for (int32_t c = 0; c < 2; c++) {
        int32_t cut = e->cut[c], dark = e->dark[c], *s = W.hall[c], *z = s + BLK;
        do {
            int32_t v = *s;
            cut += (v - cut) >> 4;
            dark += mq(v - cut - dark, open);
            *s++ = mq(dark, in) >> 3;
        } while (s != z);
        e->cut[c] = cut;
        e->dark[c] = dark;
    }
}

STAGE static void hall_lean(V2 *e) {
    Tail *q = &e->you->mix.tail;
    if (q->panned)
        for (int32_t c = 0; c < 2; c++) {
            int32_t s = 0;
            const int32_t *w = W.hall[c];
            FRAMES s += w[n] < 0 ? -w[n] : w[n];
            q->in[c] += ((s << 6) - q->in[c]) >> 7;
        }
    int32_t a = q->in[0] + q->in[1];
    if (!q->panned)
        q->to = 0;
    else {
        q->panned--;
        if (a > 32768)
            q->to = (q->in[0] - q->in[1]) / (a >> 14) * 3 / 2;
    }
    int32_t d = cl(q->to, -24576, 24576) - q->lean;
    q->lean += d > 63 || d < -63 ? d / 64 : d;
}

STAGE static void hall_out(V2 *e) {
    static const uint16_t AL[4] = {149, 421, 211, 347}, AA[4] = {0, 149, 570, 781};
    Tail *q = &e->you->mix.tail;
    int32_t m[BLK], was = q->lean;
    hall_lean(e);
    FRAMES m[n] = mq(W.tail[0][n] + W.tail[1][n], 23170);
    for (int32_t c = 0; c < 2; c++) {
        int32_t b[BLK], *y = W.out[c];
        FRAMES b[n] = m[n];
        for (int32_t i = 2 * c; i < 2 * c + 2; i++) {
            int32_t j = q->at[i], len = AL[i], *z = b, *l = W.ear + AA[i], *p;
            RING(p, l, len, j, int32_t x = *z; int32_t v = *p - (x >> 1) - (x >> 4);
                 *p++ = x + (v >> 1) + (v >> 4); *z++ = v;);
            q->at[i] = (uint16_t)j;
        }
        if (!was && !q->lean)
            FRAMES y[n] += b[n];
        else {
            int32_t l0 = c ? was : -was, l1 = c ? q->lean : -q->lean, g0 = ONE - (l0 > 0 ? l0 : 0),
                    g1 = ONE - (l1 > 0 ? l1 : 0), dg = g1 - g0;
            FRAMES y[n] += mq(b[n], g0 + dg * n / BLK);
        }
    }
}

STAGE static void hall_read(V2 *e) {
    int32_t mo[2][2];
    for (int32_t k = 0; k < 2; k++) {
        mo[0][k] = 49152 + sine(e->rmod);
        mo[1][k] = 49152 + sine(e->rmod + (1u << 30));
        if (!k)
            e->rmod += 0xFFFFFFFFu / (TPS * 3u);
    }
    for (int32_t i = 0; i < 8; i++) {
        int32_t len = HL[i], j = e->idx[i], da = e->damp[i], rg = e->rg[i], *x = W.x[i], *y = W.tail[i & 1];
        const int16_t *b = &e->line[e->at[i]], *p;
        if (i == 2 || i == 5) {
            const int32_t *o = mo[i == 5];
            int32_t at = o[0], by = (o[1] - o[0]) / BLK;
            FRAMES {
                at += by;
                int32_t k = j + n + (at >> 12), l, f = at & 4095;
                if (k >= len)
                    k -= len;
                l = k + 1 < len ? k + 1 : 0;
                int32_t s = b[k] + ((b[l] - b[k]) * f >> 12);
                da += ((s - da) * 29000) >> 15;
                int32_t v = m16(da, rg);
                x[n] = v;
                y[n] += v * HALL / 32;
            }
        } else
            RING(p, b, len, j, da += ((*p++ - da) * 29000) >> 15; int32_t v = m16(da, rg); *x++ = v;
                 *y++ += v * HALL / 32;);
        e->damp[i] = da;
    }
}

STAGE static void hall_turn(void) {
    FRAMES {
        int32_t *x = &W.x[0][n], a = x[0], b = x[BLK], c = x[2 * BLK], d = x[3 * BLK], f = x[4 * BLK],
                g = x[5 * BLK], h = x[6 * BLK], k = x[7 * BLK], t;
        t = a - b;
        a += b;
        b = t;
        t = c - d;
        c += d;
        d = t;
        t = f - g;
        f += g;
        g = t;
        t = h - k;
        h += k;
        k = t;
        t = a - c;
        a += c;
        c = t;
        t = b - d;
        b += d;
        d = t;
        t = f - h;
        f += h;
        h = t;
        t = g - k;
        g += k;
        k = t;
        x[0] = a + f;
        x[4 * BLK] = a - f;
        x[BLK] = b + g;
        x[5 * BLK] = b - g;
        x[2 * BLK] = c + h;
        x[6 * BLK] = c - h;
        x[3 * BLK] = d + k;
        x[7 * BLK] = d - k;
    }
}

STAGE static void hall_write(V2 *e) {
    uint8_t bits[BLK];
    uint32_t z = e->nrng;
#define NOISE     \
    z ^= z << 13; \
    z ^= z >> 17; \
    z ^= z << 5;
    FRAMES {
        uint32_t b;
        NOISE NOISE NOISE b = z >> 31;
        NOISE b |= z >> 31 << 1;
        NOISE b |= z >> 31 << 2;
        NOISE b |= z >> 31 << 3;
        NOISE b |= z >> 31 << 4;
        NOISE b |= z >> 31 << 5;
        NOISE b |= z >> 31 << 6;
        NOISE b |= z >> 31 << 7;
        bits[n] = (uint8_t)b;
    }
    e->nrng = z;
    for (int32_t i = 0; i < 8; i++) {
        int32_t j = e->idx[i], len = HL[i];
        const int32_t *x = W.x[i], *s = W.hall[i & 1];
        const uint8_t *b = bits;
        int16_t *ln = &e->line[e->at[i]], *p;
        RING(p, ln, len, j, *p++ = sat(mq(*x++, 11585) + (*b++ >> i & 1) + *s++););
        e->idx[i] = (uint16_t)j;
    }
}

STAGE static void small_room(V2 *e) {
    static const uint16_t RL[4] = {331, 487, 641, 853}, RA[4] = {0, 331, 818, 1459},
                          RG[4] = {28600, 26850, 25200, 23150};
    int32_t rcut = e->rcut, rin = e->rin;
    const int32_t *m = W.room;
    for (int32_t i = 0; i < 4; i++) {
        int32_t j = e->ridx[i], len = RL[i], da = e->rdamp[i], rg = RG[i], *z = W.x[i], *y = W.out[i & 1];
        const int16_t *b = &e->room[RA[i]], *p;
        RING(p, b, len, j, da += ((*p++ - da) * 24000) >> 15; int32_t v = m16(da, rg); *z++ = v;
             *y++ += v * ROOM / 32;);
        e->rdamp[i] = da;
    }
    FRAMES {
        int32_t *x = &W.x[0][n], v = m[n] >> 4, a = x[0], b = x[BLK], c = x[2 * BLK], d = x[3 * BLK],
                h = (a + b + c + d) >> 1;
        rcut += (v - rcut) >> 4;
        rin += mq(v - rcut - rin, 7000);
        x[0] = h - a + rin;
        x[BLK] = h - b - rin;
        x[2 * BLK] = h - c + rin;
        x[3 * BLK] = h - d - rin;
    }
    e->rcut = rcut;
    e->rin = rin;
    for (int32_t i = 0; i < 4; i++) {
        int32_t j = e->ridx[i], len = RL[i];
        const int32_t *z = W.x[i];
        int16_t *b = &e->room[RA[i]], *p;
        RING(p, b, len, j, *p++ = sat(*z++););
        e->ridx[i] = (uint16_t)j;
    }
}

STAGE static void highpass(V2 *e) {
    Mix *m = &e->you->mix;
    int32_t f = e->hpv < 200 ? 0 : (257 * (exp2q(e->hpv * 6 / 32) >> 5)) >> 10;
    m->hpf = near(m->hpf, f, 8);
    f = m->hpf;
    if (!f)
        return;
    for (int32_t c = 0; c < 2; c++) {
        int32_t a = m->hp[c][0], b = m->hp[c][1], *y = W.out[c];
        const int32_t *k = W.key[c];
        FRAMES {
            int32_t v = y[n] - k[n];
            a += mq(v - a, f);
            v -= a;
            b += mq(v - b, f);
            y[n] = v - b + k[n];
        }
        m->hp[c][0] = a;
        m->hp[c][1] = b;
    }
}

static int32_t light_(const V2 *e, int32_t l) {
    int32_t v = e->ctl[l][F_TONE];
    return three(PAD_LIGHT, v >= 0 ? v * 327 : curved(e, BRIGHT));
}

static void level_pad(V2 *e, int32_t sum, int32_t high) {
    e->ear[0].high += (high - e->ear[0].high) / 300;
    e->heard += (sum - e->heard) / 300;
    if (e->heard < PADFULL * 5)
        return;
    static const uint8_t EAR[6] = {64, 64, 74, 69, 47, 68};
    int32_t want = cl((int32_t)((uint32_t)PADFULL * 128u / (uint32_t)(e->heard / 64 + 1)) * EAR[e->pad], 1800,
                      23000),
            deep = of_(e, BREATH_), in_ = (sine(e->air) >> 1) + 16384;
    if (deep)
        want = mq(want, ONE + mq(deep, in_ - 16384));
    e->even += (want - e->even) / 128 + (want > e->even) - (want < e->even);
    want = cl((light_(e, P_PAD) * (e->heard / 64) / (e->ear[0].high / 64 + 1) - 100) * 328, -12000, 19000);
    e->ear[0].tilt += (want - e->ear[0].tilt) / 512 + (want > e->ear[0].tilt) - (want < e->ear[0].tilt);
}

static void bassin(V2 *e, int32_t *o, Look *q, int32_t much) {
    int32_t b[BLK], up = q ? q->up : up_(e);
    CLEAR(b);
    if (q)
        wear(e, q);
    basstick(e, b, much);
    if (q)
        wear(e, q);
    FRAMES o[n] += (int32_t)((int64_t)b[n] * up >> 12);
}

STAGE static void block(V2 *e, int32_t *ol, int32_t *or_) {
    int32_t lv[4], mg, eg, wet[LAYERS], echo[LAYERS], to = e->playing ? ONE : 0, sum;
    MARK(19) CLEAR(W.bus[0]);
    CLEAR(W.bus[2]);
    CLEAR(W.bus[3]);
    CLEAR(W.drum);
    CLEAR(W.room);
    CLEAR(W.drumecho);
    you_block(e, W.key[0], W.key[1], W.keywet[0], W.keywet[1]);
    MARK(0) e->mg += cl(to - e->mg, -110, e->mg < 10000 ? 110 : (e->bpm + 8) / 16);
    mg = mq(e->mg, e->mg);
    if (e->ewant) {
        e->eg -= 1100;
        if (e->eg <= 0) {
            e->eg = 0;
            e->elen = e->ewant;
            if (e->eat >= e->elen)
                e->eat = 0;
            e->ewant = 0;
        }
    } else if (e->eg < ONE)
        e->eg = cl(e->eg + 300, 0, ONE);
    eg = e->eg;
    for (int32_t b = 0; b < 4; b++)
        lv[b] = mg == ONE ? e->lv[b] : mq(e->lv[b], mg);
    const int32_t up = e->two ? 4096 : up_(e);
    for (int32_t b = 0; b < 4; b++)
        lv[b] = lv[b] * up >> 12;
    for (int32_t l = 0; l < LAYERS; l++) {
        lmove(e, l);
        int32_t own = mset(e, l, M_WET) < 0 && !e->you->mix.wetm[l];
        wet[l] = l == P_BASS && own ? 0 : own ? e->wet[BUSOF[l]] : wetof(BUSOF[l], lwet(e, l));
        if (l == P_KICK && own)
            wet[l] = mq(wet[l], ONE - mq(!e->two ? e->pace : e->kof ? e->ahead.pace : e->behind.pace, 25000));
        echo[l] = lecho(e, l);
    }
    MARK(1) beds(e);
    MARK(2) hits(e);
    MARK(3) plucks(e, W.bus[3][0], W.bus[3][1]);
    MARK(4) {
        Look *q = !e->two || e->ctl[P_PLUCK][F_SOUND] == 4 ? 0
                  : e->ahead.scene == 1                    ? &e->ahead
                  : e->behind.scene == 1                   ? &e->behind
                                                           : 0;
        if (q)
            wear(e, q);
        acidtick(e, W.bus[3][0], W.bus[3][1]);
        if (q)
            wear(e, q);
    }
    MARK(5) clouds(e);
    if (e->duck_hold > 0) {
        e->duck_hold--;
        e->duck += (e->duck_to - e->duck) / 9;
    } else
        e->duck += (32767 - e->duck) / 97 + 1;
    e->duck = cl(e->duck, 0, 32767);
    MARK(6) CLEAR(W.bass[0]);
    bassin(e, W.bass[0], bassof(e, 0), swell(e->bx));
    if (e->bx < ONE || e->lo2.bs.fade) {
        Look *q = bassof(e, 1);
        other(e);
        bassin(e, W.bass[0], q, swell(ONE - e->bx));
        other(e);
    }
    MARK(7) drumsynth(e, W.drum[D_KICK][0], W.drum[D_KICK][1], W.drum[D_SNARE][0], W.drum[D_SNARE][1]);
    LOW_KICK(W.drum[D_KICK][0], W.drum[D_KICK][1]);
    FRAMES W.bass[1][n] = W.bass[0][n];
    if (e->pace > 300) {
        rumble(e, W.drum[D_KICK][0], W.bass[0], W.bass[1]);
        ride(e, W.drum[D_HATS][0], W.drum[D_HATS][1], W.keywet[0], W.keywet[1], lv[2]);
    }
    e->cf[0] =
        &LPC[3 * cl(three(11, 34, 61, ton(e, P_PAD)) + e->breath + tilt(e, P_PAD) * 42 / ONE + (e->open >> 8),
                    0, 79)];
    for (int32_t i = 0; i < 4; i++) {
        const int32_t *to = e->cf[i], *at = e->cn[i];
        e->cn[i] = !at || at == to ? to : at < to ? at + 3 : at - 3;
    }
    MARK(8) lfx(e, P_PAD, W.bus[0][0], W.bus[0][1]);
    lfx(e, P_PLUCK, W.bus[3][0], W.bus[3][1]);
    lfx(e, P_BASS, W.bass[0], W.bass[1]);
    MARK(9) drums(e, wet, echo, lv[2]);
    MARK(10) sum = 0;
    int32_t high = 0, said = 0, saidhigh = 0;
    int32_t *was = e->you->mix.was, at[4];
    for (int32_t i = 0; i < 4; i++)
        at[i] = near(was[i], i ? lv[i] : LOW_PAD(mq(lv[0], e->even)), 6);
    int32_t p0 = mq(was[0], padduck(e, was[4])), p1 = mq(at[0], padduck(e, e->duck));
    for (int32_t c = 0; c < 2; c++) {
        sum += mix_pad(e, c, p1, wet[P_PAD], echo[P_PAD], p0, &high);
        mix_drums(e, c, at[2], was[2]);
        mix_plucks(e, c, at[3], wet[P_PLUCK], echo[P_PLUCK], was[3], &said, &saidhigh);
        mix_bass(e, c, mg, lv[2], wet[P_BASS], echo[P_BASS]);
    }
    for (int32_t i = 0; i < 4; i++)
        was[i] = at[i];
    was[4] = e->duck;
    MARK(11) echoes(e, eg);
    MARK(12) hall_in(e);
    CLEAR(W.tail);
    hall_read(e);
    hall_out(e);
    MARK(13) hall_turn();
    hall_write(e);
    MARK(14) small_room(e);
    MARK(15) highpass(e);
    FRAMES {
        ol[n] = W.out[0][n];
        or_[n] = W.out[1][n];
    }
    if (e->mg == ONE)
        level_pad(e, sum, high);
    if (e->said_.ask) {
        e->ear[1].all += (said - e->ear[1].all) / 40;
        e->ear[1].high += (saidhigh - e->ear[1].high) / 40;
        if (e->ear[1].all > e->said_.top) {
            e->said_.top = e->ear[1].all;
            e->said_.topof = e->ear[1].high;
        }
    }
    MARK(16)
}
