#include "theron_v1_cd_toc.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include "theron_v1_track19_inventory.h"
#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef FIRESTAFF_HAVE_VORBISFILE
#include <vorbis/vorbisfile.h>
#endif

static int cue_time(const char *s,uint32_t *frames)
{
    if (!s || strlen(s)!=8u || s[2]!=':' || s[5]!=':') return 0;
    for (unsigned i=0;i<8;i++)
        if (i!=2 && i!=5 && (s[i]<'0' || s[i]>'9')) return 0;
    unsigned m=(unsigned)(s[0]-'0')*10u+(unsigned)(s[1]-'0');
    unsigned t=(unsigned)(s[3]-'0')*10u+(unsigned)(s[4]-'0');
    unsigned f=(unsigned)(s[6]-'0')*10u+(unsigned)(s[7]-'0');
    if (t>=60u || f>=75u) return 0;
    *frames=(m*60u+t)*75u+f; return 1;
}
static char *token(char **cursor)
{
    char *s=*cursor,*begin;
    while (*s && isspace((unsigned char)*s)) ++s;
    if (!*s) { *cursor=s; return NULL; }
    if (*s=='"') {
        begin=++s;
        while (*s && *s!='"') ++s;
        if (!*s) { *cursor=s; return NULL; }
        *s++='\0';
        if (*s && !isspace((unsigned char)*s)) { *cursor=s; return NULL; }
    } else {
        begin=s;
        while (*s && !isspace((unsigned char)*s)) ++s;
        if (*s) *s++='\0';
    }
    *cursor=s; return begin;
}
static int equal_ci(const char *a,const char *b)
{
    while (*a && *b && tolower((unsigned char)*a)==tolower((unsigned char)*b))
        ++a,++b;
    return !*a && !*b;
}
static int suffix(const char *s,const char *ext)
{
    size_t a=strlen(s),b=strlen(ext);
    if (a<b) return 0;
    for (size_t i=0;i<b;i++)
        if (tolower((unsigned char)s[a-b+i])!=tolower((unsigned char)ext[i]))
            return 0;
    return 1;
}
static int audio_sectors(const char *path,uint32_t *count)
{
    uint64_t bytes=0;
    if (suffix(path,".wav")) {
        size_t offset,size;
        if (!theron_v1_track02_pcm_wave_data_span(path,&offset,&size)) return 0;
        bytes=size;
    } else if (suffix(path,".bin")) {
        FILE *f=fopen(path,"rb"); long n;
        if (!f) return 0;
        int ok=fseek(f,0,SEEK_END)==0 && (n=ftell(f))>0 && n%2352==0;
        fclose(f); if (!ok) return 0;
        bytes=(uint64_t)n;
#ifdef FIRESTAFF_HAVE_VORBISFILE
    } else if (suffix(path,".ogg")) {
        OggVorbis_File vf;
        if (ov_fopen(path,&vf)!=0) return 0;
        vorbis_info *info=ov_info(&vf,-1);
        ogg_int64_t samples=ov_pcm_total(&vf,-1);
        int ok=info && info->channels==2 && info->rate==44100 && samples>0 &&
            (uint64_t)samples<=UINT64_MAX/4u;
        for (long i=0;ok && i<ov_streams(&vf);i++) {
            vorbis_info *link=ov_info(&vf,(int)i);
            if (!link || link->channels!=2 || link->rate!=44100) ok=0;
        }
        if (ok) bytes=(uint64_t)samples*4u;
        ov_clear(&vf); if (!ok) return 0;
#endif
    } else return 0;
    if (!bytes || bytes/2352u>UINT32_MAX) return 0;
    *count=(uint32_t)(bytes/2352u);
    return *count!=0;
}
/* Authenticate the data files named by the CUE, then compare their region
 * and logical length with the borrowed media used by the drive. */
