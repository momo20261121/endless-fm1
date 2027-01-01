/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026-2027 momo20261121 */
#include <stdint.h>
#define APP_NAME "ENDLESS"
static void app_idle(void);
#define LCD_IDLE app_idle
#define LCD_MIRROR 1
#define POOL __attribute__((section(".pool")))
#define ROWS 20u
static uint16_t strip[2][240u * ROWS] POOL __attribute__((aligned(4)));
#define CV_MAX (240u * 40u)
#define CV_PX strip[0]
#define SMALL_FONT "../../src/ui/font5x7.h"
#include "platform.c"
#include "kit_mirror.h"
static void quiet_down(void);
#define BACKUP_STOP() quiet_down()
#define FONT_L FONT_S
#define BACKUP_TAG0 'E'
#define BACKUP_TAG1 'N'
#include "kit_backup.h"
#include "eng.h"
#include "ui.h"

static V2 eng POOL;
static You you POOL;
static Ui ui POOL;
static UiView view POOL;

static volatile uint8_t ready, mute, want_info, have_info;
static volatile uint32_t load_sum, load_n, load_max, still, muted;
static int32_t info[UI_INFO + 3], gain;
static uint32_t eased;
#define LATE 2000
#define FULL 5500

static void ease(int32_t us) {
    static int32_t avg, wait;
    static uint32_t going;
    avg += (us * 16 - avg) / 16;
    if (wait)
        wait--;
    if ((avg > FULL * 16 && !wait && !going) || (audio_lag > LATE && !going) || audio_lag > LATE * 3 / 2) {
        int32_t best = 0x7FFFFFFF, who = -1;
        for (int32_t i = 0; i < VOICES_N; i++) {
            const Voice *v = &you.v[i];
            int32_t c = (v->env >> 1) + (v->stage < 3 ? 1 << 24 : 0);
            if (v->on && v->stage < 4 && !(going >> i & 1u) && c < best) {
                best = c;
                who = i;
            }
        }
        if (who >= 0) {
            you.v[who].stage = 3;
            going |= 1u << who;
            eased++;
        }
    }
    for (int32_t i = 0; i < VOICES_N; i++)
        if (going >> i & 1u) {
            Voice *v = &you.v[i];
            if (v->on && v->stage == 3 && (v->env -= v->env / (audio_lag > LATE * 3 / 2 ? 2 : 3)) >= 8000)
                continue;
            if (v->on && v->stage == 3)
                v->on = 0;
            going &= ~(1u << i);
            wait = 40;
        }
}

static void app_audio(int32_t *out, uint32_t n) {
    uint32_t t0 = fm1_ticks(), t;
    int32_t top = 0, to = mute ? 0 : 32768;
    if (!ready || audio_lag > 4800)
        return;
    ui_apply(&ui, &eng);
    v2_run44(&eng, out, n);
    if (gain != 32768 || to != 32768) {
        int32_t step = (to - gain) / (int32_t)n;
        for (uint32_t i = 0; i < n; i++) {
            gain += step;
            out[2 * i] = (int32_t)(((int64_t)out[2 * i] * gain) >> 15);
            out[2 * i + 1] = (int32_t)(((int64_t)out[2 * i + 1] * gain) >> 15);
        }
        gain = to;
    }
    for (uint32_t i = 0; i < 2 * n; i++) {
        int32_t v = out[i] < 0 ? -out[i] : out[i];
        if (v > top)
            top = v;
    }
    still = top > 4 ? 0 : still + 1;
    muted = mute && !top ? muted + 1 : 0;
    if (want_info) {
        w_read(&eng, info);
        want_info = 0;
        have_info = 1;
    }
    t = (fm1_ticks() - t0) / FM1_TICKS_PER_US;
    load_sum += t;
    load_n++;
    if (t > load_max)
        load_max = t;
    ease((int32_t)t);
}

static const uint8_t FORMAT[2] = {4, 1};

