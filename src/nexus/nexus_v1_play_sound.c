/* The sound effects of Dungeon Master Nexus.
 *
 * SNDLEVnn.SAL is an image of the Saturn's sound memory from 0xB000 on, and
 * SNDLEVnn.MAP lists what is where: instruments (kind 0), tunes (1), and the
 * program (2) and work memory (3) of the echo unit. The original plays them
 * with Sega's sound driver, SDDRVS.TSK 2.10; addresses below are in that file.
 * Only what the 32 files of the game use is here: no FM, no software envelopes. */

#include "nexus_v1_play_sound.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { RAM = 0x80000, IMAGE = 0xb000, SLOTS = 32, TUNES = NEXUS_V1_PLAY_SOUND_TUNES, CHANNELS = 16,
       SILENT = 0x3ff << 16, RING = 0x8000 };

typedef struct Area { uint8_t kind, bank; uint32_t at, size; } Area;

typedef enum { ATTACK, DECAY, SUSTAIN, RELEASE } Stage;

typedef struct Slot {
    int on, tune, channel, note, held;
    uint32_t born;
    uint32_t tone;                 /* the instrument layer */
    uint32_t start;                /* bytes in sound memory */
    uint32_t from, to;             /* loop, in samples */
    int loop, wide, flip, zero, backwards;
    double at, step;
    Stage stage;
    int32_t level;                 /* envelope: 0 loud to 0x3ff quiet, 16 fraction bits */
    int rate[4], sustain, hold;
    double gain;                   /* total level */
    double dry_left, dry_right, wet;
    double wave;                   /* the slow oscillator, 0 to 1 */
    double wave_step, bend_depth, dim_depth;
    int bend_shape, dim_shape;
    uint32_t chance;
} Slot;

typedef struct Channel { int bank, program, bend, wheel; } Channel;

typedef struct Off { uint32_t when; int slot; uint32_t born; } Off;

typedef struct Tune {
    int playing, volume;
    uint32_t base, at, data;       /* the tune, the next event and the events' start */
    uint32_t tempo, tempo_left;    /* tempo list */
    int tempo_count;
    double per_tick, wait;         /* output samples */
    uint32_t tick, due;
    uint32_t gate, delay;          /* extensions in front of a note */
    uint32_t loop;                 /* 0: none */
    uint32_t back; int refer;      /* a borrowed stretch */
    Channel channel[CHANNELS];
    Off off[64];
} Tune;

struct Nexus_V1_PlaySound {
    uint8_t ram[RAM];
    Area area[32];
    int areas;
    uint32_t tones;                /* instrument bank in use */
    Slot slot[SLOTS];
    Tune tune[TUNES];
    int next_tune;
    uint32_t born;
    /* the echo unit */
    int echo;
    uint16_t coefficient[64], place[64];
    uint16_t program[128][4];
    int steps;
    int32_t temp[128], mems[32], mixs[16];
    int32_t effect[16];
    uint32_t ring_base, ring_size;
    uint32_t turn;
    double effect_left[16], effect_right[16];
};

static uint32_t be16(const Nexus_V1_PlaySound *s, uint32_t a)
{ return a + 1u < RAM ? (uint32_t)s->ram[a] << 8 | s->ram[a + 1u] : 0; }
static uint32_t be32(const Nexus_V1_PlaySound *s, uint32_t a) { return be16(s, a) << 16 | be16(s, a + 2u); }
static uint32_t byte(const Nexus_V1_PlaySound *s, uint32_t a) { return a < RAM ? s->ram[a] : 0; }

static const Area *area(const Nexus_V1_PlaySound *s, unsigned kind, unsigned bank)
{
    int i;
    for (i = 0; i < s->areas; i++) if (s->area[i].kind == kind && s->area[i].bank == bank) return &s->area[i];
    return NULL;
}

/* ---- the sound chip ---- */

/* Time in ms of a whole decay, SCSP manual, rate 0 to 63. An attack takes the
 * same steps, but each as large as a sixteenth of what is left. */
