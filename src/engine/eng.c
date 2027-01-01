/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026-2027 momo20261121 */
#include "eng.h"
#include "tables.h"

#define HALL 540
#define HALL_MS 4250
#define ROOM 540
#define PAD_LIGHT 46, 56, 65
#define PADFULL 7000
#define KV0 10700
#define KV1 8500
#define KV2 4000
#define KV3 3200

#define LOW_KICK(l, r)
#define LOW_PAD(v) (v)
#define LOW_HALL(s, v)
#define LOW_SEND(i, l, r)
#define LOW_BASS(hz, t) (t)
#define LOW_LINE
#define LOW_PITCH
#define KICK_UP 44
#define KICK_LIGHT 30
#define ONE 32767
#define TPS 750
#include "dsp.h"

static uint32_t rnd(V2 *e) {
    e->rng ^= e->rng << 13;
    e->rng ^= e->rng >> 17;
    e->rng ^= e->rng << 5;
    return e->rng;
}

QUICK uint32_t noise(V2 *e) {
    e->nrng ^= e->nrng << 13;
    e->nrng ^= e->nrng >> 17;
    e->nrng ^= e->nrng << 5;
    return e->nrng;
}

static int32_t rn(V2 *e, int32_t n) {
    return (int32_t)(((rnd(e) >> 16) * (uint32_t)n) >> 16);
}

static int32_t ran(V2 *e, int32_t a, int32_t b) {
    return a + rn(e, b - a + 1);
}

QUICK int32_t cl(int32_t v, int32_t a, int32_t b) {
    return v < a ? a : v > b ? b : v;
}

QUICK int32_t mixq(int32_t a, int32_t b, int32_t x) {
    return a + mq(b - a, x);
}

static int32_t three(int32_t lo, int32_t mid, int32_t hi, int32_t x) {
    return x < 16384 ? lo + mq(mid - lo, x * 2) : mid + mq(hi - mid, (x - 16384) * 2);
}

static int32_t fade(int32_t a, int32_t b, int32_t x) {
    x = cl((x - a * 32767 / 100) * 100 / (b - a), 0, ONE);
    return cl(mq(mq(x, x), 98304 - 2 * x), 0, ONE);
}

static int32_t exp2q(int32_t q) {
    uint32_t f = (uint32_t)q & 1023;
    int32_t s = q >> 10, m = (int32_t)(32768 + ((f * 22713) >> 10) + (((f * f) >> 10) * 7871 >> 10) +
                                       ((((f * f) >> 10) * f >> 10) * 2183 >> 10));
    return s >= 0 ? m << cl(s, 0, 14) : m >> cl(-s, 0, 31);
}

static int32_t dbq(int32_t tenths) {
    return exp2q(tenths * 1701 / 100);
}

QUICK int32_t sine(uint32_t p) {
    return SINE[p >> 22];
}

static int32_t swell(int32_t x) {
    return sine((uint32_t)cl(x, 0, ONE) << 15);
}

static int32_t sec(int32_t ms) {
    return ms * TPS / 1000;
}

static int32_t near(int32_t a, int32_t to, int32_t n) {
    int32_t d = to - a;
    return a + (d > n || d < -n ? d / n : d);
}

QUICK int16_t sat(int32_t v) {
    return (int16_t)cl(v, -32767, 32767);
}

static uint32_t pinc(int32_t m) {
    int32_t s = m - 42, o = 0;
    while (s > 15) {
        s -= 12;
        o++;
    }
    uint32_t d = 0;
    while (s < -15) {
        s += 12;
        d++;
    }
    return ((uint32_t)(((uint64_t)SEMI[s + 15] * 16553510u) >> 16) << o) >> d;
}

static uint32_t P(const V2 *e, int32_t m) {
    return (uint32_t)(((uint64_t)pinc(m) * e->tune) >> 16);
}

static int32_t tc(int32_t ms) {
    int32_t t = ms * TPS / 1000;
    return t < 2 ? 1 << 23 : (1 << 24) / t;
}

static const uint8_t VC[7] = {85, 70, 62, 50, 50, 36, 42};

static const struct {
    uint8_t bpm, kit[2], kitg[2];
    int16_t kgain;
    uint8_t swap, swing, human;
} REGION[4] = {{120, {3, 2}, {10, 15}, 6200, 0, 20, 40},
               {132, {3, 0}, {12, 18}, 32767, 1, 10, 25},
               {80, {3, 2}, {10, 8}, 6800, 1, 20, 65},
               {52, {3, 2}, {6, 6}, 0, 1, 0, 80}};

static int32_t push(const V2 *e, int32_t en, int32_t v) {
    return mixq(v, en ? 24575 + v / 4 : 19660 + v * 2 / 5, e->pace);
}

enum { LEV, TON, ACT };

static const uint8_t MIDDLE[4][2] = {{50, 50}, {80, 40}, {30, 70}, {10, 30}};

static const uint8_t START_LEV[4][LAYERS] = {{7, 26, 0, 116, 18, 49, 13},
                                             {110, 28, 50, 43, 33, 31, 13},
                                             {24, 75, 43, 154, 234, 118, 125},
                                             {37, 60, 77, 115, 115, 115, 115}};
static const int8_t START_TON[4][LAYERS] = {{-14, -10, 0, 0, -1, -2, 0},
                                            {1, 5, 9, 15, 8, 3, 8},
                                            {4, 4, -4, -10, -2, -2, -7},
                                            {-3, -7, -9, -5, -6, -3, -5}},
                    START_ACT[4][LAYERS] = {{-8, 0, 4, 3, 0, 0, 2},
                                            {-34, 0, 0, 11, 1, 6, 10},
                                            {-10, 4, -8, 0, 0, 4, 3},
                                            {-4, 0, -13, -5, -16, -12, -8}};
#define TRIP 128

typedef struct {
    uint8_t light;
    int8_t ton;
    uint8_t want[4];
} Sort;

static const Sort SORT[5][8] = {
    {{4, 0, {99, 99, 99, 99}},
     [HAZE] = {4, -5, {0, 0, 0, 0}},
     [DRIFT] = {3, 0, {99, 99, 99, 0}},
     [STRINGS] = {6, 0, {0, 0, 4, 99}},
     [CLOUD] = {6, 28, {0, 0, 0, 0}},
     [PULSE] = {5, 0, {4, 0, 4, 99}}},
    {{4, 0, {99, 99, 99, 99}},
     [KEYS] = {3, -12, {0, 99, 0, 0}},
     [MARIMBA] = {4, 5, {0, 99, 0, 99}},
     [STRING] = {5, 6, {99, 99, 99, 99}},
     [BLIP] = {5, 5, {18, 99, 99, 99}},
     [METAL] = {7, 25, {30, 99, 6, 3}},
     [ACID] = {5, 5, {99, 0, 99, 99}},
     [HOLLOW] = {5, 5, {99, 11, 99, 99}}},
    {{4, 0, {99, 99, 99, 99}},
     [SUB] = {2, -15, {98, 99, 0, 0}},
     [ROLL] = {4, 0, {98, 0, 99, 99}},
     [EDGE] = {3, 0, {99, 19, 99, 99}},
     [GROWL] = {6, -10, {0, 0, 99, 99}}},
    {{4, 0, {99, 99, 99, 99}},
     [GONG] = {1, 0, {99, 98, 99, 99}},
     [SHAKE] = {2, 0, {99, 0, 99, 99}},
     [OPENED] = {3, 0, {99, 9, 99, 99}},
     [RIDE] = {4, 0, {99, 99, 99, 99}},
     [NONE] = {2, 0, {99, 12, 99, 99}}},
    {{5, 0, {99, 99, 99, 99}}, [CLAP] = {5, 0, {0, 0, 99, 0}}, [SNARE] = {5, 0, {11, 11, 0, 11}}}};
static const int8_t PAD_ACT[6] = {0, 36, -6, 0, 3, 0};
static const uint8_t PAD_WET[6] = {100, 100, 60, 90, 140, 35};
static const uint8_t BYHAND[7] = {KEYS, MARIMBA, STRING, BLIP, ACID, METAL, HOLLOW};

static int32_t sound_(const V2 *e, int32_t l) {
    return l == P_PAD     ? e->pad
           : l == P_PLUCK ? e->plk
           : l == P_KICK  ? e->ksnd + 1
           : l == P_SNARE ? e->snare
           : e->nextlow   ? e->nextlow
                          : e->low;
}

enum { WHOLE, LIGHT_, HEAVY };

static int32_t pace_(const V2 *e, int32_t n, int32_t part) {
    static const uint8_t FROM[3] = {TRIP, TRIP, 88}, TO[3] = {12, 48, 12};
    int32_t t = e->trip;
    return !t ? n : t > FROM[part] ? 1 << 24 : t > TO[part] ? t - TO[part] : 1;
}

static int32_t part_(int32_t l) {
    return l == P_BASS || l == P_KICK || l == P_SNARE ? HEAVY : LIGHT_;
}

static int32_t still(V2 *e, int32_t was, int32_t is) {
    return e->trip > 40 && rn(e, TRIP - 48) < e->trip - 40 ? was : is;
}

static void balance(V2 *e);

static int32_t level_(const V2 *e, int32_t v, int32_t to, int32_t n, int32_t part) {
    int32_t p = pace_(e, n, part);
    return !e->trip || p == 1 ? (to - v) / p : (to - v) / p * ((v + to / 16) * 64 / (v + to + 1)) / 32;
}

static void starts(V2 *e, int32_t now) {
    for (int32_t i = 0; i < 2; i++) {
        int32_t to = MIDDLE[e->scene][i] * 64, d = to - e->mid[i];
        e->mid[i] = now || (d < 12 && d > -12) ? to : e->mid[i] + d / pace_(e, 12, WHOLE);
    }
    for (int32_t l = 0; l < LAYERS; l++)
        for (int32_t p = 0; p < 3; p++) {
            int32_t to = 64 * (p == LEV   ? START_LEV[e->scene][l]
                               : p == TON ? START_TON[e->scene][l] +
                                                (l < 3 ? SORT[l][l == P_BASS ? e->low : sound_(e, l)].ton : 0)
                                          : START_ACT[e->scene][l] +
                                                (l == P_PAD ? PAD_ACT[e->pad] / (e->scene == 3 ? 2 : 1) : 0)),
                    d = to - e->base[p][l];
            e->base[p][l] = (int16_t)(now ? to
                                          : e->base[p][l] +
                                                (p == LEV ? level_(e, e->base[p][l], to, 40, part_(l))
                                                          : d / pace_(e, 40, part_(l))) +
                                                (e->trip < 2 && d / 40 == 0 ? d : 0));
        }
    balance(e);
}

static int32_t focus_(const V2 *e) {
    return cl(ONE - e->pace - e->calm * 10 / 3, 0, ONE);
}

enum {
    WHOLE_,
    PAD_NEAR,
    SMALL_HALL,
    HAT_BEAT,
    PULSE_HOLD,
    KICK_SHORT,
    KICK_BACK,
    SPEAKS_UP,
    FLOW_,
    BREATH_,
    HAVE_
};

static const int16_t SCENE_[HAVE_][4] = {[WHOLE_] = {12004, 1164, 0, 0},  [PAD_NEAR] = {0, 18052, 0, 0},
                                         [SMALL_HALL] = {6500, 0, 0, 0},  [HAT_BEAT] = {26000, 0, 0, 0},
                                         [PULSE_HOLD] = {20000, 0, 0, 0}, [KICK_SHORT] = {32767, 0, 0, 0},
                                         [KICK_BACK] = {-5500, 0, 0, 0},  [SPEAKS_UP] = {35, 0, 0, 0},
                                         [FLOW_] = {0, 0, 0, 32767},      [BREATH_] = {0, 0, 0, 8000}};

typedef struct {
    int32_t a, pace, calm, v;
    uint32_t bent;
} Kept;

QUICK int same(Kept *q, const V2 *e, int32_t a) {
    if (q->a == a && q->pace == e->pace + 1 && q->calm == e->calm && q->bent == e->bent)
        return 1;
    q->a = a;
    q->pace = e->pace + 1;
    q->calm = e->calm;
    q->bent = e->bent;
    return 0;
}

static int32_t of_(const V2 *e, int32_t what) {
    static Kept q[HAVE_];
    if (same(&q[what], e, 0))
        return q[what].v;
    int32_t deep = cl((e->calm - 10000) * 36 / 25, 0, ONE),
            part[4] = {focus_(e), e->pace, cl(cl(e->calm * 10 / 3, 0, ONE) - deep - e->pace, 0, ONE), deep},
            v = 0;
    for (int32_t i = 0; i < 4; i++)
        if (SCENE_[what][i])
            v += mq(SCENE_[what][i], part[i]);
    return q[what].v = v;
}

static int32_t flows(const V2 *e) {
    return of_(e, FLOW_) > ONE / 2;
}

static int32_t wild(const V2 *e, int32_t l, int32_t p) {
    static const int16_t A[3] = {2300, 3600, 3600};
    int32_t v = mq(sine(e->osc[l] + (uint32_t)p * 1431655765u), A[p]) + e->off[l][p];
    if (p == TON)
        v -= mq(v, mq(16384, cl(ONE - e->calm * 10 / 3, 0, ONE)));
    return v - mq(v, e->calm) / 2;
}

static int32_t shown(const V2 *e, int32_t j) {
    int32_t k = e->k[j];
    if (e->trip)
        return e->glid[j];
    if (j == BRIGHT || j == EVOLVE || !e->pace)
        return k;
    int32_t p = mq(e->pace, j == ENERGY ? 24576 : 19661);
    return cl(cl(k - p, 0, ONE) * 32768 / (ONE - p), 0, ONE);
}

#define CURVES {{0, 38, 50, 62, 100}, {0, 44, 61, 73, 84}, {0, 25, 50, 75, 100}, {0, 25, 50, 75, 100}}
#define CURVET {{0, 40, 60, 71, 80}, {0, 18, 35, 53, 70}, {0, 25, 50, 75, 100}, {0, 25, 50, 75, 100}}
static const uint8_t CURVE[3][4][5] = {
    CURVES, {{0, 25, 50, 75, 100}, {0, 25, 50, 75, 100}, {0, 25, 50, 75, 100}, {0, 25, 50, 75, 100}}, CURVET};

static int32_t scenes_(const V2 *e, const int32_t *v) {
    return mixq(e->calm <= 10000 ? mixq(v[0], v[2], cl(e->calm * 13 / 4, 0, ONE))
                                 : mixq(v[2], v[3], cl((e->calm - 10000) * 23 / 16, 0, ONE)),
                v[1], e->pace);
}

static int32_t smooth_(const uint8_t *c, int32_t n, int32_t k) {
    int32_t at = cl(k, 0, ONE) * (n - 1), i = cl(at >> 15, 0, n - 2), t = at - (i << 15), d = c[i + 1] - c[i],
            b = i ? c[i] - c[i - 1] : d, a = i < n - 2 ? c[i + 2] - c[i + 1] : d, tt = mq(t, t),
            ttt = mq(tt, t);
    int32_t in = b + d ? 65534 * b / (b + d) * d : 0, out = d + a ? 65534 * d / (d + a) * a : 0;
    return cl((c[i] * ONE + d * (3 * tt - 2 * ttt) + mq(in, t - 2 * tt + ttt) + mq(out, ttt - tt)) / 100, 0,
              ONE);
}

static int32_t smooth(const uint8_t *c, int32_t n, int32_t k) {
    static struct {
        const uint8_t *c;
        int32_t k, v;
    } kept[64];

    uint32_t i = ((uint32_t)(uintptr_t)c * 5u ^ (uint32_t)k ^ (uint32_t)k >> 6) & 63u;
    if (kept[i].c != c || kept[i].k != k) {
        kept[i].v = smooth_(c, n, k);
        kept[i].k = k;
        kept[i].c = c;
    }
    return kept[i].v;
}

static int32_t stands(const V2 *e, int32_t j, int32_t s, int32_t k) {
    return e->bent >> (s * 3 + j) & 1 ? smooth(CURVE[j][s], 5, k) : k;
}

static int32_t bend(const V2 *e, int32_t j, int32_t k) {
    if (e->pace >= ONE)
        return stands(e, j, 1, k);
    if (!e->pace && (!e->calm || e->calm == 10000 || e->calm == ONE))
        return stands(e, j, !e->calm ? 0 : e->calm == ONE ? 3 : 2, k);
    int32_t v[4];
    for (int32_t s = 0; s < 4; s++)
        v[s] = stands(e, j, s, k);
    return scenes_(e, v);
}

static int32_t curved(const V2 *e, int32_t j) {
    static Kept q[3];
    int32_t k = shown(e, j);
    if (!same(&q[j], e, k))
        q[j].v = bend(e, j, k);
    return q[j].v;
}

static int32_t through(int32_t k, int32_t h, int32_t m) {
    h = cl(h, 1600, 31000);
    m = cl(m, 1600, 31000);
    int32_t a = mq(k, mq(m, ONE - h)), b = mq(ONE - k, mq(h, ONE - m));
    return a + b ? a * ONE / (a + b) : m;
}

static const uint8_t HOME_[3][4] = {{50, 70, 30, 10}, {50, 40, 70, 20}, {50, 40, 30, 20}};

static int32_t home_at(const V2 *e, int32_t j) {
    static Kept q[3];
    if (same(&q[j], e, 0))
        return q[j].v;
    int32_t v[4];
    for (int32_t s = 0; s < 4; s++)
        v[s] = HOME_[j][s] * 327;
    return q[j].v = scenes_(e, v);
}

static int32_t new_(const V2 *e, int32_t j) {
    return e->bent >> (e->scene * 3 + j) & 1;
}

static void balance(V2 *e) {
    static const int8_t LO[8] = {100, 100, 65, 25, 0, 0, 0, 0},
                        HI[4][8] = {{0, 0, 0, 5, 25, 60, 90, 100},
                                    {0, 0, -35, -35, 0, 25, 40, 45},
                                    {-60, -45, -20, 15, 45, 80, 100, 100},
                                    {-12, -38, -48, -35, 0, 25, 40, 45}};
    static const int16_t OWN[8] = {700, -170, -255};
    static const uint16_t SUBS[2][8] = {{2380, 1190, 255}, {1190, 510, 0}};
    int32_t d[2], dream = cl((e->calm - 10000) / 1800, 0, 12),
                  strong = cl((e->mid[0] - 1920) * 128 / 1280, 0, 128);
    for (int32_t i = 0; i < 2; i++)
        d[i] = cl((curved(e, i ? BRIGHT : ENERGY) * 100 / 512 - e->mid[i]) * (i ? 34 : 12 + dream) / 64,
                  i ? -1250 : -1100, i ? 800 : 900 - dream * 25);
    for (int32_t i = 0; i < 2; i++)
        if (new_(e, i)) {
            int32_t by = i ? 34 : 12 + dream,
                    hi = cl((6400 - e->mid[i]) * by / 64, 0, i ? 800 : 900 - dream * 25),
                    lo = cl(e->mid[i] * by / 64, 0, i ? 1250 : 1100);
            d[i] = mq(through(curved(e, i), e->mid[i] * 512 / 100, lo * ONE / (lo + hi)), lo + hi) - lo;
        }
    for (int32_t i = 0; i < 8; i++)
        e->by_hz[i] = exp2q((d[0] * LO[i] + d[1] * (HI[(d[1] < 0) + (e->calm > 20000 ? 0 : 2)][i] -
                                                    (!i && d[1] < 0 ? mq(28, e->pace) : 0))) /
                                100 -
                            SUBS[0][i] - (SUBS[1][i] - SUBS[0][i]) * strong / 128 - mq(OWN[i], focus_(e)));
}

static int32_t lit(const V2 *e, int32_t hz) {
    int32_t i = 0;
    while (hz >= 100 && i < 6) {
        hz >>= 1;
        i++;
    }
    return e->by_hz[i] + (e->by_hz[i + 1] - e->by_hz[i]) * cl(hz - 50, 0, 50) / 50;
}

static int32_t ton(const V2 *e, int32_t i);

static int32_t beaty(int32_t i) {
    return i == P_BASS || i == P_KICK || i == P_SNARE;
}

static int32_t reach(const V2 *e, int32_t l, int32_t p) {
    int32_t en = curved(e, ENERGY), own = wild(e, l, p) + (p == LEV ? 0 : e->base[p][l] * 5);
    if (p == LEV)
        return cl(beaty(l) ? en + mq(own, cl(en * 4, 0, ONE)) : 16384 + own, 0, ONE);
    int32_t j = p == TON ? BRIGHT : TEXTURE, k = curved(e, j);
    if (new_(e, j)) {
        int32_t h = home_at(e, j);
        return cl(through(k, h, h + e->base[p][l] * 5) + own - e->base[p][l] * 5, 0, ONE);
    }
    return cl(k + own, 0, ONE);
}

static int32_t act(const V2 *e, int32_t i) {
    int32_t en = beaty(i);
    return e->ctl[i][F_ACT] >= 0 ? push(e, en, e->ctl[i][F_ACT] * 327) : push(e, en, reach(e, i, ACT));
}

static int32_t grip(const V2 *e) {
    return mq(fade(35, 100, reach(e, P_KICK, LEV)), cl((ONE - e->calm) * 2, 0, ONE));
}

static const uint8_t FIRM_[4][3] = {{0, 12, 62}, {30, 64, 100}, {20, 54, 70}, {0, 10, 30}};

static int32_t firm_at(const V2 *e, int32_t en, int32_t home) {
    static Kept q[2];
    if (same(&q[home], e, home ? 0 : en))
        return q[home].v;
    int32_t v[4];
    for (int32_t i = 0; i < 4; i++)
        v[i] = smooth(FIRM_[i], 3, home ? stands(e, ENERGY, i, HOME_[ENERGY][i] * 327) : en);
    return q[home].v = scenes_(e, v);
}

static int32_t firm(const V2 *e, int32_t l) {
    return firm_at(e, beaty(l) ? reach(e, l, LEV) : curved(e, ENERGY), 0);
}

static int32_t rise_(const V2 *e, int32_t l, int32_t ms) {
    return mq(ms * 8, cl((16384 - firm(e, l)) * 2, 0, ONE)) / 8;
}

static int32_t gentle(const V2 *e, int32_t l) {
    return cl((25500 - firm(e, l)) / 144, 0, 100);
}

static int32_t with_(const V2 *e, int32_t l) {
    return l == P_PAD || beaty(l) ? ONE : exp2q((firm(e, l) - firm_at(e, 0, 1)) / 24);
}

static int32_t pow_(const V2 *e, int32_t i) {
    return push(e, 1, reach(e, i, LEV));
}

static int32_t hard(const V2 *e, int32_t i) {
    return mq(e->pace, reach(e, i, LEV));
}

static const int8_t SAME_KICK[8][3] = {{-6, 7, 14}, {10, 18, 20}, {-5, 1, -1},    {4, 4, 3},
                                       {-8, 4, 10}, {-18, 0, 10}, {-13, -11, -6}, {-7, -4, 2}},
                    SAME_BASS[5][3] = {{0, 0, 0}, {-10, -10, -10}, {1, 3, 4}, {0, 4, 9}, {7, 12, 17}};

static int32_t aside(const V2 *e, int32_t l, int32_t t) {
    int32_t h = home_at(e, BRIGHT), m = h + e->base[TON][l] * 5;
    return e->ctl[l][F_TONE] >= 0 ? t : cl(t + through(h, h, m) - through(curved(e, BRIGHT), h, m), 0, ONE);
}

static int32_t same_(const V2 *e, int32_t v, const int8_t *q, int32_t l) {
    int32_t t = (l == P_BASS || (l == P_KICK && focus_(e) > 16384)) && new_(e, BRIGHT)
                    ? aside(e, l, ton(e, l)) * 100 / ONE
                    : ton(e, l) * 100 / ONE,
            x = t < 50 ? q[0] * 30 + (q[1] - q[0]) * (cl(t, 5, 50) - 20)
                       : q[1] * 30 + (q[2] - q[1]) * (cl(t, 50, 95) - 50);
    return mq(v, exp2q(x * 17 / 12));
}

static int32_t eased(const V2 *e, int32_t v) {
    int32_t d = 70 - curved(e, ENERGY) * 100 / ONE;
    return d <= 0 || !e->pace ? v : v - mq(v - v / (100 + d * 18 / 10) * 100, e->pace);
}

static int32_t gain(const V2 *e, int32_t i) {
    return three(9000, 32767, 50000, reach(e, i, LEV));
}

static int32_t held_(const V2 *e, int32_t i) {
    int32_t v = e->ctl[i][F_ACT];
    return v < 0 || v > 24 ? ONE : v * 1365;
}

static int32_t raw(const V2 *e, int32_t i) {
    return e->ctl[i][F_ACT] >= 0 ? e->ctl[i][F_ACT] * 327 : reach(e, i, ACT);
}

static int32_t drive(const V2 *e, int32_t i) {
    return mq(e->pace, raw(e, i));
}

static int32_t ton(const V2 *e, int32_t i) {
    return e->ctl[i][F_TONE] >= 0 ? e->ctl[i][F_TONE] * 327 : reach(e, i, TON);
}