typedef struct {
    uint32_t format, turn;
    UiSave s;
} Kept;

#define GEN2 (sizeof(UiGen) - 2u)

typedef struct {
    uint32_t format, turn;

    struct {
        uint8_t scene, preset;
        uint16_t gen[4][GEN2 / 2u];
        UiKey key[6];
        UiGlo glo;
    } s;
} Kept2;

typedef struct {
    uint32_t format, turn;

    struct {
        uint8_t scene, preset;
        uint16_t gen[4][GEN2 / 2u];
        int8_t key[6][K_PAN];
        UiGlo glo;
    } s;
} Kept1;

typedef struct {
    uint32_t format, turn;
    uint16_t n;
    uint8_t len, takes, pr[TAKES + 1], pad_[3];
    Ev ev[EVENTS];
} KeptLoop;

_Static_assert(sizeof(Kept) <= SECTOR_MAX && sizeof(KeptLoop) <= SECTOR_MAX, "one sector each");

static union {
    Kept k;
    Kept2 k2;
    Kept1 k1;
    KeptLoop l;
} mem, other;

static uint32_t turns[2];

static int load_newer(uint32_t first, uint32_t which, uint32_t format, uint32_t n) {
    int a = !blob_load(first, &mem, n) && mem.k.format == format,
        b = !blob_load(first + 1u, &other, n) && other.k.format == format;
    if (b && (!a || (int32_t)(other.k.turn - mem.k.turn) > 0))
        mem = other;
    if (a || b)
        turns[which] = mem.k.turn;
    return a || b;
}

static int load_pages(void) {
    if (load_newer(0, 0, FORMAT[0], sizeof(Kept)))
        return 1;
    if (load_newer(0, 0, 3, sizeof(Kept))) {
        for (uint32_t i = 0; i < 4u; i++)
            mem.k.s.gen[i].flt[2] = -1;
        return 1;
    }
    UiSave *n = &other.k.s;
    const uint16_t (*gen)[GEN2 / 2u];
    if (load_newer(0, 0, 2, sizeof(Kept2))) {
        const Kept2 *o = &mem.k2;
        n->scene = o->s.scene;
        n->preset = o->s.preset;
        n->glo = o->s.glo;
        memcpy(n->key, o->s.key, sizeof n->key);
        gen = o->s.gen;
    } else if (load_newer(0, 0, 1, sizeof(Kept1))) {
        const Kept1 *o = &mem.k1;
        n->scene = o->s.scene;
        n->preset = o->s.preset;
        n->glo = o->s.glo;
        gen = o->s.gen;
        for (uint32_t i = 0; i < 6u; i++) {
            memcpy(n->key[i].p, o->s.key[i], K_PAN);
            n->key[i].p[K_PAN] = 50;
        }
    } else
        return 0;
    for (uint32_t i = 0; i < 4u; i++) {
        memcpy(&n->gen[i], gen[i], GEN2);
        n->gen[i].swing = n->gen[i].human = n->gen[i].flt[2] = -1;
    }
    mem.k.s = *n;
    return 1;
}

static void keep(uint32_t first, uint32_t which, uint32_t n) {
    mem.k.format = FORMAT[which];
    mem.k.turn = ++turns[which];
    if (blob_save(first + (turns[which] & 1u), &mem, n))
        blob_save(first + (turns[which] & 1u), &mem, n);
}

static void keep_loop(void) {
    if (you.state != Y_PLAY && you.state != Y_EMPTY)
        return;
    ui.save_loop = 0;
    mem.l.n = you.n;
    mem.l.len = you.len;
    mem.l.takes = you.takes;
    memcpy(mem.l.pr, you.pr, sizeof mem.l.pr);
    memcpy(mem.l.ev, you.ev, sizeof mem.l.ev);
    keep(2, 1, sizeof(KeptLoop));
}

#define LAST_AT (BLOBS_AT + 4u * 0x1000u)
static uint32_t last_n;

