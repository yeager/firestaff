#include "theron_dm1_shell.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *read_file(const char *path,size_t *size) {
    FILE *f=fopen(path,"rb"); assert(f);
    assert(!fseek(f,0,SEEK_END)); long n=ftell(f); assert(n>0);
    rewind(f); uint8_t *p=malloc((size_t)n); assert(p);
    assert(fread(p,1,(size_t)n,f)==(size_t)n && fgetc(f)==EOF);
    fclose(f); *size=(size_t)n; return p;
}

int main(void) {
    const char *track_path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *card_path=getenv("FIRESTAFF_THERON_SYSCARD3_RAW");
    if(!track_path || !card_path) return 77;
    size_t tn,cn,un=0;
    uint8_t *track=read_file(track_path,&tn),*card=read_file(card_path,&cn),*user=NULL;
    TheronV1SceneJpBiosGlyphSource font={0};
    assert(theron_v1_scene_jp_bios_glyph_read(track,tn,THERON_TRACK02_MD5_JP_BIN,card,cn,&font));
    uint8_t glyph[32],zero[32]={0};
    assert(theron_v1_scene_jp_bios_glyph(&font,0x98,0x56,1,glyph));
    assert(memcmp(glyph,zero,sizeof glyph));
    /* The authenticated JP raw track starts its user data at sector 224. */
    assert(tn%2352u==0 && tn/2352u>224u);
    size_t sectors=tn/2352u-224u;
    un=sectors*2048u; user=malloc(un); assert(user);
    for(size_t i=0;i<sectors;i++) memcpy(user+i*2048u,track+(i+224u)*2352u+16u,2048u);
    assert(user[0x3ffu*2048u]==0 && user[0x3ffu*2048u+1u]==0xff);
    TheronDm1Disc disc;
    assert(theron_dm1_disc_open(user,un,&disc) && disc.edition==THERON_DM1_EDITION_JP);
    TheronDm1Shell *shell=theron_dm1_shell_create(&disc); assert(shell);
    theron_dm1_shell_start(shell,THERON_DM1_SHELL_BOOT,0);
    assert(theron_dm1_shell_tick(shell,0)==THERON_DM1_SHELL_FAILED);
    assert(!theron_dm1_shell_set_jp_font(shell,NULL));
    assert(theron_dm1_shell_set_jp_font(shell,&font));
    theron_dm1_shell_start(shell,THERON_DM1_SHELL_BOOT,0);
    int status=THERON_DM1_SHELL_RUNNING;
    for(unsigned frame=0;frame<20000 && status==THERON_DM1_SHELL_RUNNING;frame++) {
        unsigned held=frame%30<2?THERON_DM1_BUTTON_I:0;
        status=theron_dm1_shell_tick(shell,held);
        assert(!theron_dm1_shell_unknown_command(shell));
        /* This authentic opening frame previously lost BIOS glyphs when
         * the text tile allocation reached the end of VRAM. */
        if(frame==13770) {
            uint8_t rgba[THERON_DM1_SHELL_WIDTH*THERON_DM1_SHELL_HEIGHT*4];
            uint32_t hash=2166136261u;
            theron_dm1_shell_render_rgba(shell,rgba);
            for(size_t i=0;i<sizeof rgba;i++) hash=(hash^rgba[i])*16777619u;
            assert(hash==0x87c7770bu);
        }
    }
    assert(status==THERON_DM1_SHELL_START_DUNGEON);
    assert(theron_dm1_shell_dungeon(shell)==0);
    theron_dm1_shell_destroy(shell);
    free(user); free(card); free(track);
    puts("PASS: authentic JP shell boot and BIOS glyph");
    return 0;
}
