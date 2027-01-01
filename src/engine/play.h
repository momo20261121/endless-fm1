/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026-2027 momo20261121 */
const int8_t KEYSET[6][K_N] = {
    {12,  60, 20, 58, 42, 58, 16,  0, 24, 12, 0,  2, 20, 0, 0,  0, 76, 64, 48, 18, 0, 5, 0, 70, 0,
     100, 0,  0,  0,  0,  0,  100, 0, 0,  4,  35, 0, 45, 0, 25, 0, 20, 0,  0,  0,  0, 0, 0, 50},
    {4,   45, 0, 42, 56, 46, 28,  1, 30, 10, 0,  2, 20, 0, 0,  0, 74, 68, 56, 12, 0, 5, 0, 70, 0,
     100, 0,  0, 0,  0,  0,  100, 0, 0,  4,  35, 8, 45, 0, 25, 0, 20, 0,  0,  0,  0, 0, 0, 50},
    {44,  60, 70, 74, 64, 34, 42,  2, 34, 26, 0,  2,  20, 0, 0,  0, 70, 82, 72, 28, 0, 5, 0, 70, 0,
     100, 0,  0,  0,  0,  0,  100, 0, 0,  4,  35, 14, 45, 0, 25, 0, 20, 0,  0,  0,  0, 0, 0, 50},
    {68,  60, 85, 84, 46, 66, 24,  3, 22, 32, 0,  2, 20, 0,  0,  0, 68, 84, 80, 48, 0, 5, 0, 70, 0,
     100, 0,  0,  0,  0,  0,  100, 0, 0,  4,  35, 0, 45, 25, 25, 0, 20, 0,  0,  0,  0, 0, 0, 50},
    {8,   65, 10, 70, 58, 38, 52,  2, 28, 18, 0,  2,  20, 0, 0,  0, 72, 78, 64, 22, 0, 5, 0, 70, 0,
     100, 0,  0,  0,  0,  0,  100, 0, 0,  4,  35, 12, 45, 0, 25, 0, 20, 0,  0,  0,  0, 0, 0, 50},
    {58,  50, 90, 72, 50, 62, 34,  3, 42, 36, 0,  2, 20, 0,  0,  0, 74, 76, 68, 36, 0, 5, 0, 70, 0,
     100, 0,  0,  0,  0,  0,  100, 0, 0,  4,  35, 0, 45, 15, 25, 0, 20, 0,  0,  0,  0, 0, 0, 50}};

static uint32_t semi(int32_t s) {
    int32_t o = 0;
    while (s > 15) {
        s -= 12;
        o++;
    }
    while (s < -15) {
        s += 12;
        o--;
    }
    return o >= 0 ? SEMI[s + 15] << o : SEMI[s + 15] >> -o;
}

static int32_t ms(int32_t base, int32_t v, int32_t oct) {
    int32_t t = (base * (exp2q(v * 1024 / oct) >> 6)) >> 9;
    t = t * TPS / 1000;
    return t < 1 ? 1 : t;
}

static void say(You *y, int32_t what, int32_t n) {
    y->msg = what;
    y->msgv = n;
    y->msgn++;
}

enum { M_READY = 1, M_CANCEL, M_NOTHING, M_LOOP, M_LAYER, M_ADDING, M_FULL, M_REMOVED, M_CLEARED };

static uint32_t dice(You *y) {
    y->rs = y->rs ? y->rs : 77777u;
    y->rs ^= y->rs << 13;
    y->rs ^= y->rs >> 17;
    y->rs ^= y->rs << 5;
    return y->rs >> 8;
}

static void begin(You *y, Voice *v, int32_t m, int32_t pr, int32_t src, int32_t left) {
    int32_t amp = v->on ? v->env : 0;
    uint32_t *z = (uint32_t *)v;
    for (uint32_t i = 0; i < sizeof *v / 4; i++)
        z[i] = 0;
    v->on = 1;
    v->stage = 1;
    v->m = (uint8_t)m;
    v->pr = (uint8_t)pr;
    v->src = (uint8_t)src;
    v->left = left;
    v->age = ++y->age;
    v->env = amp;
    v->b = ONE;
    v->c = ONE;
    v->ty = (uint8_t)y->key[pr][K_VOICE];
    v->rs = y->age * 2654435761u | 1u;
    int32_t q = 0;
    for (int32_t j = 1; j < 6; j++) {
        int32_t a = m - BED_AT[j], b = m - BED_AT[q];
        if ((a < 0 ? -a : a) < (b < 0 ? -b : b))
            q = j;
    }
    v->q = (uint8_t)q;
    for (int32_t j = 0; j < 4; j++)
        v->ph[j] = v->ty == 3 ? v->rs * (uint32_t)(j * 2 + 3) : 0;
    v->cut = y->key[pr][K_CUT] << 8;
    v->dr = y->now[pr][K_DRIVE];
    v->ft = y->now[pr][K_FTYPE];
    if (!src) {
        if (y->key[pr][K_GLIDE] && y->prevm)
            v->slide = cl(y->prevm - m, -36, 36) * 1024 / 12 * 256;
        y->prevm = (uint8_t)m;
    }
}

