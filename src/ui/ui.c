/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026-2027 momo20261121 */
#include "ui.h"
#include "font5x7.h"
#include "start.h"
#include "scenes.h"
#ifndef FAST
#define FAST
#endif

#define UNSENT 0x7FFF

typedef struct {
    const char *name;
    int16_t bpm;
} Scene;

static const Scene SCENES[4] = {{"FOCUS", 120}, {"MOVE", 132}, {"CHILL", 80}, {"DREAM", 52}};
static const uint8_t NEXT_SCENE[4] = {1, 0, 2, 3};
static const int8_t HOME0[4][4] = {SCENE_HOME};
typedef const char *const Names;
static Names LAYER[LAYERS] = {"PAD", "ACCENTS", "BASS", "KICK", "HATS", "PERC", "SNARE"};
static Names SOUND[LAYERS][8] = {{"HAZE", "DRIFT", "STRINGS", "CLOUD", "PULSE"},
                                 {"GLOW", "MARIMBA", "STRING", "BLIP", "LINE", "BELL", "HOLLOW"},
                                 {"ROLL", "GROWL", "SUB", "EDGE"},
                                 {"DEEP", "BOOM", "PUNCH", "DRIVE", "KNOCK", "TOCK", "SOFT", "ROUND"},
                                 {"CLOSED", "OPEN", "SHAKER"},
                                 {"WOOD", "HAND", "KNOCKS"},
                                 {"CLAP", "SNARE"}};
static const uint8_t SOUNDS[LAYERS] = {5, 7, 4, 8, 3, 3, 2}, ORDER[LAYERS] = {0, 1, 2, 3, 6, 4, 5};
static Names PRESET[6] = {"FELT PIANO", "KALIMBA", "GLASS HARP", "WARM PAD", "SOFT BELL", "BOWED AIR"};
static Names SLOTS[] = {"EMPTY", "SCENE", "TEMPO", "TIMER", "BATTERY", "KEYS PRESET", "VOLUME"};

enum { SL_EMPTY, SL_SCENE, SL_TEMPO, SL_TIMER, SL_BATTERY, SL_PRESET, SL_VOLUME, SL_N };

enum { LINES, STRETCH, WORDS, STARS, THEMES };

static Names THEME[THEMES] = {"LINES", "STRETCH", "WORDS", "STARS"};
static const uint8_t NEXT_THEME[THEMES] = {STRETCH, WORDS, STARS, LINES};
static const uint8_t TIMER[5] = {0, 15, 25, 45, 60}, LENS[6] = {0, 1, 2, 4, 8, 16};

static int32_t lim(int32_t v, int32_t a, int32_t b) {
    return v < a ? a : v > b ? b : v;
}

static int32_t wrap(int32_t v, int32_t n) {
    v %= n;
    return v < 0 ? v + n : v;
}

static int32_t len(const char *s) {
    int32_t n = 0;
    while (s[n])
        n++;
    return n;
}

static char *add(char *o, const char *s) {
    while (*s)
        *o++ = *s++;
    *o = 0;
    return o;
}

static char *addn(char *o, int32_t v) {
    char b[12];
    int32_t n = 0;
    if (v < 0) {
        *o++ = '-';
        v = -v;
    }
    do
        b[n++] = (char)('0' + v % 10);
    while (v /= 10);
    while (n)
        *o++ = b[--n];
    *o = 0;
    return o;
}

static void copy(void *d, const void *s, uint32_t n) {
    uint8_t *a = d;
    const uint8_t *b = s;
    while (n--)
        *a++ = *b++;
}

static int32_t same(const void *x, const void *y, uint32_t n) {
    const uint8_t *a = x, *b = y;
    while (n--)
        if (*a++ != *b++)
            return 0;
    return 1;
}

static int32_t part(int32_t dt, int32_t t) {
    return dt * 32768 / (t + dt / 2);
}

static UiGen *G(Ui *u) {
    return &u->s.gen[u->s.scene];
}

static int8_t *K(Ui *u) {
    return u->s.key[u->s.preset].p;
}

static void toast(Ui *u, const char *a, const char *b) {
    add(u->ta, a);
    add(u->tb, b);
    u->toast_end = u->ms + 1800;
}

static void newgen(UiGen *g, int32_t i) {
    uint8_t *z = (uint8_t *)g;
    for (uint32_t n = 0; n < sizeof *g; n++)
        z[n] = 0;
    g->bpm = -1;
    for (int32_t j = 0; j < 4; j++) {
        g->home[j] = HOME0[i][j];
        g->flt[j] = g->space[j] = -1;
        g->free[j] = 1;
    }
    g->note = g->swing = g->human = -1;
    for (int32_t l = 0; l < LAYERS; l++) {
        for (int32_t j = 0; j < 4; j++)
            g->lay[l][j] = -1;
        copy(g->fx[l], FX0, M_N);
    }
}

static void newkey(UiKey *k, int32_t i) {
    copy(k->p, KEYSET[i], K_N);
}

static void share(UiSave *s) {
    for (int32_t i = 0; i < 6; i++)
        if (i != s->preset)
            copy(s->key[i].p + K_ARP, s->key[s->preset].p + K_ARP, K_FIT - K_ARP + 1);
}

static void newglo(UiGlo *g) {
    g->tune = 440;
    g->bar[0] = SL_SCENE;
    g->bar[1] = SL_TEMPO;
    g->bar[2] = SL_EMPTY;
    g->timer = g->trans = g->lights = 0;
    g->theme = STRETCH;
    g->screen = 100;
}

void ui_defaults(UiSave *s) {
    uint8_t *z = (uint8_t *)s;
    for (uint32_t i = 0; i < sizeof *s; i++)
        z[i] = 0;
    for (int32_t i = 0; i < 4; i++)
        newgen(&s->gen[i], i);
    for (int32_t i = 0; i < 6; i++)
        newkey(&s->key[i], i);
    newglo(&s->glo);
    s->scene = NEXT_SCENE[0];
}

static int32_t push(Ui *u, int32_t keep, int32_t op, int32_t a, int32_t b, int32_t v) {
    uint32_t w = u->qw;
    if (UI_QUEUE - (w - u->qr) <= (uint32_t)keep)
        return 0;
    UiCmd *c = &u->q[w % UI_QUEUE];
    c->op = (uint8_t)op;
    c->a = (uint8_t)a;
    c->b = (uint8_t)b;
    c->v = (int16_t)v;
    __asm__ volatile("" ::: "memory");
    u->qw = w + 1;
    return 1;
}

