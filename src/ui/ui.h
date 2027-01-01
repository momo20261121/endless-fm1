/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026-2027 momo20261121 */
#ifndef UI_H
#define UI_H
#include <stdint.h>
#include "eng.h"

enum {
    B_OCT_DOWN,
    B_OCT_UP,
    B_FX,
    B_SEL,
    B_ENV,
    B_LFO,
    B_EDIT,
    B_GLO,
    B_HOME,
    B_SAVE,
    B_ARP,
    B_SEQ,
    B_PLAY,
    B_REC
};

enum { E_SELECT, E_ALGORITHM, E_KNOB1, E_KNOB2, E_KNOB3, E_KNOB4, E_PRESETS };

enum { PG_HOME, PG_SEL, PG_EDIT, PG_SEQ, PG_GLO, PG_FX, PG_ENV, PG_LFO, PG_ARP, PG_SAVE };

#define UI_KEY0 53
#define UI_INFO 116

typedef struct {
    int16_t bpm;
    uint16_t notes;
    int8_t home[4], manual, note, still, flt[4], space[4], free[4], lay[LAYERS][4], fx[LAYERS][M_N], color,
        swing, human;
} UiGen;

typedef struct {
    int8_t p[K_N];
} UiKey;

typedef struct {
    int16_t tune;
    int8_t bar[3], timer, trans, screen, lights, theme;
} UiGlo;

typedef struct {
    uint8_t scene, preset;
    UiGen gen[4];
    UiKey key[6];
    UiGlo glo;
} UiSave;

#define VERSION "0.9 BETA"
#define UI_KINDS

enum {
    C_SCENE,
    C_PRESET,
    C_TUNE,
    C_HOLD,
    C_LOOPER,
    C_KNOB,
    C_LAYER,
    C_LAY,
    C_GLOBAL,
    C_PARAM,
    C_KEY,
    C_REC,
    C_UNREC
};

enum { T_NUM = 1, T_LIST, T_FIXED };

enum { H_PLAIN, H_PAN, H_SHAPE, H_NOTES, H_TIMER, H_RATE, H_KEYMOVES, H_COLOR, H_HOME, H_MAIN, H_ROAM };

typedef struct {
    uint8_t op, a, b, c;
    int16_t v;
} UiCmd;

#define UI_QUEUE 1024u
#define UI_SENT 560

typedef struct {
    const char *label, *unit;
    const char *const *names;
    int8_t *p, *sync;
    int16_t *q;
    int16_t lo, hi, by, live;
    uint8_t type, may, now_auto, n, how, bar;
    int16_t pct, part, of;
    char text[20];
} UiKnob;

typedef struct {
    int32_t on, w, up, ms;
    uint8_t at;
    int16_t key;
} UiHit;

typedef struct {
    int32_t on, quiet;
    uint8_t n;
    UiHit h[10];
} UiRing;

enum { UI_WORDS = 64, UI_STARS = 3000, UI_GLOW = 62, UI_AGES = 9 };

typedef struct {
    uint8_t row;
    int8_t k;
    uint16_t at;
    int32_t x, w;
} UiWord;

typedef struct {
    uint8_t x, y, heat, with;
    uint16_t light;
} UiStar;

typedef struct {
    int16_t cover[20][244];
    int32_t lo, hi, up, end;
    int32_t words, size, lead, first, total[4];
    int32_t far, deep, fine, still, rows, lines, stars, from[UI_AGES];

    union {
        int16_t pt[5][257][2];

        struct {
            int32_t low, rows_;
            int16_t net[111 * 91], bent[56 * 46];
        };

        struct {
            char say[360];
            UiWord word[UI_WORDS];
        };

        struct {
            int16_t glow[UI_GLOW * UI_GLOW];
            uint8_t mist[240 * 60];
            UiStar star[UI_STARS];
        };
    };
} UiView;

typedef struct {
    int32_t x, y, z;
} UiCam;

typedef struct {
    UiCam cam, sky;
    int32_t here, labels, tint[2][3], main, keys, ago;
    uint32_t seen;
    int32_t flying, t, len, x0, y0, dx, dy, w0, k0, k1, pull;
    int32_t slow, bar, glow[LAYERS];
    int32_t laid, room[4], at[4][2];
} UiSky;

enum { UI_DENTS = 28 };

typedef struct {
    uint8_t l;
    int16_t at, rise, fall, t;
} UiDent;

typedef struct {
    UiDent d[UI_DENTS];
    uint8_t n;
    uint32_t turn[3];
    int32_t tall[4];
} UiGrain;

typedef struct {
    UiGrain grain;
    UiSave s, saved;
    int8_t hold, len, level, fit, mute, quant, ltrans, oct, playing, what, act, all;
    uint8_t page, sub, back, dirty, first;
    int8_t tgt;
    int32_t left;
    uint32_t ms, last;
    char ta[28], tb[28];
    uint32_t toast_end;
    int16_t down[27];
    uint32_t keys;
    uint32_t rec_at;
    uint8_t rec_down, rec_step;
    int16_t sent[UI_SENT];
    UiCmd q[UI_QUEUE];
    volatile uint32_t qw, qr;
    int32_t info[UI_INFO];
    uint8_t heard;
    int8_t battery, volume;
    uint8_t save_state, save_loop, save_last;
    uint8_t passing;
    uint32_t since;

    UiKnob kn[4];
    uint8_t nk;
    int32_t col[4][3], smooth[4], pulse;
    uint32_t acc[4], hits[LAYERS];
    uint8_t hits_ok;
    UiRing ring[5];
    int32_t pad_has[12];
    uint32_t held[4];
    uint32_t rcol[5];
    uint8_t shown;
    uint32_t struck[LAYERS], turned_at;
    int32_t flash[LAYERS];
    uint8_t struck_ok;
    int8_t turned, before;
    uint32_t dial[7], evolved, set[4];
    int32_t from[4];
    UiSky sky;
    UiView *v;
    uint16_t *px;
    int32_t y0, y1;
} Ui;

void ui_defaults(UiSave *s);
void ui_init(Ui *u, UiView *v, const UiSave *saved);
void ui_restart(Ui *u);
void ui_key(Ui *u, int32_t k, int32_t on);
void ui_note(Ui *u, int32_t midi, int32_t on);
void ui_button(Ui *u, int32_t b, int32_t on);
void ui_encoder(Ui *u, int32_t e, int32_t d);
void ui_tick(Ui *u, uint32_t ms);
void ui_info(Ui *u, const int32_t *info);
void ui_frame(Ui *u, uint32_t ms);
void ui_strip(Ui *u, uint16_t *px, int32_t y0, int32_t h);
void ui_lights(const Ui *u, uint32_t *btn_on, uint32_t *btn_dim, uint32_t *key_on, uint32_t *key_dim);
void ui_apply(Ui *u, V2 *e);
#endif
