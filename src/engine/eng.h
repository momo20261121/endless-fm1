/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026-2027 momo20261121 */
#ifndef V2_H
#define V2_H
#include <stdint.h>

enum { OLD, SUB, ROLL, EDGE, GROWL };

typedef struct {
    uint8_t st, c, len, v, sl;
} BN;

enum { HAZE = 1, DRIFT, STRINGS, CLOUD, PULSE };

enum { KEYS = 1, MARIMBA, STRING, BLIP, METAL, HOLLOW, ACID };

enum { CLAP = 1, SNARE };

enum { GONG = 1, SHAKE, OPENED, RIDE, NONE };

#define PART 10

enum { ENERGY, BRIGHT, TEXTURE, EVOLVE };

enum { H_BASS, H_PAD, H_HATS, H_HIGH, H_ROOM };

#define BLK 32
#define QUICK static inline __attribute__((always_inline))
#ifdef __clang__
#define SELDOM __attribute__((minsize, noinline))
#else
#define SELDOM
#endif
#ifndef HOTDATA
#define HOTDATA
#endif
typedef struct {
    uint8_t on, midi, lane, pad;
    const int16_t *t;
    uint32_t ph[4], inc[4];
    int32_t g, to, k, want, end, pan, last, m, in, way, hold, pa[PART];
} Bed;

#define ALL_IN (1 << 24)

typedef struct {
    uint8_t on, type, soft, ov;
    uint32_t ph, inc;
    int32_t v, a, b, c, wait, pan, lp, n, dec, rise;
    uint16_t w, len;
    int16_t s[200];
} Pluck;

typedef struct {
    uint8_t on;
    const int16_t *t;
    uint32_t ph, inc, w, winc;
    int32_t g, pan;
} Grain;

typedef struct {
    uint8_t s, bus;
    uint32_t pos, frac, inc;
    int32_t wait, g, to, k, off, pan, last, lpk, lps;
    uint8_t ly, rel;
} Hit;

typedef struct {
    uint8_t n, gap, st, soft, ov, dec;
    int8_t by[5];
} Idea;

typedef struct {
    int32_t v, t, a, b, c, p, q, lo[2], ba[2], lp;
    uint32_t ph[2], rs;
    uint8_t tone, way, soft;
    uint8_t grip, dirt, lift, ease, rise, hard, body;
} Drum;

typedef struct {
    int32_t x1, x2, y1, y2, r;
} Bq;

#define HARM 10

enum {
    K_A,
    K_D,
    K_S,
    K_R,
    K_TONE,
    K_BODY,
    K_SHIMMER,
    K_VOICE,
    K_LFO,
    K_LEVEL = 16,
    K_REVERB,
    K_WIDTH,
    K_DETUNE,
    K_ARP,
    K_STEP,
    K_OCT,
    K_GATE,
    K_SWING,
    K_CHANCE,
    K_REPEAT,
    K_GLIDE,
    K_MONO,
    K_FIT,
    K_FTYPE,
    K_CUT,
    K_RES,
    K_DRIVE,
    K_DTIME,
    K_DBACK,
    K_DMIX,
    K_DTONE,
    K_CHORUS,
    K_CRATE,
    K_PHASER,
    K_PRATE,
    K_SYNC1,
    K_DELAY1,
    K_FREE1,
    K_SYNC2,
    K_DELAY2,
    K_FREE2,
    K_PAN,
    K_N
};

extern const int8_t KEYSET[6][K_N];
#define LAYERS 7

enum {
    M_WET,
    M_ECHO,
    M_WIDTH,
    M_PAN,
    M_TYPE,
    M_CUT,
    M_RES,
    M_DRIVE,
    M_CHO,
    M_CRATE,
    M_PHA,
    M_PRATE,
    M_A,
    M_D,
    M_S,
    M_R,
    M_L1,
    M_L2 = M_L1 + 6,
    M_N = M_L2 + 6
};

typedef struct {
    uint32_t cph, pph;
    int32_t ap[8], fb[2], cat;
    int16_t cho[1024];
} Mod;

typedef struct {
    uint16_t at[4];
    int32_t in[2], to, lean, panned;
} Tail;