static uint32_t last_word(void) {
    uint32_t v = (uint32_t)ui.saved.scene | (uint32_t)ui.saved.glo.theme << 8;
    return 0xA5000000u | (v ^ 0x5Au) % 251u << 16 | v;
}

static void keep_last(void) {
    uint32_t w = last_word();
    ui.save_last = 0;
    if (flash_ok && last_n < 1024u) {
        fl_write(LAST_AT + last_n * 4u, (const uint8_t *)&w, 4);
        last_n++;
    }
}

static uint32_t load_last(void) {
    uint32_t w, v, got = 0;
    last_n = 0;
    if (!flash_ok) {
        last_n = 1024u;
        return 0;
    }
    for (uint32_t i = 0; i < 1024u; i++) {
        if (st_read(LAST_AT + i * 4u, &w, 4))
            continue;
        if (w != 0xFFFFFFFFu)
            last_n = i + 1u;
        v = w & 0xFFFFu;
        if (w == (0xA5000000u | (v ^ 0x5Au) % 251u << 16 | v) && (v & 255u) < 4u && v >> 8 < 4u)
            got = w;
    }
    if (last_n > 768u) {
        uint32_t took;
        fm1_wdt_feed();
        if (!fl_erase4k(LAST_AT, &took)) {
            last_n = 0;
            if (got && !fl_write(LAST_AT, (const uint8_t *)&got, 4))
                last_n = 1;
        }
    }
    return got;
}

static void saves(void) {
    uint32_t t = fm1_ms;
    if (ui.save_last)
        keep_last();
    if (!ui.save_state && !(ui.save_loop && !ui.playing && still > 120u))
        return;
    mute = 1;
    while (muted < 4u && fm1_ms - t < 200u)
        platform_poll();
    if (ui.save_state) {
        ui.save_state = 0;
        mem.k.s = ui.saved;
        keep(0, 0, sizeof(Kept));
    }
    if (ui.save_loop)
        keep_loop();
    mute = 0;
}

static uint8_t touched;

static void quiet_down(void) {
    mute = 1;
}

static void start(uint32_t seed) {
    int32_t k[4];
    ready = 0;
    for (uint32_t i = 0; i < 4u; i++)
        k[i] = ui.s.gen[ui.s.scene].home[i];
    you_reset(&you);
    w_init(&eng, &you, ui.s.scene, seed, k);
    if (load_newer(2, 1, FORMAT[1], sizeof(KeptLoop)) && mem.l.takes) {
        you.n = mem.l.n;
        you.len = mem.l.len;
        you.takes = mem.l.takes;
        memcpy(you.pr, mem.l.pr, sizeof mem.l.pr);
        memcpy(you.ev, mem.l.ev, sizeof mem.l.ev);
        w_loaded(&eng);
    }
    want_info = have_info = 0;
    ui_restart(&ui);
    ready = 1;
}

static void touch(void) {
    if (!touched) {
        touched = 1;
        start(fm1_ticks() | 1u);
    }
}

static uint32_t held;
static uint8_t news;

static void notes(void) {
    uint32_t edge = fm1_input_note_edges(), now = fm1_in.notes, tap = edge & ~now & ~held, down = now & ~held,
             up = held & ~now;
    if (down | tap)
        touch();
    if (down | tap | up)
        news = 1;
    for (uint32_t k = 0; k < 27u; k++) {
        if (up >> k & 1u)
            ui_key(&ui, (int32_t)k, 0);
        if ((down | tap) >> k & 1u)
            ui_key(&ui, (int32_t)k, 1);
        if (tap >> k & 1u)
            ui_key(&ui, (int32_t)k, 0);
    }
    held = now;
}

static void bend(uint32_t v) {
    if (v > 16383u)
        v = 16383u;
    midi_send(0xEFu, v & 127u, v >> 7);
}

