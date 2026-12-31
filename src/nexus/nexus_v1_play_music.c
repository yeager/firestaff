/* The sound tracks of the disc. */

#include "nexus_v1_play_music.h"

#include "firestaff_zip_extract.h"
#include "nexus_v1_iso_reader.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { TRACKS = 100, SECTOR = 2352, PAIR = 4, AGAIN = 15, FADE = 44100, CUE_MAX = 65536 };

typedef struct Track { int file; long from, to; } Track;   /* bytes; to 0: the end */

struct Nexus_V1_PlayMusic {
    char base[512];                /* the folder, or the ZIP */
    int zip;
    char file[TRACKS][256];
    int files;
    Track track[TRACKS];
    FILE *in;
    uint8_t *held;                 /* a file out of a ZIP */
    size_t held_size;
    int held_file;
    long at, from, to;
    int playing, paused, again, fade;
    int left, right;               /* 256 is full */
};

static int ends_with(const char *path, const char *end)
{
    size_t n = strlen(path), k = strlen(end), i;
    if (n < k) return 0;
    for (i = 0; i < k; i++) if (tolower((unsigned char)path[n - k + i]) != end[i]) return 0;
    return 1;
}

static const char *word(const char *p, const char *name)
{
    while (isspace((unsigned char)*p)) p++;
    for (; *name; p++, name++) if (toupper((unsigned char)*p) != *name) return NULL;
    if (!isspace((unsigned char)*p)) return NULL;
    while (isspace((unsigned char)*p)) p++;
    return p;
}

static void read_cue(Nexus_V1_PlayMusic *m, char *text)
{
    char *line, *next;
    int file = -1, track = 0, sound = 0, last = 0;
    for (line = text; line && *line; line = next) {
        const char *p;
        int n, a, b, c;
        next = strchr(line, '\n');
        if (next) *next++ = 0;
        if ((p = word(line, "FILE")) != NULL) {
            const char *end;
            char quote = *p == '"' ? '"' : ' ';
            if (quote == '"') p++;
            end = strchr(p, quote);
            file = -1; last = 0;
            if (!end || end == p || end - p >= (long)sizeof m->file[0] || m->files == TRACKS) continue;
            /* only names beside the sheet */
            if (memchr(p, '/', (size_t)(end - p)) || memchr(p, '\\', (size_t)(end - p))) continue;
            file = m->files++;
            memcpy(m->file[file], p, (size_t)(end - p));
        } else if ((p = word(line, "TRACK")) != NULL) {
            n = atoi(p);
            while (isdigit((unsigned char)*p)) p++;
            track = n > 0 && n < TRACKS ? n : 0;
            sound = word(p, "AUDIO") != NULL || (strstr(p, "AUDIO") != NULL);
        } else if ((p = word(line, "INDEX")) != NULL && track && file >= 0 &&
                   sscanf(p, "%d %d:%d:%d", &n, &a, &b, &c) == 4 && n >= 0 && n < 2 &&
                   a >= 0 && a < 100 && b >= 0 && b < 60 && c >= 0 && c < 75) {
            long at = ((a * 60L + b) * 75L + c) * SECTOR;
            /* the track before in the same file ends here */
            if (last && last != track && !m->track[last].to) m->track[last].to = at;
            if (n == 1) {
                if (sound) { m->track[track].file = file; m->track[track].from = at; m->track[track].to = 0; }
                else m->track[track].file = -1;
                last = track;
            }
        }
    }
}

Nexus_V1_PlayMusic *nexus_v1_play_music_open(const char *path)
{
    Nexus_V1_PlayMusic *m;
    char cue[512], *text = NULL;
    int i, any = 0;
    if (!path || !*path || strlen(path) >= sizeof cue) return NULL;
    m = calloc(1, sizeof *m);
    if (!m) return NULL;
    for (i = 0; i < TRACKS; i++) m->track[i].file = -1;
    m->held_file = -1;
    snprintf(cue, sizeof cue, "%s", path);
    m->zip = ends_with(path, ".zip");
    if (m->zip) {
        uint8_t *data = NULL;
        size_t size = 0;
        if (!firestaff_zip_extract_by_suffix(path, ".cue", &data, &size) && size < CUE_MAX &&
            (text = malloc(size + 1u)) != NULL) { memcpy(text, data, size); text[size] = 0; }
        free(data);
        snprintf(m->base, sizeof m->base, "%s", path);
    } else {
        FILE *f;
        char *slash = NULL, *p;
        if (!ends_with(path, ".cue") && nexus_iso_find_cue_for_data_track(path, cue, (int)sizeof cue) != 0) cue[0] = 0;
        f = cue[0] ? fopen(cue, "rb") : NULL;
        if (f) {
            if ((text = malloc(CUE_MAX)) != NULL) text[fread(text, 1, CUE_MAX - 1u, f)] = 0;
            fclose(f);
        }
        snprintf(m->base, sizeof m->base, "%s", cue);
        for (p = m->base; *p; p++) if (*p == '/' || *p == '\\') slash = p;
        if (slash) slash[1] = 0; else m->base[0] = 0;
    }
    if (text) read_cue(m, text);
    free(text);
    for (i = 0; i < TRACKS; i++) any |= m->track[i].file >= 0;
    if (any) return m;
    nexus_v1_play_music_close(m);
    return NULL;
}