static void sound(You *y, int32_t m, int32_t pr, int32_t src, int32_t left) {
    if (m < 12 || m > 112)
        return;
    Voice *v = 0;
    for (int32_t i = 0; i < VOICES_N; i++) {
        Voice *w = &y->v[i];
        if (!w->on) {
            v = w;
            break;
        }
    }
    if (v) {
        begin(y, v, m, pr, src, left);
        return;
    }
    int32_t best = -1;
    for (int32_t i = 0; i < VOICES_N; i++) {
        Voice *w = &y->v[i];
        int32_t c =
            (w->stage == 3 ? 1 << 28 : 0) + (w->src ? 1 << 27 : 0) + (int32_t)((y->age - w->age) & 0xFFFFFF);
        if (w->stage == 4)
            c = 0;
        if (c > best) {
            best = c;
            v = w;
        }
    }
    v->stage = 4;
    v->nm = (uint8_t)m;
    v->npr = (uint8_t)pr;
    v->nsrc = (uint8_t)src;
    v->nleft = left;
}

static void quiet(You *y, int32_t m, int32_t src) {
    for (int32_t i = 0; i < VOICES_N; i++) {
        Voice *v = &y->v[i];
        if (v->on && v->src == src && v->left < 0 && (m < 0 || v->m == m) && v->stage < 3)
            v->stage = 3;
        else if (v->on && v->stage == 4 && v->nsrc == src && (m < 0 || v->nm == m))
            v->nleft = 1;
    }
}

static int32_t evu(int32_t p) {
    return p * 256 / SIXT;
}

static int32_t looplen(const You *y) {
    return y->len ? y->len * 16 * SIXT : MAXBARS * 16 * SIXT;
}

static void record(V2 *e, You *y, int32_t m, int32_t left) {
    if (y->state != Y_REC && y->state != Y_DUB)
        return;
    if (y->n >= EVENTS) {
        say(y, M_FULL, 0);
        return;
    }
    Ev *v = &y->ev[y->n++];
    v->on = (uint16_t)evu(y->lp);
    v->dur = left < 0 ? 0 : (uint16_t)cl(evu(left), 1, 65535);
    v->m = (uint8_t)m;
    v->take = (uint8_t)(y->takes | (inpool(e, m) ? 128 : 0));
    if (left < 0)
        y->from[m] = y->beat;
}

static void recoff(You *y, int32_t m) {
    if (y->state != Y_REC && y->state != Y_DUB)
        return;
    for (int32_t i = y->n - 1; i >= 0; i--) {
        Ev *v = &y->ev[i];
        if ((v->take & 127) == y->takes && v->m == m && !v->dur) {
            v->dur = (uint16_t)cl(evu((int32_t)(y->beat - y->from[m])), 1,
                                  y->state == Y_DUB ? y->len * 4096 - 8 : 65535);
            return;
        }
    }
}

static void take(V2 *e, You *y, int32_t state) {
    y->state = (uint8_t)state;
    y->pr[y->takes] = (uint8_t)y->cur;
    if (state == Y_REC) {
        y->n = 0;
        y->lp = (int32_t)(y->st & 15) * SIXT + y->sub;
    }
    (void)e;
}

static int32_t bars(const You *y) {
    int32_t at = evu(y->lp), n = at / 4096, rest = at % 4096;
    return cl(n + (rest > 2048 || (rest > 819 && y->ev[y->n - 1].on >= n * 4096)), 1, MAXBARS);
}

static void closetake(You *y) {
    int32_t first = y->state == Y_REC, had = 0;
    for (int32_t i = 0; i < y->n; i++)
        if ((y->ev[i].take & 127) == y->takes) {
            had = 1;
            if (!y->ev[i].dur)
                recoff(y, y->ev[i].m);
        }
    if (!had) {
        y->state = y->takes ? Y_PLAY : Y_EMPTY;
        say(y, M_NOTHING, 0);
        return;
    }
    if (first)
        y->len = (uint8_t)(y->want ? y->want : bars(y));
    for (int32_t i = 0; i < y->n; i++) {
        Ev *v = &y->ev[i];
        v->on = (uint16_t)(v->on % (y->len * 4096));
        if (v->dur > y->len * 4096 - 8)
            v->dur = (uint16_t)(y->len * 4096 - 8);
    }
    while (y->lp >= looplen(y))
        y->lp -= looplen(y);
    y->takes++;
    y->state = Y_PLAY;
    y->gen++;
    say(y, first ? M_LOOP : M_LAYER, first ? y->len : y->takes);
}

static void droptake(You *y) {
    int32_t n = 0;
    for (int32_t i = 0; i < y->n; i++)
        if ((y->ev[i].take & 127) < y->takes)
            y->ev[n++] = y->ev[i];
    y->n = (uint16_t)n;
}

static void rec(V2 *e, You *y) {
    if (!e->playing)
        e->playing = 1;
    if (y->state == Y_EMPTY) {
        y->state = Y_ARMED;
        say(y, M_READY, 0);
    } else if (y->state == Y_ARMED) {
        y->state = Y_EMPTY;
        say(y, M_CANCEL, 0);
    } else if (y->state == Y_REC || y->state == Y_DUB)
        closetake(y);
    else if (y->takes >= TAKES || y->n >= EVENTS)
        say(y, M_FULL, 0);
    else {
        y->mute = 0;
        take(e, y, Y_DUB);
        say(y, M_ADDING, y->takes + 1);
    }
}

