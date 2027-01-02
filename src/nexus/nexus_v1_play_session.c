/* The surroundings of the native Dungeon Master Nexus rules: the disc, the
 * display interval and the control pad. */

#include "nexus_v1_play_session.h"

#include "asset_find_by_hash.h"
#include "fs_portable_compat.h"
#include "nexus_v1_engine.h"
#include "nexus_v1_iso_reader.h"
#include "nexus_v1_play_film.h"
#include "nexus_v1_play_internal.h"
#include "nexus_v1_play_platform.h"
#include "nexus_v1_play_music.h"
#include "nexus_v1_play_sound.h"
#include "nexus_v1_saturn_bkr.h"

#include <ctype.h>
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

enum { PROGRAM = 0x06010000, PROGRAM_SIZE = 555144, STACK = 0x060ffc00, PACKET = 0x06000c00,
       MAX_FILES = 256, TITLE = 0x06079e10, SCREEN = 0x060798dc, OPEN = 0x0607985c };
/* DM.BIN, the same in the Japanese and the English edition. */
#define PROGRAM_MD5 "e88d60859f65f08fa622e1992b02280f"

typedef struct Session {
    Nexus_V1_PlayMemory memory;
    Nexus_V1_PlayVideo video;
    Nexus_ISOReader disc;
    char folder[768];              /* a folder of extracted files instead */
    char names[MAX_FILES][16];     /* files the rules asked for; handle - 1 */
    FILE *open;                    /* the last one read from a folder */
    uint32_t open_file;
    int files;
    const Nexus_V1_PlayHost *host;
    Nexus_V1_PlaySound *sound;     /* only with a host that listens */
    Nexus_V1_PlayMusic *music;
    Nexus_V1_PlayFilm *film;
    int16_t film_now;
    int film_half;
    jmp_buf leave;
} Session;

static Session *g_session;

/* ---- disc ---- */

static FILE *folder_open(const char *folder, const char *name)
{
    char path[800], other[16];
    FILE *f;
    size_t i;
    if (snprintf(path, sizeof path, "%s/%s", folder, name) >= (int)sizeof path) return NULL;
    f = fopen(path, "rb");
    if (f || strlen(name) >= sizeof other) return f;
    for (i = 0; i <= strlen(name); i++) other[i] = (char)tolower((unsigned char)name[i]);
    if (snprintf(path, sizeof path, "%s/%s", folder, other) >= (int)sizeof path) return NULL;
    return fopen(path, "rb");
}

static FILE *session_folder_file(Session *s, uint32_t file)
{
    if (s->open_file != file) {
        if (s->open) fclose(s->open);
        s->open = folder_open(s->folder, s->names[file - 1u]);
        s->open_file = s->open ? file : 0;
    }
    return s->open;
}

uint32_t nx_platform_file_open(const char *name)
{
    Session *s = g_session;
    int i;
    if (strlen(name) >= sizeof s->names[0]) return 0;
    for (i = 0; i < s->files; i++) if (!strcmp(s->names[i], name)) return (uint32_t)i + 1u;
    if (s->files == MAX_FILES) return 0;
    if (s->folder[0]) {
        FILE *f = folder_open(s->folder, name);
        if (!f) return 0;
        fclose(f);
    } else if (!nexus_iso_find(&s->disc, name)) return 0;
    snprintf(s->names[s->files], sizeof s->names[0], "%s", name);
    return (uint32_t)++s->files;
}

uint32_t nx_platform_file_size(uint32_t file)
{
    Session *s = g_session;
    const Nexus_ISOFile *f;
    if (!file || file > (uint32_t)s->files) return 0;
    if (s->folder[0]) {
        FILE *in = session_folder_file(s, file);
        long size;
        if (!in || fseek(in, 0, SEEK_END) || (size = ftell(in)) < 0) return 0;
        return (uint32_t)size;
    }
    f = nexus_iso_find(&s->disc, s->names[file - 1u]);
    return f ? f->size : 0;
}

