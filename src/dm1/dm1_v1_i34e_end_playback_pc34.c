/* ANIM.C:1970-2135 / VIDEODRV.C F8230/F8159/F8169 / IBMIO F8114.
 * Execute actual source operations through the host, not a decoded trace
 * labelled as playback. Media admission remains the frontend's boundary. */
#include "dm1_v1_i34e_end_playback_pc34.h"
#include "dm1_v1_i34e_title_anim_pc34.h"
#include "csb_v1_fmtowns_anm.h"
#include <stdlib.h>
#include <string.h>

static int equal_ascii(const char *a, const char *b) {
    while (*a && *b) {
        unsigned x = (unsigned char)*a++, y = (unsigned char)*b++;
        if (x >= 'a' && x <= 'z') x -= 'a' - 'A';
        if (y >= 'a' && y <= 'z') y -= 'a' - 'A';
        if (x != y) return 0;
    }
    return *a == *b;
}
int dm1_v1_pc34_end_virtual_path(const char *graphics_path, char *out, size_t capacity) {
    const char *boundary = NULL, *next;
    size_t size, offset;
    char *relative, *leaf, *slash;
    if (out && capacity) out[0] = 0;
    if (!graphics_path || !out || !capacity) return 0;
    size = strlen(graphics_path);
    if (size >= capacity) return 0;
    for (next = strstr(graphics_path, "::"); next; next = strstr(next + 2, "::")) boundary = next;
    if (!boundary) return 0;
    offset = (size_t)(boundary - graphics_path) + 2;
    memcpy(out, graphics_path, size + 1);
    relative = out + offset;
    for (char *p = relative; *p; ++p) if (*p == '\\') *p = '/';
    slash = strrchr(relative, '/');
    leaf = slash ? slash + 1 : relative;
    /* The frontend admits graphics by hash, so a renamed resource keeps
     * its installation owner. A directory is not a graphics locator. */
    if (!*leaf || equal_ascii(leaf, ".") || equal_ascii(leaf, "..")) { out[0] = 0; return 0; }
    *leaf = 0;
    if (slash) {
        *slash = 0;
        char *directory = strrchr(relative, '/');
        directory = directory ? directory + 1 : relative;
        if (equal_ascii(directory, "DATA") || equal_ascii(directory, "EUDATA")) *directory = 0;
        else *slash = '/';
    }
    size = strlen(out);
    if (size + 4 > capacity) { out[0] = 0; return 0; }
    memcpy(out + size, "END", 4);
    return 1;
}

typedef struct {
    DM1_V1I34EEndAnimPc34 vm;
    DM1_V1I34EEndResourcesPc34 resources;
    DM1_V1I34EEndPcmPc34 pcm[DM1_V1_I34E_END_ANIM_MAX_RESOURCES];
    uint8_t pixels[320u * 200u], palette[256][3], black[256][3];
    uint64_t epoch, deadline;
    unsigned registered;
    int palette_valid, visible, key, stopped;
    const DM1_V1I34EEndPlaybackHostPc34 *host;
    DM1_V1I34EEndPlaybackReceiptPc34 *receipt;
} Player;