static void unrec(You *y, int32_t all) {
    if (y->state == Y_EMPTY)
        return;
    if (!all && (y->state == Y_ARMED || y->state == Y_REC || y->state == Y_DUB)) {
        droptake(y);
        y->state = y->takes ? Y_PLAY : Y_EMPTY;
        say(y, M_CANCEL, 0);
        return;
    }
    y->takes = all || !y->takes ? 0 : (uint8_t)(y->takes - 1);
    droptake(y);
    for (int32_t i = 0; i < VOICES_N; i++)
        if (y->v[i].on && y->v[i].src && y->v[i].stage < 3)
            y->v[i].stage = 3;
    y->gen++;
    if (!y->takes) {
        y->state = Y_EMPTY;
        y->len = 0;
        y->n = 0;
        say(y, M_CLEARED, 0);
    } else {
        y->state = Y_PLAY;
        say(y, M_REMOVED, y->takes);
    }
}

static int32_t fit(V2 *e, const You *y, const Ev *v) {
    int32_t m = v->m;
    if (y->asis || !(v->take & 128) || inpool(e, m))
        return m;
    for (int32_t d = 1; d < 7; d++) {
        if (inpool(e, m - d))
            return m - d;
        if (inpool(e, m + d))
            return m + d;
    }
    return m;
}

static void loopplay(V2 *e, You *y, int32_t a, int32_t b) {
    a = evu(a);
    b = evu(b);
    int32_t q = y->quant ? 128 << y->quant : 0, L = y->len * 4096;
    if (y->mute || !L)
        return;
    for (int32_t i = 0; i < y->n; i++) {
        Ev v = y->ev[i];
        int32_t on = v.on;
        if (q)
            on = (on + q / 2) / q * q % L;
        if (on < a || on >= b || !v.dur)
            continue;
        v.m = (uint8_t)cl(v.m + y->trans, 0, 127);
        sound(y, fit(e, y, &v), y->pr[v.take & 127], 1, v.dur * (SIXT / 256) + v.dur * (SIXT % 256) / 256);
    }
}

static void noteon(V2 *e, You *y, int32_t m, int32_t left) {
    if (y->state == Y_ARMED)
        take(e, y, Y_REC);
    record(e, y, m, left);
    sound(y, m, y->cur, 0, left);
}

static void noteoff(You *y, int32_t m) {
    recoff(y, m);
    quiet(y, m, 0);
}

static int32_t bit(const uint32_t *b, int32_t m) {
    return (int32_t)(b[m >> 5] >> (m & 31) & 1u);
}

static int32_t nearest(V2 *e, int32_t m) {
    for (int32_t d = 0; d < 7; d++) {
        if (inpool(e, m - d))
            return m - d;
        if (inpool(e, m + d))
            return m + d;
    }
    return m;
}

static void mono(V2 *e, You *y, int32_t m, int32_t left) {
    const int16_t *k = y->key[y->cur];
    Voice *v = 0;
    for (int32_t i = 0; i < VOICES_N; i++)
        if (y->v[i].on && !y->v[i].src && y->v[i].stage < 3 && y->v[i].left < 0)
            v = &y->v[i];
    if (k[K_MONO] == 2 && v && v->ty && v->pr == y->cur) {
        record(e, y, m, left);
        v->slide = cl(v->slide / 256 * 12 / 1024 + v->m - m, -36, 36) * 1024 / 12 * 256;
        if (!k[K_GLIDE])
            v->slide = 0;
        v->m = (uint8_t)m;
        y->prevm = (uint8_t)m;
        return;
    }
    quiet(y, -1, 0);
    noteon(e, y, m, left);
}

static void you_key(V2 *e, int32_t m, int32_t on) {
    You *y = e->you;
    if (!y || m < 0 || m > 127)
        return;
    const int16_t *k = y->key[y->cur];
    int32_t arp = k[K_ARP], p = y->as[m];
    if (!p && !on)
        return;
    if (y->hold) {
        if (!on)
            return;
        on = !(p && bit(y->down, p));
    }
    if (on) {
        if (p && bit(y->down, p))
            return;
        p = k[K_FIT] ? nearest(e, m) : m;
        if (p <= 0 || p > 127)
            return;
        y->as[m] = (uint8_t)p;
    } else
        y->as[m] = 0;
    if (on == bit(y->down, p))
        return;
    uint32_t f = 1u << (p & 31);
    int32_t n = 0;
    if (on) {
        y->down[p >> 5] |= f;
        if (y->nord == 16) {
            for (int32_t i = 1; i < 16; i++)
                y->ord[i - 1] = y->ord[i];
            y->nord--;
        }
        y->ord[y->nord++] = (uint8_t)p;
    } else {
        y->down[p >> 5] &= ~f;
        for (int32_t i = 0; i < y->nord; i++)
            if (y->ord[i] != p)
                y->ord[n++] = y->ord[i];
        y->nord = (uint8_t)n;
    }
    if (arp)
        return;
    if (!k[K_MONO]) {
        if (on)
            noteon(e, y, p, -1);
        else
            noteoff(y, p);
        return;
    }
    if (on) {
        for (int32_t i = 0; i + 1 < y->nord; i++)
            recoff(y, y->ord[i]);
        mono(e, y, p, -1);
        return;
    }
    int32_t was = y->prevm == p;
    recoff(y, p);
    if (!was)
        return;
    if (y->nord)
        mono(e, y, y->ord[y->nord - 1], -1);
    else
        quiet(y, -1, 0);
}