static int32_t lev(V2 *e, int32_t i, int32_t a) {
    int32_t v = e->ctl[i][F_LEVEL];
    if (v >= 0)
        a = v * v * 32767 / 10000;
    else
        a = cl(a, 0, 60000) * (e->base[LEV][i] / 8) / 800;
    e->livel[i] = cl(a, 0, ONE);
    return e->livel[i];
}

enum { PHRYGIAN, MINOR9, DORIAN, SPARSE, SUSPENDED, MAJOR9, LYDIAN, COLOURS };

static const uint16_t NOTES_[COLOURS] = {0x48B, 0x48D, 0x28D, 0x085, 0x4A5, 0x895, 0x8D5},
                      TELL[COLOURS] = {0x00A, 0x004, 0x200, 0x084, 0x020, 0x804, 0x040};
static const uint8_t LIGHT[COLOURS] = {0, 3, 1, 5, 4, 6, 8};

static const struct {
    uint8_t want[COLOURS], light, mood, far, small[2];
} SCENE_H[4] = {{{255, 0, 14, 4, 2, 8, 255}, 46, 50, 14, {60, 15}},
                {{4, 0, 5, 6, 22, 34, 255}, 15, 40, 14, {50, 15}},
                {{255, 24, 60, 6, 8, 0, 2}, 65, 80, 0, {25, 55}},
                {{255, 30, 24, 0, 8, 8, 0}, 60, 63, 4, {20, 50}}};

static int32_t turnto(int32_t set, int32_t by) {
    return (set << by | set >> (12 - by)) & 4095;
}

static int32_t inpool(const V2 *e, int32_t n) {
    if (e->notes)
        return e->notes >> ((n + 120) % 12) & 1;
    return NOTES_[e->colour] >> ((n + 120 - e->root) % 12) & 1;
}

static int32_t tnow(const V2 *e) {
    return (int32_t)e->tick;
}

static int32_t barred(const V2 *e) {
    return e->scene == 1 && !e->two && !e->trip;
}

static int32_t goes(const V2 *e, int32_t x) {
    return barred(e) ? 0 : x;
}

static int32_t leaning(const V2 *e, int32_t knob) {
    int32_t b = cl(knob + e->calm / 983, 0, 85);
    return SCENE_H[e->scene].light * 10 + (b - SCENE_H[e->scene].mood) * 10;
}

static int32_t lean(const V2 *e) {
    return leaning(e, e->knob[BRIGHT] + e->gone[BRIGHT] * 100 / ONE);
}

static const uint8_t SHAPE[3][7][2] = {
    {{33, 44}, {45, 52}, {54, 60}, {52, 58}, {48, 55}, {57, 63}, {53, 60}},
    {{33, 44}, {46, 53}, {62, 73}, {54, 60}, {50, 57}, {64, 70}, {57, 64}},
    {{33, 44}, {47, 53}, {62, 73}, {59, 65}, {45, 52}, {61, 67}, {50, 56}}};

static int32_t place(const V2 *e, int32_t lane, int32_t top) {
    int32_t i = e->spread >> 7, a = SHAPE[i][lane][top];
    return i > 1 ? a : a + ((SHAPE[i + 1][lane][top] - a) * (e->spread & 127) + 64) / 128;
}

static void spread_(V2 *e) {
    e->spread_to = (int16_t)((e->spread + 70 + rn(e, 117)) % 257);
}

static int32_t lifted(const V2 *e) {
    return three(-3, 0, 3, e->k[BRIGHT]) + e->hue[H_HIGH] / 8000;
}

static void leave(V2 *e, int32_t within) {
    int32_t t = tnow(e), up = lifted(e);
    for (int32_t i = 0; i < 14; i++) {
        Bed *b = &e->bed[i];
        if (b->on != 1)
            continue;
        int32_t from = place(e, b->lane, 0) + up, to = place(e, b->lane, 1) + up;
        if (b->lane ? inpool(e, b->midi) && b->midi >= from - 2 && b->midi <= to + 2 : b->midi == e->tonic)
            continue;
        int32_t x = goes(e, t + (b->lane ? rn(e, sec(inpool(e, b->midi) ? within * 2 : within)) : 0));
        if (x < b->end)
            b->end = x;
    }
}

enum { TO_LIGHT, TO_COLOUR, TO_HOME, TO_PLACE };

static int32_t rises(int32_t was, int32_t is) {
    int32_t lost = was & ~is, new_n = is & ~was, sum = 0;
    if (!lost || !new_n)
        return 0;
    for (int32_t i = 0; i < 12; i++)
        if (new_n >> i & 1) {
            int32_t up = 7, down = 7;
            for (int32_t d = 1; d < 7; d++) {
                if (up == 7 && lost >> (i + 12 - d) % 12 & 1)
                    up = d;
                if (down == 7 && lost >> (i + d) % 12 & 1)
                    down = d;
            }
            sum += up == down ? 0 : up < down ? 3 - (up > 2 ? 2 : up - 1) : -3 + (down > 2 ? 2 : down - 1);
        }
    return cl(sum * 40, -250, 250);
}

static int32_t lydian(const V2 *e) {
    return e->colour == LYDIAN && !e->notes && e->calm < 20000;
}

SELDOM static void carried(V2 *e) {
    int32_t t = tnow(e), has[2] = {0, 0}, go[2] = {-1, -1}, high = e->tonic + 18;
    for (int32_t i = 0; i < 14; i++) {
        Bed *b = &e->bed[i];
        if (b->on != 1 || !b->lane)
            continue;
        int32_t d = (b->midi + 120 - e->root) % 12, up = d == 6;
        if (d == 7 || (up && b->midi >= high)) {
            if (b->end > t + sec(1500))
                has[up] = 1;
            continue;
        }
        if (up) {
            int32_t x = goes(e, t + rn(e, sec(800)));
            if (x < b->end)
                b->end = x;
        }
        if (go[0] < 0 || b->midi < e->bed[go[0]].midi)
            go[0] = i;
        if (go[1] < 0 || b->midi > e->bed[go[1]].midi)
            go[1] = i;
    }
    for (int32_t j = 0; j < 2; j++)
        if (!has[j] && go[j] >= 0) {
            Bed *b = &e->bed[go[j]];
            int32_t x = goes(e, t + rn(e, sec(j ? 2000 : 800)) + (j ? sec(1000) : 0));
            if (x < b->end)
                b->end = x;
        }
    if (!has[0])
        e->fresh = (uint8_t)((e->root + 7) % 12 + 1);
}

SELDOM static void move(V2 *e, int32_t how) {
    int32_t best = 1 << 30, h = e->root, c = e->colour, to = lean(e),
            now = turnto(NOTES_[e->colour], e->root), s = e->scene;
    e->leant = (int16_t)leaning(e, e->knob[BRIGHT]);
    e->lent = (int16_t)to;
    for (int32_t i = 0; i < 12; i++) {
        int32_t by = (i + 12 - e->root) % 12;
        if (e->hroot >= 0               ? i != e->hroot
            : how == TO_HOME            ? !(0x7BC >> by & 1)
            : how == TO_PLACE || s != 1 ? !(0x7BD >> by & 1)
                                        : by)
            continue;
        if (how == TO_COLOUR && by)
            continue;
        for (int32_t j = 0; j < COLOURS; j++) {
            int32_t want = SCENE_H[s].want[j],
                    d = LIGHT[j] * 100 +
                        (e->notes || LIGHT[j] < 6 ? 0 : cl(rises(now, turnto(NOTES_[j], i)), -250, 0)) - to,
                    x, lost = now & ~turnto(NOTES_[j], i);
            if (e->hcolour >= 0 ? j != e->hcolour
                                : want == 255 || (how != TO_LIGHT && how != TO_HOME && j == e->colour))
                continue;
            x = want + d * d / 1800 + (how == TO_PLACE && by ? SCENE_H[s].far : 0);
            int32_t n = 0;
            for (; lost; lost &= lost - 1)
                n++;
            x += 4 * n + (by && n > 1 ? 6 * (n - 1) * (n - 1) : 0);
            if (j == LYDIAN && !e->notes && e->calm < 20000)
                x -= cl(rises(now, turnto(NOTES_[j], i)), -250, 0) / 6;
            if (how == TO_LIGHT)
                x += (by ? 14 : 0) - (j == e->colour && !by ? 5 : 0);
            else
                x += rn(e, 16) +
                     (j == e->past[0]   ? 22
                      : j == e->past[1] ? 10
                                        : 0) +
                     (i == e->was_home && by ? 12 : 0);
            if (x < best) {
                best = x;
                h = i;
                c = j;
            }
        }
    }
    if (c != e->colour) {
        e->past[1] = e->past[0];
        e->past[0] = e->colour;
    }
    if (h != e->root)
        e->was_home = e->root;
    e->root = (uint8_t)h;
    e->colour = (uint8_t)c;
    e->tonic = (uint8_t)(h < 9 ? 36 + h : 24 + h);
    leave(e, how == TO_LIGHT && e->trip ? 4000 : 1500);
    if (lydian(e))
        carried(e);
}

static int32_t slow(int32_t ev) {
    return three(6349, 5120, 3072, ev) + cl(6553 - ev, 0, 6553) * 9 / 32;
}

static int32_t period(const V2 *e) {
    return exp2q(slow(e->k[EVOLVE])) >> 11;
}

static int32_t pulse(const V2 *e) {
    return 131072 / period(e);
}

SELDOM static void harmony(V2 *e, int32_t place_) {
    int32_t r = rn(e, 100), a = SCENE_H[e->scene].small[0], b = SCENE_H[e->scene].small[1];
    if (place_) {
        spread_(e);
        e->spread = e->spread_to;
        move(e, TO_PLACE);
    } else if (r < a && e->hcolour < 0)
        move(e, TO_COLOUR);
    else if (r >= a && r < a + b && e->hroot < 0)
        move(e, TO_HOME);
    else
        spread_(e);
}

static const uint16_t HL[8] = {1289, 1663, 2039, 2467, 2903, 3373, 3821, 4177};

static void ring(V2 *e) {
    int32_t o = three(0, 1990, 3170, e->wetv) - 2132, t = HALL_MS * (exp2q(o) >> 3) >> 12;
    e->hin = exp2q(-o / 2);
    for (int32_t i = 0; i < 8; i++)
        e->rg[i] = exp2q(-(int32_t)(10205u * HL[i] / 24u / (uint32_t)t));
}

static const uint8_t HALL_OF[4] = {56, 14, 43, 66};

static int32_t own_light(const V2 *e) {
    return e->mid[1] * 512 / 100;
}

SELDOM static void sweep(V2 *e) {
    static const uint8_t MO[4] = {25, 60, 30, 20};
    int32_t b = e->k[BRIGHT], m = e->hflt[3] >= 0 ? e->hflt[3] * 327 : MO[e->scene] * 327, sp = pulse(e),
            v[3];
    e->motv += (m - e->motv) / 16;
    if (!(e->frozen & R_TONE)) {
        static const uint32_t W[3] = {16777216u / 256u, 24403223u / 256u, 11671107u / 256u};
        for (int32_t i = 0; i < 3; i++)
            e->sw[i] += W[i] * (uint32_t)sp;
    }
    v[0] = b + mq(sine(e->sw[0]) * 2 / 5, e->motv);
    v[1] = three(5000, 13000, 27000, b) + mq(sine(e->sw[1]) / 3, mq(e->motv, 12000 + e->pace * 3 / 5));
    v[2] = 15000 + mq(sine(e->sw[2]) / 2, e->motv);
    if (!(e->frozen & R_TONE))
        e->sws += 5592405u / 256u * (uint32_t)sp * 2u;
    int32_t sm = e->hspin >= 0 ? e->hspin * 327 : 9830,
            we = e->roomv >= 0 ? e->wetv
                               : cl(HALL_OF[e->scene] * 327 * PAD_WET[e->pad] / 100 +
                                        (16384 - own_light(e)) / 2 + mq(sine(e->sws) / 3, sm),
                                    0, ONE);
    e->wetv += (we - e->wetv) / pace_(e, 10, WHOLE);
    ring(e);
    int32_t *to[3] = {&e->cutv, &e->resv, &e->decv};
    for (int32_t i = 0; i < 3; i++)
        if (i == 2 || e->hflt[i] < 0)
            *to[i] += (cl(v[i], 0, ONE) - *to[i]) / 4;
}

static int32_t up_(const V2 *e) {
    return 4096 + of_(e, WHOLE_);
}

#include "mix.h"

static int32_t tilt(const V2 *e, int32_t l) {
    return mset(e, l, M_TYPE) <= 0 ? lcut(e, l) - e->k[BRIGHT] : 0;
}

static void rooms(V2 *e) {
    e->wet[0] = mq(wetof(0, e->wetv), e->pad == CLOUD ? 24000 : ONE);
    if (e->roomv < 0)
        e->wet[0] = mq(e->wet[0], ONE - of_(e, PAD_NEAR));
    e->wet[2] = wetof(2, e->wetv);
    e->wet[3] = wetof(3, e->wetv);
}

static int32_t home_(const V2 *e, int32_t i);

static int32_t root_(int32_t v) {
    int32_t r = 0;
    for (int32_t b = 1 << 15; b; b >>= 1)
        if (r + b < 46341 && (r + b) * (r + b) <= v)
            r += b;
    return r;
}

static int32_t roomy(int32_t wet) {
    return root_(7549747 + mq(mq(wet, wet), wet) * 8192);
}

static int32_t place_(const V2 *e) {
    return wetof(0, cl(HALL_OF[e->scene] * 327 + (16384 - own_light(e)) / 2, 0, ONE));
}

static void levels(V2 *e) {
    int32_t en = e->k[ENERGY], b = e->k[BRIGHT];
    e->lv[0] =
        mq(dbq(-76 + three(45 - 35 * focus_(e) / ONE, 0, 0, en) +
               three(-7, 0, 20, new_(e, BRIGHT) ? home_at(e, BRIGHT) : b) - 30),
           lev(e, P_PAD, 12000 - mq(cl(e->calm - 19000, 0, ONE) * 2, 4600) - mq(3300, hard(e, P_KICK)))) *
        2;
    e->lv[0] = mq(mq(e->lv[0], three(26000, 32767, 40000, reach(e, P_PAD, LEV))), dbq(-25));
    e->lv[0] = e->lv[0] * roomy(place_(e)) / 4096;
    e->lv[2] = dbq(68 + three(0, 0, -10, en));
    e->lv[3] = mq(24000, lev(e, P_PLUCK,
                             mq(mixq(three(2600, 6000, 8800, reach(e, P_PLUCK, LEV)) * 95 / 100,
                                     mq(15000, three(15000, 32767, 44000, reach(e, P_PLUCK, LEV))), e->pace),
                                ONE - e->calm * 3 / 5)));
}

static void wear(V2 *e, Look *q) {
#define SWAP(f)            \
    {                      \
        int32_t t_ = e->f; \
        e->f = q->f;       \
        q->f = t_;         \
    }
    SWAP(pace)
    SWAP(calm) SWAP(kgain) SWAP(mid[0]) SWAP(mid[1]) for (int32_t i = 0; i < 4; i++)
        SWAP(k[i]) for (int32_t i = 0; i < 8; i++)
            SWAP(by_hz[i]) for (int32_t l = 0; l < LAYERS; l++) for (int32_t i = 0; i < 3; i++) {
        int16_t t_ = e->base[i][l];
        e->base[i][l] = q->base[i][l];
        q->base[i][l] = t_;
    }
    {
        uint8_t t_ = e->scene;
        e->scene = q->scene;
        q->scene = t_;
        t_ = e->trip;
        e->trip = q->trip;
        q->trip = t_;
        t_ = e->ksnd;
        e->ksnd = q->ksnd;
        q->ksnd = t_;
    }
}

static void look(V2 *e, Look *q) {
    int32_t keep[4];
    for (int32_t i = 0; i < 4; i++)
        keep[i] = e->lv[i];
    q->up = up_(e);
    levels(e);
    for (int32_t i = 0; i < 4; i++) {
        q->lv[i] = (int32_t)((int64_t)e->lv[i] * q->up >> 12);
        e->lv[i] = keep[i];
    }
}

static void parting(V2 *e) {
    Look *q = &e->behind;
    q->pace = e->pace;
    q->calm = e->calm;
    q->kgain = e->kgain;
    for (int32_t i = 0; i < 2; i++)
        q->mid[i] = e->mid[i];
    for (int32_t i = 0; i < 4; i++)
        q->k[i] = e->k[i];
    for (int32_t i = 0; i < 8; i++)
        q->by_hz[i] = e->by_hz[i];
    for (int32_t i = 0; i < 3; i++)
        for (int32_t l = 0; l < LAYERS; l++)
            q->base[i][l] = e->base[i][l];
    q->scene = e->scene;
    q->trip = 0;
    q->ksnd = e->ksnd;
    wear(e, q);
    look(e, q);
    wear(e, q);
}

static void coming(V2 *e) {
    static const int16_t CA[4] = {0, 0, 10000, 32767};
    Look *q = &e->ahead;
    q->scene = e->scene;
    q->trip = 0;
    q->ksnd = e->ksnd;
    q->pace = e->scene == 1 ? ONE : 0;
    q->calm = CA[e->scene];
    q->kgain = REGION[e->scene].kgain;
    wear(e, q);
    for (int32_t i = 0; i < 4; i++) {
        int32_t t = home_(e, i);
        e->k[i] = i == ENERGY || i == TEXTURE ? push(e, i == ENERGY, t) : t;
    }
    starts(e, 1);
    look(e, q);
    wear(e, q);
}

static int32_t share_(const V2 *e, int32_t part) {
    static const uint8_t FROM[3] = {TRIP, TRIP, 88}, TO[3] = {12, 48, 12};
    return !e->two ? ONE : cl((FROM[part] - e->trip) * ONE / (FROM[part] - TO[part]), 0, ONE);
}

static int32_t own_(const V2 *e, const Look *q, int32_t b, int32_t v) {
    int32_t live = e->lv[b] >> 4;
    return (int32_t)((int64_t)v * cl((q->lv[b] >> 4) * 256 / (live < 16 ? 16 : live), 0, 8192) >> 8);
}

static void apply(V2 *e) {
    static const int8_t OPEN[6] = {0, 2, 16, 6, 8, 0};
    int32_t b = e->k[BRIGHT];

    e->cf[0] =
        &LPC[3 * cl(three(20, 34, 61, ton(e, P_PAD)) + e->breath + tilt(e, P_PAD) * 42 / ONE + (e->open >> 8),
                    0, 79)];
    e->open += (OPEN[e->pad] * 256 - e->open) / 24;
    e->cf[2] = &LPC[3 * cl(three(66, 72, 79, b) + mq(3, e->pace) +
                               (e->hflt[0] >= 0 && e->cutv < b ? (e->cutv - b) * 70 / ONE : 0),
                           0, 79)];
    e->cf[3] = &LPC[3 * cl(three(60, 66, 79, ton(e, P_PLUCK)) +
                               (tilt(e, P_PLUCK) < 0 ? tilt(e, P_PLUCK) * 50 / ONE : 0),
                           0, 79)];
    e->dry[0] = 22000;
    e->dry[2] = 26214;
    e->dry[3] = 32767;
    if (e->two) {
        coming(e);
        for (int32_t i = 0; i < 4; i++)
            e->lv[i] = mixq(e->behind.lv[i], e->ahead.lv[i],
                            share_(e, i == 2                                   ? WHOLE
                                      : !i && e->ahead.lv[0] > e->behind.lv[0] ? HEAVY
                                                                               : LIGHT_));
    } else
        levels(e);
    rooms(e);
    e->wet[0] += mq(e->wet[0], e->hue[H_ROOM] / 3);
    if (e->roomv < 0)
        e->lv[0] = e->lv[0] * 4096 / roomy(e->wet[0]);
    else
        e->lv[0] = e->lv[0] * 4096 / roomy(place_(e));
    e->wet[2] = e->roomv < 0 ? three(24000, 13000, 7000, own_light(e))
                             : e->wet[2] + mq(e->wet[2], e->hue[H_ROOM] * 7 / 10);
}

static const uint8_t FULL[4] = {31, 52, 43, 45}, WITH[4] = {68, 52, 68, 40};
static const uint8_t REACH[4] = {102, 128, 70, 64};

static int32_t within(int32_t go, int32_t room, int32_t full) {
    int32_t most = room * (room / 8) / ((room + 6554) / 8);
    if (most > full)
        most = full;
    int32_t free = most * 2 / 3, more = go - free;
    most -= free;
    return more <= 0 ? go : free + most * more / (most + more);
}

static int32_t lognorm(V2 *e) {
    return exp2q(ran(e, -1086, 1086) + ran(e, -1086, 1086));
}

static void depart(V2 *e, int32_t i) {
    int32_t c = e->sway[i].at,
            up = (1 << 30) / (ONE + 1 + exp2q(cl(mq(c, 12140) - e->sway[i].last * 3796, -10000, 10000))),
            d = rn(e, ONE) < up ? 1 : -1, to = c + d * mq(11796, exp2q(ran(e, 0, 2144)));
    if (to > ONE)
        to = 2 * ONE - to;
    if (to < -ONE)
        to = -2 * ONE - to;
    e->sway[i].from = c;
    e->sway[i].to = to;
    d = to - c;
    e->sway[i].last = d < 0 ? -1 : 1;
    if (d < 0)
        d = -d;
    e->sway[i].pace = (int16_t)cl((25 + d * 51 / ONE) * ran(e, 75, 130) / 100, 8, 200);
    e->sway[i].t = 1;
}

#define WAY (1 << 19)

SELDOM static void wander(V2 *e) {
    if (!e->roam)
        return;
    int32_t by = exp2q((5120 - slow(e->knob[EVOLVE] * 32767 / 100)) / 2) * 2;
    for (int32_t i = 0; i < 8; i++) {
        int32_t t = e->sway[i].t, on = t > 0;
        t += by / e->sway[i].pace;
        if (!on && t > 0)
            depart(e, i);
        else if (t >= WAY) {
            int32_t x = e->sway[i].at = e->sway[i].to;
            if (x < 0)
                x = -x;
            e->sway[i].t = -WAY;
            e->sway[i].pace = (int16_t)cl(mq(lognorm(e), 39 + x * 130 / ONE), 4, 600);
        } else {
            e->sway[i].t = t;
            if (on) {
                t >>= 4;
                int32_t x = mq(mq(t, t), 98304 - 2 * t);
                e->sway[i].at = e->sway[i].from + mq(e->sway[i].to - e->sway[i].from, x);
            }
        }
    }
    for (int32_t i = 0; i < 4; i++)
        if (e->roam >> i & 1) {
            int32_t x = (e->sway[i + 4].at * WITH[i] + e->sway[i].at * (128 - WITH[i])) / 128,
                    full = FULL[i] * REACH[e->scene] / 128 * 32767 / 100, k = e->knob[i] * 32767 / 100,
                    d = x * (full / 8) / 4096;
            e->gone[i] = (int16_t)(d < 0 ? -within(-d, k, full) : within(d, ONE - k, full));
        }
}

void w_knob(V2 *e, uint32_t i, int32_t v) {
    i &= 3;
    if (!e->moved) {
        e->hand |= (uint8_t)(1 << i);
        e->soon = 250;
    }
    e->knob[i] = cl(v, 0, 100);
    e->gone[i] = 0;
    e->sway[i].at = -e->sway[i + 4].at * WITH[i] / (128 - WITH[i]);
    e->sway[i].t = -WAY;
    e->sway[i].pace = 13;
}

static int32_t home_(const V2 *e, int32_t i) {
    int32_t t = cl(e->knob[i] * 32767 / 100 + e->gone[i], 0, ONE);
    return i == BRIGHT ? cl(t + mq(e->arc, cl(t * 3, 0, ONE)), 0, ONE) : t;
}

static void nearer(V2 *e, int32_t i, int32_t n) {
    int32_t t = home_(e, i), mv = i == ENERGY || i == TEXTURE;
    if (e->trip) {
        if (n < 999)
            e->glid[i] = near(e->glid[i], t, n);
        e->k[i] = mv ? push(e, i == ENERGY, e->glid[i]) : e->glid[i];
        return;
    }
    if (mv)
        t = push(e, i == ENERGY, t);
    int32_t d = t - e->k[i];
    if (i == TEXTURE && (d > 500 || d < -500))
        e->stir = 24;
    e->k[i] = d < 140 && d > -140 ? t : near(e->k[i], t, n);
    e->glid[i] = shown(e, i);
}