static void put(Ui *u, int32_t *i, int32_t op, int32_t a, int32_t b, int32_t v) {
    if (u->sent[*i] != v) {
        if (push(u, 64, op, a, b, v))
            u->sent[*i] = (int16_t)v;
        else
            u->dirty = 1;
    }
    (*i)++;
}

static void sync(Ui *u) {
    UiGen *g = G(u);
    int32_t i = 0, still = 0;
    u->dirty = 0;
    share(&u->s);
    if (u->page != PG_GLO || u->sub != 2)
        u->all = 0;
    put(u, &i, C_SCENE, 0, 0, u->s.scene);
    put(u, &i, C_PRESET, 0, 0, u->s.preset);
    put(u, &i, C_TUNE, 0, 0, u->s.glo.tune);
    put(u, &i, C_HOLD, 0, 0, u->hold);
    const int32_t lo[6] = {LENS[u->len], u->level, u->fit, u->mute, u->quant, u->ltrans};
    for (int32_t j = 0; j < 6; j++)
        put(u, &i, C_LOOPER, j, 0, lo[j]);
    for (int32_t j = 0; j < 4; j++) {
        if (u->sent[i] != g->home[j])
            u->set[j] = u->ms;
        put(u, &i, C_KNOB, j, 0, g->home[j]);
    }
    for (int32_t l = 0; l < LAYERS; l++)
        for (int32_t f = 0; f < 4; f++)
            put(u, &i, C_LAYER, l, f, g->lay[l][f]);
    for (int32_t l = 0; l < LAYERS; l++)
        for (int32_t f = 0; f < M_N; f++)
            put(u, &i, C_LAY, l, f, (f == M_WIDTH || f == M_PAN) && g->fx[l][f] == 50 ? -1 : g->fx[l][f]);
    for (int32_t j = 1; j < 4; j++)
        put(u, &i, C_GLOBAL, 11 + j, 0, g->space[j]);
    for (int32_t j = 0; j < 4; j++)
        put(u, &i, C_GLOBAL, 8 + j, 0, g->flt[j]);
    for (int32_t j = 0; j < 4; j++)
        if (!g->free[j])
            still |= 1 << j;
    const int32_t w[8] = {g->manual || g->note < 101 ? -1 : g->note - 101,
                          g->manual ? -1 : g->color - 1,
                          -1,
                          g->manual ? g->notes : 0,
                          g->bpm,
                          g->space[0],
                          still,
                          u->playing};
    for (int32_t j = 0; j < 8; j++)
        put(u, &i, C_GLOBAL, j, 0, w[j]);
    put(u, &i, C_GLOBAL, 15, 0, g->swing);
    put(u, &i, C_GLOBAL, 16, 0, g->human);
    put(u, &i, C_GLOBAL, 18, 0, ~g->still & 15);
    for (int32_t p = 0; p < 6; p++)
        for (int32_t j = 0; j < K_N; j++)
            put(u, &i, C_PARAM, p, j, u->s.key[p].p[j]);
}

void ui_apply(Ui *u, V2 *e) {
    You *y = e->you;
    uint32_t r = u->qr, w = u->qw;
    for (; r != w; r++) {
        const UiCmd *c = &u->q[r % UI_QUEUE];
        int32_t v = c->v;
        switch (c->op) {
        case C_SCENE:
            w_scene(e, (uint32_t)v);
            break;
        case C_PRESET:
            w_preset(e, (uint32_t)v);
            break;
        case C_TUNE:
            w_tune(e, v);
            break;
        case C_HOLD:
            w_hold(e, v);
            break;
        case C_LOOPER:
            if (c->a == 0)
                y->want = (uint8_t)v;
            else if (c->a == 1)
                y->loud = v;
            else if (c->a == 2)
                y->asis = v != 0;
            else if (c->a == 4)
                y->quant = (uint8_t)(v & 3);
            else if (c->a == 5)
                y->trans = lim(v, -24, 24);
            else
                y->mute = v != 0;
            break;
        case C_KNOB:
            w_knob(e, c->a, v);
            break;
        case C_LAYER:
            w_ctl(e, c->a, c->b, v);
            break;
        case C_LAY:
            w_layer(e, c->a, c->b, v);
            break;
        case C_GLOBAL:
            w_harm(e, c->a, v);
            break;
        case C_PARAM:
            w_param(e, c->a, c->b, v);
            break;
        case C_KEY:
            w_key(e, c->a, v);
            break;
        case C_REC:
            w_rec(e);
            break;
        case C_UNREC:
            w_unrec(e, v);
            break;
        default:
            break;
        }
    }
    u->qr = r;
}

static int32_t live_home(Ui *u, int32_t i) {
    int32_t new_ = u->ms - u->set[i] <= 300;
    return new_ && u->from[i] >= 0
               ? u->from[i]
               : lim(G(u)->home[i] * 65536 + (u->heard && !new_ ? u->info[112 + i] * 256 : 0), 0, 100 << 16);
}

static int32_t live_bpm(Ui *u) {
    return u->heard ? u->info[1] : G(u)->bpm >= 0 ? G(u)->bpm : SCENES[u->s.scene].bpm;
}

static int32_t live_echo(Ui *u) {
    int32_t b = live_bpm(u);
    return b >= 113 ? 3 : b >= 75 ? 2 : b >= 57 ? 3 : 0;
}

static int32_t live_room(Ui *u) {
    return u->heard ? u->info[6] : 50;
}

static int32_t live_flt(Ui *u, int32_t i) {
    static const uint8_t F[4] = {0, 30, 0, 30};
    return u->heard ? u->info[51 + i] : i ? F[i] : G(u)->home[1];
}

static int32_t live_own(Ui *u, int32_t l, int32_t k) {
    static const uint8_t F[5] = {100, 30, 50, 0, 0};
    return u->heard ? u->info[59 + l * 5 + k] : F[k];
}

static int32_t live_layer(Ui *u, int32_t l, int32_t f) {
    return u->heard ? u->info[(l == 6 ? 55 : 10 + l * 4) + f] : f == 2 ? -1 : 50;
}

static uint32_t live_notes(const Ui *u) {
    const UiGen *g = &u->s.gen[u->s.scene];
    return g->manual ? g->notes : u->heard ? (uint32_t)u->info[2] : 0;
}

enum { L_EMPTY, L_ARMED, L_REC, L_PLAY, L_DUB };

static int32_t lstate(const Ui *u) {
    return u->heard ? u->info[34] : L_EMPTY;
}

static int32_t lbars(const Ui *u) {
    return u->heard ? u->info[36] : 0;
}

static int32_t ltakes(const Ui *u) {
    return u->heard ? u->info[37] : 0;
}

