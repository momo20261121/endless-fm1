/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026-2027 momo20261121 */
#define LIGHT "bdark|dim|warm|clear|bright"
#define LOUD "nsilent|very soft|soft|present|strong|in front"
#define A_MOVE "nnot at all|a little|gently|a lot|wildly"
#define AN_EDGE "nno edge|a soft edge|a clear edge|a sharp edge|a whistling edge"
#define GRIT "nno grit|a little grit|some grit|a lot of grit|heavy grit"
#define HEIGHT "bvery low|low|the middle|high|the very top"
#define TIMES "bonce|a few times|many times|for long|for very long"
#define WET "ncompletely dry|nearly dry|a little wet|wet|very wet"
#define DEEP "noff|light|soft|deep|very deep"
#define PACE "very slowly|slowly|steadily|fast|very fast"
#define SPAN "bvery narrow|narrow|open|wide|very wide"
#define FOLLOW \
    "|every four bars|every two bars|every bar|every half note|every quarter|every eighth|every sixteenth"
#define SHAPE                                                                           \
    "starts #, falls #, stays # and ends #.",                                           \
        {"eat once|softly|slowly|very slowly", "eat once|quickly|slowly|hardly at all", \
         "esilent|quiet|halfway|loud", "eabruptly|gently|slowly|endlessly"}

typedef struct {
    const char *say, *how[4];
} Say;