static const double k_decay[64] = {
    0, 0, 118200, 101300, 88600, 70900, 59100, 50700, 44300, 35500, 29600, 25300, 22200, 17700, 14800, 12700,
    11100, 8900, 7400, 6300, 5500, 4400, 3700, 3200, 2800, 2200, 1800, 1600, 1400, 1100, 920, 790,
    690, 550, 460, 390, 340, 270, 230, 200, 170, 140, 110, 98, 85, 68, 57, 49,
    43, 34, 28, 25, 22, 18, 14, 12, 11, 8.5, 7.1, 6.1, 5.4, 4.3, 3.6, 3.1};
static const double k_wave_hz[32] = {
    0.17, 0.19, 0.23, 0.27, 0.34, 0.39, 0.45, 0.55, 0.68, 0.78, 0.92, 1.10, 1.39, 1.60, 1.87, 2.27,
    2.87, 3.31, 3.92, 4.79, 6.15, 7.18, 8.60, 10.8, 14.4, 17.2, 21.5, 28.7, 43.1, 57.4, 86.1, 172.3};
static const double k_bend_cents[8] = {0, 7, 13.5, 27, 55, 112, 230, 494};
static const double k_dim_db[8] = {0, 0.4, 0.8, 1.5, 3, 6, 12, 24};

static double send(uint32_t level) { return level & 7u ? ldexp(1.0, (int)(level & 7u) - 7) : 0.0; }

/* Level in bits 7 to 5, side in bit 4, 3 dB steps in bits 3 to 0. */
static void place(uint32_t v, double *left, double *right)
{
    double all = send(v >> 5), weak = (v & 15u) == 15u ? 0.0 : pow(10.0, -(double)(v & 15u) * 3.0 / 20.0);
    *left = v & 16u ? all : all * weak;
    *right = v & 16u ? all * weak : all;
}

static int slot_rate(const Slot *v, int stage)
{
    int r = v->rate[stage];
    return r <= 0 ? 0 : r > 60 ? 60 : r;
}

static void slot_envelope(Slot *v)
{
    double ms = k_decay[slot_rate(v, v->stage)];
    int32_t part = ms > 0 ? (int32_t)(SILENT / (ms * 44.1)) : 0;
    if (v->stage == ATTACK) {
        v->level -= (int32_t)((double)part * ((v->level >> 20) + 1));
        if (v->level <= 0) { v->level = 0; v->stage = DECAY; }
        return;
    }
    v->level += part;
    if (v->stage == DECAY && v->level >> 21 >= v->sustain) v->stage = SUSTAIN;
    if (v->level >= SILENT) { v->level = SILENT; if (v->stage == RELEASE) v->on = 0; }
}

static double slot_read(const Nexus_V1_PlaySound *s, const Slot *v, uint32_t n)
{
    int32_t x;
    if (v->zero) x = 0;
    else if (v->wide) x = (int16_t)be16(s, v->start + n * 2u);
    else x = (int16_t)(byte(s, v->start + n) << 8);
    return (int16_t)(x ^ v->flip);
}

static double wave_value(Slot *v, int shape)            /* -1 to 1 */
{
    double w = v->wave;
    switch (shape) {
    case 0: return w < 0.5 ? w * 2.0 : w * 2.0 - 2.0;
    case 1: return w < 0.5 ? 1.0 : -1.0;
    case 2: return w < 0.25 ? w * 4.0 : w < 0.75 ? 2.0 - w * 4.0 : w * 4.0 - 4.0;
    default: return (double)(int32_t)v->chance / 2147483648.0;
    }
}

