/* The native Nexus rules from the title to the first level.
 *
 * Without the game disc only the refusal of other media is checked. With
 * FIRESTAFF_NEXUS_PLAY_DATA (a CUE sheet, image, ZIP or folder) the title
 * must lead to the first level, where walking changes the picture and is
 * heard. FIRESTAFF_NEXUS_PLAY_SOUND names a file for the raw sound (16 bits,
 * two channels, 44100 Hz). The music reader is checked on a made-up disc. */

#include "nexus_v1_play_music.h"
#include "nexus_v1_play_session.h"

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
    return !(run.heard_level && run.film_seen && run.title_seen && run.level_seen && run.walked && run.turned);
}
