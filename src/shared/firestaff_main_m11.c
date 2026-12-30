/*
 * firestaff_main_m11.c — Firestaff command-line entry point.
 *
 * Parses launcher, direct-game, data-scan, and verification options, then
 * delegates runtime and startup-menu handling to main_loop_m11.
 */

#include "main_loop_m11.h"

#include "asset_status_m12.h"
#include "menu_startup_m12.h"
#include "asset_find_by_hash.h"
#include "csb_v1_new_adventure_pc34_compat.h"
#include "firestaff_game_data_fingerprint.h"
#include "firestaff_version.h"
#include "fs_portable_compat.h"
#include "render_sdl_m11.h"
#include "firestaff_nexus_mednafen.h"
#include "theron_v1_track02.h"
#include "theron_v1_track02_raw_media_intake.h"
#include "firestaff_theron_media_classify.h"
#include "theron_v1_native_zip.h"
#ifdef FIRESTAFF_DM1_MODERN_GL_AVAILABLE
#include "dm1_modern_backend_registry.h"
#include "dm1_modern_gl_adapter.h"
#include "m11_dm2_modern.h"
#include "dm2_modern_bodies.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <time.h>

/* IMG3 global state required by the GRAPHICS.DAT image decompressor */
unsigned short G2157_;
unsigned char* G2159_puc_Bitmap_Source;
unsigned char* G2160_puc_Bitmap_Destination;

#ifdef FIRESTAFF_DM1_MODERN_GL_AVAILABLE
static Dm1ModernGlAdapter dm1ModernGlAdapter;
static Dm1ModernGlAdapter dm1LateralGlAdapter;

static int render_dm1_modern_gl(void *user,const Dm1ModernScene *scene,
                                 const Dm1ModernCamera *camera,
                                 uint64_t materialRevision,Dm1ModernFrame *frame){
    Dm1ModernGlAdapter *adapter=(Dm1ModernGlAdapter *)user;
    int windowWidth,windowHeight;
    M11_Render_GetWindowAndDrawableSize(&windowWidth,&windowHeight,
        &adapter->drawableWidth,&adapter->drawableHeight);
    adapter->upscaled=M11_Render_GetScaleFilter()==M11_SCALE_FILTER_FSR;
    return dm1_modern_gl_adapter_render(adapter,scene,camera,materialRevision,frame);
}

static int present_dm1_modern_gl(void *user,const Dm1ModernScene *scene,
                                  const Dm1ModernCamera *camera,
                                  uint8_t *rgba8,int strideBytes,float exposure,
                                  const Dm1ModernPostFx *post,
                                  float historyWeight,int cameraCut){
    return dm1_modern_gl_adapter_present((Dm1ModernGlAdapter *)user,scene,camera,
                                          rgba8,strideBytes,exposure,post,
                                          historyWeight,cameraCut);
}
#endif

static void usage(FILE* out, const char* prog, int developer) {
    if (!developer) {
        fprintf(out,
                "Usage: %s [options]\n\n"
                "Launch\n"
                "  --menu                         Open the game launcher\n"
                "  --game <dm1|csb|dm2|nexus|theron>  Start a game directly\n"
                "  --platform <name>              Select an edition\n"
                "  --data-dir <path>              Find game data here\n"
                "  --save <path>                  Load a save for direct launch\n"
                "  --fm-towns | --amiga           Select a matching edition\n"
                "  --dm1-fmtowns-ja | --csb-fmtowns-ja\n"
                "  --csb-utility-disk | --csb-hint-oracle\n"
                "  --csb-new-adventure <save>     Take a CSB prison party to the main game\n\n"
                "Display and sound\n"
                "  --width <px> --height <px>     Set window size\n"
                "  --scale-mode <1x|2x|3x|4x|fit|stretch>\n"
                "  --fullscreen | --windowed      Choose window mode\n"
                "  --presentation-mode <v1|v20|v21|v22>\n"
                "  --lang <code>                  Set interface language\n"
                "  --music | --no-music           Toggle music\n"
                "  --no-vsync | --fps             Display options\n\n"
                "Data and information\n"
                "  --scan-data                    Find game data and exit\n"
                "  --enable-external-archive-tools  Enable archive scanning\n"
                "  --version                      Show version\n"
                "  --help, -h                     Show this help\n"
                "  --help-dev                     Show test and diagnostic options\n",
                prog);
        return;
    }
    fprintf(out,
            "Usage: %s [options]\n"
            "  --duration <ms>    Run for specified milliseconds (developer option)\n"
            "  --width <px>        Window width (default: 640)\n"
            "  --height <px>       Window height (default: 400)\n"
            "  --scale-mode <mode> Window scaling: 0..5 or 1x, 2x, 3x, 4x, fit, stretch\n"
            "  --presentation-mode <v1|v20|v21|v22> Select game presentation without changing saved settings\n"
            "  --lang <code>      Set launcher/game UI language (en, sv, fr, de, ja, zh, cs, da, es, fi, hu, it, ko, nl, no, pl, pt, ru, tr, id)\n"
            "  --script <cmds>     Script input (developer option)\n"
            "  --data-dir <path>   Asset directory (default: FIRESTAFF_DATA env var)\n"
            "  --enable-external-archive-tools  Allow installed host tools to read external archives\n"
            "  --theron-authenticated-fallback  Developer option\n"
            "  --theron-vram-snapshot <path>  Authenticated 64 KiB Theron VDC VRAM capture (requires --theron-vce-snapshot)\n"
            "  --theron-vce-snapshot <path>   Authenticated 1 KiB Theron VCE palette capture (requires --theron-vram-snapshot)\n"
            "  --theron-vdc-state <path>      Authenticated Theron HuC6270 register snapshot (requires VRAM/VCE)\n"
            "  --theron-vdc-sat <path>        Authenticated 512-byte Theron HuC6270 SAT snapshot (requires VRAM/VCE/state)\n"
            "  --theron-vdc-io <path>         Atomic 65,536-write Theron VDC trace (requires VRAM/VCE/state/SAT)\n"
            "  --theron-native <us|jp>   Select a hash-verified native Track 02 edition from the data directory\n"
            "  --theron-native-mouse       Attach the physical PCE mouse to that native session\n"
            "  --save <path>       Resume a validated save for --game\n"
            "  --csb-hint-oracle   Open Atari R1 CSB Utility Disk Hint Oracle (requires --data-dir; optional --save MINI.DAT)\n"
            "  --csb-utility-disk  Open the verified FM Towns CSB C06 Utility Disk\n"
            "  --csb-new-adventure <save>  Take an Atari ST or Amiga CSB prison party into the main dungeon (needs MINI.DAT from the Utility Disk below --data-dir)\n"
            "  --dm2-english-companion <path>  Hash-verified PC-English GRAPHICS.DAT for DM2 FM Towns\n"
            "  --scan-data         Recursively scan asset directory by hash and exit\n"
            "  --scan-game-data    Alias for --scan-data\n"
            "  --boot-probe        With --game, verify selected-entry boot handoff and exit\n"
            "  --boot-probe-frames <n> Advance n M11 idle frames before probe receipt\n"
            "                       Requires a whole number of 0 or greater\n"
            "                       In boot-probe mode, --script input is applied after those frames\n"
            "                       Boot-probe waitN / wait:N tokens advance N source frames\n"
            "  --boot-probe-expect-phase <name> Fail unless the boot receipt phase matches\n"
            "  --boot-probe-expect-runtime Fail unless startup is inactive and a level is loaded\n"
            "  --boot-probe-expect-party x,y,dir Fail unless the boot receipt party matches\n"
            "  --boot-probe-expect-champions <n> Fail unless the boot receipt champion count matches\n"
            "  --boot-probe-expect-level-loaded <0|1> Fail unless level-loaded flag matches\n"
            "  --boot-probe-expect-asset-md5 <md5> Fail unless the boot receipt asset hash matches\n"
            "  --boot-probe-expect-map <n> Fail unless the boot receipt map/level index matches\n"
            "  --boot-probe-expect-runtime-tick-min <n> Fail unless runtime tick is at least n\n"
            "  --boot-probe-expect-runtime-tick-max <n> Fail unless runtime tick is at most n\n"
            "  --boot-probe-expect-startup-active <0|1> Fail unless startup-active flag matches\n"
            "  --boot-probe-expect-startup-frame-min <n> Fail unless startup frame is at least n\n"
            "  --boot-probe-expect-startup-frame-max <n> Fail unless startup frame is at most n\n"
            "  --boot-probe-expect-startup-animation <id> Fail unless startup/title animation matches\n"
            "  --boot-probe-expect-startup-animation-active <0|1> Fail unless animation-active flag matches\n"
            "  --boot-probe-expect-title-frame-min <n> Fail unless title frame is at least n\n"
            "  --boot-probe-expect-title-frame-max <n> Fail unless title frame is at most n\n"
            "  --boot-probe-expect-title-frame-boundary <n> Fail unless title frame max matches n\n"
            "  --boot-probe-expect-title-ready <0|1> Fail unless title-ready flag matches\n"
            "  --boot-probe-expect-dm1-hoc-full-graphics Fail unless DM1 HoC full graphics receipt is ready\n"
            "  --boot-probe-expect-dm1-hoc-release-app-capture Fail unless DM1 HoC release/app capture is ready\n"
            "  --verbose, -v       List startup platforms, catalogue files and media selection\n"
            "  --debug             Trace startup, actions, world events, HP, CPU, memory and timing\n"
            "  --debug-full-redraw Re-render the active game every loop for an FPS stress check\n"
            "  --fullscreen        Run in fullscreen mode\n"
            "  --no-vsync          Disable vertical sync\n"
            "  --no-music          Disable title and in-game music (keeps sound effects)\n"
            "  --music             Enable title and in-game music\n"
            "  --fps               Show FPS counter\n"
            "  --game <id>         Start game directly: dm1, csb, dm2, nexus, theron\n"
            "  --platform <name>   Select platform: auto, pc (dos), amiga, atari-st (atari, st), fm-towns (fmtowns, fm_towns), mac, pce (pc-engine), saturn, apple-iigs (iigs)\n"
            "  --fm-towns          Select the verified FM Towns edition (dm1, csb, or dm2)\n"
            "  --dm1-fmtowns-ja    Select DM1's verified Japanese FM Towns edition\n"
            "  --csb-fmtowns-ja    Select CSB's verified Japanese FM Towns edition\n"
            "  --amiga             Select the verified Amiga edition (including DM2 Amiga English)\n"
            "  --retroachievements Enable RetroAchievements runtime bridge\n"
            "  --ra-user <name>    RetroAchievements username\n"
            "  --ra-token <token>  RetroAchievements API token\n"
            "  --ra-hardcore <0|1> Toggle hardcore mode for RA config\n"
            "  --menu              Show startup menu even when --game is set\n"
            "  --version           Show version and exit\n"
            "  --help, -h          Show this help\n"
            "  --help-dev          Show full test and diagnostic options\n",
            prog);
}