static double slot_sample(Nexus_V1_PlaySound *s, Slot *v)
{
    uint32_t n = (uint32_t)v->at;
    double part = v->at - n, x, y, step = v->step, loud;
    x = slot_read(s, v, n);
    y = slot_read(s, v, v->loop && n + 1u >= v->to ? v->from : n + 1u);
    x += (y - x) * part;
    slot_envelope(v);
    loud = v->gain;
    if (!(v->hold && v->stage == ATTACK)) loud *= pow(10.0, -(double)v->level / SILENT * 96.0 / 20.0);
    if (v->wave_step > 0) {
        if (v->dim_depth > 0)
            loud *= pow(10.0, -(wave_value(v, v->dim_shape) + 1.0) * 0.5 * v->dim_depth / 20.0);
        if (v->bend_depth > 0) step *= exp2(wave_value(v, v->bend_shape) * v->bend_depth / 1200.0);
        v->wave += v->wave_step;
        if (v->wave >= 1.0) { v->wave -= 1.0; v->chance = v->chance * 1103515245u + 12345u; }
    }
    if (v->backwards) {
        v->at -= step;
        if (v->at < v->from) {
            if (v->loop == 3) { v->at = 2.0 * v->from - v->at; v->backwards = 0; }
            else v->at += (double)(v->to - v->from);
        }
    } else {
        v->at += step;
        if (v->at >= v->to) {
            if (!v->loop) v->on = 0;
            else if (v->loop == 1) { while (v->at >= v->to) v->at -= (double)(v->to - v->from); }
            else { v->at = v->to - (v->at - v->to) - 1.0; v->backwards = 1; }
        }
    }
    return x * loud;
}

/* ---- the echo unit (DSP of the SCSP) ---- */

static int32_t limit24(int64_t v) { return v > 0x7fffff ? 0x7fffff : v < -0x800000 ? -0x800000 : (int32_t)v; }
static int32_t wrap24(int64_t v) { return (int32_t)(((uint32_t)v & 0xffffffu) ^ 0x800000u) - 0x800000; }

/* Work memory holds 16-bit floats: sign, 4 bits of exponent, 11 bits. */
static uint32_t float_pack(int32_t v)
{
    uint32_t sign = (uint32_t)v >> 23 & 1u, t = ((uint32_t)v ^ (uint32_t)v << 1) & 0xffffffu, e = 0, m;
    while (e < 12u && !(t & 0x800000u)) { t <<= 1; e++; }
    m = e < 12u ? (uint32_t)v << e & 0x3fffffu : (uint32_t)v << 11;
    return sign << 15 | e << 11 | (m >> 11 & 0x7ffu);
}

static int32_t float_unpack(uint32_t v)
{
    uint32_t sign = v >> 15 & 1u, e = v >> 11 & 15u, m = (v & 0x7ffu) << 11;
    if (e > 11u) { e = 11u; m |= sign << 22; } else m |= (sign ^ 1u) << 22;
    m |= sign << 23;
    return wrap24(m) >> e;
}

