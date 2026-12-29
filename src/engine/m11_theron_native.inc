/* M11 host ownership for the native Theron machine. Included by
 * m11_game_view.c after the palette helper. */
#include "m11_theron_native.h"
#include "m11_theron_native_clock.h"
#include "theron_native_relative_mouse.h"
#include "theron_v1_cd_toc.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_native_zip.h"
#include "theron_v1_native_jp_zip.h"
#include "theron_v1_cd_transfer.h"
#include "theron_v1_track19_inventory.h"
#include "theron_v1_native_bram_file.h"
#include "firestaff_audio_device.h"
#include <limits.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    TheronV1NativeFrontend *session;
    Theron_V1_Viewport *viewport;
    uint8_t *track02,*track19,*ram,*cd,*backup,*jp_font,*jp_font_small;
    size_t size02,size19;
    TheronV1NativeZip zip;
    TheronV1NativeJpZip jpzip;
    char cue[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
    char ccd[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
    char img[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
    char save_path[FSP_PATH_MAX];
    FILE *backup_lock;
    uint8_t saved_backup[THERON_NATIVE_BRAM_BYTES], observed_backup[THERON_NATIVE_BRAM_BYTES];
    uint64_t backup_changed_ns, backup_attempt_ns;
    bool backup_exists, backup_ready;
    SDL_AudioStream *stream;
    TheronNativeRelativeMouse relative_mouse;
    bool relative_mouse_warned;
    int stream_volume;
    bool stream_volume_set;
    M11TheronNativeClock clock;
    uint64_t deadline_ns,native_frames;
    uint8_t open_bus;
    bool frame_waiting,stopped,debug_game_started,stream_paused;
} M11_TheronNativeOwner;

static bool m11_theron_native_read(void *ctx,uint32_t a,uint8_t *v)
{
    M11_TheronNativeOwner *o=ctx;
    if (!o || !v || a<0x1fe000u || a>0x1fffffu) return false;
    *v=o->open_bus;
    return true;
}
static bool m11_theron_native_write(void *ctx,uint32_t a,uint8_t v)
{
    M11_TheronNativeOwner *o=ctx;
    if (!o || a<0x1fe000u || a>0x1fffffu) return false;
    o->open_bus=v;
    return true;
}
static uint8_t *m11_theron_native_load(const char *path,size_t *size)
{
    FILE *f=path ? fopen(path,"rb") : NULL;
    if (!f) return NULL;
    if (fseek(f,0,SEEK_END)) { fclose(f); return NULL; }
    long n=ftell(f);
    if (n<=0 || n>128L*1024L*1024L || fseek(f,0,SEEK_SET)) { fclose(f); return NULL; }
    uint8_t *p=malloc((size_t)n);
    if (!p || fread(p,1,(size_t)n,f)!=(size_t)n) { free(p); fclose(f); return NULL; }
    fclose(f); *size=(size_t)n; return p;
}
#include "m11_theron_native_save.inc"
/* Project MODE1 user sectors directly from the authenticated original IMG. */
static uint8_t *m11_theron_native_project_clonecd(const char *img,uint32_t first,
    size_t sectors,size_t *size)
{
    FILE *f=fopen(img,"rb");
    if (!f || sectors>SIZE_MAX/2048u || first>LONG_MAX/2352u ||
        fseek(f,(long)first*2352L,SEEK_SET)) {
        if (f) fclose(f);
        return NULL;
    }
    uint8_t *data=malloc(sectors*2048u),sector[2352];
    bool ok=data!=NULL;
    for (size_t i=0;ok && i<sectors;i++) {
        ok=fread(sector,1,sizeof sector,f)==sizeof sector;
        if (ok) memcpy(data+i*2048u,sector+16,2048u);
    }
    fclose(f);
    if (!ok) { free(data); return NULL; }
    *size=sectors*2048u;
    return data;
}
static void m11_theron_native_close(M11_TheronNativeOwner *o)
{
    if (!o) return;
    (void)theron_native_relative_mouse_update(&o->relative_mouse,NULL);
    m11_theron_native_save(o,true);
    if (o->backup_lock) fclose(o->backup_lock);
    if (o->stream) SDL_DestroyAudioStream(o->stream);
    theron_v1_native_frontend_close(o->session);
    if (o->viewport) { theron_vp_free(o->viewport); free(o->viewport); }
    if (o->jpzip.cue) theron_v1_native_jp_zip_close(&o->jpzip);
    else if (o->zip.img) theron_v1_native_zip_close(&o->zip);
    else { free(o->track02); free(o->track19); }
    free(o->ram); free(o->cd); free(o->backup); free(o->jp_font); free(o->jp_font_small);
    free(o);
}
static M11_TheronNativeOwner *m11_theron_native_open(
    const char *path,const char *md5,const char *cue,const char *data_dir,
    const char *save_path,bool mouse)
{
    if (!path || !md5 || strlen(md5)!=32 || !data_dir) return NULL;
    /* An explicit CUE owns its companions, even when a sibling ZIP exists. */
    const char *selected_ext=strrchr(data_dir,'.');
    bool selected_cue=selected_ext &&
        (selected_ext[1]=='c' || selected_ext[1]=='C') &&
        (selected_ext[2]=='u' || selected_ext[2]=='U') &&
        (selected_ext[3]=='e' || selected_ext[3]=='E') && !selected_ext[4];
    bool selected_ccd=selected_ext &&
        (selected_ext[1]=='c' || selected_ext[1]=='C') &&
        (selected_ext[2]=='c' || selected_ext[2]=='C') &&
        (selected_ext[3]=='d' || selected_ext[3]=='D') && !selected_ext[4];
    char selected_sub[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY]={0};
    if (selected_cue) cue=data_dir;
    if (selected_ccd) cue=NULL;
    bool jp=!strcmp(md5,THERON_TRACK02_MD5_JP_BIN) ||
        !strcmp(md5,THERON_TRACK02_MD5_JP_ISO);
    const char *names_jp[]={"Dungeon Master - Theron's Quest (Japan) (Rev 1) (Track 19).bin","TQJP19.iso"};
    const char *names_us[]={"Dungeon Master - Theron's Quest (USA) (Track 19).bin","TQUS19.iso"};
    const char **names=jp ? names_jp : names_us;
    const char *ids_jp[]={THERON_V1_TRACK19_JP_REV1_RAW_MD5,"f9f069a5e489b91207f3156059b756f1"};
    const char *ids_us[]={THERON_V1_TRACK19_US_RAW_MD5,"51b40a17b92a30339957ba564aa0015c"};
    const char **ids=jp ? ids_jp : ids_us;
    char root[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY]={0},cue_root[sizeof root]={0};
    char candidate[sizeof root]={0};
    if (!FSP_ParentDir(root,sizeof root,path)) return NULL;
    if (cue && !FSP_ParentDir(cue_root,sizeof cue_root,cue)) return NULL;
    M11_TheronNativeOwner *o=calloc(1,sizeof *o);
    if (!o) return NULL;
    char archive[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
    bool packed_us=!strcmp(md5,THERON_TRACK02_MD5_US_CLONECD_BIN) &&
        theron_v1_native_zip_path(path,archive,sizeof archive);
    bool packed_jp=jp && !strcmp(md5,THERON_TRACK02_MD5_JP_BIN) &&
        theron_v1_native_zip_path(path,archive,sizeof archive);
    bool zip_opened=false;
    if (!packed_us && !packed_jp && !selected_cue && !selected_ccd && !strstr(path,"::")) {
        /* A loose Track 02 may have been selected from a directory that also
         * contains the complete original archive. Bind the verified package
         * before falling back to loose CUE/CloneCD companions. */
        char nested[sizeof root];
        const char *dirs[3]={root,data_dir,NULL};
        if (FSP_JoinPath(nested,sizeof nested,data_dir,"theron")) dirs[2]=nested;
        const char *leaf=jp ? "Dungeon-Master-Therons-Quest_TurboGrafx-CD_JA_Rev-1.zip"
                            : "Dungeon-Master-Therons-Quest_TurboGrafx-CD_EN.zip";
        for (unsigned i=0;i<3 && !zip_opened;i++) {
            if (!dirs[i] || !FSP_JoinPath(archive,sizeof archive,dirs[i],leaf) ||
                !FSP_FileExists(archive)) continue;
            zip_opened=jp ? theron_v1_native_jp_zip_open(archive,&o->jpzip)
                          : theron_v1_native_zip_open_us(archive,&o->zip);
        }
        if (zip_opened) { packed_jp=jp; packed_us=!jp; }
    }
    bool packed=packed_us || packed_jp;
    const char *id19=NULL;
    TheronV1CdToc toc={0};
    if (selected_ccd) {
        char track[sizeof selected_sub],hash[33];
        if (jp || strcmp(md5,THERON_TRACK02_MD5_US_CLONECD_BIN) ||
            strlen(data_dir)>=sizeof o->ccd ||
            !theron_v1_native_clonecd_paths_us(data_dir,o->img,sizeof o->img,
                selected_sub,sizeof selected_sub,track,sizeof track,&toc) ||
            strcmp(track,path) ||
            !m12_file_md5_hex(o->img,hash) || strcmp(hash,"45d0593e3574ac92bd5a2d0170eb5383") ||
            !m12_file_md5_hex(selected_sub,hash) || strcmp(hash,"0198f939a8b82dd03b75a93435f6d138"))
            goto fail;
        strcpy(o->ccd,data_dir);
        o->track02=m11_theron_native_project_clonecd(o->img,toc.tracks[1].start_lba,
            3221u,&o->size02);
        o->track19=m11_theron_native_project_clonecd(o->img,toc.tracks[18].start_lba,
            2922u,&o->size19);
        if (!o->track02 || !o->track19 ||
            !theron_v1_track02_raw_bytes_match_md5(o->track02,o->size02,THERON_TRACK02_MD5_US_ISO) ||
            !theron_v1_track02_raw_bytes_match_md5(o->track19,o->size19,"51b40a17b92a30339957ba564aa0015c"))
            goto fail;
        md5=THERON_TRACK02_MD5_US_ISO;
        id19="51b40a17b92a30339957ba564aa0015c";
    } else if (packed_jp) {
        if (!zip_opened && !theron_v1_native_jp_zip_open(archive,&o->jpzip)) goto fail;
        o->track02=o->jpzip.track02; o->size02=o->jpzip.size02;
        o->track19=o->jpzip.track19; o->size19=o->jpzip.size19;
        md5=THERON_TRACK02_MD5_JP_BIN;
        id19=THERON_V1_TRACK19_JP_REV1_RAW_MD5;
        toc=o->jpzip.toc;
    } else if (packed_us) {
        if (!zip_opened && !theron_v1_native_zip_open_us(archive,&o->zip)) goto fail;
        o->track02=o->zip.track02; o->size02=o->zip.size02;
        o->track19=o->zip.track19; o->size19=o->zip.size19;
        id19="51b40a17b92a30339957ba564aa0015c";
        md5=THERON_TRACK02_MD5_US_ISO;
        toc=o->zip.toc;
    } else {
    o->track02=m11_theron_native_load(path,&o->size02);
    const char *roots[]={root,cue_root,data_dir};
    for (unsigned r=0;r<3 && !o->track19;r++) for (unsigned i=0;i<2 && !o->track19;i++) {
        if (!roots[r][0] || !FSP_JoinPath(candidate,sizeof candidate,roots[r],names[i])) continue;
        size_t n=0;
        uint8_t *bytes=m11_theron_native_load(candidate,&n);
        if (!bytes) continue;
        TheronV1CdMedia *verified=theron_v1_cd_media_open_track19(bytes,n,ids[i]);
        if (!verified) { free(bytes); continue; }
        theron_v1_cd_media_close(verified);
        o->track19=bytes; o->size19=n; id19=ids[i];
    }
    if (!o->track02 || !o->track19) {
        fprintf(stderr, "Theron: native media requires an authenticated Track 02 and its matching Track 19. Select the complete original archive or disc descriptor\n");
        goto fail;
    }
    TheronV1CdMedia *m2=theron_v1_cd_media_open(o->track02,o->size02,md5);
    TheronV1CdMedia *m19=theron_v1_cd_media_open_track19(o->track19,o->size19,id19);
    bool toc_ok=false;
    if (m2 && m19 && jp && cue && strlen(cue)<sizeof o->cue &&
        theron_v1_cd_toc_resolve(cue,cue_root,m2,m19,&toc)) {
        strcpy(o->cue,cue); toc_ok=true;
    }
    if (m2 && m19 && !jp) {
        /* Prefer the original descriptor adjacent to the selected media.
         * The CloneCD resolver authenticates it before accepting the TOC. */
        const char *search[]={cue_root,root,data_dir};
        const char *leaves[]={"TQUS.ccd","Dungeon Master - Theron's Quest (USA).ccd"};
        for (unsigned r=0;r<3 && !toc_ok;r++) for (unsigned i=0;i<2 && !toc_ok;i++) {
            if (!search[r][0] || !FSP_JoinPath(o->ccd,sizeof o->ccd,search[r],leaves[i]) ||
                !FSP_JoinPath(o->img,sizeof o->img,search[r],i ?
                    "Dungeon Master - Theron's Quest (USA).img" : "TQUS.img")) continue;
            FILE *f=fopen(o->img,"rb");
            if (!f) continue;
            fclose(f);
            toc_ok=theron_v1_cd_toc_resolve_us_clonecd(o->ccd,&toc);
        }
    }
    theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
    if (!toc_ok) {
        fprintf(stderr, "Theron: native media requires the matching authenticated CUE or CloneCD descriptor\n");
        goto fail;
    }
    }
    o->ram=calloc(1,8192); o->cd=calloc(1,262144); o->backup=calloc(1,THERON_NATIVE_BRAM_BYTES);
    o->viewport=calloc(1,sizeof *o->viewport);
    if (!o->ram || !o->cd || !o->backup || !o->viewport ||
        !theron_vp_init(o->viewport)) goto fail;
    if (save_path && *save_path) {
        int n=snprintf(o->save_path,sizeof o->save_path,"%s",save_path);
        if (n<0 || (size_t)n>=sizeof o->save_path) goto fail;
    } else {
        char user_dir[FSP_PATH_MAX],save_dir[FSP_PATH_MAX];
        if (!FSP_GetUserDataDir(user_dir,sizeof user_dir) ||
            !FSP_JoinPath(save_dir,sizeof save_dir,user_dir,"saves/theron") ||
            !FSP_JoinPath(o->save_path,sizeof o->save_path,save_dir,
                jp ? "theron-native-jp.bram" : "theron-native-us.bram") ||
            !FSP_CreateDirectoryRecursive(save_dir)) goto fail;
    }
    /* Keep the same physical destination for locking and every later save,
     * even if a user changes a symlink during the session. */
    char resolved_save[FSP_PATH_MAX];
    if (!theron_v1_native_bram_resolve(resolved_save,sizeof resolved_save,o->save_path))
        goto fail;
    memcpy(o->save_path,resolved_save,strlen(resolved_save)+1u);
    o->backup_lock=theron_v1_native_bram_lock(o->save_path);
    if (!o->backup_lock ||
        !theron_v1_native_bram_load(o->save_path,o->backup,&o->backup_exists)) goto fail;
    bool empty_backup=false;
    if (o->backup_exists &&
        !theron_v1_native_bram_formatted(o->backup,&empty_backup)) {
        fprintf(stderr,"Theron: invalid native backup RAM directory, preserving file\n");
        goto fail;
    }
    /* Validate a Theron record when present. Other games' valid records
     * remain available to the guest and must survive an eventual append. */
    if (o->backup_exists && !empty_backup) {
        if (!theron_v1_native_bram_game_valid(o->backup)) {
            fprintf(stderr,"Theron: invalid native backup RAM%s\n",
                save_path && *save_path ? " supplied with --save" : " in the default save file");
            goto fail;
        }
    }
    memcpy(o->saved_backup,o->backup,THERON_NATIVE_BRAM_BYTES);
    memcpy(o->observed_backup,o->backup,THERON_NATIVE_BRAM_BYTES);
    o->backup_ready=true;
    uint8_t *subchannel=NULL;
    size_t subchannel_size=0;
    if (!jp && !packed) {
        /* CloneCD stores subchannels beside the original descriptor. */
        char subpath[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
        if (selected_ccd) {
            strcpy(subpath,selected_sub);
        } else {
            strcpy(subpath,o->ccd);
            char *extension=strrchr(subpath,'.');
            if (!extension) goto fail;
            strcpy(extension,".sub");
        }
        FILE *subfile=fopen(subpath,"rb");
        if (subfile) {
            fclose(subfile);
            subchannel=m11_theron_native_load(subpath,&subchannel_size);
            if (!subchannel) goto fail;
        }
    }
    if (jp) {
        const char *font_roots[]={root,data_dir,NULL};
        char nested[sizeof root];
        if (FSP_JoinPath(nested,sizeof nested,data_dir,"theron")) font_roots[2]=nested;
        for (unsigned i=0;i<3 && !o->jp_font;i++) {
            if (!font_roots[i] || !FSP_JoinPath(candidate,sizeof candidate,font_roots[i],
                    "theron-jp-font.bin") || !FSP_FileExists(candidate)) continue;
            FILE *font=fopen(candidate,"rb");
            if (!font) { free(subchannel); goto fail; }
            o->jp_font=malloc(THERON_V1_JP_FONT_BYTES);
            bool valid=o->jp_font &&
                fread(o->jp_font,1,THERON_V1_JP_FONT_BYTES,font)==THERON_V1_JP_FONT_BYTES &&
                fgetc(font)==EOF && !ferror(font);
            fclose(font);
            TheronV1JpFontAsset verified={0};
            if (!valid || !theron_v1_jp_font_asset_bind(&verified,o->jp_font,
                    THERON_V1_JP_FONT_BYTES)) {
                fprintf(stderr,"Theron: invalid JP font asset\n");
                free(subchannel); goto fail;
            }
        }
        for (unsigned i=0;i<3 && !o->jp_font_small;i++) {
            if (!font_roots[i] || !FSP_JoinPath(candidate,sizeof candidate,font_roots[i],
                    "theron-jp-font-small.bin") || !FSP_FileExists(candidate)) continue;
            FILE *font=fopen(candidate,"rb");
            if (!font) { free(subchannel); goto fail; }
            o->jp_font_small=malloc(THERON_V1_JP_SMALL_FONT_BYTES);
            bool valid=o->jp_font_small && fread(o->jp_font_small,1,
                THERON_V1_JP_SMALL_FONT_BYTES,font)==THERON_V1_JP_SMALL_FONT_BYTES &&
                fgetc(font)==EOF && !ferror(font);
            fclose(font);
            TheronV1JpFontAsset verified={0};
            if (!valid || !o->jp_font || !theron_v1_jp_font_asset_bind(&verified,
                    o->jp_font,THERON_V1_JP_FONT_BYTES) ||
                !theron_v1_jp_font_asset_bind_small(&verified,o->jp_font_small,
                    THERON_V1_JP_SMALL_FONT_BYTES)) {
                fprintf(stderr,"Theron: invalid or unpaired JP small font asset\n");
                free(subchannel); goto fail;
            }
        }
    }
    TheronV1NativeFrontendConfig c={
        .track02=o->track02,.track19=o->track19,.size02=o->size02,.size19=o->size19,
        .md5_02=md5,.md5_19=id19,.toc=&toc,.viewport=o->viewport,.audio_rate=44100,
        .storage={o->ram,8192,o->cd,262144,o->backup,2048,NULL,0,
            m11_theron_native_read,m11_theron_native_write,o},
        .direct_start=true,.mouse=mouse,
        .cue=(jp && !packed) ? o->cue : NULL,.ccd=(jp || packed) ? NULL : o->ccd,
        .img=(jp || packed) ? NULL : o->img,
        .subchannel=packed_us ? o->zip.sub : subchannel,
        .subchannel_size=packed_us ? o->zip.sub_size : subchannel_size,
        .ccd_bytes=packed_us ? o->zip.ccd : NULL,.ccd_size=packed_us ? o->zip.ccd_size : 0,
        .img_bytes=packed_us ? o->zip.img : NULL,.img_size=packed_us ? o->zip.img_size : 0,
        .jp_audio13=o->jpzip.audio13,.jp_size13=o->jpzip.size13,
        .jp_audio17=o->jpzip.audio17,.jp_size17=o->jpzip.size17,
        .jp_zip_path=packed_jp ? archive : NULL,
        .jp_font=o->jp_font,.jp_font_size=o->jp_font ? THERON_V1_JP_FONT_BYTES : 0,
        .jp_font_small=o->jp_font_small,
        .jp_font_small_size=o->jp_font_small ? THERON_V1_JP_SMALL_FONT_BYTES : 0
    };
    o->session=theron_v1_native_frontend_open(&c);
    free(subchannel);
    if (!o->session) goto fail;
    if (Firestaff_AudioDevice_PreparePlayback()) {
        SDL_AudioSpec spec={SDL_AUDIO_S16,2,44100};
        o->stream=SDL_OpenAudioDeviceStream(Firestaff_AudioDevice_ResolvePlayback(),&spec,NULL,NULL);
        if (o->stream && !SDL_ResumeAudioStreamDevice(o->stream)) {
            SDL_DestroyAudioStream(o->stream); o->stream=NULL;
        }
    }
    if (!o->stream) fprintf(stderr,"Theron: audio output unavailable\n");
    return o;
fail:
    m11_theron_native_close(o); return NULL;
}
static M11_TheronNativeOwner *m11_theron_native_owner(const M11_GameViewState *v)
{ return v ? v->theronNativeFrontend : NULL; }
TheronV1NativeFrontend *M11_GameView_TheronNative(const M11_GameViewState *v)
{
    M11_TheronNativeOwner *o=m11_theron_native_owner(v);
    return o ? o->session : NULL;
}
TheronV1ScenePhysicalPad *M11_GameView_TheronNativePort(const M11_GameViewState *v)
{ return theron_v1_native_frontend_port(M11_GameView_TheronNative(v)); }

static void m11_theron_native_audio(M11_TheronNativeOwner *o)
{
    int16_t samples[THERON_V1_ADPCM_MIX_MAX*2];
    size_t n;
    do {
        memset(samples,0,sizeof samples);
        n=theron_v1_native_frontend_mix(o->session,samples,THERON_V1_ADPCM_MIX_MAX);
        if (n && o->stream && !SDL_PutAudioStreamData(o->stream,samples,(int)(n*2*sizeof *samples))) {
            SDL_DestroyAudioStream(o->stream); o->stream=NULL;
            fprintf(stderr,"Theron: audio output stopped\n");
        }
    } while (n);
}
static const char *m11_theron_native_phase_name(TheronV1NativePhase phase)
{
    switch (phase) {
    case THERON_NATIVE_PHASE_POWER: return "power";
    case THERON_NATIVE_PHASE_GAME: return "game";
    case THERON_NATIVE_PHASE_STARTUP: return "startup";
    case THERON_NATIVE_PHASE_COLORS: return "colors";
    case THERON_NATIVE_PHASE_BM: return "backup";
    case THERON_NATIVE_PHASE_BM_WAIT: return "backup-wait";
    case THERON_NATIVE_PHASE_CD: return "cd";
    case THERON_NATIVE_PHASE_LOADED: return "loaded";
    case THERON_NATIVE_PHASE_LOADED_DRAIN: return "loaded-drain";
    case THERON_NATIVE_PHASE_RAM_IRQ: return "ram-irq";
    default: return "unknown";
    }
}

static void m11_theron_native_debug_stop(const TheronV1NativeFrontend *session)
{
    TheronV1NativeSnapshot s;
    if (!theron_v1_native_frontend_snapshot(session,&s)) {
        fprintf(stderr,"firestaff: theron-native-stop snapshot=unavailable\n");
        return;
    }
    fprintf(stderr,"firestaff: theron-native-stop phase=%s irq=%u boundary=%u failed=%u vector=%04x",
        s.phase_valid ? m11_theron_native_phase_name(s.phase) : "unknown",
        (unsigned)s.irq_active,(unsigned)s.boundary,(unsigned)s.failed,(unsigned)s.vector);
    if (s.cpu_valid) {
        fprintf(stderr," PC=%04x A=%02x X=%02x Y=%02x P=%02x SP=%02x MPR=",
            (unsigned)s.cpu.pc,(unsigned)s.cpu.a,(unsigned)s.cpu.x,(unsigned)s.cpu.y,
            (unsigned)s.cpu.p,(unsigned)s.cpu.sp);
        for (unsigned i=0;i<8;i++) fprintf(stderr,"%s%02x",i ? "," : "",(unsigned)s.mpr[i]);
    } else fprintf(stderr," CPU=unavailable");
    uint8_t stack[16];
    if (theron_v1_native_frontend_debug_stack(session,stack,sizeof stack)) {
        fprintf(stderr," stack=");
        for (size_t i=0;i<sizeof stack;i++) fprintf(stderr,"%s%02x",i ? "," : "",stack[i]);
    }
    fputc('\n',stderr);
    TheronV1NativeTraceEntry history[THERON_NATIVE_LOADED_TRACE_MAX];
    size_t count=theron_v1_native_frontend_debug_trace(session,history,
        THERON_NATIVE_LOADED_TRACE_MAX);
    for (size_t i=0;i<count;i++) {
        const TheronV1NativeTraceEntry *e=&history[i];
        fprintf(stderr,"firestaff: theron-native-trace %zu PC=%04x SP=%02x P=%02x "
            "A=%02x X=%02x Y=%02x MPR2=%02x MPR3=%02x MPR4=%02x "
            "MPR5=%02x MPR6=%02x IRQ=%u\n",
            i,(unsigned)e->cpu.pc,(unsigned)e->cpu.sp,(unsigned)e->cpu.p,
            (unsigned)e->cpu.a,(unsigned)e->cpu.x,(unsigned)e->cpu.y,
            (unsigned)e->mpr[2],(unsigned)e->mpr[3],(unsigned)e->mpr[4],
            (unsigned)e->mpr[5],(unsigned)e->mpr[6],(unsigned)e->irq);
    }
}

bool M11_GameView_TheronNativeAdvance(M11_GameViewState *v)
{
    M11_TheronNativeOwner *o=m11_theron_native_owner(v);
    if (!o) return false;
    /* Capture only the explicitly selected physical mouse. Release while
     * host overlays or another window own input, and when the session stops. */
    TheronV1ScenePhysicalPad *port=theron_v1_native_frontend_port(o->session);
    SDL_Window *window=M11_Render_GetWindow();
    bool capture=!o->stopped && v->active && !v->pauseReasons &&
        !v->gameWon && !v->dialogOverlayActive && !v->mapOverlayActive &&
        !v->inventoryPanelActive && !v->graphicsPopupActive &&
        port && port->mouse_clock && window && SDL_GetKeyboardFocus()==window;
    bool relative_ok=theron_native_relative_mouse_update(&o->relative_mouse,
        capture ? window : NULL);
    if (!relative_ok && !o->relative_mouse_warned) {
        fprintf(stderr,"Theron: relative mouse mode unavailable: %s\n",SDL_GetError());
        o->relative_mouse_warned=true;
    }
    if (relative_ok) o->relative_mouse_warned=false;
    if (o->stopped) return false;
    uint64_t now=SDL_GetTicksNS();
    /* The native stream is independently owned. Apply the same host master
     * volume (including mute) used by M11's other playback streams. */
    int volume=m11_theron_native_host_volume(v->audioState.masterVolume);
    if (o->stream && (!o->stream_volume_set || o->stream_volume!=volume)) {
        if (SDL_SetAudioStreamGain(o->stream,m11_theron_native_host_gain(volume))) {
            o->stream_volume=volume;
            o->stream_volume_set=true;
        } else {
            fprintf(stderr,"Theron: audio gain unavailable: %s\n",SDL_GetError());
            SDL_DestroyAudioStream(o->stream);
            o->stream=NULL;
        }
    }
    bool paused=v->pauseReasons || v->graphicsPopupActive;
    if (o->stream && o->stream_paused!=paused) {
        bool ok=paused ? SDL_PauseAudioStreamDevice(o->stream) :
            SDL_ResumeAudioStreamDevice(o->stream);
        if (ok) {
            o->stream_paused=paused;
            if (v->debugMovementTraceEnabled)
                fprintf(stderr,"firestaff: theron-native-audio paused=%d\n",(int)paused);
        }
        else {
            fprintf(stderr,"Theron: audio pause state unavailable: %s\n",SDL_GetError());
            SDL_DestroyAudioStream(o->stream);
            o->stream=NULL;
        }
    }
    if (!m11_theron_native_clock_update(&o->clock,now,paused)) return false;
    theron_v1_native_frontend_debug_input(o->session,v->debugMovementTraceEnabled);
    if (!theron_v1_native_frontend_set_debug_trace(o->session,v->debugMovementTraceEnabled!=0))
        fprintf(stderr,"Theron: loaded trace unavailable\n");
    if (o->frame_waiting) {
        if (now-o->clock.epoch_ns<o->deadline_ns) return false;
        if (!theron_v1_native_frontend_next_frame(o->session)) { o->stopped=true; return true; }
        o->frame_waiting=false;
    }
    for (unsigned i=0;i<1000000u;i++) {
        TheronV1NativeFrontendResult r=theron_v1_native_frontend_step(o->session,200);
        if (r==THERON_FRONTEND_STEP) continue;
        if (r==THERON_FRONTEND_AUDIO) { m11_theron_native_audio(o); continue; }
        if (r==THERON_FRONTEND_FRAME) {
            m11_theron_native_audio(o);
            m11_theron_native_save(o,false);
            uint64_t master=theron_v1_native_frontend_master(o->session);
            bool game_started=theron_v1_native_frontend_game_started(o->session);
            ++o->native_frames;
            if (v->debugMovementTraceEnabled &&
                (o->native_frames==1 || (game_started && !o->debug_game_started))) {
                fprintf(stderr,"firestaff: theron-native-clock frame=%llu master=%llu pc=%04x game-started=%d\n",
                    (unsigned long long)o->native_frames,(unsigned long long)master,
                    theron_v1_native_frontend_pc(o->session),(int)game_started);
                o->debug_game_started=game_started;
            }
            if (v->debugMovementTraceEnabled && o->native_frames%120u==0) {
                fprintf(stderr,"firestaff: theron-native-rate frames=%llu master=%llu wall-ns=%llu\n",
                    (unsigned long long)o->native_frames,(unsigned long long)master,
                    (unsigned long long)(SDL_GetTicksNS()-o->clock.epoch_ns));
            }
            o->deadline_ns=(master/THERON_V1_MASTER_HZ_NUM)*UINT64_C(11000000000)+
                (master%THERON_V1_MASTER_HZ_NUM)*UINT64_C(11000000000)/THERON_V1_MASTER_HZ_NUM;
            o->frame_waiting=true;
            return true;
        }
        o->stopped=true;
        if (v->debugMovementTraceEnabled) m11_theron_native_debug_stop(o->session);
        fprintf(stderr,"Theron: native session stopped (%d, PC %04x, vector %04x)\n",
            (int)r,theron_v1_native_frontend_pc(o->session),
            theron_v1_native_frontend_vector(o->session));
        return true; /* Present the stopped-session notice once. */
    }
    return false;
}

/* Native scanout uses compact 8-bit palette indices. The legacy Theron
 * presenter masks indices to four bits and letterboxes a fixed-size surface.
 * Scale the published raster to the M11 surface while retaining every index. */
static void m11_theron_native_present(const Theron_V1_Viewport *vp,
    unsigned char *dst,int width,int height)
{
    if (!dst || width<=0 || height<=0) return;
    if (!vp || !vp->native_vdc_frame_ready || !vp->fb.data ||
        vp->fb.w<=0 || vp->fb.h<=0 || vp->fb.stride<vp->fb.w) {
        memset(dst,0,(size_t)width*height);
        return;
    }
    int previous_y=-1;
    for (int y=0;y<height;y++) {
        int source_y=(int)((uint64_t)y*vp->fb.h/height);
        unsigned char *output=dst+(size_t)y*width;
        if (source_y==previous_y) {
            memcpy(output,output-width,(size_t)width);
            continue;
        }
        const uint8_t *row=vp->fb.data+(size_t)source_y*vp->fb.stride;
        if (width==vp->fb.w) {
            memcpy(output,row,(size_t)width);
        } else if ((uint64_t)width<2u*(uint64_t)vp->fb.w) {
            int sx=0; int64_t error=0;
            int advance=vp->fb.w/width, remainder=vp->fb.w%width;
            for (int x=0;x<width;x++) {
                output[x]=row[sx];
                sx+=advance;
                error+=remainder;
                if (error>=width) { ++sx; error-=width; }
            }
        } else {
            for (int x=0;x<vp->fb.w;x++) {
                size_t begin=(size_t)(((uint64_t)x*width+vp->fb.w-1)/vp->fb.w);
                size_t end=(size_t)(((uint64_t)(x+1)*width+vp->fb.w-1)/vp->fb.w);
                if (end>begin) memset(output+begin,row[x],end-begin);
            }
        }
        previous_y=source_y;
    }
}

/* Only bypass the logical canvas when it has no host drawing on top.
 * The caller separately excludes active host UI, even if its colors happen
 * to match the low-resolution image. */
static bool m11_theron_native_raster_matches(const Theron_V1_Viewport *vp,
                                              const unsigned char *canvas)
{
    unsigned char expected[320 * 200];
    if (!vp || !canvas || !vp->native_vdc_frame_ready || !vp->fb.data ||
        vp->fb.w <= 0 || vp->fb.w > 1024 || vp->fb.h <= 0 || vp->fb.h > 1024 ||
        vp->fb.stride != vp->fb.w) return false;
    m11_theron_native_present(vp, expected, 320, 200);
    return memcmp(expected, canvas, sizeof expected) == 0;
}