static void glide(V2 *e) {
    static const int16_t CA[4] = {0, 0, 10000, 32767};
    e->calm +=
        (CA[e->scene] - e->calm) / pace_(e, 24, WHOLE) + (CA[e->scene] > e->calm) - (CA[e->scene] < e->calm);
    int32_t d = (e->scene == 1 ? ONE : 0) - e->pace;
    e->pace = d < 200 && d > -200 ? e->pace + d : e->pace + d / pace_(e, 6, WHOLE);
    for (int32_t i = 0; i < 4; i++)
        nearer(e, i, e->hand >> i & 1 ? 2 : e->trip ? pace_(e, 1, WHOLE) : i == TEXTURE ? 2 : 7);
    if (e->stir)
        e->stir--;
    for (int32_t i = 0; i < 2; i++) {
        int32_t to = (i ? REGION[e->scene].human : REGION[e->scene].swing) * 128, d = to - e->feel[i];
        e->feel[i] = d < 24 && d > -24 ? to : e->feel[i] + d / pace_(e, 12, WHOLE);
    }
    if (e->trip)
        e->trip--;
    if (!e->trip)
        e->two = 0;
    if (e->notes || e->frozen & R_HARMONY)
        return;
    int32_t d_ = leaning(e, e->knob[BRIGHT]) - e->leant;
    if (d_ > 60 || d_ < -60)
        e->turn = 1;
    if (e->scene != 3 && !e->trip && !(e->step & 63)) {
        d_ = lean(e) - e->lent;
        if (d_ > 130 || d_ < -130)
            e->turn = 1;
    }
}

static Hit *play(V2 *e, int32_t s, int32_t bus, int32_t wait, int32_t g, uint32_t rate, int32_t pan) {
    Hit *h = 0;
    for (int32_t i = 0; i < 20; i++)
        if (!e->hit[i].s) {
            h = &e->hit[i];
            break;
        }
    static Hit none;
    if (!h)
        return &none;
    static const uint16_t HZ[12] = {6500, 6500, 6500, 6000, 2200, 2200, 420, 600, 130, 200, 260, 7000};
    g = cl(mq(g, lit(e, (int32_t)((HZ[s] * (rate >> 8)) >> 8))), 0, ONE);
    h->ly = s == S_KICKS ? P_KICK : s == S_KNOCK0 || s == S_KNOCK1 ? P_PERC : P_HATS;
    h->s = (uint8_t)(s + 1);
    h->bus = (uint8_t)bus;
    h->pos = h->frac = 0;
    h->inc = (uint32_t)(((uint64_t)SMP[s].step * rate) >> 16);
    h->wait = wait;
    h->g = h->to = g;
    h->last = 0;
    h->k = 1 << 23;
    h->off = 1 << 30;
    h->pan = pan;
    h->lpk = h->lps = 0;
    h->rel = 0;
    {
        static const uint8_t UP[LAYERS] = {0, 0, 0, 0, 6, 9, 0};
        int32_t ms = rise_(e, h->ly, UP[h->ly]);
        if (ms > 1) {
            h->g = 0;
            h->k = tc(ms);
        }
    }
    return h;
}

static void tone(V2 *e, Bed *v, int32_t m) {
    int32_t q = 0;
    for (int32_t j = 1; j < 6; j++) {
        int32_t a = m - BED_AT[j], b = m - BED_AT[q];
        if ((a < 0 ? -a : a) < (b < 0 ? -b : b))
            q = j;
    }
    uint32_t s = (uint32_t)(((uint64_t)SEMI[cl(m - BED_AT[q] + 15, 0, 30)] * e->tune) >> 16) << 2;
    static const int8_t DT[4] = {-2, 3, 2, -3};
    v->on = 1;
    v->midi = (uint8_t)m;
    v->t = BED[q];
    for (int32_t j = 0; j < 4; j++) {
        v->ph[j] = noise(e);
        v->inc[j] = s + (uint32_t)((int32_t)(s >> 10) * DT[j] * 10 / 17);
    }
}

static int32_t missing(const V2 *e, int32_t n) {
    int32_t w = cl((ONE - e->calm) * 2, 0, ONE), has = 0, d = (n + 120 - e->root) % 12,
            all = NOTES_[e->colour];
    if (lydian(e))
        w = ONE;
    if (!w || e->notes)
        return 0;
    for (int32_t j = 0; j < 14; j++)
        if (e->bed[j].on == 2 && e->bed[j].g >> 8 > 500 && (e->bed[j].midi + 144 - n) % 12 % 10 == 1)
            return mq(90, w);
    for (int32_t j = 0; j < 14; j++)
        if (e->bed[j].on == 1) {
            int32_t m = e->bed[j].midi;
            if (m - n == 1 || n - m == 1)
                return mq(100, w);
            has |= 1 << (m + 120 - e->root) % 12;
        }
    if (lydian(e))
        return has >> d & 1       ? 45
               : d == 7           ? (n < e->tonic + 18 ? -110 : -50)
               : d == 6           ? (n >= e->tonic + 18 && has >> 7 & 1 ? -120 : 90)
               : d == 2 || d == 4 ? -25
                                  : -15;
    int32_t third = all & 0x18, base = !(third & ~has) + (has >> 7 & 1);
    return mq(has >> d & 1               ? 45
              : d == 7                   ? -45
              : third >> d & 1           ? -55
              : TELL[e->colour] >> d & 1 ? 10 - 35 * base
                                         : 0,
              w);
}

static int32_t come(const Bed *v) {
    int32_t x = v->in >> 9;
    return cl(mq(mq(x, x), 98304 - 2 * x), 0, ONE);
}

static void leaves(Bed *v, int32_t blocks, int32_t hold) {
    v->on = 2;
    v->way = -(ALL_IN / cl(blocks, 1, 20000)) - 1;
    v->hold = hold;
}

static void bed(V2 *e) {
    int32_t t = tnow(e), x = act(e, P_PAD), ev = e->k[EVOLVE], want = three(200, 400, 500, x),
            lift = lifted(e), whole = lydian(e), long_ = 100 + e->calm * 70 / ONE,
            atk = three(5000, 3400, 1600, e->k[ENERGY]) * long_ / 100, pa_ = mset(e, P_PAD, M_A),
            pd_ = mset(e, P_PAD, M_D), ps_ = mset(e, P_PAD, M_S), pr_ = mset(e, P_PAD, M_R);
    if (pd_ >= 0 && ps_ < 0)
        ps_ = 40;
    int32_t bars = barred(e), one = bars && !(e->step & 15),
            turn_ = one && !(e->step & (ev > 16384 ? 63 : 127));
    if (bars)
        atk = atk * 22 / 100;
    if (pa_ >= 0)
        atk = 30 * (exp2q(pa_ * 1024 / 12) >> 5) / 1024;
    Bed *cur[7] = {0};
    int32_t p = 0;

    int32_t flow = flows(e) && !e->trip, any = 0, busy = 0, quick = e->haste || e->stir,
            way_ = sec(e->haste  ? atk / 4
                       : e->stir ? atk / 3
                                 : atk);
    if (flow)
        for (int32_t i = 0; i < 14; i++)
            if (e->bed[i].on) {
                any = 1;
                if (e->bed[i].hold > 0 || (e->bed[i].way > 0 && e->bed[i].in < ALL_IN / 2))
                    busy = 1;
            }
    if (flow && !any)
        way_ = way_ * 3 / 4;
    if (!flow)
        want = (want + 50) / 100 * 100;
    if (whole && want < 400)
        want = 400;
    for (int32_t i = 0; i < 14; i++)
        if (e->bed[i].on == 1)
            cur[e->bed[i].lane] = &e->bed[i];
    for (int32_t i = 0; i < 7; i++)
        p += VC[i] * VC[i] * (fade(0, 100, cl(want - i * 100, 0, 100) * 327) >> 7) / 256;
    int32_t r = 100;
    for (int32_t i = 0; i < 12; i++)
        r = (r + p / r) / 2;
    int32_t norm = 1048576 / (r ? r : 1);
    for (int32_t i = 0; i < 7; i++) {
        int32_t on = fade(0, 100, cl(want - i * 100, 0, 100) * 327), again = cur[i] != 0;
        Bed *v = cur[i], *gone = 0;
        if (whole && v && i && t >= v->end) {
            int32_t d = (v->midi + 120 - e->root) % 12;
            if (d == 7 || (d == 6 && v->midi >= e->tonic + 18))
                v->end = t + sec(4000);
        }
        if (flow && v && pr_ < 0 && on < 650) {
            leaves(v, way_, 0);
            v = 0;
        }
        if (flow && v && on >= 650) {
            if (t >= v->end && (!busy || quick)) {
                gone = v;
                v = 0;
            }
        } else if (v && (on < 650 || (!bars    ? t >= v->end
                                      : v->end ? turn_ && t + sec(5000) >= v->end
                                               : one))) {
            v->on = 2;
            v->to = v->way = v->hold = 0;
            v->k = tc(pr_ >= 0 ? 10 * (exp2q(pr_ * 1024 / 12) >> 5) / 1024
                               : (on < 650 ? 3000 : (i ? 5000 : 3000) * long_ / 100) / (bars ? 7 : 3));
            v = 0;
        }
        int32_t g = mq(on, norm) * VC[i] / 100;
        if (v) {
            int32_t hz = (int32_t)(P(e, v->midi) / 178957u);
            if (v->pad != DRIFT)
                g = mq(g, lit(e, hz));
            if (hz > 300)
                g -= mq(mq(g, mq(19000, cl((hz - 300) * 82, 0, ONE))), focus_(e));
            if (v->pad == DRIFT)
                g = mq(g, 9230);
            if (v->want != g) {
                v->want = v->to = g;
                v->k = tc(1000);
            }
            if (ps_ >= 0 && v->to == g && (v->g >> 8) > g - g / 10) {
                v->to = mq(g, ps_ * 327) - 1;
                v->k = tc(20 * (exp2q((pd_ < 0 ? 50 : pd_) * 1024 / 12) >> 5) / 1024);
            }
            continue;
        }
        if (on < 1640 || (flow && any && busy && !quick))
            continue;
        int32_t m = e->tonic;
        if (i) {
            int32_t best = 1 << 30, from = place(e, i, 0) + lift, up = place(e, i, 1) + lift;
            for (int32_t n = from; n <= up + (whole && i == 2 ? 6 : 0); n++) {
                if (!inpool(e, n) || (n > up && (n + 126 - e->root) % 12))
                    continue;
                int32_t c = rn(e, 12) + (n == e->lastm[i] ? mixq(flow ? -4 : -40, 20, fade(5, 40, ev)) : 0) +
                            (i == 1 && x < 9830 && (n + 120 - e->tonic) % 12 != 7 ? flow ? 8 : 40 : 0);
                if (flow)
                    for (int32_t j = 0; j < 14; j++)
                        if (e->bed[j].on == 2 && (e->bed[j].midi - n == 1 || n - e->bed[j].midi == 1))
                            c += 60;
                for (int32_t j = 0; j < 14; j++)
                    if (e->bed[j].on == 1 && &e->bed[j] != gone) {
                        int32_t d = e->bed[j].midi - n;
                        if (d < 3 && d > -3)
                            c += 80;
                        else if (n < 52 && d < 5 && d > -5)
                            c += 30;
                    }
                if (i == 2 && !e->notes && TELL[e->colour] >> (n + 120 - e->root) % 12 & 1)
                    c -= 30;
                c += missing(e, n);
                if (e->fresh == n % 12 + 1)
                    c -= 70;
                if (c < best) {
                    best = c;
                    m = n;
                }
            }
            for (int32_t n = from; best == 1 << 30 && n < from + 12; n++)
                if (inpool(e, n)) {
                    m = n;
                    best = 0;
                }
            if (e->fresh == m % 12 + 1)
                e->fresh = 0;
        }
        if (gone && m == gone->midi && gone->pad == e->pad) {
            gone->end = t + sec(ran(e, 10000, 16000) * (120 - x * 50 / ONE) / 100 * long_ / 100);
            continue;
        }
        for (int32_t j = 0; j < 14; j++)
            if (!e->bed[j].on) {
                v = &e->bed[j];
                break;
            }
        if (!v)
            continue;
        v->lane = (uint8_t)i;
        tone(e, v, m);
        static const int16_t PG[6] = {0, 32767, 9230, 32767, 32767, 32767};
        v->pad = (uint8_t)still(e, e->was[0], e->pad);
        g = mq(g, PG[v->pad]);
        v->in = ALL_IN;
        v->way = v->hold = 0;
        v->g = v->last = 0;
        v->want = v->to = g;
        v->k = tc((again ? atk * 6 / 10 : e->stir && pa_ < 0 ? atk / 3 : atk) * 10 / 25);
        v->pan = i > 1 ? (i & 1 ? 350 : -350) : 0;
        v->end = t + sec(ran(e, 10000, 16000) * (120 - x * 50 / ONE) / 100 * long_ / 100);
        e->lastm[i] = (uint8_t)m;
        if (flow && pa_ < 0) {
            v->g = g << 8;
            v->in = 0;
            v->way = ALL_IN / cl(way_, 1, 20000) + 1;
            if (any)
                busy = 1;
        }
        if (gone && pr_ < 0)
            leaves(gone, way_, pa_ < 0 ? way_ / 2 : 0);
        else if (gone) {
            gone->on = 2;
            gone->to = gone->way = gone->hold = 0;
            gone->k = tc(10 * (exp2q(pr_ * 1024 / 12) >> 5) / 1024);
        }
    }
    if (flows(e))
        e->breath = three(7, 3, 0, e->k[ENERGY]) * sine(e->air) / 32767;
    else if (!(e->step & 7)) {
        int32_t w = three(14000, 10000, 8000, e->k[ENERGY]);
        e->breath =
            three(7, 3, 0, e->k[ENERGY]) * sine((uint32_t)t * (0xFFFFFFFFu / (uint32_t)sec(w))) / 32767;
    }
}

static int32_t echolen(int32_t bpm) {
    int32_t q = 1440000 / bpm, el = q * 3 / 4;
    if (el > 9600)
        el = q / 2;
    if (el > 9600)
        el = q * 3 / 8;
    return el > 9600 ? q / 4 : el;
}

static void grains(V2 *e) {
    int32_t n = 2 + (rn(e, 32767) < 16384 ? 1 : 0);
    while (n--) {
        Bed *b = 0;
        for (int32_t i = 0, q = rn(e, 14); i < 14; i++)
            if (e->bed[(q + i) % 14].on && (e->bed[(q + i) % 14].on == 1 || e->bed[(q + i) % 14].way < 0) &&
                e->bed[(q + i) % 14].lane && (!e->trip || e->bed[(q + i) % 14].pad == CLOUD)) {
                b = &e->bed[(q + i) % 14];
                break;
            }
        if (!b)
            return;
        for (int32_t j = 0; j < 14; j++)
            if (!e->gr[j].on) {
                Grain *g = &e->gr[j];
                Bed x;
                int32_t m = b->midi;
                if (m < 60 && rn(e, 3))
                    m += 12;
                tone(e, &x, m);
                g->t = x.t;
                g->ph = x.ph[0];
                g->inc = x.inc[rn(e, 4)];
                g->w = 0;
                g->winc = 0xFFFFFFFFu / (uint32_t)(24 * ran(e, 110, 420));
                g->g = ran(e, 4000, 12000);
                if (b->in < ALL_IN)
                    g->g = mq(g->g, come(b));
                g->pan = ran(e, -900, 900);
                g->on = 1;
                break;
            }
    }
}

typedef struct {
    uint8_t s, hits, len, rot;
    uint32_t rate;
    int16_t g, pan;
} Lane;

static const Lane LN4[4][7] = {{{S_SHAKER0, 4, 16, 2, 65000, 5200, 0},
                                {S_KNOCK0, 3, 16, 5, 60000, 3000, -350},
                                {S_SHAKER1, 7, 16, 1, 60000, 3000, 300},
                                {S_SNAP0, 2, 16, 4, 65000, 3300, 0},
                                {S_KNOCK1, 5, 14, 3, 78000, 2600, 450},
                                {S_OPEN0, 3, 12, 2, 62000, 1900, -200},
                                {S_KNOCK0, 7, 18, 1, 96000, 2000, -550}},
                               {{S_SNAP1, 2, 16, 4, 62000, 4200, 0},
                                {S_SHAKER2, 5, 16, 2, 62000, 4000, 250},
                                {S_KNOCK1, 3, 14, 6, 52000, 3300, -400},
                                {S_OPEN0, 2, 16, 6, 60000, 2200, 0},
                                {S_SHAKER0, 9, 16, 1, 65000, 2300, -250},
                                {S_KNOCK0, 5, 12, 1, 74000, 2400, 450},
                                {S_SNAP0, 3, 20, 7, 90000, 1700, -500}},
                               {{S_OPEN0, 4, 16, 2, 58000, 2600, 0},
                                {S_KNOCK1, 2, 16, 4, 50000, 4200, 200},
                                {S_SHAKER1, 6, 16, 3, 60000, 3000, -300},
                                {S_KNOCK0, 3, 10, 4, 66000, 3000, 420},
                                {S_SNAP1, 3, 24, 9, 80000, 2300, -450},
                                {S_SHAKER2, 7, 12, 1, 65000, 2100, 350},
                                {S_KNOCK1, 5, 18, 2, 100000, 1900, -550}},
                               {{S_KNOCK0, 5, 16, 2, 46000, 7000, -400},
                                {S_KICKS, 5, 16, 3, 142000, 5200, 260},
                                {S_KNOCK1, 3, 12, 5, 60000, 5200, 420},
                                {S_KICKS, 3, 14, 7, 172000, 4200, -260},
                                {S_SHAKER1, 4, 16, 2, 52000, 2600, 100},
                                {S_KNOCK0, 7, 18, 1, 78000, 3600, 550},
                                {S_KNOCK1, 5, 20, 4, 104000, 2900, -600}}};

static int32_t swing(const V2 *e) {
    return e->hswing >= 0 ? e->hswing : (e->feel[0] + 64) / 128;
}

static int32_t human(const V2 *e) {
    return e->hhuman >= 0 ? e->hhuman : (e->feel[1] + 64) / 128;
}

static int32_t vary(V2 *e, int32_t a, int32_t b) {
    int32_t h = human(e);
    if (h == 50)
        return ran(e, a, b);
    int32_t mid = (a + b) / 2, w = (b - a) * (h < 50 ? h : 50 + (h - 50) * 7 / 5) / 100;
    return ran(e, mid - w > 8 ? mid - w : 8, mid + w);
}

static int32_t stray(V2 *e, int32_t n) {
    int32_t h = human(e);
    n = h < 50 ? 1 + (n - 1) * h / 50 : n + (h - 50) * 16 / 50;
    return n > 1 ? rn(e, n) : 0;
}

static int32_t lane(int32_t many, int32_t i, int32_t early) {
    return many <= 0 ? 0 : cl(many - i * 200 / 3 + early, 0, 300 + early) * 32767 / (300 + early);
}

static int32_t often(const V2 *e, int32_t x, int32_t a, int32_t b, int32_t c, int32_t d) {
    int32_t r = (int32_t)((e->step / 128 + 1) * 2654435761u >> 17);
    return x > c && r < fade(0, 100, cl((x - c) * 100 / (d - c), 0, 100) * 327)   ? 0
           : x > a && r < fade(0, 100, cl((x - a) * 100 / (b - a), 0, 100) * 327) ? 1
                                                                                  : 2;
}

static int32_t turned(int32_t q) {
    int32_t r = 0;
    for (int32_t i = 0; i < 5; i++)
        r |= (q >> i & 1) << (4 - i);
    return r;
}

static int32_t grown(int32_t q, int32_t hits, int32_t len, int32_t x, int32_t in) {
    int32_t own = q * hits % len < hits, at = own ? 0 : hits, me = turned(own ? q * hits / len : q),
            n = cl(mq(hits * 256, mq(in, ONE + cl(x - 13107, 0, ONE) * 3 / 4)), 0, len * 192);
    if (n < at * 256 + 128)
        return 0;
    for (int32_t i = 0; i < len; i++)
        if ((i * hits % len < hits) == own && turned(own ? i * hits / len : i) < me)
            at++;
    return n >= at * 256 + 128;
}

static int32_t cost(int32_t st, int32_t tone_) {
    static const uint8_t TN[5] = {0, 8, 12, 25, 25};
    st &= 15;
    return (!st ? 0 : !(st & 7) ? 20 : !(st & 3) ? 35 : !(st & 1) ? 55 : 75) + TN[tone_];
}

static int32_t joined(int32_t rank, int32_t n, int32_t x, int32_t a, int32_t b) {
    return x * 100 / ONE >= a + (b - a) * rank / n;
}

static uint32_t lot(uint32_t a) {
    a = (a + 9173u) * 2654435761u;
    a = (a ^ a >> 15) * 0x45d9f3bu;
    return a ^ a >> 16;
}

#include "tones.h"

static int32_t loose(int32_t id, int32_t s, int32_t x) {
    return (int32_t)(lot((uint32_t)(s >> 4) * 64u + (uint32_t)id) % 100) < mq(mq(x, x), 98);
}

static int32_t moves(int32_t id, int32_t s, int32_t x, int32_t free_, int32_t beat_) {
    int32_t u = s & 3;
    if (!u)
        return 0;
    uint32_t h =
        lot((uint32_t)(free_ ? 1 + (s >> 7) : 0) * 65536u + (uint32_t)id * 1024u + (uint32_t)(s & 15));
    int32_t r = (int32_t)(h % 100),
            go = u == 2 ? three(45, 24, beat_ ? 16 : 0, x) : three(92, 52, beat_ ? 40 : 4, x);
    if (r >= go)
        return 0;
    if (u == 2)
        return h >> 12 & 1 ? 2 : -2;
    return (h >> 12) % 10 < 6 ? (u == 1 ? -1 : 1) : (u == 1 ? 1 : -1);
}

static int32_t placed(V2 *e, int32_t id, int32_t p, int32_t q, int32_t hits, int32_t len, int32_t x,
                      int32_t in) {
    if (p != P_PERC)
        return grown(q, hits, len, x, in);
    int32_t now = (int32_t)e->step;
    for (int32_t d = -2; d <= 2; d++) {
        int32_t s = now + d;
        if (s < 0)
            continue;
        int32_t f = loose(id, s, x);
        if (moves(id, s, x, f, e->calm < 20000) != -d)
            continue;
        int32_t at = q + d - (f ? 0 : s & ~15);
        at = (at % len + len) % len;
        if (grown(at, hits, len, x, in))
            return 1;
    }
    return 0;
}

static int32_t onbeat(const V2 *e, int32_t v, int32_t x) {
    static const int8_t BY[4] = {38, -22, 4, -22};
    return v * (100 + mq(BY[e->step & 3], 9000 + mq(23000, x))) / 100;
}

static int32_t struck(V2 *e, int32_t p, int32_t x) {
    if (p != P_PERC)
        return onbeat(e, vary(e, 68, 104), x);
    int32_t w = 6 + mq(mq(x, x), 60), mid = 87 - w * w / 520;
    return onbeat(e, vary(e, mid - w, mid + w), x);
}

static void snare(V2 *e, int32_t much, const Look *q_) {
    int32_t dv = hard(e, P_SNARE), cosy = cl(e->calm * 13 / 4, 0, ONE) - cl((e->calm - 11000) * 3, 0, ONE),
            g = lev(e, P_SNARE, eased(e, mq(11000, mq(e->pace, fade(3, 38, dv))) + mq(1900, cosy))),
            x = act(e, P_SNARE), st = (int32_t)(e->step & 15), c = e->ctl[P_SNARE][F_SOUND], v = 0;
    if (g < 200 || !joined((st & 15) == 12, 2, held_(e, P_SNARE), 4, 80))
        return;
    if (c < 0)
        c = cosy > e->pace ? 1 : e->snare == SNARE;
    if (c > 1)
        c = 1;
    if ((st & 7) == 4)
        v = 21000;
    else if (((st == 7 && e->pat & 1) || (st == 15 && e->pat & 2) || (st == 10 && e->pat == 3)))
        v = rn(e, 100) < fade(30, 100, x) * 100 / ONE ? 5500 : 0;
    if (!v)
        return;
    v = mq(v, g);
    if (much < ONE)
        v = mq(v, much);
    if (q_)
        v = own_(e, q_, 2, v);
    if (e->ctl[P_SNARE][F_LEVEL] < 0)
        v = mq(v, ONE - mq(cosy, 26200));
    {
        int32_t s_ = mq(80, cosy), q = mq(gentle(e, P_SNARE) * 4 / 5, e->pace);
        hitsnare(e, v, c, s_ > q ? s_ : q);
    }
}

static int32_t among_(uint32_t may, uint32_t seed, int32_t n, int32_t st, const uint8_t *cost_) {
    int32_t me = 0, at = 0;
    if (!(may >> st & 1))
        return 0;
    for (int32_t i = 0; i < 16; i++) {
        int32_t j = (st + i) & 15;
        if (!(may >> j & 1))
            continue;
        int32_t w = (cost_[j] + (int32_t)(lot(seed * 16u + (uint32_t)j) % 40)) * 16 + j;
        if (!i)
            me = w;
        else
            at += w < me;
    }
    return at < n;
}

static int32_t due(int32_t *debt, int32_t part) {
    *debt += part;
    if (*debt < ONE)
        return 0;
    *debt -= ONE;
    return 1;
}

#define M_RUN                                                       \
    {{50, 30, 0, 60, 45, 30, 0, 70, 50, 30, 0, 60, 45, 40, 0, 75},  \
     {40, 60, 0, 35, 40, 60, 0, 70, 40, 60, 0, 35, 40, 60, 25, 80}, \
     {60, 0, 0, 70, 0, 60, 0, 40, 60, 0, 0, 70, 0, 60, 0, 80},      \
     {45, 45, 0, 45, 75, 45, 0, 45, 45, 45, 0, 45, 75, 45, 0, 60}}