static void echo_run(Nexus_V1_PlaySound *s)
{
    int64_t sum = 0;
    int32_t shifted = 0, input = 0, memory = 0, y_kept = 0;
    uint32_t fraction = 0, address = 0;
    int i;
    memset(s->effect, 0, sizeof s->effect);
    for (i = 0; i < s->steps; i++) {
        const uint16_t *w = s->program[i];
        uint32_t tra = w[0] >> 8 & 127u, twa = w[0] & 127u, ira = w[1] >> 6 & 63u, iwa = w[1] & 31u;
        uint32_t shift = w[2] >> 4 & 3u, masa = w[3] >> 2 & 31u;
        int32_t b, x, y;
        if (ira < 0x20u) input = s->mems[ira];
        else if (ira < 0x30u) input = wrap24((int64_t)s->mixs[ira - 0x20u] * 256);
        else input = 0;
        if (w[1] & 0x20u) { s->mems[iwa] = memory; if (ira == iwa) input = memory; }
        b = s->temp[(tra + s->turn) & 127u];
        x = w[1] & 0x8000u ? input : b;
        if (w[2] & 2u) b = 0;
        else { if (w[2] & 1u) b = wrap24(sum); if (w[2] & 4u) b = -b; }
        switch (w[1] >> 13 & 3u) {
        case 0: y = (int32_t)fraction; break;
        case 1: y = s->coefficient[w[3] >> 9 & 63u] >> 3; break;
        case 2: y = y_kept >> 11 & 0x1fff; break;
        default: y = y_kept >> 4 & 0xfff; break;
        }
        if (w[2] & 8u) y_kept = input;
        shifted = shift == 0 ? limit24(sum) : shift == 1u ? limit24(sum * 2) : shift == 2u ? wrap24(sum * 2) : wrap24(sum);
        y = (y & 0xfff) - (y & 0x1000);
        sum = ((int64_t)x * y >> 12) + b;
        sum = (int64_t)(int32_t)((uint32_t)sum << 6) >> 6;             /* 26 bits */
        if (w[0] & 0x80u) s->temp[(twa + s->turn) & 127u] = shifted;
        if (w[2] & 0x40u) fraction = shift == 3u ? (uint32_t)shifted & 0xfffu : (uint32_t)(shifted >> 11) & 0x1fffu;
        if (w[2] & 0x6000u) {
            uint32_t a = s->place[masa];
            if (!(w[2] & 0x8000u)) a += s->turn;
            if (w[3] & 2u) a += address & 0xfffu;
            if (w[3] & 1u) a++;
            a &= w[2] & 0x8000u ? 0xffffu : s->ring_size - 1u;
            a = s->ring_base + a * 2u;
            if (i & 1 && a + 1u < RAM) {
                if (w[2] & 0x2000u)
                    memory = w[3] & 0x8000u ? (int32_t)(int16_t)be16(s, a) * 256 : float_unpack(be16(s, a));
                if (w[2] & 0x4000u) {
                    uint32_t v = w[3] & 0x8000u ? (uint32_t)(shifted >> 8) & 0xffffu : float_pack(shifted);
                    s->ram[a] = (uint8_t)(v >> 8); s->ram[a + 1u] = (uint8_t)v;
                }
            }
        }
        if (w[2] & 0x80u) address = shift == 3u ? (uint32_t)(shifted >> 12) & 0xfffu : (uint32_t)(input >> 16) & 0xfffu;
        if (w[2] & 0x1000u) s->effect[w[2] >> 8 & 15u] += shifted >> 8;
    }
    s->turn--;
    memset(s->mixs, 0, sizeof s->mixs);
}

/* The file sdp01.EXB: name, 0x20 ring size, 0x40 coefficients, 0xc0 addresses,
 * 0x140 the program. */
static void echo_load(Nexus_V1_PlaySound *s)
{
    const Area *p = area(s, 2u, 0), *work = area(s, 3u, 0);
    int i, k;
    s->echo = 0;
    if (!p || !work || p->size < 0x540u) return;
    for (i = 0; i < 64; i++) {
        s->coefficient[i] = (uint16_t)be16(s, p->at + 0x40u + (uint32_t)i * 2u);
        s->place[i] = (uint16_t)be16(s, p->at + 0xc0u + (uint32_t)i * 2u);
    }
    s->steps = 0;
    for (i = 0; i < 128; i++) for (k = 0; k < 4; k++) {
        s->program[i][k] = (uint16_t)be16(s, p->at + 0x140u + (uint32_t)(i * 8 + k * 2));
        if (s->program[i][k]) s->steps = i + 1;
    }
    s->ring_size = 0x2000u << (byte(s, p->at + 0x20u) & 3u);
    s->ring_base = work->at & ~0x1fffu;
    if (s->ring_base + s->ring_size * 2u > RAM) return;
    memset(s->temp, 0, sizeof s->temp);
    memset(s->mems, 0, sizeof s->mems);
    memset(s->mixs, 0, sizeof s->mixs);
    for (i = 0; i < (int)s->ring_size; i++) {              /* silence, as a float */
        s->ram[s->ring_base + (uint32_t)i * 2u] = (uint8_t)(float_pack(0) >> 8);
        s->ram[s->ring_base + (uint32_t)i * 2u + 1u] = (uint8_t)float_pack(0);
    }
    s->echo = 1;
}