int nx_platform_file_read(uint32_t file, uint32_t offset, uint32_t to, uint32_t size)
{
    Session *s = g_session;
    uint32_t all = nx_platform_file_size(file), done, i;
    uint8_t part[2048];
    if (offset >= all) return 0;
    if (size > all - offset) size = all - offset;
    for (done = 0; done < size; ) {
        int n = size - done > sizeof part ? (int)sizeof part : (int)(size - done);
        if (s->folder[0]) {
            FILE *in = session_folder_file(s, file);
            if (!in || fseek(in, (long)(offset + done), SEEK_SET)) return 0;
            n = (int)fread(part, 1, (size_t)n, in);
        } else {
            n = nexus_iso_read_file_chunk(&s->disc, nexus_iso_find(&s->disc, s->names[file - 1u]),
                                          (int)(offset + done), part, n);
        }
        if (n <= 0) return 0;
        for (i = 0; i < (uint32_t)n; i++) nx_w8(to + done + i, part[i]);
        done += (uint32_t)n;
    }
    return 1;
}

static int session_program(void)
{
    uint32_t file = nx_platform_file_open("DM.BIN");
    if (nx_platform_file_size(file) != PROGRAM_SIZE) return 0;
    if (!nx_platform_file_read(file, 0, PROGRAM, PROGRAM_SIZE)) return 0;
    return asset_memory_matches_md5(nx_p(PROGRAM), PROGRAM_SIZE, PROGRAM_MD5);
}

/* The game starts from the beginning. */
static void session_program_again(Session *s)
{
    nexus_v1_play_sound_stop(s->sound, -1);
    nexus_v1_play_music_stop(s->music, 0);
    memset(&s->memory, 0, sizeof s->memory);
    s->memory.stack = STACK;
    if (!session_program()) longjmp(s->leave, 1);
}

static int session_open(Session *s, const char *path)
{
    struct stat st;
    if (!path || !path[0] || stat(path, &st)) return 0;
    if (S_ISDIR(st.st_mode)) {
        if (snprintf(s->folder, sizeof s->folder, "%s", path) >= (int)sizeof s->folder) return 0;
    } else if (nexus_v1_open_disc_reader(&s->disc, path) < 0) return 0;
    return session_program();
}

static void session_free(Session *s)
{
    if (s->open) fclose(s->open);
    nexus_v1_play_film_close(s->film);
    nexus_v1_play_sound_free(s->sound);
    nexus_v1_play_music_close(s->music);
    nexus_iso_close(&s->disc);
    free(s);
    g_session = NULL;
    g_nx = NULL;
}

/* NULL when the path is not the game. */
static Session *session_new(const char *path)
{
    Session *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    g_session = s;
    g_nx = &s->memory;
    s->memory.stack = STACK;
    if (session_open(s, path)) return s;
    session_free(s);
    return NULL;
}

/* ---- kept games ---- */

int nx_platform_keep_there(void)
{
    const Nexus_V1_PlayHost *h = g_session->host;
    return h && h->save_folder && h->save_folder[0];
}

static int keep_path(char *out, size_t room, uint32_t store, uint32_t number, const char *end)
{
    if (!nx_platform_keep_there() || number > (store ? 3u : 0u)) return 0;
    return snprintf(out, room, "%s/%s-DMNEXUS__%02u.bin%s", g_session->host->save_folder,
                    store ? "cartridge" : "memory", (unsigned)number + 1u, end) < (int)room;
}

/* A place without a file of its own is read from a whole backup memory image,
 * memory.bkr or cartridge.bkr in the same folder. The image is never written. */
static int keep_from_image(uint32_t store, uint32_t number, uint8_t *data, uint32_t size)
{
    Nexus_V1_SaturnBkrNexusFileReceipt found;
    char path[1024];
    int n = snprintf(path, sizeof path, "%s/%s.bkr", g_session->host->save_folder, store ? "cartridge" : "memory");
    return n > 0 && n < (int)sizeof path &&
           nexus_v1_saturn_bkr_read_nexus_slot(path, number + 1u, data, size, &found) &&
           found.entry.payload_bytes == size;
}

