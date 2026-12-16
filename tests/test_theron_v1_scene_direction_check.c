#include "theron_v1_scene_direction_check.h"
#include "theron_v1_scene_media_internal.h"

#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static int run(const char *kind,const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb");
    if (!f) return 77;
    assert(!fseek(f,0,SEEK_END));
    long length=ftell(f);
    assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)length);
    assert(track && fread(track,1,(size_t)length,f)==(size_t)length);
    fclose(f);
    TheronV1SceneDirectionCheckSource source;
    if (!theron_v1_scene_direction_check_read(track,(size_t)length,md5,&source)) {
        free(track);
        return 77;
    }
    uint8_t bank[8192];
    size_t base=(source.dispatch.coordinates.jp?0x81800u:0x82000u)+3u*8192u;
    assert(scene_media_copy_user(track,(size_t)length,md5,base,bank,sizeof bank));
    free(track);
    TheronV1SceneDirectionSprite sprite={0x11,0x40,0,0x33,0x44};
    TheronV1SceneSearchState search={.mode_290d=2,.packed_2eba=0,
        .coord_2e3a=0x40,.zp_cd=0x11};
    TheronV1SceneDirectionCheckReceipt receipt;
    assert(theron_v1_scene_search_begin(&source.search,&search)==THERON_SEARCH_CHECK);
    assert(search.zp_ce==0x20 && search.aux_290e==0);
    assert(theron_v1_scene_direction_search_check(&source,bank,sizeof bank,
        &search,&sprite,&receipt)==THERON_SEARCH_CHECK);
    assert(receipt.cpu.a==0x80 && receipt.c7==0xff && receipt.c8==0xff &&
        search.aux_290e==1 && sprite.zp_cd==0x11);
    assert(theron_v1_scene_direction_search_check(&source,bank,sizeof bank,
        &search,&sprite,&receipt)==THERON_SEARCH_CHECK);
    assert(receipt.cpu.a==0x80 && search.aux_290e==2);
    /* Drive the bounded search with the real source table and caller-owned
     * bank, rather than inventing the check's N/Z result. */
    unsigned checks=2;
    TheronV1SceneSearchRoute search_route=THERON_SEARCH_CHECK;
    while ((search_route==THERON_SEARCH_CHECK ||
            search_route==THERON_SEARCH_TAIL_CHECK) && checks<512u) {
        search_route=theron_v1_scene_direction_search_check(&source,bank,
            sizeof bank,&search,&sprite,&receipt);
        ++checks;
    }
    assert(checks==13 && search_route==THERON_SEARCH_ONE && search.aux_290e==12);
    /* A direct check at mode 2, X=12 crosses an authentic $FF record. */
    assert(theron_v1_scene_direction_check(&source,bank,sizeof bank,2,12,
        &sprite,&receipt));
    assert(receipt.cpu.a==1 && receipt.cpu.c9==1 && receipt.cpu.ca==3 &&
        receipt.c7==0xff && receipt.c8==0xff && sprite.zp_cd==0x90 &&
        sprite.sprite_y_2e3a==0x20 && sprite.sprite_flags_2eba==1 &&
        sprite.last_2911==0x80 && sprite.sprite_x_2e7a==0x14);

    TheronV1SceneTurnState turn={.mode_290d=12,.aux_290e=0};
    assert(theron_v1_scene_turn_begin(&source.turn,&turn)==THERON_TURN_NEEDS_CHECK);
    assert(theron_v1_scene_direction_turn_check(&source,bank,sizeof bank,
        &turn,&sprite,&receipt)==THERON_TURN_RETURN);
    assert(receipt.cpu.a==1 && turn.zp_c7==0 && turn.zp_c8==0xff &&
        sprite.sprite_x_2e7a==(source.dispatch.coordinates.jp?0xad:0xa5));
    turn=(TheronV1SceneTurnState){.mode_290d=7,.aux_290e=1,.saved_2910=4};
    assert(theron_v1_scene_turn_begin(&source.turn,&turn)==THERON_TURN_NEEDS_CHECK);
    assert(theron_v1_scene_direction_turn_check(&source,bank,sizeof bank,
        &turn,&sprite,&receipt)==THERON_TURN_RECHECK);
    assert(receipt.cpu.a==0 && turn.aux_290e==4 && turn.zp_c7==0 && turn.zp_c8==0xff);
    TheronV1SceneDirectionCheckReceipt saved=receipt;
    TheronV1SceneDirectionSprite saved_sprite=sprite;
    assert(!theron_v1_scene_direction_check(&source,bank,sizeof bank,0,0,
        &sprite,&receipt));
    assert(receipt.pointer==saved.pointer && receipt.cpu.a==saved.cpu.a &&
        sprite.zp_cd==saved_sprite.zp_cd &&
        sprite.sprite_x_2e7a==saved_sprite.sprite_x_2e7a);
    search.zp_cd^=1;
    assert(theron_v1_scene_direction_search_check(&source,bank,sizeof bank,
        &search,&sprite,&receipt)==THERON_SEARCH_INVALID);
    printf("PASS: %s source direction check and search/turn continuation\n",kind);
    return 0;
}

int main(void)
{
    static const struct { const char *kind,*env,*md5; } variants[]={
        {"jp-bin","FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN},
        {"jp-iso","FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO},
        {"us-bin","FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN},
        {"us-iso","FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO}
    };
    bool ran=false;
    for (size_t i=0;i<sizeof variants/sizeof variants[0];++i) {
        const char *path=getenv(variants[i].env);
        if (path) {
            int result=run(variants[i].kind,path,variants[i].md5);
            if (result) return result;
            ran=true;
        }
    }
    return ran?0:77;
}