#define M_HATS {9, 14, 20, 28, 34}
static void planned(V2 *e);

static void topping(V2 *e, int32_t h, int32_t g, int32_t dk) {
    int32_t to = e->ctl[P_HATS][F_SOUND] >= 0 ? NONE : e->top.to, st = (int32_t)(e->step & 15), is;
    e->top.in = cl(e->top.in + (to == e->top.is ? 1500 : -1500), 0, ONE);
    if (!e->top.in) {
        e->top.is = (uint8_t)to;
        e->top.way = lot((uint32_t)rn(e, 32767));
    }
    is = e->top.is;
    if (is == NONE || !(e->ring >> st & 1))
        return;
    uint32_t w = e->top.way,
             r = lot(w + (uint32_t)st + (loose(40, (int32_t)e->step, h) ? e->step & ~15u : 0));
    static const uint16_t G[4] = {1700, 5200, 3300, 2000};
    int32_t v = mq(mq(mq(G[is - 1], g), e->top.in), ONE - mq((int32_t)(r >> 17), h) * 3 / 4) * 2,
            a = (int32_t)(w >> 8 & 63);
    if (v < 60)
        return;
    if (is == RIDE || is == GONG) {
        a = a * 5 / 8 + (is == RIDE ? 125 : 65);
        hitride(e, v, (uint32_t)a, (uint32_t)(a + (int32_t)(w >> 16 & 31) - 16),
                is == RIDE ? 60 + (int32_t)(w >> 24 & 127) : 50 + (int32_t)(w >> 24 & 63));
    } else
        play(e, is == SHAKE ? S_SHAKER2 : S_OPEN0, 2, stray(e, 2), v, 54000 + (uint32_t)a * 300,
             w >> 16 & 1 ? 260 : -260)
            ->lpk = dk;
}

static void techno(V2 *e, int32_t much, const Look *q_) {
    int32_t st = (int32_t)(e->step & 15), h = drive(e, P_HATS),
            gh = lev(e, P_HATS, mq(16384, gain(e, P_HATS))), snd = e->ctl[P_HATS][F_SOUND], late = 0,
            dk = cl(13000 + ton(e, P_HATS) * 9 / 10, 0, ONE), v;
    planned(e);
    h = mq(e->pace, e->planned);
    if (much < ONE)
        gh = mq(gh, much);
    if (q_)
        gh = own_(e, q_, 2, gh);
    gh = mq(gh, ONE - mq(fade(50, 100, ton(e, P_HATS)), 8000));
    {
        static const uint8_t OFF[4] = {2, 0, 3, 1};
        if ((st & 3) == 2 && h > 400 && joined(OFF[st >> 2], 4, h, 4, 36) &&
            (v = mq(snd == 0 ? 9500 : 6300, gh) * 2) > 60)
            play(e,
                 snd == 0   ? S_HATC
                 : snd == 2 ? S_SHAKER1
                            : S_OPEN0,
                 2, stray(e, 1), v, 61000 + (uint32_t)rn(e, 1500), 0)
                ->lpk = dk;
        topping(e, h, gh, dk);
        static const uint8_t A[4][16] = M_RUN;
        if (e->run >> st & 1 && (v = mq(3700 * A[e->pat][st] / 100, gh) * vary(e, 85, 100) / 50) > 60) {
            late = stray(e, 1);
            play(e, snd == 2 ? S_SHAKER0 : S_HATC, 2, late, v, 60000 + (uint32_t)rn(e, 2000), 180)->lpk = dk;
            if (due(&e->debt[0], e->twin * ONE / 12))
                play(e, snd == 2 ? S_SHAKER0 : S_HATC, 2, late + 47, v * ran(e, 45, 75) / 100,
                     63000 + (uint32_t)rn(e, 4000), -220)
                    ->lpk = dk;
        }
    }
}

static void kickmix(V2 *e) {
    for (int32_t s = 0; s < KICK_N; s++) {
        int32_t to = s == e->ksnd ? ONE : 0;
        e->kw[s] = e->kw[s] + (to - e->kw[s]) / pace_(e, 1, HEAVY);
    }
}

static int32_t kickloud(V2 *e) {
    int32_t en = pow_(e, P_KICK);
    return lev(e, P_KICK, eased(e, mq(mq(fade(0, 15, en), three(70, 98, 170, en) * 234), e->kgain)));
}

static void kicks(V2 *e, int32_t much, const Look *q_) {
    static const uint16_t W[4] = {0x4080, 0x8400, 0x0440, 0xC008};
    int32_t en = pow_(e, P_KICK), loud = kickloud(e);
    if (q_)
        loud = (int32_t)((int64_t)own_(e, q_, 2, loud) * much >> 15);
    if (loud < 200)
        return;
    int32_t st = (int32_t)(e->step & 15),
            k = !(st & 7)   ? ONE
                : !(st & 3) ? (e->calm > 20000 ? fade(15, 48, en) : fade(0, 60, en))
                            : 0,
            dv = hard(e, P_KICK), soft_ = 0;
    if (e->pace)
        k = mixq(k, !(st & 3) ? 32000 : 0, e->pace);
    if (e->ctl[P_KICK][F_ACT] >= 0 && !joined(st & 3 ? 3 : turned(st) >> 1, 4, held_(e, P_KICK), 2, 90))
        k = 0;
    int32_t a = raw(e, P_KICK), g = st & 1 ? 6500 : 9500, two_ = (int32_t)(e->step >> 4 & 1);
    static const uint8_t KC[16] = {0, 60, 24, 14, 0, 50, 14, 8, 0, 60, 10, 14, 0, 50, 10, 4};
    uint8_t c_[16];
    for (int32_t i = 0; i < 16; i++)
        c_[i] = (uint8_t)(KC[i] + (W[e->pat] >> i & 1 ? 0 : 24));
    if (k < g && among_(0xEEEE, e->pat + 50u,
                        ((focus_(e) > 16384 ? 7 * fade(40, 100, a) : 5 * fade(30, 100, a)) / ONE + two_) / 2,
                        st, c_)) {
        k = g * vary(e, 70, 100) / 100;
        soft_ = 1;
    }
    k = mq(k, ONE);
    if (k < 1300)
        return;
    int32_t own = e->ctl[P_KICK][F_SOUND];
    for (int32_t s = 0; s < KICK_N; s++) {
        int32_t x = own >= 0 ? (s == own) * ONE
                    : q_     ? (s == e->ksnd) * ONE
                             : e->kw[s],
                q = mq(k, ONE - mq(ONE - x, ONE - x));
        if (q < 300)
            continue;
        if (s < SOFT) {
            hitkick(e, s, same_(e, mq(mq(q, 11500 + mq(1600, dv)), loud), SAME_KICK[s], P_KICK));
            continue;
        }
        int32_t big = own < 0 ? q : mixq(q, q * 11 / 5, e->pace), d = ton(e, P_KICK) - 16384;
        uint32_t r = s == SOFT ? 74000 : e->calm > 20000 ? 60000 : 69000;
        if (s == ROUND && e->calm <= 20000)
            big = big * 7 / 8;
        r += (uint32_t)((int32_t)(r >> 8) * (d / 128) / 5);
        big = same_(e, big, SAME_KICK[s], P_KICK);
        {
            int32_t up = (int32_t)(r / 100) * KICK_LIGHT;
            up = mixq(up, 100000 + (100000 >> 8) * (d / 128) / 5 - (int32_t)r, focus_(e));
            r += (uint32_t)mq(cl(up, 0, 90000), cl((16384 - firm(e, P_KICK)) * 2, 0, ONE));
        }
        {
            Hit *o = play(e, S_KICKS, 2, 0, mq(mq(big, 13762 - mq(1800, dv)), loud), r, 0);
            int32_t g_ = grip(e), s_ = of_(e, KICK_SHORT);
            if (s_ > g_)
                g_ = s_;
            if (g_ > 300) {
                o->off = three(260, 120, 75, g_);
                o->rel = (uint8_t)three(240, 110, 60, g_);
            }
            {
                int32_t ms = rise_(e, P_KICK, KICK_UP), f = firm(e, P_KICK);
                if (ms > 1) {
                    o->g = 0;
                    o->k = tc(ms);
                }
                if (f < 16384)
                    o->lpk = 4500 + f * 5 / 3;
                o->to =
                    cl(mq(o->to, ONE + mq(16000 + of_(e, KICK_BACK), cl((16384 - f) * 2, 0, ONE))), 0, ONE);
                if (ms <= 1)
                    o->g = o->to;
            }
        }
    }
    e->beatp = mq(k, loud);
    if (soft_)
        return;
    e->duck_to = ONE - mq(mq(k, three(2000, 9000, 20000, en) + mq(6000, dv)), cl(loud * 2, 0, ONE));
    e->duck_hold = 52;
}

static const BN BP[4][4][15] = {
    {{{0, 0, 60, 100, 0}, {10, 0, 30, 70, 0}, {14, 4, 18, 60, 0}, {16, 0, 60, 95, 1}, {27, 1, 40, 65, 1}},
     {{0, 0, 30, 100, 0}, {6, 0, 70, 80, 0}, {16, 0, 30, 95, 0}, {22, 3, 50, 75, 1}, {28, 0, 30, 60, 1}},
     {{2, 0, 110, 95, 0}, {18, 0, 60, 90, 0}, {26, 4, 50, 75, 1}},
     {{0, 0, 100, 100, 0}, {11, 1, 40, 65, 1}, {16, 0, 40, 95, 0}, {21, 0, 20, 60, 0}, {24, 3, 70, 75, 1}}},
    {{{2, 0, 9, 95, 0},
      {3, 0, 8, 65, 0},
      {6, 0, 9, 90, 0},
      {7, 0, 8, 60, 0},
      {10, 0, 9, 95, 0},
      {11, 0, 8, 65, 0},
      {14, 2, 9, 75, 0},
      {18, 0, 9, 95, 0},
      {19, 0, 8, 65, 0},
      {22, 0, 9, 90, 0},
      {23, 1, 8, 60, 0},
      {26, 0, 9, 95, 0},
      {30, 4, 9, 80, 0},
      {31, 0, 8, 60, 0}},
     {{2, 0, 16, 95, 0},
      {6, 0, 16, 90, 0},
      {9, 0, 8, 60, 0},
      {10, 0, 16, 90, 0},
      {14, 0, 16, 90, 0},
      {18, 0, 16, 95, 0},
      {22, 0, 16, 90, 0},
      {25, 2, 8, 65, 0},
      {26, 0, 16, 90, 0},
      {30, 3, 16, 80, 0}},
     {{1, 0, 8, 60, 0},
      {2, 0, 9, 95, 0},
      {3, 0, 8, 70, 0},
      {5, 0, 8, 60, 0},
      {6, 0, 9, 95, 0},
      {7, 2, 8, 65, 0},
      {10, 0, 9, 95, 0},
      {13, 0, 8, 65, 0},
      {14, 0, 9, 90, 0},
      {18, 0, 9, 95, 0},
      {19, 0, 8, 70, 0},
      {22, 0, 9, 95, 0},
      {26, 4, 9, 90, 0},
      {29, 4, 8, 65, 0},
      {30, 0, 9, 85, 0}},
     {{3, 0, 14, 95, 0},
      {6, 0, 14, 90, 0},
      {11, 0, 14, 90, 0},
      {14, 1, 14, 80, 0},
      {19, 0, 14, 95, 0},
      {22, 0, 14, 90, 0},
      {27, 0, 8, 80, 0},
      {28, 2, 8, 60, 0},
      {30, 0, 14, 85, 0}}},
    {{{0, 0, 55, 100, 0},
      {6, 0, 35, 80, 0},
      {10, 1, 40, 80, 0},
      {16, 0, 55, 95, 0},
      {22, 3, 30, 75, 0},
      {26, 0, 50, 85, 0}},
     {{0, 0, 28, 100, 0},
      {3, 0, 45, 75, 0},
      {8, 1, 55, 85, 0},
      {14, 4, 18, 65, 1},
      {16, 0, 28, 95, 0},
      {19, 0, 45, 75, 0},
      {24, 2, 35, 70, 0},
      {28, 1, 35, 70, 1}},
     {{0, 0, 65, 100, 0},
      {7, 0, 25, 75, 0},
      {10, 0, 55, 85, 0},
      {16, 0, 65, 95, 0},
      {23, 4, 25, 75, 0},
      {26, 4, 40, 80, 0},
      {30, 0, 18, 60, 1}},
     {{0, 0, 28, 100, 0},
      {3, 1, 28, 75, 0},
      {6, 0, 55, 85, 0},
      {12, 3, 35, 70, 0},
      {16, 0, 28, 95, 0},
      {19, 1, 28, 75, 0},
      {22, 0, 80, 85, 0}}},
    {{{0, 0, 230, 100, 0}, {24, 4, 78, 85, 1}},
     {{0, 0, 118, 100, 0}, {12, 3, 38, 80, 1}, {16, 0, 158, 95, 1}},
     {{2, 0, 138, 100, 0}, {18, 1, 58, 80, 1}, {24, 0, 78, 90, 1}},
     {{0, 0, 158, 100, 0}, {16, 4, 98, 90, 1}, {26, 0, 58, 85, 1}}}};

enum { Z_ACC, Z_BASS, Z_HATS, Z_PERC };

typedef struct {
    uint8_t at[4], own, again, still, wild, first, bars;
} Way;

static const Way HABIT[3][4] = {{{{8, 62, 24, 46}, 40, 30, 0, 100, 0, 0},
                                 {{0, 200, 150, 200}, 24, 1, 0, 0, 0, 0},
                                 {{0, 110, 24, 110}, 24, 1, 0, 30, 0, 0},
                                 {{60, 90, 0, 110}, 20, 1, 0, 20, 2, 0}},
                                {{{8, 62, 24, 46}, 40, 30, 0, 100, 0, 0},
                                 {{26, 60, 0, 36}, 44, 5, 0, 100, 0, 0},
                                 {{40, 58, 0, 40}, 30, 9, 0, 100, 2, 0},
                                 {{22, 60, 0, 26}, 40, 1, 0, 25, 0, 0}},
                                {{{8, 62, 24, 46}, 40, 30, 0, 100, 0, 0},
                                 {{8, 62, 24, 46}, 64, 9, 0, 100, 0, 0},
                                 {{8, 62, 24, 46}, 64, 9, 0, 100, 0, 0},
                                 {{16, 44, 6, 30}, 64, 9, 60, 100, 0, 1}}};
static const int16_t MANY[3][3][3] = {{{36, 44, -16}, {4, 310, -95}, {48, 80, 0}},
                                      {{14, 50, 80}, {136, 40, 60}, {12, 110, 54}},
                                      {{0, 0, 0}, {16, 230, -66}, {36, 100, 24}}};

static int32_t many_(int32_t sc, int32_t z, int32_t x) {
    const int16_t *m = MANY[sc][z - 1];
    return m[0] + mq(m[1], x) + mq(m[2], mq(x, x));
}

static int32_t first_(const V2 *e, int32_t z, int32_t sc) {
    int32_t r = e->say[z][0], at = HABIT[sc][z].first;
    return z == Z_ACC           ? (r & 7) * 2
           : z == Z_BASS        ? (at ? (r & 1) * 4 + at : 0)
           : z == Z_PERC && !at ? (r & 1) * 8 + 4
                                : (r & 3) * 4 + at;
}

static int32_t worth(const V2 *e, int32_t z, int32_t s, int32_t x, uint32_t turn_, int32_t sc) {
    static const uint8_t FAR[4] = {3, 1, 0, 0};
    const uint16_t *me = e->say[z];
    const Way *y = &HABIT[sc][z];
    int32_t d = (s - first_(e, z, sc)) & 31, i = d & 15;
    if (!d)
        return 0;
    if (!i && z)
        return 4;
    uint32_t h = lot(me[i >> 2] * 32u + (uint32_t)i), k = lot(h + (uint32_t)d + turn_ * 64u);
    int32_t w = 6 + (s & 1 ? y->at[s & 3] * mixq(180, 45, x) / 100 : y->at[s & 3]) + i * FAR[z] +
                (int32_t)(h % 64u) * y->own / 64 +
                (d > 15 ? y->again + (y->again > 1 ? (int32_t)(h >> 8 & 15) : 0) : 0) +
                (int32_t)(k % 70u) * mixq(y->still, y->wild, mq(x, x)) / 100;
    if (!z || (z == Z_PERC && sc == 1)) {
        int32_t b = 56 - worth(e, Z_BASS, s, x, 0, sc);
        if (b > 0)
            w += b / 2;
    }
    return w;
}

typedef struct {
    int32_t sc, was, over, x, tone, gap, weak;
    uint32_t h, on;
} Say;

static int32_t asked(const V2 *e, int32_t l, int32_t of) {
    return e->ctl[l][F_ACT] >= 0 ? raw(e, l) : cl(raw(e, l) - wild(e, l, ACT) * of / 3, 0, ONE);
}

SELDOM static void hatplan(V2 *e, int32_t h, int32_t ring_) {
    static const uint8_t N[5] = M_HATS, OFF[4] = {2, 0, 3, 1};
    int32_t s0 = (int32_t)(e->step & ~15u), n = (smooth(N, 5, h) * 100 + ONE / 2) / ONE,
            m = many_(1, Z_HATS, h), got = 0, w[32];
    uint32_t turn_ = e->step >> 5;
    e->run = e->ring = 0;
    if (e->ctl[P_HATS][F_ACT] >= 0) {
        n = mq(n * 256, held_(e, P_HATS)) / 256;
        m = mq(m, held_(e, P_HATS));
    }
    for (int32_t i = 0; i < 4; i++)
        if (h > 400 && joined(OFF[i], 4, h, 4, 36)) {
            n--;
            got |= 1 << (i * 4 + 2);
        }
    m = (m - turned((int32_t)(turn_ & 7)) / 4 + 7) >> 3;
    for (int32_t i = 0; i < 32; i++)
        w[i] = worth(e, Z_HATS, i, h, turn_, 1) * 32 + i;
    for (int32_t i = 0; i < 16; i++) {
        int32_t me = w[(s0 & 16) + i], at = 0;
        for (int32_t j = 0; j < 32; j++)
            at += w[j] < me;
        if (at < m) {
            n--;
            got |= 1 << i;
        }
    }
    uint32_t way = e->top.way;
    if (ring_)
        for (int32_t i = 0; i < 16; i++) {
            uint32_t q = lot(way + (uint32_t)i + (loose(40, (int32_t)e->step, h) ? e->step & ~15u : 0));
            if ((int32_t)(q % 100) < mq(i & 1   ? mq(25, fade(70, 100, h))
                                        : i & 2 ? 85
                                                : 45,
                                        fade(48, 95, h)) &&
                n > 0) {
                e->ring |= (uint16_t)(1 << i);
                n--;
            }
        }
    static const uint8_t A[4][16] = M_RUN;
    uint8_t c[16];
    uint32_t may = 0;
    for (int32_t i = 0; i < 16; i++) {
        if (A[e->pat][i])
            may |= 1u << i;
        c[i] = (uint8_t)(80 - A[e->pat][i]);
    }
    static const uint8_t D[5] = {8, 10, 12, 14, 16};
    int32_t full = got | e->ring, room = (smooth(D, 5, h) * 100 + ONE / 2) / ONE;
    for (int32_t i = 0; i < 16; i++)
        room -= full >> i & 1;
    room = cl(room, 0, cl(n, 0, 16));
    for (int32_t i = 0; i < 16; i++)
        if (among_(may & (uint32_t)~full, e->pat + 9u, room, i, c) ||
            among_(may & (uint32_t)full, e->pat + 9u, n - room, i, c))
            e->run |= (uint16_t)(1 << i);
    e->twin = (uint8_t)cl(n - 12, 0, 12);
}

static void planned(V2 *e) {
    int32_t x = asked(e, P_HATS, 3), d = x - e->planned;
    if (e->step & 15 && d < 400 && d > -400)
        return;
    e->planned = x;
    hatplan(e, x, e->top.in > 0 && e->top.is != NONE && e->ctl[P_HATS][F_SOUND] < 0);
}

SELDOM static int32_t shared(int32_t st, int32_t many, const int32_t *w, int32_t x) {
    int32_t bar = st & 16, n = (many + (bar ? 0 : 1)) / 2, near_ = 70 - mq(70, fade(35, 80, x)), got = 0;
    if (n > 16)
        n = 16;
    for (; n > 0; n--) {
        int32_t best = 1 << 30, m = 0;
        for (int32_t i = 0; i < 16; i++) {
            if (got >> i & 1)
                continue;
            int32_t c = w[bar + i] + ((got << 1 | got >> 1) >> i & 1 ? near_ * 32 : 0);
            if (c < best) {
                best = c;
                m = i;
            }
        }
        if (m == (st & 15))
            return 1;
        got |= 1 << m;
    }
    return 0;
}

static int32_t count_(const V2 *e, int32_t z, int32_t l, int32_t many) {
    uint32_t turn_ = e->step >> 5;
    if (e->ctl[l][F_ACT] >= 0)
        many = mq(many, held_(e, l));
    return (many - turned((int32_t)((z ? turn_ : turn_ >> 1) & 7)) / 4 + 7) >> 3;
}

static int32_t much_(int32_t x) {
    return 20 + mq(60, x) + mq(mq(x, x), 62);
}

static int32_t rests(const V2 *e, int32_t x) {
    return turned((int32_t)(e->step >> 5 & 7)) / 4 * 4096 >= 16384 + x * 5 / 6;
}

SELDOM static int32_t among(const V2 *e, int32_t z, int32_t l, int32_t many, Say *o) {
    int32_t st = (int32_t)(e->step & 31), w[32], at = 0;
    uint32_t turn_ = e->step >> 5;
    many = count_(e, z, l, many);
    for (int32_t i = 0; i < 32; i++)
        w[i] = worth(e, z, i, o->x, turn_,
                     (int32_t)(lot((uint32_t)i + 90u) & 32767) < o->over ? o->sc : o->was) *
                   32 +
               i;
    if (HABIT[o->over < 16384 ? o->was : o->sc][z].bars) {
        o->gap = 1;
        return shared(st, many, w, o->x);
    }
    for (int32_t i = 0; i < 32; i++)
        at += w[i] < w[st];
    if (at >= many)
        return 0;
    o->on = 0;
    for (int32_t j = 0; j < 32; j++) {
        int32_t n = 0;
        for (int32_t i = 0; i < 32; i++)
            n += w[i] < w[j];
        if (n < many)
            o->on |= 1u << j;
    }
    for (o->gap = 1; o->gap < 16 && !(o->on >> ((st + o->gap) & 31) & 1); o->gap++) {
    }
    return 1;
}

static const uint8_t ONEVOICE[8] = {[ACID] = 1};

static void like_(const V2 *e, int32_t z, int32_t st, Say *o) {
    int32_t i = (st - first_(e, z, o->sc)) & 15;
    o->weak = cl(worth(e, z, st, 0, 0, o->sc) * 327, 0, ONE);
    o->h = lot(e->say[z][i >> 2] * 64u + (uint32_t)i + 32u);
}

SELDOM static int32_t speaks(const V2 *e, int32_t z, Say *o) {
    int32_t st = (int32_t)(e->step & 31), move_ = !z || e->of == 1,
            x = o->x = asked(e, z ? P_BASS : P_PLUCK, move_ ? 2 : 1), xx = mq(x, x),
            sc = o->sc = z ? e->of : 1;
    o->over = ONE;
    if (!z && rests(e, x))
        return 0;
    if (!among(e, z, z ? P_BASS : P_PLUCK, !z ? much_(x) : many_(sc, z, x), o))
        return 0;
    like_(e, z, st, o);
    static const uint8_t TO[2][8] = {{1, 1, 3, 1, 3, 2, 4, 3}, {2, 1, 3, 4, 1, 2, 4, 3}};
    o->tone = (int32_t)(o->h % 100u) < mq(!z      ? 62
                                          : move_ ? 45
                                                  : mq(150, x),
                                          o->weak)
                  ? TO[z][o->h >> 9 & 7]
                  : 0;
    if (!move_ && o->tone && o->tone < 3 && (int32_t)(o->h >> 17) >= mq(x, xx) / 3)
        o->tone = 0;
    return 1;
}

static int32_t firmly(const Say *o) {
    return (int32_t)(o->h >> 16 & 63) < 8 + mq(16, o->x);
}

static int32_t weight(const Say *o) {
    return mq(three(ONE, 29500, 22600, o->x), firmly(o) ? ONE : 26500 - mq(mq(o->x, o->weak), 18000));
}

static int32_t hat(int32_t id) {
    int32_t s = LN4[id / 7][id % 7].s;
    return s != S_KNOCK0 && s != S_KNOCK1 && s != S_KICKS;
}

typedef struct {
    int32_t from, over, loud;
    int16_t dark;
    uint8_t again, late;
} Hand;

static const Hand HAND[4] = {{118000, 26000, 8000, 9000, 7, 40},
                             {142000, 40000, 32768, 0, 15, 0},
                             {0, 0, 0, 0, 0, 0},
                             {0, 0, 0, 0, 0, 0}};