int nx_platform_keep_read(uint32_t store, uint32_t number, uint32_t to, uint32_t size)
{
    char path[1024];
    uint8_t *data;
    uint32_t i;
    FILE *f;
    int done;
    if (!keep_path(path, sizeof path, store, number, "") || !(data = malloc(size))) return 0;
    f = fopen(path, "rb");
    if (f) {
        done = fread(data, 1, size, f) == size && fgetc(f) == EOF;
        fclose(f);
    } else done = keep_from_image(store, number, data, size);
    for (i = 0; done && i < size; i++) nx_w8(to + i, data[i]);
    free(data);
    return done;
}

int nx_platform_keep_write(uint32_t store, uint32_t number, uint32_t from, uint32_t size)
{
    char path[1024], other[1024];
    uint8_t *data;
    uint32_t i;
    FILE *f;
    int done;
    if (!keep_path(path, sizeof path, store, number, "") || !keep_path(other, sizeof other, store, number, ".new")) return 0;
    if (!FSP_CreateDirectoryRecursive(g_session->host->save_folder) || !(data = malloc(size))) return 0;
    for (i = 0; i < size; i++) data[i] = nx_ru8(from + i);
    f = fopen(other, "wb");
    done = f && fwrite(data, 1, size, f) == size && !fflush(f);
    if (f && fclose(f)) done = 0;
    free(data);
    if (done) done = FSP_ReplaceFile(other, path);
    if (!done && f) remove(other);
    return done;
}

/* ---- display interval ---- */

static void state(Nexus_V1_PlayState *p)
{
    u32 mode = nx_event_mode();
    int i;
    memset(p, 0, sizeof *p);
    p->games = r32(0x06079888u) && (!r32(TITLE) || r32(0x0607987cu) == 1u);
    p->title = r32(TITLE) != 0 && !p->games;
    p->paused = r32(0x06049b54u) != 0 && !p->games;
    p->pointer = nx_pointer_is_on() != 0;
    p->panel = r32(OPEN) != 0;
    p->choosing = r32(SCREEN) == 4u || r32(SCREEN) == 5u;
    p->magic = mode != 0 && mode != 7u && !p->title;
    p->menu = p->title ? nx_title_picks() != 0 : mode == 5u || mode == 6u;
    p->level = r8u(0x06064570u);
    p->champions = r16u(0x06080090u);
    p->leader = r32s(0x0608009cu);
    for (i = 0; i < p->champions && i < 4; i++) p->living |= (r32(0x0607fba0u + (u32)i * 0x13cu) != 0) << i;
    p->ring = mode == 5u;
}