static int pump(Player *p) {
    int key = 0;
    if (!p->host->pump(p->host->user, &key)) {
        p->receipt->host_quit = 1;
        p->stopped = 1;
        return 0;
    }
    p->key |= key != 0;
    return 1;
}
static int present(Player *p, DM1_V1I34EEndEventKindPc34 operation) {
    const uint8_t (*palette)[3] = p->visible
        ? (p->palette_valid ? (const uint8_t (*)[3])p->palette : NULL)
        : (const uint8_t (*)[3])p->black;
    if (!p->host->present(p->host->user, p->pixels, palette,
                           operation, p->vm.frames)) return 0;
    ++p->receipt->presents;
    return 1;
}
static int erase(Player *p) {
    DM1_V1_I34ETitleErasePc34 state;
    uint64_t started = p->host->ticks(p->host->user);
    unsigned chunks = 0;
    int result;
    dm1_v1_i34e_title_erase_pc34_init(&state);
    do {
        result = dm1_v1_i34e_title_erase_pc34_step(
            &state, p->pixels, sizeof(p->pixels), 1024u);
        if (result < 0 || !present(p, DM1_V1_I34E_END_ERASE)) return 0;
        ++chunks;
        /* F8169's pixel order is source exact. Chunk presentation uses
         * the same modeled VGA pacing as TITLE, not original CPU duration. */
        if (result) {
            uint64_t deadline = started + ((uint64_t)chunks * 1000u + 69u) / 70u;
            while (p->host->ticks(p->host->user) < deadline) {
                if (!pump(p)) return 0;
                p->host->idle(p->host->user);
            }
        }
    } while (result);
    ++p->receipt->erases;
    return 1;
}
static int execute(Player *p, const DM1_V1I34EEndEventPc34 *e) {
    switch (e->kind) {
    case DM1_V1_I34E_END_RESOURCE: {
        if (!e->resource_id || e->resource_id > DM1_V1_I34E_END_ANIM_MAX_RESOURCES ||
            e->resource_id != p->registered + 1u) return 0;
        DM1_V1I34EEndPcmPc34 *pcm = &p->pcm[p->registered];
        if (e->signed_pcm) {
            pcm->samples = e->bytes; pcm->count = e->byte_count;
            pcm->requested_rate = 5000; pcm->timer_divisor = 238; pcm->volume = 3;
        } else if (!dm1_v1_i34e_end_resources_pc34_pcm(
                &p->resources, e->graphics_entry, pcm)) return 0;
        ++p->registered; ++p->receipt->resources;
        break;
    }
    case DM1_V1_I34E_END_SOUND: {
        if (!e->resource_id || e->resource_id > p->registered) return 0;
        const DM1_V1I34EEndPcmPc34 *pcm = &p->pcm[e->resource_id - 1u];
        if (pcm->count && !p->host->sound(p->host->user, pcm->samples,
                pcm->count, e->signed_pcm, pcm->timer_divisor, pcm->volume)) return 0;
        ++p->receipt->sounds;
        break;
    }
    case DM1_V1_I34E_END_FRAME:
        /* ANIM.C:2043 assigns the counter BEFORE F8288 decoding. */
        p->deadline = dm1_v1_i34e_title_pc34_deadline_ms(
            p->epoch, p->host->ticks(p->host->user), e->attribute);
        if (p->deadline == UINT64_MAX ||
            !csb_v1_fmtowns_anm_decode_f8288(e->bytes, e->byte_count,
                p->pixels, sizeof(p->pixels), 320u, 200u)) return 0;
        for (size_t i = 0; i < sizeof(p->pixels); ++i)
            if (p->pixels[i] >= 16) return 0;
        ++p->receipt->frames;
        break;
    case DM1_V1_I34E_END_CURTAIN:
        p->visible = e->curtain_visible != 0;
        if (!present(p, e->kind)) return 0;
        break;
    case DM1_V1_I34E_END_CLEAR:
        memset(p->pixels, 0, sizeof(p->pixels));
        if (!present(p, e->kind)) return 0;
        break;
    case DM1_V1_I34E_END_ERASE:
        if (!erase(p)) return 0;
        break;
    case DM1_V1_I34E_END_PALETTE_PL:
        if (!e->bytes || e->byte_count != 64) return 0;
        for (unsigned i = 0; i < 16; ++i) {
            const uint8_t *row = e->bytes + 4u * i;
            if (row[0] >= 16 || row[1] > 15 || row[2] > 15 || row[3] > 15) return 0;
            for (unsigned c = 0; c < 3; ++c)
                p->palette[row[0]][c] = (uint8_t)((row[c + 1] << 2) + 3);
        }
        p->palette_valid = 1;
        if (p->visible && !present(p, e->kind)) return 0;
        break;
    case DM1_V1_I34E_END_PALETTE_P8:
        /* Selected C25 VGA driver F8294 is a no-op, not an EGA palette. */
        break;
    case DM1_V1_I34E_END_WAIT_COUNTER:
        ++p->receipt->counter_waits;
        while (p->host->ticks(p->host->user) < p->deadline) {
            if (!pump(p)) return 0;
            p->host->idle(p->host->user);
        }
        break;
    case DM1_V1_I34E_END_WAIT_SOUND: {
        int done;
        ++p->receipt->sound_waits;
        while ((done = p->host->sound_done(p->host->user)) == 0) {
            if (!pump(p)) return 0;
            p->host->idle(p->host->user);
        }
        if (done < 0) return 0;
        break;
    }
    case DM1_V1_I34E_END_DONE:
        p->receipt->completed = !p->receipt->interrupted;
        break;
    case DM1_V1_I34E_END_RECORD:
    case DM1_V1_I34E_END_BREAK_POLICY:
        break;
    default: return 0;
    }
    return 1;
}
int dm1_v1_i34e_end_playback_pc34_run(
    const uint8_t *script, size_t script_size,
    const uint8_t *graphics, size_t graphics_size, const uint8_t *initial_pixels,
    int start_erase, int end_erase, int hold_palette,
    const DM1_V1I34EEndPlaybackHostPc34 *host,
    DM1_V1I34EEndPlaybackReceiptPc34 *receipt) {
    Player *p;
    DM1_V1I34EEndEventPc34 event;
    int result = 0, step;
    if (!receipt) return 0;
    memset(receipt, 0, sizeof(*receipt));
    if (!host || !host->ticks || !host->pump || !host->idle || !host->present ||
        !host->sound || !host->sound_done || !initial_pixels) return 0;
    p = calloc(1, sizeof(*p));
    if (!p) return 0;
    p->host = host; p->receipt = receipt; p->visible = 1;
    memcpy(p->pixels, initial_pixels, sizeof(p->pixels));
    if (!dm1_v1_i34e_end_resources_pc34_init(&p->resources, graphics, graphics_size) ||
        !dm1_v1_i34e_end_anim_pc34_init(&p->vm, script, script_size, 100000u,
                                       start_erase, end_erase, hold_palette)) goto done;
    p->epoch = host->ticks(host->user);
    for (;;) {
        if (!pump(p)) { result = 3; break; }
        /* Source keyboard admission occurs after a whole record, including
         * its frame/sound wait. The VM owns end erasure/curtain cleanup. */
        if (p->key && dm1_v1_i34e_end_anim_pc34_request_break(&p->vm)) {
            receipt->interrupted = 1;
            p->key = 0;
        }
        step = dm1_v1_i34e_end_anim_pc34_next(&p->vm, &event);
        if (step < 0) break;
        if (!step) { result = receipt->interrupted ? 2 : receipt->completed; break; }
        if (!execute(p, &event)) { result = p->stopped ? 3 : 0; break; }
        if (event.kind == DM1_V1_I34E_END_DONE) {
            result = receipt->interrupted ? 2 : 1;
            break;
        }
    }
done:
    free(p);
    return result;
}