static void you_release(You *y) {
    for (int32_t m = 0; m < 128; m++) {
        if (bit(y->down, m))
            recoff(y, m);
        y->as[m] = 0;
    }
    for (int32_t i = 0; i < 4; i++)
        y->down[i] = 0;
    y->nord = 0;
    quiet(y, -1, 0);
}

static const int32_t RATE[10] = {16 * SIXT, 8 * SIXT,     4 * SIXT, 3 * SIXT,     SIXT * 8 / 3,
                                 2 * SIXT,  SIXT * 4 / 3, SIXT,     SIXT * 2 / 3, SIXT / 2};

static void arpstep(V2 *e, You *y) {
    const int16_t *k = y->key[y->cur];
    int32_t mode = k[K_ARP], d = RATE[k[K_STEP]], n = 0, all = 48 * SIXT;
    uint8_t c[64];
    if (!mode)
        return;
    int32_t pos = (int32_t)(y->st % 48) * SIXT + cl(y->sub, 0, SIXT - 1);
    if (!y->nord) {
        y->arp = 0;
        y->step_ = -1;
        y->idle = 1;
        y->ao = 0;
        return;
    }
    if (y->idle && d > 4 * SIXT) {
        if (pos % (4 * SIXT) >= e->bpm)
            return;
        y->ao = pos / (4 * SIXT) * 4 * SIXT;
    }
    pos = (pos - y->ao + all) % all;
    int32_t two = pos / (2 * d), in = pos % (2 * d), i = two * 2 + (in >= d + d * k[K_SWING] / 200);
    if (y->idle && y->step_ < 0 && d <= 4 * SIXT) {
        y->step_ = i;
        y->idle = 0;
        if (in % d >= e->bpm)
            return;
    } else if (i == y->step_)
        return;
    y->step_ = i;
    y->idle = 0;
    uint32_t at = y->arp++;
    if (k[K_CHANCE] < 100 && (int32_t)(dice(y) % 100u) >= k[K_CHANCE])
        return;
    int32_t left = d / 100 * k[K_GATE];
    at /= (uint32_t)(k[K_REPEAT] + 1);
    if (left < 1)
        left = 1;
    if (mode == 7) {
        int32_t up = 12 * (int32_t)(at % (uint32_t)(k[K_OCT] + 1));
        for (int32_t j = y->nord > 8 ? y->nord - 8 : 0; j < y->nord; j++)
            if (y->ord[j] + up < 112)
                noteon(e, y, y->ord[j] + up, left);
        return;
    }
    for (int32_t o = 0; o <= k[K_OCT]; o++) {
        if (mode == 6) {
            for (int32_t j = 0; j < y->nord && n < 64; j++)
                if (y->ord[j] + 12 * o < 112)
                    c[n++] = (uint8_t)(y->ord[j] + 12 * o);
        } else
            for (int32_t m = 0; m < 112 - 12 * o && n < 64; m++)
                if (bit(y->down, m))
                    c[n++] = (uint8_t)(m + 12 * o);
    }
    if (!n)
        return;
    int32_t j;
    if (mode == 3) {
        j = (int32_t)(at % (uint32_t)(2 * n));
        if (j >= n)
            j = 2 * n - 1 - j;
    } else if (mode == 4 && n > 1) {
        j = (int32_t)(at % (uint32_t)(2 * n - 2));
        if (j >= n)
            j = 2 * n - 2 - j;
    } else if (mode == 5) {
        j = (int32_t)(dice(y) % (uint32_t)n);
        if (n > 1 && c[j] == y->prevm)
            j = (j + 1) % n;
    } else {
        j = (int32_t)(at % (uint32_t)n);
        if (mode == 2)
            j = n - 1 - j;
    }
    if (k[K_MONO])
        quiet(y, -1, 0);
    noteon(e, y, c[j], left);
}

static void you_tick(V2 *e, int32_t edge) {
    You *y = e->you;
    int32_t b = e->bpm, run = e->playing;
    y->tick++;
    y->beat += (uint32_t)b;
    y->sub += b;
    if (run) {
        if (edge) {
            y->st = e->step;
            y->sub = 0;
        }
    } else if (y->sub >= SIXT) {
        y->sub -= SIXT;
        y->st++;
    }
    if (run && (y->state == Y_REC || y->state == Y_PLAY || y->state == Y_DUB)) {
        int32_t a = y->lp, z = a + b;
        if (edge)
            z = (z + SIXT / 2) / SIXT * SIXT;
        if (z < a)
            z = a;
        if (y->state == Y_REC) {
            y->lp = z;
            if (z >= (y->want ? y->want : MAXBARS) * 16 * SIXT) {
                closetake(y);
                if (y->state == Y_PLAY)
                    loopplay(e, y, 0, y->lp + 1);
            }
        } else {
            int32_t L = looplen(y);
            if (z >= L) {
                loopplay(e, y, a, L);
                z -= L;
                loopplay(e, y, 0, z);
            } else
                loopplay(e, y, a, z);
            y->lp = z;
        }
    }
    if (!run && y->was)
        for (int32_t i = 0; i < VOICES_N; i++)
            if (y->v[i].on && y->v[i].src && y->v[i].stage < 3)
                y->v[i].stage = 3;
    y->was = (uint8_t)run;
    arpstep(e, y);
    for (int32_t i = 0; i < VOICES_N; i++) {
        Voice *v = &y->v[i];
        if (v->on && v->left > 0 && v->stage < 3 && (v->left -= b) <= 0) {
            v->left = 0;
            v->stage = 3;
        }
    }
}