/* ---- instruments ---- */

/* 39E2: how hard a key is struck, by one of the instrument bank's curves. */
static int strike(const Nexus_V1_PlaySound *s, uint32_t tones, uint32_t curve, int velocity)
{
    uint32_t p = tones + be16(s, tones + 2u) + curve * 10u;
    int slope = (int)byte(s, p++), point = 0, level = 0, v, d, k, n;
    for (n = 0; n < 3 && velocity > (int)byte(s, p); n++) {
        point = (int)byte(s, p); level = (int)byte(s, p + 1u); slope = (int)byte(s, p + 2u); p += 3u;
    }
    d = velocity - point;
    k = slope >> 4;
    switch (slope & 7) {
    case 0: case 4: v = level; break;
    case 1: v = ((slope & 8 ? d * 12 : d * 8) << k >> 3) + level; break;
    case 2: v = d + level; break;
    case 3: v = (d >> k) + level; break;
    case 5: v = level - (d >> k); break;
    case 6: v = level - d; break;
    default: v = level - ((slope & 8 ? d * 12 : d * 8) << k >> 3); break;
    }
    if (v < 0) v = 0;
    if (v > 127) v = 127;
    return v ? v : 1;
}

/* 3AF6 */
static void slot_pitch(const Nexus_V1_PlaySound *s, Slot *v, int bend)
{
    double key = v->note - (int)(byte(s, v->tone + 0x19u) & 127u)
               + ((int8_t)byte(s, v->tone + 0x1au) + bend) / 256.0;
    v->step = exp2(key / 12.0);
}

static void slot_off(Slot *v)
{ if (v->on && v->held) { v->held = 0; v->stage = RELEASE; } }

static Slot *slot_free(Nexus_V1_PlaySound *s)
{
    Slot *best = NULL;
    int i;
    for (i = 0; i < SLOTS; i++) if (!s->slot[i].on) return &s->slot[i];
    for (i = 0; i < SLOTS; i++) {                        /* 380C: the oldest, released ones first */
        Slot *v = &s->slot[i];
        if (!best || (v->held != best->held ? !v->held : v->born < best->born)) best = v;
    }
    return best;
}

/* 38B2 */
static Slot *slot_start(Nexus_V1_PlaySound *s, int tune, int channel, uint32_t tones, uint32_t tone, int bias, int key, int velocity)
{
    const Tune *t = &s->tune[tune];
    Slot *v = slot_free(s);
    uint32_t head = be32(s, tone + 2u) + tones, eg1 = be16(s, tone + 10u), eg2 = be16(s, tone + 12u);
    uint32_t wave = be16(s, tone + 0x14u), krs = eg2 >> 10 & 15u;
    int above = key - (int)(byte(s, tone + 0x19u) & 127u) + 120;
    int octave = above / 12 - 10, scale, i, loud;
    memset(v, 0, sizeof *v);
    v->on = v->held = 1;
    v->born = ++s->born;
    v->tune = tune; v->channel = channel; v->note = key; v->tone = tone;
    v->start = head & 0x7ffffu;
    v->wide = !(head & 0x100000u);
    v->loop = (int)(head >> 21 & 3u);
    v->zero = (head >> 23 & 3u) != 0;
    v->flip = (head & 0x2000000u ? 0x7fff : 0) | (head & 0x4000000u ? 0x8000 : 0);
    v->from = be16(s, tone + 6u);
    v->to = be16(s, tone + 8u);
    if (v->to <= v->from) v->loop = 0;
    if (!v->to) v->to = 1;
    /* rates: twice the value, and faster for higher keys */
    scale = krs == 15u ? 0 : octave + 2 * (int)krs + (above % 12 > 7);
    v->rate[ATTACK] = (int)(eg1 & 31u); v->rate[DECAY] = (int)(eg1 >> 6 & 31u);
    v->rate[SUSTAIN] = (int)(eg1 >> 11 & 31u); v->rate[RELEASE] = (int)(eg2 & 31u);
    for (i = 0; i < 4; i++) if (v->rate[i]) { v->rate[i] = v->rate[i] * 2 + scale; if (v->rate[i] < 1) v->rate[i] = 1; }
    v->sustain = (int)(eg2 >> 5 & 31u);
    v->hold = (int)(eg1 >> 5 & 1u);
    v->level = SILENT / 0x3ff * 0x280;
    /* 3A56: volume of the instrument, the key, the channel and the tune */
    loud = (int)(~byte(s, tone + 15u) & 255u) + bias;
    loud = loud < 0 ? 0 : loud > 255 ? 255 : loud;
    loud = strike(s, tones, byte(s, tone + 0x1du), velocity) * loud >> 8;
    loud = (loud * 127 >> 6) + t->volume - 128;
    loud = loud < 0 ? 0 : loud > 255 ? 255 : loud;
    v->gain = pow(10.0, -(255 - loud) * 0.375 / 20.0);
    place(byte(s, tone + 0x18u) & 0xe0u, &v->dry_left, &v->dry_right);
    v->wet = send(byte(s, tone + 0x17u));
    v->wave_step = k_wave_hz[wave >> 10 & 31u] / NEXUS_V1_PLAY_SOUND_RATE;
    v->bend_shape = (int)(wave >> 8 & 3u); v->bend_depth = k_bend_cents[wave >> 5 & 7u];
    v->dim_shape = (int)(wave >> 3 & 3u); v->dim_depth = k_dim_db[wave & 7u];
    v->chance = s->born * 2654435761u;
    slot_pitch(s, v, t->channel[channel].bend);
    return v;
}

