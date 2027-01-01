#include "theron_jp_font.h"
#include "firestaff_cp932.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_dm1_campaign.h"
#include "theron_v1_track02.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include "memory_champion_state_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "asset_loader_m11.h"
#include "graphics_dat_entry_classify_pc34_compat.h"
#include "memory_graphics_dat_state_pc34_compat.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned le16(const uint8_t *p) { return p[0]|(unsigned)p[1]<<8; }
static unsigned long long fingerprint(const uint8_t *p,size_t n)
{
    unsigned long long h=14695981039346656037ull;
    for(size_t i=0;i<n;i++) { h^=p[i]; h*=1099511628211ull; }
    return h;
}
int main(void)
{
    const char *path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    if(!path) return 77;
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len),*user=NULL; size_t usize=0;
    assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,THERON_TRACK02_MD5_JP_BIN));
    assert(theron_dm1_user_data_alloc(raw,(size_t)len,&user,&usize));
    TheronDm1Disc disc;
    assert(theron_dm1_disc_open(user,usize,&disc) && disc.edition==THERON_DM1_EDITION_JP);
    static const unsigned maps[]={4,8,5,6,3,4,4};
    static const unsigned offsets[]={0x1891d,0x18d50,0x19261,0x18b47,0x193cb,0x18860,0x19043};
    static const unsigned panels[]={8,9,14,17,18,19,23,25,28,29,30,31,32,40};
    unsigned failures=0;
    for(int d=0;d<7;d++) {
        uint8_t *map=NULL,*art=NULL,*map2=NULL,*art2=NULL;
        size_t ms=0,as=0,ms2=0,as2=0;
        int m1=theron_dm1_build_dungeon(&disc,d,&map,&ms);
        int a1=theron_dm1_build_graphics(&disc,d,&art,&as);
        int m2=theron_dm1_build_dungeon(&disc,d,&map2,&ms2);
        int a2=theron_dm1_build_graphics(&disc,d,&art2,&as2);
        if(!m1 || !a1 || !m2 || !a2) {
            fprintf(stderr,"dungeon %d conversion failed map=%d art=%d repeat=%d/%d\n",
                d,m1,a1,m2,a2); failures++; goto done;
        }
        assert(ms==ms2 && as==as2 && !memcmp(map,map2,ms) && !memcmp(art,art2,as));
        unsigned sum=0;
        for(size_t i=0;i<ms-2;i++) sum=(sum+map[i])&65535u;
        assert(le16(map+ms-2)==sum && map[4]==maps[d]);
        assert(le16(art)==0x8001 && le16(art+2)==713);
        /* The native JP name table uses NUL separators and Shift-JIS
         * characters. Check every converted name before engine admission. */
        size_t namesAt=4u+8u*713u;
        for(unsigned i=0;i<694u;i++) namesAt+=le16(art+4u+2u*i);
        size_t namesSize=le16(art+4u+2u*694u);
        assert(namesAt+namesSize<=as);
        size_t at=0; unsigned nonAscii=0;
        for(unsigned i=0;i<199;i++) {
            size_t end=at;
            while(end<namesSize && art[namesAt+end]) {
                if(art[namesAt+end]&0x80u) nonAscii++;
                end++;
            }
            assert(end<namesSize);
            char utf8[384];
            assert(firestaff_cp932_to_utf8((const char *)art+namesAt+at,end-at,
                                           utf8,sizeof utf8)>=0);
            {
                uint8_t pixels[32*16], rows[32];
                memset(pixels,0,sizeof pixels);
                assert(theron_jp_font_draw_text(art+namesAt+at,end-at,pixels,32,16,0,0,7)>=0);
                if(end>at) {
                    uint8_t first=art[namesAt+at];
                    uint8_t second=(first&0x80u)?art[namesAt+at+1u]:0u;
                    assert(theron_jp_font_glyph(first,second,rows));
                    /* A letter starts at its first used column. */
                    int left=16,right=-1;
                    for(int y=0;y<16;y++) for(int x=0;x<16;x++)
                        if(rows[y*2+x/8]&(0x80u>>(x&7))) {
                            if(x<left) left=x;
                            if(x>right) right=x;
                        }
                    for(int y=0;y<16;y++) for(int x=left;x<=right;x++)
                        assert(pixels[y*32+x-left]==((rows[y*2+x/8]&(0x80u>>(x&7)))?7:0));
                }
                /* Invalid trailing lead must leave the entire image unchanged. */
                uint8_t bad[]={0x82,0};
                memset(pixels,0x55,sizeof pixels);
                assert(theron_jp_font_draw_text(bad,sizeof bad,
                    pixels,32,16,0,0,7)==-1);
                for(size_t k=0;k<sizeof pixels;k++) assert(pixels[k]==0x55);
            }
            at=end+1u;
        }
        assert(at==namesSize && nonAscii>0);

        const uint8_t *source=user+0x11800u+(size_t)d*0x40000u+offsets[d];
        for(unsigned j=0;j<maps[d];j++) {
            unsigned desc=le16(map+44u+16u*j+8u);
            assert(((desc>>6)&31u)+1u==source[j]);
            assert(((desc>>11)&31u)+1u==source[maps[d]+j]);
        }
        struct GameWorld_Compat *world=calloc(1,sizeof *world);
        assert(world);
        int loaded=F0882_WORLD_InitFromDungeonDatBufferWithResult_Compat(map,(int)ms,0xf1a5u,world,NULL);
        if(!loaded || !world->dungeon || !world->dungeon->loaded ||
            !world->dungeon->tilesLoaded || world->dungeon->header.mapCount!=maps[d]) {
            fprintf(stderr,"dungeon %d world rejected loaded=%d\n",d,loaded); failures++;
        } else {
            /* The JP source has byte-offset strings. The converted mirror
             * records must be recruitable by the PC engine's text parser. */
            assert(world->things);
            unsigned mirrors=0, theron=0;
            for(int j=0;j<world->things->textStringCount;j++) {
                struct ChampionState_Compat champion;
                F0600_CHAMPION_InitEmpty_Compat(&champion);
                if(F0607_CHAMPION_ParseMirrorTextString_Compat(world->things,j,&champion)) {
                    mirrors++;
                    if(!memcmp(champion.name,"THERON",6)) theron++;
                }
            }
            assert(mirrors==8 && theron==1);
            for(unsigned j=0;j<maps[d];j++) {
                assert(world->dungeon->maps[j].width==source[j]);
                assert(world->dungeon->maps[j].height==source[maps[d]+j]);
                assert(world->dungeon->tiles[j].squareCount==source[j]*source[maps[d]+j]);
            }
        }
        F0883_WORLD_Free_Compat(world); free(world);
        M11_AssetLoader loader={0};
        unsigned decoded=0;
        if(!M11_AssetLoader_InitFromBuffer(&loader,art,(long)as)) {
            fprintf(stderr,"dungeon %d graphics rejected\n",d); failures++;
        } else {
            const struct MemoryGraphicsDatRuntimeState_Compat *rt=loader.runtimeState;
            assert(rt && rt->graphicCount==713);
            for(unsigned i=0;i<713;i++) {
                struct GraphicsDatEntryClassificationResult_Compat c;
                assert(F9012_RUNTIME_ClassifyGraphicsDatEntry_Compat(rt,i,&c));
                if(c.shouldUseBitmapPath) {
                    const M11_AssetSlot *slot=M11_AssetLoader_Load(&loader,i);
                    if(!slot || !slot->pixels || !slot->width || !slot->height) {
                        fprintf(stderr,"dungeon %d bitmap %u rejected\n",d,i); failures++;
                    } else {
                        decoded++;
                        /* The ceiling fills the top row of the view. */
                        if(i==79) assert(slot->pixels[0] && slot->pixels[112]);
                        /* The panels are the same in all seven dungeons. */
                        for(unsigned k=0;k<sizeof panels/sizeof panels[0];k++) {
                            static unsigned long long first[sizeof panels/sizeof panels[0]];
                            if(panels[k]!=i) continue;
                            unsigned long long now=fingerprint(slot->pixels,
                                (size_t)slot->width*slot->height);
                            if(d==0) first[k]=now;
                            assert(first[k]==now);
                        }
                    }
                }
            }
            M11_AssetLoader_Shutdown(&loader);
        }
        printf("JP %d maps=%u dungeon=%zu graphics=%zu bitmaps=%u hashes=%016llx/%016llx world=%d\n",
            d,maps[d],ms,as,decoded,fingerprint(map,ms),fingerprint(art,as),loaded);
        fflush(stdout);
done:
        free(map); free(art); free(map2); free(art2);
    }
    free(user); free(raw);
    return failures ? 1 : 0;
}