static int parse_party_triplet(const char* text,
                               int* outX,
                               int* outY,
                               int* outDir) {
    int x;
    int y;
    int dir;
    char tail;
    if (!text || sscanf(text, "%d,%d,%d%c", &x, &y, &dir, &tail) != 3) {
        return 0;
    }
    if (outX) *outX = x;
    if (outY) *outY = y;
    if (outDir) *outDir = dir;
    return 1;
}

static int parse_ui_language(const char* value, int* out_index) {
    static const char* const codes[] = {
        "en", "sv", "fr", "de", "ja", "zh", "cs", "da", "es", "fi",
        "hu", "it", "ko", "nl", "no", "pl", "pt", "ru", "tr", "id"
    };
    size_t i;
    if (!value || !out_index) return 0;
    if (strcmp(value, "auto") == 0) {
        *out_index = -1;
        return 1;
    }
    for (i = 0U; i < sizeof(codes) / sizeof(codes[0]); ++i) {
        if (strcmp(value, codes[i]) == 0) {
            *out_index = (int)i;
            return 1;
        }
    }
    return 0;
}

static int parse_window_dimension(const char* value, int maximum, int* out_dimension) {
    const char* cursor;
    char* end = NULL;
    long parsed;
    if (!value || !value[0] || !out_dimension) return 0;
    for (cursor = value; *cursor; ++cursor) {
        if (*cursor < '0' || *cursor > '9') return 0;
    }
    parsed = strtol(value, &end, 10);
    if (end == value || *end != '\0' || parsed < 1 || parsed > maximum) {
        return 0;
    }
    *out_dimension = (int)parsed;
    return 1;
}

static int parse_scale_mode(const char* value, int* out_mode) {
    static const char* const names[] = {
        "1x", "2x", "3x", "4x", "fit", "stretch"
    };
    char* end = NULL;
    long parsed;
    size_t i;
    if (!value || !value[0] || !out_mode) return 0;
    for (i = 0U; i < sizeof(names) / sizeof(names[0]); ++i) {
        if (strcmp(value, names[i]) == 0) {
            *out_mode = (int)i;
            return 1;
        }
    }
    for (i = 0U; value[i]; ++i) {
        if (value[i] < '0' || value[i] > '9') return 0;
    }
    parsed = strtol(value, &end, 10);
    if (end == value || *end != '\0' || parsed < 0 || parsed > 5) {
        return 0;
    }
    *out_mode = (int)parsed;
    return 1;
}

static int parse_integer_argument(const char* value,
                                  int minimum,
                                  int maximum,
                                  int* out_value) {
    const char* cursor;
    char* end = NULL;
    long parsed;
    if (!value || !value[0] || !out_value) return 0;
    cursor = value;
    if (*cursor == '-') ++cursor;
    if (!*cursor) return 0;
    for (; *cursor; ++cursor) {
        if (*cursor < '0' || *cursor > '9') return 0;
    }
    errno = 0;
    parsed = strtol(value, &end, 10);
    if (errno == ERANGE || end == value || *end != '\0' ||
        parsed < minimum || parsed > maximum) {
        return 0;
    }
    *out_value = (int)parsed;
    return 1;
}

static int parse_option_integer(int argc,
                               char** argv,
                               int* index,
                               const char* option,
                               int minimum,
                               int maximum,
                               int* out_value) {
    if (!index || *index + 1 >= argc ||
        !parse_integer_argument(argv[*index + 1], minimum, maximum,
                                out_value)) {
        fprintf(stderr, "firestaff: %s requires an integer from %d through %d\n",
                option, minimum, maximum);
        return 0;
    }
    ++*index;
    return 1;
}

static int theron_path_has_rar_extension(const char *path) {
    const char *extension = path ? strrchr(path, '.') : NULL;
    if (!extension || strlen(extension) != 4u) return 0;
    return (extension[1] == 'r' || extension[1] == 'R') &&
           (extension[2] == 'a' || extension[2] == 'A') &&
           (extension[3] == 'r' || extension[3] == 'R');
}

static int theron_native_zip_matches(const char *archive,const char *region)
{
    if (!archive || !region) return 0;
    if (strcmp(region,"us")==0) {
        TheronV1NativeZip zip={0};
        int valid=theron_v1_native_zip_open_us(archive,&zip);
        theron_v1_native_zip_close(&zip);
        return valid;
    }
    FirestaffTheronMediaStatus media;
    char md5[33];
    return strcmp(region,"jp")==0 && FirestaffTheronMedia_ClassifyZip(archive,&media)==0 &&
        media.track02_path[0] && m12_file_md5_hex(media.track02_path,md5) &&
        strcmp(md5,THERON_TRACK02_MD5_JP_BIN)==0;
}