typedef struct {
    uint32_t trig[LAYERS], at[LAYERS];
    int16_t p[LAYERS][M_N];
    int32_t lo[LAYERS][2], ba[LAYERS][2], lv[LAYERS][2], rl[LAYERS][2], peak[LAYERS], drv[LAYERS],
        cho[LAYERS], pha[LAYERS], wid[LAYERS], res[LAYERS], kind[LAYERS], env[LAYERS], stage[LAYERS],
        vol[LAYERS], pan[LAYERS], cutm[LAYERS], wetm[LAYERS], pm[LAYERS], fc[LAYERS], gl[LAYERS], gr[LAYERS];
    uint32_t lp[LAYERS][2];
    Mod mod[LAYERS];

    struct {
        int32_t v, a, t, l, h, ring;
        uint32_t p[4], w[2];
    } ride;

    struct {
        int32_t at, l1, l2, h, g;
        int16_t b[4000];
    } rum;

    Tail tail;
    int32_t was[5], hp[2][2], hpf;
} Mix;

#define KDEL 24000

enum { Y_EMPTY, Y_ARMED, Y_REC, Y_PLAY, Y_DUB };

#define VOICES_N 8
#define EVENTS 512
#define TAKES 16
#define MAXBARS 16
#define SIXT 11250

typedef struct {
    uint16_t on, dur;
    uint8_t m, take;
} Ev;

typedef struct {
    uint8_t on, stage, m, pr, src, ty, q, nm, npr, nsrc, pad_[2];
    int32_t left, nleft, env, b, c, gl, gr, lv[2], rl[2];
    uint32_t age, rs, sh, lp[2], ph[4], ph2[2], pos[2], fr[2];
    Bq f[2];
    int32_t slide, cut, sl[2], sb[2], late;
    int16_t dr, ft;
} Voice;

typedef struct {
    int16_t key[6][K_N];
    int32_t cur;
    uint32_t down[4], age, st, beat, arp, gen;
    int32_t sub, lp, loud, msg, msgv;
    uint32_t msgn;
    uint32_t from[128];
    uint8_t state, len, want, takes, mute, asis, hold, was, pr[TAKES + 1];
    uint16_t n;
    Ev ev[EVENTS];
    Voice v[VOICES_N];
    uint8_t as[128], ord[16], nord, prevm, quant;
    int32_t rest, step_, ao, trans, idle, dlen, dlp, dcut;
    uint32_t rs, tick;
    int16_t del[KDEL];
    int32_t dat;
    Mod kmod;
    Mix mix;
    int16_t now[6][K_N], walk;
} You;

enum { P_PAD, P_PLUCK, P_BASS, P_KICK, P_HATS, P_PERC, P_SNARE };

enum { F_LEVEL, F_TONE, F_SOUND, F_ACT };

enum { R_HARMONY = 1, R_PATTERNS = 2, R_SOUNDS = 4, R_TONE = 8 };

typedef struct {
    uint32_t ph[2];
    int32_t inc, to, glide, amp, a_to, ak, cut, v, wait, len, want, slide, fade, h[HARM];
    int32_t m, up;
} Bass;

typedef struct {
    int32_t pace, calm, kgain, k[4], mid[2], by_hz[8], lv[4], up;
    int16_t base[3][LAYERS];
    uint8_t scene, trip, ksnd;
} Look;

typedef struct {
    Bass bs;
    BN bn[15];
    uint8_t low, of;
} Low;

