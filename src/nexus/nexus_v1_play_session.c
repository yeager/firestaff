/* The surroundings of the native Dungeon Master Nexus rules: the disc, the
 * display interval and the control pad. */

#include "nexus_v1_play_session.h"

#include "asset_find_by_hash.h"
#include "nexus_v1_engine.h"
#include "nexus_v1_iso_reader.h"
#include "nexus_v1_play_internal.h"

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

static int session_open(Session *s, const char *path)
{
    struct stat st;
    uint32_t file;
    if (!path || !path[0] || stat(path, &st)) return 0;
    if (S_ISDIR(st.st_mode)) {
        if (snprintf(s->folder, sizeof s->folder, "%s", path) >= (int)sizeof s->folder) return 0;
    } else if (nexus_v1_open_disc_reader(&s->disc, path) < 0) return 0;
    file = nx_platform_file_open("DM.BIN");
    if (nx_platform_file_size(file) != PROGRAM_SIZE) return 0;
    if (!nx_platform_file_read(file, 0, PROGRAM, PROGRAM_SIZE)) return 0;
    return asset_memory_matches_md5(nx_p(PROGRAM), PROGRAM_SIZE, PROGRAM_MD5);
}

static void session_free(Session *s)
{
    if (s->open) fclose(s->open);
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

/* ---- display interval ---- */

static void state(Nexus_V1_PlayState *p)
{
    u32 mode = nx_event_mode();
    memset(p, 0, sizeof *p);
    p->title = r32(TITLE) != 0;
    p->paused = r32(0x06049b54u) != 0;
    p->pointer = nx_pointer_is_on() != 0;
    p->panel = r32(OPEN) != 0;
    p->choosing = r32(SCREEN) == 4u || r32(SCREEN) == 5u;
    p->magic = mode != 0 && mode != 7u && !p->title;
    p->level = r8u(0x06064570u);
    p->champions = r16u(0x06080090u);
}

void nx_platform_vblank(void)
{
    Session *s = g_session;
    Nexus_V1_PlayInput in;
    Nexus_V1_PlayState now;
    memset(&in, 0, sizeof in);
    nexus_v1_play_video_compose(&s->video);
    state(&now);
    if (s->host->interval(s->host->user, &s->video, &now, &in)) longjmp(s->leave, 1);
    nx_blank_in();
    if (in.point && nx_pointer_is_on()) {
        nx_pointer_place((u32)in.x, (u32)in.y);
        nx_pointer_clamp(0x060645c8u);
    }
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

/* No sound program yet: every request is answered as done. */
uint32_t nx_platform_sound(uint32_t request) { return r8u(request + 3u) == 0x14u; }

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
    volatile Nexus_V1_PlayEnd end = NEXUS_V1_PLAY_FINISHED;
    if (!host || !host->interval || g_session) return NEXUS_V1_PLAY_NO_MEDIA;
    s = session_new(path);
    if (!s) return NEXUS_V1_PLAY_NO_MEDIA;
    s->host = host;
    if (setjmp(s->leave)) end = NEXUS_V1_PLAY_LEFT_GAME;
    else (void)nx_play();
    session_free(g_session);
    return end;
}
