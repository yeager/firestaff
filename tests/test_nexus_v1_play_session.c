/* The native Nexus rules from the title to the first level.
 *
 * Without the game disc only the refusal of other media is checked. With
 * FIRESTAFF_NEXUS_PLAY_DATA (a CUE sheet, image, ZIP or folder) the title
 * must lead to the first level, where walking changes the picture and is
 * heard. FIRESTAFF_NEXUS_PLAY_SOUND names a file for the raw sound (16 bits,
 * two channels, 44100 Hz). The music reader is checked on a made-up disc.
 * A game with one champion is then kept, and a second start goes on with it;
 * a damaged file must leave the player in the title's list. */

#include "nexus_v1_play_music.h"
#include "nexus_v1_play_session.h"
#include "nexus_v1_saturn_bkr.h"
#include "../src/nexus/nexus_v1_play_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Run {
    long frame;
    int film_seen, title_seen, level_seen, walked, turned;
    uint32_t before;
    long level_at;
    long heard;                    /* intervals that were not silent */
    long heard_level;
    FILE *raw;
} Run;

static uint32_t sum(const Nexus_V1_PlayVideo *v)
{
    uint32_t h = 2166136261u;
    int i;
    for (i = 0; i < v->width * v->height; i++) h = (h ^ v->rgb[i]) * 16777619u;
    return h;
}

static int never(void *user, const Nexus_V1_PlayVideo *v, const Nexus_V1_PlayState *s, Nexus_V1_PlayInput *in)
{
    (void)v; (void)s; (void)in;
    ++*(int *)user;
    return 1;
}

static int play(void *user, const Nexus_V1_PlayVideo *v, const Nexus_V1_PlayState *s, Nexus_V1_PlayInput *in)
{
    Run *r = user;
    long at = ++r->frame;
    if (at > 6000) return 1;
    if (s->film) r->film_seen = 1;
    if (s->title) {
        r->title_seen |= !s->film;
        if (at > 350 && at % 100 < 6) in->held = NEXUS_V1_PLAY_START;
        return 0;
    }
    if (s->level != 1) return 0;
    if (!r->level_at) r->level_at = at;
    r->level_seen = 1;
    at -= r->level_at;
    if (at == 600) r->before = sum(v);
    if (at > 600 && at < 700) in->held = NEXUS_V1_PLAY_UP;
    if (at == 760) { r->walked = sum(v) != r->before; r->before = sum(v); }
    if (at == 761) in->quarter = 1;
    if (at == 900) { r->turned = sum(v) != r->before; return 1; }
    return 0;
}

static void hear(void *user, const int16_t *pairs, int count)
{
    Run *r = user;
    int i, any = 0;
    for (i = 0; i < count * 2; i++) any |= pairs[i] > 64 || pairs[i] < -64;
    r->heard += any;
    if (r->level_at) r->heard_level += any;
    if (r->raw) fwrite(pairs, 4, (size_t)count, r->raw);
}

/* One file with two sound tracks of a constant 1000 and 2000, a sector each
 * after an empty one. */
static int music(void)
{
    const char *cue = "nexus_play_music_test.cue", *bin = "nexus_play_music_test.bin";
    Nexus_V1_PlayMusic *m;
    int32_t out[588 * 2 * 3];
    FILE *f = fopen(bin, "wb");
    int i, ok;
    if (!f) return 0;
    for (i = 0; i < 588 * 2 * 3; i++) {
        int v = i / (588 * 2) * 1000;
        fputc(v & 255, f); fputc(v >> 8, f);
    }
    fclose(f);
    f = fopen(cue, "w");
    if (!f) return 0;
    fprintf(f, "FILE \"%s\" BINARY\n  TRACK 02 AUDIO\n    INDEX 00 00:00:00\n    INDEX 01 00:00:01\n"
               "  TRACK 03 AUDIO\n    INDEX 01 00:00:02\n", bin);
    fclose(f);
    m = nexus_v1_play_music_open(cue);
    ok = m && nexus_v1_play_music_has(m, 2) && nexus_v1_play_music_has(m, 3) && !nexus_v1_play_music_has(m, 1) &&
         !nexus_v1_play_music_start(m, 4, 7, 7, 0);
    memset(out, 0, sizeof out);
    ok = ok && nexus_v1_play_music_start(m, 2, 7, 6, 0) && nexus_v1_play_music_playing(m);
    nexus_v1_play_music_mix(m, out, 588 * 3, 256);       /* the left at full, the right 6 dB down, once */
    ok = ok && out[0] == 1000 && out[1] == 500 && out[587 * 2] == 1000 && out[588 * 2] == 0 && !nexus_v1_play_music_playing(m);
    memset(out, 0, sizeof out);
    ok = ok && nexus_v1_play_music_start(m, 3, 7, 7, 1);
    nexus_v1_play_music_mix(m, out, 588 * 3, 256);       /* over and over */
    ok = ok && out[0] == 2000 && out[588 * 2] == 2000 && out[588 * 6 - 1] == 2000 && nexus_v1_play_music_playing(m);
    nexus_v1_play_music_pause(m, 1);
    ok = ok && !nexus_v1_play_music_playing(m);
    nexus_v1_play_music_close(m);
    remove(cue); remove(bin);
    return ok;
}