static int32_t recording(const Ui *u) {
    return lstate(u) == L_REC || lstate(u) == L_DUB;
}

static int32_t toggling(const Ui *u) {
    return u->page == PG_SEL && u->sub == 3 && u->s.gen[u->s.scene].manual;
}

enum { D_ALL, D_GEN, D_KEY };

typedef struct {
    const char *btn, *title;
    uint8_t dom, n;
    const char *sub[8];
} Page;

static const Page PAGES[10] = {
    {"HOME", "HOME", D_GEN, 0, {0}},
    {"SEL", "MUSIC", D_GEN, 6, {"MAIN KNOBS", "RHYTHM", "EVOLVING", "HARMONY", "FILTER", "SPACE"}},
    {"EDIT", "EDIT", D_GEN, 8, {"KEYS", "PAD", "ACCENTS", "BASS", "KICK", "SNARE", "HATS", "PERC"}},
    {"SEQ", "LOOP", D_KEY, 2, {"RECORD", "TIMING"}},
    {"GLO", "GLOBAL", D_ALL, 3, {"SOUND", "STATUS BAR", "DEVICE"}},
    {"FX", "FX", D_KEY, 4, {"SPACE", "FILTER", "CHORUS", "ECHO"}},
    {"ENV", "ENVELOPE", D_KEY, 0, {0}},
    {"LFO", "LFO", D_KEY, 3, {"LFO 1", "LFO 2", "TIMING"}},
    {"ARP", "ARPEGGIO", D_KEY, 3, {"PLAYING", "ARP", "FEEL"}},
    {"SAVE", "SAVE", D_ALL, 0, {0}}};
static const Page OWN[3] = {{"FX", "FX", D_GEN, 3, {"SPACE", "FILTER", "CHORUS"}},
                            {"ENV", "ENVELOPE", D_GEN, 0, {0}},
                            {"LFO", "LFO", D_GEN, 3, {"LFO 1", "LFO 2", "TIMING"}}};
static const Page EDIT_KEYS = {
    "EDIT", "EDIT", D_KEY, 8, {"KEYS", "PAD", "ACCENTS", "BASS", "KICK", "SNARE", "HATS", "PERC"}};

static int32_t ownable(int32_t p) {
    return p >= PG_FX && p <= PG_LFO;
}

static int32_t owned(const Ui *u) {
    return u->tgt >= 0 && ownable(u->page);
}

static const Page *PG(const Ui *u) {
    return owned(u) ? &OWN[u->page - PG_FX] : u->page == PG_EDIT && !u->sub ? &EDIT_KEYS : &PAGES[u->page];
}

static const char *beside(const Ui *u, const Page *p, int32_t d) {
    return p->n < 2 || (p->n == 2 && (d < 0) == !u->sub) ? "" : p->sub[wrap(u->sub + d, p->n)];
}

static const char *sound_of(const Ui *u) {
    return owned(u) ? LAYER[u->tgt] : u->page == PG_EDIT && u->sub ? LAYER[ORDER[u->sub - 1]] : "";
}

static Names MAIN[4] = {"ENERGY", "BRIGHT", "TEXTURE", "EVOLVE"};
static Names OFFON[] = {"OFF", "ON"}, WAVES[] = {"SINE", "TRIANGLE", "SQUARE", "S&H", "SAW UP", "SAW DOWN"},
             SYNCS[] = {"", "4 BARS", "2 BARS", "1 BAR", "1/2", "1/4", "1/8", "1/16"};

static UiKnob *knob(Ui *u, const char *label, int32_t type) {
    UiKnob *k = &u->kn[u->nk++];
    uint8_t *z = (uint8_t *)k;
    for (uint32_t i = 0; i < sizeof *k; i++)
        z[i] = 0;
    k->label = label;
    k->type = (uint8_t)type;
    k->unit = "";
    return k;
}

static UiKnob *range(Ui *u, const char *label, int8_t *p, int16_t *q, int32_t may, int32_t live, int32_t lo,
                     int32_t hi, int32_t by, const char *unit) {
    UiKnob *k = knob(u, label, T_NUM);
    int32_t v = p ? *p : *q;
    k->p = p;
    k->q = q;
    k->may = (uint8_t)may;
    k->live = (int16_t)live;
    k->lo = (int16_t)lo;
    k->hi = (int16_t)hi;
    k->by = (int16_t)by;
    k->unit = unit;
    if (may && v == -1) {
        k->now_auto = 1;
        v = live;
    }
    k->pct = (int16_t)(lim(v - lo, 0, hi - lo) * 92 / (hi - lo));
    k->part = (int16_t)lim(v - lo, 0, hi - lo);
    k->of = (int16_t)(hi - lo);
    k->bar = 1;
    add(addn(k->text, v), unit);
    return k;
}

static UiKnob *num(Ui *u, const char *label, int8_t *p) {
    return range(u, label, p, 0, 0, 0, 0, 100, 4, "");
}

static UiKnob *aut(Ui *u, const char *label, int8_t *p, int32_t live) {
    return range(u, label, p, 0, 1, live, 0, 100, 4, "");
}

static UiKnob *list(Ui *u, const char *label, int8_t *p, Names *names, int32_t n, int32_t may, int32_t live) {
    UiKnob *k = knob(u, label, T_LIST);
    int32_t v = *p;
    k->p = p;
    k->names = names;
    k->n = (uint8_t)n;
    k->may = (uint8_t)may;
    if (may && v == -1) {
        k->now_auto = 1;
        v = live;
    }
    k->part = (int16_t)lim(v, 0, n - 1);
    k->of = (int16_t)(n - 1);
    add(k->text, v >= 0 && v < n ? names[v] : "MIXED");
    return k;
}

static void fixed(Ui *u, const char *label, const char *text) {
    add(knob(u, label, T_FIXED)->text, text);
}

static void shape(Ui *u, const char *label, int8_t *p, int32_t start) {
    UiKnob *k = aut(u, label, p, start);
    k->how = H_SHAPE;
    if (*p == -1) {
        add(k->text, "BY SOUND");
        k->bar = 0;
        k->part = 0;
    }
}

static void nums(Ui *u, int8_t *p, const char *a, const char *b, const char *c, const char *d) {
    num(u, a, p);
    num(u, b, p + 1);
    num(u, c, p + 2);
    if (d)
        num(u, d, p + 3);
}

#define LIST(u, label, p, names) list(u, label, p, names, (int32_t)(sizeof names / sizeof *names), 0, 0)

static void timing(Ui *u) {
    static Names Q[] = {"OFF", "1/16", "1/8", "1/4"};
    LIST(u, "QUANTIZE", &u->quant, Q);
    range(u, "TRANSPOSE", &u->ltrans, 0, 0, 0, -12, 12, 1, "");
}