static void remote(uint32_t c, uint32_t v) {
    if (c == 119u) {
        uint32_t n = load_n ? load_n : 1u, a = load_sum / n, m = load_max;
        load_sum = load_n = load_max = 0;
        bend(a);
        bend(m);
        bend((uint32_t)fm1_adc_read(FM1_ADC_BATT));
        bend((uint32_t)fm1_adc_read(FM1_ADC_MASTER));
        bend((uint32_t)audio_lag_max);
        audio_lag_max = 0;
        bend(eased);
        eased = 0;
        return;
    }
    touch();
    news = 1;
    if (c < 14u)
        ui_button(&ui, (int32_t)c, v != 0);
    else if (c >= 16u && c < 23u)
        ui_encoder(&ui, (int32_t)c - 16, (int32_t)v - 64);
    else if (c >= 32u && c < 59u)
        ui_key(&ui, (int32_t)c - 32, v != 0);
}

static void midi_in(int all) {
    static uint8_t st, a, b, waits;
    while (waits || midi_get(&st, &a, &b)) {
        uint32_t k = st & 0xF0u, ch = st & 15u;
        if (ch == 15u && k == 0xB0u) {
            waits = !all;
            if (waits)
                return;
            remote(a, b);
            continue;
        }
        if (k == 0x90u || k == 0x80u) {
            touch();
            ui_note(&ui, a, k == 0x90u && b);
        }
    }
}

static uint8_t drawing;

static void app_idle(void) {
    if (drawing) {
        notes();
        midi_in(0);
    }
}

static void panel(void) {
    uint32_t rel, press = fm1_input_edges(&rel);
    int32_t d;
    if (press)
        touch();
    if (press | rel)
        news = 1;
    for (uint32_t b = 0; b < 14u; b++) {
        if (press >> b & 1u)
            ui_button(&ui, (int32_t)b, 1);
        if (rel >> b & 1u)
            ui_button(&ui, (int32_t)b, 0);
    }
    for (uint32_t e = 0; e < 7u; e++)
        if ((d = fm1_enc_take(e)) != 0) {
            touch();
            news = 1;
            ui_encoder(&ui, (int32_t)e, d);
        }
}

static void lights(void) {
    static uint32_t was[4];
    uint32_t now[4];
    ui_lights(&ui, &now[0], &now[1], &now[2], &now[3]);
    for (uint32_t i = 0; i < 4u; i++) {
        uint32_t x = now[i] ^ was[i], n = i < 2u ? 14u : 27u;
        was[i] = now[i];
        if (x)
            for (uint32_t j = 0; j < n; j++)
                if (x >> j & 1u) {
                    uint32_t id = i < 2u ? j : KEY_LED(j);
                    if (i & 1u)
                        fm1_led_key_glow(id, now[i] >> j & 1u);
                    else
                        fm1_led_key(id, now[i] >> j & 1u);
                }
    }
}

#define TILES (240u / 8u)
static uint16_t piece[2][240u * 4u] POOL __attribute__((aligned(4)));
static uint32_t seen[240u / 4u][TILES] POOL;

static uint32_t tile(const uint16_t *p) {
    uint32_t h = 1;
    for (uint32_t y = 0; y < 4u; y++, p += 240) {
        const uint32_t *q = (const uint32_t *)(const void *)p;
        for (uint32_t i = 0; i < 4u; i++)
            h = (h ^ q[i]) * 16777619u;
        h ^= h >> 15;
    }
    return h;
}