static void sound_interval(Session *s)
{
    enum { FRAMES = NEXUS_V1_PLAY_SOUND_RATE / 60 };
    int32_t effects[FRAMES * 2], all[FRAMES * 2];
    int16_t out[FRAMES * 2];
    int i;
    memset(effects, 0, sizeof effects);
    memset(all, 0, sizeof all);
    nexus_v1_play_sound_mix(s->sound, effects, FRAMES);
    nexus_v1_play_music_mix(s->music, all, FRAMES, s->host->music_volume * 2);
    for (i = 0; i < FRAMES * 2; i++) {
        int32_t v = all[i] + (int32_t)((int64_t)effects[i] * s->host->effect_volume / 128);
        out[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
    }
    s->host->sound(s->host->user, out, FRAMES);
}

void nx_platform_vblank(void)
{
    Session *s = g_session;
    Nexus_V1_PlayInput in;
    Nexus_V1_PlayState now;
    memset(&in, 0, sizeof in);
    nexus_v1_play_video_compose(&s->video);
    state(&now);
    if (s->host->sound) sound_interval(s);
    if (s->host->interval(s->host->user, &s->video, &now, &in)) longjmp(s->leave, 1);
    nx_blank_in();
    if (in.point && nx_pointer_is_on()) {
        nx_pointer_place((u32)in.x, (u32)in.y);
        nx_pointer_clamp(0x060645c8u);
    }
    if (in.pick && now.menu) nx_event_send(NX_EVENT_PICK, (u32)in.x, (u32)in.y);
    if (in.quarter && !nx_event_mode() && nx_events_running() && !now.title)
        nx_event_send(in.quarter < 0 ? 7u : 8u, 1, 0);
    /* a control pad: kind 0, two bytes, buttons down are 0 */
    w16(PACKET, 0x0002u); w16(PACKET + 2u, ~(u32)in.held); w32(PACKET + 4u, 0);
    nx_blank_out(PACKET);
    if (s->memory.vdp1_regs[3] & 3u) {               /* the frame buffers change places */
        s->memory.vdp1_regs[3] = 0;
        nexus_v1_play_video_swap(&s->video);
    }
}

/* ---- sound and music ---- */

static uint8_t *sound_file(const char *name, uint32_t *size)
{
    Session *s = g_session;
    uint32_t file = nx_platform_file_open(name), n = nx_platform_file_size(file), at;
    uint8_t *data = n && n < 0x100000u ? malloc(n) : NULL;
    for (at = 0; data && at < n; ) {
        int k = 0;
        if (s->folder[0]) {
            FILE *in = session_folder_file(s, file);
            if (in && !fseek(in, (long)at, SEEK_SET)) k = (int)fread(data + at, 1, n - at, in);
        } else k = nexus_iso_read_file_chunk(&s->disc, nexus_iso_find(&s->disc, name), (int)at, data + at, (int)(n - at));
        if (k <= 0) { free(data); return NULL; }
        at += (uint32_t)k;
    }
    *size = n;
    return data;
}

/* 0604078C: the sounds of a level */
static void sound_load(Session *s, uint32_t bank)
{
    char name[16];
    uint32_t map_size = 0, size = 0;
    uint8_t *map, *data;
    snprintf(name, sizeof name, "SNDLEV%02u.MAP", (unsigned)(bank % 100u));
    map = sound_file(name, &map_size);
    snprintf(name, sizeof name, "SNDLEV%02u.SAL", (unsigned)(bank % 100u));
    data = sound_file(name, &size);
    nexus_v1_play_sound_load(s->sound, map, map_size, data, size);
    free(map); free(data);
}

/* 06040BBC. Without a listener every request is answered as done. */
uint32_t nx_platform_sound(uint32_t q)
{
    Session *s = g_session;
    uint32_t what = r16u(q), more = r8u(q + 2u);
    int n;
    if (!s->host || !s->host->sound) return r8u(q + 3u) == 0x14u;
    switch (r8u(q + 3u)) {
    case 1:
        if (!s->sound) s->sound = nexus_v1_play_sound_new();
        return s->sound ? 0 : 1;
    case 2: sound_load(s, r8u(q + 1u)); return 0;
    case 3:                                             /* 0604101C */
        n = nexus_v1_play_sound_start(s->sound, what & 0xffu, more, r8u(q + 6u));
        return n < 0 ? 0 : (uint32_t)n;
    case 4: nexus_v1_play_sound_stop(s->sound, -1); return 0;
    case 0x10:                                          /* 06041638 */
        nexus_v1_play_music_start(s->music, (int)(what & 0xffu), (int)(more >> 3 & 7u), (int)(more & 7u), (what & 0x1000u) != 0);
        return 0;
    case 0x11: nexus_v1_play_music_stop(s->music, what != 0); return 0;
    case 0x12: nexus_v1_play_music_pause(s->music, 1); return 0;
    case 0x13: nexus_v1_play_music_pause(s->music, 0); return 0;
    case 0x14:                                          /* 3 plays, 1 stands, 7 no disc */
        return !s->music ? 7u : nexus_v1_play_music_playing(s->music) ? 3u : 1u;
    default: return 0;
    }
}

/* ---- films ---- */

static size_t film_read(void *user, uint32_t offset, uint8_t *to, size_t size)
{
    Session *s = g_session;
    uint32_t file = *(const uint32_t *)user;
    int n;
    if (s->folder[0]) {
        FILE *in = session_folder_file(s, file);
        return in && !fseek(in, (long)offset, SEEK_SET) ? fread(to, 1, size, in) : 0;
    }
    n = nexus_iso_read_file_chunk(&s->disc, nexus_iso_find(&s->disc, s->names[file - 1u]), (int)offset, to, (int)size);
    return n > 0 ? (size_t)n : 0;
}

/* One channel at half the rate: a value between every two. */
static void film_sound(Session *s)
{
    enum { FRAMES = NEXUS_V1_PLAY_SOUND_RATE / 60 };
    int16_t out[FRAMES * 2], next;
    int i;
    for (i = 0; i < FRAMES; i++) {
        int v = s->film_now;
        if ((s->film_half ^= 1) != 0) {
            next = 0;
            nexus_v1_play_film_sound(s->film, &next, 1);
            v = (v + next) / 2;
            s->film_now = next;
        }
        out[i * 2] = out[i * 2 + 1] = (int16_t)(v * s->host->music_volume / 128);
    }
    s->host->sound(s->host->user, out, FRAMES);
}

static void film_picture(Session *s)
{
    enum { TOP = 21, HEIGHT = 224 };                 /* where the original shows it */
    const uint16_t *p = nexus_v1_play_film_picture(s->film);
    uint32_t *to = s->video.rgb + TOP * NEXUS_V1_PLAY_FILM_W;
    int i;
    s->video.width = NEXUS_V1_PLAY_FILM_W; s->video.height = HEIGHT;
    memset(s->video.rgb, 0, sizeof s->video.rgb[0] * NEXUS_V1_PLAY_FILM_W * HEIGHT);
    for (i = 0; i < NEXUS_V1_PLAY_FILM_W * NEXUS_V1_PLAY_FILM_H; i++) {
        uint32_t c = ((uint32_t)p[i] & 0x7c00u) << 9 | (p[i] & 0x3e0u) << 6 | (p[i] & 31u) << 3;
        to[i] = c | (c >> 5 & 0x070707u);
    }
}

void nx_platform_film(uint32_t which)
{
    enum { GO_ON = NEXUS_V1_PLAY_START | NEXUS_V1_PLAY_A | NEXUS_V1_PLAY_B | NEXUS_V1_PLAY_C };
    Session *s = g_session;
    char name[16];
    uint32_t file, size = 0;
    uint8_t *program;
    Nexus_V1_PlayInput in;
    Nexus_V1_PlayState now;
    uint16_t before = GO_ON;                         /* a button must come up first */
    int i, over = 0;
    snprintf(name, sizeof name, "DMV%u.AVI", (unsigned)(which - 1u) % 10u);
    program = sound_file("TM.BIN", &size);
    file = nx_platform_file_open(name);
    if (program && file) s->film = nexus_v1_play_film_open(program, size, film_read, &file);
    free(program);
    memset(&now, 0, sizeof now);
    now.title = now.film = 1;
    s->film_now = 0; s->film_half = 0;
    while (s->film && !over && nexus_v1_play_film_next(s->film)) {
        film_picture(s);
        for (i = 0; i < 60 / NEXUS_V1_PLAY_FILM_PICTURES && !over; i++) {
            memset(&in, 0, sizeof in);
            if (s->host->sound) film_sound(s);
            if (s->host->interval(s->host->user, &s->video, &now, &in)) longjmp(s->leave, 1);
            over = (in.held & (uint16_t)~before & GO_ON) != 0;
            before = in.held;
        }
    }
    nexus_v1_play_film_close(s->film);
    s->film = NULL;
}

/* ---- the game ---- */

int nexus_v1_play_session_media(const char *path)
{
    Session *s = session_new(path);
    if (!s) return 0;
    session_free(s);
    return 1;
}

Nexus_V1_PlayEnd nexus_v1_play_session(const char *path, const Nexus_V1_PlayHost *host)
{
    Session *s;
    if (!host || !host->interval || g_session) return NEXUS_V1_PLAY_NO_MEDIA;
    s = session_new(path);
    if (!s) return NEXUS_V1_PLAY_NO_MEDIA;
    s->host = host;
    if (host->sound) s->music = nexus_v1_play_music_open(path);
    if (!setjmp(s->leave)) {
        nx_platform_film(NX_FILM_OPENING);
        for (;;) {                                   /* film and game take turns, each from the disc */
            nx_platform_film(nx_play());
            session_program_again(g_session);
        }
    }
    session_free(g_session);
    return NEXUS_V1_PLAY_LEFT_GAME;
}