static const Say
    HOME_SAYS = {"# and # with # #",
                 {"bStill|Calm|Steady|Strong|Driving", "bdark,|dim,|warm,|clear,|bright,",
                  "bno detail,|few details,|some detail,|rich detail,|endless detail,",
                  "bstanding still.|slowly drifting.|gently changing.|always changing.|never the same."}},
    MANUAL_SAYS = {"The notes are #, the root note is # and the color #.",
                   {"pautomatic|chosen by you", "=yours", "=yours", 0}},
    MUSIC_SAYS[6] =
        {{"Energy #, brightness #, texture # and the evolving #.",
          {"pstays|wanders", "pstays|wanders", "pstays|wanders", "pstays|wanders"}},
         {"The beat goes at #. It is # and played #.",
          {"s", "nstraight|lightly swung|clearly swung|heavily swung",
           "nlike a machine|tightly|naturally|loosely|very loosely", 0}},
         {"The harmony is #, patterns are #, sounds are # and the tone is #.", {"o", "o", "o", "o"}},
         {"The notes are # around # and the color is #.", {"pautomatic|chosen by you", "s", "t", 0}},
         {"The music is #, its lows are #. It has # and the filter moves #.",
          {"bmuffled|dim|warm|open|wide open", "nall there|lighter|thin|nearly gone|gone", AN_EDGE, A_MOVE}},
         {"The room is #. Echoes come every #, repeat # and move #.",
          {"ndry|small|near|open|wide|endless", "psixteenth|eighth triplet|eighth|dotted eighth", TIMES,
           A_MOVE}}},
    LAYER_SAYS[2] = {{"The @ is # and #. Its sound is # and it plays #.",
                      {LOUD, LIGHT, "t", "nnever|very rarely|now and then|quite often|all the time"}},
                     {"The @ are # and #. Their sound is # and they play #.",
                      {LOUD, LIGHT, "t", "nnever|very rarely|now and then|quite often|all the time"}}},
    OWN_FX_SAYS[2] = {{"The @: #, with #, # and #.",
                       {WET, "nno echo|a faint echo|a soft echo|a clear echo|a strong echo", SPAN, "c"}},
                      {"The filter #, at #, with # and #.",
                       {"pkeeps the lows|keeps the middle|keeps the highs", HEIGHT, AN_EDGE, GRIT}}},
    KEYS_SAY = {"Your keys are # and #. Their sound is # and they are #.",
                {LOUD, LIGHT, "t", "nperfectly in tune|barely detuned|softly detuned|very detuned"}},
    FX_SAYS[4] = {{"Your keys: #, with #, # and #.",
                   {WET, "nno echo|a faint echo|a soft echo|a clear echo|a strong echo", SPAN, "c"}},
                  {"The filter #, at #, with # and #.",
                   {"pis off|keeps the lows|keeps the middle|keeps the highs", HEIGHT, AN_EDGE, GRIT}},
                  {"The chorus is #, turning #.", {DEEP, "b" PACE, 0, 0}},
                  {"Echoes come every #, repeat # and are #.",
                   {"psixteenth|eighth triplet|eighth|quarter triplet|dotted eighth|quarter|half "
                    "triplet|dotted quarter",
                    TIMES, LIGHT, 0}}},
    ENV_SAYS[4] = {{"Your note " SHAPE}, {"A @ note " SHAPE}, {"Each hit " SHAPE}, {"Each accent " SHAPE}},
    LFO_SAYS[3] = {{"It moves the # #, #, as a #.",
                    {"t", "nnot at all|lightly|clearly|deeply|very deeply", "r" PACE, "w"}},
                   {"LFO 1 comes in # and starts #. LFO 2 comes in # and starts #.",
                    {"nat once|quickly|slowly|very slowly", "pwith each note|freely",
                     "nat once|quickly|slowly|very slowly", "pwith each note|freely"}},
                   {"LFO 1 starts #, LFO 2 starts #.",
                    {"nat the beginning|early|halfway|late", "nat the beginning|early|halfway|late", 0, 0}}},
    ARP_SAYS[3] = {{"Notes #, sound #, glide # and use #.",
                    {"pstop when you let go|stay when you let go",
                     "pmany at once|one at a time|tied together", "nnot at all|quickly|slowly|very slowly",
                     "pevery key|only the harmony"}},
                   {"The arpeggio #, every #, across #, with # notes.",
                    {"pis off|goes up|goes down|goes up and down|goes up and back|picks at random|follows "
                     "your order|plays chords",
                     "pbar|half|quarter|dotted eighth|quarter triplet|eighth|eighth "
                     "triplet|sixteenth|sixteenth triplet|thirty-second",
                     "pone octave|two octaves|three octaves|four octaves",
                     "bvery short|short|medium|long|full"}},
                   {"The swing is #. It plays #, and each note #.",
                    {"nstraight|light|clear|heavy", "brarely|now and then|often|nearly always|every step",
                     "ponce|twice|three times|four times", 0}}},
    LOOP_SAYS[2] = {{"A loop of #, #, # and #.",
                     {"lany length|one bar|two bars|four bars|eight bars|sixteen bars", LOUD,
                      "pin tune with the music|just as you played", "pgoing round|muted"}},
                    {"The looped notes snap to # and move by #.",
                     {"pnothing|sixteenths|eighths|quarters", "u", 0, 0}}},
    GLOBAL_SAYS[3] = {{"Everything is tuned to #. Your keys move by # and the timer is #.",
                       {"s", "u", "t", 0}},
                      {"On top: # on the left and # in the middle.", {"t", "t", 0, 0}},
                      {"The screen is # bright and # light up. All settings #. This is version #.",
                       {"s", "pall keys|only your keys|no keys", "pstay|start anew when you press SAVE",
                        "t"}}},
    SAVE_SAYS[2] = {{"The # @ will be #.", {"t", "psaved|reset", 0, 0}},
                    {"The # settings will be #.", {"t", "psaved|reset", 0, 0}}};