static void pan(Ui *u, int8_t *p) {
    UiKnob *k = range(u, "PAN", p, 0, 0, 0, 0, 100, 2, "");
    int32_t v = *p - 50;
    k->how = H_PAN;
    if (!v)
        add(k->text, "CENTER");
    else
        addn(add(k->text, v < 0 ? "LEFT " : "RIGHT "), (v < 0 ? -v : v) * 2);
}

static void lfo(Ui *u, int8_t *o, int8_t *sync, Names *moves, int32_t n, int32_t how) {
    UiKnob *k = list(u, "MOVES", o + 3, moves, n, 0, 0);
    k->how = (uint8_t)how;
    if (how == H_KEYMOVES) {
        if (o[3] == 4)
            add(k->text, "SHIMMER");
        else if (o[3] > 4) {
            k->part = 4;
            add(k->text, moves[4]);
        }
    }
    num(u, "DEPTH", o + 1);
    k = num(u, "RATE", o);
    k->how = H_RATE;
    k->sync = sync;
    if (*sync) {
        add(k->text, SYNCS[*sync & 7]);
        k->bar = 0;
    }
    LIST(u, "WAVE", o + 2, WAVES);
}

static void ownknobs(Ui *u) {
    int32_t l = u->tgt;
    int8_t *o = G(u)->fx[l];
    static Names TYPES[] = {"LOW PASS", "BAND PASS", "HIGH PASS"},
                 MOVES[] = {"VOLUME", "PITCH", "CUTOFF", "PAN", "REVERB"};
    if (u->page == PG_FX) {
        if (u->sub == 0) {
            aut(u, "REVERB", o + M_WET, live_own(u, l, 2));
            aut(u, "ECHO", o + M_ECHO, live_own(u, l, 4));
            num(u, "WIDTH", o + M_WIDTH);
            pan(u, o + M_PAN);
        } else if (u->sub == 1) {
            LIST(u, "TYPE", o + M_TYPE, TYPES);
            aut(u, "CUTOFF", o + M_CUT, live_own(u, l, 0));
            aut(u, "RESONANCE", o + M_RES, live_own(u, l, 1));
            aut(u, "DRIVE", o + M_DRIVE, live_own(u, l, 3));
        } else {
            num(u, "CHORUS", o + M_CHO);
            num(u, "RATE", o + M_CRATE);
        }
    } else if (u->page == PG_ENV) {
        shape(u, "ATTACK", o + M_A, 0);
        shape(u, "DECAY", o + M_D, 60);
        shape(u, "SUSTAIN", o + M_S, o[M_D] == -1 ? 100 : l ? 0 : 40);
        if (l > 2)
            fixed(u, "RELEASE", "NOT USED");
        else
            shape(u, "RELEASE", o + M_R, 40);
    } else if (u->sub == 2) {
        num(u, "LFO 1 PHASE", o + M_L1 + 5);
        num(u, "LFO 2 PHASE", o + M_L2 + 5);
    } else {
        int8_t *b = u->sub ? o + M_L2 : o + M_L1;
        lfo(u, b, b + 4, MOVES, 5, H_PLAIN);
    }
}

