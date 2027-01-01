/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026-2027 momo20261121 */
static void ring(Ui *u, int32_t k) {
    const int16_t (*pt)[2] = u->v->pt[k];
    uint16_t v = dot565(u, u->rcol[k]);
    int32_t lx = (pt[0][0] + 8) >> 4, ly = (pt[0][1] + 8) >> 4;
    for (int32_t i = 1; i <= 256; i++) {
        int32_t x = (pt[i][0] + 8) >> 4, y = (pt[i][1] + 8) >> 4, dx = x - lx, dy = y - ly;
        if ((ly >= u->y0 || y >= u->y0) && (ly < u->y1 || y < u->y1)) {
            int32_t n = dx < 0 ? -dx : dx, m = dy < 0 ? -dy : dy;
            if (m > n)
                n = m;
            if (!n)
                n = 1;
            for (int32_t j = 1; j <= n; j++) {
                int32_t py = n == 1 ? y : (ly * n + dy * j) / n, qx = n == 1 ? x : (lx * n + dx * j) / n;
                if (py > 25 && py >= u->y0 && py < u->y1 && qx >= 0 && qx < 240)
                    u->px[(py - u->y0) * 240 + qx] = v;
            }
        }
        lx = x;
        ly = y;
    }
}

static void status(Ui *u, uint32_t a) {
    char s[24];
    int32_t hold = lstate(u) == L_EMPTY ? 234 : loop_bars(u) > 9 ? 171 : 177;
    for (int32_t i = 0; i < 2; i++) {
        int32_t n = u->s.glo.bar[i], bat = n == SL_BATTERY, w;
        slot(u, n, s);
        w = width(s) + (bat ? 17 : 0);
        int32_t x = i ? (240 - w) / 2 : 18;
        if (!*s || (u->hold && x + w > hold - 27))
            continue;
        uint32_t c = n == SL_SCENE && u->playing ? a : MUTED;
        if (bat) {
            frame(u, x, 8, 12, 7, c);
            box(u, x + 12, 10, 1, 3, c);
            box(u, x + 2, 10, (lim(u->battery, 0, 100) * 8 + 50) / 100, 3, c);
        }
        text(u, x + (bat ? 17 : 0), 8, s, c, 1);
    }
    if (u->hold)
        right(u, hold, 8, "HOLD", GOLD);
    if (!*loop_word(u, s))
        return;
    uint32_t c = loop_ink(u, MUTED);
    int32_t n = loop_bars(u), open = lstate(u) == L_REC && !u->len,
            p = !n     ? 1000
                : open ? loop_in(u, n - 1, 1000)
                       : lim(u->info[35], 0, 1000);
    right(u, 217, 8, s, c);
    for (int32_t i = 0; i < 48; i++) {
        int32_t t = i * 65536 / 48;
        box(u, 227 + ((turned(t) * 5 + 16384) >> 15), 11 - ((turned(t + 16384) * 5 + 16384) >> 15), 1, 1,
            i * 1000 < p * 48 ? c : TRACK);
    }
    if (*s == 'R')
        box(u, 226, 10, 3, 3, c);
}

static int32_t hinted(const Ui *u) {
    return toggling(u) || (u->page == PG_SEQ && !u->sub);
}

static void hint(Ui *u) {
    char b[48];
    const char *s = b;
    if (toggling(u))
        s = "KEYS ADD OR REMOVE NOTES";
    else if (u->page == PG_SEQ && !u->sub) {
        static Names L[5] = {"PRESS REC TO START", "PLAY YOUR FIRST NOTE", "REC TO CLOSE THE LOOP", "",
                             "REC TO FINISH THIS TAKE"};
        int32_t n = lstate(u);
        if (n == L_PLAY)
            add(addn(b, ltakes(u)),
                ltakes(u) > 1 ? " TAKES   REC: ADD   HOLD: REMOVE" : " TAKE   REC: ADD   HOLD: REMOVE");
        else
            s = L[n];
    } else
        return;
    mid(u, 223, s, WHITE, 1);
}