static const Say *says(const Ui *u, int32_t manual) {
    int32_t s = u->sub, own = owned(u);
    switch (u->page) {
    case PG_SEL:
        return s != 3 || !manual ? &MUSIC_SAYS[s] : &MANUAL_SAYS;
    case PG_EDIT:
        return s ? &LAYER_SAYS[ORDER[s - 1] == P_HATS || ORDER[s - 1] == P_PLUCK] : &KEYS_SAY;
    case PG_FX:
        return own && s < 2 ? &OWN_FX_SAYS[s] : &FX_SAYS[s];
    case PG_ENV:
        return &ENV_SAYS[!own ? 0 : u->tgt == P_PLUCK ? 3 : u->tgt > 2 ? 2 : 1];
    case PG_LFO:
        return &LFO_SAYS[s == 2 ? own ? 2 : 1 : 0];
    case PG_ARP:
        return &ARP_SAYS[s];
    case PG_SEQ:
        return &LOOP_SAYS[s];
    case PG_GLO:
        return &GLOBAL_SAYS[s];
    case PG_SAVE:
        return &SAVE_SAYS[u->what == 2];
    default:
        return &HOME_SAYS;
    }
}

static char *nth(char *o, const char *list, int32_t i) {
    while (i && *list)
        if (*list++ == '|')
            i--;
    while (*list && *list != '|')
        *o++ = *list++;
    *o = 0;
    return o;
}

static char *told(char *o, const UiKnob *k, const char *how) {
    char c = *how++;
    int32_t n = 1, off = k->type == T_FIXED;
    for (const char *q = how; *q; q++)
        n += *q == '|';
    int32_t from_zero = c == 'n', m = n - from_zero,
            at = k->part > 0 && k->of ? lim((k->part * m - 1) / k->of, 0, m - 1) : 0;
    switch (c) {
    case '=':
        return add(o, how);
    case 'n':
        return nth(o, how, k->part <= 0 || off ? 0 : at + 1);
    case 'p':
        return nth(o, how, k->part);
    case 'e':
        if (by_sound(k))
            return add(o, "naturally");
        if (off)
            return add(o, "by itself");
        return nth(o, how, at);
    case 'r':
        return k->sync && *k->sync ? nth(o, FOLLOW, *k->sync) : nth(o, how, at);
    case 'o':
        if (off)
            return add(o, "yours");
        if (k->part)
            return add(o, "automatic");
        break;
    case 'w':
        if (same(k->text, "S&H", 3))
            return add(o, "random step");
        break;
    case 'l':
        if (!off)
            return nth(o, how, k->part);
        if (same(k->text, "RECORDING", 9))
            return add(o, "what you play now");
        break;
    case 'c':
        return add(o, k->part < 45 ? "to the left" : k->part > 55 ? "to the right" : "in the center");
    case 'u': {
        const char *t = k->text;
        if (same(t, "0", 2))
            return add(o, "no steps");
        if (*t != '-')
            *o++ = '+';
        o = add(o, t);
        if (*t == '-')
            t++;
        return add(o, same(t, "1", 2) ? " step" : " steps");
    }
    case 's':
        low(o, k->text);
        return o + len(o);
    case 'b':
        return nth(o, how, at);
    default:
        break;
    }
    for (const char *t = k->text; *t; t++)
        *o++ = *t >= 'A' && *t <= 'Z' ? (char)(*t + 32) : *t;
    *o = 0;
    return o;
}

static int32_t shown_knob(const Ui *u) {
    return u->turned >= 0 && u->ms - u->turned_at < 1400 && u->turned < u->nk ? u->turned : -1;
}

static int32_t noted(Ui *u, char *b) {
    return *loop_says(u, b) || u->page == PG_SAVE;
}