SELDOM static void smallhit(V2 *e, int32_t i, int32_t half, int32_t sc, int32_t mine, int32_t soft_in,
                            const Look *q_) {
    int32_t each = 70 * (85 - mq(16, e->pace)) / 100,
            gh = lev(e, P_HATS, mq(mq(16384, gain(e, P_HATS)), cl(ONE - e->calm * 13 / 10, 0, ONE))),
            gp = lev(e, P_PERC, mq(mq(13000, gain(e, P_PERC)), cl(ONE - e->calm * 13 / 10, 0, ONE)));
    int32_t id = half ? e->slot[i] : e->old[i], kit = id / 7;
    const Lane *l = &LN4[kit][id % 7];
    int32_t s = l->s, perc = !hat(id), p = perc ? P_PERC : P_HATS, x = act(e, p),
            many = mq(mq(x, 700), held_(e, p)), few = mq(100, held_(e, p));
    int32_t in = half ? e->mixin[i] : ONE - e->mixin[i], len = l->len,
            q = (int32_t)((e->step + l->rot + (uint32_t)(id % 7 * 3)) % (uint32_t)len),
            hit = in < 2000 ? 0
                  : sc != 3 ? mine
                            : placed(e, id, p, q, l->hits, len, raw(e, p),
                                     ONE - mq(ONE - lane(many, i, perc ? 0 : few),
                                              ONE - lane(many, i, perc ? 0 : few)));
    if (in < 2000 ||
        (!hit && !(sc == 3 && lane(many, i, 0) > 16384 && rn(e, 1000) < mq(50, fade(30, 100, x)))))
        return;
    int32_t kg = REGION[sc].kitg[REGION[sc].kit[1] == kit],
            v = mq(l->g, sc != 3   ? swell(in * 2)
                         : soft_in ? swell(in)
                                   : in) *
                kg / 10 * each / 100 *
                (!sc   ? onbeat(e, vary(e, 78, 92), 0)
                 : hit ? struck(e, p, raw(e, p))
                       : 40) /
                100,
            wait = stray(e, 5) + (perc && sc == 2 ? 5 + rn(e, 9) : 0);
    if (q_)
        v = own_(e, q_, 2, v);
    uint32_t r = l->rate + (uint32_t)rn(e, 2600);
    if (perc && sc != 3)
        v = v * (sc == 1 ? 8 : 5) / 4;
    int32_t snd = e->ctl[p][F_SOUND];
    const Hand *t = &HAND[sc];
    int32_t hand = perc && snd < 0 && t->over;
    if (hand) {
        if (t->late && (int32_t)(lot((e->step & 31) + e->say[Z_PERC][1] * 32u + 9u) >> 17) >=
                           mq(fade(t->late, 100, raw(e, p)), 23000))
            return;
        s = S_KICKS;
        r = (uint32_t)t->from + lot((e->step & t->again) + e->say[Z_PERC][2] * 16u) % (uint32_t)t->over;
        v = mq(v, t->loud);
    }
    if (perc && snd >= 0) {
        static const uint8_t PS[3] = {S_KNOCK0, S_KICKS, S_KNOCK1};
        static const uint32_t PR[3] = {46000, 142000, 60000};
        int32_t to = PS[snd];
        if (to != s) {
            v = v * (snd == 1 ? 11 : 10) / (s == S_KICKS ? 11 : 10);
            r = PR[snd] + (uint32_t)(i * (snd == 1 ? 7000 : 5200));
            s = to;
        }
        if (snd != 1)
            v = v * 4 / 3;
    }
    if (!perc && (snd >= 0 || (REGION[sc].swap && (s == S_SNAP0 || s == S_SNAP1)))) {
        static const uint8_t HS[3] = {S_HATC, S_OPEN0, S_SHAKER0};
        int32_t to = snd == 2 ? S_SHAKER0 + (i % 3) : HS[snd < 0 ? 0 : snd];
        r = 58000 + (uint32_t)(i * 1500) + (uint32_t)rn(e, 2600);
        v = v * (to == S_HATC ? (snd < 0 ? 8 : 16) : to == S_OPEN0 ? 6 : 10) / 10;
        s = to;
    }
    r += (uint32_t)((int32_t)(r >> 8) * (e->hue[H_HATS] / 128) / 4);
    int32_t d = ton(e, p) - 16384;
    r += (uint32_t)((int32_t)(r >> 8) * (d / 128) * 2 / 5);
    v = mq(v, perc ? gp : gh) * 2;
    if (!sc && (s == S_SNAP0 || s == S_SNAP1) &&
        (int32_t)(lot(e->step * 7u + 3u) >> 17) > mq(raw(e, p), 18000))
        return;
    if (!perc && !(e->step & 3))
        v -= mq(v, of_(e, HAT_BEAT));
    if (v < 60)
        return;
    int32_t dark = d < 0 ? cl(ONE + d * 4 / 5, 2500, ONE) : 0;
    if (hand && t->dark)
        dark = t->dark;
    Hit *z = play(e, s, 2, wait, v, r, l->pan);
    z->lpk = dark;
    z->ly = (uint8_t)p;
    int32_t roll = perc && sc == 1;
    if (sc && (perc || sc != 1) && due(&e->debt[1 + perc], mq(roll ? 8500 : 4600, fade(35, 100, x)))) {
        z = play(e, s, 2, wait + (roll ? 23 : 47), v * 6 / 10, r, -l->pan);
        z->lpk = dark;
        z->ly = (uint8_t)p;
    }
}

SELDOM static void small(V2 *e) {

    if (e->scene == 1 && !e->two)
        planned(e);
    int32_t was = e->goal, whose[2] = {-1, -1};
    for (int32_t w = 0; w < 2; w++) {
        int32_t l = w ? P_PERC : P_HATS, z = w ? Z_PERC : Z_HATS, top = 0;
        Say o;
        int32_t x_ = o.x = asked(e, l, w ? 1 : e->scene == 1 ? 3 : e->scene);
        if (!w && e->scene == 1 && !e->two)
            x_ = o.x = e->planned;
        o.sc = e->scene == 3 ? was % 3 : e->scene;
        o.was = was == 3 ? o.sc : was;
        o.over = e->trip && !e->moved ? cl((TRIP - e->trip) * 256, 0, ONE) : ONE;
        if (among(e, z, l,
                  mixq(was == 3 ? 0 : many_(was, z, x_), e->scene == 3 ? 0 : many_(e->scene, z, x_), o.over),
                  &o)) {
            int32_t free_ = o.sc == 1 && !w && (int32_t)(lot(e->step + 77u) >> 17) < mq(x_, x_) * 2 / 3;
            for (int32_t i = 0; i < 14; i++) {
                int32_t new_ = i & 1, id = new_ ? e->slot[i >> 1] : e->old[i >> 1],
                        in = cl(e->mixin[i >> 1], 0, ONE),
                        h = mq((int32_t)(lot((uint32_t)id * 32u + (e->step & (o.sc ? 15 : 7)) +
                                             (free_ ? (e->step >> 4) * 1024u : 0)) >>
                                         17),
                               new_ ? in : ONE - in);
                if (h > top && hat(id) != w && (new_ ? e->scene : e->from[i >> 1]) != 3) {
                    top = h;
                    whose[w] = i;
                }
            }
        }
    }
    for (int32_t i = 0; i < 7; i++)
        for (int32_t half = e->mixin[i] < ONE ? 0 : 1; half < 2; half++) {
            int32_t sc = half ? e->scene : e->from[i], soft_in = e->from[i] != e->scene || e->trip,
                    mine[2] = {whose[0] == i * 2 + half, whose[1] == i * 2 + half};
            Look *q = !e->two ? 0 : half ? &e->ahead : &e->behind;
            if (q)
                wear(e, q);
            smallhit(e, i, half, sc, mine[!hat(half ? e->slot[i] : e->old[i])], soft_in, q);
            if (q)
                wear(e, q);
        }
    for (int32_t i = 0; i < 7; i++)
        e->mixin[i] = cl(e->mixin[i] + (e->trip ? 820 : 700), -40000, ONE);
}

static void other(V2 *e) {
    Low t = e->lo2;
    e->lo2.bs = e->bs;
    e->bs = t.bs;
    e->lo2.low = e->low;
    e->low = t.low;
    e->lo2.of = e->of;
    e->of = t.of;
    for (int32_t i = 0; i < 15; i++) {
        e->lo2.bn[i] = e->bn[i];
        e->bn[i] = t.bn[i];
    }
}

static int32_t every_(const V2 *e) {
    int32_t n = (period(e) + 64) >> 7;
    return n < 3 ? n : (n + 2) & ~3;
}

static int32_t nearing(const V2 *e) {
    int32_t at = (int32_t)(e->step >> 4) + 1;
    return barred(e) && !(at & 3) && at % every_(e) == 0 && e->wait[6] <= 1 && !e->notes &&
           !(e->frozen & R_HARMONY);
}

#define GROUND 102

static int32_t crossing(const V2 *e) {
    return e->bx < ONE && e->lo2.of == e->of && flows(e);
}

SELDOM static void handover(V2 *e) {
    e->lo2.bs = e->bs;
    e->lo2.low = e->low;
    e->lo2.of = e->of;
    for (int32_t i = 0; i < 15; i++)
        e->lo2.bn[i] = e->bn[i];
    e->bs.a_to = e->bs.amp = e->bs.want = e->bs.fade = 0;
    for (int32_t i = 0; i < HARM; i++)
        e->bs.h[i] = 0;
    e->bx = 0;
}

SELDOM STAGE static void ground(V2 *e, int32_t loud) {
    Bass *b = &e->bs;
    int32_t root = e->tonic, t = tnow(e), st = (int32_t)(e->step & 31), m, want;
    if (!e->trip && !e->haste)
        for (int32_t i = 0; i < 14; i++)
            if (e->bed[i].on == 1 && !e->bed[i].lane)
                root = e->bed[i].midi;
    while (root > 40)
        root -= 12;
    while (root < 29)
        root += 12;
    if (e->low == EDGE && root < 36)
        root += 12;
    if (!st)
        b->up = rn(e, 100) < three(10, 40, 70, act(e, P_BASS)) ? 7 : 0;
    m = root + (b->up && inpool(e, root + 7) ? root > 33 ? -5 : 7 : 0);
    want =
        cl((int32_t)((int64_t)(GROUND * (490 * (loud >> 3) / 4096) / 100 * 98) * floor_(e) >> 15), 0, 42000);
    want = mq(want, 25200 + (sine((uint32_t)t * 249000u) >> 3) + (sine((uint32_t)t * 155000u) >> 3));
    if (!b->amp && !b->a_to) {
        b->m = m;
        b->to = b->inc = (int32_t)P(e, m);
        b->glide = 0;
    } else if (m != b->m) {
        if (e->bx == ONE && !e->lo2.bs.fade && !e->trip) {
            handover(e);
            b->amp = want;
            b->glide = 0;
            b->m = m;
            b->to = b->inc = (int32_t)P(e, m);
            e->you->mix.at[P_BASS] = (uint32_t)b->to;
        } else if (e->trip) {
            b->m = m;
            b->to = (int32_t)P(e, m);
            b->glide = 1;
        }
    }
    if (!(st & 15))
        ltrig(e, P_BASS, 1);
    else if ((st & 15) == 12)
        ltrig(e, P_BASS, 0);
    b->want = b->len = 0;
    b->v = b->a_to = want;
    b->ak = tc(e->soon ? 60 : 500);
}

SELDOM static void newbass(V2 *e) {
    int32_t loud = lev(e, P_BASS,
                       eased(e, three(200, 290, 350, pow_(e, P_BASS)) *
                                    (67 - mq(9, hard(e, P_BASS)) + mq(12, fade(60, 100, hard(e, P_BASS)))))),
            en = act(e, P_BASS), st = (int32_t)(e->step & 31), root = e->tonic;
    if (flows(e)) {
        ground(e, loud);
        return;
    }
    while (root > 40)
        root -= 12;
    while (root < 29)
        root += 12;
    if (e->low == EDGE && root < 36)
        root += 12;
    int32_t c = -1, len = 0, v = 0, sl = 0, all = 0;
    Say o;
    int32_t say_ = e->of < 2;
    if (say_) {
        if (speaks(e, Z_BASS, &o)) {
            c = o.tone;
            v = 94 - mq(mq(o.x, o.weak), e->of ? 58 : 16);
            if (e->of)
                len = cl(o.gap * 9, 0, three(72, 20, 9, o.x));
            else {
                len = o.gap * 10 + 2;
                sl = o.tone > 2;
            }
        }
        if (e->of == 1 && (st & 15) == 14 && nearing(e)) {
            c = 4;
            v = 88;
            len = 16;
        }
    } else {
        for (int32_t i = 0; i < 15; i++)
            all += e->bn[i].v > 0;
        int32_t some =
            e->ctl[P_BASS][F_ACT] == 0
                ? 0
                : 1 + ((all - 1) * mixq(cl(en * 100 / 55, 0, ONE), raw(e, P_BASS), e->pace) + 16384) / ONE;
        for (int32_t i = 0; i < 15; i++) {
            const BN *n = &e->bn[i];
            if (!n->v || n->st != st)
                continue;
            int32_t at = 0, me = cost(st, n->c) * 32 + st;
            for (int32_t j = 0; j < 15; j++)
                if (e->bn[j].v && cost(e->bn[j].st, e->bn[j].c) * 32 + e->bn[j].st < me)
                    at++;
            if (at < some) {
                c = n->c;
                len = cl(n->len * all / some, 0, n->len > 230 ? n->len : 230);
                v = n->v;
                sl = n->sl;
            }
        }
        if (c < 0 && e->pace < 300 && st & 1 && e->low != SUB)
            for (int32_t i = 0; i < 15; i++)
                if (e->bn[i].v >= 75 && e->bn[i].st == ((st + 1) & 31)) {
                    if (joined(i % 5, 5, en, 35, 105)) {
                        c = 0;
                        len = 8;
                        v = 48;
                    }
                }
    }
    LOW_LINE
    if (c < 0)
        return;
    if (!say_ && !c && v < 90 && rn(e, 100) < mq(45, fade(30, 100, raw(e, P_BASS))))
        c = rn(e, 3) ? 2 : 1;
    int32_t m = root;
    if (c == 1 && inpool(e, root + 7))
        m += 7;
    else if (c == 2)
        m += 12;
    else if (c == 3) {
        do
            m++;
        while (!inpool(e, m));
    } else if (c == 4) {
        do
            m--;
        while (!inpool(e, m));
        if (m < 28)
            m = root;
    }
    LOW_PITCH e->bs.to = (int32_t)P(e, m);
    int32_t want =
        cl((int32_t)((int64_t)(v * (490 * (loud >> 3) / 4096) / 100 * 98) * floor_(e) >> 15), 0, 42000);
    if (!want)
        return;
    e->bs.want = want;
    e->bs.len = sec(len * 1500 / e->bpm);
    e->bs.slide = sl;
    e->bs.wait = 1 + 0;
}

static int32_t body(int32_t hz, int32_t top) {
    return hz < 230 ? ONE + cl((hz - 70) * 200, 0, 6000)
                    : ONE + 6000 - (ONE + 6000 - top) * cl(hz - 230, 0, 100) / 100;
}

static int32_t opens(const V2 *e, const Bass *b, int32_t k, int32_t br, int32_t own, int32_t hz) {
    int32_t cut, more = 0;
    if (k == 0)
        cut = three(330, 520, 900, br);
    else if (k == 1) {
        cut = three(260, 420, 900, br);
        more = mq(three(500, 1100, 2200, br), mixq(b->cut, 12000 + b->cut / 3, own));
    } else if (k == EDGE - 1)
        cut = three(300, 620, 1500, br);
    else {
        int32_t s = (b == &e->bs ? sine(e->tick * 5726623u) : 0) + 32767;
        cut = three(280, 420, 800, br);
        more = mq(three(200, 480, 1100, br), mixq(s >> 1, 8192 + (s >> 2), own));
    }

    if (own && hz)
        cut += mq(cl(three(200, 380, 760, br) * 256 / hz - cut, 0, 4096), own);
    return cut + more;
}

STAGE static void basstick(V2 *e, int32_t *o, int32_t to) {
    static const int16_t H[4][HARM] = {{32767, 12000, 5200, 1800, 500},
                                       {32767, 16000, 10800, 8100, 6500, 5400, 4600, 4000, 3600, 3200},
                                       {19000, 27000, 21000, 14000, 9000},
                                       {29000, 15000, 11500, 7000, 6500, 4500, 4600, 3300, 3500, 2600}};
    static const int32_t LV[2][4] = {{38000, 50000, 29000, 36000}, {28400, 16500, 7700, 16100}};
    static const uint8_t FIT[4][6] = {{34, 54, 90, 108, 90, 64},
                                      {60, 64, 64, 64, 64, 64},
                                      {60, 124, 72, 50, 56, 60},
                                      {60, 64, 68, 64, 64, 64}};
    Bass *b = &e->bs;
    int32_t k = e->low - 1, br = cl(ton(e, P_BASS) + tilt(e, P_BASS), 0, ONE), cut, own = focus_(e),
            flow = flows(e), ring = cl(lres(e, P_BASS) - 14000, 0, ONE) * 5;
    if (b->want && --b->wait <= 0) {
        int32_t live = b->a_to > 0 && b->amp > 2000;
        b->v = b->want;
        b->want = 0;
        ltrig(e, P_BASS, 1);
        e->you->mix.at[P_BASS] = (uint32_t)b->to;
        b->glide = b->slide && live;
        if (!b->glide) {
            b->inc = b->to;
            if (k == ROLL - 1)
                b->cut = 32767;
        }
        b->a_to = b->v;
        b->ak = tc((k == 0 || k == EDGE - 1 ? 14 : k == 3 ? 45 - mq(33, e->pace) : 4) + rise_(e, P_BASS, 20));
        if (k == ROLL - 1)
            b->amp = b->amp * 3 / 4;
    }
    if (b->glide)
        b->inc += (b->to - b->inc) / (flow ? 300 : 40);
    else
        b->inc = b->to;
    if (b->len > 0 && --b->len == 0) {
        ltrig(e, P_BASS, 0);
        b->a_to = 0;
        b->ak = tc(k == 3 ? 160 : k == 0 ? 70 : 35);
    }
    b->amp += (int32_t)(((int64_t)(b->a_to - b->amp) * b->ak) >> 24);
    if (b->a_to && b->amp < b->a_to)
        b->amp++;
    if (b->a_to > 0 && b->amp > b->a_to * 9 / 10) {
        if (k == ROLL - 1 && !flow && b->a_to > b->v * mixq(45, 85, own) / 100) {
            b->a_to -= b->a_to / 130 + 1;
            b->ak = tc(8);
        }
        if (b->a_to < 1)
            b->a_to = 0;
    }
    b->cut -= b->cut / (three(30, 85, 200, e->decv));
    if (flow)
        b->cut = 11000;

    int32_t hz = b->inc / 178957;
    cut = opens(e, b, k, br, own, hz);
    if (e->ctl[P_BASS][F_TONE] < 0)
        cut = cut * (100 + e->btone / 256) / 100;
    b->fade = near(b->fade, to, 24);
    int32_t a = mq(mq(b->amp, mixq(same_(e, LV[0][k], SAME_BASS[k + 1], P_BASS), LV[1][k], own)), b->fade);
    int32_t soft_top = ONE - 2500 - mq(br, 5000);
    if (a < 4) {
        for (int32_t i = 0; i < HARM; i++)
            b->h[i] = 0;
        return;
    }
    int32_t under = e->calm > 20000 ? 0 : cl(56 - hz, 0, 14);
    cut += under * 12;
    int32_t low = under * 850 + mq(own, cl(90 - hz, 0, 40) * 250), two = 160 - mq(96, own),
            one = 160 + mq(64, own);

    if (new_(e, BRIGHT)) {
        int32_t h = home_at(e, BRIGHT), ref = 78, was = opens(e, &(Bass){.cut = b->cut}, k, h, own, ref),
                sum[2] = {0, 0},
                rings[2] = {ring, e->hflt[1] >= 0 || mset(e, P_BASS, M_RES) >= 0
                                      ? ring
                                      : cl(lres(e, P_BASS) + three(5000, 13000, 27000, h) -
                                               three(5000, 13000, 27000, e->k[BRIGHT]) - 14000,
                                           0, ONE) *
                                            5};
        for (int32_t i = 0; i < HARM; i++) {
            if (!H[k][i])
                continue;
            for (int32_t z = 0; z < 2; z++) {
                int32_t f = (z ? ref : hz) * (i + 1),
                        w = mq(cl(f, 40, 220) * 148, mq(H[k][i], cl(lit(e, f), 0, ONE)));
                if (!i)
                    w -= z ? 0 : mq(w, low);
                else
                    w = mq(w, body(f, soft_top));
                w >>= 5;
                int32_t x = cl((i + 1) * 65536 / (z ? was : cut), 0, 2048), x2 = (x * x) >> 8,
                        x4 = (x2 * x2) >> 8, q;
                x4 += mq(x2 - x4, own);
                q = w * 256 / (256 + x4);
                if (rings[z] && i)
                    q += mq(rings[z], w * 256 / (256 + (x - 230) * (x - 230) / 24)) / 2;
                sum[z] += q * q >> 2;
            }
        }
        int32_t g = root_(cl((sum[1] >> 2) * 1024 / ((sum[0] >> 2) + 1), 64, 16384) * 256);
        if (g > 512)
            g = 512 + (g - 512) / 2;
        a = mq(a, g * 16) * 4;
    }
    uint32_t i0 = bent(e, P_BASS, (uint32_t)b->inc), i1 = k == GROWL - 1 ? i0 + (i0 >> 7) + 20000 : i0;
    for (int32_t i = 0; i < HARM; i++) {
        if (!H[k][i])
            continue;
        int32_t x = cl((i + 1) * 65536 / cut, 0, 2048), x2 = (x * x) >> 8, x4 = (x2 * x2) >> 8;
        x4 += mq(x2 - x4, own);
        int32_t t = mq(a, H[k][i] * 256 / (256 + x4) +
                              (ring && i ? mq(ring, H[k][i] * 256 / (256 + (x - 230) * (x - 230) / 24)) / 2
                                         : 0)),
                g = b->h[i] << 8, d;
        if (i)
            t = cl(mq(t, body(hz * (i + 1), soft_top)), 0, ONE);
        else
            t -= mq(t, low);
        if (k == GROWL - 1 && i)
            t = cl(t, 0, 52000);
        if (own) {
            int32_t f = hz * (i + 1), j = 0;
            while (f >= 100 && j < 4) {
                f >>= 1;
                j++;
            }
            f = FIT[k][j] * 50 + (FIT[k][j + 1] - FIT[k][j]) * cl(f - 50, 0, 50);
            t += mq(t * f / 3200 - t, own);
        }
        t = cl(LOW_BASS(hz * (i + 1), mq(t, lit(e, hz * (i + 1)))), 0, 60000);
        d = ((t << 8) - g) / BLK;
        b->h[i] = t;
        uint32_t p0 = b->ph[0] * (uint32_t)(i + 1), p1 = b->ph[1] * (uint32_t)(i + 1),
                 s0 = i0 * (uint32_t)(i + 1), s1 = i1 * (uint32_t)(i + 1);
        if (k == GROWL - 1 && i)
            FRAMES {
                g += d;
                p0 += s0;
                p1 += s1;
                o[n] += ((sine(p0) * one + sine(p1) * two) >> 9) * (g >> 8) >> 14;
            }
        else
            FRAMES {
                g += d;
                p0 += s0;
                o[n] += m16(sine(p0), g >> 8);
            }
    }
    b->ph[0] += i0 * BLK;
    b->ph[1] += i1 * BLK;
}

static int32_t judge(V2 *e, int32_t v) {
    static const int16_t ASK[4] = {1190, 1190, 1500, 1600};
    int32_t is = e->said_.is, ask = root_(e->said_.ask), top = e->said_.top, k = e->plk;
    if (!e->said_.by[1])
        for (int32_t i = 0; i < 8; i++)
            e->said_.by[i] = 2200;
    if (e->said_.at != e->step || !ask) {
        if (ask > 20 && top > ask * 100 && e->ctl[P_PLUCK][F_TONE] < 0) {
            int32_t r = top / ask, w = mq(ASK[e->scene] * 8, with_(e, P_PLUCK)) / 8,
                    t = three(20, 27, 35, curved(e, BRIGHT));
            if (is == METAL && e->ctl[P_PLUCK][F_SOUND] < 0)
                w = w * 54 / 100, t = 40;
            int32_t g = e->said_.by[is];
            g += (cl(g * (w * 16 / r) / 16, g / 2, g * 2) - g) / 2;
            e->said_.by[is] = (int16_t)cl(g, 1500, 10000);
            g = e->said_.tilt[is];
            g += (cl((t * (top / 64) / (e->said_.topof / 64 + 1) - 100) * 328, -13000, 13000) - g) / 2;
            e->said_.tilt[is] = (int16_t)g;
        }
        e->said_.ask = 0;
        e->said_.top = e->said_.topof = 0;
        e->said_.at = e->step;
        e->said_.is = e->plk;
        e->ear[1].tilt = e->said_.tilt[k];
    }
    int32_t q = v >> 4;
    e->said_.ask += q * q >> 2;
    return (int32_t)((int64_t)v * e->said_.by[k] >> 12);
}