/* ---- tunes ---- */

static void tune_tempo(Nexus_V1_PlaySound *s, Tune *t)
{
    uint32_t us = be32(s, t->tempo + 4u), parts = be16(s, t->base);
    t->tempo_left = be32(s, t->tempo);
    t->tempo += 8u;
    t->tempo_count--;
    if (us && parts) t->per_tick = us / 1e6 * NEXUS_V1_PLAY_SOUND_RATE / parts;
    if (t->per_tick < 1.0) t->per_tick = 1.0;
}

static void tune_key(Nexus_V1_PlaySound *s, int n, int channel, int key, int velocity, uint32_t gate)
{
    Tune *t = &s->tune[n];
    const Channel *c = &t->channel[channel];
    const Area *a = area(s, 0, (unsigned)c->bank);
    uint32_t voice;
    int layers, i, k;
    if (!a || !velocity || (uint32_t)c->program * 2u + 8u >= be16(s, a->at)) return;
    voice = a->at + be16(s, a->at + 8u + (uint32_t)c->program * 2u);
    layers = (int8_t)byte(s, voice + 2u) + 1;
    for (i = 0; i < layers; i++) {
        uint32_t tone = voice + 4u + (uint32_t)i * 32u;
        Slot *v;
        if (key < (int)byte(s, tone) || key > (int)byte(s, tone + 1u)) continue;
        v = slot_start(s, n, channel, a->at, tone, (int8_t)byte(s, voice + 3u), key, velocity);
        for (k = 0; k < 64; k++) if (t->off[k].slot < 0) break;
        if (k == 64) k = 0;
        t->off[k].when = t->tick + gate; t->off[k].slot = (int)(v - s->slot); t->off[k].born = v->born;
    }
}