enum { KEEP_LEVEL = 1, KEEP_X = 20, KEEP_Y = 14 };
static const char *const keep_file = "nexus_play_keep_test/memory-DMNEXUS__01.bin";

static void hold(Nexus_V1_PlayInput *in, long at, long from, long frames, uint16_t buttons)
{
    if (at >= from && at < from + frames) in->held |= buttons;
}

static void pick(Nexus_V1_PlayInput *in, long at, long from, int x, int y)
{
    if (at == from) { in->pick = 1; in->x = x; in->y = y; }
}

typedef struct Kept { long frame, level_at; int x, y, level, champions, health, games; } Kept;

static void see(Kept *k, const Nexus_V1_PlayState *s)
{
    u32 place = r32(0x06064564u);
    k->x = r16s(place); k->y = r16s(place + 2u); k->health = r32s(0x0607fba0u);
    k->level = s->level; k->champions = s->champions; k->games = s->games;
}

/* New Game, to the first mirror, take the champion, keep the game. */
static int keep(void *user, const Nexus_V1_PlayVideo *v, const Nexus_V1_PlayState *s, Nexus_V1_PlayInput *in)
{
    Kept *k = user;
    long at = ++k->frame;
    (void)v;
    if (!k->level_at) {
        if (s->title || s->level != 1) { if (at > 350 && at % 100 < 6) in->held = NEXUS_V1_PLAY_START; return at > 6000; }
        k->level_at = at;
    }
    at -= k->level_at;
    if (at == 600) {                                 /* beside the mirror, as if a stair led there */
        w32(0x06079300u, 18u << 24 | 14u << 16 | 0x4000u); w32(0x060792fcu, 0x003c0d01u);
        w32(0x060792f8u, 0); w32(0x060792f4u, 0x401u);
    }
    hold(in, at, 1001, 149, NEXUS_V1_PLAY_UP); hold(in, at, 1201, 5, NEXUS_V1_PLAY_Z);
    hold(in, at, 1241, 5, NEXUS_V1_PLAY_Y); hold(in, at, 1281, 5, NEXUS_V1_PLAY_C); hold(in, at, 1401, 5, NEXUS_V1_PLAY_A);
    hold(in, at, 1920, 6, NEXUS_V1_PLAY_B);
    pick(in, at, 2000, 298, 200); pick(in, at, 2060, 268, 185); pick(in, at, 2130, 268, 185);
    pick(in, at, 2200, 80, 60);
    if (at == 2300) see(k, s);
    return at > 2300;
}

/* Continue on the title, and the only kept game. */
static int go_on(void *user, const Nexus_V1_PlayVideo *v, const Nexus_V1_PlayState *s, Nexus_V1_PlayInput *in)
{
    Kept *k = user;
    long at = ++k->frame;
    (void)v;
    hold(in, at, 400, 6, NEXUS_V1_PLAY_START); hold(in, at, 500, 6, NEXUS_V1_PLAY_START);
    hold(in, at, 600, 6, NEXUS_V1_PLAY_START); hold(in, at, 760, 6, NEXUS_V1_PLAY_DOWN);
    hold(in, at, 800, 6, NEXUS_V1_PLAY_START);
    pick(in, at, 1010, 80, 60);
    if (at == 1500) see(k, s);
    return at > 1500;
}

/* Puts the kept game into a backup memory image of 32 KB, with 0xFF between
 * the bytes when spread, and checks that the image gives it back. */
static const char image_file[] = "nexus_play_keep_test/memory.bkr";

static int image_of(const unsigned char *game, int spread)
{
    enum { BLOCK = 64, SIZE = 32768, GAME = 20480 };
    static unsigned char image[SIZE], stream[SIZE], back[GAME];
    static const unsigned char head[34] = {0x80, 0, 0, 0, 'D', 'M', 'N', 'E', 'X', 'U', 'S', '_', '_', '0', '1', 0,
        'B', '0', '1', ' ', ' ', '0', ':', '0', '0', 'N', 0, 0, 0, 1, 0, 0, GAME >> 8, 0};
    Nexus_V1_SaturnBkrNexusFileReceipt found;
    FILE *f;
    int i, blocks = 0, length;
    memset(image, 0, sizeof image); memset(stream, 0, sizeof stream);
    for (i = 0; i < 4; i++) memcpy(image + i * 16, "BackUpRam Format", 16);
    /* the first block holds 30 bytes after its head, every other one 60 */
    while (30 + blocks * 60 < 2 * (blocks + 1) + GAME) blocks++;
    for (i = 0; i < blocks; i++) stream[i * 2 + 1] = (unsigned char)(3 + i), stream[i * 2] = (unsigned char)((3 + i) >> 8);
    length = 2 * (blocks + 1);
    memcpy(stream + length, game, GAME);
    length += GAME;
    memcpy(image + 2 * BLOCK, head, sizeof head);
    memcpy(image + 2 * BLOCK + 34, stream, 30);
    for (i = 0; i < blocks; i++) memcpy(image + (3 + i) * BLOCK + 4, stream + 30 + i * 60, 60);
    f = fopen(image_file, "wb");
    if (!f) return 0;
    for (i = 0; i < SIZE; i++) { if (spread) fputc(0xff, f); fputc(image[i], f); }
    return !fclose(f) && nexus_v1_saturn_bkr_read_nexus_slot(image_file, 1, back, sizeof back, &found) &&
           !memcmp(back, game, GAME) && !nexus_v1_saturn_bkr_read_nexus_slot(image_file, 2, back, sizeof back, &found);
}