static void lines(Ui *u) {
    int32_t y0 = u->y0, h = u->y1 - y0;
    const Page *P = PG(u);
    uint32_t a = rgb(u->col[0]), b = rgb(u->col[1]), top = rgb(u->col[2]), bot = rgb(u->col[3]),
             act = P->dom == D_KEY   ? GOLD
                   : P->dom == D_ALL ? WHITE
                                     : a,
             dim = mix(CARD, act, 115);
    for (int32_t y = y0; y < y0 + h; y++)
        box(u, 0, y, 240, 1, mix(top, bot, y * 256 / 239));
    if (y0 < 25) {
        box(u, 0, 0, 240, 24, BAR);
        box(u, 0, 24, 240, 1, mix(CARD, act, 102));
        status(u, a);
        if (u->playing)
            text(u, 6, 8, ">", a, 1);
        else {
            box(u, 6, 8, 2, 7, MUTED);
            box(u, 10, 8, 2, 7, MUTED);
        }
    }
    if (u->page == PG_HOME) {
        for (int32_t k = u->shown - 1; k >= 0; k--)
            ring(u, k);
        if (y0 + h > 178) {
            box(u, 0, 178, 240, 62, BAR);
            box(u, 0, 178, 240, 1, dim);
            for (int32_t i = 0; i < 4; i++) {
                int32_t x = i * 60;
                if (i)
                    box(u, x, 182, 1, 54, 0x182230u);
                text(u, x + 5, 186, u->kn[i].label, MUTED, 1);
                text(u, x + 5, 199, u->kn[i].text, WHITE, 1);
                if (u->kn[i].now_auto)
                    right(u, x + 55, 199, "AUTO", i & 1 ? b : a);
                box(u, x + 5, 215, 50, 5, TRACK);
                box(u, x + 5, 215, u->kn[i].part / 2, 5, i & 1 ? b : a);
                box(u, x + 5 + (HOME0[u->s.scene][i] >> 1), 212, 1, 11, MUTED);
            }
        }
    } else {
        int32_t tag = P->dom != D_ALL;
        if (tag)
            text(u, 10, 33, P->dom == D_KEY ? "[KEYS]" : "[GEN]", act, 1);
        text(u, tag ? P->dom == D_KEY ? 52 : 46 : 10, 30, P->title, act, 2);
        if (P->dom == D_KEY)
            right(u, 230, 33, PRESET[u->s.preset], MUTED);
        else
            right(u, 230, 33, sound_of(u), WHITE);
        for (int32_t i = 0; i < u->nk; i++) {
            const UiKnob *k = &u->kn[i];
            int32_t x = 10 + (i & 1) * 112, y = 56 + (i >> 1) * 62, off = k->type == T_FIXED;
            if (y >= u->y1 || y + 54 <= y0)
                continue;
            box(u, x, y, 106, 54, CARD);
            frame(u, x, y, 106, 54, mix(CARD, act, off ? 31 : 110));
            text(u, x + 7, y + 7, k->label, MUTED, 1);
            if (k->now_auto && !by_sound(k))
                right(u, x + 99, y + 7, "AUTO", act);
            text(u, x + 7, y + 21, k->text, off ? MUTED : WHITE, 1);
            if (k->bar) {
                box(u, x + 7, y + 39, 92, 6, TRACK);
                box(u, x + 7, y + 39, k->pct, 6, k->now_auto ? mix(TRACK, act, 128) : act);
            }
        }
        box(u, 0, 186, 240, 54, BAR);
        box(u, 0, 186, 240, 1, dim);
        if (u->page != PG_SAVE) {
            const char *s = P->n ? P->sub[u->sub] : P->title;
            int32_t y = hinted(u) ? 201 : 210, w = (width(s) + 19) & ~1;
            box(u, 120 - w / 2, y - 7, w, 20, mix(CARD, act, 64));
            frame(u, 120 - w / 2, y - 7, w, 20, act);
            mid(u, y, s, WHITE, 1);
            for (int32_t d = -1; d < 2; d += 2) {
                s = beside(u, P, d);
                if (!*s)
                    continue;
                text(u, 120 + d * 70 - (width(s) + 1) / 2, y, s, MUTED, 1);
                text(u, d < 0 ? 5 : 230, y, d < 0 ? "<" : ">", act, 1);
            }
            hint(u);
        } else {
            mid(u, 128, saving(u).name, WHITE, 2);
            mid(u, 152, save_says(u), MUTED, 1);
            mid(u, 201, save_next(u), WHITE, 1);
            mid(u, 219, SAVE_LEAVE, MUTED, 1);
        }
    }
    if ((int32_t)(u->toast_end - u->ms) > 0) {
        box(u, 18, 100, 204, 38, BAR);
        frame(u, 18, 100, 204, 38, act);
        mid(u, *u->tb ? 109 : 116, u->ta, WHITE, 1);
        if (*u->tb)
            mid(u, 122, u->tb, act, 1);
    }
}