static const uint8_t LSYNC[8] = {0, 64, 32, 16, 8, 4, 2, 1};

static int32_t lfo(V2 *e, Voice *v, int32_t j, const int16_t *k, const int16_t *x) {
    if (!k[1]) {
        v->lv[j] = 0;
        return 0;
    }
    You *y = e->you;
    uint32_t o = v->lp[j], per = LSYNC[x[0]] * (uint32_t)SIXT,
             inc = x[0] ? 0xFFFFFFFFu / per * (uint32_t)e->bpm
                        : 286331u / 64u * (uint32_t)(exp2q(k[0] * 1024 * 10 / 137) >> 9);
    if (!x[2])
        v->lp[j] += inc;
    else if (x[0])
        v->lp[j] = (y->st % LSYNC[x[0]] * SIXT + (uint32_t)cl(y->sub, 0, SIXT - 1)) * (0xFFFFFFFFu / per);
    else
        v->lp[j] = y->tick * inc;
    uint32_t p = v->lp[j];
    int32_t w, u = (int32_t)(p >> 16);
    if (k[2] == 0)
        w = sine(p);
    else if (k[2] == 1)
        w = u < 16384 ? u * 2 : u < 49152 ? 65535 - u * 2 : u * 2 - 131071;
    else if (k[2] == 2)
        w = p >> 31 ? -ONE : ONE;
    else if (k[2] == 4)
        w = u - 32768;
    else if (k[2] == 5)
        w = 32767 - u;
    else {
        if (p < o || !v->rl[j]) {
            v->rs ^= v->rs << 13;
            v->rs ^= v->rs >> 17;
            v->rs ^= v->rs << 5;
            v->rl[j] = (int32_t)(v->rs >> 16) - 32768;
        }
        w = v->rl[j];
    }
    v->lv[j] += (w - v->lv[j]) / 5;
    int32_t in = x[1] ? cl(v->late / (x[1] * x[1]) * 11, 0, ONE) : ONE;
    return mq(v->lv[j], in) * k[1] / 100;
}

STAGE static void youfx(V2 *e, const int32_t *cs, const int32_t *pl, const int32_t *pr, const int32_t *ds,
                        int32_t *dl, int32_t *dr, int32_t *wl, int32_t *wr) {
    You *y = e->you;
    const int16_t *k = y->now[y->cur];
    static const uint8_t DT[8] = {6, 8, 12, 16, 18, 24, 32, 36};
    int32_t want = 60000 / e->bpm * DT[k[K_DTIME]];
    while (want > (KDEL - 200))
        want /= 2;
    want <<= 8;
    if (!y->dlen)
        y->dlen = want;
    int32_t d0 = y->dlen, d1 = d0 + cl((want - d0) / 60, -2400, 2400);
    if (cl(want - d0, -60, 60) == want - d0)
        d1 = want;
    y->dlen = d1;
    int32_t fb = k[K_DBACK] * 295, lpk = 3000 + k[K_DTONE] * 290;
    int32_t step = (d1 - d0) / BLK, at = y->dat, l = y->dlp, h = y->dcut;
    int16_t *del = y->del;
    FRAMES {
        int32_t a = tap(del, KDEL, at, d0), b = tap(del, KDEL, at, d0 + (137 << 8));
        d0 += step;
        l += m16(a - l, lpk);
        h += (l - h) >> 6;
        if (++at >= KDEL)
            at = 0;
        del[at] = sat((ds[n] >> 3) + m16(l - h, fb));
        a *= 8;
        b *= 8;
        dl[n] += a;
        dr[n] += b;
        wl[n] += by6(a);
        wr[n] += by6(b);
    }
    y->dat = at;
    y->dlp = l;
    y->dcut = h;
    modfx(&y->kmod, k[K_CRATE], k[K_PRATE], cs, pl, pr, dl, dr);
}

