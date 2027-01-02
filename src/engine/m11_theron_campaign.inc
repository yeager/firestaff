/* Theron's Quest as a campaign on the Dungeon Master engine.  Included by
 * m11_game_view.c, because it borrows that file's launch, party and message
 * helpers.
 *
 * theron_dm1_shell plays the opening, title, files, map, stories, results and
 * ending.  theron_dm1_campaign rebuilds each dungeon in memory.  This file
 * joins the two: it opens the user's disc, starts a dungeon through the DM1
 * launch path, notices how the dungeon ended and keeps the three files in the
 * same backup RAM image the original writes. */
#include "theron_dm1_campaign.h"
#include "theron_dm1_shell.h"
#include "theron_jp_font.h"

#define M11_THERON_GRAPHICS_PATH "theron-dm1::1/GRAPHICS.DAT"
#define M11_THERON_DUNGEON_PATH "theron-dm1::1/DUNGEON.DAT"
#define M11_THERON_GRAPHICS_RULES "fa6b1aa29e191418713bf2cda93d962e"
#define M11_THERON_DUNGEON_RULES "766450c940651fc021c92fe5d0d0b3a6"
#define M11_THERON_RECORD_SIZE (16 + THERON_DM1_SAVE_SIZE)

/* Dungeon program $43FA: each dungeon opens with its own CD track; when that
 * ends, $4451 keeps repeating track 17. */
#define M11_THERON_AMBIENCE_TRACK 17
static const unsigned char s_m11_theron_theme_track[THERON_DM1_DUNGEON_COUNT] = {
    13, 7, 12, 8, 10, 11, 9};

enum { M11_THERON_PHASE_SHELL = 0, M11_THERON_PHASE_DUNGEON = 1 };
enum { M11_THERON_EXIT_NONE = 0, M11_THERON_EXIT_WON, M11_THERON_EXIT_DEAD };

