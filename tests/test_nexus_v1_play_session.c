/* The native Nexus rules from the title to the first level.
 *
 * Without the game disc only the refusal of other media is checked. With
 * FIRESTAFF_NEXUS_PLAY_DATA (a CUE sheet, image, ZIP or folder) the title
 * must lead to the first level, where walking changes the picture. */

#include "nexus_v1_play_session.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Run {
    long frame;
    int title_seen, level_seen, walked, turned;
    uint32_t before;
    long level_at;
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
    if (s->title) {
        r->title_seen = 1;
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

int main(void)
{
    Nexus_V1_PlayHost host;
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
    if (!data || !data[0]) { puts("no game disc: only the refusal was checked"); return 0; }
    memset(&run, 0, sizeof run);
    host.user = &run; host.interval = play;
    if (nexus_v1_play_session(data, &host) != NEXUS_V1_PLAY_LEFT_GAME) { fprintf(stderr, "did not start\n"); return 1; }
    printf("title %d level %d walked %d turned %d after %ld intervals\n",
           run.title_seen, run.level_seen, run.walked, run.turned, run.frame);
    return !(run.title_seen && run.level_seen && run.walked && run.turned);
}