typedef struct {
    uint32_t rng, nrng;
    int32_t knob[4], k[4];
    uint32_t step, tick;
    int32_t next;
    int16_t spread, spread_to;
    uint8_t root, colour, home[4][LAYERS], snare, past[2], was_home, tonic, turn, pat;
    int16_t leant, lent;
    uint8_t lastm[7];
    int8_t wait[10], beats[2];

    Bed bed[14];
    uint8_t low, pad, plk, gkind, gnote;
    Idea idea;
    uint8_t said;
    int32_t open, bpm, acc, elen, arc;
    uint8_t slot[7], old[7], from[7];
    uint8_t tones;
    int32_t heard, even, mixin[7], btone, hue[5], hue_to[5];
    uint32_t changes;
    BN bn[15];
    Pluck pl[8];
    Grain gr[14];
    int32_t gate;
    Bass bs;
    Hit hit[20];
    int32_t duck, duck_to, duck_hold, breath;
    int32_t lv[4], dry[4], wet[4];
    const int32_t *cf[4], *cn[4];
    Bq f[3][2][2];
    int16_t line[22000], echo[2][9600];
    uint16_t eat;
    int32_t elp[2], ehp[2];
    uint16_t at[8], idx[8];
    int32_t rg[8], damp[8], cut[2], dark[2];
    uint32_t rmod;
    int16_t room[2400];
    uint16_t ridx[4];
    int32_t rdamp[4], rin, rcut;
    int32_t hl[BLK + 1], hr[BLK + 1];
    uint32_t have, at44;
    int32_t fade;
    uint8_t scene, goal, moved, nextlow, ksnd, trip, fresh, playing, frozen, tempo;

    struct {
        uint32_t ph;
        int32_t inc, to, env, amp, a_to, lo, ba, cut, mix, q;
        uint8_t len, slide, hot;
    } ac;

    int32_t wetv, hin, calm, bfrom, kw[8], rest;
    int16_t hecho, hback, hspin, hswing, hhuman;
    int32_t late, feel[2], stir, mid[2], by_hz[8];
    uint32_t sws;
    uint32_t osc[LAYERS];
    int16_t off[LAYERS][3], off_to[LAYERS][3], base[3][LAYERS];
    Drum kd[3], sd[2];
    uint32_t air, bph;
    int32_t st[2][2][2], sthp[2];
    uint8_t kof;
    int32_t ahp[2];
    uint32_t ph2;

    struct {
        int32_t t, at, from, to;
        int16_t pace;
        int8_t last;
    } sway[8];

    int16_t gone[4];
    uint8_t roam;
    int32_t glid[4];
    uint8_t hand;

    struct {
        uint8_t is, to;
        int8_t wait;
        int32_t in;
        uint32_t way;
    } top;

    uint16_t say[4][4], bent;
    uint8_t of, haste;

    struct {
        int32_t lo[2][2], all, high, tilt;
    } ear[2];

    struct {
        int32_t top, topof, ask;
        uint32_t at;
        uint8_t is;
        int16_t by[8], tilt[8];
    } said_;

    uint16_t run, ring;
    uint8_t twin;
    int32_t planned, debt[3];
    Look behind, ahead;
    uint8_t two, told;
    Low lo2;
    int32_t bx;
    uint8_t was[3];
    int32_t cutv, resv, decv, motv, hpv, soon;
    uint8_t now;
    uint32_t sw[3];
    int16_t hflt[4];
    int32_t pace;
    int16_t ctl[LAYERS][4], hroot, hcolour, roomv;
    uint16_t notes;
    int32_t wbpm, kgain, mg, eg, ewant, livel[LAYERS], beatp;
    uint32_t tune;
    You *you;
} V2;

void v2_run(V2 *e, int16_t *lr, uint32_t frames);
void v2_run44(V2 *e, int32_t *out, uint32_t frames);
void w_init(V2 *e, You *y, uint32_t scene, uint32_t seed, const int32_t knob[4]);
void w_knob(V2 *e, uint32_t i, int32_t v);
void w_scene(V2 *e, uint32_t s);
void w_ctl(V2 *e, uint32_t layer, uint32_t field, int32_t v);
void w_harm(V2 *e, uint32_t what, int32_t v);
void w_tune(V2 *e, int32_t hz);
#define W_CURVE
int32_t w_curve(int32_t j, int32_t s, int32_t at);
void w_key(V2 *e, int32_t m, int32_t on);
void w_hold(V2 *e, int32_t on);
void w_rec(V2 *e);
void w_unrec(V2 *e, int32_t all);
void w_param(V2 *e, uint32_t pr, uint32_t i, int32_t v);
void w_preset(V2 *e, uint32_t pr);
void w_read(V2 *e, int32_t *o);
void w_loaded(V2 *e);
void you_reset(You *y);
void w_layer(V2 *e, uint32_t l, uint32_t i, int32_t v);
_Static_assert(sizeof(V2) < 96 * 1024, "RAM");
#endif