static void sentence(Ui *u, int32_t dt) {
    flashes(u, dt, 420, 190);
    UiView *v = u->v;
    const Say *S = says(u, G(u)->manual);
    char *o = v->say, b[48];
    int32_t knob = 0, n = 0, home = u->page == PG_HOME,
            room = home                 ? 172
                   : u->page == PG_SAVE ? 152
                   : noted(u, b)        ? 146
                   : PG(u)->n           ? 166
                                        : 180,
            size = 26, rows;
    for (const char *p = S->say; *p && n < UI_WORDS;) {
        int32_t k = -1;
        UiWord *first = &v->word[n];
        char *from = o;
        for (; *p && *p != ' '; p++)
            if (*p == '#') {
                k = knob++;
                o = k < u->nk && S->how[k] ? told(o, &u->kn[k], S->how[k]) : o;
            } else if (*p == '@') {
                char *q = o;
                if (u->page == PG_SAVE)
                    cased(o, saving(u).name);
                else {
                    const char *l = LAYER[owned(u) ? u->tgt : ORDER[u->sub ? u->sub - 1 : 0]];
                    if (u->page == PG_EDIT && same(l, "PERC", 4))
                        l = "percussion";
                    lower(o, l);
                }
                while (*q)
                    q++;
                o = q;
            } else
                *o++ = *p;
        if (*p)
            p++;
        *o++ = 0;
        first->at = (uint16_t)(from - v->say);
        for (char *q = from; q < o; q++)
            if (*q == ' ' || !*q) {
                *q = 0;
                UiWord *w = &v->word[n++];
                w->at = (uint16_t)(from - v->say);
                w->k = (int8_t)k;
                w->w = length(from, MEDIUM);
                from = q + 1;
                if (n == UI_WORDS)
                    break;
            }
    }
    do {
        int32_t x = PX(12);
        size--;
        rows = 0;
        for (int32_t i = 0; i < n; i++) {
            UiWord *w = &v->word[i];
            int32_t l = w->w * size >> 2;
            if (x + l > PX(232)) {
                x = PX(12);
                rows++;
            }
            w->row = (uint8_t)rows;
            w->x = x;
            x += l + (size * 287 >> 2);
        }
        rows++;
    } while (rows * size * 7 > room * 5 && size > 15);
    for (int32_t i = 0; i < 4; i++)
        v->total[i] = 0;
    for (int32_t i = 0; i < n; i++) {
        UiWord *w = &v->word[i];
        w->w = w->w * size >> 2;
        if (w->k >= 0)
            v->total[w->k] +=
                w->w + (i && w[-1].k == w->k && w[-1].row == w->row ? w->x - w[-1].x - w[-1].w : 0);
    }
    v->words = n;
    v->size = size;
    v->lead = size * 1792 / 5;
    v->first = (home ? PX(126) : PX(48) + room * 128) - (rows - 1) * v->lead / 2 + size * 84;
}

static void underline(Ui *u, int32_t x, int32_t y, int32_t w, int32_t dotted, uint32_t c) {
    if (!dotted)
        slab(u, x, y, w, PX(2), c);
    else
        for (int32_t d = 0; d < w; d += PX(5))
            slab(u, x + d, y, w - d < PX(2) ? w - d : PX(2), PX(2), c);
}

static void loop_words(Ui *u, uint32_t dull, uint32_t bg) {
    char s[12], q[12];
    if (u->y0 >= 25 || !*loop_word(u, q))
        return;
    uint32_t c = loop_ink(u, dull);
    loop_line(u, small(u, low(s, q), PX(230), PX(16), c, 24, RIGHT, PX(70), HEAVY), PX(20), PX(2), c,
              mix(bg, c, 80));
}

static int32_t struck(const Ui *u, int32_t k) {
    static const uint8_t WITH[3][3] = {
        {P_KICK, P_BASS, P_BASS}, {P_PLUCK, P_PLUCK, P_PLUCK}, {P_SNARE, P_HATS, P_PERC}};
    if (k > 2)
        return 0;
    int32_t f = u->flash[WITH[k][0]];
    for (int32_t j = 1; j < 3; j++) {
        int32_t g = u->flash[WITH[k][j]] / 2;
        if (g > f)
            f = g;
    }
    return f;
}