typedef struct {
    uint8_t* ownedUserData;
    TheronV1NativeZip zip;
    TheronV1NativeJpZip jpzip;
    char imgPath[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
    TheronV1CdToc toc;
    int tocValid;
    TheronDm1Disc disc;
    TheronDm1JpTextPool jpTextPool;
    int jpTextDungeon;
    /* The last message of the Japanese edition; it has one line for them. */
    uint8_t jpMessage[128];
    size_t jpMessageLength;
    unsigned char jpMessageColour;
    uint32_t jpMessageTick;
    int jpMessageDungeon;
    TheronDm1Shell* shell;
    int phase;
    int exitReason;
    int dungeon;
    int slot;
    /* Button pulses made from menu inputs. */
    unsigned char queue[8];
    int queueCount;
    unsigned int held;
    int heldFrames;
    uint32_t clock;
    /* Backup RAM image shared with the original's own save format. */
    char savePath[FSP_PATH_MAX];
    FILE* saveLock;
    uint8_t bram[THERON_NATIVE_BRAM_BYTES];
    int saveUsable;
    uint8_t* music;
    int ambience;
    int fadeMs;                     /* 0: no fade; else time spent + 1 */
    int plateMap, plateX, plateY;   /* where the party last stood */
    /* Launch choices that every dungeon start reuses. */
    int presentationMode, presentationWidth, presentationHeight, fontScale;
    int rendererBackend, debugStartup, directCliLaunch, nativeMouse;
    M12_LauncherRuntimeOptions launcherOptions;
    int launcherOptionsBound;
    uint8_t rgba[THERON_DM1_SHELL_WIDTH * THERON_DM1_SHELL_HEIGHT * 4];
    TheronDm1Screen screen;
    int screenReady;
    unsigned char page[320 * 200];
} M11_TheronCampaign;

static M11_TheronCampaign* m11_theron_campaign(const M11_GameViewState* state)
{
    return state ? (M11_TheronCampaign*)state->theronCampaign : NULL;
}

static void m11_theron_jp_say(M11_GameViewState* state, unsigned char colour, int hero,
                              int first, int second, int third);
static void m11_theron_campaign_play(M11_GameViewState* state,
                                     M11_TheronCampaign* c, int track, int loop);

static int m11_theron_campaign_in_shell(const M11_GameViewState* state)
{
    const M11_TheronCampaign* c = m11_theron_campaign(state);
    return c && c->phase == M11_THERON_PHASE_SHELL;
}

/* Theron's Quest keeps Dungeon Master's rule tables in every dungeon block. All
 * seven blocks of both editions agree, and differ from DM1 in what follows.
 * Offsets are those of dungeon 1. */

/* 0x1CCB7, MENU.C G0485: the two dearest of the fourth runes cost 5 and 6,
 * not 6 and 7 (times the power rune's multiplier over 8). */
static int m11_theron_campaign_rune_cost(const M11_GameViewState* state, int step,
    int symbol, int manaCost)
{
    if (!m11_theron_campaign(state) || step != 3 || symbol < 4) return manaCost;
    return ((symbol + 1) * (8 + 4 * (state->spellBuffer.runes[0] - 96))) >> 3;
}

/* 0x1CCD5, MENU.C G0487: 22 spells. Magic Footprints, Thieve's Eye and
 * ZO KATH RA are not among them. */
static int m11_theron_campaign_lacks_spell(const M11_GameViewState* state,
    const struct SpellDefinition_Compat* spell)
{
    return m11_theron_campaign(state) && spell->kind == C3_SPELL_KIND_OTHER_COMPAT &&
           (spell->type == C6_SPELL_TYPE_OTHER_FOOTPRINTS_COMPAT ||
            spell->type == C2_SPELL_TYPE_OTHER_THIEVES_EYE_COMPAT ||
            spell->type == C7_SPELL_TYPE_OTHER_ZOKATHRA_COMPAT);
}

/* 0x1CD43, MENU.C G0489: the Conduit has no WINDOW. */
static void m11_theron_campaign_action_set(const M11_GameViewState* state,
    unsigned int setIndex, DM1_V1_ActionSetPc34* set)
{
    if (!m11_theron_campaign(state) || setIndex != 33u) return;
    set->actionIndices[2] = DM1_V1_ACTION_NONE_PC34;
    set->actionProperties[1] = 0;
}

/* Squares from the party at which a sound falls silent; 0 for other games. */
static int m11_theron_campaign_sound_reach(const M11_GameViewState* state, int soundIndex)
{
    const M11_TheronCampaign* c = m11_theron_campaign(state);
    const DM1_SoundData* row = soundIndex < 0 || soundIndex >= DM1_SND_COUNT
                                   ? NULL : DM1_Sound_GetDefaultSoundData((int16_t)soundIndex);
    if (!c || c->phase != M11_THERON_PHASE_DUNGEON || !c->screenReady || !row) return 0;
    return theron_dm1_sound_reach(&c->screen, row->graphicIndex,
                                  soundIndex == DM1_SND_WEAK_EXPLOSION);
}

/* One step of the CD fade that the program asks the BIOS for (function $0C
 * at $43F3 and $4499): 150 frames, two and a half seconds.  1 once silent. */
static int m11_theron_campaign_fade(M11_GameViewState* state, M11_TheronCampaign* c)
{
    enum { kFadeMs = 2500 };
    if (!c->fadeMs) c->fadeMs = 1;
    c->fadeMs += (int)M11_GameView_IdleTickIntervalMs(state, 100);
    if (c->fadeMs <= kFadeMs && M11_Audio_CddaSounding(&state->audioState)) {
        (void)M11_Audio_SetCddaSourceVolume(&state->audioState,
                                            100 - 100 * c->fadeMs / kFadeMs);
        return 0;
    }
    c->fadeMs = 0;
    (void)M11_Audio_StopCdda(&state->audioState);
    (void)M11_Audio_SetCddaSourceVolume(&state->audioState, 100);
    return 1;
}

/* Local effect 11 is the console's own ($C0AC): a plate for the party starts
 * the dungeon's theme again.  While the theme still plays it does nothing;
 * the background track fades out first ($43DA). */
static void m11_theron_campaign_theme_plate(M11_GameViewState* state, M11_TheronCampaign* c)
{
    const struct GameWorld_Compat* world = &state->world;
    int map = world->party.mapIndex, x = world->party.mapX, y = world->party.mapY, left = 64;
    if (map != c->plateMap || x != c->plateX || y != c->plateY) {
        unsigned short thing = m11_square_chain_head(world, map, x, y);
        c->plateMap = map;
        c->plateX = x;
        c->plateY = y;
        for (; world->things && thing != THING_NONE && thing != THING_ENDOFLIST && left--;
             thing = m11_raw_next_thing(world->things, thing)) {
            const struct DungeonSensor_Compat* sensor;
            if (THING_GET_TYPE(thing) != THING_TYPE_SENSOR ||
                (int)THING_GET_INDEX(thing) >= world->things->sensorCount) continue;
            sensor = &world->things->sensors[THING_GET_INDEX(thing)];
            if (sensor->sensorType == 3 && sensor->localEffect &&
                sensor->localMultiple == 11 && c->ambience && !c->fadeMs) c->fadeMs = 1;
        }
    }
    if (c->fadeMs && m11_theron_campaign_fade(state, c)) {
        c->ambience = 0;
        m11_theron_campaign_play(state, c, s_m11_theron_theme_track[c->dungeon], 0);
    }
}

/* The scenes run on every host tick; a dungeon only hands over once it has
 * ended.  While it runs, the background track follows the opening theme. */
static int m11_theron_campaign_wants_tick(M11_GameViewState* state)
{
    M11_TheronCampaign* c = m11_theron_campaign(state);
    if (c && c->phase == M11_THERON_PHASE_DUNGEON) (void)m11_theron_campaign_bind_rules(state);
    if (c && c->phase == M11_THERON_PHASE_DUNGEON && !c->ambience &&
        !M11_Audio_CddaSounding(&state->audioState)) {
        c->ambience = 1;
        m11_theron_campaign_play(state, c, M11_THERON_AMBIENCE_TRACK, 1);
    }
    if (c && c->phase == M11_THERON_PHASE_DUNGEON && c->exitReason == M11_THERON_EXIT_NONE)
        m11_theron_campaign_theme_plate(state, c);
    return c && (c->phase == M11_THERON_PHASE_SHELL ||
                 c->exitReason != M11_THERON_EXIT_NONE);
}

/* --- Files ----------------------------------------------------------- */

/* The record's place in the backup RAM directory, or 0. */
static unsigned int m11_theron_campaign_record(const uint8_t* bram)
{
    static const uint8_t name[12] = {0, 0x0b, 'D', 'M', 'S', '-', 'S', 'G',
                                     '.', '0', '0', '1'};
    unsigned int end = (bram[6] | (unsigned int)bram[7] << 8) - 0x8000u;
    unsigned int at = 16;
    while (at + 16u <= end && end <= THERON_NATIVE_BRAM_BYTES) {
        unsigned int size = bram[at] | (unsigned int)bram[at + 1] << 8;
        if (size < 16u || size > end - at) return 0;
        if (!memcmp(bram + at + 4, name, sizeof(name)))
            return size == M11_THERON_RECORD_SIZE ? at : 0;
        at += size;
    }
    return 0;
}

static void m11_theron_campaign_open_save(M11_TheronCampaign* c,
                                          const char* savePath)
{
    static const uint8_t blank[8] = {'H', 'U', 'B', 'M', 0x00, 0x88, 0x10, 0x80};
    char userDir[FSP_PATH_MAX], saveDir[FSP_PATH_MAX], path[FSP_PATH_MAX];
    bool exists = false, empty = false;
    unsigned int at;
    if (savePath && savePath[0]) {
        if ((size_t)snprintf(path, sizeof(path), "%s", savePath) >= sizeof(path))
            return;
    } else if (!FSP_GetUserDataDir(userDir, sizeof(userDir)) ||
               !FSP_JoinPath(saveDir, sizeof(saveDir), userDir, "saves/theron") ||
               !FSP_JoinPath(path, sizeof(path), saveDir,
                   c->disc.edition == THERON_DM1_EDITION_JP
                       ? "theron-native-jp.bram" : "theron-native-us.bram") ||
               !FSP_CreateDirectoryRecursive(saveDir)) {
        fprintf(stderr, "Theron: no place for saved games\n");
        return;
    }
    if (!theron_v1_native_bram_resolve(c->savePath, sizeof(c->savePath), path) ||
        !(c->saveLock = theron_v1_native_bram_lock(c->savePath)) ||
        !theron_v1_native_bram_load(c->savePath, c->bram, &exists)) {
        fprintf(stderr, "Theron: saved games are unavailable: %s\n", path);
        return;
    }
    if (!exists) {
        memset(c->bram, 0, sizeof(c->bram));
        memcpy(c->bram, blank, sizeof(blank));
    } else if (!theron_v1_native_bram_formatted(c->bram, &empty) ||
               (!empty && !theron_v1_native_bram_game_valid(c->bram))) {
        fprintf(stderr, "Theron: %s is not a valid backup RAM file, "
                        "it is kept and nothing is saved\n", c->savePath);
        return;
    }
    c->saveUsable = 1;
    at = m11_theron_campaign_record(c->bram);
    if (at) theron_dm1_shell_set_save(c->shell, c->bram + at + 16);
}

static void m11_theron_campaign_store(M11_TheronCampaign* c)
{
    static const uint8_t name[12] = {0, 0x0b, 'D', 'M', 'S', '-', 'S', 'G',
                                     '.', '0', '0', '1'};
    uint8_t next[THERON_NATIVE_BRAM_BYTES];
    unsigned int at, sum = 0, i;
    if (!c->saveUsable) return;
    memcpy(next, c->bram, sizeof(next));
    at = m11_theron_campaign_record(next);
    if (!at) {
        unsigned int end = (next[6] | (unsigned int)next[7] << 8) - 0x8000u;
        unsigned int limit = (next[4] | (unsigned int)next[5] << 8) - 0x8000u;
        if (end + M11_THERON_RECORD_SIZE + 2u > limit) {
            fprintf(stderr, "Theron: the backup RAM file is full\n");
            return;
        }
        at = end;
        end += M11_THERON_RECORD_SIZE;
        next[at] = (uint8_t)M11_THERON_RECORD_SIZE;
        next[at + 1] = (uint8_t)(M11_THERON_RECORD_SIZE >> 8);
        memcpy(next + at + 4, name, sizeof(name));
        next[end] = next[end + 1] = 0;
        next[6] = (uint8_t)end;
        next[7] = (uint8_t)((end + 0x8000u) >> 8);
    }
    memcpy(next + at + 16, theron_dm1_shell_save(c->shell), THERON_DM1_SAVE_SIZE);
    for (i = 4; i < M11_THERON_RECORD_SIZE; ++i) sum += next[at + i];
    sum = 0u - sum;
    next[at + 2] = (uint8_t)sum;
    next[at + 3] = (uint8_t)(sum >> 8);
    if (!theron_v1_native_bram_store(c->savePath, next)) {
        fprintf(stderr, "Theron: could not save to %s\n", c->savePath);
        return;
    }
    memcpy(c->bram, next, sizeof(next));
}

/* --- Media ----------------------------------------------------------- */

static int m11_theron_campaign_ends_with(const char* path, const char* ext)
{
    size_t n = path ? strlen(path) : 0, e = strlen(ext);
    return n > e && SDL_strcasecmp(path + n - e, ext) == 0;
}

static int m11_theron_campaign_open_media(M11_TheronCampaign* c,
                                          const char* path, const char* md5,
                                          const char* dataDir)
{
    char archive[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
    char root[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY] = {0};
    char nested[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY] = {0};
    const uint8_t* data = NULL;
    size_t size = 0;
    int jp = !strcmp(md5, THERON_TRACK02_MD5_JP_BIN) ||
             !strcmp(md5, THERON_TRACK02_MD5_JP_ISO);
    int opened = 0;
    const char* slice = path ? strstr(path, ".img::slice@") : NULL;

    /* The menu found an unpacked CloneCD: its descriptor lies beside it and
     * says where the music is. */
    if (slice && !m11_theron_campaign_ends_with(dataDir, ".ccd") &&
        (size_t)snprintf(nested, sizeof(nested), "%.*s.ccd", (int)(slice - path), path) <
            sizeof(nested) && FSP_FileExists(nested))
        dataDir = nested;

    if (m11_theron_campaign_ends_with(dataDir, ".ccd")) {
        char sub[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
        char track[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY], hash[33];
        if (jp || strcmp(md5, THERON_TRACK02_MD5_US_CLONECD_BIN) ||
            !theron_v1_native_clonecd_paths_us(dataDir, c->imgPath, sizeof(c->imgPath),
                sub, sizeof(sub), track, sizeof(track), &c->toc) ||
            strcmp(track, path) ||
            !m12_file_md5_hex(c->imgPath, hash) ||
            strcmp(hash, "45d0593e3574ac92bd5a2d0170eb5383") ||
            !m12_file_md5_hex(sub, hash) ||
            strcmp(hash, "0198f939a8b82dd03b75a93435f6d138")) return 0;
        c->ownedUserData = m11_theron_native_project_clonecd(c->imgPath,
            c->toc.tracks[1].start_lba, 3221u, &size);
        data = c->ownedUserData;
        if (!data || !theron_v1_track02_raw_bytes_match_md5(
                data, size, THERON_TRACK02_MD5_US_ISO)) return 0;
        c->tocValid = 1;
    } else if (theron_v1_native_zip_path(path, archive, sizeof(archive)))
        opened = jp ? theron_v1_native_jp_zip_open(archive, &c->jpzip)
                    : theron_v1_native_zip_open_us(archive, &c->zip);
    else if (!strstr(path, "::") &&
             !m11_theron_campaign_ends_with(dataDir, ".cue") &&
             !m11_theron_campaign_ends_with(dataDir, ".ccd") &&
             FSP_ParentDir(root, sizeof(root), path)) {
        /* The complete archive beside a loose Track 02 also has the music. */
        const char* dirs[3] = {root, dataDir, NULL};
        const char* leaf = jp
            ? "Dungeon-Master-Therons-Quest_TurboGrafx-CD_JA_Rev-1.zip"
            : "Dungeon-Master-Therons-Quest_TurboGrafx-CD_EN.zip";
        int i;
        if (FSP_JoinPath(nested, sizeof(nested), dataDir, "theron")) dirs[2] = nested;
        for (i = 0; i < 3 && !opened; ++i) {
            if (!dirs[i] || !FSP_JoinPath(archive, sizeof(archive), dirs[i], leaf) ||
                !FSP_FileExists(archive)) continue;
            opened = jp ? theron_v1_native_jp_zip_open(archive, &c->jpzip)
                        : theron_v1_native_zip_open_us(archive, &c->zip);
        }
    }
    if (opened) {
        data = jp ? c->jpzip.track02 : c->zip.track02;
        size = jp ? c->jpzip.size02 : c->zip.size02;
        c->toc = jp ? c->jpzip.toc : c->zip.toc;
        c->tocValid = 1;
    } else if (!data) {
        char sub[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
        char track[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
        c->ownedUserData = m11_theron_native_load(path, &size);
        data = c->ownedUserData;
        if (data && m11_theron_campaign_ends_with(dataDir, ".ccd"))
            c->tocValid = theron_v1_native_clonecd_paths_us(
                dataDir, c->imgPath, sizeof(c->imgPath), sub, sizeof(sub),
                track, sizeof(track), &c->toc);
    }
    if (!data) return 0;
    if (!theron_dm1_disc_open(data, size, &c->disc)) {
        uint8_t* user = NULL;
        size_t userSize = 0;
        if (!theron_dm1_user_data_alloc(data, size, &user, &userSize)) return 0;
        free(c->ownedUserData);
        c->ownedUserData = user;
        if (!theron_dm1_disc_open(user, userSize, &c->disc)) return 0;
    }
    return 1;
}

static void m11_theron_campaign_play(M11_GameViewState* state,
                                     M11_TheronCampaign* c, int track, int loop)
{
    unsigned int i;
    (void)M11_Audio_StopCdda(&state->audioState);
    free(c->music);
    c->music = NULL;
    if (track <= 0 || !c->tocValid) return;
    if (c->jpzip.cue) {
        /* These two tracks are already bound for the diagnostic frontend. */
        if (track == 13 || track == 17) {
            const uint8_t* pcm = track == 13 ? c->jpzip.audio13 : c->jpzip.audio17;
            size_t bytes = track == 13 ? c->jpzip.size13 : c->jpzip.size17;
            if (pcm) (void)M11_Audio_PlayCdda(&state->audioState, pcm, bytes, loop);
            return;
        }
        uint8_t* mapped = NULL;
        size_t mappedSize = 0u, offset = 0u, length = 0u;
        if (theron_v1_native_jp_zip_audio(&c->jpzip, (unsigned)track,
                &mapped, &mappedSize, &offset, &length)) {
            (void)M11_Audio_PlayCdda(&state->audioState, mapped + offset, length, loop);
            /* PlayCdda copies the PCM, including its optional loop buffer. */
            firestaff_zip_free_mapped(mapped, mappedSize);
        }
        return;
    }
    for (i = 0; i < c->toc.count; ++i) {
        uint32_t first, last;
        size_t size;
        const uint8_t* pcm = NULL;
        if (c->toc.tracks[i].number != (unsigned int)track) continue;
        first = c->toc.tracks[i].start_lba;
        last = i + 1 < c->toc.count ? c->toc.tracks[i + 1].start_lba : c->toc.leadout;
        if (last <= first) return;
        /* A data track is preceded by a two second gap that is not music. */
        if (i + 1 < c->toc.count && (c->toc.tracks[i + 1].control & 4u) &&
            last - first > 150u) last -= 150u;
        size = (size_t)(last - first) * 2352u;
        if (c->zip.img) {
            if ((size_t)last * 2352u > c->zip.img_size) return;
            pcm = c->zip.img + (size_t)first * 2352u;
        } else if (c->imgPath[0]) {
            FILE* f = fopen(c->imgPath, "rb");
            if (!f) return;
            c->music = malloc(size);
            if (!c->music || fseek(f, (long)first * 2352L, SEEK_SET) ||
                fread(c->music, 1, size, f) != size) {
                free(c->music);
                c->music = NULL;
            }
            fclose(f);
            pcm = c->music;
        }
        if (pcm) (void)M11_Audio_PlayCdda(&state->audioState, pcm, size, loop);
        return;
    }
}

/* --- Life cycle ------------------------------------------------------- */

static void m11_theron_campaign_close(void* campaign)
{
    M11_TheronCampaign* c = campaign;
    if (!c) return;
    if (c->screenReady) M11_Render_ClearIndexedPaletteRgb6();
    asset_withdraw_built_files();
    theron_dm1_shell_destroy(c->shell);
    if (c->saveLock) fclose(c->saveLock);
    if (c->jpzip.cue) theron_v1_native_jp_zip_close(&c->jpzip);
    if (c->zip.img) theron_v1_native_zip_close(&c->zip);
    free(c->ownedUserData);
    free(c->music);
    free(c);
}

/* Give the view back to the scenes.  `state` is freshly initialised. */
static void m11_theron_campaign_show_shell(M11_GameViewState* state,
                                           M11_TheronCampaign* c)
{
    state->theronCampaign = c;
    state->active = 1;
    state->sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    snprintf(state->title, sizeof(state->title), "THERON'S QUEST");
    snprintf(state->sourceId, sizeof(state->sourceId), "theron");
    state->presentationMode = c->presentationMode;
    state->presentationWidth = c->presentationWidth;
    state->presentationHeight = c->presentationHeight;
    state->directCliLaunch = c->directCliLaunch;
    state->theronNativeMouseRequested = c->nativeMouse;
    c->phase = M11_THERON_PHASE_SHELL;
    c->queueCount = 0;
    c->held = 0;
    c->heldFrames = 0;
    c->clock = 0;
}

static int m11_theron_campaign_open(M11_GameViewState* state,
                                    const M11_GameLaunchSpec* spec)
{
    M11_TheronCampaign* c;
    const char* off = getenv("FIRESTAFF_THERON_MACHINE");
    if (off && off[0] == '1') return 0;
    if (!spec->verifiedAssetPath || !spec->verifiedAssetPath[0] ||
        !spec->verifiedAssetMd5 || strlen(spec->verifiedAssetMd5) != 32)
        return 0;
    c = calloc(1, sizeof(*c));
    if (!c) return 0;
    if (!m11_theron_campaign_open_media(c, spec->verifiedAssetPath,
                                        spec->verifiedAssetMd5, spec->dataDir) ||
        !(c->shell = theron_dm1_shell_create(&c->disc))) {
        m11_theron_campaign_close(c);
        return 0;
    }
    m11_theron_campaign_open_save(c, spec->savePath);
    c->presentationMode = spec->presentationMode;
    c->presentationWidth = spec->presentationWidth;
    c->presentationHeight = spec->presentationHeight;
    c->fontScale = spec->fontScale;
    c->rendererBackend = spec->rendererBackend;
    c->debugStartup = spec->debugStartup;
    c->launcherOptions = spec->launcherOptions;
    c->launcherOptionsBound = spec->launcherOptionsBound;
    c->directCliLaunch = state->directCliLaunch;
    c->nativeMouse = state->theronNativeMouseRequested;
    M11_GameView_Shutdown(state);
    M11_GameView_Init(state);
    m11_theron_campaign_show_shell(state, c);
    theron_dm1_shell_start(c->shell, THERON_DM1_SHELL_BOOT, 0);
    return 1;
}

/* --- Dungeon ---------------------------------------------------------- */

/* The original enters every dungeon with Theron already in the party.  His
 * mirror stands where the party can never walk, so take him from it with the
 * party moved there for the moment. */
static int m11_theron_campaign_recruit(M11_GameViewState* state)
{
    struct PartyState_Compat* party = &state->world.party;
    int map = party->mapIndex, x = party->mapX, y = party->mapY;
    int direction = party->direction;
    int text = -1, ok;
    party->mapIndex = 0;
    party->mapX = 0;
    party->mapY = 0;
    party->direction = 1;
    ok = m11_party_square_mirror_text_string_index_pc34(state, &text) &&
         m11_recruit_dm1_front_mirror_text_string(state, text, 0) == 1 &&
         m11_dm1_source_commit_mirror_loadout(state, 0);
    party->mapIndex = map;
    party->mapX = x;
    party->mapY = y;
    party->direction = direction;
    if (!ok) return 0;
    party->champions[0].cell = (unsigned char)(direction & 3);
    party->champions[0].direction = (unsigned char)direction;
    party->champions[0].directionMaximumDamageReceived = (unsigned char)direction;
    party->activeChampionIndex = 0;
    (void)m11_dm1_spell_select_caster(state, 0);
    state->spellPanelOpen = 1;
    state->lastPartyMovementTick = state->world.gameTick;
    m11_c71_refresh_icon(state, 0);
    return 1;
}

static int m11_theron_campaign_skill_offset(int plane, int skill)
{
    return 14 + plane * 20 + skill;
}

/* Theron keeps what he learned; companions and objects stay behind. */
static void m11_theron_campaign_import(M11_GameViewState* state,
                                       const uint8_t* slot)
{
    struct ChampionState_Compat* champion = &state->world.party.champions[0];
    struct ChampionLifecycleState_Compat* life = &state->world.lifecycle.champions[0];
    DM1_ChampionSkillState skills;
    int i, p;
    int health = slot[1] | slot[2] << 8;
    int stamina = slot[3] | slot[4] << 8;
    int mana = slot[5] | slot[6] << 8;
    champion->hp.current = champion->hp.maximum = (unsigned short)health;
    champion->stamina.current = champion->stamina.maximum = (unsigned short)stamina;
    champion->mana.current = champion->mana.maximum = (unsigned short)mana;
    life->maxHealth = (int16_t)health;
    life->maxStamina = (int16_t)stamina;
    life->maxMana = (int16_t)mana;
    for (i = 0; i < LIFECYCLE_STAT_COUNT; ++i) {
        life->statistics[i][LIFECYCLE_STAT_CURRENT] = slot[7 + i];
        life->statistics[i][LIFECYCLE_STAT_MAXIMUM] = slot[7 + i];
        life->statistics[i][LIFECYCLE_STAT_MINIMUM] =
            i == LIFECYCLE_STAT_LUCK ? 10 : 30;
        if (i > LIFECYCLE_STAT_LUCK)
            champion->attributes[i - 1] = champion->attributeMaximums[i - 1] =
                slot[7 + i];
    }
    memset(&skills, 0, sizeof(skills));
    for (i = 0; i < LIFECYCLE_SKILL_COUNT; ++i) {
        uint32_t experience = 0;
        for (p = 0; p < 4; ++p)
            experience |= (uint32_t)slot[m11_theron_campaign_skill_offset(2 + p, i)]
                          << (8 * p);
        life->skills20[i].experience = (int32_t)experience;
        life->skills20[i].temporaryExperience = (int16_t)(
            slot[m11_theron_campaign_skill_offset(0, i)] |
            slot[m11_theron_campaign_skill_offset(1, i)] << 8);
        skills.skills[i].experience = experience;
    }
    for (i = 0; i < DM1_BASE_SKILL_COUNT; ++i) {
        champion->skillExperience[i] = skills.skills[i].experience;
        champion->skillLevels[i] = dm1_skill_get_level_policy(
            &skills, i, 1, NULL, DM1_SKILL_ACCUMULATOR_THERON);
    }
}

static void m11_theron_campaign_export(const M11_GameViewState* state,
                                       uint8_t* slot, int dungeon)
{
    const struct ChampionState_Compat* champion = &state->world.party.champions[0];
    const struct ChampionLifecycleState_Compat* life =
        &state->world.lifecycle.champions[0];
    int i, p;
    slot[0] |= (uint8_t)(1u << dungeon);
    slot[1] = (uint8_t)champion->hp.maximum;
    slot[2] = (uint8_t)(champion->hp.maximum >> 8);
    slot[3] = (uint8_t)champion->stamina.maximum;
    slot[4] = (uint8_t)(champion->stamina.maximum >> 8);
    slot[5] = (uint8_t)champion->mana.maximum;
    slot[6] = (uint8_t)(champion->mana.maximum >> 8);
    for (i = 0; i < LIFECYCLE_STAT_COUNT; ++i)
        slot[7 + i] = life->statistics[i][LIFECYCLE_STAT_MAXIMUM];
    for (i = 0; i < LIFECYCLE_SKILL_COUNT; ++i) {
        uint32_t experience = (uint32_t)life->skills20[i].experience;
        uint16_t temporary = (uint16_t)life->skills20[i].temporaryExperience;
        for (p = 0; p < 4; ++p)
            slot[m11_theron_campaign_skill_offset(2 + p, i)] =
                (uint8_t)(experience >> (8 * p));
        slot[m11_theron_campaign_skill_offset(0, i)] = (uint8_t)temporary;
        slot[m11_theron_campaign_skill_offset(1, i)] = (uint8_t)(temporary >> 8);
    }
}

static int m11_theron_campaign_dungeon(const M11_GameViewState* state)
{
    return state->theronCampaign
        ? ((const M11_TheronCampaign*)state->theronCampaign)->dungeon : -1;
}

static int m11_theron_campaign_publish(const M11_TheronCampaign* c, int dungeon)
{
    uint8_t *map = NULL, *art = NULL;
    size_t mapSize = 0, artSize = 0;
    int ok;
    asset_withdraw_built_files();
    ok = theron_dm1_build_dungeon(&c->disc, dungeon, &map, &mapSize) &&
         theron_dm1_build_graphics(&c->disc, dungeon, &art, &artSize) &&
         asset_publish_built_file(M11_THERON_DUNGEON_PATH, map, mapSize,
                                  M11_THERON_DUNGEON_RULES) &&
         asset_publish_built_file(M11_THERON_GRAPHICS_PATH, art, artSize,
                                  M11_THERON_GRAPHICS_RULES);
    free(map);
    free(art);
    return ok;
}

static int m11_theron_campaign_enter(M11_GameViewState* state, int dungeon)
{
    M11_TheronCampaign* c = m11_theron_campaign(state);
    M11_GameLaunchSpec spec;
    int ok;
    c->presentationMode = state->presentationMode;
    c->presentationWidth = state->presentationWidth;
    c->presentationHeight = state->presentationHeight;
    state->theronCampaign = NULL;
    M11_GameView_Shutdown(state);
    M11_GameView_Init(state);
    memset(&spec, 0, sizeof(spec));
    spec.title = "THERON'S QUEST";
    spec.gameId = "dm1";
    spec.sourceId = "dm1";
    spec.dataDir = "theron-dm1";
    spec.verifiedAssetPath = M11_THERON_GRAPHICS_PATH;
    spec.verifiedAssetMd5 = M11_THERON_GRAPHICS_RULES;
    spec.languageIndex = -1;
    spec.presentationMode = c->presentationMode;
    spec.presentationWidth = c->presentationWidth;
    spec.presentationHeight = c->presentationHeight;
    spec.fontScale = c->fontScale;
    spec.rendererBackend = c->rendererBackend;
    spec.debugStartup = c->debugStartup;
    spec.launcherOptions = c->launcherOptions;
    spec.launcherOptionsBound = c->launcherOptionsBound;
    spec.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    ok = m11_theron_campaign_publish(c, dungeon) &&
         m11_start_with_menu_newgame_policy(state, &spec, 1) &&
         m11_theron_campaign_recruit(state);
    /* The generic DM1 art-pack gate can downgrade Modern on reinit.
     * This campaign presents the authenticated converted Theron raster. */
    if (ok) {
        state->presentationMode = c->presentationMode;
        state->presentationWidth = c->presentationWidth;
        state->presentationHeight = c->presentationHeight;
    }
    state->theronCampaign = c;
    state->directCliLaunch = c->directCliLaunch;
    state->theronNativeMouseRequested = c->nativeMouse;
    if (!ok) {
        fprintf(stderr, "Theron: dungeon %d could not be started (%s, %s)\n",
                dungeon + 1, state->lastAction, state->lastOutcome);
        return 0;
    }
    c->phase = M11_THERON_PHASE_DUNGEON;
    c->exitReason = M11_THERON_EXIT_NONE;
    c->dungeon = dungeon;
    c->slot = theron_dm1_shell_slot(c->shell);
    if (dungeon != 0)
        m11_theron_campaign_import(state, theron_dm1_shell_save(c->shell) +
                                          c->slot * THERON_DM1_SAVE_SLOT_SIZE);
    c->screenReady = theron_dm1_build_screen(&c->disc, dungeon, &c->screen);
    (void)m11_theron_campaign_bind_rules(state);
    /* Theron joined before the campaign's own steps between levels applied. */
    for (int skill = 0; skill < CHAMPION_SKILL_COUNT; ++skill)
        state->world.party.champions[0].skillLevels[skill] =
            (unsigned short)F0848_LIFECYCLE_ComputeSkillLevelWithPolicy_Compat(
                &state->world.lifecycle.champions[0], skill, 1,
                DM1_SKILL_ACCUMULATOR_THERON);
    c->ambience = 0;
    c->fadeMs = 0;
    c->plateMap = -1;
    m11_theron_campaign_play(state, c, s_m11_theron_theme_track[dungeon], 0);
    m11_refresh_hash(state);
    return 1;
}

/* The campaign's rules and the monsters' own numbers, wherever the engine binds
 * an edition's.  A save may have replaced the world since. */
static int m11_theron_campaign_bind_rules(M11_GameViewState* state)
{
    const M11_TheronCampaign* c = m11_theron_campaign(state);
    if (!c) return 0;
    DM1_BindMeleeEdition_Compat(&state->world, DM1_MELEE_EDITION_THERON);
    state->world.dm1AttackClockBias = 0x80000000u;
    state->world.skillAccumulatorPolicy = DM1_SKILL_ACCUMULATOR_THERON;
    state->world.pc34F0306FirstOperandFirst = DM1_F0306_ORDER_THERON;
    (void)F0730F_TIMELINE_UseTheronOrder_Compat(&state->world.timeline);
    /* A plate's or a lever's event has priority 0 whatever it does (0x4F62). */
    if (state->world.dungeon) state->world.dungeon->dm1SensorF0268PriorityByEffect = 0;
    state->world.theronSquareMemory = c->screenReady ? c->screen.squareMemory : NULL;
    state->world.theronActiveCells = c->screenReady ? c->screen.activeCells : NULL;
    if (!c->screenReady) return 1;
    memcpy(state->world.editionCreatureRanges, c->screen.creatureRanges,
           sizeof(state->world.editionCreatureRanges));
    memcpy(state->world.editionCreatureProperties, c->screen.creatureProperties,
           sizeof(state->world.editionCreatureProperties));
    return 1;
}

static void m11_theron_campaign_leave(M11_GameViewState* state)
{
    M11_TheronCampaign* c = m11_theron_campaign(state);
    TheronDm1ShellEntry entry = THERON_DM1_SHELL_RETURNED;
    state->world.theronSquareMemory = NULL;
    state->world.theronActiveCells = NULL;
    c->presentationMode = state->presentationMode;
    c->presentationWidth = state->presentationWidth;
    c->presentationHeight = state->presentationHeight;
    if (c->exitReason == M11_THERON_EXIT_WON) {
        /* A save marks only the first six dungeons as done.  The story ends
         * after the seventh, and loading the file offers that dungeon again. */
        if (c->dungeon < 6) {
            uint8_t save[THERON_DM1_SAVE_SIZE];
            memcpy(save, theron_dm1_shell_save(c->shell), sizeof(save));
            m11_theron_campaign_export(
                state, save + c->slot * THERON_DM1_SAVE_SLOT_SIZE, c->dungeon);
            theron_dm1_shell_set_save(c->shell, save);
            m11_theron_campaign_store(c);
        }
        entry = c->dungeon == 6 ? THERON_DM1_SHELL_ENDING
                                : THERON_DM1_SHELL_QUEST_ITEM;
    }
    state->theronCampaign = NULL;
    M11_GameView_Shutdown(state);
    M11_GameView_Init(state);
    asset_withdraw_built_files();
    m11_theron_campaign_show_shell(state, c);
    theron_dm1_shell_start(c->shell, entry, c->dungeon);
}

/* The dungeon's end sensor fired.  1 when the campaign takes care of it. */
static int m11_theron_campaign_game_won(M11_GameViewState* state)
{
    M11_TheronCampaign* c = m11_theron_campaign(state);
    if (!c) return 0;
    if (state->world.party.championCount > 0 &&
        state->world.party.champions[0].present &&
        state->world.party.champions[0].hp.current > 0) {
        c->exitReason = M11_THERON_EXIT_WON;
        return 1;
    }
    /* The original turns the party away while Theron is dead. */
    state->world.gameWon = 0;
    dm1_v1_text_set_game_time(&state->dm1V1TextMessage,
                              (long)state->world.gameTick);
    dm1_v1_text_print_linefeed(&state->dm1V1TextMessage);
    dm1_v1_text_print_message(&state->dm1V1TextMessage, 15,
                              "GO AWAY AND RESURRECT THERON");
    m11_theron_jp_say(state, M11_COLOR_CYAN, -1, THERON_DM1_JP_THERON_IS_DEAD, -1, -1);
    return 1;
}

static int m11_theron_campaign_party_dead(M11_GameViewState* state)
{
    M11_TheronCampaign* c = m11_theron_campaign(state);
    if (!c) return 0;
    c->exitReason = M11_THERON_EXIT_DEAD;
    return 1;
}

/* --- Host entry points ------------------------------------------------ */

static unsigned int m11_theron_campaign_button(M12_MenuInput input)
{
    switch (input) {
        case M12_MENU_INPUT_UP: return THERON_DM1_BUTTON_UP;
        case M12_MENU_INPUT_DOWN: return THERON_DM1_BUTTON_DOWN;
        case M12_MENU_INPUT_LEFT:
        case M12_MENU_INPUT_STRAFE_LEFT: return THERON_DM1_BUTTON_LEFT;
        case M12_MENU_INPUT_RIGHT:
        case M12_MENU_INPUT_STRAFE_RIGHT: return THERON_DM1_BUTTON_RIGHT;
        case M12_MENU_INPUT_ACCEPT:
            return THERON_DM1_BUTTON_I | THERON_DM1_BUTTON_RUN;
        case M12_MENU_INPUT_ACTION: return THERON_DM1_BUTTON_I;
        default: return 0;
    }
}

static void m11_theron_campaign_press(M11_TheronCampaign* c, unsigned int button)
{
    if (button && c->queueCount < (int)sizeof(c->queue))
        c->queue[c->queueCount++] = (unsigned char)button;
}

static M11_GameInputResult m11_theron_campaign_input(M11_GameViewState* state,
                                                     M12_MenuInput input)
{
    M11_TheronCampaign* c = m11_theron_campaign(state);
    if (input == M12_MENU_INPUT_BACK) {
        if (!theron_dm1_shell_menu_open(c->shell))
            return M11_GAME_INPUT_RETURN_TO_MENU;
        m11_theron_campaign_press(c, THERON_DM1_BUTTON_II);
        return M11_GAME_INPUT_IGNORED;
    }
    m11_theron_campaign_press(c, m11_theron_campaign_button(input));
    return M11_GAME_INPUT_IGNORED;
}

static M11_GameInputResult m11_theron_campaign_click(M11_GameViewState* state,
                                                     int x, int y)
{
    theron_dm1_shell_point(m11_theron_campaign(state)->shell, x, y);
    return M11_GAME_INPUT_IGNORED;
}

/* One host tick.  In the scenes `elapsedMs` milliseconds went by. */
static M11_GameInputResult m11_theron_campaign_advance(M11_GameViewState* state,
                                                       uint32_t elapsedMs)
{
    M11_TheronCampaign* c = m11_theron_campaign(state);
    int track, frames = 0;
    if (c->phase == M11_THERON_PHASE_DUNGEON) {
        /* The program stands still until the music has faded ($4481). */
        if (M11_Audio_CddaSounding(&state->audioState) &&
            !m11_theron_campaign_fade(state, c)) return M11_GAME_INPUT_REDRAW;
        m11_theron_campaign_leave(state);
        return M11_GAME_INPUT_REDRAW;
    }
    c->clock += elapsedMs * 60u;
    while (c->clock >= 1000u) {
        TheronDm1ShellStatus status;
        c->clock -= 1000u;
        ++frames;
        if (c->heldFrames > 0) {
            if (--c->heldFrames <= 2) c->held = 0;
        } else if (c->queueCount) {
            c->held = c->queue[0];
            memmove(c->queue, c->queue + 1, (size_t)--c->queueCount);
            c->heldFrames = 5;
        }
        theron_dm1_shell_set_music_playing(
            c->shell, M11_Audio_CddaSounding(&state->audioState));
        status = theron_dm1_shell_tick(c->shell, c->held);
        if (theron_dm1_shell_take_save_changed(c->shell))
            m11_theron_campaign_store(c);
        track = theron_dm1_shell_take_music(c->shell);
        if (track >= 0) m11_theron_campaign_play(state, c, track, 0);
        if (status == THERON_DM1_SHELL_START_DUNGEON) {
            if (!m11_theron_campaign_enter(state, theron_dm1_shell_dungeon(c->shell)))
                return M11_GAME_INPUT_RETURN_TO_MENU;
            return M11_GAME_INPUT_REDRAW;
        }
        if (status == THERON_DM1_SHELL_FAILED) {
            fprintf(stderr, "Theron: a scene could not be read (script $%04x)\n",
                    theron_dm1_shell_script_address(c->shell));
            return M11_GAME_INPUT_RETURN_TO_MENU;
        }
        if (status == THERON_DM1_SHELL_FINISHED)
            theron_dm1_shell_start(c->shell, THERON_DM1_SHELL_BOOT, 0);
    }
    return frames ? M11_GAME_INPUT_REDRAW : M11_GAME_INPUT_IGNORED;
}

int M11_GameView_GetTheronCampaignFrame(const M11_GameViewState* state,
                                        const unsigned char** outRgba,
                                        int* outWidth, int* outHeight)
{
    M11_TheronCampaign* c = m11_theron_campaign(state);
    if (!c || c->phase != M11_THERON_PHASE_SHELL) return 0;
    if (outRgba) {
        theron_dm1_shell_render_rgba(c->shell, c->rgba);
        *outRgba = c->rgba;
    }
    if (outWidth) *outWidth = THERON_DM1_SHELL_WIDTH;
    if (outHeight) *outHeight = THERON_DM1_SHELL_HEIGHT;
    return 1;
}

int M11_GameView_TheronCampaignActive(const M11_GameViewState* state)
{
    return m11_theron_campaign(state) != NULL;
}

static int m11_theron_jp(const M11_GameViewState* state)
{
    const M11_TheronCampaign* c = m11_theron_campaign(state);
    return c && c->phase == M11_THERON_PHASE_DUNGEON && c->disc.edition == THERON_DM1_EDITION_JP;
}

/* The native JP text pool is borrowed from the original disc. */
static int m11_theron_campaign_jp_text(const M11_GameViewState* state,
    int index, const uint8_t** text, size_t* length)
{
    M11_TheronCampaign* c = m11_theron_campaign(state);
    if (!c || c->disc.edition != THERON_DM1_EDITION_JP ||
        c->phase != M11_THERON_PHASE_DUNGEON || index < 0) return 0;
    if (!c->jpTextPool.records || c->jpTextDungeon != c->dungeon) {
        if (!theron_dm1_jp_text_pool(&c->disc, c->dungeon, &c->jpTextPool)) return 0;
        c->jpTextDungeon = c->dungeon;
    }
    return theron_dm1_jp_text(&c->jpTextPool, (unsigned)index, text, length);
}

/* Draw one line of Japanese text. The host
 * viewport can be smaller than the original JP surface. Use bounded
 * nearest-neighbour scaling to keep a complete source line on the surface. */
static int m11_theron_campaign_jp_line(const M11_TheronCampaign* c,
    const uint8_t* text, size_t length, int* cells,
    unsigned char* pixels, int width, int height, int x, int y,
    int cellSize, unsigned char color)
{
    return c && theron_jp_font_draw_line(text, length,
        cells, pixels, width, height, x, y, cellSize, color);
}

/* Source line breaks remain intact. Bounds are checked before any writes. */
static int m11_theron_campaign_jp_lines(const M11_TheronCampaign* c,
    const uint8_t* text, size_t length, size_t starts[4], size_t ends[4],
    int cells[4], int* lineCount, int* maxCells)
{
    int lines = 0, maximum = 0;
    for (size_t p = 0u; p < length;) {
        if (lines >= 4) return 0;
        starts[lines] = p;
        while (p < length && text[p] != '\n') ++p;
        ends[lines] = p;
        if (!m11_theron_campaign_jp_line(c, text + starts[lines],
                p - starts[lines], &cells[lines], NULL, 0, 0, 0, 0, 16, 0))
            return 0;
        if (cells[lines] > maximum) maximum = cells[lines];
        ++lines;
        if (p < length) ++p;
    }
    if (!lines || !maximum) return 0;
    *lineCount = lines;
    *maxCells = maximum;
    return 1;
}

static int m11_theron_campaign_draw_jp_wall_text(const M11_GameViewState* state,
    int index, unsigned char* pixels, int width, int height)
{
    M11_TheronCampaign* c = m11_theron_campaign(state);
    const uint8_t* text;
    size_t length, starts[4], ends[4];
    int cells[4], lines, maxCells;
    if (!pixels || !m11_theron_campaign_jp_text(state, index, &text, &length) ||
        !m11_theron_campaign_jp_lines(c, text, length, starts, ends, cells,
                                      &lines, &maxCells)) return 0;
    if (maxCells > 14 ||
        !m11_restore_dm1_f0107_inscription_wall_patch(state, pixels, width, height))
        return 0;
    /* Dark letters with a light edge below and to the right, lines 17 apart. */
    for (int pass = 1; pass >= 0; --pass)
        for (int line = 0; line < lines; ++line) {
            int n = 0;
            (void)m11_theron_campaign_jp_line(c, text + starts[line],
                ends[line] - starts[line], &n, pixels, width, height,
                M11_VIEWPORT_X + 111 - 8 * cells[line] + pass,
                M11_VIEWPORT_Y + 64 - 17 * lines / 2 + 17 * line + pass, 16,
                pass ? M11_COLOR_WHITE : 12u);
        }
    return 1;
}

/* Resolve the same action-hand or eye-held scroll selected by F0341. */
static int m11_theron_campaign_jp_scroll_text(const M11_GameViewState* state,
    const uint8_t** text, size_t* length)
{
    int owner;
    unsigned short thing;
    const struct DungeonThings_Compat* things;
    if (!state || !m11_theron_campaign(state) ||
        (owner = m11_inventory_champion_index(state)) < 0 ||
        owner >= CHAMPION_MAX_PARTY || !state->world.party.champions[owner].present)
        return 0;
    if (state->v1ScrollPanelActive && state->v1ScrollPanelThing != THING_NONE &&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state) == state->v1ScrollPanelThing)
        thing = state->v1ScrollPanelThing;
    else thing = m11_get_action_hand_thing(&state->world.party.champions[owner]);
    things = state->world.things;
    if (thing == THING_NONE || thing == THING_ENDOFLIST ||
        THING_GET_TYPE(thing) != THING_TYPE_SCROLL || !things || !things->scrolls ||
        THING_GET_INDEX(thing) >= things->scrollCount) return 0;
    return m11_theron_campaign_jp_text(state,
        things->scrolls[THING_GET_INDEX(thing)].textStringThingIndex, text, length);
}

static int m11_theron_campaign_draw_jp_scroll(const M11_GameViewState* state,
    const uint8_t* text, size_t length, unsigned char* pixels, int width,
    int height, unsigned char color)
{
    M11_TheronCampaign* c = m11_theron_campaign(state);
    size_t starts[4], ends[4];
    int cells[4], lines, maxCells;
    if (!m11_theron_campaign_jp_lines(c, text, length, starts, ends, cells,
                                     &lines, &maxCells) || maxCells > 7) return 0;
    /* Lines 18 apart about (160,127) on the screen; the page is drawn 15
     * lines higher.  The original's longest scrolls are three lines of seven. */
    for (int line = 0; line < lines; ++line) {
        int n = 0;
        (void)m11_theron_campaign_jp_line(c, text + starts[line],
            ends[line] - starts[line], &n, pixels, width, height,
            160 - 8 * cells[line], 112 - 9 * (lines - 1) + 18 * line, 16, color);
    }
    return 1;
}

/* --- Messages of the Japanese edition ($5DEF) ------------------------- */

static void m11_theron_jp_begin(M11_TheronCampaign* c, const M11_GameViewState* state,
                                unsigned char colour)
{
    c->jpMessageLength = 0u;
    c->jpMessageColour = colour;
    c->jpMessageTick = (uint32_t)state->world.gameTick;
    c->jpMessageDungeon = c->dungeon;
}

static void m11_theron_jp_add(M11_TheronCampaign* c, const uint8_t* text, size_t length)
{
    if (length > sizeof(c->jpMessage) - c->jpMessageLength) return;
    memcpy(c->jpMessage + c->jpMessageLength, text, length);
    c->jpMessageLength += length;
}

/* A hero's name (unless -1) and up to three of the program's words. */
static void m11_theron_jp_say(M11_GameViewState* state, unsigned char colour, int hero,
                              int first, int second, int third)
{
    M11_TheronCampaign* c = m11_theron_campaign(state);
    const int words[3] = { first, second, third };
    const uint8_t* text;
    size_t length;
    int i;
    if (!m11_theron_jp(state)) return;
    m11_theron_jp_begin(c, state, colour);
    if (hero >= 0 && hero < CHAMPION_MAX_PARTY) {
        char name[16];
        m11_format_champion_name(state->world.party.champions[hero].name, name, sizeof(name));
        m11_theron_jp_add(c, (const uint8_t*)name, strlen(name));
    }
    for (i = 0; i < 3; ++i)
        if (words[i] >= 0 && theron_dm1_jp_word(&c->disc, c->dungeon, (TheronDm1JpWord)words[i],
                                               &text, &length))
            m11_theron_jp_add(c, text, length);
}

/* $D825: only the reason, without the hero's name. */
static void m11_theron_campaign_say_failure(M11_GameViewState* state, int reason)
{
    m11_theron_jp_say(state, M11_COLOR_CYAN, -1,
        reason == SPELL_FAILURE_NEEDS_MORE_PRACTICE ? THERON_DM1_JP_NEEDS_PRACTICE
        : reason == SPELL_FAILURE_NEEDS_FLASK_IN_HAND ? THERON_DM1_JP_NEEDS_FLASK
        : THERON_DM1_JP_MEANINGLESS, -1, -1);
}

/* $C2B7: one letter, for heads or tails. */
static void m11_theron_campaign_say_coin(M11_GameViewState* state, int heads)
{
    m11_theron_jp_say(state, M11_COLOR_CYAN, -1,
                      heads ? THERON_DM1_JP_HEADS : THERON_DM1_JP_TAILS, -1, -1);
}

/* $D1E2 */
static void m11_theron_campaign_say_level(M11_GameViewState* state, int hero, int skill)
{
    m11_theron_jp_say(state, (unsigned char)DM1_ChampionColor[hero], hero, THERON_DM1_JP_OF,
                      THERON_DM1_JP_FIGHTER + skill, THERON_DM1_JP_LEVEL_GAINED);
}

/* $CE2E */
static void m11_theron_campaign_say_resurrected(M11_GameViewState* state, int hero)
{
    m11_theron_jp_say(state, (unsigned char)DM1_ChampionColor[hero], hero,
                      THERON_DM1_JP_RESURRECTED, -1, -1);
}

/* A text of the dungeon ($C4DD). */
static int m11_theron_campaign_print_jp_message(M11_GameViewState* state, int index)
{
    M11_TheronCampaign* c = m11_theron_campaign(state);
    const uint8_t* text;
    size_t length;
    if (!state || !state->world.things || !state->world.things->textStrings ||
        index < 0 || index >= state->world.things->textStringCount ||
        !state->world.things->textStrings[index].visible ||
        !m11_theron_campaign_jp_text(state, index, &text, &length)) return 0;
    while (length && text[length - 1] == '\n') --length;
    if (!length || theron_jp_font_draw_text(text, length, NULL, 0, 0, 0, 0, 0) < 0) return 0;
    m11_theron_jp_begin(c, state, M11_COLOR_WHITE);
    m11_theron_jp_add(c, text, length);
    return 1;
}

/* --- Screen ----------------------------------------------------------- */

/* The original has Dungeon Master's panels at other places: the view is seven
 * lines lower, the status boxes are wider, and the spells and actions sit
 * higher.  The engine draws its own page; this moves the parts and gives them
 * the original's palette.  M11_GameView_TheronPointer does the reverse. */
enum { M11_THERON_BOX = 72, M11_THERON_FIGURES = 288, M11_THERON_JP_LINE = 16 };

/* The Japanese edition has a line of tall letters above the view and another
 * below it, so that the view and the arrows sit eight lines lower still. */
static int m11_theron_view_down(const M11_GameViewState* state)
{
    return m11_theron_jp(state) ? 15 : 7;
}

static void m11_theron_move(unsigned char* to, const unsigned char* from,
                            int x, int y, int w, int h, int toX, int toY)
{
    int row;
    for (row = 0; row < h; ++row) {
        memcpy(to + (toY + row) * 320 + toX, from + (y + row) * 320 + x, (size_t)w);
    }
}

/* Names: orange for the leader, light grey for the others. */
static void m11_theron_name_colours(unsigned char* page, int x, int y, int w, int h)
{
    int row, col;
    for (row = y; row < y + h; ++row) {
        for (col = x; col < x + w; ++col) {
            unsigned char* at = &page[row * 320 + col];
            if (*at == 9u) *at = 13u;
            else if (*at == 11u) *at = 9u;
        }
    }
}

static void m11_theron_status_box(const M11_GameViewState* state, unsigned char* to,
                                  const unsigned char* from, int slot)
{
    const struct ChampionState_Compat* hero = &state->world.party.champions[slot];
    const long now[3] = { hero->hp.current, hero->stamina.current, hero->mana.current };
    const long most[3] = { hero->hp.maximum, hero->stamina.maximum, hero->mana.maximum };
    /* Three lamps, where Dungeon Master frames the box: the shield against
     * fire, the one against spells, and the party's or the hero's own. */
    const int shields[3] = { state->world.magic.fireShieldDefense,
                             state->world.magic.spellShieldDefense,
                             state->world.magic.partyShieldDefense ||
                                 state->world.lifecycle.champions[slot].shieldDefense };
    static const unsigned char lamp[3] = { 6u, 4u, 14u };
    const int x = 69 * slot, toX = M11_THERON_BOX * slot;
    int i;
    if (from[28 * 320 + x + 66] == 0u) return;
    m11_fill_rect(to, 320, 200, toX, 0, 70, 29, 12u);
    m11_theron_move(to, from, x, 0, 43, 7, toX, 0);
    m11_theron_move(to, from, x + 1, 7, 43, 22, toX, 7);
    if (from[x + 1] == 12u) {
        /* A portrait instead of a name and hands. */
        m11_theron_move(to, from, x, 0, 42, 29, toX + 1, 0);
    }
    if (!hero->hp.current) {
        /* A fallen hero keeps the name; the skull stands five columns on. */
        m11_fill_rect(to, 320, 200, toX + 38, 0, 5, 7, 1u);
        m11_fill_rect(to, 320, 200, toX, 7, 44, 22, 12u);
        m11_theron_move(to, from, x + 39, 0, 26, 29, toX + 44, 0);
        m11_theron_name_colours(to, toX, 0, 43, 7);
        return;
    }
    for (i = 0; i < 3; ++i) {
        m11_draw_rect(to, 320, 200, toX + 43, 7 + 7 * i, 7, 6, 1u);
        if (shields[i]) m11_fill_rect(to, 320, 200, toX + 44, 8 + 7 * i, 5, 4, lamp[i]);
        /* No bar at all where Dungeon Master keeps one line. */
        if (now[i] * 25 >= most[i])
            m11_theron_move(to, from, x + 46 + 7 * i, 0, 3, 29, toX + 52 + 6 * i, 0);
    }
    /* A portrait, or the red strip of a blow, which has its own colours. */
    if (from[x + 1] == 12u || from[x + 1] == 8u) return;
    m11_theron_name_colours(to, toX, 0, 43, 7);
    /* The hand boxes are one column wider than Dungeon Master's. */
    for (i = 9; i < 27; ++i) {
        unsigned char* at = &to[320 * i + toX];
        at[20] = at[19];
        at[40] = at[39];
        if (i > 9 && i < 26) at[19] = at[39] = 12u;
    }
}

static void m11_theron_figures(const M11_GameViewState* state,
                               const TheronDm1Screen* screen, unsigned char* to)
{
    int slot, x, y;
    for (slot = 0; slot < state->world.party.championCount; ++slot) {
        const struct ChampionState_Compat* champion = &state->world.party.champions[slot];
        int cell = (champion->cell + 4 - state->world.party.direction) & 3;
        int turn = (champion->direction + 4 - state->world.party.direction) & 3;
        int left = M11_THERON_FIGURES + ((cell == 1 || cell == 2) ? 16 : 0);
        int top = cell >= 2 ? 16 : 0;
        if (!champion->present || !champion->hp.current ||
            state->dm1HeldChampionIconOrdinal == (unsigned int)cell + 1u) continue;
        for (y = 0; y < 16; ++y) {
            for (x = 0; x < 16; ++x) {
                int fx = x, fy = y, i;
                uint8_t colour;
                for (i = 0; i < turn; ++i) {
                    int swap = fx;
                    fx = fy;
                    fy = 15 - swap;
                }
                colour = screen->figure[fy * 16 + fx];
                to[(top + y) * 320 + left + x] = colour != 0xffu ? colour
                    : m11_c71_icon_invisible(state, slot) ? 1u
                    : (unsigned char)DM1_ChampionColor[slot];
            }
        }
    }
}

/* $4CB6: a blow's result, one or two lines higher than Dungeon Master's and
 * with yellow letters.  The Japanese edition has its own words and digits. */
static void m11_theron_blow(const M11_GameViewState* state, const M11_TheronCampaign* c,
                            unsigned char* to, const unsigned char* from)
{
    enum { TEXT = 97, UP = 2 };
    const int result = state->dm1ActionResultG0513;
    const int jp = m11_theron_jp(state);
    int x, y;
    const int size = result <= 15 ? 0 : result <= 40 ? 1 : 2;
    /* $4CFE: each size has its own picture and place. */
    static const int kLeft[3] = { 248, 240, 232 }, kTop[3] = { 76, 75, 75 };
    m11_fill_rect(to, 320, 200, 233, 75, 87, 45, 0u);
    for (y = 0; result > 0 && y < c->screen.stars[size].height; ++y) {
        for (x = 0; x < c->screen.stars[size].width && kLeft[size] + x < 320; ++x) {
            const unsigned char dot = c->screen.stars[size].pixels[y * 88 + x];
            if (dot != 0xffu) to[(kTop[size] + y) * 320 + kLeft[size] + x] = dot;
        }
    }
    for (y = TEXT - UP; y < TEXT - UP + 6; ++y) {
        unsigned char* row = &to[y * 320];
        if (result <= 0) {
            for (x = 233; x < 318 && !jp; ++x) {
                const unsigned char dot = from[(y + UP) * 320 + x + 2];
                row[x] = dot && dot != 10u ? M11_COLOR_YELLOW : 0u;
            }
        } else {
            const int digits = result < 10 ? 1 : result < 100 ? 2 : 3;
            const int left = 277 - 3 * digits;
            for (x = left; x < left + 6 * digits; ++x) {
                const unsigned char dot = from[(y + UP) * 320 + x];
                row[x - 3] = dot && dot != 10u && !jp ? M11_COLOR_YELLOW : 0u;
            }
            memset(row + left + 6 * digits - 3, 0, 3u);
        }
    }
    if (jp && result <= 0) {
        const uint8_t* text;
        size_t length;
        if (theron_dm1_jp_word(&c->disc, c->dungeon, result == -1 ? THERON_DM1_JP_CANNOT_REACH
                                   : THERON_DM1_JP_NO_AMMUNITION, &text, &length))
            (void)theron_jp_font_draw_text(text, length, to, 320, 200, result == -1 ? 243 : 251,
                                           90, M11_COLOR_YELLOW);
    } else if (jp) {
        char digits[8];
        const int count = snprintf(digits, sizeof(digits), "%d", result);
        (void)theron_jp_font_draw_text((const uint8_t*)digits, (size_t)count, to, 320, 200,
                                       274 - 5 * count, 90, M11_COLOR_YELLOW);
    }
}

/* The Japanese action list has taller rows ($4C60). */
static void m11_theron_jp_actions(const M11_GameViewState* state, const M11_TheronCampaign* c,
                                  unsigned char* to)
{
    unsigned char actions[3] = { 255u, 255u, 255u };
    const uint8_t* text;
    size_t length;
    int row;
    m11_fill_rect(to, 320, 200, 233, 74, 87, 58, 0u);
    (void)M11_GameView_GetActingActionIndices(state, actions);
    /* The frame ends below the last action. */
    for (row = 0; row < 3 && actions[row] != 255u; ++row) {
        m11_draw_rect(to, 320, 200, 233, 74 + 19 * row, 87, 20, M11_COLOR_CYAN);
        if (theron_dm1_jp_action(&c->disc, c->dungeon, actions[row], &text, &length))
            (void)theron_jp_font_draw_text(text, length, to, 320, 200, 236, 76 + 19 * row,
                                           M11_COLOR_CYAN);
    }
}

static void m11_theron_actions(const M11_GameViewState* state, const M11_TheronCampaign* c,
                               unsigned char* to, const unsigned char* from)
{
    const int jp = m11_theron_jp(state);
    int i, y;
    if (state->actingChampionOrdinal == 0u && !state->candidateMirrorPanelActive &&
        m11_dm1_action_result_visible(state)) {
        m11_theron_blow(state, c, to, from);
        return;
    }
    if (state->actingChampionOrdinal != 0u) {
        m11_theron_move(to, from, 233, 77, 87, 45, 233, 66);
        /* Names one column further in, choices five columns further out. */
        for (y = 67; y < 73; ++y) {
            memmove(&to[y * 320 + 235], &to[y * 320 + 234], 50);
        }
        if (jp) {
            m11_theron_jp_actions(state, c, to);
            return;
        }
        for (y = 75; y < 111; ++y) {
            unsigned char* row = &to[y * 320];
            if (row[240] == row[233] && row[300] == row[233]) continue;
            memmove(row + 234, row + 239, 80);
            memset(row + 314, 0, 5);
        }
        return;
    }
    for (i = 0; i < 4; ++i) {
        const int x = 233 + 22 * i;
        unsigned char colour = from[86 * 320 + x];
        int k = 0;
        if (!colour) continue;
        /* A thing without any action leaves the button switched off. */
        while (k < 256 && from[(96 + k / 16) * 320 + x + 2 + k % 16] == colour) ++k;
        if (k == 256) colour = (unsigned char)((colour & 15u) | THERON_DM1_DIM_LEVEL << 4);
        m11_fill_rect(to, 320, 200, x, 72 + jp, 20, 56, colour);
        if (k < 256) m11_theron_move(to, from, x + 2, 96, 16, 16, x + 3, 94);
    }
}

/* The object in hand, above the view. */
static void m11_theron_held_name(const M11_GameViewState* state, unsigned char* to)
{
    const unsigned short thing = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state);
    if (thing == THING_NONE || thing == THING_ENDOFLIST) return;
    /* No name over a scroll or chest that the eye looks at. */
    if (state->v1ScrollPanelActive ||
        (state->v1OpenChestOpenedByEye && state->v1OpenChestThing == thing)) return;
    if (m11_theron_jp(state)) {
        const int icon = dm1_v1_dungeon_get_object_icon_index_pc34(
            state->world.things, thing, state->world.party.direction);
        if (icon >= 0 && icon < 199 && state->theronJpObjectNamesValid) {
            const uint8_t* name = state->theronJpObjectNames[icon];
            size_t length = 0u;
            while (length < 64u && name[length]) ++length;
            (void)theron_jp_font_draw_text(name, length, to, 320, 200, 0, 32,
                state->v1ObjectDescriptionPanelActive ? M11_COLOR_SILVER : M11_COLOR_CYAN);
        }
    } else if (!state->v1ObjectDescriptionPanelActive && state->originalFontAvailable) {
        char name[64];
        if (DM1_V1_M11Runtime_GetLeaderHandObjectNamePc34Compat(state, name, sizeof(name)))
            (void)m11_draw_dm1_pc34_interface_text(&state->originalFont, to, 320, 200, 0, 37,
                                                   name, M11_COLOR_CYAN, 0u);
    }
}

/* What the eye tells about the object in hand ($C463-$C638). */
static void m11_theron_jp_object_notes(const M11_GameViewState* state,
                                       const M11_TheronCampaign* c, unsigned char* to)
{
    const struct DungeonThings_Compat* things = state->world.things;
    const unsigned short thing = state->v1ObjectDescriptionThing;
    const int type = THING_GET_TYPE(thing), index = THING_GET_INDEX(thing);
    const int icon = state->v1ObjectDescriptionIconIndex;
    int notes[4] = { -1, -1, -1, -1 };
    int alone[2] = { -1, -1 };
    uint8_t line[96];
    size_t used, length;
    const uint8_t* text;
    char weight[16];
    int y = 132, i, tenths = 0, written;
    if (!state->v1ObjectDescriptionPanelActive || !things || thing == THING_NONE ||
        thing == THING_ENDOFLIST) return;
    if (type == THING_TYPE_WEAPON && things->weapons && index < things->weaponCount) {
        const struct DungeonWeapon_Compat* weapon = &things->weapons[index];
        if (icon >= 4 && icon <= 7 && !weapon->chargeCount) alone[0] = THERON_DM1_JP_BURNT_OUT;
        if (weapon->poisoned) notes[1] = THERON_DM1_JP_POISONED;
        if (weapon->broken) notes[2] = THERON_DM1_JP_BROKEN;
        if (weapon->cursed) notes[3] = THERON_DM1_JP_CURSED;
    } else if (type == THING_TYPE_ARMOUR && things->armours && index < things->armourCount) {
        if (things->armours[index].broken) notes[2] = THERON_DM1_JP_BROKEN;
        if (things->armours[index].cursed) notes[3] = THERON_DM1_JP_CURSED;
    } else if (type == THING_TYPE_JUNK && icon >= 0 && icon <= 3) {
        /* The program puts the direction after the verb. */
        alone[0] = THERON_DM1_JP_FACING;
        alone[1] = THERON_DM1_JP_NORTH + icon;
    } else if (type == THING_TYPE_JUNK && (icon == 8 || icon == 9) && things->junks &&
               index < things->junkCount) {
        const int charge = things->junks[index].chargeCount;
        alone[0] = THERON_DM1_JP_EMPTY + (charge > 3 ? 3 : charge);
    } else if (m11_allowed_slots_for_state_thing(state, thing) & 1u) {
        notes[0] = THERON_DM1_JP_EDIBLE;
    }
    for (used = 0u, i = 0; i < 2; ++i) {
        if (alone[i] >= 0 && theron_dm1_jp_word(&c->disc, c->dungeon, (TheronDm1JpWord)alone[i],
                                                &text, &length) && used + length <= sizeof(line)) {
            memcpy(line + used, text, length);
            used += length;
        }
    }
    if (used) {
        (void)theron_jp_font_draw_text(line, used, to, 320, 200, 105, y, M11_COLOR_SILVER);
        y += 17;
    }
    line[0] = '(';
    for (used = 1u, i = 0; i < 4; ++i) {
        if (notes[i] >= 0 && theron_dm1_jp_word(&c->disc, c->dungeon, (TheronDm1JpWord)notes[i],
                                                &text, &length) && used + length < sizeof(line)) {
            memcpy(line + used, text, length);
            used += length;
        }
    }
    if (used > 1u) {
        line[used++] = ')';
        (void)theron_jp_font_draw_text(line, used, to, 320, 200, 105, y, M11_COLOR_SILVER);
        y += 17;
    }
    if (!dm1_v1_dungeon_get_object_weight_f0140_pc34(things, thing, &tenths)) return;
    written = snprintf(weight, sizeof(weight), "%d.%d", tenths / 10, tenths % 10);
    if (tenths < 0 || written < 0 || !theron_dm1_jp_word(&c->disc, c->dungeon,
            THERON_DM1_JP_WEIGHT, &text, &length) ||
        length + (size_t)written + 8u > sizeof(line)) return;
    memcpy(line, text, length);
    used = length;
    memcpy(line + used, weight, (size_t)written);
    used += (size_t)written;
    if (theron_dm1_jp_word(&c->disc, c->dungeon, THERON_DM1_JP_KILOGRAMS, &text, &length) &&
        used + length <= sizeof(line)) {
        memcpy(line + used, text, length);
        used += length;
    }
    (void)theron_jp_font_draw_text(line, used, to, 320, 200, 105, y, M11_COLOR_SILVER);
}

/* One line below the view.  The original shows only the end of a text that is
 * too wide for it; here the parts follow each other. */
static void m11_theron_jp_message(const M11_GameViewState* state, const M11_TheronCampaign* c,
                                  unsigned char* to, const unsigned char* from)
{
    const uint32_t age = (uint32_t)state->world.gameTick - c->jpMessageTick;
    size_t start = 0u, end = 0u, at = 0u, starts[4] = { 0u, 0u, 0u, 0u };
    int parts = 1, part;
    if (!c->jpMessageLength || c->jpMessageDungeon != c->dungeon ||
        age >= DM1_V1_MESSAGE_ROW_EXPIRATION_TICKS) {
        /* Firestaff's own messages, in the small letters. */
        m11_theron_move(to, from, 0, 200 - M11_THERON_JP_LINE, 320, M11_THERON_JP_LINE,
                        0, 200 - M11_THERON_JP_LINE);
        return;
    }
    while (at < c->jpMessageLength && parts < 4) {
        const size_t next = at + ((c->jpMessage[at] & 0x80u) ? 2u : 1u);
        if (theron_jp_font_draw_text(c->jpMessage + start, next - start, NULL, 0, 0, 0, 0, 0) >
            320) {
            start = at;
            starts[parts++] = at;
        }
        at = next;
    }
    part = (int)(age * (uint32_t)parts / DM1_V1_MESSAGE_ROW_EXPIRATION_TICKS);
    start = starts[part];
    end = part + 1 < parts ? starts[part + 1] : c->jpMessageLength;
    (void)theron_jp_font_draw_text(c->jpMessage + start, end - start, to, 320, 200, 0,
                                   200 - M11_THERON_JP_LINE, c->jpMessageColour);
}

/* Sleep and PAUSE: a black view with one line, and every panel darkened but
 * the figures ($4E13-$4E31, Japanese edition the same place). */
static void m11_theron_asleep(const M11_GameViewState* state, const M11_TheronCampaign* c,
                              unsigned char* to)
{
    enum { LEFT = 93, CYAN = 4 };
    const int down = m11_theron_view_down(state), top = 33 + down + 69;
    int x, y;
    m11_fill_rect(to, 320, 200, 0, 33 + down, 224, 136, 0u);
    for (y = 32; y < 169 + down; ++y)
        for (x = 233; x < 320; ++x)
            to[y * 320 + x] = (unsigned char)((to[y * 320 + x] & 15u) |
                                              THERON_DM1_DIM_LEVEL << 4);
    if (c->disc.edition == THERON_DM1_EDITION_JP) {
        static const uint8_t pause[] = { 0x83, 0x7c, 0x81, 0x5b, 0x83, 0x59 };
        static const uint8_t sleep[] = { 'Z', 'Z', 'Z', '.', '.', '.' };
        (void)theron_jp_font_draw_text(state->resting ? sleep : pause, 6, to, 320, 200,
                                       LEFT, top, CYAN);
    } else {
        const char* source = state->resting ? M11_DM1_PRESENTED("WAKE UP")
                                            : M11_DM1_PRESENTED("GAME FROZEN");
        const char* text = m11_translate_for_state(state, source);
        const char* at;
        /* The original font has no accented or non-Latin letters. */
        for (at = text; *at; ++at)
            if ((unsigned char)*at >= 0x80u) {
                text = source;
                break;
            }
        if (state->originalFontAvailable)
            (void)m11_draw_dm1_pc34_interface_text(&state->originalFont, to, 320, 200,
                                                   LEFT, top + 4, text, CYAN, 0u);
    }
}

/* Modern shows rendered pictures of the things in the hands and the pack.
 * Their numbers are Dungeon Master's. The icons are remembered where
 * the engine drew them, and found again once the layout has moved them. */
static struct {
    int icon, x, y, action;
    unsigned char pixels[16 * 16];
} s_m11_theron_icons[64];
static int s_m11_theron_icon_count;

/* The program draws nearly every thing as Dungeon Master does. These numbers it
 * gives to things of its own, which have their own pictures: the Retaliator,
 * the Shield Defiant, the Soul Cage, the four pieces of the Taza armour and
 * Sarmon's bones. */
static int m11_theron_picture_number(int icon)
{
    const int own = icon == 41 || icon == 110 || icon == 124 || icon == 140 || icon == 141 ||
                    icon == 142 || icon == 146 || icon == 194;
    return own ? icon + M11_MODERN_THERON_ITEM : icon;
}

static void m11_theron_note_icon(const M11_GameViewState* state, const unsigned char* page,
                                 int width, int height, int icon, int x, int y,
                                 int action)
{
    int row;
    /* Numbers from 200 on are empty hands and slots. */
    if (state->presentationMode != M12_PRESENTATION_V22_MODERN || icon < 0 || icon >= 200 ||
        width != 320 || height != 200 || x < 0 || y < 0 || x > 304 || y > 184 ||
        s_m11_theron_icon_count == (int)(sizeof(s_m11_theron_icons) /
                                         sizeof(s_m11_theron_icons[0]))) return;
    s_m11_theron_icons[s_m11_theron_icon_count].icon = m11_theron_picture_number(icon);
    s_m11_theron_icons[s_m11_theron_icon_count].x = x;
    s_m11_theron_icons[s_m11_theron_icon_count].y = y;
    s_m11_theron_icons[s_m11_theron_icon_count].action = action;
    for (row = 0; row < 16; ++row)
        memcpy(&s_m11_theron_icons[s_m11_theron_icon_count].pixels[16 * row],
               page + (y + row) * width + x, 16u);
    ++s_m11_theron_icon_count;
}

static void m11_theron_show_icons(const M11_GameViewState* state, const unsigned char* to)
{
    const int down = m11_theron_view_down(state);
    int i, k;
    for (i = 0; i < s_m11_theron_icon_count; ++i) {
        const unsigned char* pixels = s_m11_theron_icons[i].pixels;
        int x = s_m11_theron_icons[i].x, y = s_m11_theron_icons[i].y, bank;
        unsigned char ground[16 * 16];
        if (y < 29) x = M11_THERON_BOX * (x / 69) + x % 69 - 1;
        else if (x < 224) y += down;
        else if (y == 96) { ++x; y -= 2; }
        else continue;
        if (x < 0 || x > 304 || y > 184) continue;
        bank = to[y * 320 + x] & 0xf0;
        for (k = 0; k < 256; ++k)
            if (to[(y + k / 16) * 320 + x + k % 16] != ((pixels[k] & 15u) | (unsigned)bank)) break;
        if (k < 256) continue;
        if (s_m11_theron_icons[i].action) {
            static unsigned char page[320 * 200];
            for (k = 0; k < 16; ++k)
                memcpy(page + (y + k) * 320 + x, pixels + 16 * k, 16u);
            m11_modern_page_note_shape(page, 320, 200, s_m11_theron_icons[i].icon, x, y);
            continue;
        }
        memset(ground, 12 | bank, sizeof(ground));
        M11_ModernNoteIconOn(to + y * 320 + x, 320, s_m11_theron_icons[i].icon, x, y, ground);
    }
    s_m11_theron_icon_count = 0;
}

static void m11_theron_layout(const M11_GameViewState* state, M11_TheronCampaign* c,
                              unsigned char* to)
{
    static uint8_t rgb[256][3];
    const unsigned char* from = c->page;
    const int down = m11_theron_view_down(state), jp = m11_theron_jp(state);
    /* Lines that were measured in the American sheet. */
    unsigned char* const sheet = to + (jp ? 8 * 320 : 0);
    int i, x, y;
    for (i = 0; i <= THERON_DM1_LIGHT_LEVELS; ++i) {
        memcpy(rgb[16 * i], c->screen.rgb[i], sizeof(c->screen.rgb[i]));
    }
    (void)M11_Render_SetIndexedPaletteRgb8(rgb);
    memset(to, 0, 320u * 200u);
    if (jp) m11_theron_jp_message(state, c, to, from);
    else {
        /* Four lines of messages, six points apart instead of seven. */
        for (i = 0; i < 4; ++i) m11_theron_move(to, from, 0, 173 + 7 * i, 320, 6, 0, 176 + 6 * i);
    }
    m11_theron_held_name(state, to);
    m11_theron_move(to, from, 0, 33, 224, 136, 0, 33 + down);
    {
        /* The engine marks view pixels for one changing palette bank.  Here
         * every light level has its own bank. */
        const int bright = state->inventoryPanelActive || state->candidateMirrorPanelActive;
        const int level = bright ? 0 : m11_compute_dungeon_palette_index(state);
        for (y = 33 + down; y < 169 + down; ++y) {
            for (x = 0; x < 224; ++x) {
                unsigned char* at = &to[y * 320 + x];
                *at = (unsigned char)((*at & 15u) | (unsigned)level << 4);
            }
        }
    }
    if (state->inventoryPanelActive) {
        m11_theron_name_colours(sheet, 0, 40, 150, 12);
        /* The name one line down, the statistics two. */
        for (y = 49; y > 42; --y) memcpy(&sheet[y * 320], &sheet[(y - 1) * 320], 150);
        for (y = 174; y > 151; --y) memcpy(&sheet[y * 320], &sheet[(y - 2) * 320], 96);
        /* The grid of the pack has its fourth line one column to the left. */
        for (y = 56; y < 89; ++y) {
            unsigned char* at = &sheet[y * 320 + 132];
            if (y == 72 || at[1] != 1u) continue;
            /* A thing that reaches this column hides the line. */
            if (at[0] == 12u) at[0] = 1u;
            at[1] = 12u;
        }
        for (y = 174; y > 167; --y) {
            unsigned char* row = &sheet[y * 320];
            memcpy(row + 104, row - 2 * 320 + 104, 120);
            /* The load has narrower columns before its fraction and unit. */
            memmove(row + 138, row + 148, 36);
            memset(row + 174, 12, 6);
            memmove(row + 180, row + 184, 39);
            memset(row + 219, 12, 4);
        }
        if (jp) m11_theron_jp_object_notes(state, c, to);
    }
    for (i = 0; i < 4; ++i) m11_theron_status_box(state, to, from, i);
    m11_theron_figures(state, &c->screen, to);
    for (y = 42; y < 74; ++y) {
        /* The spells stay lit when the other panels are switched off. */
        for (x = 233; x < 320; ++x) {
            const unsigned char colour = from[y * 320 + x];
            to[(y - 10) * 320 + x] = y == 73 ? 4u : (colour >> 4) == THERON_DM1_DIM_LEVEL
                ? (unsigned char)(colour & 15u) : colour;
        }
    }
    /* The chosen runes, two columns to the left of Dungeon Master's. */
    for (y = 53; y < 63; ++y) {
        memmove(&to[y * 320 + 235], &to[y * 320 + 237], 66);
        memset(&to[y * 320 + 301], 0, 2);
    }
    if (state->candidateMirrorPanelActive && state->world.party.championCount > 1) {
        /* A candidate gets no spell tab before joining. */
        m11_fill_rect(to, 320, 200, 279 + 14 * (state->world.party.championCount - 2),
                      32, 14, 7, 0u);
    }
    m11_theron_actions(state, c, to, from);
    m11_theron_move(to, from, 233, 124, 87, 45, 233, 124 + down);
    if (state->inventoryPanelActive) {
        /* The arrows do nothing while a character sheet is open. */
        for (y = 124 + down; y < 169 + down; ++y)
            for (x = 233; x < 320; ++x)
                to[y * 320 + x] = (unsigned char)((to[y * 320 + x] & 15u) |
                                                  THERON_DM1_DIM_LEVEL << 4);
    }
    if (state->resting || M11_GameView_Dm1OriginalFrozen(state))
        m11_theron_asleep(state, c, to);
    m11_theron_show_icons(state, to);
}

/* The right edge of the nearest wall straight ahead at one, two and three
 * squares; 0 when the way is open that far. */
static int s_m11_theron_wall_edge[4];

/* The right edge of the wall beside the party on the left; 0 without one. */
static int s_m11_theron_left_edge;

/* The hole in the ceiling far to the right moves over behind a front wall. */
static int m11_theron_far_hole_shift(int graphic, int flip)
{
    return graphic == 64 && flip && s_m11_theron_wall_edge[2] ? 8 : 0;
}

/* With a wall beside the party on the right the same hole ends one tile before
 * the walls that hide it.  0: it is drawn whole. */
static int s_m11_theron_hole_end;

static int m11_theron_far_hole_end(int graphic, int flip)
{
    return graphic == 64 && flip && s_m11_theron_hole_end ? s_m11_theron_hole_end : 224;
}

/* Where a picture starts.  The original draws pairs of columns.  A picture cut
 * on its left, by the edge of the view or by a wall in front, loses whole pairs
 * and what is left of it starts at the cut. */
static int m11_theron_left(int left, int depth, int side, int* edge)
{
    *edge = depth < 1 || depth > 3 ? 0 : side > 0 ? s_m11_theron_wall_edge[depth]
          : side < 0 ? s_m11_theron_left_edge : 0;
    return left < *edge ? *edge - ((*edge - left) & ~1) : left & ~1;
}

/* A picture of one or two pairs of columns that lies inside a tile moves to the
 * end of the tile: the original has no routine for the places in between
 * (US edition, $D53C-$D5C1).  start is the first column in drawing direction. */
static int m11_theron_tile_shift(int start, int pairs)
{
    int first = (start & 7) >> 1;
    return first && first + pairs < 4 ? 2 * (4 - first - pairs) : 0;
}

static int s_m11_theron_object_edge;

/* Lay an object out as the original does.  -1: the original leaves it out. */
static int m11_theron_object_plan(int graphic, int row, int cell, int alcove, int pile,
                                  DM1_ItemSpriteBlitPlan* plan)
{
    int shiftX, shiftY, x, y, w, h, size, dark, placed, rawX;
    /* C2500 rows 3 and 4 are two far side squares that Theron's Quest never draws. */
    int square = alcove ? (row - 2548) % 7 : row < 3 ? row : row - 2;
    if (!alcove && (row == 3 || row == 4) && s_m11_theron_screen) return -1;
    /* What flies (pile -1) has no pile to be shifted in. */
    shiftX = shiftY = 0;
    if (pile >= 0) dm1_viewport_3d_object_pile_shift_indices(pile, &shiftX, &shiftY);
    placed = theron_dm1_object_place(s_m11_theron_screen, graphic, square, alcove ? 4 : cell,
                                     shiftX, shiftY, &x, &y, &w, &h, &size, &dark);
    if (placed > 0) {
        rawX = x;
        w += x;
        /* A single row or column is left out. */
        if (w - x < 2 || h < 2) return -1;
        x = m11_theron_left(x, square > 8 ? 0 : 3 - square / 3,
                            square > 8 ? 0 : square % 3 == 2 ? 1 : square % 3 == 1 ? -1 : 0, &s_m11_theron_object_edge);
        plan->draw_x = M11_VIEWPORT_X + x;
        plan->draw_y = M11_VIEWPORT_Y + y;
        plan->draw_w = x < s_m11_theron_object_edge ? w - x : w - rawX;
        if (x >= s_m11_theron_object_edge)
            plan->draw_x += m11_theron_tile_shift(x, (plan->draw_w + 1) >> 1);
        plan->draw_h = h;
        plan->palette_index = dark;
        plan->scale_units = size;
    }
    return placed;
}

/* Draw a monster as the original does: its own picture for each distance, at
 * the original's place.  0: not known, so that Dungeon Master's rules apply. */
static int m11_theron_creature_blit(int type, unsigned int graphic, int row, int cell, int mirror,
                                    unsigned char* framebuffer, int fbW, int fbH)
{
    /* The two far side squares of Dungeon Master's rows 3 and 4 stay empty. */
    int square = row < 3 ? row : row < 11 ? row - 2 : row - 1;
    int x, y, w, h, dx, dy, left, edge, placed;
    int depth = square > 8 ? 0 : 3 - square / 3;
    const uint8_t* pixels;
    if (!s_m11_theron_screen || row < 0) return 0;
    if (row == 3 || row == 4) return -1;
    placed = theron_dm1_creature_place(s_m11_theron_screen, (int)graphic, type, square, cell, mirror,
                                       &x, &y, &w, &h, &pixels);
    if (placed <= 0) return placed;
    left = m11_theron_left(x, depth, square > 8 ? 0 : square % 3 == 2 ? 1 : square % 3 == 1 ? -1 : 0,
                           &edge);
    for (dy = 0; dy < h; ++dy) {
        int toY = y + dy;
        if (toY < 0 || toY >= 136 || M11_VIEWPORT_Y + toY >= fbH) continue;
        for (dx = 0; dx < w; ++dx) {
            int toX = left + dx;
            uint8_t pixel = pixels[dy * w + (mirror ? w - 1 - dx : dx)];
            if (pixel == 0xffu || toX < edge || toX >= 224 || M11_VIEWPORT_X + toX >= fbW) continue;
            framebuffer[(M11_VIEWPORT_Y + toY) * fbW + M11_VIEWPORT_X + toX] =
                theron_dm1_object_colour(depth > 1 ? 5 : 0, pixel);
        }
    }
    return 1;
}

/* What hangs on a wall, where and as large as the original has it.  Returns 0
 * when that is not known, so that Dungeon Master's rules apply. */
static int m11_theron_fitting_blit(const M11_AssetSlot* slot, int view, unsigned char* framebuffer,
                                   int fbW, int fbH, int transparent, unsigned int* written)
{
    const TheronDm1Screen* screen = s_m11_theron_screen;
    int graphic = slot ? (int)slot->graphicIndex : -1;
    int left, top, w, h, size, dark, right, dx, dy;
    int canvasX, canvasY, edge = 0;
    int mirrored = view == 1 || view == 6 || view == 11;
    if (!screen ||
        !theron_dm1_fitting_place(screen, graphic, view, &left, &top, &w, &h, &size, &dark)) return 0;
    edge = view == 2 || view == 7 ? s_m11_theron_left_edge : 0;
    /* A single row or column is left out. */
    if (w < 2 || h < 2 || left + w - 1 <= edge) return 1;
    edge = 0;
    canvasX = screen->fittings[graphic - THERON_DM1_FIRST_WALL].canvasX;
    canvasY = screen->fittings[graphic - THERON_DM1_FIRST_WALL].canvasY;
    if (mirrored) {
        right = (left + w - 1) | 1;
        left = right - ((w - 1) | 1);
        dx = m11_theron_tile_shift(7 - (right & 7), (right - left + 1) >> 1);
        left -= dx;
        right -= dx;
    } else {
        right = left + w;
        left = m11_theron_left(left, view < 5 ? 3 : view < 10 ? 2 : 1,
                               view == 4 || view == 9 ? 1 : view == 2 || view == 7 ? -1 : 0, &edge);
        right = left < edge ? edge + ((right - edge - 1) | 1) : left + ((w - 1) | 1);
        if (left >= edge) {
            dx = m11_theron_tile_shift(left, (right - left + 1) >> 1);
            left += dx;
            right += dx;
        }
    }
    for (dy = 0; dy < h; ++dy) {
        int fromY = canvasY + dy * 32 / size, y = top + dy;
        if (y < 0 || y >= 136 || M11_VIEWPORT_Y + y >= fbH || fromY < 0 ||
            fromY >= (int)slot->height) continue;
        for (dx = 0; dx <= right - left; ++dx) {
            int column = (dx >> 1) * 32 / size;
            int fromX = canvasX + column * 2 + (dx & 1);
            int x = mirrored ? right - dx : left + dx;
            unsigned char pixel;
            if (x < edge || x >= 224 || M11_VIEWPORT_X + x >= fbW || fromX < 0 ||
                fromX >= (int)slot->width) continue;
            pixel = slot->pixels[(size_t)fromY * slot->width + (size_t)fromX];
            if (pixel == transparent) continue;
            framebuffer[(M11_VIEWPORT_Y + y) * fbW + M11_VIEWPORT_X + x] =
                theron_dm1_object_colour(dark, pixel);
            ++*written;
        }
    }
    return 1;
}

/* A click has to hit the fitting where it is drawn. */
static int m11_theron_front_fitting_zone(M11_GameViewState* state, int graphic,
                                         DM1_WallOrnamentZoneBlitPc34* zone)
{
    M11_TheronCampaign* c = m11_theron_campaign(state);
    int left, top, w, h, size, dark;
    if (!c || !c->screenReady ||
        !theron_dm1_fitting_place(&c->screen, graphic, 12, &left, &top, &w, &h, &size, &dark)) return 0;
    memset(zone, 0, sizeof(*zone));
    zone->dstX = left;
    zone->dstY = top;
    zone->width = w;
    zone->height = h;
    return 1;
}

/* The original steps through the rows and through pairs of columns. */
/* First and last column that the original leaves to the side squares: by side
 * (left, right) and distance. */
static uint8_t s_m11_theron_clip[2][4][2];

/* Walls near the party take columns from the squares behind them.  The later
 * rows win, as in the original (block offset $100AA-$101A8, US edition). */
static void m11_theron_clips(const M11_GameViewState* state)
{
    static const struct { int8_t forward, side; uint8_t left, right, depth; } rules[9] = {
        { 3, 0, 144, 79, 3 }, { 2, 0, 160, 63, 2 }, { 1, 0, 192, 31, 1 },
        { 0, -1, 32, 0, 1 }, { 1, -1, 56, 0, 2 }, { 2, -1, 72, 0, 3 },
        { 0, 1, 0, 191, 1 }, { 1, 1, 0, 167, 2 }, { 2, 1, 0, 151, 3 }
    };
    int i, depth;
    for (i = 0; i < 8; ++i) {
        s_m11_theron_clip[i >> 2][i & 3][0] = 0;
        s_m11_theron_clip[i >> 2][i & 3][1] = 223;
    }
    for (i = 0; i < 9; ++i) {
        M11_ViewportCell cell;
        if (!m11_sample_viewport_cell(state, rules[i].forward, rules[i].side, &cell) ||
            !m11_viewport_cell_is_wall_like(&cell)) continue;
        for (depth = rules[i].depth; depth < 4; ++depth) {
            if (rules[i].side <= 0 && rules[i].right) s_m11_theron_clip[0][depth][1] = rules[i].right;
            if (rules[i].side == 0) s_m11_theron_clip[1][depth][0] = rules[i].left;
            if (rules[i].side < 0) s_m11_theron_clip[0][depth][0] = rules[i].left;
            if (rules[i].side > 0) s_m11_theron_clip[1][depth][1] = rules[i].right;
        }
    }
}

/* Draw a spell in flight or an explosion.  square counts like objects.  The
 * original works in pairs of columns.  Columns cut on the left are always the
 * first stored ones, and a mirrored picture starts at the last column left to
 * it, so one that is cut shows another part than it should. */
static int m11_theron_effect_blit(const TheronDm1Effect* effect, int square,
                                  unsigned char* framebuffer, int fbW, int fbH, int originX, int originY)
{
    int depth = square > 8 ? 0 : 3 - square / 3, side = square > 8 ? 0 : square % 3;
    int first = side ? s_m11_theron_clip[side - 1][depth][0] : 0;
    int last = side ? s_m11_theron_clip[side - 1][depth][1] : 223;
    int left = effect->x, right = left + effect->width - 1, cut = 0, pairs, shift, dx, dy, drawn = 0;
    if (left < 0) {
        cut = -left >> 1;
        left = 0;
    }
    if (left < first) {
        cut += (first - left) >> 1;
        left = first;
    }
    if (right > last) right = last;
    if (left >= right) return 0;
    pairs = ((right - left) >> 1) + 1;
    shift = m11_theron_tile_shift(effect->mirrored ? 7 - (right & 7) : left & 7, pairs);
    if (effect->mirrored) shift = -shift;
    for (dy = 0; dy < effect->height; ++dy) {
        int fromY = dy * 32 / effect->size32, y = effect->y + dy;
        if (y < 0 || y >= 136 || originY + y >= fbH || fromY >= effect->sourceHeight) continue;
        for (dx = 0; dx < 2 * pairs; ++dx) {
            int x = shift + (effect->mirrored ? (right | 1) - dx : (left & ~1) + dx);
            int fromX = (cut + (dx >> 1)) * 32 / effect->size32 * 2 + (dx & 1);
            uint8_t pixel;
            if (x < 0 || x >= 224 || originX + x >= fbW || fromX >= effect->sourceWidth) continue;
            pixel = effect->pixels[fromY * effect->sourceWidth + fromX];
            if (pixel == 0xffu) continue;
            framebuffer[(originY + y) * fbW + originX + x] =
                theron_dm1_object_colour(effect->darkness, pixel);
            drawn = 1;
        }
    }
    return drawn;
}

/* C2900 rows as in m11_theron_object_plan. */
static int m11_theron_flight(int aspect, int turn, int row, int cell, int energy,
                             unsigned char* framebuffer, int fbW, int fbH,
                             DM1_ProjectileSpriteBlitPlan* plan)
{
    TheronDm1Effect effect;
    int square = row < 3 ? row : row - 2, placed;
    if (!s_m11_theron_screen) return 0;
    if (row == 3 || row == 4) return -1;
    placed = theron_dm1_flight_place(s_m11_theron_screen, aspect, turn, square, cell, energy, &effect);
    if (placed <= 0) return placed;
    if (!m11_theron_effect_blit(&effect, square, framebuffer, fbW, fbH,
                                M11_VIEWPORT_X, M11_VIEWPORT_Y)) return -1;
    memset(plan, 0, sizeof(*plan));
    plan->draw_x = M11_VIEWPORT_X + effect.x;
    plan->draw_y = M11_VIEWPORT_Y + effect.y;
    plan->draw_w = effect.width;
    plan->draw_h = effect.height;
    plan->scale_units = effect.size32;
    plan->flip_flags = effect.mirrored;
    return 1;
}

/* The page is the bare view here. */
static int m11_theron_burst(int type, int attack, int forward, int side, int cell,
                            int mirrored, unsigned char* page, int stride, int height)
{
    TheronDm1Effect effect;
    int square = forward < 0 || forward > 3 || side < -1 || side > 1 ? -1
               : forward == 0 ? (side < 0 ? 10 : side > 0 ? 11 : -1)
               : 3 * (3 - forward) + (side < 0 ? 1 : side > 0 ? 2 : 0), placed;
    if (!s_m11_theron_screen) return 0;
    if (square < 0) return -1;
    placed = theron_dm1_burst_place(s_m11_theron_screen, type, attack, square, cell,
                                    mirrored, &effect);
    if (placed <= 0) return placed;
    return m11_theron_effect_blit(&effect, square, page, stride, height, 0, 0) ? 1 : -1;
}

static int m11_theron_burst_near(int type, int attack, unsigned int tick,
                                 unsigned char* framebuffer, int fbW, int fbH)
{
    int shift, darkness, x, y;
    const uint8_t* pattern;
    if (!s_m11_theron_screen) return 0;
    /* What brings a champion back is never shown here. */
    if (type >= 100) return -1;
    pattern = theron_dm1_burst_near(s_m11_theron_screen, type, attack, tick, &shift, &darkness);
    if (!pattern) return 0;
    for (y = 0; y < 136 && M11_VIEWPORT_Y + y < fbH; ++y) {
        for (x = 0; x < 224 && M11_VIEWPORT_X + x < fbW; ++x) {
            uint8_t pixel = pattern[((y + shift) & 31) * 32 + (x & 31)];
            if (pixel != 0xffu)
                framebuffer[(M11_VIEWPORT_Y + y) * fbW + M11_VIEWPORT_X + x] =
                    theron_dm1_object_colour(darkness, pixel);
        }
    }
    return 1;
}

static void m11_theron_object_blit(const M11_AssetSlot* slot, const DM1_ItemSpriteBlitPlan* plan,
                                   unsigned char* framebuffer, int fbW, int fbH, int transparent)
{
    int dx, dy;
    for (dy = 0; dy < plan->draw_h; ++dy) {
        int fromY = dy * 32 / plan->scale_units, y = plan->draw_y + dy;
        if (y < 0 || y >= fbH || fromY >= (int)slot->height) continue;
        for (dx = 0; dx < ((plan->draw_w + 1) & ~1); ++dx) {
            int fromX = (dx >> 1) * 32 / plan->scale_units * 2 + (dx & 1);
            int x = plan->draw_x + dx;
            unsigned char pixel;
            if (x < M11_VIEWPORT_X + s_m11_theron_object_edge || x >= fbW || fromX >= (int)slot->width) continue;
            pixel = slot->pixels[(size_t)fromY * slot->width + (size_t)fromX];
            if (pixel == transparent) continue;
            framebuffer[y * fbW + x] =
                theron_dm1_object_colour(plan->palette_index, pixel);
        }
    }
}

void M11_GameView_Draw(M11_GameViewState* state, unsigned char* framebuffer,
                       int framebufferWidth, int framebufferHeight)
{
    M11_TheronCampaign* c = m11_theron_campaign(state);
    if (!c || !c->screenReady || c->phase != M11_THERON_PHASE_DUNGEON ||
        !framebuffer || framebufferWidth != 320 || framebufferHeight != 200) {
        m11_game_view_draw_page(state, framebuffer, framebufferWidth, framebufferHeight);
        return;
    }
    s_m11_theron_dim_panels = 1;
    s_m11_theron_icon_count = 0;
    s_m11_theron_screen = &c->screen;
    for (int depth = 1; depth <= 3; ++depth) {
        static const int edges[4] = { 0, 192, 164, 150 };
        M11_ViewportCell cell;
        s_m11_theron_wall_edge[depth] = s_m11_theron_wall_edge[depth - 1];
        if (!s_m11_theron_wall_edge[depth] && m11_sample_viewport_cell(state, depth, 0, &cell) &&
            m11_viewport_cell_is_wall_like(&cell)) s_m11_theron_wall_edge[depth] = edges[depth];
    }
    {
        M11_ViewportCell cell;
        s_m11_theron_left_edge = m11_sample_viewport_cell(state, 0, -1, &cell) &&
            m11_viewport_cell_is_wall_like(&cell) ? 32 : 0;
        s_m11_theron_hole_end = 0;
        if (!s_m11_theron_wall_edge[2] && m11_sample_viewport_cell(state, 0, 1, &cell) &&
            m11_viewport_cell_is_wall_like(&cell))
            s_m11_theron_hole_end = m11_sample_viewport_cell(state, 1, 1, &cell) &&
                m11_viewport_cell_is_wall_like(&cell) ? 160 : 184;
    }
    m11_theron_clips(state);
    if (M11_GameView_Dm1OriginalFrozen(state)) {
        /* Draw the panels as they are without the sheet, with the same dice. */
        const struct RngState_Compat dice = state->world.masterRng;
        state->vblankTiming.gameTimeTicking = 1;
        m11_game_view_draw_page(state, c->page, 320, 200);
        state->vblankTiming.gameTimeTicking = 0;
        state->world.masterRng = dice;
    } else {
        m11_game_view_draw_page(state, c->page, 320, 200);
    }
    s_m11_theron_dim_panels = 0;
    s_m11_theron_screen = NULL;
    m11_theron_layout(state, c, framebuffer);
}

int M11_GameView_TheronViewTop(const M11_GameViewState* state)
{
    return 33 + m11_theron_view_down(state);
}

void M11_GameView_TheronPointer(const M11_GameViewState* state, int* x, int* y)
{
    const M11_TheronCampaign* c = m11_theron_campaign(state);
    const int down = m11_theron_view_down(state), jp = m11_theron_jp(state);
    int px, py;
    if (!c || !c->screenReady || c->phase != M11_THERON_PHASE_DUNGEON || !x || !y) return;
    /* The F10 panel is drawn on top, at its own place. */
    if (state->graphicsPopupActive) return;
    px = *x;
    py = *y;
    if (px < 0 || py < 0 || px >= 320 || py >= 200) return;
    if (py < 32 && px >= M11_THERON_FIGURES) {
        const int right = px >= M11_THERON_FIGURES + 16;
        const int rear = py >= 16;
        DM1_V1_LayoutZoneRectPc34 rect;
        if (dm1_v1_champion_icon_rect_pc34(rear ? (right ? 2 : 3) : right, &rect)) {
            *x = rect.x + (px & 15);
            *y = rect.y + ((py & 15) < 14 ? (py & 15) : 13);
        }
    } else if (py < 29) {
        const int slot = px / M11_THERON_BOX, at = px % M11_THERON_BOX;
        *x = 69 * slot + (at < 43 ? (at < 2 ? at : at + 1)
                          : at < 52 ? 45 : at < 70 ? 46 + (at - 52) * 20 / 18 : 68);
        /* On the portrait of the open page only the line of the name answers. */
        if (py >= 7 && at < 52 && state->inventoryPanelActive &&
            slot == m11_inventory_champion_index(state)) *y = 31;
    } else if (state->inventoryPanelActive && py >= 35 + down && py < 46 + down && px >= 153 && px < 222) {
        /* PAUSE, sleep and close, as they are drawn; Dungeon Master
         * has the music and the disk where PAUSE is. */
        *x = px < 189 ? 184 : px < 210 ? 199 : 214;
        *y = 40;
    } else if (px < 224) {
        /* Nothing answers in the gap between the boxes and the view. */
        if (py >= 33 + down && py < 169 + down)
            *y = py - down;
        else if (py < 33 + down)
            *y = 31;
    } else if (px >= 233) {
        if (py < 65) {
            *y = py < 32 ? 31 : py + 10;
        } else if (py < 124 + down) {
            if (state->actingChampionOrdinal != 0u)
                *y = py < 66 ? 76 : !jp || py < 74 ? py + 11
                    : py < 132 ? 86 + (py - 74 < 57 ? (py - 74) / 19 : 2) * 12 + 5 : 122;
            else *y = py < 72 + jp || py > 127 + jp ? 122 : 86 + (py - 72 - jp) * 35 / 56;
        } else if (py < 169 + down) {
            *y = py - down;
        }
    }
}