static int resolve_theron_native_track02(
    const char* requestedDataDir,
    const char* region,
    char outPath[FSP_PATH_MAX]) {
    char root[FSP_PATH_MAX];
    char direct_md5[33];
    const char* expected_md5;
    const char* expected_archive_md5;

    if (!region || !outPath ||
        (strcmp(region, "us") != 0 && strcmp(region, "jp") != 0) ||
        !FSP_ResolveDataDir(root, sizeof(root), requestedDataDir)) {
        return 0;
    }
    expected_md5 = strcmp(region, "jp") == 0
        ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_BIN;
    expected_archive_md5 = strcmp(region, "jp") == 0
        ? THERON_TRACK02_MD5_JP_ISO : THERON_TRACK02_MD5_US_ISO;
    /* An explicit CloneCD descriptor owns its exact IMG and SUB. Never
     * replace a failed selection with a sibling archive or another disc. */
    {
        const char *ext=requestedDataDir ? strrchr(requestedDataDir,'.') : NULL;
        if (ext && strlen(ext)==4 &&
            (ext[1]=='c' || ext[1]=='C') && (ext[2]=='c' || ext[2]=='C') &&
            (ext[3]=='d' || ext[3]=='D')) {
            char img[FSP_PATH_MAX],sub[FSP_PATH_MAX],track[FSP_PATH_MAX],hash[33];
            TheronV1CdToc toc;
            if (strcmp(region,"us") ||
                !theron_v1_native_clonecd_paths_us(requestedDataDir,img,sizeof img,
                    sub,sizeof sub,track,sizeof track,&toc) ||
                !m12_file_md5_hex(img,hash) || strcmp(hash,"45d0593e3574ac92bd5a2d0170eb5383") ||
                !m12_file_md5_hex(sub,hash) || strcmp(hash,"0198f939a8b82dd03b75a93435f6d138") ||
                !m12_file_md5_hex(track,hash) || strcmp(hash,THERON_TRACK02_MD5_US_CLONECD_BIN) ||
                snprintf(outPath,FSP_PATH_MAX,"%s",requestedDataDir)>=FSP_PATH_MAX) {
                outPath[0]='\0';
                return 0;
            }
            return 1;
        }
    }
    /* A selected CUE owns its audio and Track 19 companions. Keep that
     * descriptor through catalogue publication, and never search siblings
     * after a failed explicit selection. Native JP CDDA already authenticates
     * these two CUE representations. US native media uses CloneCD or ZIP. */
    {
        const char *ext=requestedDataDir ? strrchr(requestedDataDir,'.') : NULL;
        if (ext && (ext[1]=='c' || ext[1]=='C') &&
            (ext[2]=='u' || ext[2]=='U') && (ext[3]=='e' || ext[3]=='E') &&
            ext[4]=='\0') {
            Theron_V1Track02RawMediaIntakeReceipt intake;
            FirestaffTheronMediaStatus media;
            if (strcmp(region,"jp") ||
                !m12_file_md5_hex(requestedDataDir,direct_md5) ||
                (strcmp(direct_md5,"72aeb5deb8410c34af802ea73aa88f38") &&
                 strcmp(direct_md5,"85706e7c2f658bc2792511d618dfc7a5")) ||
                !theron_v1_track02_raw_media_intake_discover(requestedDataDir,&intake) ||
                intake.status!=THERON_V1_TRACK02_MEDIA_INTAKE_READY ||
                !intake.cue_consumed ||
                (strcmp(intake.track02_md5,expected_md5) &&
                 strcmp(intake.track02_md5,expected_archive_md5)) ||
                FirestaffTheronMedia_ClassifyPath(requestedDataDir,&media)!=0 ||
                !media.has_valid_track02_mode1 || !media.paired_track01_track02 ||
                snprintf(outPath,FSP_PATH_MAX,"%s",requestedDataDir)>=FSP_PATH_MAX) {
                outPath[0]='\0';
                return 0;
            }
            return 1;
        }
    }
    /* Keep an explicitly selected original ZIP as the package owner. The
     * native US layout has a CloneCD slice identity distinct from the loose
     * BIN, while the Japanese archive contains the original per-track BIN. */
    {
        char archive[FSP_PATH_MAX];
        if (requestedDataDir && FSP_FileExists(requestedDataDir) &&
            theron_v1_native_zip_path(requestedDataDir, archive, sizeof archive) &&
            strcmp(archive, requestedDataDir) == 0) {
            if (!theron_native_zip_matches(archive,region) ||
                snprintf(outPath, FSP_PATH_MAX, "%s", archive) >= FSP_PATH_MAX)
                return 0;
            return 1;
        }
    }
    /* A complete original package takes precedence over an unpaired loose
     * Track 02 in the same data directory. */
    if (FSP_DirExists(root)) {
        const char *name=strcmp(region,"us")==0
            ? "Dungeon-Master-Therons-Quest_TurboGrafx-CD_EN.zip"
            : "Dungeon-Master-Therons-Quest_TurboGrafx-CD_JA_Rev-1.zip";
        char theron_root[FSP_PATH_MAX],candidate[FSP_PATH_MAX];
        const char *dirs[2]={root,NULL};
        if (FSP_JoinPath(theron_root,sizeof theron_root,root,"theron")) dirs[1]=theron_root;
        for (unsigned i=0;i<2;i++) {
            if (dirs[i] && FSP_JoinPath(candidate,sizeof candidate,dirs[i],name) &&
                FSP_FileExists(candidate) && theron_native_zip_matches(candidate,region) &&
                snprintf(outPath,FSP_PATH_MAX,"%s",candidate)<FSP_PATH_MAX) return 1;
        }
    }
    if (FSP_FileExists(requestedDataDir) &&
        theron_path_has_rar_extension(requestedDataDir)) {
        FirestaffTheronMediaStatus media;
        if (FirestaffTheronMedia_ClassifyPathForTrack02(
                requestedDataDir, expected_archive_md5, &media) == 0 &&
            snprintf(outPath, FSP_PATH_MAX, "%s", media.candidate_path) <
                FSP_PATH_MAX) {
            return 1;
        }
        /* An explicitly selected preservation archive is a pinned source.
         * If its regional member cannot be verified, do not silently replace
         * it with a loose sibling Track 02 found elsewhere in the data root. */
        outPath[0] = '\0';
        return 0;
    }
    /* An explicitly selected virtual or loose media file can be admitted by
     * its exact regional digest before directory scanning. JP Rev. 1 has a
     * second authentic representation: the CUE's INDEX 01 ISO, byte-bound
     * against the raw BIN and its original split archive members. */
    if (requestedDataDir &&
        (FSP_FileExists(requestedDataDir) ||
         strstr(requestedDataDir, "::") != NULL) &&
        m12_file_md5_hex(requestedDataDir, direct_md5) &&
        (strcmp(direct_md5, expected_md5) == 0 ||
         (strcmp(region, "jp") == 0 &&
          strcmp(direct_md5, THERON_TRACK02_MD5_JP_ISO) == 0))) {
        if (snprintf(outPath, FSP_PATH_MAX, "%s", requestedDataDir) >=
            FSP_PATH_MAX) return 0;
        return 1;
    }
    /* A mixed data directory can contain several authentic editions and
     * containers. Select a complete CUE package only after binding its
     * Track 02 bytes to the explicitly requested regional identity; generic
     * directory classification may otherwise return a different region's
     * higher-ranked CUE before this edition's loose BIN is found. */
    if (FSP_DirExists(root)) {
        FirestaffTheronMediaStatus media;
        int cue_found = FirestaffTheronMedia_FindCuePackageByTrack02Md5(
            root, expected_md5, &media) == 0;
        /* A MODE1/2048 CUE owns the projected ISO identity, while raw BIN
         * CUEs own the sector-image identity above. Accept either registered
         * representation for this selected region so CUE sibling media stays
         * attached to the launch instead of falling through to a loose file. */
        if (!cue_found && strcmp(expected_archive_md5, expected_md5) != 0) {
            cue_found = FirestaffTheronMedia_FindCuePackageByTrack02Md5(
                root, expected_archive_md5, &media) == 0;
        }
        if (cue_found && media.cue_path[0] &&
            snprintf(outPath, FSP_PATH_MAX, "%s", media.cue_path) <
                FSP_PATH_MAX) {
            return 1;
        }
    }
    /* Resolve loose files and explicitly enabled preservation archives by
     * the registered digest. Never trust a regional filename by itself; the
     * returned archive::member path is consumed in bounded memory. */
    if (asset_find_by_md5(root, expected_md5, outPath, FSP_PATH_MAX, 3)) {
        return 1;
    }
    outPath[0] = '\0';
    return 0;
}

static void print_csb_verified_source_media(const M12_AssetStatus* status) {
    const char* dataRoot;
    const char* hashes[FIRESTAFF_FINGERPRINT_COUNT + 1U];
    char hashText[FIRESTAFF_FINGERPRINT_COUNT][33];
    char paths[FIRESTAFF_FINGERPRINT_COUNT][ASSET_PATH_MAX];
    int matched[FIRESTAFF_FINGERPRINT_COUNT];
    size_t count = 0U;
    size_t i;
    int heading_printed = 0;

    if (!status) return;
    dataRoot = M12_AssetStatus_GetDataDir(status);
    if (!dataRoot || dataRoot[0] == '\0') return;

    /* The two required files are reported above.  All remaining CSB entries
     * in the fingerprint registry are optional source media.  Search for
     * their authenticated bytes in one recursive pass so a sidecar nested in
     * 7z -> ADF (for example Amiga SWSH.FTL) is visible to --scan-data just
     * like GRAPHICS.DAT and DUNGEON.DAT.  ReDMCSB SWSHSND.C F0908-F0910,
     * HINTLOAD.C:15-18, ANIM.C:67-72 and SWITCH.C:473 establish the media
     * roles; none of them changes the base launch gate. */
    for (i = 0U; i < FIRESTAFF_FINGERPRINT_COUNT; ++i) {
        const FirestaffGameDataFingerprint* entry = &firestaff_fingerprint_table[i];
        size_t byteIndex;
        if (entry->game != FIRESTAFF_GAME_CSB ||
            entry->file_type == FIRESTAFF_FILE_GRAPHICS_DAT ||
            entry->file_type == FIRESTAFF_FILE_DUNGEON_DAT) {
            continue;
        }
        for (byteIndex = 0U; byteIndex < sizeof(entry->md5); ++byteIndex) {
            static const char hex[] = "0123456789abcdef";
            hashText[count][byteIndex * 2U] = hex[(entry->md5[byteIndex] >> 4) & 15U];
            hashText[count][byteIndex * 2U + 1U] = hex[entry->md5[byteIndex] & 15U];
        }
        hashText[count][32] = '\0';
        hashes[count] = hashText[count];
        ++count;
    }
    hashes[count] = NULL;
    if (count == 0U ||
        asset_find_all_by_md5_list(dataRoot, hashes, paths, matched,
                                   (int)count, 32) < 0) {
        return;
    }
    for (i = 0U; i < count; ++i) {
        FirestaffGameDataClassifyResult classified;
        if (!matched[i]) continue;
        classified = firestaff_game_data_classify_hex(hashes[i]);
        if (!classified.valid || !classified.entry || classified.entry->game != FIRESTAFF_GAME_CSB) continue;
        if (!heading_printed) {
            printf("  Verified CSB source media (does not block start):\n");
            heading_printed = 1;
        }
        printf("    %-26s FOUND  %s\n", classified.entry->description,
               paths[i]);
    }
}

/* Required GRAPHICS.DAT/DUNGEON.DAT hashes establish launchability, but a
 * shared data root can contain several authentic CSB editions.  Report each
 * matched catalogue entry so the Victor FM Towns CD is visible even when a
 * different valid edition supplies the selected runtime cache. */