/* One event; the answer is the time until the next. */
static uint32_t tune_event(Nexus_V1_PlaySound *s, int n)
{
    static const uint32_t gates[4] = {0x200, 0x800, 0x1000, 0x2000}, delays[4] = {0x100, 0x200, 0x800, 0x1000};
    Tune *t = &s->tune[n];
    uint32_t p = t->at, e = byte(s, p), wait = 0;
    int c = (int)(e & 15u);
    if (e < 0x80u) {
        uint32_t gate = t->gate + (e >> 6 & 1u) * 256u + byte(s, p + 3u);
        wait = t->delay + (e >> 5 & 1u) * 256u + byte(s, p + 4u);
        tune_key(s, n, c, (int)byte(s, p + 1u), (int)byte(s, p + 2u), gate);
        t->gate = t->delay = 0;
        p += 5u;
    } else if (e == 0x81u) {                             /* play a stretch from before */
        t->refer = (int)byte(s, p + 3u);
        t->back = p + 4u;
        p = t->data + be16(s, p + 1u);
    } else if (e == 0x82u) {                             /* start, then end of the loop */
        wait = byte(s, p + 1u);
        p += 2u;
        if (!t->loop) t->loop = p; else p = t->loop;
    } else if (e == 0x83u || p + 5u >= RAM) {
        t->playing = 0;
    } else if (e >= 0x88u && e < 0x8cu) { t->gate += gates[e & 3u]; p++; }
    else if (e >= 0x8cu && e < 0x90u) { t->delay += delays[e & 3u]; p++; }
    else switch (e >> 4) {
    case 10: wait = byte(s, p + 3u); p += 4u; break;
    case 11:
        if (byte(s, p + 1u) == 32u) t->channel[c].bank = (int)byte(s, p + 2u);
        else if (byte(s, p + 1u) == 1u) t->channel[c].wheel = (int)byte(s, p + 2u);
        wait = byte(s, p + 3u); p += 4u;
        break;
    case 12: t->channel[c].program = (int)byte(s, p + 1u); wait = byte(s, p + 2u); p += 3u; break;
    case 13: wait = byte(s, p + 2u); p += 3u; break;
    case 14: {
        int k;
        t->channel[c].bend = ((int)byte(s, p + 1u) - 64) * 8;      /* 34C6: two half notes */
        for (k = 0; k < SLOTS; k++)
            if (s->slot[k].on && s->slot[k].tune == n && s->slot[k].channel == c)
                slot_pitch(s, &s->slot[k], t->channel[c].bend);
        wait = byte(s, p + 2u); p += 3u;
        break;
    }
    default: t->playing = 0; break;
    }
    if (t->refer && e != 0x81u && !--t->refer) p = t->back;
    t->at = p;
    return wait;
}

static int tune_sounds(const Tune *t)
{ int i; for (i = 0; i < 64; i++) if (t->off[i].slot >= 0) return 1; return 0; }

static void tune_tick(Nexus_V1_PlaySound *s, int n)
{
    Tune *t = &s->tune[n];
    int i;
    t->tick++;
    for (i = 0; i < 64; i++) if (t->off[i].slot >= 0 && t->off[i].when <= t->tick) {
        Slot *v = &s->slot[t->off[i].slot];
        if (v->born == t->off[i].born) slot_off(v);
        t->off[i].slot = -1;
    }
    if (t->tempo_count > 0 && t->tempo_left && !--t->tempo_left) tune_tempo(s, t);
}

/* ---- */

Nexus_V1_PlaySound *nexus_v1_play_sound_new(void)
{
    Nexus_V1_PlaySound *s = calloc(1, sizeof *s);
    if (s) s->effect_right[0] = s->effect_left[1] = 1.0;
    return s;
}

void nexus_v1_play_sound_free(Nexus_V1_PlaySound *s) { free(s); }