static int data_sectors(const char *path,unsigned track,
    const TheronV1CdMedia *bound,unsigned sector_width,uint32_t *count,
    uint32_t *stored_gap)
{
    FILE *f=fopen(path,"rb"); long length; uint8_t *bytes=NULL;
    TheronV1CdMedia *media=NULL; int ok=0;
    if (!f) return 0;
    if (fseek(f,0,SEEK_END) || (length=ftell(f))<=0 || length>9000000L ||
        !sector_width || (unsigned long)length%sector_width || fseek(f,0,SEEK_SET)) goto done;
    bytes=malloc((size_t)length);
    if (!bytes || fread(bytes,1,(size_t)length,f)!=(size_t)length) goto done;
    const char *hashes02[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_US_BIN,
        THERON_TRACK02_MD5_JP_ISO,THERON_TRACK02_MD5_US_ISO};
    const char *hashes19[]={THERON_V1_TRACK19_JP_REV1_RAW_MD5,
        THERON_V1_TRACK19_US_RAW_MD5,"f9f069a5e489b91207f3156059b756f1",
        "51b40a17b92a30339957ba564aa0015c"};
    for (unsigned i=0;i<4 && !media;i++)
        media=track==2 ? theron_v1_cd_media_open(bytes,(size_t)length,hashes02[i]) :
            theron_v1_cd_media_open_track19(bytes,(size_t)length,hashes19[i]);
    if (!media || theron_v1_cd_media_track(bound)!=track ||
        theron_v1_cd_media_region(media)!=theron_v1_cd_media_region(bound) ||
        theron_v1_cd_media_sector_count(media)!=theron_v1_cd_media_sector_count(bound))
        goto done;
    /* Region and length alone do not prove the CUE's data payload is
     * the same one actually bound to the drive. Compare normalized sectors. */
    size_t sectors=theron_v1_cd_media_sector_count(media);
    for (size_t i=0;i<sectors;i++) {
        uint8_t a[2048],b[2048];
        if (!theron_v1_cd_media_read_sector(media,i,a) ||
            !theron_v1_cd_media_read_sector(bound,i,b) || memcmp(a,b,sizeof a))
            goto done;
    }
    *count=(uint32_t)sectors;
    *stored_gap=(uint32_t)theron_v1_cd_media_pregap_sectors(media); ok=1;
done:
    theron_v1_cd_media_close(media); free(bytes); fclose(f); return ok;
}
/* Restrict the supported layout to one local basename per track. Parse
 * one bounded snapshot before opening any member. A CUE may be untrusted. */