static void knobs(Ui *u) {
    UiGen *g = G(u);
    int8_t *k = K(u);
    UiGlo *o = &u->s.glo;
    int32_t s = u->sub;
    u->nk = 0;
    if (owned(u)) {
        ownknobs(u);
        return;
    }
    switch (u->page) {
    case PG_HOME:
        for (int32_t i = 0; i < 4; i++) {
            int8_t now = (int8_t)((live_home(u, i) + 32768) >> 16);
            UiKnob *q = range(u, MAIN[i], &now, 0, 0, 0, 0, 100, 2, "");
            q->p = &g->home[i];
            q->live = now;
            q->how = H_MAIN;
            q->now_auto = ~g->still >> i & 1;
        }
        break;
    case PG_SEL:
        if (!s) {
            static Names R[] = {"OFF", "AUTO"};
            for (int32_t i = 0; i < 4; i++) {
                int8_t on = (int8_t)(~g->still >> i & 1);
                UiKnob *q = LIST(u, MAIN[i], &on, R);
                q->p = &g->still;
                q->how = H_ROAM;
            }
        } else if (s == 1) {
            range(u, "TEMPO", 0, &g->bpm, 1, live_bpm(u), 50, 150, 2, " BPM");
            aut(u, "SWING", &g->swing, u->heard ? u->info[109] : 0);
            aut(u, "HUMAN", &g->human, u->heard ? u->info[110] : 50);
        } else if (s == 3) {
            static Names N[] = {"AUTO", "MANUAL"};
            UiKnob *m = list(u, "NOTES", &g->manual, N, 2, 0, 0);
            m->how = H_NOTES;
            if (g->manual) {
                fixed(u, "ROOT NOTE", "BY KEYS");
            } else {
                static Names T[12] = {"C",       "C SHARP", "D",       "D SHARP", "E",       "F",
                                      "F SHARP", "G",       "G SHARP", "A",       "A SHARP", "B"};
                int8_t h = (int8_t)(g->note < 101 ? -1 : g->note - 101);
                int32_t at = u->heard ? lim(u->info[3], 0, 11) : 0;
                UiKnob *q = list(u, "ROOT NOTE", &h, T, 12, 1, at);
                q->p = &g->note;
                q->live = (int16_t)at;
                q->how = H_HOME;
            }
            static Names C[7] = {"PHRYGIAN", "MINOR 9", "DORIAN", "SPARSE", "SUSPENDED", "MAJOR 9", "LYDIAN"};
            int8_t c = (int8_t)(g->color - 1);
            if (g->manual)
                fixed(u, "COLOR", "BY KEYS");
            else {
                int32_t now = u->heard ? lim(u->info[9], 0, 6) : 3;
                UiKnob *q = list(u, "COLOR", &c, C, 7, 1, now);
                q->p = &g->color;
                q->live = (int16_t)now;
                q->how = H_COLOR;
            }
        } else if (s == 4) {
            static Names F[4] = {"LOW PASS", "HIGH PASS", "RESONANCE", "MOTION"};
            static const uint8_t AT[4] = {0, 2, 1, 3};
            for (int32_t i = 0; i < 4; i++)
                aut(u, F[i], &g->flt[AT[i]], live_flt(u, AT[i]));
        } else if (s == 5) {
            static Names T[] = {"1/16", "1/8 T", "1/8", "1/8 DOT"};
            aut(u, "ROOM", &g->space[0], live_room(u));
            list(u, "ECHO TIME", &g->space[1], T, 4, 1, live_echo(u));
            aut(u, "ECHOES", &g->space[2], lim(30 + (live_room(u) * 6 + 5) / 10, 0, 100));
            aut(u, "MOTION", &g->space[3], 30);
        } else {
            static Names E[4] = {"HARMONY", "PATTERNS", "SOUNDS", "TONE"}, FR[] = {"FROZEN", "AUTO"};
            for (int32_t i = 0; i < 4; i++)
                if (!i && g->manual)
                    fixed(u, E[i], "BY KEYS");
                else
                    LIST(u, E[i], &g->free[i], FR);
        }
        break;
    case PG_EDIT:
        if (!s) {
            static Names V[] = {"FELT", "WOOD", "GLASS", "PAD"};
            num(u, "LEVEL", k + K_LEVEL);
            num(u, "TONE", k + K_TONE);
            LIST(u, "SOUND", k + K_VOICE, V);
            num(u, "DETUNE", k + K_DETUNE);
            break;
        }
        {
            int32_t l = ORDER[s - 1];
            int8_t *p = g->lay[l];
            aut(u, "LEVEL", p, live_layer(u, l, 0));
            aut(u, "TONE", p + 1, live_layer(u, l, 1));
            list(u, "SOUND", p + 2, SOUND[l], SOUNDS[l], 1, live_layer(u, l, 2));
            aut(u, "ACTIVITY", p + 3, live_layer(u, l, 3));
            break;
        }
    case PG_SEQ:
        if (s) {
            timing(u);
            break;
        }
        if (lstate(u) == L_REC)
            fixed(u, "LENGTH", "RECORDING");
        else if (ltakes(u)) {
            UiKnob *q = knob(u, "LENGTH", T_FIXED);
            add(addn(q->text, lbars(u)), lbars(u) > 1 ? " BARS" : " BAR");
        } else {
            static Names N[] = {"UNTIL REC", "1 BAR", "2 BARS", "4 BARS", "8 BARS", "16 BARS"};
            LIST(u, "LENGTH", &u->len, N);
        }
        {
            static Names F[] = {"IN HARMONY", "AS PLAYED"}, M[] = {"ON", "MUTED"};
            num(u, "LEVEL", &u->level);
            LIST(u, "NOTES", &u->fit, F);
            LIST(u, "LOOP", &u->mute, M);
        }
        break;
    case PG_GLO:
        if (s == 1) {
            static Names B[2] = {"LEFT", "MIDDLE"};
            for (int32_t i = 0; i < 2; i++)
                LIST(u, B[i], &o->bar[i], SLOTS);
        } else if (s) {
            static Names L[] = {"ALL", "ONLY YOURS", "OFF"};
            range(u, "SCREEN", &o->screen, 0, 0, 0, 20, 100, 5, "%");
            LIST(u, "KEYS LIGHTS", &o->lights, L);
            static Names A[] = {"NO", "PRESS SAVE"};
            LIST(u, "RESET ALL", &u->all, A);
            fixed(u, "VERSION", VERSION);
        } else {
            static Names T[] = {"OFF", "15 MIN", "25 MIN", "45 MIN", "60 MIN"};
            range(u, "TUNING", 0, &o->tune, 0, 0, 420, 460, 1, " HZ");
            range(u, "KEYS TRANSPOSE", &o->trans, 0, 0, 0, -12, 12, 1, "");
            LIST(u, "TIMER", &o->timer, T)->how = H_TIMER;
        }
        break;
    case PG_FX:
        if (s == 0) {
            num(u, "REVERB", k + K_REVERB);
            num(u, "ECHO", k + K_DMIX);
            num(u, "WIDTH", k + K_WIDTH);
            pan(u, k + K_PAN);
        } else if (s == 1) {
            static Names T[] = {"OFF", "LOW PASS", "BAND PASS", "HIGH PASS"};
            LIST(u, "TYPE", k + K_FTYPE, T);
            nums(u, k + K_CUT, "CUTOFF", "RESONANCE", "DRIVE", 0);
        } else if (s == 3) {
            static Names T[] = {"1/16", "1/8 T", "1/8", "1/4 T", "1/8 DOT", "1/4", "1/2 T", "1/4 DOT"};
            LIST(u, "TIME", k + K_DTIME, T);
            num(u, "FEEDBACK", k + K_DBACK);
            num(u, "TONE", k + K_DTONE);
        } else {
            num(u, "CHORUS", k + K_CHORUS);
            num(u, "RATE", k + K_CRATE);
        }
        break;
    case PG_ENV:
        nums(u, k + K_A, "ATTACK", "DECAY", "SUSTAIN", "RELEASE");
        break;
    case PG_LFO: {
        static Names M[] = {"VOLUME", "PITCH", "TONE", "PAN", "DETUNE"}, ST[] = {"EACH NOTE", "FREE"};
        if (s == 2) {
            num(u, "LFO 1 FADE-IN", k + K_DELAY1);
            LIST(u, "LFO 1 START", k + K_FREE1, ST);
            num(u, "LFO 2 FADE-IN", k + K_DELAY2);
            LIST(u, "LFO 2 START", k + K_FREE2, ST);
        } else
            lfo(u, k + K_LFO + s * 4, k + (s ? K_SYNC2 : K_SYNC1), M, 5, H_KEYMOVES);
        break;
    }
    case PG_ARP:
        if (!s) {
            static Names V[] = {"POLY", "MONO", "LEGATO"}, W[] = {"ALL NOTES", "IN HARMONY"};
            LIST(u, "HOLD", &u->hold, OFFON);
            LIST(u, "VOICES", k + K_MONO, V);
            num(u, "GLIDE", k + K_GLIDE);
            LIST(u, "NOTES", k + K_FIT, W);
        } else if (s == 2) {
            static Names R[] = {"OFF", "X2", "X3", "X4"};
            num(u, "SWING", k + K_SWING);
            range(u, "CHANCE", k + K_CHANCE, 0, 0, 0, 5, 100, 5, "%");
            LIST(u, "REPEATS", k + K_REPEAT, R);
        } else {
            static Names M[] = {"OFF", "UP", "DOWN", "INCLUSIVE", "EXCLUSIVE", "RANDOM", "ORDER", "CHORD"},
                         R[] = {"1 BAR", "1/2",   "1/4",  "1/8 DOT", "1/4 T",
                                "1/8",   "1/8 T", "1/16", "1/16 T",  "1/32"},
                         O[] = {"1", "2", "3", "4"};
            LIST(u, "MODE", k + K_ARP, M);
            LIST(u, "RATE", k + K_STEP, R);
            LIST(u, "OCTAVES", k + K_OCT, O);
            range(u, "GATE", k + K_GATE, 0, 0, 0, 10, 100, 5, "%");
        }
        break;
    default: {
        static Names W[] = {"SCENE", "KEYS PRESET", "GLOBAL"}, D[] = {"SAVE", "RESET"};
        LIST(u, "WHAT", &u->what, W);
        LIST(u, "DO", &u->act, D);
        break;
    }
    }
}

