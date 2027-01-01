/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026-2027 momo20261121 */
static void loop_stretch(Ui *u, uint32_t bg, uint32_t pale) {
    char s[12];
    if (u->y0 >= 25 || !*loop_word(u, s))
        return;
    int32_t rec = *s == 'R', w = (length(s, HEAVY) * 25 >> 3) + rec * PX(8);
    if (rec)
        slab(u, PX(230) - w, PX(5), w, PX(13), INK);
    small(u, s, PX(230 - rec * 4), PX(16), rec ? bg : u->mute ? pale : INK, 25, RIGHT, PX(70), HEAVY);
    loop_line(u, w, PX(20), PX(3), rec || !u->mute ? INK : mix(bg, pale, 160), mix(bg, pale, 90));
}

static void stretch(Ui *u) {
    const Page *P = PG(u);
    uint32_t bg = P->dom == D_KEY   ? GOLD
                  : P->dom == D_ALL ? WHITE
                                    : mix(rgb(u->col[0]), rgb(u->col[1]), 31),
             pale = mix(INK, bg, 141);
    char s[32], b[48];
    box(u, 0, u->y0, 240, u->y1 - u->y0, bg);
    top_bar(u, INK, bg);
    loop_stretch(u, bg, pale);
    if (u->page == PG_HOME) {
        grains(u, INK);
        for (int32_t i = 0; i < 4; i++) {
            const UiKnob *k = &u->kn[i];
            squeeze(u, k->label, PX(10 + i * 57), PX(222), PX(49), PX(8) + risen(u->grain.tall[i]), INK);
            int32_t n = small(u, k->text, PX(10 + i * 57), PX(235), INK, 22, LEFT, PX(220), HEAVY);
            if (k->now_auto)
                small(u, "Auto", PX(13 + i * 57) + n, PX(235), INK, 22, LEFT, PX(40), MEDIUM);
        }
    } else {
        int32_t x0 = PX(12), save = u->page == PG_SAVE;
        if (P->dom != D_ALL)
            x0 += PX(6) +
                  small(u, P->dom == D_KEY ? "Keys" : "Gen", PX(12), PX(38), INK, 24, LEFT, PX(40), MEDIUM);
        small(u, low(s, P->title), x0, PX(38), INK, 24, LEFT, PX(220), HEAVY);
        whose(u, P, PX(38), INK, INK, 24, PX(100));
        for (int32_t i = 0; i < u->nk; i++) {
            const UiKnob *k = &u->kn[i];
            int32_t y = PX(78 + i * 40), full = length(k->label, HEAVY) * 125 / 12,
                    least = PX(24 + len(k->label) * 6), w;
            if (least > PX(120))
                least = PX(120);
            if (least > full * 6 / 10)
                least = full * 6 / 10;
            if (amount(k)) {
                int32_t most = full * 13 / 10;
                if (most > PX(170))
                    most = PX(170);
                w = least + (most - least) * k->part / k->of;
            } else {
                w = full * 72 / 100;
                if (w > PX(124))
                    w = PX(124);
            }
            int32_t x = PX(18) + w;
            uint32_t c = k->type == T_FIXED ? pale : INK;
            if (y - PX(36) >= PX(u->y1) || y + PX(8) < PX(u->y0))
                continue;
            squeeze(u, k->label, PX(12), y, w, PX(30), c);
            small(u, low(s, k->text), x, y, c, 30, LEFT, PX(232) - x, HEAVY);
            if (k->now_auto && !by_sound(k))
                small(u, "Auto", x, y - PX(19), INK, 22, LEFT, PX(40), MEDIUM);
        }
        const char *hint = loop_says(u, b);
        if (save) {
            small(u, cased(s, saving(u).name), PX(12), PX(158), INK, 44, LEFT, PX(220), HEAVY);
            small(u, save_says(u), PX(12), PX(177), INK, 26, LEFT, PX(216), MEDIUM);
            hint = SAVE_LEAVE;
        }
        box(u, 0, 206, 240, 34, INK);
        if (u->y1 <= 206) {
            message(u, INK, bg);
            return;
        }
        int32_t y = PX(*hint ? 220 : 227);
        if (*hint)
            small(u, hint, PX(120), PX(234), bg, 22, CENTRE, PX(220), MEDIUM);
        if (save)
            small(u, save_next(u), PX(120), y, bg, 24, CENTRE, PX(220), HEAVY);
        else
            beside_row(u, P, y, 28, bg, mix(INK, bg, 154), bg);
    }
    message(u, INK, bg);
}