static int kept_games(const char *data)
{
    static unsigned char game[20480];
    Kept d = {0};
    Nexus_V1_PlayHost host = {0};
    Kept a = {0}, b = {0}, c = {0};
    FILE *f;
    int byte;
    remove(keep_file);
    host.save_folder = "nexus_play_keep_test";
    host.user = &a; host.interval = keep;
    if (nexus_v1_play_session(data, &host) != NEXUS_V1_PLAY_LEFT_GAME) return 0;
    host.user = &b; host.interval = go_on;
    if (nexus_v1_play_session(data, &host) != NEXUS_V1_PLAY_LEFT_GAME) return 0;
    /* the same game from a whole backup memory image */
    f = fopen(keep_file, "rb");
    if (!f || fread(game, 1, sizeof game, f) != sizeof game) { if (f) fclose(f); return 0; }
    fclose(f); remove(keep_file);
    if (!image_of(game, 0) || !image_of(game, 1)) { fprintf(stderr, "a backup memory image was not read\n"); return 0; }
    host.user = &d;
    if (nexus_v1_play_session(data, &host) != NEXUS_V1_PLAY_LEFT_GAME) return 0;
    remove(image_file);
    if (d.level != a.level || d.x != a.x || d.y != a.y || d.health != a.health) {
        fprintf(stderr, "the game in a backup memory image did not come back\n");
        return 0;
    }
    f = fopen(keep_file, "wb");
    if (!f) return 0;
    fwrite(game, 1, sizeof game, f); fclose(f);
    f = fopen(keep_file, "r+b");
    if (!f) { fprintf(stderr, "nothing was kept\n"); return 0; }
    fseek(f, 0, SEEK_END);
    if (ftell(f) != 20480 || fseek(f, 200, SEEK_SET)) { fclose(f); return 0; }
    byte = fgetc(f);
    fseek(f, 200, SEEK_SET); fputc(byte ^ 1, f); fclose(f);
    host.user = &c;
    if (nexus_v1_play_session(data, &host) != NEXUS_V1_PLAY_LEFT_GAME) return 0;
    remove(keep_file); remove("nexus_play_keep_test");
    printf("kept on level %d at %d,%d with %d champion and %d health; again %d at %d,%d with %d and %d; damaged: level %d, list %d\n",
           a.level, a.x, a.y, a.champions, a.health, b.level, b.x, b.y, b.champions, b.health, c.level, c.games);
    return a.level == KEEP_LEVEL && a.x == KEEP_X && a.y == KEEP_Y && a.champions == 1 && b.level == a.level &&
           b.x == a.x && b.y == a.y && b.champions == 1 && b.health == a.health && c.level == 0 && c.games;
}

int main(void)
{
    Nexus_V1_PlayHost host = {0};
    Run run;
    int calls = 0;
    const char *data = getenv("FIRESTAFF_NEXUS_PLAY_DATA");
    host.user = &calls; host.interval = never;
    if (nexus_v1_play_session(".", &host) != NEXUS_V1_PLAY_NO_MEDIA || calls ||
        nexus_v1_play_session("no such disc.cue", &host) != NEXUS_V1_PLAY_NO_MEDIA || calls ||
        nexus_v1_play_session(NULL, &host) != NEXUS_V1_PLAY_NO_MEDIA || nexus_v1_play_session_media("")) {
        fprintf(stderr, "other media was taken for the game\n");
        return 1;
    }
    if (!music()) { fprintf(stderr, "the sound tracks were not read as made\n"); return 1; }
    if (!data || !data[0]) { puts("no game disc: only the refusal was checked"); return 0; }
    memset(&run, 0, sizeof run);
    host.user = &run; host.interval = play;
    host.sound = hear; host.effect_volume = host.music_volume = 128;
    if (getenv("FIRESTAFF_NEXUS_PLAY_SOUND")) run.raw = fopen(getenv("FIRESTAFF_NEXUS_PLAY_SOUND"), "wb");
    if (nexus_v1_play_session(data, &host) != NEXUS_V1_PLAY_LEFT_GAME) { fprintf(stderr, "did not start\n"); return 1; }
    if (run.raw) fclose(run.raw);
    printf("film %d title %d level %d walked %d turned %d after %ld intervals, heard in %ld and %ld on the level\n",
           run.film_seen, run.title_seen, run.level_seen, run.walked, run.turned, run.frame, run.heard, run.heard_level);
    if (!kept_games(data)) { fprintf(stderr, "a kept game did not come back\n"); return 1; }
    return !(run.heard_level && run.film_seen && run.title_seen && run.level_seen && run.walked && run.turned);
}
