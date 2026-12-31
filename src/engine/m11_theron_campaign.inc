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
    /* Launch choices that every dungeon start reuses. */
    int presentationMode, presentationWidth, presentationHeight, fontScale;
    int rendererBackend, debugStartup, directCliLaunch, nativeMouse;
    M12_LauncherRuntimeOptions launcherOptions;
    int launcherOptionsBound;
    uint8_t rgba[THERON_DM1_SHELL_WIDTH * THERON_DM1_SHELL_HEIGHT * 4];
} M11_TheronCampaign;

static M11_TheronCampaign* m11_theron_campaign(const M11_GameViewState* state)
{
    return state ? (M11_TheronCampaign*)state->theronCampaign : NULL;
}

static void m11_theron_campaign_play(M11_GameViewState* state,
                                     M11_TheronCampaign* c, int track, int loop);

static int m11_theron_campaign_in_shell(const M11_GameViewState* state)
{
    const M11_TheronCampaign* c = m11_theron_campaign(state);
    return c && c->phase == M11_THERON_PHASE_SHELL;
}

/* The scenes run on every host tick; a dungeon only hands over once it has
 * ended.  While it runs, the background track follows the opening theme. */
static int m11_theron_campaign_wants_tick(M11_GameViewState* state)
{
    M11_TheronCampaign* c = m11_theron_campaign(state);
    if (c && c->phase == M11_THERON_PHASE_DUNGEON && !c->ambience &&
        !M11_Audio_CddaSounding(&state->audioState)) {
        c->ambience = 1;
        m11_theron_campaign_play(state, c, M11_THERON_AMBIENCE_TRACK, 1);
    }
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

    if (theron_v1_native_zip_path(path, archive, sizeof(archive)))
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
        c->tocValid = !jp;
    } else {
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
    state->presentationMode = M12_PRESENTATION_V1_ORIGINAL;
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
        champion->skillLevels[i] = dm1_skill_get_level(&skills, i, 1);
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
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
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
    c->ambience = 0;
    m11_theron_campaign_play(state, c, s_m11_theron_theme_track[dungeon], 0);
    m11_refresh_hash(state);
    return 1;
}

static void m11_theron_campaign_leave(M11_GameViewState* state)
{
    M11_TheronCampaign* c = m11_theron_campaign(state);
    TheronDm1ShellEntry entry = THERON_DM1_SHELL_RETURNED;
    if (c->exitReason == M11_THERON_EXIT_WON) {
        uint8_t save[THERON_DM1_SAVE_SIZE];
        memcpy(save, theron_dm1_shell_save(c->shell), sizeof(save));
        m11_theron_campaign_export(
            state, save + c->slot * THERON_DM1_SAVE_SLOT_SIZE, c->dungeon);
        theron_dm1_shell_set_save(c->shell, save);
        m11_theron_campaign_store(c);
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

/* One host tick.  In the scenes `elapsedMs` milliseconds went by. */
static M11_GameInputResult m11_theron_campaign_advance(M11_GameViewState* state,
                                                       uint32_t elapsedMs)
{
    M11_TheronCampaign* c = m11_theron_campaign(state);
    int track, frames = 0;
    if (c->phase == M11_THERON_PHASE_DUNGEON) {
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