STAGE static uint32_t felt(V2 *e, Voice *v, int32_t s, uint32_t cents, int32_t det, uint32_t ph, uint32_t inc,
                           int32_t body, int32_t vb, int32_t *o) {
    int32_t hi = v->m > 55;
    const Smp *w = &SMP[hi ? S_PIANO60 : S_PIANO51];
    uint32_t r = (uint32_t)(((uint64_t)semi(v->m - (hi ? 60 : 51)) * w->step) >> 16);
    r = (uint32_t)(((uint64_t)r * cents) >> 15);
    r = (uint32_t)(((uint64_t)r * e->tune) >> 16);
    r = s ? r + (r >> 10) * (uint32_t)det / 16 : r - (r >> 10) * (uint32_t)det / 16;
    uint32_t pos = v->pos[s], fr = v->fr[s];
    const int16_t *d = w->d;
    if (pos + ((fr + r * BLK) >> 16) + 1 < w->n)
        FRAMES {
            const int16_t *q = d + pos;
            int32_t a = q[0];
            a += ((q[1] - a) * (int32_t)(fr >> 1)) >> 15;
            fr += r;
            pos += fr >> 16;
            fr &= 65535;
            o[n] = a * 2;
        }
    else
        FRAMES {
            int32_t a = 0;
            if (pos + 1 < w->n) {
                a = d[pos];
                a += ((d[pos + 1] - a) * (int32_t)(fr >> 1)) >> 15;
                fr += r;
                pos += fr >> 16;
                fr &= 65535;
            }
            o[n] = a * 2;
        }
    v->pos[s] = pos;
    v->fr[s] = fr;
    if (!vb || !body)
        return ph + inc * BLK;
    FRAMES {
        ph += inc;
        o[n] += m16(m16(sine(ph), body), vb) >> 1;
    }
    return ph;
}

STAGE static uint32_t kalimba(uint32_t ph, uint32_t ph2, uint32_t inc, int32_t body, int32_t vb, int32_t vc,
                              int32_t *o) {
    uint32_t p3 = ph * 3u, i3 = inc * 3u, i2 = inc * 5u + (inc >> 1);
    FRAMES {
        ph += inc;
        int32_t z = sine(ph);
        o[n] = (z >> 1) + by5(m16(z, body));
    }
    if (vb)
        FRAMES {
            p3 += i3;
            o[n] += by9(m16(m16(sine(p3), vb), vb));
        }
    if (!vc)
        return ph2 + i2 * BLK;
    FRAMES {
        ph2 += i2;
        o[n] += m16(sine(ph2), vc) / 4;
    }
    return ph2;
}

STAGE static uint32_t glass(uint32_t ph, uint32_t ph2, uint32_t inc, int32_t body, int32_t vb, int32_t tw,
                            int32_t *o) {
    uint32_t i2 = inc * 2u + (inc >> 1) + (inc >> 2);
    FRAMES {
        ph += inc;
        int32_t z = sine(ph);
        o[n] = (z >> 1) + by6(m16(sine(ph * 2u), tw)) + by5(m16(z, body));
    }
    if (!vb)
        return ph2 + i2 * BLK;
    FRAMES {
        ph2 += i2;
        o[n] += by5(m16(m16(sine(ph2), vb), vb));
    }
    return ph2;
}

STAGE static void soft_pad(V2 *e, Voice *v, int32_t s, uint32_t cents, int32_t det, uint32_t ph, uint32_t inc,
                           int32_t body, int32_t *o) {
    const int16_t *t = BED[v->q];
    uint32_t g = semi(v->m - BED_AT[v->q]);
    g = (uint32_t)(((uint64_t)g * e->tune) >> 16);
    g = (uint32_t)(((uint64_t)g * cents) >> 15) << 2;
    g = s ? g + (g >> 14) * (uint32_t)det : g - (g >> 14) * (uint32_t)det;
    uint32_t p2 = v->ph[2 + s], p1 = v->pos[s] + v->rs, g2 = g + (g >> 9);
    FRAMES {
        p1 += g;
        p2 += g2;
        ph += inc;
        o[n] = (rd(t, p1) + rd(t, p2)) * 3 / 2 + by5(m16(sine(ph), body));
    }
    v->pos[s] = p1 - v->rs;
    v->ph[2 + s] = p2;
}

STAGE static void shimmer(uint32_t p, uint32_t inc, int32_t shim, int32_t am, int32_t *o) {
    FRAMES {
        o[n] += by3(m16(m16(sine(p), shim), am));
        p += inc;
    }
}

static void walk(You *y) {
    static const uint8_t EVEN_[14] = {K_TONE,  K_BODY, K_SHIMMER, K_LFO + 1, K_LFO + 5, K_LEVEL,  K_REVERB,
                                      K_WIDTH, K_RES,  K_DRIVE,   K_DMIX,    K_CHORUS,  K_PHASER, K_PAN};
    if (!y->walk)
        return;
    y->walk--;
    for (int32_t p = 0; p < 6; p++) {
        int16_t was[14];
        for (int32_t i = 0; i < 14; i++)
            was[i] = y->now[p][EVEN_[i]];
        for (int32_t i = 0; i < K_N; i++)
            y->now[p][i] = y->key[p][i];
        for (int32_t i = 0; i < 14; i++) {
            int16_t *a = &y->now[p][EVEN_[i]];
            *a = (int16_t)(was[i] + cl(*a - was[i], -2, 2));
        }
    }
}

STAGE static void keydrive(int32_t d0, int32_t d1, int32_t *b) {
    int32_t up = 32768 + d0 * 2294, mk = 22000 - d0 * 50, in = cl(d0 * 1000, 0, ONE);
    const int32_t du = (d1 - d0) * 2294 / BLK, di = (cl(d1 * 1000, 0, ONE) - in) / BLK;
    FRAMES {
        up += du;
        in += di;
        int32_t x = cl(mq(b[n], up), -ONE, ONE);
        b[n] = mixq(b[n], by3(m16(curve(x), mk) * 2), in);
    }
}