#define REST 350

static int32_t stops(const Ui *u, int32_t e) {
    return u->dial[e] && u->ms - u->dial[e] < REST;
}

static int32_t round_(const Ui *u, int32_t e, int32_t v, int32_t d, int32_t n) {
    int32_t to = v + d;
    return to >= 0 && to < n ? to : stops(u, e) ? v : wrap(to, n);
}

static void scene(Ui *u, int32_t e, int32_t d) {
    int32_t at = 0;
    while (NEXT_SCENE[at] != u->s.scene)
        at++;
    u->s.scene = NEXT_SCENE[round_(u, e, at, d, 4)];
}

static void theme(Ui *u, int32_t e, int32_t d) {
    int32_t at = 0;
    while (NEXT_THEME[at] != u->s.glo.theme)
        at++;
    u->s.glo.theme = (int8_t)NEXT_THEME[round_(u, e, at, d, THEMES)];
}

static void turn(Ui *u, int32_t i, int32_t d) {
    knobs(u);
    if (i >= u->nk)
        return;
    UiKnob *k = &u->kn[i];
    UiGen *g = G(u);
    int32_t v = k->p ? *k->p : k->q ? *k->q : 0, to;
    if (k->how == H_RATE && (*k->sync || (d > 0 && v >= k->hi))) {
        *k->sync = (int8_t)lim(*k->sync + d, 0, 7);
        return;
    }
    int32_t e = E_KNOB1 + i;
    if (k->how == H_KEYMOVES) {
        v = round_(u, e, v > 4 ? 4 : v, d, 5);
        *k->p = (int8_t)(v == 4 ? 5 : v);
        return;
    }
    if (k->how == H_COLOR) {
        static const uint8_t AT[8] = {0, 1, 3, 2, 5, 4, 6, 7};
        *k->p = (int8_t)AT[round_(u, e, AT[lim(v, 0, 7)], d, 8)];
        return;
    }
    if (k->how == H_HOME) {
        to = round_(u, e, v < 101 ? 0 : v - 100, d, 13);
        *k->p = (int8_t)(to ? 100 + to : -1);
        return;
    }
    if (k->how == H_NOTES) {
        if (!g->manual)
            g->notes = (uint16_t)live_notes(u);
        g->manual ^= 1;
        return;
    }
    if (k->how == H_MAIN)
        v = k->live;
    if (k->how == H_ROAM) {
        int32_t on = ~g->still >> i & 1;
        if (round_(u, e, on, d, 2) == on)
            return;
        if (on)
            g->home[i] = (int8_t)((live_home(u, i) + 32768) >> 16);
        g->still ^= (int8_t)(1 << i);
        return;
    }
    if (u->page == PG_HOME && i == 3 && d > 0 && v >= k->hi) {
        if (!stops(u, e) && u->ms - u->evolved > 900) {
            u->evolved = u->ms;
            push(u, 64, C_GLOBAL, 17, 0, 1);
            toast(u, "EVOLVING NOW", "");
        }
        return;
    }
    if (k->type == T_NUM) {
        to = v + d * k->by;
        if (k->may && v == -1)
            to = lim(k->live + d * k->by, k->lo, k->hi);
        else
            to = k->may && ((to < k->lo && v == k->lo) || (to > k->hi && v == k->hi)) && !stops(u, e)
                     ? -1
                     : lim(to, k->lo, k->hi);
    } else if (k->type == T_LIST) {
        to = round_(u, e, v + k->may, d, k->n + k->may) - k->may;
    } else
        return;
    if (k->how == H_MAIN)
        push(u, 64, C_KNOB, i, 0, to), u->set[i] = u->ms, u->from[i] = -1;
    if (k->p)
        *k->p = (int8_t)to;
    else
        *k->q = (int16_t)to;
    if (k->how == H_TIMER)
        u->left = TIMER[u->s.glo.timer] * 60000;
}

static void go(Ui *u, int32_t p) {
    if (!ownable(p) && p != PG_SAVE)
        u->tgt = -1;
    else if (u->page == PG_EDIT && ownable(p))
        u->tgt = (int8_t)(u->sub ? ORDER[u->sub - 1] : -1);
    if (p != u->page) {
        if (u->page != PG_SAVE)
            u->back = u->page;
        u->page = (uint8_t)p;
        u->sub = 0;
    }
}

void ui_encoder(Ui *u, int32_t e, int32_t d) {
    int32_t one = d < 0 ? -1 : 1, n = PG(u)->n;
    for (; d; d -= one) {
        if (e == E_SELECT && u->page != PG_HOME) {
            u->turned = -1;
            if (n)
                u->sub = (uint8_t)round_(u, e, u->sub, one, n);
            else
                toast(u, "ONLY ONE PAGE HERE", "");
        } else if (e == E_SELECT) {
            u->s.preset = (uint8_t)round_(u, e, u->s.preset, one, 6);
            toast(u, PRESET[u->s.preset], "KEYS PRESET");
        } else if (e == E_PRESETS) {
            char b[28];
            int32_t at[4];
            for (int32_t j = 0; j < 4; j++)
                at[j] = u->playing ? live_home(u, j) : -1;
            scene(u, e, one);
            for (int32_t j = 0; j < 4; j++) {
                u->from[j] = at[j];
                u->set[j] = u->ms;
            }
            add(add(b, u->playing ? "GOING TO " : ""), SCENES[u->s.scene].name);
            toast(u, b, u->playing ? "THE MUSIC GLIDES THERE" : "STARTS WITH PLAY");
        } else if (e == E_ALGORITHM) {
            theme(u, e, one);
            toast(u, THEME[u->s.glo.theme], "THEME");
        } else if (e >= E_KNOB1 && e <= E_KNOB4) {
            turn(u, e - E_KNOB1, one);
            u->turned = (int8_t)(e - E_KNOB1);
            u->turned_at = u->ms;
        }
        if (e >= 0 && e < 7)
            u->dial[e] = u->ms ? u->ms : 1;
    }
    sync(u);
}

typedef struct {
    const char *name;
    void *now, *was;
    uint32_t n;
} Saving;