static void words(Ui *u) {
    UiView *v = u->v;
    const Page *P = PG(u);
    int32_t home = u->page == PG_HOME, hot = shown_knob(u), seen[4] = {0, 0, 0, 0};
    char s[32], b[48];
    uint32_t c = P->dom == D_KEY   ? GOLD
                 : P->dom == D_ALL ? WHITE
                                   : rgb(u->col[0]),
             bg = mix(0x050608u, c, 5), grey = 0x878E9Au;
    box(u, 0, u->y0, 240, u->y1 - u->y0, bg);
    top_bar(u, grey, bg);
    loop_words(u, grey, bg);
    if (u->y0 < 48 && u->y1 > 26) {
        if (hot >= 0) {
            const UiKnob *k = &u->kn[hot];
            int32_t x = PX(12) + small(u, low(s, k->label), PX(12), PX(40), c, 26, LEFT, PX(220), HEAVY);
            if (k->now_auto && !by_sound(k))
                small(u, "Auto", x + PX(6), PX(40), grey, 24, LEFT, PX(40), MEDIUM);
            small(u, low(s, k->text), PX(230), PX(40), WHITE, 26, RIGHT, PX(120), HEAVY);
        } else if (!home) {
            int32_t x = PX(12);
            if (P->dom != D_ALL)
                x += small(u, P->dom == D_KEY ? "Keys" : "Gen", x, PX(40), grey, 24, LEFT, PX(40), MEDIUM) +
                     PX(6);
            x += small(u, low(s, P->title), x, PX(40), c, 24, LEFT, PX(220), HEAVY) + PX(6);
            whose(u, P, PX(40), grey, WHITE, 22, PX(218) - x);
        }
    }
    for (int32_t i = 0; i < v->words; i++) {
        const UiWord *w = &v->word[i];
        int32_t k = w->k, y = v->first + w->row * v->lead;
        int32_t in = y - PX(v->size) < PX(u->y1) && y + PX(10) > PX(u->y0);
        uint32_t ink = grey;
        if (k >= 0)
            ink = k == hot                   ? WHITE
                  : hot >= 0                 ? mix(bg, c, 141)
                  : u->kn[k].type == T_FIXED ? mix(bg, c, 154)
                                             : c;
        int32_t first = k >= 0 && !(i && w[-1].k == k && w[-1].row == w->row), l = 0;
        if (first)
            for (const UiWord *q = w; q < v->word + v->words && q->k == k && q->row == w->row; q++)
                l = q->x + q->w - w->x;
        if (in && first && home && hot < 0) {
            int32_t f = struck(u, k), h = (int32_t)((int64_t)PX(v->size + 3) * f >> 15);
            if (f > 300)
                slab(u, w->x - PX(2), y + PX(7) - h, l + PX(4), h, mix(bg, c, 76));
        }
        if (in)
            type(u, v->say + w->at, w->x, y, PX(v->size), ink, MEDIUM);
        if (!first)
            continue;
        const UiKnob *q = &u->kn[k];
        int32_t of = q->of ? q->of : 1,
                full = amount(q)
                           ? lim(v->total[k] / of * q->part + v->total[k] % of * q->part / of - seen[k], 0, l)
                           : l;
        seen[k] += l;
        if (in && q->type != T_FIXED) {
            underline(u, w->x, y + PX(5), l, q->now_auto, mix(bg, c, 64));
            underline(u, w->x, y + PX(5), full, q->now_auto, c);
        }
    }
    if (P->n)
        beside_row(u, P, PX(231), 26, WHITE, grey, c);
    if (noted(u, b)) {
        const char *h = loop_says(u, b);
        if (!*h) {
            add(add(b, save_says(u)), ". SAVE again to confirm");
            h = b;
        }
        small(u, h, PX(12), PX(P->n ? 210 : 214), WHITE, 24, LEFT, PX(218), MEDIUM);
        if (!P->n)
            small(u, SAVE_LEAVE, PX(12), PX(230), grey, 24, LEFT, PX(218), MEDIUM);
    }
    message(u, c, INK);
}