static void print_csb_verified_editions(const M12_AssetStatus* status) {
    size_t count;
    size_t i;
    int heading_printed = 0;
    if (!status) return;
    count = M12_AssetStatus_GetVersionCount("csb");
    for (i = 0U; i < count; ++i) {
        const M12_AssetVersionStatus* version =
            M12_AssetStatus_GetVersion(status, "csb", i);
        if (!version || !version->matched || !version->versionId ||
            !version->label || version->matchedPath[0] == '\0') {
            continue;
        }
        if (!heading_printed) {
            printf("  Verified CSB editions:\n");
            heading_printed = 1;
        }
        printf("    %-26s FOUND  %s\n", version->label,
               version->matchedPath);
    }
}

static void print_theron_verified_editions(const M12_AssetStatus* status) {
    size_t count;
    size_t i;
    int heading_printed = 0;
    if (!status) return;
    count = M12_AssetStatus_GetVersionCount("theron");
    for (i = 0U; i < count; ++i) {
        const M12_AssetVersionStatus* version =
            M12_AssetStatus_GetVersion(status, "theron", i);
        if (!version || !version->matched || !version->label ||
            version->matchedPath[0] == '\0') {
            continue;
        }
        if (!heading_printed) {
            printf("  Verified Theron editions:\n");
            heading_printed = 1;
        }
        printf("    %-26s FOUND  %s\n", version->label,
               version->matchedPath);
    }
}

static void print_scan_game(const M12_AssetStatus* status,
                            const char* gameId,
                            const char* title,
                            int verbose) {
    size_t count;
    size_t i;
    int ready;
    if (!status || !gameId || !title) {
        return;
    }
    ready = M12_AssetStatus_GameAvailable(status, gameId);
    count = M12_AssetStatus_GetRequiredFileCount(status, gameId);
    printf("%-22s %s\n", title, ready ? "READY" : "MISSING");
    printf("  Launch requirements:\n");
    for (i = 0U; i < count; ++i) {
        const M12_AssetRequiredFileStatus* file =
            M12_AssetStatus_GetRequiredFile(status, gameId, i);
        if (!file) {
            continue;
        }
        printf("  %-28s %s", file->label, file->matched ? "FOUND" : "MISSING");
        if (file->matched) {
            /* The runtime cache is an implementation detail. `--scan-data`
             * must report the hash-verified user-supplied container/member,
             * otherwise a scan of an archive misleadingly appears to have
             * found loose files under Application Support. */
            printf("  %s", file->sourcePath[0] != '\0'
                              ? file->sourcePath : file->matchedPath);
            if (verbose && file->matchedHash[0] != '\0') {
                printf("\n    md5: %s", file->matchedHash);
            }
        }
        printf("\n");
    }
    if (strcmp(gameId, "csb") == 0) {
        const char* blockReason = M12_AssetStatus_GetCSBLaunchBlockReason(status);
        if (!ready && blockReason[0] != '\0') {
            printf("  Launch blocked: %s\n", blockReason);
        }
        print_csb_verified_editions(status);
        print_csb_verified_source_media(status);
    }
    if (strcmp(gameId, "nexus") == 0) {
        const M12_NexusBpkTrailerMetadata* bpk =
            M12_AssetStatus_GetNexusBpkTrailerMetadata(status);
        if (bpk && bpk->found && bpk->parsed && bpk->trailerFound) {
            printf("  %-28s FOUND  entries=%u prs3=%u trailer[%u]=0x%08x,0x%08x  %s\n",
                   "MENU.BPK trailer",
                   bpk->entryCount,
                   bpk->prs3PayloadCount,
                   bpk->trailerIndex,
                   bpk->trailerFirstOffset,
                   bpk->trailerSecondOffset,
                   bpk->matchedPath);
        }
    }
    if (strcmp(gameId, "theron") == 0) {
        const FirestaffTheronMediaStatus* media =
            M12_AssetStatus_GetTheronMediaStatus(status);
        print_theron_verified_editions(status);
        /* A non-Theron CUE/BIN can be present beside otherwise valid game
         * data (for example the FM Towns CSB disc).  The broad filesystem
         * classifier intentionally records its layout for later Theron
         * discovery, but --scan-data must not present that unrelated disc as
         * a failed Theron's Quest Track 02. */
        if (media && media->layout != FIRESTAFF_THERON_MEDIA_LAYOUT_UNKNOWN &&
            media->launch_candidate) {
            printf("  %-28s %s", "Media layout",
                   FirestaffTheronMedia_LayoutLabel(media->layout));
            printf("  %s",
                   media->launch_candidate ? "TRACK02-CANDIDATE" : "NO-DATA-TRACK");
            if (media->has_iso9660_pvd) {
                printf("  ISO9660");
            }
            if (media->candidate_path[0] != '\0') {
                printf("  %s", media->candidate_path);
            }
            printf("\n");
        }
    }
}

static int verbose_scan_progress(const M12_AssetScanProgress* progress,
                                 void* userData) {
    size_t percent = 0U;
    const char* gameLabel;
    (void)userData;
    if (!progress) return 1;
    if (progress->totalSteps > 0U) {
        percent = (progress->completedSteps * 100U +
                   progress->currentStepPercent) / progress->totalSteps;
        if (percent > 100U) percent = 100U;
    }
    gameLabel = progress->currentGameId[0] != '\0'
        ? M12_StartupMenu_GameDisplayTitleForLocale(
              0, progress->currentGameId)
        : "All games";
    printf("  [%s] %s %zu%%",
           gameLabel ? gameLabel : "All games",
           progress->currentTask,
           percent);
    if (progress->currentPath[0] != '\0') {
        printf(": %s", progress->currentPath);
    }
    printf("\n");
    return 1;
}

static int run_data_scan(const char* dataDir, int verbose) {
    M12_AssetStatus status;
    asset_scan_clear_missing_extractor_diagnostics();
    if (verbose) {
        M12_AssetStatusScanOptions scanOptions;
        memset(&scanOptions, 0, sizeof(scanOptions));
        scanOptions.scanAllGames = 1;
        scanOptions.progressFn = verbose_scan_progress;
        if (dataDir && dataDir[0] != '\0') {
            scanOptions.honorRequestedDataDir = 1;
        }
        printf("Firestaff game-data scan (verbose)\n");
        printf("Scanning...\n");
        fflush(stdout);
        (void)M12_AssetStatus_ScanWithOptions(&status,
                                              dataDir ? dataDir : "", &scanOptions);
    } else if (dataDir && dataDir[0] != '\0') {
        M12_AssetStatusScanOptions scanOptions;
        memset(&scanOptions, 0, sizeof(scanOptions));
        scanOptions.honorRequestedDataDir = 1;
        scanOptions.scanAllGames = 1;
        /* Archive-backed original media can take a while to inspect.  Emit
         * and flush the same immediate acknowledgement as verbose mode so
         * --scan-data never looks hung before its final availability report. */
        printf("Firestaff game-data scan\nScanning...\n");
        fflush(stdout);
        (void)M12_AssetStatus_ScanWithOptions(&status, dataDir, &scanOptions);
    } else {
        printf("Firestaff game-data scan\nScanning...\n");
        fflush(stdout);
        M12_AssetStatus_Scan(&status, dataDir);
    }
    printf("Data dir: %s\n", M12_AssetStatus_GetDataDir(&status));
    if (verbose) {
        const char* dirs[] = {"dm1", "csb", "dm2", "nexus", "theron"};
        const char* names[] = {
            "Dungeon Master", "Chaos Strikes Back",
            "Dungeon Master II: The Legend of Skullkeep",
            "Dungeon Master Nexus", "Theron's Quest"};
        size_t gi;
        printf("Version: " FIRESTAFF_VERSION_STRING "\n");
        printf("\n");
        for (gi = 0; gi < 5; ++gi) {
            print_scan_game(&status, dirs[gi], names[gi], verbose);
        }
    } else {
        printf("\n");
        print_scan_game(&status, "dm1", "Dungeon Master", 0);
        print_scan_game(&status, "csb", "Chaos Strikes Back", 0);
        print_scan_game(&status, "dm2",
                        "Dungeon Master II: The Legend of Skullkeep", 0);
        print_scan_game(&status, "nexus", "Dungeon Master Nexus", 0);
        print_scan_game(&status, "theron", "Theron's Quest", 0);
    }
    printf("\nNon-essential intro/title files are optional and do not block launch.\n");
    {
        int missing = asset_scan_missing_extractor_count();
        if (missing > 0) {
            int i;
            printf("\nExternal archive candidates skipped:\n");
            for (i = 0; i < missing; ++i) {
                const char* archivePath =
                    asset_scan_missing_extractor_path(i);
                if (asset_external_archive_tool_available(archivePath)) {
                    printf("  %s\n    restart with --enable-external-archive-tools to scan\n",
                           archivePath);
                } else {
                    printf("  %s\n    install one of: %s\n",
                           archivePath,
                           asset_scan_missing_extractor_tools(i));
                }
            }
        }
    }
    return 0;
}

static int is_game_id(const char* value) {
    return value &&
           (strcmp(value, "dm1") == 0 ||
            strcmp(value, "csb") == 0 ||
            strcmp(value, "dm2") == 0 ||
            strcmp(value, "nexus") == 0 ||
            strcmp(value, "theron") == 0);
}