static Saving saving(Ui *u) {
    Saving w;
    if (u->what == 0) {
        w.name = SCENES[u->s.scene].name;
        w.now = G(u);
        w.was = &u->saved.gen[u->s.scene];
        w.n = sizeof(UiGen);
    } else if (u->what == 1) {
        w.name = PRESET[u->s.preset];
        w.now = &u->s.key[u->s.preset];
        w.was = &u->saved.key[u->s.preset];
        w.n = sizeof(UiKey);
    } else {
        w.name = "GLOBAL";
        w.now = &u->s.glo;
        w.was = &u->saved.glo;
        w.n = sizeof(UiGlo);
    }
    return w;
}

static void live0(Ui *u) {
    u->hold = u->len = u->fit = u->mute = u->quant = u->ltrans = u->oct = u->all = 0;
    u->level = 80;
    u->left = TIMER[u->s.glo.timer] * 60000;
}

static void reset_all(Ui *u) {
    uint8_t at = u->s.scene;
    int8_t t = u->s.glo.theme;
    ui_defaults(&u->s);
    u->s.scene = at;
    u->s.glo.theme = t;
    u->saved = u->s;
    live0(u);
    u->save_state = 1;
    toast(u, "ALL SETTINGS", "RESET");
}

void ui_button(Ui *u, int32_t b, int32_t on) {
    if (b == B_REC) {
        if (on) {
            u->rec_down = 1;
            u->rec_step = 0;
            u->rec_at = u->ms;
        } else if (u->rec_down) {
            u->rec_down = 0;
            if (!u->rec_step) {
                u->playing = 1;
                if (lstate(u) == L_PLAY)
                    u->mute = 0;
                sync(u);
                push(u, 0, C_REC, 0, 0, 0);
            }
        }
        return;
    }
    if (!on)
        return;
    if (b == B_PLAY) {
        u->playing ^= 1;
        if (u->playing && !u->left)
            u->left = TIMER[u->s.glo.timer] * 60000;
        toast(u, u->playing ? "PLAYING" : "PAUSED", u->playing ? "" : "YOUR KEYS STILL PLAY");
    } else if (b == B_OCT_DOWN || b == B_OCT_UP) {
        char t[16];
        u->oct = (int8_t)lim(u->oct + (b == B_OCT_UP ? 1 : -1), -3, 3);
        addn(add(t, u->oct > 0 ? "OCTAVE +" : "OCTAVE "), u->oct);
        toast(u, t, "YOUR KEYS");
    } else if (b == B_SAVE) {
        if (u->all)
            reset_all(u);
        else if (u->page != PG_SAVE) {
            u->what = u->act = 0;
            go(u, PG_SAVE);
        } else {
            Saving w = saving(u);
            int32_t reset = u->act;
            if (reset) {
                if (u->what == 0)
                    newgen(G(u), u->s.scene);
                else if (u->what == 1)
                    newkey(&u->s.key[u->s.preset], u->s.preset);
                else {
                    int8_t t = u->s.glo.theme;
                    newglo(&u->s.glo);
                    u->s.glo.theme = t;
                    u->left = TIMER[u->s.glo.timer] * 60000;
                }
            }
            copy(w.was, w.now, w.n);
            u->saved.scene = u->s.scene;
            u->saved.preset = u->s.preset;
            if (u->what == 1)
                share(&u->saved);
            u->save_state = 1;
            go(u, u->back);
            toast(u, w.name, reset ? "RESET" : "SAVED");
        }
    } else {
        static const uint8_t TO[12] = {0,       0,      PG_FX,   PG_SEL, PG_ENV, PG_LFO,
                                       PG_EDIT, PG_GLO, PG_HOME, 0,      PG_ARP, PG_SEQ};
        int32_t p = TO[b], l = u->tgt, n = PG(u)->n;
        u->turned = -1;
        if (p == u->page) {
            if (n)
                u->sub = (uint8_t)((u->sub + 1) % n);
        } else {
            go(u, p);
            if (p == PG_EDIT && l >= 0)
                for (int32_t i = 0; i < LAYERS; i++)
                    if (ORDER[i] == l)
                        u->sub = (uint8_t)(i + 1);
        }
    }
    sync(u);
}

static int32_t midi(const Ui *u, int32_t k) {
    return UI_KEY0 + k + u->oct * 12 + u->s.glo.trans;
}

void ui_note(Ui *u, int32_t m, int32_t on) {
    if (m >= 0 && m < 128)
        push(u, 0, C_KEY, m, 0, on);
}

void ui_key(Ui *u, int32_t k, int32_t on) {
    if (k < 0 || k > 26)
        return;
    if (!on) {
        if (!(u->keys >> k & 1))
            return;
        u->keys &= ~(1u << k);
        if (u->down[k] >= 0)
            ui_note(u, u->down[k], 0);
        return;
    }
    if (u->keys >> k & 1)
        return;
    u->keys |= 1u << k;
    if (toggling(u)) {
        UiGen *g = G(u);
        uint16_t bit = (uint16_t)(1u << (UI_KEY0 + k) % 12);
        u->down[k] = -1;
        if (g->notes == bit) {
            toast(u, "KEEP ONE NOTE", "");
            return;
        }
        g->notes ^= bit;
        sync(u);
        return;
    }
    u->down[k] = (int16_t)midi(u, k);
    sync(u);
    ui_note(u, u->down[k], 1);
}

void ui_tick(Ui *u, uint32_t ms) {
    int32_t dt = (int32_t)(ms - u->ms);
    u->ms = ms;
    if (u->rec_down) {
        uint32_t t = ms - u->rec_at;
        if (t >= 700 && u->rec_step == 0) {
            u->rec_step = 1;
            push(u, 0, C_UNREC, 0, 0, 0);
        }
        if (t >= 2500 && u->rec_step == 1) {
            u->rec_step = 2;
            if (ltakes(u))
                push(u, 0, C_UNREC, 0, 0, 1);
        }
    }
    if (u->playing && u->left > 0) {
        u->left -= dt;
        if (u->left <= 0) {
            u->left = 0;
            u->playing = 0;
            toast(u, "TIMER DONE", "");
            u->dirty = 1;
        }
    }
    if (u->dirty)
        sync(u);

    if (u->s.scene == u->saved.scene && u->s.glo.theme == u->saved.glo.theme) {
        u->passing = 0;
        return;
    }
    uint8_t now = (uint8_t)(1 + u->s.scene * THEMES + u->s.glo.theme);
    if (now != u->passing) {
        u->passing = now;
        u->since = ms;
    } else if (ms - u->since >= 1500) {
        u->saved.scene = u->s.scene;
        u->saved.glo.theme = u->s.glo.theme;
        u->save_last = 1;
    }
}