static void lined(V2 *e, int32_t m, int32_t v, int32_t hot, int32_t slide, int32_t dec) {
    int32_t live = e->ac.a_to > 0;
    e->ac.to = (int32_t)P(e, m);
    e->ac.slide = (uint8_t)(slide && live);
    if (!e->ac.slide) {
        e->ac.inc = e->ac.to;
        e->ac.env = ONE;
    }
    e->ac.hot = (uint8_t)hot;
    e->ac.a_to = cl(v, 0, 60000);
    e->ac.len = (uint8_t)cl((slide ? 110 : 58) * dec / 100, 20, 250);
    ltrig(e, P_PLUCK, 1);
    e->you->mix.at[P_PLUCK] = (uint32_t)e->ac.to;
}

static void strike(V2 *e, int32_t m, int32_t v, int32_t wait) {
    int32_t bell = e->plk == METAL && e->ctl[P_PLUCK][F_SOUND] < 0;
    if (bell) {
        v /= 4;
        if (m > 57)
            m -= 12;
    }
    static const int8_t HALLS[29] = {-13, -18, -5,  -21, -9,  -4, -10, -50, -15, -14, 2, 0, -8, 7, -15,
                                     -2,  16,  -24, 14,  -21, 11, 10,  17,  11,  10,  5, 9, 2,  24};
    v = judge(e, mq(v, dbq(HALLS[cl(m - 53, 0, 28)] - 16)) * 4 / 3);
    for (int32_t j = 0; j < 8; j++)
        if (!e->pl[j].on) {
            Pluck *p = &e->pl[j];
            p->type = e->plk;
            p->soft = bell && e->idea.soft < 10 ? 10 : e->idea.soft;
            int32_t melt = mq(44, focus_(e)), r_ = rise_(e, P_PLUCK, 24);
            melt = mq(melt, cl((25000 - firm(e, P_PLUCK)) * 7 / 4, 0, ONE));
            if (r_ > p->soft)
                p->soft = (uint8_t)r_;
            if (p->soft < melt)
                p->soft = (uint8_t)melt;
            p->dec = e->idea.dec ? e->idea.dec : 100;
            p->ov = e->idea.ov;
            p->rise = 0;
            p->inc = P(e, m);
            p->ph = 0;
            p->v = p->type == MARIMBA ? mq(v, exp2q(cl(68 - m, -12, 18) * 34)) : v;
            p->a = ONE;
            p->b = p->c = cl(lit(e, (int32_t)(p->inc / 178957u) * 5), 0,
                             p->type <= MARIMBA && e->calm < 20000 ? 60000 : 42000);
            if (p->type == HOLLOW)
                p->b = cl(mq(p->b, three(15000, 28000, 50000, ton(e, P_PLUCK))), 0, 49000);
            p->wait = wait;
            p->pan = ran(e, -450, 450);
            p->lp = p->n = 0;
            if (p->type == STRING) {
                uint32_t per = 0xFFFFFFFFu / (p->inc >> 8) - 73;
                p->len = (uint16_t)((per >> 8) + 1);
                p->w = 0;
                if (p->len > 199)
                    p->len = 199;
                int32_t z = 0, z2 = 0;
                for (int32_t q = 0; q < p->len; q++) {
                    int32_t r = (int32_t)(noise(e) >> 17) - 16384;
                    z += (r - z) * 4 >> 3;
                    z2 += (z - z2) * 4 >> 3;
                    p->s[q] = (int16_t)(z2 * 2);
                }
            }
            p->on = 1;
            return;
        }
}

static int32_t lift_(const V2 *e) {
    return e->calm > 20000 ? three(-7, 0, 2, ton(e, P_PLUCK))
                           : three(-7, 0, 9, (ton(e, P_PLUCK) + e->k[BRIGHT]) / 2);
}

static int32_t held(V2 *e, int32_t not) {
    int32_t q = rn(e, 14);
    for (int32_t i = 0; i < 14; i++) {
        Bed *b = &e->bed[(q + i) % 14];
        if (b->on != 1 || !b->lane)
            continue;
        int32_t up = lift_(e), m = b->midi;
        while (m < 57 + up)
            m += 12;
        while (m > 70 + up)
            m -= 12;
        if (m != not && inpool(e, m))
            return m;
    }
    return not;
}

static void idea(V2 *e, int32_t x) {
    Idea *m = &e->idea;
    int32_t r = 0;
    e->gkind = 1;
    m->gap = (uint8_t)rn(e, 5);
    if (m->gap == 4)
        m->gap = 6;
    m->n = (uint8_t)(m->gap ? 1 + rn(e, 2 + x * 3 / ONE) : 2 + rn(e, 2));
    if (m->n == 1 && rn(e, 4))
        m->n = 2;
    while (m->n > 2 && m->gap * (m->n - 1) > 14)
        m->n--;
    do
        m->st = (uint8_t)rn(e, 16 - m->gap * (m->n - 1));
    while (cost(m->st, 0) > 35 + x * 45 / ONE + rn(e, 25));
    int32_t way = rn(e, 2) ? 1 : -1;
    m->by[0] = 0;
    for (int32_t i = 1; i < 5; i++) {
        r += m->gap ? way * (1 + (rn(e, 3) == 0)) : 2;
        if (m->gap && rn(e, 3) == 0)
            way = -way;
        m->by[i] = (int8_t)r;
    }
    m->soft = (uint8_t)(rn(e, 100) < (m->gap ? 30 : 65) ? ran(e, 6, 30) : 0);
    m->dec = (uint8_t)(m->soft ? ran(e, 120, 250) : ran(e, 55, m->n > 3 ? 110 : 200));
    m->ov = (uint8_t)rn(e, 3);
    e->gnote = (uint8_t)held(e, e->gnote);
}

static int32_t along(const V2 *e, int32_t m, int32_t by) {
    for (int32_t d = by < 0 ? -1 : 1; by; by -= d)
        do
            m += d;
        while (!inpool(e, m));
    while (m > 81)
        m -= 12;
    while (m < 53)
        m += 12;
    return m;
}

static const uint8_t SPEAKS[4] = {65, 100, 120, 110};

static int32_t own__(const V2 *e, const Look *q, int32_t v) {
    return q ? own_(e, q, 3, v) : v;
}

static int32_t tells(const V2 *e, int32_t k) {
    int32_t had = 1 | 1 << 7;
    for (int32_t l = 1; l < 7; l++)
        for (int32_t i = 0; i < 14; i++) {
            const Bed *b = &e->bed[i];
            int32_t d = (b->midi + 120 - e->root) % 12;
            if (b->on != 1 || b->lane != l || had >> d & 1 || !inpool(e, b->midi))
                continue;
            had |= 1 << d;
            if (!k--)
                return (d + e->root) % 12;
        }
    return -1;
}

static int32_t above(int32_t m, int32_t pc) {
    while (m % 12 != pc)
        m++;
    return m;
}

static int32_t rooted(const V2 *e, int32_t c) {
    int32_t root = e->tonic, m;
    while (root > 59)
        root -= 12;
    while (root < 48)
        root += 12;
    m = root;
    if (c == 1)
        m += 12;
    else if (c == 2 && inpool(e, root + 7))
        m += 7;
    else if ((c == 3 || c == 5) && tells(e, c / 4) >= 0)
        m = above(root, tells(e, c / 4));
    else if (c == 3 || c == 5) {
        do
            m++;
        while (!inpool(e, m));
    }
    return m;
}

static void gesture(V2 *e, const Look *q_) {
    static const uint8_t V_[6] = {100, 100, 82, 70, 62, 56};
    Idea *m = &e->idea;
    int32_t x = act(e, P_PLUCK),
            bars = (1 << often(e, x, 8000, 16000, 20000, 31000)) * (e->calm > 25000 ? 2 : 1),
            st = (int32_t)(e->step % (uint32_t)(bars * 16));
    if (!st || !e->gkind) {
        if (!e->gkind)
            idea(e, x);
        else if (rn(e, 4) == 0) {
            int32_t i = 1 + rn(e, 4);
            m->by[i] = (int8_t)cl(m->by[i] + (rn(e, 2) ? 1 : -1), -5, 6);
        } else if (rn(e, 2))
            m->st = (uint8_t)((m->st + 2 + rn(e, 5) * 2) % (16 - m->gap * (m->n - 1)));
        e->was[2] = q_ && !e->told ? e->was[1] : e->plk;
        if (!inpool(e, e->gnote) || rn(e, 5) == 0)
            e->gnote = (uint8_t)held(e, e->gnote);
        e->said = rn(e, 100) < three(0, 62, 90, x) *
                                   (SPEAKS[e->scene] + SCENE_[SPEAKS_UP][e->scene] * fade(45, 80, x) / ONE) /
                                   100;
    }
    if (!e->said || !inpool(e, e->gnote))
        return;
    uint8_t is = e->plk;
    if (q_)
        e->plk = e->was[2];
    for (int32_t i = 0;
         i < (focus_(e) > 16384
                  ? 1 + (m->gap > 1 && m->n > 1 &&
                         (int32_t)(lot(e->step / (uint32_t)(bars * 16)) >> 17) < fade(50, 100, x))
                  : m->n);
         i++)
        if (st == m->st + i * m->gap) {
            int32_t v = own__(e, q_, mq(25000, e->pace ? swell(ONE - e->pace) : 32768)) *
                        V_[m->gap ? i + 1 > 5 ? 5 : i + 1 : m->n] / 100 * vary(e, 72, 100) / 100,
                    late_ = 2 + stray(e, 9) + (m->gap ? 0 : i * ran(e, 4, 16));
            if (!ONEVOICE[e->plk])
                strike(e, along(e, e->gnote, m->by[i]), v, late_);
            else if (!i || m->gap)
                lined(e, along(e, rooted(e, 0), m->by[i]), v, 0, 0, m->dec);
        }
    e->plk = is;
}

static int32_t tune(const V2 *e, const Say *o, int32_t *to, int32_t *at) {
    static const uint8_t LINE_[8][4] = {{0, 4, 20, 3}, {4, 0, 22, 1}, {0, 3, 12, 1}, {3, 0, 12, 2},
                                        {0, 5, 28, 5}, {5, 1, 28, 0}, {2, 4, 8, 0},  {1, 0, 8, 4}};
    static const int8_t END[4] = {-2, 2, -1, 3};
    const uint16_t *say = e->say[Z_ACC];
    const uint8_t *l = LINE_[say[1] & 7];
    int32_t st = (int32_t)(e->step & 31), u = (int32_t)(e->step >> 5),
            wide = three(ONE / 4, ONE / 2, ONE, o->x), got = 0;
    int32_t lo = 60 + three(-5, 0, 5, e->k[BRIGHT]), a = -1, n = 0, third = tells(e, 0), more = tells(e, 1),
            had = -1, back = u & 1;
    uint8_t m[24], ch[24];
    for (int32_t k = lo - 5; k < lo + 17; k++)
        if (inpool(e, k)) {
            int32_t pc = k % 12, r = e->root % 12;
            ch[n] = pc == r ? 2 : pc == (r + 7) % 12 ? 3 : pc == third || pc == more ? 1 : 0;
            if (a < 0 && k >= lo && ch[n])
                a = n;
            m[n++] = (uint8_t)k;
        }
    if (a < 0)
        return 0;
    for (int32_t t = 0; t < 32; t++) {
        if (!(o->on >> t & 1))
            continue;
        int32_t gap = 1;
        while (t + gap < 32 && !(o->on >> (t + gap) & 1))
            gap++;
        int32_t last = t + gap > 31, way = END[(say[2] + (uint32_t)u / 2u) & 3],
                h = t < l[2] ? (l[1] - l[0]) * 256 * t / l[2]
                             : (l[1] - l[0]) * 256 + (l[3] - l[1]) * 256 * (t - l[2]) / (32 - l[2]),
                up = t < l[2] ? l[1] >= l[0] : l[3] >= l[1];
        if (back && t >= 16) {
            h += way * 256 * (t - 12) / 16;
            up = way > 0;
        }
        int32_t k = cl(a + ((l[0] * 256 + mq(h, wide) + 128) >> 8), 0, n - 1),
                stays = last || had < 0 || gap > 3,
                on_ = !stays && worth(e, Z_ACC, t, 0, 0, 1) * 327 > ONE / 2;
        for (int32_t d = 0; d < 28; d++) {
            int32_t q = k + (d < 4 ? d : d < 14 ? 3 - d : d - 10) * (up ? 1 : -1);
            if (q < 0 || q >= n || (on_ && q == had))
                continue;
            if (last ? (back ? ch[q] == 2 : ch[q] & 1) : on_ || ch[q]) {
                k = q;
                break;
            }
        }
        had = k;
        if (t == st)
            *at = got;
        to[got++] = m[k];
    }
    return got;
}

static int32_t far_(int32_t d) {
    return d < 0 ? -d : d;
}

static uint32_t seats(const V2 *e, int32_t x, int32_t many) {
    int32_t w[32], n[2] = {0, 0}, first = first_(e, Z_ACC, 1), cap = many > 8 ? (many + 2) / 2 : 5, rest = 4;
    uint32_t got = 0, on = 0;
    for (int32_t d = 0; d < 32; d++)
        w[d] = worth(e, Z_ACC, (first + d) & 31, x, e->step >> 5, 1) * 32 + ((first + d) & 31);
    for (; many > 0; many--) {
        int32_t best = 1 << 30, at = -1;
        for (int32_t d = 0; d < 32; d++) {
            if (got >> d & 1 || w[d] >= best || n[(first + d) >> 4 & 1] >= cap)
                continue;
            uint32_t g = got | 1u << d;
            int32_t ok = 1;
            for (int32_t h = 0; h < 2; h++) {
                int32_t a = 15, b = 0;
                uint32_t me = g >> (h * 16) & 65535u, you = g >> (16 - h * 16) & 65535u;
                if (!me || !you)
                    continue;
                while (!(me >> a & 1))
                    a--;
                while (!(you >> b & 1))
                    b++;
                if (16 + b - a < rest)
                    ok = 0;
            }
            if (ok) {
                best = w[d];
                at = d;
            }
        }
        if (at < 0)
            break;
        got |= 1u << at;
        n[(first + at) >> 4 & 1]++;
    }
    for (int32_t d = 0; d < 32; d++)
        if (got >> d & 1)
            on |= 1u << ((first + d) & 31);
    return on;
}

static int32_t leap(int32_t a, int32_t b) {
    int32_t d = far_(a - b);
    return (d > 5 ? (d - 5) * 3 : 0) + (d == 6 || d == 11 || d == 13 ? 12 : 0);
}

static int32_t line_(const int32_t *m, const int32_t *is, int32_t n, int32_t i) {
    return (i > 0 ? leap(m[i - 1], m[i]) : 0) + (i < n - 1 ? leap(m[i], m[i + 1]) : 0) +
           far_(m[i] - is[i]) * 2;
}

static void coloured(const V2 *e, int32_t *m, int32_t n) {
    int32_t has = 0, pool = 0, was[32], best = 1 << 30, bi = 0, a = 0, b = 0;
    if (n < 3 || e->k[BRIGHT] < 13000)
        return;
    for (int32_t i = 0; i < n; i++) {
        has |= 1 << m[i] % 12;
        was[i] = m[i];
    }
    for (int32_t i = 0; i < 12; i++)
        pool |= inpool(e, 60 + i) << i;
    if (has & (has << 1 | has >> 11))
        return;
    if (!(pool & (pool << 1 | pool >> 11) & 4095)) {
        int32_t home = 0, most = 0, other = -1;
        for (int32_t i = 0; i < n; i++) {
            int32_t c = 0;
            for (int32_t j = 0; j < n; j++)
                c += m[j] == m[i];
            if (c >= most) {
                most = c;
                home = m[i];
            }
        }
        for (int32_t i = 0; i < n; i++)
            if (m[i] != home && (other < 0 || far_(m[i] - home) < far_(other - home)))
                other = m[i];
        if (other < 0)
            return;
        if (far_(other - home) > 4)
            for (int32_t d = 1; d < 5; d++) {
                if (inpool(e, home - d)) {
                    other = home - d;
                    break;
                }
                if (inpool(e, home + d)) {
                    other = home + d;
                    break;
                }
            }
        for (int32_t i = 0; i < n; i++)
            if (m[i] != home)
                m[i] = other;
        return;
    }
    for (int32_t i = 0; i < n - 1; i++)
        for (int32_t q = was[i] - 9; q < was[i] + 10; q++)
            for (int32_t d = -1; d < 2; d += 2) {
                if (!inpool(e, q) || !inpool(e, q + d))
                    continue;
                m[i] = q;
                m[i + 1] = q + d;
                int32_t c =
                    line_(m, was, n, i) + line_(m, was, n, i + 1) +
                    (i == n - 2 && q + d != was[n - 1] ? (q + d + 120 - e->root) % 12 == 0 ? 2 : 12 : 0);
                m[i] = was[i];
                m[i + 1] = was[i + 1];
                if (c < best) {
                    best = c;
                    bi = i;
                    a = q;
                    b = q + d;
                }
            }
    if (best < 1 << 30) {
        m[bi] = a;
        m[bi + 1] = b;
    }
}

SELDOM static void phrase(V2 *e, int32_t tone, int32_t v) {
    Say o;
    int32_t x = asked(e, P_PLUCK, 2), xx = mq(x, x),
            dec = ONEVOICE[tone] ? 100 : three(60, 50, 38, e->k[ENERGY]), m[32], n, at = 0;
    if (ONEVOICE[tone]) {
        static const uint8_t TO[5] = {0, 2, 1, 3, 5};
        if (speaks(e, 0, &o))
            lined(e, rooted(e, TO[o.tone]), mq(v, weight(&o)), firmly(&o),
                  o.gap == 1 && (int32_t)(o.h >> 24 & 63) < mq(20, o.x), 100);
        return;
    }
    if (rests(e, x))
        return;
    o.x = x;
    o.sc = 1;
    o.on = seats(e, x, count_(e, Z_ACC, P_PLUCK, much_(x)));
    if (!(o.on >> (e->step & 31) & 1))
        return;
    n = tune(e, &o, m, &at);
    if (!n)
        return;
    coloured(e, m, n);
    like_(e, Z_ACC, (int32_t)(e->step & 31), &o);
    Idea was = e->idea;
    uint8_t plk = e->plk;
    for (int32_t i = 0; i < 8; i++)
        if (e->pl[i].on && e->pl[i].dec > 30)
            e->pl[i].dec = 30;
    e->plk = (uint8_t)tone;
    e->idea.soft = 4;
    e->idea.ov = 0;
    e->idea.dec = (uint8_t)(dec + mq(40, xx));
    strike(e, m[at], mq(43000, mq(v, weight(&o))), 2);
    e->plk = plk;
    e->idea = was;
}

static void accents(V2 *e) {
    int32_t in = e->scene == 1, on = in || (e->two && e->behind.scene == 1), tone = in ? e->plk : e->was[1],
            x = share_(e, LIGHT_), to = ONEVOICE[e->plk] || (on && ONEVOICE[tone]) ? ONE : 0;
    e->ac.mix += (to - e->ac.mix) / 12;
    if (to < e->ac.mix && e->ac.mix - to < 12)
        e->ac.mix = to;
    if (e->ac.mix < 200)
        e->ac.a_to = 0;
    if (on)
        phrase(e, tone, own__(e, !e->two ? 0 : in ? &e->ahead : &e->behind, in ? x : ONE - x));
    if (e->pace > 32000)
        return;
    if (!e->two) {
        gesture(e, 0);
        return;
    }
    if (!(e->step & 15) || !e->gkind)
        e->told = (uint8_t)still(e, 0, 1);
    Look *q = e->told ? &e->ahead : &e->behind;
    wear(e, q);
    gesture(e, q);
    wear(e, q);
}

STAGE static void acidtick(V2 *e, int32_t *L, int32_t *R) {
    if (e->ac.mix < 200 && e->ac.amp < 20)
        return;
    if (e->ac.slide)
        e->ac.inc += (e->ac.to - e->ac.inc) / 14;
    if (e->ac.len && !--e->ac.len) {
        e->ac.a_to = 0;
        ltrig(e, P_PLUCK, 0);
    }
    int32_t b = cl(ton(e, P_PLUCK) + tilt(e, P_PLUCK), 0, ONE), a0 = e->ac.amp;
    e->ac.amp += (e->ac.a_to - e->ac.amp) / (e->ac.a_to ? 3 : 10);
    e->ac.env -= e->ac.env / (three(30, 100, 320, e->decv) * (e->ac.hot ? 6 : 10) / 10) + (e->ac.env > 0);
    if (b < 16384)
        b -= mq(b - mq(b, b) * 2, e->pace);
    int32_t oct = three(1900 - mq(600, e->pace), 3000, 3700, b) + mq(three(1100, 2000, 2300, b), e->ac.env) +
                  (e->ac.hot ? three(0, 250, 700, b) : 0),
            f = cl((515 * (exp2q(cl(oct, 0, 6000)) >> 5)) >> 10, 500, 30000), f0 = e->ac.cut,
            q = three(30000, 15000, 4200, lres(e, P_PLUCK));
    e->ac.cut += (f - f0) / 2;
    f = e->ac.cut;
    e->ac.q = q;
    int32_t g = mq(e->ac.mix, mq(three(30000, 27000, 24000, b), three(ONE, 30000, 21000, lres(e, P_PLUCK))));
    uint32_t inc = bent(e, P_PLUCK, (uint32_t)e->ac.inc), i2 = inc + (inc >> 7), ph = e->ac.ph, p2 = e->ph2,
             edge = inc >> 15;
    int32_t lo = e->ac.lo, ba = e->ac.ba, h0 = e->ahp[0], h1 = e->ahp[1], da = e->ac.amp - a0, df = f - f0,
            qa = 0, qf = 0;
    FRAMES {
        ph += inc;
        p2 += i2;
        int32_t w = (int32_t)(ph >> 17) - 16384;
        if (ph < inc) {
            int32_t t = (int32_t)(ph / edge);
            t = ONE - cl(t, 0, ONE);
            w += m16(t, t) >> 1;
        } else if (ph > 0u - inc) {
            int32_t t = ONE - cl((int32_t)((0u - ph) / edge), 0, ONE);
            w -= m16(t, t) >> 1;
        }
        int32_t am = a0 + qa / BLK, c = f0 + qf / BLK;
        qa += da;
        qf += df;
        w = m16((w + ((int32_t)(p2 >> 17) - 16384)) * 5 / 8, am);
        lo += mq(c, ba);
        int32_t hi = w - lo - mq(q, ba);
        ba = cl(ba + mq(c, hi), -200000, 200000);
        int32_t y = mq(cl(lo, -60000, 60000), g) * 6;
        h0 += mq(y - h0, 1900);
        y -= h0;
        h1 += mq(y - h1, 1900);
        y -= h1;
        L[n] += y;
        R[n] += y;
    }
    e->ac.ph = ph;
    e->ph2 = p2;
    e->ac.lo = lo;
    e->ac.ba = ba;
    e->ahp[0] = h0;
    e->ahp[1] = h1;
}

enum { C_SMALL = 1, C_BASS, C_TONE, C_PLUCK, C_KICK, C_HARMONY, C_SOUND, KINDS = C_SOUND + 3 };

static void rebar(V2 *e) {
    for (int32_t i = 0; i < 15; i++)
        e->bn[i] = BP[e->low - 1][e->pat][i];
}

static const uint8_t USUAL[KINDS] = {0, 3, 4, 3, 16, 16, 8, 28, 28, 28};

enum { MAIN_ = 60, TOPS = LAYERS };

static int32_t part(const V2 *e, int32_t l, int32_t j, int32_t main) {
    static const uint8_t ROW[LAYERS + 1] = {0, 1, 2, 0, 0, 0, 4, 3}, FIT[4] = {3, 0, 1, 0};
    int32_t s = e->scene, kick = l == P_KICK, i = kick ? ENERGY : BRIGHT,
            off = e->knob[i] + e->gone[i] * 100 / ONE - HOME_[i][s];
    if (kick ? j > KICK_N : j > 7 || !SORT[ROW[l]][j].light)
        return 0;
    int32_t want = kick ? KICK[j - 1].want[s] : SORT[ROW[l]][j].want[s],
            x = want * (main ? 6 : 1) - (kick ? KICK[j - 1].heavy - 5 : SORT[ROW[l]][j].light - 5) * off / 7;
    if (want >= 98)
        return 0;
    if (kick && FIT[s]) {
        int32_t f = 2 * KICK[j - 1].heavy - SORT[P_BASS][sound_(e, P_BASS)].light - SORT[P_PAD][e->pad].light;
        x += f * f * FIT[s] / 4;
    }
    return exp2q(cl(-x * 1024 / 12, -8192, 3072)) >> 3;
}

SELDOM static int32_t drawn(V2 *e, int32_t l, int32_t not, int32_t main) {
    int32_t p[9], sum = 0, m = not;
    for (int32_t j = 1; j < 9; j++)
        sum += p[j] = j == not ? 0 : part(e, l, j, main);
    int32_t x = (int32_t)((lot(rnd(e)) >> 16) * (uint32_t)(sum >> 4) >> 12);
    for (int32_t j = 1; j < 9; j++)
        if (p[j]) {
            m = j;
            if ((x -= p[j]) < 0)
                break;
        }
    return m;
}