static int member_path(char out[1024],const char *root,const char *name)
{
    if (!root || !name || !*name || !strcmp(name,".") || !strcmp(name,".."))
        return 0;
    for (const unsigned char *p=(const unsigned char *)name;*p;p++)
        if (*p<' ' || *p=='/' || *p=='\\' || *p==':') return 0;
    int n=snprintf(out,1024,"%s%s%s",root,
        *root && root[strlen(root)-1]!='/' ? "/" : "",name);
    return n>0 && n<1024;
}
static int readable_file(const char *path)
{
    FILE *f=fopen(path,"rb"); if (!f) return 0;
    fclose(f); return 1;
}
bool theron_v1_cd_toc_resolve(const char *cue,const char *root,
    const TheronV1CdMedia *track02,const TheronV1CdMedia *track19,
    TheronV1CdToc *out)
{
    if (!cue || !track02 || !track19 || !out ||
        theron_v1_cd_media_track(track02)!=2 ||
        theron_v1_cd_media_track(track19)!=19 ||
        theron_v1_cd_media_region(track02)!=theron_v1_cd_media_region(track19))
        return false;
    FILE *f=fopen(cue,"rb"); if (!f) return false;
    char *text=NULL; long len=0; int valid=0;
    if (fseek(f,0,SEEK_END) || (len=ftell(f))<=0 || len>65536 ||
        fseek(f,0,SEEK_SET)) goto done;
    text=malloc((size_t)len+1u);
    if (!text || fread(text,1,(size_t)len,f)!=(size_t)len ||
        memchr(text,0,(size_t)len)) goto done;
    text[len]=0;
    char rootbuf[1024];
    if (!root || !*root) {
        const char *slash=strrchr(cue,'/');
        const char *backslash=strrchr(cue,'\\');
        if (backslash && (!slash || backslash>slash)) slash=backslash;
        size_t n=slash ? (size_t)(slash-cue) : 0u;
        if (slash==cue) n=1u;
        if (n>=sizeof rootbuf) goto done;
        memcpy(rootbuf,cue,n); rootbuf[n]=0; root=rootbuf;
    }
    char names[20][512]={{0}};
    unsigned file_type[20]={0},width[20]={0};
    uint32_t gaps[20]={0},stored[20]={0},position=0;
    unsigned files=0,current=0; uint32_t indices=0,gap_seen=0,index_zero=0;
    for (char *line=text;line && *line;) {
        char *next=strchr(line,'\n');
        if (next) *next++=0;
        char *p=line,*op=token(&p);
        if (!op) { line=next; continue; }
        if (equal_ci(op,"REM") || equal_ci(op,"CATALOG") || equal_ci(op,"TITLE") ||
            equal_ci(op,"PERFORMER") || equal_ci(op,"SONGWRITER")) {
            line=next; continue;
        }
        char *a=token(&p),*b=token(&p),*extra=token(&p);
        if (equal_ci(op,"FILE")) {
            if (!a || !b || extra || files!=current || files>=19u ||
                !(equal_ci(b,"WAVE") || equal_ci(b,"WAV") || equal_ci(b,"BINARY") ||
                  equal_ci(b,"OGG") || equal_ci(b,"VORBIS")) ||
                strlen(a)>=sizeof names[0]) goto done;
            char check[1024];
            if (!member_path(check,root,a)) goto done;
            ++files; strcpy(names[files],a);
            file_type[files]=(equal_ci(b,"WAVE") || equal_ci(b,"WAV")) ? 1u :
                equal_ci(b,"BINARY") ? 2u : 3u;
        } else if (equal_ci(op,"TRACK")) {
            if (!a || !b || extra || strlen(a)!=2 ||
                a[0]<'0' || a[0]>'9' || a[1]<'0' || a[1]>'9') goto done;
            unsigned n=(unsigned)(a[0]-'0')*10u+(unsigned)(a[1]-'0');
            if (n!=current+1u || n!=files || n>19u) goto done;
            int data=n==2u || n==19u;
            if (data ? !(equal_ci(b,"MODE1/2048") || equal_ci(b,"MODE1/2352"))
                     : !equal_ci(b,"AUDIO")) goto done;
            if (data && file_type[n]!=2u) goto done;
            width[n]=data ? (equal_ci(b,"MODE1/2048") ? 2048u : 2352u) : 0u;
            current=n;
        } else if (equal_ci(op,"PREGAP")) {
            if (!a || b || !current || files!=current ||
                (gap_seen&(1u<<current)) || (indices&(1u<<current)) ||
                (index_zero&(1u<<current)) ||
                !cue_time(a,&gaps[current])) goto done;
            gap_seen|=1u<<current;
        } else if (equal_ci(op,"INDEX")) {
            uint32_t at;
            if (!a || !b || extra || !current || files!=current ||
                !cue_time(b,&at) || (indices&(1u<<current))) goto done;
            if (!strcmp(a,"00")) {
                if (at || file_type[current]!=2u ||
                    (width[current] && width[current]!=2352u) ||
                    (index_zero&(1u<<current)))
                    goto done;
                index_zero|=1u<<current;
            } else if (!strcmp(a,"01")) {
                if (at && !(index_zero&(1u<<current))) goto done;
                stored[current]=at; indices|=1u<<current;
            } else goto done;
        } else goto done;
        line=next;
    }
    if (current!=19u || files!=19u || indices!=0xffffeu) goto done;
    TheronV1CdToc toc={0}; toc.count=19;
    for (unsigned n=1;n<=19;n++) {
        char path[1024]; uint32_t sectors;
        if (!member_path(path,root,names[n])) goto done;
        if (!readable_file(path)) {
            if (n!=2 && n!=19 && suffix(path,".wav")) {
                strcpy(path+strlen(path)-4,".ogg");
            } else if (n==2 && (equal_ci(names[n],"TQJP02.iso") ||
                                equal_ci(names[n],"TQUS02.iso"))) {
                char alias[512];
                if (strlen(names[n])+3u>=sizeof alias) goto done;
                snprintf(alias,sizeof alias,"%s",names[n]);
                strcpy(alias+strlen(alias)-4,"End.iso");
                if (!member_path(path,root,alias)) goto done;
            } else goto done;
        }
        if (n==2 || n==19) {
            uint32_t actual_gap;
            if (!data_sectors(path,n,n==2 ? track02 : track19,width[n],&sectors,&actual_gap) ||
                stored[n]!=actual_gap) goto done;
        } else {
            if ((file_type[n]==1u && !suffix(names[n],".wav")) ||
                (file_type[n]==2u && !suffix(names[n],".bin")) ||
                (file_type[n]==3u && !suffix(names[n],".ogg")) ||
                !audio_sectors(path,&sectors)) goto done;
            /* A BIN with INDEX 00 contains its pregap in the file.
             * It has already been added to position above. */
            if (stored[n]) {
                if (file_type[n]!=2u || stored[n]>sectors) goto done;
                sectors-=stored[n];
            }
        }
        if (gaps[n]>UINT32_MAX-position) goto done;
        position+=gaps[n];
        if (stored[n]>UINT32_MAX-position) goto done;
        position+=stored[n];
        toc.tracks[n-1]=(TheronV1CdTocTrack){(uint8_t)n,(uint8_t)(n==2||n==19 ? 4:0),position};
        if (sectors>UINT32_MAX-position) goto done;
        position+=sectors;
    }
    toc.leadout=position; *out=toc; valid=1;
done:
    free(text); fclose(f); return valid!=0;
}