int nexus_v1_play_sound_load(Nexus_V1_PlaySound *s, const uint8_t *map, size_t map_size,
                             const uint8_t *bank, size_t bank_size)
{
    size_t i;
    if (!s) return 0;
    nexus_v1_play_sound_stop(s, -1);
    memset(s->slot, 0, sizeof s->slot);
    memset(s->ram, 0, sizeof s->ram);
    s->areas = s->echo = 0;
    if (!map || !bank || bank_size > RAM - IMAGE) return 0;
    memcpy(s->ram + IMAGE, bank, bank_size);
    for (i = 0; i + 8u <= map_size && map[i] != 0xffu && s->areas < 32; i += 8u) {
        Area *a = &s->area[s->areas];
        a->kind = map[i] >> 4; a->bank = map[i] & 15u;
        a->at = ((uint32_t)map[i + 1u] & 15u) << 16 | (uint32_t)map[i + 2u] << 8 | map[i + 3u];
        a->size = (uint32_t)map[i + 5u] << 16 | (uint32_t)map[i + 6u] << 8 | map[i + 7u];
        if (a->at < IMAGE || a->at > RAM || a->size > RAM - a->at) { s->areas = 0; return 0; }
        s->areas++;
    }
    echo_load(s);
    if (s->echo) {                                       /* the first mixer of the instruments */
        const Area *a = area(s, 0, 0);
        if (a) for (i = 0; i < 16u; i++)
            place(byte(s, a->at + be16(s, a->at) + (uint32_t)i), &s->effect_left[i], &s->effect_right[i]);
    }
    return s->areas > 0;
}

void nexus_v1_play_sound_stop(Nexus_V1_PlaySound *s, int tune)
{
    int i, k;
    if (!s) return;
    for (i = 0; i < TUNES; i++) if (tune < 0 || tune == i) {
        s->tune[i].playing = 0;
        for (k = 0; k < 64; k++) s->tune[i].off[k].slot = -1;
        for (k = 0; k < SLOTS; k++) if (s->slot[k].tune == i) slot_off(&s->slot[k]);
    }
}

int nexus_v1_play_sound_start(Nexus_V1_PlaySound *s, unsigned bank, unsigned number, unsigned volume)
{
    const Area *a;
    Tune *t;
    int n, i;
    if (!s) return -1;
    a = area(s, 1u, bank);
    if (!a || number >= be16(s, a->at)) return -1;
    n = s->next_tune;
    s->next_tune = n + 1 >= TUNES ? 0 : n + 1;            /* 0604101C: in turn */
    nexus_v1_play_sound_stop(s, n);
    t = &s->tune[n];
    memset(t, 0, sizeof *t);
    for (i = 0; i < 64; i++) t->off[i].slot = -1;
    t->base = a->at + be32(s, a->at + 2u + number * 4u);
    if (t->base + 16u >= RAM) return -1;
    t->tempo = t->base + 8u;
    t->tempo_count = (int)be16(s, t->base + 2u);
    t->data = t->at = t->base + be16(s, t->base + 4u);
    t->volume = volume > 127u ? 127 : (int)volume;
    t->per_tick = NEXUS_V1_PLAY_SOUND_RATE / 960.0;
    if (t->tempo_count > 0) tune_tempo(s, t);
    t->playing = 1;
    return n;
}

void nexus_v1_play_sound_mix(Nexus_V1_PlaySound *s, int32_t *out, size_t frames)
{
    size_t f;
    int i;
    if (!s || !out || !s->areas) return;
    for (f = 0; f < frames; f++, out += 2) {
        double left = 0, right = 0;
        for (i = 0; i < TUNES; i++) {
            Tune *t = &s->tune[i];
            int events = 256;                            /* a damaged file must not hang */
            if (!t->playing && !tune_sounds(t)) continue;
            while (t->playing && t->tick >= t->due) {
                t->due += tune_event(s, i);
                if (!--events) t->playing = 0;
            }
            t->wait += 1.0;
            while (t->wait >= t->per_tick) { t->wait -= t->per_tick; tune_tick(s, i); }
        }
        for (i = 0; i < SLOTS; i++) {
            Slot *v = &s->slot[i];
            double x;
            if (!v->on) continue;
            x = slot_sample(s, v);
            left += x * v->dry_left;
            right += x * v->dry_right;
            s->mixs[0] += (int32_t)(x * v->wet);
        }
        if (s->echo) {
            echo_run(s);
            for (i = 0; i < 16; i++) {
                left += s->effect[i] * s->effect_left[i];
                right += s->effect[i] * s->effect_right[i];
            }
        }
        out[0] += (int32_t)left;
        out[1] += (int32_t)right;
    }
}
