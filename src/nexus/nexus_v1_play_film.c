/* The films of the disc: DMV0.AVI (opening), DMV1.AVI and DMV2.AVI (ending). */

#include "nexus_v1_play_film.h"

#include <stdlib.h>
#include <string.h>

enum { W = NEXUS_V1_PLAY_FILM_W, H = NEXUS_V1_PLAY_FILM_H, PAIRS = W / 2, CHUNK_MAX = 0x40000,
       WORDS = 0x25038, WORD_SIZE = 16,          /* TM.BIN: 256 code words for the pictures */
       STEPS_LIGHT = 0x24eb4, STEPS_COLOUR = 0x24ef4,
       BLOCK = 512, HEARD = 1 << 16, UNCHANGED_ROW = W / 4 / 8 };

typedef struct Word { uint32_t light[4], colour[4]; uint8_t last[4]; } Word;

struct Nexus_V1_PlayFilm {
    Nexus_V1_PlayFilmRead read;
    void *user;
    uint32_t at, end;
    Word word[256];
    uint8_t chunk[CHUNK_MAX + 8];
    uint32_t pair[PAIRS * H];                    /* two pixels, the left one low */
    uint16_t picture[W * H];
    uint8_t block[BLOCK];
    size_t block_size;
    int16_t heard[HEARD];
    size_t heard_from, heard_count;
};