bool theron_v1_cd_toc_resolve_us_clonecd_bytes(const uint8_t *bytes,size_t n,
    TheronV1CdToc *out)
{
    if (!bytes || !out || !n || n>65536u ||
        !theron_v1_track02_raw_bytes_match_md5(bytes,n,"e0f4423bae78518365e0760057ad4640"))
        return false;
    char text[65537];
    memcpy(text,bytes,n); text[n]=0;
    TheronV1CdToc result={0};
    unsigned point=0,control=0,seen=0;
    bool entry=false,have_point=false,have_control=false,have_lba=false;
    uint32_t lba=0;
    /* The authenticated descriptor has one entry per track plus A0/A1/A2. */
    for (char *line=text;line<text+n;) {
        char *next=line;
        while (next<text+n && *next!='\r' && *next!='\n') ++next;
        if (next<text+n) *next++=0;
        while (next<text+n && (*next=='\r' || *next=='\n')) ++next;
        if (!strncmp(line,"[Entry ",7)) {
            if (entry && (!have_point || !have_control || !have_lba)) return false;
            if (entry) {
                if (point>=1u && point<=19u) {
                    if (point!=result.count+1u || control>15u) return false;
                    result.tracks[result.count++]=(TheronV1CdTocTrack){point,control,lba};
                } else if (point==0xa2u) result.leadout=lba;
                else if (point!=0xa0u && point!=0xa1u) return false;
                ++seen;
            }
            entry=true; have_point=have_control=have_lba=false;
        } else if (entry && !strncmp(line,"Point=",6)) {
            unsigned value; char extra;
            if (sscanf(line+6,"%x%c",&value,&extra)!=1) return false;
            point=value; have_point=true;
        } else if (entry && !strncmp(line,"Control=",8)) {
            unsigned value; char extra;
            if (sscanf(line+8,"%x%c",&value,&extra)!=1) return false;
            control=value; have_control=true;
        } else if (entry && !strncmp(line,"PLBA=",5)) {
            unsigned value; char extra;
            if (sscanf(line+5,"%u%c",&value,&extra)!=1) return false;
            lba=value; have_lba=true;
        }
        line=next;
    }
    if (!entry || !have_point || !have_control || !have_lba ||
        point!=19u || point!=result.count+1u || control>15u) return false;
    result.tracks[result.count++]=(TheronV1CdTocTrack){point,control,lba};
    ++seen;
    if (seen!=22u || result.count!=19u || result.leadout<=lba) return false;
    for (unsigned i=1;i<result.count;i++)
        if (result.tracks[i].start_lba<=result.tracks[i-1].start_lba) return false;
    *out=result;
    return true;
}

bool theron_v1_cd_toc_resolve_us_clonecd(const char *path,TheronV1CdToc *out)
{
    if (!path || !out) return false;
    FILE *f=fopen(path,"rb");
    if (!f) return false;
    uint8_t text[65536];
    size_t n=fread(text,1,sizeof text,f);
    bool ok=!ferror(f) && fgetc(f)==EOF;
    fclose(f);
    return ok && theron_v1_cd_toc_resolve_us_clonecd_bytes(text,n,out);
}