void nexus_v1_play_music_close(Nexus_V1_PlayMusic *m)
{
    if (!m) return;
    if (m->in) fclose(m->in);
    free(m->held);
    free(m);
}

int nexus_v1_play_music_has(const Nexus_V1_PlayMusic *m, int track)
{ return m && track > 0 && track < TRACKS && m->track[track].file >= 0; }

int nexus_v1_play_music_start(Nexus_V1_PlayMusic *m, int track, int left, int right, int again)
{
    const Track *t;
    long size;
    if (!m) return 0;
    m->playing = 0;
    if (!nexus_v1_play_music_has(m, track)) return 0;
    t = &m->track[track];
    if (m->in) { fclose(m->in); m->in = NULL; }
    if (m->zip) {
        if (m->held_file != t->file) {
            free(m->held);
            m->held = NULL; m->held_size = 0; m->held_file = -1;
            if (firestaff_zip_extract_by_name(m->base, m->file[t->file], &m->held, &m->held_size)) return 0;
            m->held_file = t->file;
        }
        size = (long)m->held_size;
    } else {
        char path[800];
        snprintf(path, sizeof path, "%s%s", m->base, m->file[t->file]);
        m->in = fopen(path, "rb");
        if (!m->in || fseek(m->in, 0, SEEK_END) || (size = ftell(m->in)) < 0) return 0;
    }
    m->from = m->at = t->from;
    m->to = t->to && t->to < size ? t->to : size;
    if (m->from >= m->to) return 0;
    if (m->in && fseek(m->in, m->from, SEEK_SET)) return 0;
    m->left = left > 0 ? 256 >> (7 - (left & 7)) : 0;
    m->right = right > 0 ? 256 >> (7 - (right & 7)) : 0;
    m->again = again ? AGAIN : 0;
    m->fade = 0; m->paused = 0;
    m->playing = 1;
    return 1;
}

void nexus_v1_play_music_stop(Nexus_V1_PlayMusic *m, int fade)
{
    if (!m) return;
    if (fade && m->playing && !m->paused) { if (!m->fade) m->fade = FADE; }
    else m->playing = 0;
}

void nexus_v1_play_music_pause(Nexus_V1_PlayMusic *m, int paused) { if (m) m->paused = paused; }

int nexus_v1_play_music_playing(const Nexus_V1_PlayMusic *m) { return m && m->playing && !m->paused; }

void nexus_v1_play_music_mix(Nexus_V1_PlayMusic *m, int32_t *out, size_t frames, int gain)
{
    uint8_t part[2048];
    while (nexus_v1_play_music_playing(m) && frames) {
        size_t n = sizeof part / PAIR, i;
        if (n > frames) n = frames;
        if ((long)(n * PAIR) > m->to - m->at) n = (size_t)(m->to - m->at) / PAIR;
        if (m->in) n = fread(part, PAIR, n, m->in);
        else if (n) memcpy(part, m->held + m->at, n * PAIR);
        if (!n) {
            if (!m->again || (m->in && fseek(m->in, m->from, SEEK_SET)) || m->at == m->from) { m->playing = 0; return; }
            m->again--;
            m->at = m->from;
            continue;
        }
        for (i = 0; i < n; i++, out += 2) {
            int32_t l = (int16_t)(part[i * 4u] | part[i * 4u + 1u] << 8), r = (int16_t)(part[i * 4u + 2u] | part[i * 4u + 3u] << 8);
            int g = gain;
            if (m->fade) { g = (int)((int64_t)gain * m->fade / FADE); if (!--m->fade) { m->playing = 0; return; } }
            out[0] += (l * m->left >> 8) * g >> 8;
            out[1] += (r * m->right >> 8) * g >> 8;
        }
        m->at += (long)(n * PAIR);
        frames -= n;
    }
}