static uint32_t le32(const uint8_t *p)
{ return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static int32_t be16s(const uint8_t *p) { return (int16_t)(p[0] << 8 | p[1]); }

/* ---- pictures ---- */

/* A code word is a run of up to four changes, each a pair of steps. */
static int words_load(Nexus_V1_PlayFilm *f, const uint8_t *program, size_t size)
{
    int i, k;
    if (!program || size < WORDS + 256u * WORD_SIZE) return 0;
    for (i = 0; i < 256; i++) {
        const uint8_t *w = program + WORDS + i * WORD_SIZE;
        int n = w[0] / 2;
        if (n < 1 || n > 4 || (w[0] & 1)) return 0;
        for (k = 0; k < n; k++) {
            uint32_t a, b;
            if (w[1 + k * 2] > 7 || w[2 + k * 2] > 7) return 0;
            a = (uint32_t)be16s(program + STEPS_LIGHT + w[1 + k * 2] * 2);
            b = (uint32_t)be16s(program + STEPS_LIGHT + w[2 + k * 2] * 2);
            a = (uint32_t)((int32_t)a / 2) * 0x421u;    /* the same in red, green and blue; the */
            b = (uint32_t)((int32_t)b / 2) * 0x421u;    /* steps are for six bits */
            f->word[i].light[k] = a + (b << 16);
            a = (uint32_t)be16s(program + STEPS_COLOUR + w[1 + k * 2] * 2);
            b = (uint32_t)be16s(program + STEPS_COLOUR + w[2 + k * 2] * 2);
            a = (a << 10) + b;                   /* red and blue of both pixels */
            f->word[i].colour[k] = a + (a << 16);
            f->word[i].last[k] = k == n - 1;
        }
    }
    return 1;
}

typedef struct Codes { const uint8_t *at, *end; const Word *word; int step; const Word *words; int over; } Codes;

static void next_word(Codes *c)
{
    if (c->at >= c->end) { c->over++; c->word = c->words; }
    else c->word = &c->words[*c->at++];
    c->step = 0;
}

static uint32_t change(Codes *c, int colour)
{
    uint32_t all = colour ? c->word->colour[c->step] : c->word->light[c->step];
    if (!c->word->last[c->step]) { c->step++; return all; }
    next_word(c);
    if (c->word != c->words) return all;
    /* word 0 after another: the next change is five times as large */
    next_word(c);
    all += 5u * (colour ? c->word->colour[c->step] : c->word->light[c->step]);
    if (c->word->last[c->step]) next_word(c); else c->step++;
    return all;
}

static int picture(Nexus_V1_PlayFilm *f, const uint8_t *p, size_t size)
{
    uint8_t head[128];
    uint32_t above[PAIRS];
    const uint8_t *same;
    Codes c;
    int n, i, x, y, key;
    if (size < 16u) return 1;                    /* nothing new */
    n = (p[0] >> 5 | p[0] << 3) & 0x7f;
    if (n < 13 || (size_t)n + 1u > size) return 0;
    memset(head, 0, sizeof head);
    for (i = 1; i < n; i++) head[i] = p[i] ^ p[i + 1];
    /* the only kind on the disc: 16 bits, changes across, blocks of 4 by 4 */
    if (head[1] != 2 || head[2] != 0 || head[3] != 1 || (head[4] | head[5] << 8) != H || (head[6] | head[7] << 8) != W)
        return 0;
    key = (head[12] & 0x10) != 0;
    same = p + n;
    c.at = key ? same : same + UNCHANGED_ROW * (H / 4);
    c.end = p + size; c.words = f->word; c.over = 0;
    if (c.at > c.end) return 0;
    next_word(&c);
    memset(above, 0, sizeof above);
    for (y = 0; y < H; y++) {
        uint32_t *to = f->pair + y * PAIRS, across = 0;
        for (x = 0; x < W / 4; x++) {
            uint32_t *up = above + x * 2;
            if (!key && same[x >> 3] >> (x & 7) & 1) {
                up[0] = to[x * 2];
                across = to[x * 2 + 1] - up[1];
                up[1] = to[x * 2 + 1];
                continue;
            }
            for (i = 0; i < 2; i++) {
                if (!i && !(y & 3)) across += change(&c, 1);
                across += change(&c, 0);
                up[i] += across;
                to[x * 2 + i] = up[i];
            }
        }
        if ((y & 3) == 3) same += UNCHANGED_ROW;
    }
    for (i = 0; i < PAIRS * H; i++) {
        f->picture[i * 2] = (uint16_t)(f->pair[i] & 0x7fffu);
        f->picture[i * 2 + 1] = (uint16_t)(f->pair[i] >> 16 & 0x7fffu);
    }
    return c.over <= 2;                          /* the word after the last is asked for too */
}

/* ---- sound: one channel, blocks of 512 bytes ---- */

static void hear(Nexus_V1_PlayFilm *f, int32_t v)
{
    if (f->heard_count == HEARD) return;
    f->heard[(f->heard_from + f->heard_count++) & (HEARD - 1)] = (int16_t)v;
}

static void block(Nexus_V1_PlayFilm *f)
{
    static const int16_t steps[89] = {
        7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88,
        97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658,
        724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660,
        4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818,
        18500, 20350, 22385, 24623, 27086, 29794, 32767 };
    static const int8_t moves[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
    int32_t v = (int16_t)(f->block[0] | f->block[1] << 8);
    int step = f->block[2], i;
    if (step > 88) step = 88;
    hear(f, v);
    for (i = 8; i < BLOCK * 2; i++) {
        int code = i & 1 ? f->block[i >> 1] & 15 : f->block[i >> 1] >> 4, d = ((code & 7) * 2 + 1) * steps[step] >> 3;
        v += code & 8 ? -d : d;
        v = v > 32767 ? 32767 : v < -32768 ? -32768 : v;
        step += moves[code & 7];
        step = step < 0 ? 0 : step > 88 ? 88 : step;
        hear(f, v);
    }
}

static void sound(Nexus_V1_PlayFilm *f, const uint8_t *p, size_t size)
{
    while (size) {
        size_t n = BLOCK - f->block_size;
        if (n > size) n = size;
        memcpy(f->block + f->block_size, p, n);
        f->block_size += n; p += n; size -= n;
        if (f->block_size == BLOCK) { block(f); f->block_size = 0; }
    }
}

/* ---- the file ---- */

static int tag(const uint8_t *p, const char *name) { return !memcmp(p, name, 4); }

Nexus_V1_PlayFilm *nexus_v1_play_film_open(const uint8_t *program, size_t program_size,
                                           Nexus_V1_PlayFilmRead read, void *user)
{
    Nexus_V1_PlayFilm *f;
    uint8_t p[12];
    if (!read || read(user, 0, p, 12) != 12 || !tag(p, "RIFF") || !tag(p + 8, "AVI ")) return NULL;
    f = calloc(1, sizeof *f);
    if (!f) return NULL;
    f->read = read; f->user = user;
    f->at = 12; f->end = le32(p + 4) > 0x7ffffff0u ? 0x7ffffff0u : le32(p + 4) + 8u;
    if (words_load(f, program, program_size)) return f;
    free(f);
    return NULL;
}

void nexus_v1_play_film_close(Nexus_V1_PlayFilm *f) { free(f); }

int nexus_v1_play_film_next(Nexus_V1_PlayFilm *f)
{
    uint8_t p[12];
    if (!f) return 0;
    while (f->at + 8u <= f->end && f->read(f->user, f->at, p, 8) == 8) {
        uint32_t size = le32(p + 4), at = f->at + 8u;
        if (tag(p, "LIST")) {                        /* the pictures lie in "movi", in parts called "rec " */
            if (f->read(f->user, at, p, 4) != 4) return 0;
            if (tag(p, "movi") || tag(p, "rec ")) { f->at = at + 4u; continue; }
        }
        if (size > f->end - at) return 0;
        f->at = at + size + (size & 1u);
        if (tag(p, "00dc") || tag(p, "00db") || tag(p, "01wb")) {
            if (size > CHUNK_MAX || f->read(f->user, at, f->chunk, size) != size) return 0;
            if (p[0] == '0' && p[1] == '0') return picture(f, f->chunk, size);
            sound(f, f->chunk, size);
        }
    }
    return 0;
}

const uint16_t *nexus_v1_play_film_picture(const Nexus_V1_PlayFilm *f) { return f->picture; }

size_t nexus_v1_play_film_sound(Nexus_V1_PlayFilm *f, int16_t *to, size_t count)
{
    size_t i;
    for (i = 0; i < count && f->heard_count; i++, f->heard_count--) {
        to[i] = f->heard[f->heard_from];
        f->heard_from = (f->heard_from + 1u) & (HEARD - 1);
    }
    return i;
}