static void draw(int all) {
    static uint32_t which, half;
    static uint16_t took[240u / ROWS + 1u];
    uint32_t t = fm1_ticks();
    drawing = 1;
    ui_frame(&ui, fm1_ms);
    for (uint32_t s = 0; s < 240u / ROWS; s++) {
        uint16_t *p = strip[which];
        uint32_t fresh[ROWS / 4u], one = 0, lo = TILES, hi = 0, top = ROWS / 4u, end = 0;
        ui_strip(&ui, p, (int32_t)(s * ROWS), (int32_t)ROWS);
        t = (fm1_ticks() - t) / FM1_TICKS_PER_US;
        took[s] = (uint16_t)t;
        for (uint32_t r = 0; r < ROWS / 4u; r++) {
            uint32_t *was = seen[s * (ROWS / 4u) + r];
            fresh[r] = 0;
            for (uint32_t c = 0; c < TILES; c++) {
                uint32_t h = tile(p + r * 960u + c * 8u);
                if (all || h != was[c]) {
                    was[c] = h;
                    one += c && fresh[r] >> (c - 1u) & 1u ? 43u : 63u;
                    fresh[r] |= 1u << c;
                    if (c < lo)
                        lo = c;
                    if (c >= hi)
                        hi = c + 1u;
                    if (r < top)
                        top = r;
                    end = r + 1u;
                }
            }
        }
        app_idle();
        t = fm1_ticks();
        if (!hi)
            continue;
        uint32_t x = lo * 8u, w = (hi - lo) * 8u, h = (end - top) * 4u, box = w * h * 4u / 3u;
        if (box <= took[s + 1u] + one * 2u) {
            uint16_t *o = p;
            const uint16_t *q = p + top * 960u + x;
            if (w < 240u || top)
                for (uint32_t y = 0; y < h; y++, q += 240)
                    for (uint32_t i = 0; i < w; i++)
                        *o++ = q[i];
            lcd_blit(x, s * ROWS + top * 4u, w, h, p);
            which ^= 1u;
        } else
            for (uint32_t r = top; r < end; r++)
                for (uint32_t c = lo; c < hi; c++)
                    if (fresh[r] >> c & 1u) {
                        for (x = c * 8u, w = 0; c < hi && fresh[r] >> c & 1u; c++)
                            w += 8u;
                        uint16_t *o = piece[half];
                        const uint16_t *q = p + r * 960u + x;
                        for (uint32_t y = 0; y < 4u; y++, q += 240)
                            for (uint32_t i = 0; i < w; i++)
                                *o++ = q[i];
                        lcd_blit(x, s * ROWS + r * 4u, w, 4, piece[half]);
                        half ^= 1u;
                    }
        t = fm1_ticks();
    }
    drawing = 0;
}

static int32_t percent(int32_t v, int32_t lo, int32_t hi) {
    v = (v - lo) * 100 / (hi - lo);
    return v < 0 ? 0 : v > 100 ? 100 : v;
}

static void app_main(void) {
    uint32_t shown = 0, slow = 0;
    int all = 1;
    int32_t batt = -1;
    int k = load_pages();
    uint32_t last = load_last();
    if (last) {
        if (!k) {
            ui_defaults(&mem.k.s);
            k = 1;
        }
        mem.k.s.scene = (uint8_t)last;
        mem.k.s.glo.theme = (int8_t)(last >> 8);
    }
    ui_init(&ui, &view, k ? &mem.k.s : 0);
    start(7);
    for (;;) {
        all |= mirror_poll();
        if (backup_poll()) {
            platform_poll();
            continue;
        }
        platform_poll();
        notes();
        panel();
        midi_in(1);
        ui_tick(&ui, fm1_ms);
        lights();
        saves();
        if (fm1_ms - slow >= 200u) {
            int32_t a = fm1_adc_read(FM1_ADC_BATT);
            slow = fm1_ms;
            if (a >= 0) {
                batt = batt < 0 ? a * 16 : batt + (a * 16 - batt) / 8;
                ui.battery = (int8_t)percent(batt / 16, 520, 650);
            }
            if ((a = fm1_adc_read(FM1_ADC_MASTER)) >= 0)
                ui.volume = (int8_t)percent(a, 0, 1015);
        }
        if (fm1_ms - shown < (news ? 15u : 40u) && !all)
            continue;
        shown = fm1_ms;
        news = 0;
        if (have_info) {
            have_info = 0;
            ui_info(&ui, info);
        }
        want_info = 1;
        draw(all);
        all = 0;
    }
}