static int is_value_option(const char* value) {
    static const char* const options[] = {
        "--script", "--data-dir", "--lang", "--theron-native",
        "--theron-vram-snapshot", "--theron-vce-snapshot",
        "--theron-vdc-state", "--theron-vdc-sat", "--theron-vdc-io",
        "--boot-probe-expect-phase", "--boot-probe-expect-party",
        "--boot-probe-expect-asset-md5", "--save", "--csb-new-adventure",
        "--boot-probe-expect-startup-animation",
        "--dm2-english-companion", "--ra-user", "--ra-token"
    };
    size_t i;

    if (!value) return 0;
    for (i = 0U; i < sizeof(options) / sizeof(options[0]); ++i) {
        if (strcmp(value, options[i]) == 0) return 1;
    }
    return 0;
}

static int is_option_token(const char* value) {
    return value &&
           ((value[0] == '-' && value[1] == '-') ||
            strcmp(value, "-h") == 0 ||
            strcmp(value, "-v") == 0 ||
            strncmp(value, "\xE2\x80\x94", 3U) == 0 || /* em dash */
            strncmp(value, "\xE2\x80\x93", 3U) == 0);  /* en dash */
}

/* Accept the conventional --option=value spelling as well as the space form.
 * The two typographic dash aliases make a pasted command from macOS Notes,
 * Messages or rich-text documentation recoverable instead of inexplicably
 * reporting an unknown argument.  They are deliberately limited to --game:
 * game selection is the command most commonly copied verbatim from the
 * launcher documentation, and accepting arbitrary Unicode option prefixes
 * would make misspelled switches harder to diagnose. */
static int is_game_option_name(const char* value) {
    return value &&
           (strcmp(value, "--game") == 0 ||
            strcmp(value, "\xE2\x80\x94game") == 0 || /* em dash */
            strcmp(value, "\xE2\x80\x93game") == 0);  /* en dash */
}

static const char* game_option_inline_value(const char* value) {
    static const char* const prefixes[] = {
        "--game=",
        "\xE2\x80\x94game=", /* em dash */
        "\xE2\x80\x93game="  /* en dash */
    };
    size_t i;
    if (!value) return NULL;
    for (i = 0U; i < sizeof(prefixes) / sizeof(prefixes[0]); ++i) {
        size_t length = strlen(prefixes[i]);
        if (strncmp(value, prefixes[i], length) == 0 && value[length] != '\0') {
            return value + length;
        }
    }
    return NULL;
}

static int parse_presentation_mode(const char* value, int* out_mode) {
    if (!value || !out_mode) return 0;
    if (strcmp(value, "v1") == 0 || strcmp(value, "0") == 0) {
        *out_mode = M12_PRESENTATION_V1_ORIGINAL;
    } else if (strcmp(value, "v20") == 0 || strcmp(value, "1") == 0) {
        *out_mode = M12_PRESENTATION_V20_FILTERED;
    } else if (strcmp(value, "v21") == 0 || strcmp(value, "2") == 0) {
        *out_mode = M12_PRESENTATION_V21_UPSCALED;
    } else if (strcmp(value, "v22") == 0 || strcmp(value, "3") == 0) {
        *out_mode = M12_PRESENTATION_V22_MODERN;
    } else {
        return 0;
    }
    return 1;
}

static int parse_architecture(const char* value, int* out_architecture) {
    if (!value || !out_architecture) return 0;
    if (strcmp(value, "auto") == 0) *out_architecture = M12_ARCH_AUTO;
    else if (strcmp(value, "pc") == 0 || strcmp(value, "dos") == 0)
        *out_architecture = M12_ARCH_PC;
    else if (strcmp(value, "amiga") == 0) *out_architecture = M12_ARCH_AMIGA;
    else if (strcmp(value, "atari-st") == 0 || strcmp(value, "atari") == 0 ||
             strcmp(value, "st") == 0)
        *out_architecture = M12_ARCH_ATARI_ST;
    else if (strcmp(value, "fm-towns") == 0 || strcmp(value, "fmtowns") == 0 ||
             strcmp(value, "fm_towns") == 0)
        *out_architecture = M12_ARCH_FM_TOWNS;
    else if (strcmp(value, "apple-iigs") == 0 || strcmp(value, "iigs") == 0)
        *out_architecture = M12_ARCH_APPLE_IIGS;
    else if (strcmp(value, "mac") == 0)
        *out_architecture = M12_ARCH_MAC;
    else if (strcmp(value, "pce") == 0 || strcmp(value, "pc-engine") == 0)
        *out_architecture = M12_ARCH_PCE;
    else if (strcmp(value, "saturn") == 0) *out_architecture = M12_ARCH_SATURN;
    else return 0;
    return 1;
}

/* Nexus is kept fail-closed in the native runtime until a source-owned Saturn
 * title/display consumer is captured.  This explicit route starts the user's
 * unmodified retail CUE in Mednafen instead; it neither decodes nor claims a
 * Firestaff-native title/menu.  No shell is involved, so paths with spaces
 * (including the retail disc name) remain exact arguments. */
static int launch_nexus_mednafen(const char* mednafen,
                                 const char* bios,
                                 const char* requested_disc,
                                 const char* data_dir) {
    Firestaff_NexusMednafenLaunch launch;
    int rc;
    if (!Firestaff_NexusMednafen_Discover(data_dir, mednafen, requested_disc,
                                          bios, &launch)) {
        fprintf(stderr,
                "firestaff: Nexus Mednafen launch needs an executable, a readable .cue and (if supplied) a readable BIOS\n");
        return 2;
    }
    printf("FIRESTAFF NEXUS EXTERNAL LAUNCH: emulator=%s disc=%s bios=%s\n",
           launch.emulator, launch.disc,
           launch.hasBios ? launch.bios : "configured-by-mednafen");
    fflush(stdout);
    rc = Firestaff_NexusMednafen_Launch(&launch);
    if (rc < 0) {
        fprintf(stderr, "firestaff: could not start Mednafen\n");
        return 1;
    }
    return rc;
}