static int32_t homely(V2 *e, int32_t l) {
    uint8_t *home = &e->home[e->scene][l];
    if (!*home)
        *home = (uint8_t)drawn(e, l, 0, 1);
    return *home;
}

static int32_t lasts(V2 *e, int32_t l, int32_t usual) {
    int32_t h = homely(e, l), sum = 0, t;
    for (int32_t j = 1; j < 9; j++)
        sum += part(e, l, j, 0);
    t = h && sum ? part(e, l, h, 0) * 100 / sum : 100;
    if (t < MAIN_)
        t = MAIN_;
    t = usual * (50 + rn(e, 101)) * 2 * (sound_(e, l) == h ? t : 100 - t) / 10000;
    return t < 1 ? 1 : t;
}

static void beat_(V2 *e) {
    e->ksnd = (uint8_t)(homely(e, P_KICK) - 1);
    e->snare = (uint8_t)homely(e, P_SNARE);
    for (int32_t i = 0; i < 2; i++)
        e->beats[i] = (int8_t)lasts(e, i ? P_SNARE : P_KICK, USUAL[C_KICK]);
}

SELDOM static void topped(V2 *e) {
    e->top.to = (uint8_t)drawn(e, TOPS, 0, 0);
    e->top.wait = (int8_t)(6 + rn(e, 5));
}

static void anew(V2 *e, int32_t ms_) {
    int32_t t = tnow(e);
    for (int32_t j = 0; j < 14; j++)
        if (e->bed[j].on == 1) {
            int32_t z = t + rn(e, sec(ms_));
            if (z < e->bed[j].end || e->bed[j].end < t)
                e->bed[j].end = z;
        }
}

SELDOM static void enter(V2 *e) {
    int32_t s = e->goal;
    parting(e);
    for (int32_t i = 0; i < 4; i++)
        e->lv[i] = e->behind.lv[i];
    e->goal = e->scene;
    e->scene = (uint8_t)s;
    e->two = 1;
    e->was[0] = e->pad;
    e->was[1] = e->was[2] = e->plk;
    e->pad = (uint8_t)homely(e, P_PAD);
    e->plk = (uint8_t)homely(e, P_PLUCK);
    if (e->ctl[P_BASS][F_SOUND] < 0)
        e->nextlow = (uint8_t)homely(e, P_BASS);
    beat_(e);
    if (s == 1)
        topped(e);
    for (int32_t i = 0; i < 7; i++) {
        int32_t in = cl(e->mixin[i], 0, ONE), rest = in < ONE - in ? in : ONE - in;
        if (in >= ONE - in) {
            e->old[i] = e->slot[i];
            e->from[i] = e->goal;
        }
        e->slot[i] = (uint8_t)(REGION[s].kit[0] * 7 + i);
        e->mixin[i] = rest ? rest : -i * 6500;
    }
    anew(e, 960000 / e->bpm);
    e->moved = 0;
}

SELDOM static void arrive(V2 *e) {
    static const int16_t CA[4] = {0, 0, 10000, 32767};
    int32_t s = e->moved ? e->goal : e->scene;
    for (int32_t i = 0; i < 4; i++)
        e->k[i] = cl(e->knob[i] * 32767 / 100 + e->gone[i], 0, ONE);
    if (e->moved || e->trip) {
        if (e->moved)
            enter(e);
        if (e->nextlow) {
            e->low = e->nextlow;
            e->nextlow = 0;
            rebar(e);
        }
        e->of = (uint8_t)s;
        e->bx = e->bs.fade = ONE;
        e->lo2.bs.fade = 0;
        e->trip = e->two = 0;
        e->bpm = e->wbpm;
        e->ewant = echolen(e->bpm);
        e->pace = s == 1 ? ONE : 0;
        e->calm = CA[s];
        e->kgain = REGION[s].kgain;
        e->feel[0] = REGION[s].swing * 128;
        e->feel[1] = REGION[s].human * 128;
        for (int32_t i = 0; i < KICK_N; i++)
            e->kw[i] = i == e->ksnd ? ONE : 0;
        for (int32_t i = 0; i < 7; i++) {
            e->old[i] = e->slot[i];
            e->from[i] = (uint8_t)s;
            e->mixin[i] = ONE;
        }
        for (int32_t i = 0; i < 14; i++)
            e->bed[i].on = e->gr[i].on = 0;
        for (int32_t i = 0; i < 20; i++)
            e->hit[i].s = 0;
        for (int32_t i = 0; i < 8; i++)
            e->pl[i].on = 0;
        e->bs.a_to = e->bs.amp = e->bs.want = 0;
        for (int32_t i = 0; i < 3; i++)
            e->kd[i].v = e->sd[i & 1].v = 0;
        e->ac.a_to = e->ac.amp = 0;
        e->ac.mix = 0;
        move(e, TO_LIGHT);
        e->turn = 0;
        e->step = 0;
        e->next = 0;
        e->acc = 0;
        e->late = 0;
    }
    if (e->pace) {
        e->k[ENERGY] = push(e, 1, e->k[ENERGY]);
        e->k[TEXTURE] = push(e, 0, e->k[TEXTURE]);
    }
    starts(e, 1);
    if (e->roomv >= 0)
        e->wetv = e->roomv * 327;
    e->soon = 250;
    apply(e);
}

SELDOM static int32_t retone(V2 *e, int32_t l) {
    int32_t is = sound_(e, l), h = homely(e, l), out = is != h, m = out ? h : drawn(e, l, is, 0);
    if (out && rn(e, 100) < three(5, 15, 30, e->k[EVOLVE]))
        e->home[e->scene][l] = (uint8_t)(m = drawn(e, l, 0, 1));
    if (m == is)
        return out * 2;
    if (l == P_PAD)
        e->pad = (uint8_t)m;
    else if (l == P_PLUCK) {
        e->plk = (uint8_t)m;
        e->gkind = 0;
    } else if (l == P_BASS)
        e->nextlow = (uint8_t)m;
    else if (l == P_SNARE)
        e->snare = (uint8_t)m;
    else {
        int32_t x = e->kw[is - 1];
        e->kw[is - 1] = 0;
        e->ksnd = (uint8_t)(m - 1);
        e->kw[m - 1] += x;
    }
    return 1 + (out ? m != h : l == P_PAD);
}

SELDOM static void step_on(V2 *e, int32_t what) {
    int32_t s = e->scene;
    e->changes++;
    if (what == C_SMALL) {
        int32_t i = (int32_t)(e->changes * 3 / 2 % 7), id = 0, used = 1;
        for (int32_t n = 0; n < 20 && used; n++) {
            id = rn(e, 14);
            id = REGION[s].kit[id / 7] * 7 + id % 7;
            used = s != 3 && hat(id) != hat(e->slot[i]);
            for (int32_t j = 0; j < 7; j++)
                if (j != i && hat(e->slot[j]) == hat(e->slot[i]))
                    used = 0;
            for (int32_t j = 0; j < 7; j++)
                if (e->slot[j] == id || e->old[j] == id)
                    used = 1;
        }
        if (e->mixin[i] >= ONE) {
            e->old[i] = e->slot[i];
            e->slot[i] = (uint8_t)id;
            e->mixin[i] = 0;
            e->from[i] = (uint8_t)s;
        }
    } else if (what == C_BASS) {
        int32_t win = rn(e, 4), p = rn(e, 4), n = 0;
        BN t[15];
        for (int32_t i = 0; i < 15; i++)
            if (e->bn[i].v && e->bn[i].st >> 3 != win)
                t[n++] = e->bn[i];
        for (int32_t i = 0; i < 15 && n < 15; i++) {
            BN b = BP[e->low - 1][p][i];
            if (b.v && b.st >> 3 == win) {
                if (b.c == 2)
                    b.v = b.v * 7 / 10;
                t[n++] = b;
            }
        }
        for (int32_t i = 0; i < 15; i++) {
            if (i >= n)
                t[i].v = 0;
            e->bn[i] = t[i];
        }
    } else if (what == C_TONE) {
        static const uint8_t HO[5] = {H_PAD, H_BASS, H_HIGH, H_HATS, H_ROOM};
        int32_t h = HO[e->tones++ % 5], up = e->hue_to[h] ? e->hue_to[h] < 0 : rn(e, 2);
        e->hue_to[h] = (up ? 1 : -1) * ran(e, 24000, 32767);
    } else if (what == C_KICK) {
        e->pat = (uint8_t)((e->pat + 1 + rn(e, 3)) & 3);
    } else
        e->gkind = 0;
    if (what == C_PLUCK || what == C_BASS || what == C_SMALL) {
        uint16_t *q = &e->say[what == C_BASS ? Z_BASS : what == C_SMALL ? Z_HATS : Z_ACC][e->changes & 3];
        *q = (uint16_t)lot(*q + e->changes * 7919u);
        if (what == C_SMALL)
            q[4] = (uint16_t)lot(q[4] + e->changes * 7919u);
    }
}

static const uint8_t FREE[KINDS] = {0,          R_SOUNDS,  R_PATTERNS, R_TONE,   R_PATTERNS,
                                    R_PATTERNS, R_HARMONY, R_SOUNDS,   R_SOUNDS, R_SOUNDS};

static void later(V2 *e, int32_t k) {
    int32_t n = k >= C_SOUND ? lasts(e, k - C_SOUND, USUAL[k]) : USUAL[k] * (50 + rn(e, 101)) / 100;
    e->wait[k] = (int8_t)(n < 1 ? 1 : n);
}

SELDOM static void evolve(V2 *e, int32_t big) {
    int32_t can = 0, go = 0, near = 0, n = 0;
    for (int32_t i = 0; i < 4; i++)
        if (e->you->down[i])
            big = 0;
    for (int32_t k = 1; k < KINDS; k++) {
        if (e->frozen & FREE[k] || (k == C_HARMONY && e->notes) ||
            (k >= C_SOUND && e->ctl[k - C_SOUND][F_SOUND] >= 0))
            continue;
        can |= 1 << k;
        if (e->wait[k] > -120)
            e->wait[k]--;
        if (e->wait[k] <= 0 && (big || k < C_HARMONY))
            go |= 1 << k;
        if (k < C_HARMONY && (!near || e->wait[k] < e->wait[near]))
            near = k;
    }
    if (!go)
        go = near ? 1 << near : 0;
    if (go >> C_SOUND && can >> C_HARMONY & 1 && e->wait[C_HARMONY] <= 3)
        go |= 1 << C_HARMONY;
    while (!n && go >> C_SOUND) {
        int32_t k = 0;
        for (int32_t i = C_SOUND; i < KINDS; i++)
            if (go >> i & 1 && (!k || e->wait[i] < e->wait[k]))
                k = i;
        go &= ~(1 << k);
        n = retone(e, k - C_SOUND);
        later(e, k);
    }
    for (int32_t k = 1; k < C_HARMONY; k++)
        if (go >> k & 1) {
            step_on(e, k);
            later(e, k);
        }
    if (e->scene == 1 && !(e->frozen & R_SOUNDS) && --e->top.wait <= 0)
        topped(e);
    for (int32_t i = 0; i < 2; i++)
        if (!(e->frozen & R_SOUNDS) && --e->beats[i] <= 0) {
            int32_t l = i ? P_SNARE : P_KICK;
            retone(e, l);
            e->beats[i] = (int8_t)lasts(e, l, USUAL[C_KICK]);
        }
    if (can >> C_HARMONY & 1 && (go >> C_HARMONY & 1 || n > 1)) {
        harmony(e, n > 1);
        later(e, C_HARMONY);
    }
    for (int32_t i = 0; i < 2; i++) {
        int32_t l = rn(e, LAYERS);
        if (!(e->frozen & R_PATTERNS)) {
            e->off_to[l][LEV] = (int16_t)ran(e, -1500, 1500);
            e->off_to[l][ACT] = (int16_t)ran(e, -4900, 4900);
        }
        if (!(e->frozen & R_TONE))
            e->off_to[l][TON] = (int16_t)ran(e, -3600, 3600);
    }
}

STAGE static void plucks(V2 *e, int32_t *L, int32_t *R) {
    for (int32_t i = 0; i < 8; i++) {
        Pluck *p = &e->pl[i];
        if (!p->on || --p->wait > 0)
            continue;
        p->wait = 0;
        if (!p->n) {
            ltrig(e, P_PLUCK, 1);
            e->you->mix.at[P_PLUCK] = p->inc;
        }
        uint32_t inc = bent(e, P_PLUCK, p->inc), ph = p->ph;

        static const int16_t D[7][3] = {{0},           {620, 190, 40}, {230, 60, 14}, {500, 200, 30},
                                        {170, 75, 20}, {150, 60, 12},  {210, 90, 20}},
                             LV[7] = {0, 14500, 18400, 29500, 20400, 15000, 20000};
        int32_t a0 = p->a, b0 = p->b, c0 = p->c, y[BLK];
        p->a -= p->a / (D[p->type][0] * p->dec / 100) + 1;
        p->b -= p->b / (D[p->type][1] * p->dec / 100) + (p->b > 0);
        if (p->soft)
            p->c = 0;
        p->c -= p->c / D[p->type][2] + (p->c > 0);
        if (p->a < 90) {
            p->on = 0;
            continue;
        }
        int32_t at = p->n < 2 ? p->n : 2, da = p->a - a0, db = p->b - b0, dc = p->c - c0, qa = 0, qb = 0,
                qc = 0;
        p->n += p->n < 2;
        static const uint8_t OV[7][3] = {{1, 1, 1}, {1, 2, 3}, {4, 3, 5}, {1, 1, 1},
                                         {2, 1, 4}, {3, 2, 4}, {1, 1, 1}};
        const uint32_t ov = OV[p->type][p->ov];
#define EACH(f)                                                          \
    FRAMES {                                                             \
        int32_t a = a0 + qa / BLK, b = b0 + qb / BLK, c = c0 + qc / BLK; \
        ph += inc;                                                       \
        qa += da;                                                        \
        qb += db;                                                        \
        qc += dc;                                                        \
        y[n] = f;                                                        \
        (void)a;                                                         \
        (void)b;                                                         \
        (void)c;                                                         \
    }                                                                    \
    break
        switch (p->type) {
        case KEYS:
            EACH(m16(sine(ph + (uint32_t)(sine(ph * ov) * ((b * 5 >> 3) + 5000)) * 2u), a) * 3 / 4 +
                 by6(m16(sine(ph * 7u), c)) + by7(m16(sine(ph * 3u), b)));
        case MARIMBA:
            EACH(m16(sine(ph), a) * 3 / 4 + by3(m16(sine(ph * ov), b)) +
                 by5(m16(sine(ph * 9u + (ph >> 2)), c)));
        case METAL:
            EACH(m16(sine(ph + (uint32_t)(sine(ph * ov + (ph >> 1)) * (b + 6000)) * 4u), a) / 2 +
                 m16(sine(ph * 5u + (uint32_t)(sine(ph * 7u) * b)), c) / 4);
        case STRING: {
            uint32_t per = 0xFFFFFFFFu / (p->inc >> 8) - 73, w = p->w, len = p->len;
            int32_t frac = (int32_t)((256 - (per & 255)) & 255), lp = p->lp;
            int16_t *s = p->s;
            FRAMES {
                uint32_t j = w + 1u == len ? 0u : w + 1u;
                int32_t v = s[w] + (((s[j] - s[w]) * frac) >> 8);
                lp += ((v - lp) * 25500) >> 15;
                s[w] = sat(m16(lp, 32640));
                w = j;
                y[n] = m16(v * 2, a0 + qa / BLK);
                qa += da;
            }
            ph += inc * BLK;
            p->w = (uint16_t)w;
            p->lp = lp;
            break;
        }
        case HOLLOW:
            EACH(m16(sine(ph), a) * 3 / 4 + m16(sine(ph * 3u) + sine(ph * 5u) / 3, b) / 4);
        default:
            EACH(m16(sine(ph + (uint32_t)(sine(ph * ov) * (b * 5 >> 2)) * 2u), a) * 3 / 4);
        }
        p->ph = ph;
        int32_t lv = LV[p->type], v = p->v, pl = 1000 - p->pan, pr = 1000 + p->pan;

        if (at < 2)
            FRAMES y[n] = mq(mq(m16(y[n], lv), v), at * 16384 + n * 512) * 3;
        else
            FRAMES y[n] = mq(mq(m16(y[n], lv), v), ONE) * 3;
        if (p->soft) {
            int32_t r0 = p->rise, dr;
            p->rise += (ONE - r0) / p->soft;
            dr = p->rise - r0;
            FRAMES y[n] = mq(y[n], r0 + dr * n / BLK);
        }
        FRAMES {
            L[n] += by1000(y[n] * pl);
            R[n] += by1000(y[n] * pr);
        }
    }
}

typedef struct {
    uint32_t p, s;
    int32_t b, d, g;
} Osc;

STAGE static void two(int32_t *o, const Osc *x) {
    uint32_t p = x[0].p, s = x[0].s, p2 = x[1].p, s2 = x[1].s;
    const int16_t *t = SINE;
    int32_t *z = o + BLK;
    int32_t b = mq(x[0].b, x[0].g), d = (mq(x[0].b + x[0].d * BLK, x[0].g) - b) / BLK,
            b2 = mq(x[1].b, x[1].g), d2 = (mq(x[1].b + x[1].d * BLK, x[1].g) - b2) / BLK;
#define LOUD(b, d) ((b) > (b) + (d) * BLK ? (b) : (b) + (d) * BLK)
#define TWICE(SUM)                            \
    KEEP(p) KEEP(p2) KEEP(b) KEEP(b2) p += s; \
    b += d;                                   \
    p2 += s2;                                 \
    b2 += d2;                                 \
    *o++ += SUM;
    if (LOUD(b, d) < 32768 << 4 && LOUD(b2, d2) < 32768 << 4)
        do {
            TWICE((t[p >> 22] * (b >> 4) + t[p2 >> 22] * (b2 >> 4)) >> 14)
            TWICE((t[p >> 22] * (b >> 4) + t[p2 >> 22] * (b2 >> 4)) >> 14)
        } while (o != z);
    else
        do {
            TWICE(mq(t[p >> 22], b >> 3) + mq(t[p2 >> 22], b2 >> 3))
        } while (o != z);
}

STAGE static void partials(V2 *e, Bed *v, int32_t g, int32_t *L, int32_t *R) {
    static const uint16_t RT[PART] = {31, 47, 71, 59, 97, 83, 113, 67, 127, 103};
    uint32_t t = e->tick;
    uint32_t inc = bent(e, P_PAD, P(e, v->midi)), i0 = inc - (inc >> 10), i1 = inc + (inc >> 10);
    int32_t hz = (int32_t)(inc / 178957u),
            w = 16384 + (sine(t * 700000u + (uint32_t)v->lane * 300000000u) >> 1), F1 = 330 + mq(420, w),
            F2 = 850 + mq(900, ONE - w);
    Osc x[2][2];
    for (int32_t n = 0; n < PART; n++) {
        int32_t s = 16384 + (sine(t * (RT[n] * 9000u) + (uint32_t)(n * 7 + v->lane * 3) * 400000000u) >> 1),
                a;
        if (v->pad == DRIFT)
            a = n ? mq(mq(s, s), 40000) / (n + 1) + 700 : 19000;
        else {
            int32_t f = hz * (n + 1), d = f - F1, d2 = f - F2;
            d = (d < 0 ? -d : d) * 256 / 140;
            d2 = (d2 < 0 ? -d2 : d2) * 256 / 200;
            d = cl(d, 0, 2000);
            d2 = cl(d2, 0, 2000);
            a = 2200 / (n + 1) + 20000 * 256 / (256 + (d * d >> 8)) + 9000 * 256 / (256 + (d2 * d2 >> 8));
            a = mq(a, 20000 + mq(12000, s));
        }
        a = mq(mq(a, lit(e, hz * (n + 1))), g);
        int32_t b = v->pa[n] << 6, d = ((a << 6) - b) / BLK,
                q = sine((uint32_t)n * 1300000000u + t * 400000u) * 6 / 10,
                gl = ONE - (n ? (q > 0 ? q : 0) : 0), gr = ONE - (n ? (q < 0 ? -q : 0) : 0);
        v->pa[n] = a;
        uint32_t p0 = v->ph[0] * (uint32_t)(n + 1) + (uint32_t)n * 900000000u,
                 p1 = v->ph[1] * (uint32_t)(n + 1) + (uint32_t)n * 500000000u, s0 = i0 * (uint32_t)(n + 1),
                 s1 = i1 * (uint32_t)(n + 1);
        x[0][n & 1] = (Osc){p0, s0, b, d, gl};
        x[1][n & 1] = (Osc){p1, s1, b, d, gr};
        if (n & 1) {
            two(L, x[0]);
            two(R, x[1]);
        }
    }
    v->ph[0] += i0 * BLK;
    v->ph[1] += i1 * BLK;
}

static void living(V2 *e) {
    starts(e, 0);
    static const uint8_t BARS[LAYERS] = {19, 13, 23, 31, 11, 15, 27};
    uint32_t sp = (uint32_t)pulse(e);
    for (int32_t l = 0; l < LAYERS; l++) {
        if (!(e->frozen & R_TONE))
            e->osc[l] += 1048576u / BARS[l] * sp;
        for (int32_t p = 0; p < 3; p++)
            e->off[l][p] = (int16_t)(e->off[l][p] + (e->off_to[l][p] - e->off[l][p]) / 10);
    }
}

static int32_t turning(const V2 *e) {
    return !flows(e) && !e->trip && !e->moved && e->nextlow && e->nextlow != e->low && (e->step & 15) >= 14;
}

static Look *bassof(V2 *e, int32_t second) {
    return !e->two ? 0 : (second ? e->lo2.of : e->of) != e->scene ? &e->behind : &e->ahead;
}

static int32_t onekick(V2 *e, int32_t *on) {
    int32_t bar = (int32_t)(e->step & 15), t = cl(e->trip + bar, 0, TRIP),
            x = cl((TRIP - e->trip) * ONE / (TRIP - 12), 0, ONE), v[2];
    *on = t <= TRIP / 2 + 2;
    for (int32_t i = 0; i < 2; i++) {
        Look *q = i ? &e->ahead : &e->behind;
        wear(e, q);
        v[i] = mq(kickloud(e), lit(e, KICK[e->ksnd].hz));
        wear(e, q);
        v[i] =
            v[i] < 200 ? 0 : v[i] * (q->lv[2] >> 6) / 352 * (q->ksnd < SOFT ? 192 + mq(160, q->pace) : 128);
    }
    int32_t a = v[0], b = v[1];
    if (a < 4096) {
        *on = 1;
        return x;
    }
    if (b < 4096) {
        *on = 0;
        return ONE - x;
    }
    int32_t lo = -6144, hi = 6144;
    for (int32_t i = 0; i < 12; i++) {
        int32_t m = (lo + hi) / 2;
        if ((int64_t)a * exp2q(m) >> 15 < b)
            lo = m;
        else
            hi = m;
    }
    return *on ? exp2q(-lo * (ONE - x) / ONE) : exp2q(lo * x / ONE);
}