STAGE static void keyfilter(int32_t *lo_, int32_t *ba_, int32_t c, int32_t q, int32_t in, int32_t type,
                            int32_t *b) {
    int32_t lo = *lo_, ba = *ba_;
    FRAMES {
        lo += mq(c, ba);
        int32_t hi = mq(b[n], in) - lo - mq(q, ba);
        ba = cl(ba + mq(c, hi), -300000, 300000);
        b[n] = type == 1 ? lo : type == 2 ? ba : hi;
    }
    *lo_ = lo;
    *ba_ = ba;
}

static void otherfilter(int32_t *lo_, int32_t *ba_, int32_t c, int32_t q, int32_t in, int32_t from,
                        int32_t to, int32_t *b) {
    int32_t a[BLK], s = *lo_, t = *ba_;
    FRAMES a[n] = b[n];
    if (from) {
        keyfilter(&s, &t, c, q, in, from, a);
    }
    if (to)
        keyfilter(lo_, ba_, c, q, in, to, b);
    FRAMES b[n] = a[n] + (b[n] - a[n]) / BLK * (n + 1);
}

STAGE static void keymix(const int32_t *A, const int32_t *B, int32_t wide, const int32_t *q, const int32_t *d,
                         int32_t send, int32_t *dl, int32_t *dr, int32_t *wl, int32_t *wr) {
    int32_t ql = q[0], qr = q[1], d0 = d[0], d1 = d[1];
    FRAMES {
        ql += d0;
        qr += d1;
        int32_t a = A[n], b = B[n], m = (a + b) >> 1, h = mq((a - b) >> 1, wide), l = mq(m + h, ql >> 5),
                r = mq(m - h, qr >> 5);
        dl[n] += l;
        dr[n] += r;
        wl[n] += mq(l, send);
        wr[n] += mq(r, send);
    }
}