int main(int argc, char** argv) {
    M11_PhaseA_Options opts;
    int scanData = 0;
    int verbose = 0;
    int debug = 0;
    int debugFullRedraw = 0;
    const char *csbNewAdventureSource = NULL;
    int platformOverrideSpecified = 0;
    int theronAuthenticatedFallback = 0;
    int enableExternalArchiveTools = 0;
    const char* theronVramSnapshot = NULL;
    const char* theronVceSnapshot = NULL;
    const char* theronVdcStateSnapshot = NULL;
    const char* theronVdcSatSnapshot = NULL;
    const char* theronVdcIoTrace = NULL;
    const char* nexusMednafen = NULL;
    const char* nexusDisc = NULL;
    const char* nexusBios = NULL;
    const char* theronNative = NULL;
    char theronNativePath[FSP_PATH_MAX] = {0};
    M11_PhaseA_SetDefaultOptions(&opts);

    for (int i = 1; i < argc; ++i) {
        const char* a = argv[i];
        const char* inlineGameId;
        if (is_value_option(a) &&
            (i + 1 >= argc || !argv[i + 1][0] ||
             is_option_token(argv[i + 1]))) {
            fprintf(stderr, "firestaff: %s requires a value\n", a);
            return 2;
        }
        if (strcmp(a, "--help") == 0 || strcmp(a, "-h") == 0) {
            usage(stdout, argv[0], 0);
            return 0;
        }
        if (strcmp(a, "--help-dev") == 0) {
            usage(stdout, argv[0], 1);
            return 0;
        }
        if (strcmp(a, "--duration") == 0) {
            char* end = NULL;
            long duration;
            const char* value;
            if (i + 1 >= argc || strcmp(argv[i + 1], "--version") == 0) {
                fprintf(stderr,
                        "firestaff: --duration requires an integer >= -1\n");
                return 2;
            }
            value = argv[++i];
            errno = 0;
            duration = strtol(value, &end, 10);
            if (errno == ERANGE || end == value || *end != '\0' ||
                duration < -1 || duration > INT_MAX) {
                fprintf(stderr,
                        "firestaff: --duration must be an integer >= -1\n");
                return 2;
            }
            opts.durationMs = (int)duration;
            continue;
        }
        if (strcmp(a, "--width") == 0) {
            if (i + 1 >= argc ||
                !parse_window_dimension(argv[++i], M11_MAX_WINDOW_WIDTH, &opts.windowWidth)) {
                fprintf(stderr,
                        "firestaff: --width must be an integer from 1 through %d\n",
                        M11_MAX_WINDOW_WIDTH);
                return 2;
            }
            /* An explicit size describes a windowed presentation.  The
             * launcher may still be maximized by the saved default, but a
             * requested small/large Mac window must not be silently lost. */
            opts.windowModeOverride = M11_WINDOW_MODE_WINDOWED;
            continue;
        }
        if (strcmp(a, "--height") == 0) {
            if (i + 1 >= argc ||
                !parse_window_dimension(argv[++i], M11_MAX_WINDOW_HEIGHT, &opts.windowHeight)) {
                fprintf(stderr,
                        "firestaff: --height must be an integer from 1 through %d\n",
                        M11_MAX_WINDOW_HEIGHT);
                return 2;
            }
            opts.windowModeOverride = M11_WINDOW_MODE_WINDOWED;
            continue;
        }
        if (strcmp(a, "--script") == 0 && i + 1 < argc) {
            opts.script = argv[++i];
            continue;
        }
        if (strcmp(a, "--data-dir") == 0 && i + 1 < argc) {
            opts.dataDir = argv[++i];
            continue;
        }
        if (strcmp(a, "--lang") == 0 && i + 1 < argc) {
            if (!parse_ui_language(argv[++i], &opts.languageOverride)) {
                fprintf(stderr, "firestaff: --lang requires a supported code or auto\n");
                return 2;
            }
            continue;
        }
        if (strcmp(a, "--theron-native-mouse") == 0) {
            opts.theronNativeMouse = 1;
            continue;
        }
        if (strcmp(a, "--theron-native") == 0 && i + 1 < argc) {
            theronNative = argv[++i];
            if (!opts.gameId) {
                opts.gameId = "theron";
            }
            opts.directLaunch = 1;
            continue;
        }
        if (strcmp(a, "--csb-hint-oracle") == 0) {
            opts.csbHintOracle = 1;
            opts.directLaunch = 1;
            continue;
        }
        if (strcmp(a, "--csb-utility-disk") == 0) {
            opts.csbFmtownsUtilityDisk = 1;
            if (!opts.gameId) {
                opts.gameId = "csb";
            }
            opts.directLaunch = 1;
            continue;
        }
        if (strcmp(a, "--theron-authenticated-fallback") == 0) {
            theronAuthenticatedFallback = 1;
            continue;
        }
        if (strcmp(a, "--enable-external-archive-tools") == 0) {
            enableExternalArchiveTools = 1;
            continue;
        }
        if (strcmp(a, "--theron-vram-snapshot") == 0 && i + 1 < argc) {
            theronVramSnapshot = argv[++i];
            continue;
        }
        if (strcmp(a, "--theron-vce-snapshot") == 0 && i + 1 < argc) {
            theronVceSnapshot = argv[++i];
            continue;
        }
        if (strcmp(a, "--theron-vdc-state") == 0 && i + 1 < argc) {
            theronVdcStateSnapshot = argv[++i];
            continue;
        }
        if (strcmp(a, "--theron-vdc-sat") == 0 && i + 1 < argc) {
            theronVdcSatSnapshot = argv[++i];
            continue;
        }
        if (strcmp(a, "--theron-vdc-io") == 0 && i + 1 < argc) {
            theronVdcIoTrace = argv[++i];
            continue;
        }
        if (strcmp(a, "--scan-data") == 0 ||
            strcmp(a, "--scan-game-data") == 0) {
            scanData = 1;
            continue;
        }
        if (strcmp(a, "--verbose") == 0 || strcmp(a, "-v") == 0) {
            verbose = 1;
            continue;
        }
        if (strcmp(a, "--debug") == 0) {
            debug = 1;
            verbose = 1;
            continue;
        }
        if (strcmp(a, "--debug-full-redraw") == 0) {
            debug = 1;
            verbose = 1;
            debugFullRedraw = 1;
            continue;
        }
        if (strcmp(a, "--boot-probe") == 0) {
            opts.bootProbe = 1;
            opts.directLaunch = 1;
            continue;
        }
        if (strcmp(a, "--boot-probe-frames") == 0) {
            char* end = NULL;
            long frames;
            const char* value;
            if (i + 1 >= argc ||
                strcmp(argv[i + 1], "--version") == 0) {
                fprintf(stderr,
                        "firestaff: --boot-probe-frames requires an integer >= 0\n");
                return 2;
            }
            value = argv[++i];
            errno = 0;
            frames = strtol(value, &end, 10);
            if (errno == ERANGE || end == value || *end != '\0' ||
                frames < 0 || frames > INT_MAX) {
                fprintf(stderr,
                        "firestaff: --boot-probe-frames must be an integer >= 0\n");
                return 2;
            }
            opts.bootProbeFrames = (int)frames;
            continue;
        }
        if (strcmp(a, "--boot-probe-expect-phase") == 0 && i + 1 < argc) {
            opts.bootProbeExpectPhase = argv[++i];
            continue;
        }
        if (strcmp(a, "--boot-probe-expect-runtime") == 0) {
            opts.bootProbeExpectRuntime = 1;
            continue;
        }
        if (strcmp(a, "--boot-probe-expect-party") == 0 && i + 1 < argc) {
            if (!parse_party_triplet(argv[++i],
                                     &opts.bootProbeExpectPartyX,
                                     &opts.bootProbeExpectPartyY,
                                     &opts.bootProbeExpectPartyDir)) {
                fprintf(stderr,
                        "firestaff: --boot-probe-expect-party requires x,y,dir\n");
                return 2;
            }
            opts.bootProbeExpectParty = 1;
            continue;
        }
        if (strcmp(a, "--boot-probe-expect-champions") == 0) {
            if (!parse_option_integer(argc, argv, &i, a, 0, INT_MAX,
                                      &opts.bootProbeExpectChampionCount)) return 2;
            opts.bootProbeExpectChampions = 1;
            continue;
        }
        if (strcmp(a, "--boot-probe-expect-level-loaded") == 0) {
            int value;
            if (!parse_option_integer(argc, argv, &i, a, 0, 1, &value)) return 2;
            opts.bootProbeExpectLevelLoaded = value;
            continue;
        }
        if (strcmp(a, "--boot-probe-expect-asset-md5") == 0 && i + 1 < argc) {
            opts.bootProbeExpectAssetMd5 = argv[++i];
            continue;
        }
        if (strcmp(a, "--boot-probe-expect-map") == 0) {
            if (!parse_option_integer(argc, argv, &i, a, 0, INT_MAX,
                                      &opts.bootProbeExpectMapIndex)) return 2;
            opts.bootProbeExpectMap = 1;
            continue;
        }
        if (strcmp(a, "--boot-probe-expect-runtime-tick-min") == 0) {
            if (!parse_option_integer(argc, argv, &i, a, 0, INT_MAX,
                                      &opts.bootProbeExpectRuntimeTickMin)) return 2;
            continue;
        }
        if (strcmp(a, "--boot-probe-expect-runtime-tick-max") == 0) {
            if (!parse_option_integer(argc, argv, &i, a, 0, INT_MAX,
                                      &opts.bootProbeExpectRuntimeTickMax)) return 2;
            continue;
        }
        if (strcmp(a, "--boot-probe-expect-startup-active") == 0) {
            if (!parse_option_integer(argc, argv, &i, a, 0, 1,
                                      &opts.bootProbeExpectStartupActive)) return 2;
            continue;
        }
        if (strcmp(a, "--boot-probe-expect-startup-frame-min") == 0) {
            if (!parse_option_integer(argc, argv, &i, a, 0, INT_MAX,
                                      &opts.bootProbeExpectStartupFrameMin)) return 2;
            continue;
        }
        if (strcmp(a, "--boot-probe-expect-startup-frame-max") == 0) {
            if (!parse_option_integer(argc, argv, &i, a, 0, INT_MAX,
                                      &opts.bootProbeExpectStartupFrameMax)) return 2;
            continue;
        }
        if (strcmp(a, "--boot-probe-expect-startup-animation") == 0 &&
            i + 1 < argc) {
            opts.bootProbeExpectStartupAnimation = argv[++i];
            continue;
        }
        if (strcmp(a, "--boot-probe-expect-startup-animation-active") == 0) {
            if (!parse_option_integer(argc, argv, &i, a, 0, 1,
                                      &opts.bootProbeExpectStartupAnimationActive)) return 2;
            continue;
        }
        if (strcmp(a, "--boot-probe-expect-title-frame-min") == 0) {
            if (!parse_option_integer(argc, argv, &i, a, 0, INT_MAX,
                                      &opts.bootProbeExpectTitleFrameMin)) return 2;
            continue;
        }
        if (strcmp(a, "--boot-probe-expect-title-frame-max") == 0) {
            if (!parse_option_integer(argc, argv, &i, a, 0, INT_MAX,
                                      &opts.bootProbeExpectTitleFrameMax)) return 2;
            continue;
        }
        if (strcmp(a, "--boot-probe-expect-title-frame-boundary") == 0) {
            if (!parse_option_integer(argc, argv, &i, a, 0, INT_MAX,
                                      &opts.bootProbeExpectTitleFrameBoundary)) return 2;
            continue;
        }
        if (strcmp(a, "--boot-probe-expect-title-ready") == 0) {
            if (!parse_option_integer(argc, argv, &i, a, 0, 1,
                                      &opts.bootProbeExpectTitleReady)) return 2;
            continue;
        }
        if (strcmp(a, "--boot-probe-expect-dm1-hoc-full-graphics") == 0) {
            opts.bootProbeExpectDm1HoCFullGraphics = 1;
            continue;
        }
        if (strcmp(a, "--boot-probe-expect-dm1-hoc-release-app-capture") == 0) {
            opts.bootProbeExpectDm1HoCReleaseAppCapture = 1;
            continue;
        }
        if (is_game_option_name(a)) {
            if (i + 1 >= argc) {
                fprintf(stderr,
                        "firestaff: --game requires dm1, csb, dm2, nexus, or theron\n");
                return 2;
            }
            const char* gameId = argv[++i];
            if (!is_game_id(gameId)) {
                fprintf(stderr,
                        "firestaff: --game requires dm1, csb, dm2, nexus, or theron\n");
                return 2;
            }
            opts.gameId = gameId;
            opts.directLaunch = 1;
            continue;
        }
        inlineGameId = game_option_inline_value(a);
        if (inlineGameId) {
            if (!is_game_id(inlineGameId)) {
                fprintf(stderr,
                        "firestaff: --game requires dm1, csb, dm2, nexus, or theron\n");
                return 2;
            }
            opts.gameId = inlineGameId;
            opts.directLaunch = 1;
            continue;
        }
        if (strcmp(a, "--platform") == 0) {
            if (i + 1 >= argc || is_option_token(argv[i + 1])) {
                fprintf(stderr,
                        "firestaff: --platform requires a value: auto, pc (dos), amiga, atari-st (atari, st), fm-towns (fmtowns, fm_towns), mac, pce (pc-engine), saturn, or apple-iigs (iigs)\n");
                return 2;
            }
            if (!parse_architecture(argv[++i], &opts.architectureOverride)) {
                fprintf(stderr,
                        "firestaff: --platform must be auto, pc (dos), amiga, atari-st (atari, st), fm-towns (fmtowns, fm_towns), mac, pce (pc-engine), saturn, or apple-iigs (iigs)\n");
                return 2;
            }
            platformOverrideSpecified = 1;
            continue;
        }
        if (strcmp(a, "--fm-towns") == 0) {
            opts.architectureOverride = M12_ARCH_FM_TOWNS;
            platformOverrideSpecified = 1;
            continue;
        }
        if (strcmp(a, "--csb-fmtowns-ja") == 0) {
            opts.csbFmtownsJapanese = 1;
            opts.architectureOverride = M12_ARCH_FM_TOWNS;
            continue;
        }
        if (strcmp(a, "--dm1-fmtowns-ja") == 0) {
            opts.dm1FmtownsJapanese = 1;
            opts.architectureOverride = M12_ARCH_FM_TOWNS;
            continue;
        }
        if (strcmp(a, "--amiga") == 0) {
            opts.architectureOverride = M12_ARCH_AMIGA;
            platformOverrideSpecified = 1;
            continue;
        }
        if (strcmp(a, "--save") == 0 && i + 1 < argc) {
            opts.savePath = argv[++i];
            continue;
        }
        if (strcmp(a, "--csb-new-adventure") == 0 && i + 1 < argc) {
            csbNewAdventureSource = argv[++i];
            opts.gameId = "csb";
            opts.directLaunch = 1;
            continue;
        }
        if (strcmp(a, "--dm2-english-companion") == 0 && i + 1 < argc) {
            opts.dm2EnglishCompanionPath = argv[++i];
            continue;
        }
        if (strcmp(a, "--retroachievements") == 0) {
            opts.retroAchievementsEnabled = 1;
            continue;
        }
        if (strcmp(a, "--ra-user") == 0 && i + 1 < argc) {
            opts.retroAchievementsUser = argv[++i];
            continue;
        }
        if (strcmp(a, "--ra-token") == 0 && i + 1 < argc) {
            opts.retroAchievementsToken = argv[++i];
            continue;
        }
        if (strcmp(a, "--ra-hardcore") == 0) {
            if (!parse_option_integer(argc, argv, &i, a, 0, 1,
                                      &opts.retroAchievementsHardcore)) return 2;
            continue;
        }
        if (strcmp(a, "--menu") == 0) {
            opts.menuRequested = 1;
            opts.directLaunch = 0;
            continue;
        }
        if (strcmp(a, "--version") == 0) {
            printf("Firestaff " FIRESTAFF_VERSION_STRING "\n");
            return 0;
        }
        if (strcmp(a, "--scale-mode") == 0 && i + 1 < argc) {
            if (!parse_scale_mode(argv[++i], &opts.scaleMode)) {
                fprintf(stderr,
                        "firestaff: --scale-mode must be 0..5 (1x, 2x, 3x, 4x, fit, stretch)\n");
                return 2;
            }
            opts.scaleModeOverride = 1;
            continue;
        }
        if (strcmp(a, "--presentation-mode") == 0 && i + 1 < argc) {
            if (!parse_presentation_mode(argv[++i],
                                         &opts.presentationModeOverride)) {
                fprintf(stderr,
                        "firestaff: --presentation-mode must be v1, v20, v21, or v22\n");
                return 2;
            }
            continue;
        }
        if (strcmp(a, "--fullscreen") == 0) {
            opts.windowModeOverride = M11_WINDOW_MODE_FULLSCREEN;
            continue;
        }
        if (strcmp(a, "--windowed") == 0) {
            opts.windowModeOverride = M11_WINDOW_MODE_WINDOWED;
            continue;
        }
        if (strcmp(a, "--no-vsync") == 0) {
            opts.vsyncOverride = 0;
            continue;
        }
        if (strcmp(a, "--no-music") == 0) {
            opts.musicEnabledOverride = 0;
            continue;
        }
        if (strcmp(a, "--music") == 0) {
            opts.musicEnabledOverride = 1;
            continue;
        }
        if (strcmp(a, "--fps") == 0) {
            opts.showFpsOverlay = 1;
            continue;
        }
        if (is_game_id(a)) {
            opts.gameId = a;
            opts.directLaunch = 1;
            continue;
        }
        fprintf(stderr, "firestaff: unknown argument '%s'\n", a);
        usage(stderr, argv[0], 0);
        return 2;
    }

    opts.verbose = verbose;
    opts.debug = debug;
    opts.debugFullRedraw = debugFullRedraw;
    /* A boot probe emits an M11 receipt after a direct selected-game launch;
     * it does not exercise M12 card navigation. Reject the conflicting
     * request instead of silently turning `--menu --boot-probe` into a
     * different test. */
    if (opts.menuRequested && opts.bootProbe) {
        fprintf(stderr,
                "firestaff: --boot-probe exercises direct launch and cannot be combined with --menu\n");
        return 2;
    }
    if (opts.menuRequested) {
        opts.directLaunch = 0;
    }

    if (opts.dm1FmtownsJapanese &&
        (!opts.gameId || strcmp(opts.gameId, "dm1") != 0 ||
         opts.architectureOverride != M12_ARCH_FM_TOWNS)) {
        fprintf(stderr,
                "firestaff: --dm1-fmtowns-ja requires --game dm1 and --platform fm-towns\n");
        return 2;
    }
    if (opts.csbFmtownsJapanese &&
        (!opts.gameId || strcmp(opts.gameId, "csb") != 0 ||
         opts.architectureOverride != M12_ARCH_FM_TOWNS)) {
        fprintf(stderr,
                "firestaff: --csb-fmtowns-ja requires --game csb and --platform fm-towns\n");
        return 2;
    }

    /* Reject impossible direct game/platform pairs before asset discovery,
     * which can otherwise spend time scanning archives for an edition that
     * does not exist in the launch catalogue. */
    if (opts.gameId && strcmp(opts.gameId, "csb") == 0 &&
        opts.architectureOverride == M12_ARCH_PC) {
        fprintf(stderr,
                "firestaff: CSB has no original DOS/PC release; use --platform amiga, atari-st, or fm-towns\n");
        return 1;
    }
    if (opts.gameId &&
        opts.architectureOverride > M12_ARCH_AUTO &&
        !M12_AssetStatus_GameSupportsArchitecture(
            opts.gameId, opts.architectureOverride)) {
        fprintf(stderr,
                "firestaff: game '%s' has no launchable version for --platform %s\n",
                opts.gameId,
                M12_Architecture_Label(opts.architectureOverride));
        return 2;
    }

    if (!((theronVramSnapshot == NULL && theronVceSnapshot == NULL &&
           theronVdcStateSnapshot == NULL && theronVdcSatSnapshot == NULL &&
           theronVdcIoTrace == NULL) ||
          (theronVramSnapshot != NULL && theronVceSnapshot != NULL &&
           theronVdcStateSnapshot != NULL && theronVdcSatSnapshot != NULL &&
           theronVdcIoTrace != NULL))) {
        fprintf(stderr,
                "firestaff: Theron VRAM, VCE, VDC-state, SAT and VDC-I/O must be supplied together\n");
        return 2;
    }
    if (theronVramSnapshot &&
        (!opts.gameId || strcmp(opts.gameId, "theron") != 0)) {
        fprintf(stderr,
                "firestaff: Theron VRAM/VCE snapshots require --game theron\n");
        return 2;
    }
    if (theronVramSnapshot) {
#if defined(_WIN32)
        _putenv_s("FIRESTAFF_THERON_VRAM_SNAPSHOT", theronVramSnapshot);
        _putenv_s("FIRESTAFF_THERON_VCE_SNAPSHOT", theronVceSnapshot);
        _putenv_s("FIRESTAFF_THERON_VDC_STATE_SNAPSHOT", theronVdcStateSnapshot);
        _putenv_s("FIRESTAFF_THERON_VDC_SAT_SNAPSHOT", theronVdcSatSnapshot);
        _putenv_s("FIRESTAFF_THERON_VDC_IO_TRACE", theronVdcIoTrace);
#else
        setenv("FIRESTAFF_THERON_VRAM_SNAPSHOT", theronVramSnapshot, 1);
        setenv("FIRESTAFF_THERON_VCE_SNAPSHOT", theronVceSnapshot, 1);
        setenv("FIRESTAFF_THERON_VDC_STATE_SNAPSHOT", theronVdcStateSnapshot, 1);
        setenv("FIRESTAFF_THERON_VDC_SAT_SNAPSHOT", theronVdcSatSnapshot, 1);
        setenv("FIRESTAFF_THERON_VDC_IO_TRACE", theronVdcIoTrace, 1);
#endif
    }

    if (theronAuthenticatedFallback) {
#if defined(_WIN32)
        _putenv_s("FIRESTAFF_THERON_ALLOW_AUTHENTICATED_FALLBACK", "1");
#else
        setenv("FIRESTAFF_THERON_ALLOW_AUTHENTICATED_FALLBACK", "1", 1);
#endif
    }

    if (enableExternalArchiveTools) {
#if defined(_WIN32)
        _putenv_s("FIRESTAFF_ENABLE_EXTERNAL_ARCHIVE_TOOLS", "1");
#else
        setenv("FIRESTAFF_ENABLE_EXTERNAL_ARCHIVE_TOOLS", "1", 1);
#endif
    }

    if (opts.theronNativeMouse && !theronNative) {
        fprintf(stderr, "firestaff: --theron-native-mouse requires --theron-native us|jp\n");
        return 2;
    }

    if (scanData) {
        return run_data_scan(opts.dataDir, verbose);
    }

    if (theronNative) {
        if (opts.gameId && strcmp(opts.gameId, "theron") != 0) {
            fprintf(stderr,
                    "firestaff: --theron-native can only be used with --game theron\n");
            return 2;
        }
        if ((strcmp(theronNative, "us") != 0 &&
             strcmp(theronNative, "jp") != 0) ||
            !opts.gameId || strcmp(opts.gameId, "theron") != 0 ||
            !resolve_theron_native_track02(
                opts.dataDir, theronNative, theronNativePath)) {
            fprintf(stderr,
                    "firestaff: --theron-native requires us|jp and that region's hash-verified Track 02; external archives require --enable-external-archive-tools\n");
            return 2;
        }
        /* Pass the exact regional file into the existing hash-first scanner.
         * No sibling edition can become a fallback after this point. */
        opts.dataDir = theronNativePath;
    }

    if (nexusMednafen || nexusDisc || nexusBios) {
        if (!nexusMednafen) {
            fprintf(stderr,
                    "firestaff: --nexus-disc and --nexus-bios require --nexus-mednafen\n");
            return 2;
        }
        if (!opts.gameId || strcmp(opts.gameId, "nexus") != 0) {
            fprintf(stderr,
                    "firestaff: --nexus-mednafen requires --game nexus\n");
            return 2;
        }
        if (opts.bootProbe) {
            fprintf(stderr,
                    "firestaff: --nexus-mednafen cannot be combined with --boot-probe\n");
            return 2;
        }
        return launch_nexus_mednafen(nexusMednafen, nexusBios, nexusDisc,
                                     opts.dataDir);
    }

    if (opts.bootProbe && !opts.gameId) {
        fprintf(stderr, "firestaff: --boot-probe requires --game <id>\n");
        return 2;
    }
    if (opts.csbHintOracle && (!opts.dataDir || !opts.dataDir[0])) {
        fprintf(stderr,
                "firestaff: --csb-hint-oracle requires --data-dir\n");
        return 2;
    }
    if (opts.csbHintOracle && opts.gameId &&
        strcmp(opts.gameId, "csb") != 0) {
        fprintf(stderr,
                "firestaff: --csb-hint-oracle requires --game csb\n");
        return 2;
    }
    if (opts.csbHintOracle && opts.csbFmtownsUtilityDisk) {
        fprintf(stderr,
                "firestaff: --csb-hint-oracle and --csb-utility-disk cannot be combined\n");
        return 2;
    }
    if (opts.csbFmtownsUtilityDisk &&
        (!opts.gameId || strcmp(opts.gameId, "csb") != 0)) {
        fprintf(stderr, "firestaff: --csb-utility-disk requires CSB FM Towns media\n");
        return 2;
    }
    if (opts.csbFmtownsUtilityDisk && platformOverrideSpecified &&
        opts.architectureOverride != M12_ARCH_FM_TOWNS) {
        fprintf(stderr,
                "firestaff: --csb-utility-disk requires --platform fm-towns\n");
        return 2;
    }
    if (opts.csbFmtownsUtilityDisk) {
        opts.architectureOverride = M12_ARCH_FM_TOWNS;
    }
    if (csbNewAdventureSource) {
        static char newAdventurePath[1024];
        int platform =
            csb_v1_new_adventure_save_platform_pc34(csbNewAdventureSource);
        CSB_V1_NewAdventureResult result = CSB_V1_NEW_ADVENTURE_ERR_WRITE;
        if (!opts.dataDir || !opts.dataDir[0]) {
            fprintf(stderr,
                    "firestaff: --csb-new-adventure requires --data-dir\n");
            return 2;
        }
        if (csb_v1_new_adventure_destination_pc34(
                csbNewAdventureSource, newAdventurePath,
                sizeof(newAdventurePath)))
            result = csb_v1_new_adventure_create_file_pc34(
                opts.dataDir, csbNewAdventureSource, newAdventurePath, 0,
                (uint32_t)time(NULL));
        if (result != CSB_V1_NEW_ADVENTURE_OK) {
            fprintf(stderr, "firestaff: --csb-new-adventure failed: %s\n",
                    result == CSB_V1_NEW_ADVENTURE_ERR_SOURCE
                        ? "not an Atari ST or Amiga CSB save with a party"
                    : result == CSB_V1_NEW_ADVENTURE_ERR_NOT_PRISON
                        ? "this party has already left the prison"
                    : result == CSB_V1_NEW_ADVENTURE_ERR_NO_MINI
                        ? "no original MINI.DAT found below --data-dir"
                        : "the new save could not be written");
            return 3;
        }
        fprintf(stdout, "CSB NEW ADVENTURE: %s\n", newAdventurePath);
        opts.savePath = newAdventurePath;
        if (!platformOverrideSpecified) {
            opts.architectureOverride = platform == 1 ? M12_ARCH_ATARI_ST
                                                      : M12_ARCH_AMIGA;
            platformOverrideSpecified = 1;
        }
    }
    if (opts.savePath && !opts.csbHintOracle && !opts.gameId) {
        fprintf(stderr, "firestaff: --save requires --game <id>\n");
        return 2;
    }
    if (opts.dm2EnglishCompanionPath &&
        (!opts.gameId || strcmp(opts.gameId, "dm2") != 0)) {
        fprintf(stderr,
                "firestaff: --dm2-english-companion requires --game dm2\n");
        return 2;
    }

#ifdef FIRESTAFF_DM1_MODERN_GL_AVAILABLE
    dm1_modern_backend_register(render_dm1_modern_gl,&dm1ModernGlAdapter);
    dm1_modern_backend_register_materials(render_dm1_modern_gl,&dm1ModernGlAdapter);
    dm1_modern_backend_register_present_only(render_dm1_modern_gl,&dm1ModernGlAdapter);
    dm1_modern_backend_register_present(present_dm1_modern_gl,&dm1ModernGlAdapter);
    dm1_modern_backend_register_upscale(dm1_modern_gl_adapter_upscale,&dm1ModernGlAdapter);
    dm1_modern_backend_register_lateral(dm1_modern_gl_adapter_lateral_hdr,&dm1LateralGlAdapter);
    M11_Dm2Modern_SetRenderer(dm2_modern_gl_render);
    M11_Dm2Modern_SetBodies(dm2_modern_body_known);
    M12_StartupMenu_SetDm2ModernAvailable(1);
#endif
    int rc = M11_PhaseA_Run(&opts);
#ifdef FIRESTAFF_DM1_MODERN_GL_AVAILABLE
    M12_StartupMenu_SetDm2ModernAvailable(0);
    M11_Dm2Modern_SetRenderer(NULL);
    dm2_modern_gl_close();
    dm1_modern_backend_register_lateral(NULL,NULL);
    dm1_modern_gl_adapter_destroy(&dm1LateralGlAdapter);
    dm1_modern_backend_register_upscale(NULL,NULL);
    dm1_modern_backend_register_present(NULL,NULL);
    dm1_modern_backend_register_present_only(NULL,NULL);
    dm1_modern_backend_register_materials(NULL,NULL);
    dm1_modern_backend_register(NULL,NULL);
    dm1_modern_gl_adapter_destroy(&dm1ModernGlAdapter);
#endif
    if (rc != 0) {
        fprintf(stderr, "firestaff: phase-a run failed (rc=%d)\n", rc);
        return 1;
    }
    return 0;
}