static void sixteenth(V2 *e) {
    static const uint8_t ET[4] = {6, 8, 12, 18};
    wander(e);
    glide(e);
    sweep(e);
    living(e);
    int32_t d = e->wbpm - e->bpm;
    if (e->trip > 1 && e->bfrom) {
        int32_t x = cl(e->trip - 12, 0, TRIP - 12) * ONE / (TRIP - 12);
        e->bpm = e->wbpm + mq(e->bfrom - e->wbpm, x);
    } else if (d)
        e->bpm += d > 0 ? (d + 7) / 8 : -((7 - d) / 8);
    e->kgain += level_(e, e->kgain, REGION[e->scene].kgain, 24, HEAVY);
    int32_t el = echolen(e->bpm);
    if (e->hecho >= 0) {
        el = 60000 / e->bpm * ET[e->hecho];
        while (el > 9600)
            el /= 2;
    }
    if (!d && el != e->elen)
        e->ewant = el;
    if (e->moved && !(e->step & 3)) {
        if (tnow(e) - e->rest < sec(500))
            e->trip += 4;
        else
            enter(e);
    }
    if (!(e->step & (e->trip ? 7 : 15)) && !e->moved && e->trip < 90 &&
        (!(e->trip || flows(e)) || e->bx == ONE)) {
        if ((e->nextlow && e->nextlow != e->low) || (e->trip && e->of != e->scene)) {
            if (!e->nextlow)
                e->nextlow = e->low;
            if (e->trip || flows(e))
                handover(e);
            e->low = e->nextlow;
            rebar(e);
        }
        e->nextlow = 0;
        e->of = e->scene;
    }
    if (turning(e)) {
        e->bs.a_to = 0;
        e->bs.want = 0;
        e->bs.ak = tc(45);
    }
    {
        int32_t left = e->trip ? cl(e->trip - (e->of == e->scene ? 8 : 40), 1, TRIP) : TRIP,
                by = (ONE - e->bx) / left + 1;
        if (by < 600)
            by = 600;
        if (crossing(e))
            by = ONE / (e->haste ? 6 : 24) + 1;
        e->bx = cl(e->bx + by, 0, ONE);
    }
    if (e->notes)
        e->turn = 0;
    if (e->turn && !e->soon && !e->moved && !(e->step & (e->trip || barred(e) ? 15 : 3)) && e->trip < 80) {
        e->turn = 0;
        e->haste = 16;
        move(e, TO_LIGHT);
    }
    if (!(e->step & 15)) {
        int32_t d = e->spread_to - e->spread;
        e->spread = (int16_t)(d < 8 && d > -8 ? e->spread_to : e->spread + d / 8);
        int32_t at = (int32_t)(e->step >> 4), every = every_(e);
        if (at % every == 0)
            evolve(e, !(at & 3) && !e->moved && !e->trip);
    }
    if (e->now && !(e->step & 3) && !e->moved && !e->trip) {
        e->now = 0;
        e->haste = 16;
        int32_t l = C_SOUND + rn(e, 3);
        e->wait[l] = -120;
        e->wait[C_HARMONY] = 0;
        evolve(e, 1);
    }
    for (int32_t i = 0; i < 5; i++)
        e->hue[i] += (e->hue_to[i] - e->hue[i]) / (period(e) / 4);
    e->btone = e->hue[H_BASS] * (e->hue[H_BASS] > 0 ? 55 : 32) / 128;
    e->arc = mq(e->hue[H_PAD], 4600);
    int32_t s = e->ctl[P_PAD][F_SOUND];
    if (s >= 0)
        e->pad = (uint8_t)(s + 1);
    s = e->ctl[P_PLUCK][F_SOUND];
    if (s >= 0)
        e->plk = BYHAND[s];
    if (!(e->step & 3))
        e->bph = 1u << 30;
    bed(e);
    if (e->pad == CLOUD || (e->trip && e->was[0] == CLOUD))
        grains(e);
    kickmix(e);
    if (e->two) {
        int32_t on, g = onekick(e, &on);
        Look *q = on ? &e->ahead : &e->behind;
        e->kof = (uint8_t)on;
        wear(e, q);
        kicks(e, g, q);
        wear(e, q);
    } else
        kicks(e, ONE, 0);
    small(e);
    if (e->two) {
        for (int32_t i = 0; i < 2; i++) {
            Look *q = i ? &e->ahead : &e->behind;
            int32_t x = share_(e, WHOLE), y = share_(e, HEAVY);
            if (!i) {
                x = ONE - x;
                y = ONE - y;
            }
            wear(e, q);
            if (e->pace > 300 && x > 300)
                techno(e, x, q);
            if (y > 300)
                snare(e, y, q);
            wear(e, q);
        }
    } else {
        if (e->pace > 300)
            techno(e, e->pace, 0);
        snare(e, ONE, 0);
    }
    if (!turning(e)) {
        Look *q = bassof(e, 0);
        if (q)
            wear(e, q);
        newbass(e);
        if (q)
            wear(e, q);
    }
    if (e->bx < ONE && !crossing(e)) {
        Look *q = bassof(e, 1);
        other(e);
        if (q)
            wear(e, q);
        newbass(e);
        if (q)
            wear(e, q);
        other(e);
    }
    accents(e);
    apply(e);
    e->step++;
    if (e->haste)
        e->haste--;
}

static void byhand(V2 *e) {
    if (!e->soon)
        return;
    e->soon--;
    if (e->hflt[0] >= 0)
        e->cutv = near(e->cutv, e->hflt[0] * 327, 12);
    if (e->hflt[1] >= 0)
        e->resv = near(e->resv, e->hflt[1] * 327, 12);
    e->hpv = near(e->hpv, e->hflt[2] > 0 ? e->hflt[2] * 327 : 0, 12);
    if (e->soon & 3)
        return;
    for (int32_t i = 0; i < 4; i++)
        if (e->hand >> i & 1)
            nearer(e, i, 12);
    balance(e);
    if (!e->soon)
        e->hand = 0;
    if (e->roomv >= 0) {
        e->wetv = near(e->wetv, e->roomv * 327, 8);
        ring(e);
    }
    apply(e);
}

#include "play.h"
#include "render.h"

QUICK int32_t soft(int32_t x) {
    x = cl(x, -28500, 28500);
    return x - m16(m16(m16(x, x), x), 14440);
}

static int32_t swung(const V2 *e) {
    return e->step & 1 ? 11250 / e->bpm * swing(e) * 45 / 10000 : 0;
}

STAGE static void next32(V2 *e) {
    e->hl[0] = e->hl[BLK];
    e->hr[0] = e->hr[BLK];
    int32_t run = e->playing || e->mg > 0, edge = 0;
    if (e->playing && --e->next <= 0) {
        you_tick(e, edge = 1);
        if (!(e->late = swung(e)))
            sixteenth(e);
        e->acc += 11250;
        e->next = e->acc / e->bpm;
        e->acc %= e->bpm;
    } else if (e->playing && e->late && !--e->late)
        sixteenth(e);
    if (!edge)
        you_tick(e, 0);
    byhand(e);
    if (e->fade < 32767)
        e->fade = cl(e->fade + 40, 0, 32767);
    block(e, e->hl + 1, e->hr + 1);
    if (run)
        e->tick++;
}

static int32_t loudness(const V2 *e) {
    return e->fade * 9 / 8;
}

void v2_run(V2 *e, int16_t *lr, uint32_t frames) {
    for (uint32_t f = 0; f < frames; f++) {
        if (e->have >= 2 * BLK) {
            next32(e);
            e->have = 0;
        }
        uint32_t i = e->have >> 1;
        int32_t l, r;
        if (e->have & 1) {
            l = e->hl[i + 1];
            r = e->hr[i + 1];
        } else {
            l = (e->hl[i] + e->hl[i + 1]) >> 1;
            r = (e->hr[i] + e->hr[i + 1]) >> 1;
        }
        e->have++;
        int32_t vol = loudness(e);
        lr[2 * f] = (int16_t)soft(mq(l >> 3, vol));
        lr[2 * f + 1] = (int16_t)soft(mq(r >> 3, vol));
    }
}

STAGE void v2_run44(V2 *e, int32_t *out, uint32_t frames) {
    int32_t vol = loudness(e);
    for (uint32_t f = 0; f < frames; f++) {
        if (e->at44 >= BLK << 16) {
            next32(e);
            e->at44 -= BLK << 16;
            vol = loudness(e);
        }
        uint32_t i = e->at44 >> 16;
        int32_t t = (int32_t)(e->at44 & 65535) >> 1, l = e->hl[i] + mq(e->hl[i + 1] - e->hl[i], t),
                r = e->hr[i] + mq(e->hr[i + 1] - e->hr[i], t);
        out[2 * f] += soft(mq(l >> 3, vol));
        out[2 * f + 1] += soft(mq(r >> 3, vol));
        e->at44 += 35666;
    }
}

SELDOM void w_init(V2 *e, You *y, uint32_t scene, uint32_t seed, const int32_t knob[4]) {
    static const int16_t CA[4] = {0, 0, 10000, 32767}, WE[4] = {18300, 4600, 14000, 21600};
    uint8_t *z = (uint8_t *)e;
    for (uint32_t i = 0; i < sizeof *e; i++)
        z[i] = 0;
    CLEAR(W.ear);
    e->you = y;
    e->bent = 4095;
    scene &= 3;
    e->scene = e->goal = (uint8_t)scene;
    e->bpm = e->wbpm = REGION[scene].bpm;
    e->elen = echolen(e->bpm);
    e->kgain = REGION[scene].kgain;
    e->tune = 65536;
    e->hroot = e->hcolour = e->roomv = e->hecho = e->hback = e->hspin = e->hswing = e->hhuman = -1;
    e->playing = 1;
    e->eg = e->bx = e->bs.fade = ONE;
    e->heard = PADFULL * 64;
    e->ear[0].high = PADFULL * 35;
    e->even = 8192;
    e->open = 576;
    for (int32_t i = 1; i < C_SOUND; i++)
        later(e, i);
    e->duck = 32767;
    e->have = 2 * BLK;
    e->at44 = BLK << 16;
    for (int32_t i = 0; i < LAYERS; i++)
        for (int32_t j = 0; j < 4; j++)
            e->ctl[i][j] = -1;
    for (int32_t i = 0; i < 7; i++) {
        e->slot[i] = e->old[i] = (uint8_t)(REGION[scene].kit[0] * 7 + i);
        e->from[i] = (uint8_t)scene;
        e->mixin[i] = ONE;
    }
    for (int32_t i = 0; i < 4; i++) {
        w_knob(e, (uint32_t)i, knob[i]);
        e->k[i] = knob[i] * 32767 / 100;
        e->sway[i + 4].t = -WAY;
        e->sway[i + 4].pace = 13;
    }
    e->rng = seed * 2654435761u + 77u;
    if (!e->rng)
        e->rng = 1;
    for (int32_t i = 0; i < 9; i++)
        rnd(e);
    for (int32_t i = 0; i < 16; i++)
        e->say[i >> 2][i & 3] = (uint16_t)lot(e->rng + (uint32_t)i);
    e->of = (uint8_t)scene;
    e->nrng = e->rng ^ 0x5bd1e995u;
    if (!e->nrng)
        e->nrng = 1;
    e->root = (uint8_t)rn(e, 12);
    e->calm = CA[scene];
    e->spread = e->spread_to = (int16_t)rn(e, 257);
    e->pad = (uint8_t)homely(e, P_PAD);
    e->plk = (uint8_t)homely(e, P_PLUCK);
    e->low = (uint8_t)homely(e, P_BASS);
    e->colour = SPARSE;
    e->past[0] = e->past[1] = e->was_home = 99;
    move(e, TO_LIGHT);
    e->pat = (uint8_t)rn(e, 4);
    uint32_t a = 0;
    for (int32_t i = 0; i < 8; i++) {
        e->at[i] = (uint16_t)a;
        a += HL[i];
    }
    rebar(e);
    starts(e, 1);
    apply(e);
    if (scene == 1) {
        topped(e);
        e->top.is = NONE;
        e->pace = ONE;
        e->k[ENERGY] = push(e, 1, e->k[ENERGY]);
        e->k[TEXTURE] = push(e, 0, e->k[TEXTURE]);
    }
    for (int32_t i = 0; i < 4; i++)
        e->hflt[i] = -1;
    e->cutv = e->k[BRIGHT];
    e->decv = 15000;
    for (uint32_t l = 0; l < LAYERS; l++)
        e->osc[l] = seed * 2654435761u + l * 613566757u;
    beat_(e);
    e->kw[e->ksnd] = ONE;
    for (int32_t i = C_SOUND; i < KINDS; i++)
        later(e, i);
    e->feel[0] = REGION[scene].swing * 128;
    e->feel[1] = REGION[scene].human * 128;
    e->calm = CA[scene];
    e->wetv = WE[scene];
    ring(e);
}

void w_scene(V2 *e, uint32_t s) {
    s &= 3;
    if (s != e->scene || e->moved) {
        e->trip = (uint8_t)(TRIP + (-(int32_t)(e->step & 3) & 3));
        e->bfrom = e->bpm;
    }
    if (!e->tempo)
        e->wbpm = REGION[s].bpm;
    if (s == e->scene) {
        e->moved = 0;
        return;
    }
    e->goal = (uint8_t)s;
    e->moved = 1;
    e->rest = tnow(e);
}

SELDOM void w_ctl(V2 *e, uint32_t l, uint32_t f, int32_t v) {
    if (l >= LAYERS || f > 3 || e->ctl[l][f] == v)
        return;
    static const int8_t TOP[LAYERS] = {5, 7, 4, 8, 3, 3, 2};
    if (f == F_SOUND && v >= TOP[l])
        return;
    if (f == F_LEVEL && l == P_BASS && v >= 0 && e->livel[l] > 300) {
        int32_t to = v * v * 32767 / 10000, q = cl(to * 64 / (e->livel[l] / 16), 0, 4096);
        e->bs.a_to = cl((e->bs.a_to >> 4) * q >> 6, 0, 42000);
        e->bs.v = cl((e->bs.v >> 4) * q >> 6, 0, 42000);
        e->bs.ak = tc(30);
        e->livel[l] = to;
    }
    e->ctl[l][f] = (int16_t)cl(v, -1, 100);
    e->soon = 250;
    if (f != F_SOUND)
        return;
    if (l == P_BASS) {
        static const uint8_t BS[4] = {ROLL, GROWL, SUB, EDGE};
        e->nextlow = (uint8_t)(v < 0 ? homely(e, P_BASS) : BS[v]);
        if (e->nextlow == e->low)
            e->nextlow = 0;
    }
    if (l == P_PAD) {
        if (v < 0)
            e->pad = (uint8_t)homely(e, P_PAD);
        else
            e->pad = (uint8_t)(v + 1);
        anew(e, 2500);
        e->haste = 16;
    }
    if (l == P_PLUCK && v < 0)
        e->plk = (uint8_t)homely(e, P_PLUCK);
}

SELDOM void w_harm(V2 *e, uint32_t what, int32_t v) {
    int32_t t = tnow(e);
    if (what == 0) {
        if (v != e->hroot) {
            e->hroot = (int16_t)cl(v, -1, 11);
            e->turn = 1;
        }
    } else if (what == 1) {
        if (v != e->hcolour) {
            e->hcolour = (int16_t)cl(v, -1, COLOURS - 1);
            e->turn = 1;
        }
    } else if (what == 12)
        e->hecho = (int16_t)cl(v, -1, 3);
    else if (what == 13)
        e->hback = (int16_t)cl(v, -1, 100);
    else if (what == 14)
        e->hspin = (int16_t)cl(v, -1, 100);
    else if (what == 15)
        e->hswing = (int16_t)cl(v, -1, 100);
    else if (what == 16)
        e->hhuman = (int16_t)cl(v, -1, 100);
    else if (what == 17)
        e->now = 1;
    else if (what == 19) {
        e->bent = (uint16_t)v;
        e->soon = 250;
    } else if (what == 18) {
        for (int32_t i = 0; i < 4; i++)
            if ((v ^ e->roam) >> i & 1)
                w_knob(e, (uint32_t)i, e->knob[i]);
        e->roam = (uint8_t)(v & 15);
    } else if (what >= 8 && what < 12) {
        e->hflt[what - 8] = (int16_t)cl(v, -1, 100);
        e->soon = 250;
    } else if (what == 4) {
        e->tempo = v >= 0;
        e->wbpm = v < 0 ? REGION[e->moved ? e->goal : e->scene].bpm : cl(v, 40, 160);
    } else if (what == 5) {
        e->roomv = (int16_t)cl(v, -1, 100);
        e->soon = 250;
    } else if (what == 6)
        e->frozen = (uint8_t)v;
    else if (what == 7) {
        if (v && !e->playing && !e->mg)
            arrive(e);
        e->playing = v != 0;
    } else if (what == 3) {
        uint16_t old = e->notes, now = (uint16_t)(v & 4095);
        if (old == now)
            return;
        if (!now) {
            e->notes = 0;
            e->turn = 1;
            return;
        }
        uint16_t was = old;
        if (!was)
            for (int32_t i = 0; i < 12; i++)
                if (inpool(e, i))
                    was |= (uint16_t)(1 << i);
        e->notes = now;
        int32_t add = now & ~was;
        if (add) {
            int32_t n = 0;
            while (!(add >> n & 1))
                n++;
            e->fresh = (uint8_t)(n + 1);
        }
        if (!inpool(e, e->tonic)) {
            int32_t best = -1;
            for (int32_t i = 11; i >= 0; i--)
                if (now >> i & 1) {
                    int32_t c =
                        (now >> (i + 7) % 12 & 1) * 2 + (now >> (i + 3) % 12 & 1) + (now >> (i + 4) % 12 & 1);
                    if (c >= best) {
                        best = c;
                        e->tonic = (uint8_t)(i < 9 ? 36 + i : 24 + i);
                    }
                }
        }
        e->haste = 16;
        int32_t one = e->fresh != 0;
        for (int32_t i = 0, q = rn(e, 14); i < 14; i++) {
            Bed *b = &e->bed[(q + i) % 14];
            if (b->on != 1)
                continue;
            int32_t go = !inpool(e, b->midi) || (!b->lane && b->midi != e->tonic);
            if (!go && one && b->lane) {
                go = 1;
                one = 0;
            }
            if (go) {
                int32_t z = t + rn(e, sec(600));
                if (z < b->end)
                    b->end = z;
            }
        }
    }
}

void w_tune(V2 *e, int32_t hz) {
    uint32_t to = (uint32_t)(cl(hz, 400, 480) * 65536 / 440), was = e->tune;
    if (to == was)
        return;
    e->tune = to;
    for (int32_t i = 0; i < 14; i++)
        for (int32_t j = 0; j < 4; j++)
            e->bed[i].inc[j] = (uint32_t)((uint64_t)e->bed[i].inc[j] * (to * 256u / (was >> 8)) >> 16);
    e->bs.to = (int32_t)((uint64_t)(uint32_t)e->bs.to * (to * 256u / (was >> 8)) >> 16);
}

void w_key(V2 *e, int32_t m, int32_t on) {
    you_key(e, m, on);
}

void w_hold(V2 *e, int32_t on) {
    e->you->hold = on != 0;
    if (!on)
        you_release(e->you);
}

void w_rec(V2 *e) {
    rec(e, e->you);
}

void w_unrec(V2 *e, int32_t all) {
    unrec(e->you, all);
}

void w_layer(V2 *e, uint32_t l, uint32_t i, int32_t v) {
    if (l >= LAYERS || i >= M_N)
        return;
    int32_t q = (int32_t)i >= M_L1 ? ((int32_t)i - M_L1) % 6 : -1, top = i == M_TYPE ? 2
                                                                         : q == 2    ? 5
                                                                         : q == 3    ? 4
                                                                         : q == 4    ? 7
                                                                                     : 100;
    e->you->mix.p[l][i] = (int16_t)cl(v, q >= 0 ? 0 : -1, top);
    if (i >= M_A && i <= M_R && !e->you->mix.stage[l]) {
        e->you->mix.stage[l] = 2;
        e->you->mix.env[l] = ONE;
    }
}

SELDOM void w_param(V2 *e, uint32_t pr, uint32_t i, int32_t v) {
    static const uint8_t TOP[K_N] = {
        [K_VOICE] = 3, [K_LFO + 2] = 5, [K_LFO + 3] = 5, [K_LFO + 6] = 5, [K_LFO + 7] = 5, [K_ARP] = 7,
        [K_STEP] = 9,  [K_OCT] = 3,     [K_REPEAT] = 3,  [K_MONO] = 2,    [K_FIT] = 1,     [K_FTYPE] = 3,
        [K_DTIME] = 7, [K_SYNC1] = 7,   [K_FREE1] = 1,   [K_SYNC2] = 7,   [K_FREE2] = 1};
    if (pr > 5 || i >= K_N)
        return;
    You *y = e->you;
    v = cl(v, 0, TOP[i] ? TOP[i] : 100);
    if ((int32_t)pr == y->cur &&
        ((i == K_ARP && !v != !y->key[pr][i]) || (i == K_MONO && !v != !y->key[pr][i]))) {
        quiet(y, -1, 0);
        for (int32_t m = 0; m < 128; m++)
            if (bit(y->down, m))
                recoff(y, m);
        y->key[pr][i] = (int16_t)v;
        if (!y->key[pr][K_ARP] && i == K_ARP)
            for (int32_t j = 0; j < y->nord; j++)
                noteon(e, y, y->ord[j], -1);
        return;
    }
    y->key[pr][i] = (int16_t)v;
    y->walk = 60;
}

void w_preset(V2 *e, uint32_t pr) {
    if (pr < 6)
        e->you->cur = (int32_t)pr;
}

SELDOM void w_loaded(V2 *e) {
    You *y = e->you;
    if (y->takes > TAKES || y->n > EVENTS || !y->len || y->len > MAXBARS) {
        y->takes = y->len = 0;
        y->n = 0;
    }
    for (int32_t i = 0; i < y->n; i++)
        y->ev[i].on = (uint16_t)(y->ev[i].on % (y->len * 4096));
    for (int32_t i = 0; i < TAKES; i++)
        if (y->pr[i] > 5)
            y->pr[i] = 0;
    y->lp = 0;
    y->state = y->takes ? Y_PLAY : Y_EMPTY;
}

static int32_t root2(int32_t v) {
    int32_t r = 0;
    while ((r + 1) * (r + 1) <= v)
        r++;
    return r;
}

SELDOM int32_t w_curve(int32_t j, int32_t s, int32_t at) {
    return (smooth(CURVE[cl(j, 0, 2)][s & 3], 5, cl(at, 0, 100) * 32767 / 100) * 1000 + 16384) / ONE;
}

SELDOM void w_read(V2 *e, int32_t *o) {
    You *y = e->you;
    int32_t n = 0, pool = 0;
    for (int32_t i = 0; i < 12; i++)
        if (inpool(e, i))
            pool |= 1 << i;
    static const uint8_t BN_[5] = {0, 2, 0, 3, 1};
    o[n++] = e->playing;
    o[n++] = e->bpm;
    o[n++] = pool;
    o[n++] = e->tonic % 12;
    o[n++] = 0;
    o[n++] = 0;
    o[n++] = (e->wetv * 100 + 16384) / ONE;
    o[n++] = e->beatp * 100 / ONE;
    e->beatp = 0;
    o[n++] = (int32_t)e->changes;
    o[n++] = e->colour;
    int32_t at_ = 0;
    while (at_ < 6 && BYHAND[at_] != e->plk)
        at_++;
    for (int32_t i = 0; i < 6; i++) {
        int32_t s = i == P_PAD     ? e->pad - 1
                    : i == P_PLUCK ? at_
                    : i == P_BASS  ? BN_[e->low]
                    : i == P_KICK  ? e->ksnd
                                   : -1;
        o[n++] = root2(e->livel[i] * 10000 / ONE);
        o[n++] = (ton(e, i) * 100 + 16384) / ONE;
        o[n++] = e->ctl[i][F_SOUND] >= 0 ? e->ctl[i][F_SOUND] : s;
        o[n++] = (raw(e, i) * 100 + 16384) / ONE;
    }
    int32_t L = y->state == Y_REC ? (y->want ? y->want : y->lp / (16 * SIXT) + 1) : y->len;
    o[n++] = y->state;
    o[n++] = L ? y->lp / 16 * 1000 / (L * SIXT) : 0;
    o[n++] = L;
    o[n++] = y->takes;
    o[n++] = y->msg;
    o[n++] = y->msgv;
    o[n++] = (int32_t)y->msgn;
    o[n++] = (int32_t)y->gen;
    o[n++] = y->n;
    for (int32_t s = 0; s < 2; s++) {
        uint32_t b[4] = {0};
        for (int32_t i = 0; i < VOICES_N; i++)
            if (y->v[i].on && y->v[i].src == s && y->v[i].stage < 3)
                b[y->v[i].m >> 5] |= 1u << (y->v[i].m & 31);
        for (int32_t i = 0; i < 4; i++)
            o[n++] = (int32_t)b[i];
    }
    const int32_t f[4] = {e->cutv, e->resv, e->hpv, e->motv};
    for (int32_t i = 0; i < 4; i++)
        o[n++] = (f[i] * 100 + 16384) / ONE;
    o[n++] = root2(e->livel[P_SNARE] * 10000 / ONE);
    o[n++] = (ton(e, P_SNARE) * 100 + 16384) / ONE;
    o[n++] = e->ctl[P_SNARE][F_SOUND] >= 0 ? e->ctl[P_SNARE][F_SOUND] : e->snare == SNARE;
    o[n++] = (raw(e, P_SNARE) * 100 + 16384) / ONE;
    for (int32_t l = 0; l < LAYERS; l++) {
        o[n++] = (lcut(e, l) * 100 + 16384) / ONE;
        o[n++] = (lres(e, l) * 100 + 16384) / ONE;
        o[n++] = (lwet(e, l) * 100 + 16384) / ONE;
        o[n++] = ldrive(e, l);
        o[n++] = cl(lecho(e, l) / 655, 0, 100);
    }
    for (int32_t l = 0; l < LAYERS; l++)
        o[n++] = (int32_t)y->mix.trig[l];
    for (int32_t l = 0; l < LAYERS; l++)
        o[n++] = (int32_t)y->mix.at[l];
    int32_t held = 0;
    for (int32_t i = 0; i < 14; i++)
        if (e->bed[i].on == 1 && e->bed[i].to > 0)
            held |= 1 << e->bed[i].midi % 12;
    o[n++] = held;
    o[n++] = swing(e);
    o[n++] = human(e);
    o[n++] = (int32_t)(e->step & 15);
    for (int32_t i = 0; i < 4; i++)
        o[n++] =
            (e->trip && e->playing ? e->glid[i] - (i == BRIGHT ? mq(e->arc, cl(e->glid[i] * 3, 0, ONE)) : 0) -
                                         e->knob[i] * 32767 / 100
                                   : e->gone[i]) *
            25600 / ONE;
}

void you_reset(You *y) {
    you_init(y);
}