STAGE static void you_block(V2 *e, int32_t *dl, int32_t *dr, int32_t *wl, int32_t *wr) {
    You *y = e->you;
    int32_t cs[BLK] = {0}, ps[2][BLK] = {{0}}, ds[BLK] = {0}, send_ = 0;
    FRAMES dl[n] = dr[n] = wl[n] = wr[n] = 0;
    walk(y);
    for (int32_t i = 0; i < VOICES_N; i++) {
        Voice *v = &y->v[i];
        if (!v->on)
            continue;
        const int16_t *k = y->now[v->pr];
        const int32_t top = ONE << 8;
        if (v->stage == 1) {
            v->env += top / ms(2, k[K_A], 10) + 1;
            if (v->env >= top) {
                v->env = top;
                v->stage = 2;
            }
        } else if (v->stage == 2) {
            int32_t s = k[K_S] * k[K_S] * 838, t = ms(40, k[K_D], 12);
            v->env += (s - v->env) / (t / 3 + 1);
        } else if (v->stage == 3)
            v->env -= v->env / (ms(20, k[K_R], 12) / 4 + 1) + 16;
        else {
            v->env -= v->env / 3 + 2000;
            if (v->env <= 0) {
                v->on = 0;
                begin(y, v, v->nm, v->npr, v->nsrc, v->nleft);
            }
        }
        if (v->env < 300 && (v->stage == 3 || (v->stage == 2 && !k[K_S]))) {
            v->on = 0;
            continue;
        }
        int32_t vol = ONE, bend = 0, tone = 0, pan = (k[K_PAN] - 50) * 655, sh_ = 0, de_ = 0;
        v->late++;
        for (int32_t j = 0; j < 2; j++) {
            const int16_t *q = k + K_LFO + 4 * j;
            int32_t w = lfo(e, v, j, q, k + K_SYNC1 + 3 * j);
            if (q[3] == 0)
                vol = mq(vol, ONE - (q[1] * 327 - w) / 2);
            else if (q[3] == 1)
                bend += w * q[1] / 100;
            else if (q[3] == 2)
                tone += w;
            else if (q[3] == 3)
                pan += w;
            else if (q[3] == 4)
                sh_ += w;
            else
                de_ += w;
        }
        v->slide -= v->slide / (2 + ms(6, k[K_GLIDE], 13) / 3);
        if (v->slide < 300 && v->slide > -300)
            v->slide = 0;
        uint32_t cents = (uint32_t)exp2q(cl(bend / 384, -170, 170) + v->slide / 256);
        uint32_t f = (uint32_t)(((uint64_t)P(e, v->m) * cents) >> 15);
        int32_t det = cl(k[K_DETUNE] + de_ * 50 / ONE, 0, 100) * 8 / 7,
                shim = cl(k[K_SHIMMER] + sh_ * 50 / ONE, 0, 100) * 90, body = k[K_BODY] * 130,
                wide = k[K_WIDTH] * 327, A[2][BLK];
        v->b -= v->b / 170 + (v->b > 0);
        v->c -= v->c / 9 + (v->c > 0);
        v->sh += 1900000u;
        int32_t tw = 20000 + (sine(v->sh) * 3 >> 3), vb = v->b, vc = v->c;
        for (int32_t s = 0; s < 2; s++) {
            uint32_t inc = s ? f + (f >> 14) * (uint32_t)det : f - (f >> 14) * (uint32_t)det;
            uint32_t ph = v->ph[s], ph2 = v->ph2[s];
            int32_t *o = A[s];
            if (v->ty == 0)
                ph = felt(e, v, s, cents, det, ph, inc, body, vb, o);
            else if (v->ty == 1)
                ph2 = kalimba(ph, ph2, inc, body, vb, vc, o);
            else if (v->ty == 2)
                ph2 = glass(ph, ph2, inc, body, vb, tw, o);
            else
                soft_pad(e, v, s, cents, det, ph, inc, body, o);
            if (v->ty)
                ph += inc * BLK;
            if (shim) {
                uint32_t p = (ph - inc * (uint32_t)(BLK - 1)) * 2u;
                int32_t am = s ? tw : ONE - tw;
                shimmer(p, inc * 2u, shim, am, o);
            }
            v->ph[s] = ph;
            v->ph2[s] = ph2;
            const int32_t *c =
                &LPC[3 * cl(24 + k[K_TONE] * 55 / 100 + (v->m - 60) / 4 + tone * 26 / ONE, 0, 79)];
            lp1(&v->f[s], c, o);
        }
        if (k[K_DRIVE] | v->dr) {
            keydrive(v->dr, k[K_DRIVE], A[0]);
            keydrive(v->dr, k[K_DRIVE], A[1]);
            v->dr = k[K_DRIVE];
        }
        v->cut += ((k[K_CUT] << 8) - v->cut) / 12;
        if (k[K_FTYPE] | v->ft) {
            int32_t c = (515 * (exp2q(cl(v->cut * 60 / 256 + tone / 20, 0, 6000)) >> 5)) >> 10,
                    q = 36000 - k[K_RES] * 290, in = ONE - k[K_RES] * k[K_RES] * 18 / 10;
            for (int32_t s = 0; s < 2; s++)
                if (k[K_FTYPE] == v->ft)
                    keyfilter(&v->sl[s], &v->sb[s], c, q, in, v->ft, A[s]);
                else
                    otherfilter(&v->sl[s], &v->sb[s], c, q, in, v->ft, k[K_FTYPE], A[s]);
            v->ft = k[K_FTYPE];
        }
        static const int16_t TY[4] = {KV0, KV1, KV2, KV3};
        int32_t g = mq(mq(v->env >> 8, vol), k[K_LEVEL] * k[K_LEVEL] * 3);
        g = mq(mq(g, TY[v->ty]), exp2q(cl(60 - v->m, -24, 14) * 42));
        if (v->src)
            g = mq(g, y->loud * y->loud * 5);
        pan = cl(pan, -ONE, ONE);
        if (pan)
            y->mix.tail.panned = 2250;
        int32_t gl = mq(g, pan > 0 ? ONE - pan : ONE), gr = mq(g, pan < 0 ? ONE + pan : ONE),
                send = k[K_REVERB] * k[K_REVERB] * 4, q0[2] = {v->gl << 8, v->gr << 8},
                qd[2] = {((gl << 8) - q0[0]) / BLK, ((gr << 8) - q0[1]) / BLK};
        v->gl = gl;
        v->gr = gr;
        int32_t sd = k[K_DMIX] * 260, sc = k[K_CHORUS] * 300, sp = k[K_PHASER] * 320;
        send_ |= sd | sc | sp;
        if (!(sd | sc | sp))
            keymix(A[0], A[1], wide, q0, qd, send, dl, dr, wl, wr);
        else {
            int32_t ql = q0[0], qr = q0[1], d0 = qd[0], d1 = qd[1];
            FRAMES {
                ql += d0;
                qr += d1;
                int32_t m = (A[0][n] + A[1][n]) >> 1, h = mq((A[0][n] - A[1][n]) >> 1, wide),
                        l = mq(m + h, ql >> 5), r = mq(m - h, qr >> 5);
                dl[n] += l;
                dr[n] += r;
                wl[n] += mq(l, send);
                wr[n] += mq(r, send);
                if (sd)
                    ds[n] += mq((l + r) >> 1, sd);
                if (sc)
                    cs[n] += mq((l + r) >> 1, sc);
                if (sp) {
                    ps[0][n] += mq(l, sp);
                    ps[1][n] += mq(r, sp);
                }
            }
        }
    }
    if (send_)
        y->rest = 0;
    else if (y->rest < 15000)
        y->rest++;
    if (y->rest < 15000)
        youfx(e, cs, ps[0], ps[1], ds, dl, dr, wl, wr);
}

static void you_init(You *y) {
    uint8_t *z = (uint8_t *)y;
    for (uint32_t i = 0; i < sizeof *y; i++)
        z[i] = 0;
    for (int32_t i = 0; i < 6; i++)
        for (int32_t j = 0; j < K_N; j++)
            y->key[i][j] = y->now[i][j] = KEYSET[i][j];
    for (int32_t l = 0; l < LAYERS; l++) {
        for (int32_t j = 0; j < M_N; j++)
            y->mix.p[l][j] = j < M_L1 ? -1 : 0;
        y->mix.vol[l] = y->mix.gl[l] = y->mix.gr[l] = ONE;
        y->mix.env[l] = ONE;
    }
    y->loud = 80;
    y->step_ = -1;
    y->idle = 1;
    y->rest = 15000;
}