void ui_info(Ui *u, const int32_t *n) {
    int32_t first = !u->heard, was = u->info[40], gen = u->info[41];
    copy(u->info, n, sizeof u->info);
    u->heard = 1;
    if (n[7] * 256 > u->pulse)
        u->pulse = n[7] * 256;
    if (!first && n[41] != gen)
        u->save_loop = 1;
    if (first ? n[40] == 0 : n[40] == was)
        return;
    char b[28];
    int32_t v = n[39];
    switch (n[38]) {
    case 1:
        toast(u, "READY TO RECORD", "STARTS WITH YOUR FIRST NOTE");
        break;
    case 2:
        toast(u, "RECORDING CANCELLED", "");
        break;
    case 3:
        toast(u, "NOTHING RECORDED", "");
        break;
    case 4:
        add(addn(add(b, "LOOP: "), v), v > 1 ? " BARS" : " BAR");
        toast(u, b, "REC ADDS A TAKE");
        break;
    case 5:
        addn(add(b, "TAKE "), v);
        toast(u, b, "REC ADDS A TAKE");
        break;
    case 6:
        addn(add(b, "ADDING TAKE "), v);
        toast(u, b, "REC TO FINISH");
        break;
    case 7:
        toast(u, "LOOP FULL", "HOLD REC TO REMOVE");
        break;
    case 8:
        toast(u, "LAST TAKE REMOVED", "KEEP HOLDING: CLEAR ALL");
        break;
    case 9:
        toast(u, "LOOP CLEARED", "");
        break;
    default:
        break;
    }
}

static int32_t blink(const Ui *u) {
    return u->ms % 600 < 300;
}

void ui_lights(const Ui *u, uint32_t *bon, uint32_t *bdim, uint32_t *kon, uint32_t *kdim) {
    static const uint8_t AT[10] = {B_HOME, B_SEL, B_EDIT, B_SEQ, B_GLO, B_FX, B_ENV, B_LFO, B_ARP, B_SAVE};
    uint32_t on = 1u << AT[u->page], dim = 0;
    if (u->playing || u->ms % 1200 < 600)
        on |= 1u << B_PLAY;
    if (u->oct < 0)
        on |= 1u << B_OCT_DOWN;
    if (u->oct > 0)
        on |= 1u << B_OCT_UP;
    if (recording(u) || lstate(u) == L_ARMED) {
        if (blink(u))
            on |= 1u << B_REC;
    } else if (ltakes(u))
        dim |= 1u << B_REC;
    *bon = on;
    *bdim = dim;
    on = dim = 0;
    if (u->s.glo.lights < 2) {
        uint32_t in = live_notes(u);
        int32_t shift = toggling(u) ? 0 : u->s.glo.trans;
        for (int32_t k = 0; k < 27; k++) {
            int32_t m = midi(u, k);
            if (!u->s.glo.lights && in >> wrap(UI_KEY0 + k + shift, 12) & 1)
                dim |= 1u << k;
            if (u->keys >> k & 1 ||
                (u->heard && m >= 0 && m < 128 &&
                 ((uint32_t)(u->info[43 + (m >> 5)] | u->info[47 + (m >> 5)]) >> (m & 31) & 1)))
                on |= 1u << k;
        }
    }
    *kon = on;
    *kdim = dim;
}

#include "draw.h"
#include "rings.h"
#include "lines.h"
#include "type.h"
#include "grain.h"
#include "stretch.h"
#include "words.h"
#include "stars.h"

void ui_frame(Ui *u, uint32_t ms) {
    int32_t dt = lim((int32_t)(ms - u->last), 0, 100), theme = u->s.glo.theme;
    u->last = ms;
    int32_t c = part(dt * live_bpm(u), 400000), s = part(dt, 300);
    for (int32_t i = 0; i < 4; i++) {
        for (int32_t j = 0; j < 3; j++)
            u->col[i][j] +=
                (int32_t)((int64_t)(((int32_t)COLOURS[u->s.scene][i][j] << 16) - u->col[i][j]) * c >> 15);
        u->smooth[i] += (int32_t)((int64_t)(live_home(u, i) - u->smooth[i]) * s >> 15);
    }
    knobs(u);
    if (theme != u->before) {
        u->before = (int8_t)theme;
        u->sky.sky.z = 0;
    }
    if (theme == LINES && u->page == PG_HOME)
        rings(u, dt, rgb(u->col[0]), rgb(u->col[1]), rgb(u->col[3]));
    else if (theme == STRETCH && u->page == PG_HOME)
        grain(u, dt);
    else if (theme == WORDS)
        sentence(u, dt);
    else if (theme == STARS)
        sky(u, dt, c);
}

void ui_strip(Ui *u, uint16_t *px, int32_t y0, int32_t h) {
    u->px = px;
    u->y0 = y0;
    u->y1 = y0 + h;
    switch (u->s.glo.theme) {
    case STRETCH:
        stretch(u);
        break;
    case WORDS:
        words(u);
        break;
    case STARS:
        stars(u);
        break;
    default:
        lines(u);
        break;
    }
}

void ui_restart(Ui *u) {
    u->qr = u->qw;
    for (int32_t i = 0; i < UI_SENT; i++)
        u->sent[i] = UNSENT;
    for (int32_t j = 0; j < 4; j++)
        u->from[j] = -1;
    u->heard = u->hits_ok = 0;
    sync(u);
}

void ui_init(Ui *u, UiView *v, const UiSave *saved) {
    uint8_t *z = (uint8_t *)u;
    for (uint32_t i = 0; i < sizeof *u; i++)
        z[i] = 0;
    if (saved)
        u->saved = *saved;
    else
        ui_defaults(&u->saved);
    u->v = v;
    v->lo = 240;
    v->hi = 0;
    u->sky.here = u->sky.laid = u->turned = -1;
    if (u->saved.glo.theme < 0 || u->saved.glo.theme >= THEMES)
        u->saved.glo.theme = STRETCH;
    share(&u->saved);
    u->s = u->saved;
    u->tgt = -1;
    live0(u);
    u->battery = u->volume = -1;
    for (int32_t i = 0; i < 4; i++) {
        for (int32_t j = 0; j < 3; j++)
            u->col[i][j] = (int32_t)COLOURS[u->s.scene][i][j] << 16;
        u->smooth[i] = u->grain.tall[i] = G(u)->home[i] << 16;
    }
    for (int32_t i = 0; i < 5; i++)
        u->ring[i].on = 32768;
    ui_restart(u);
}
