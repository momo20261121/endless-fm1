/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026-2027 momo20261121 */
#define WHITE 0xEEF4FAu
#define MUTED 0x8A9AAEu
#define BAR 0x0A101Au
#define CARD 0x0F1723u
#define GOLD 0xFACC6Cu
#define TRACK 0x1C2636u
#define RED 0xFF283Cu
#define INK 0x101012u

static uint32_t mix(uint32_t a, uint32_t b, int32_t t) {
    uint32_t o = 0;
    for (int32_t s = 0; s < 24; s += 8) {
        int32_t x = (int32_t)(a >> s & 255), y = (int32_t)(b >> s & 255);
        o |= (uint32_t)(x + (((y - x) * t + 128) >> 8)) << s;
    }
    return o;
}

static uint16_t dot565(const Ui *u, uint32_t c) {
    int32_t r = (int32_t)(c >> 16), g = (int32_t)(c >> 8 & 255), b = (int32_t)(c & 255), s = u->s.glo.screen;
    if (s < 100) {
        r = r * s / 100;
        g = g * s / 100;
        b = b * s / 100;
    }
    uint32_t v = (uint32_t)((r * 31 + 127) / 255 << 11 | (g * 63 + 127) / 255 << 5 | (b * 31 + 127) / 255);
    return (uint16_t)(v >> 8 | v << 8);
}

typedef uint32_t __attribute__((may_alias)) Pair;

static void box(Ui *u, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t c) {
    int32_t x1 = x + w, y1 = y + h;
    if (x < 0)
        x = 0;
    if (x1 > 240)
        x1 = 240;
    if (y < u->y0)
        y = u->y0;
    if (y1 > u->y1)
        y1 = u->y1;
    if (x >= x1 || y >= y1)
        return;
    uint16_t v = dot565(u, c);
    uint32_t two = (uint32_t)v << 16 | v;
    for (; y < y1; y++) {
        uint16_t *p = u->px + (y - u->y0) * 240 + x, *e = p + (x1 - x);
        if (x & 1)
            *p++ = v;
        for (; e - p > 1; p += 2)
            *(Pair *)(void *)p = two;
        if (p < e)
            *p = v;
    }
}

static void frame(Ui *u, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t c) {
    box(u, x, y, w, 1, c);
    box(u, x, y + h - 1, w, 1, c);
    box(u, x, y, 1, h, c);
    box(u, x + w - 1, y, 1, h, c);
}

static int32_t width(const char *s) {
    return len(s) * 6 - 1;
}

static void text(Ui *u, int32_t x, int32_t y, const char *s, uint32_t c, int32_t z) {
    if (y >= u->y1 || y + 7 * z <= u->y0)
        return;
    for (; *s; s++, x += 6 * z) {
        int32_t i = *s - (*s >= 'a' && *s <= 'z' ? 64 : 32);
        if (i < 0 || i > 63)
            continue;
        for (int32_t a = 0; a < 5; a++) {
            uint32_t col = FM1_FONT5X7[i][a];
            for (int32_t b = 0; b < 7; b++)
                if (col >> b & 1)
                    box(u, x + a * z, y + b * z, z, z, c);
        }
    }
}

static void mid(Ui *u, int32_t y, const char *s, uint32_t c, int32_t z) {
    text(u, (240 - len(s) * 6 * z + z) / 2, y, s, c, z);
}

static void right(Ui *u, int32_t x, int32_t y, const char *s, uint32_t c) {
    text(u, x - width(s), y, s, c, 1);
}

static uint32_t rgb(const int32_t *c) {
    return (uint32_t)((c[0] + 32768) >> 16 << 16 | (c[1] + 32768) >> 16 << 8 | (c[2] + 32768) >> 16);
}

static void slot(Ui *u, int32_t n, char *o) {
    *o = 0;
    int32_t s = u->left / 1000;
    switch (n) {
    case SL_SCENE:
        add(o, SCENES[u->s.scene].name);
        break;
    case SL_TEMPO:
        add(addn(o, live_bpm(u)), " BPM");
        break;
    case SL_TIMER:
        if (u->left) {
            o = addn(o, s / 60);
            *o++ = ':';
            *o++ = (char)('0' + s % 60 / 10);
            *o++ = (char)('0' + s % 10);
            *o = 0;
        }
        break;
    case SL_BATTERY:
        if (u->battery < 0)
            add(o, "--%");
        else
            add(addn(o, u->battery), "%");
        break;
    case SL_PRESET:
        add(o, PRESET[u->s.preset]);
        break;
    case SL_VOLUME:
        addn(add(o, "VOL "), u->volume < 0 ? 0 : u->volume);
        break;
    default:
        break;
    }
}

static char *loop_word(const Ui *u, char *b) {
    int32_t n = lstate(u), m = lbars(u);
    char *o = b;
    *b = 0;
    if (n == L_EMPTY || (n == L_ARMED && !blink(u)))
        return b;
    o = add(o, n == L_PLAY ? "LOOP" : "REC");
    if (n != L_ARMED && m)
        addn(add(o, " "), n == L_REC && !u->len ? m : lim(u->info[35] * m / 1000 + 1, 1, m));
    return b;
}

static int32_t loop_bars(const Ui *u) {
    return lstate(u) > L_ARMED ? lbars(u) : 0;
}

static int32_t loop_in(const Ui *u, int32_t i, int32_t whole) {
    return lim(u->info[35] * lbars(u) - i * 1000, 0, 1000) * whole / 1000;
}

static uint32_t loop_ink(const Ui *u, uint32_t dull) {
    return lstate(u) != L_PLAY ? RED : u->mute ? dull : GOLD;
}

static const char *loop_says(Ui *u, char *b) {
    static Names L[5] = {"Press REC to start", "Play your first note", "REC to close the loop", "",
                         "REC to finish this take"};
    int32_t n = lstate(u);
    if (toggling(u))
        return "Keys add or remove notes";
    if (u->page != PG_SEQ || u->sub)
        return "";
    if (n != L_PLAY)
        return L[n];
    add(addn(b, ltakes(u)),
        ltakes(u) > 1 ? " takes. REC: add, hold: remove" : " take. REC: add, hold: remove");
    return b;
}

#define SAVE_AGAIN "Press SAVE again"
#define SAVE_LEAVE "HOME to leave"

static const char *save_next(const Ui *u) {
    return u->act ? SAVE_AGAIN " to reset" : SAVE_AGAIN " to confirm";
}

static const char *save_says(Ui *u) {
    Saving w = saving(u);
    return u->act                    ? "Back to the original"
           : same(w.now, w.was, w.n) ? "Nothing changed"
                                     : "Changed, not saved";
}

static int32_t toasting(const Ui *u) {
    return (int32_t)(u->toast_end - u->ms) > 0;
}

static int32_t amount(const UiKnob *k) {
    return k->type == T_NUM && k->bar;
}

static int32_t by_sound(const UiKnob *k) {
    return k->how == H_SHAPE && k->now_auto;
}

static void flashes(Ui *u, int32_t dt, int32_t bright, int32_t dull) {
    for (int32_t l = 0; l < LAYERS; l++) {
        u->flash[l] -= u->flash[l] * part(dt, l == P_PAD || l == P_PLUCK ? bright : dull) >> 15;
        if (!u->heard)
            continue;
        uint32_t n = (uint32_t)u->info[94 + l];
        if (u->struck_ok && n > u->struck[l])
            u->flash[l] = 32768;
        u->struck[l] = n;
    }
    u->struck_ok = u->heard;
}
