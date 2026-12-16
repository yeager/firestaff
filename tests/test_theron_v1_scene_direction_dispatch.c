#include "theron_v1_scene_direction_dispatch.h"
#include "theron_v1_scene_media_internal.h"

#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Conditional static bank-$6B test. Source rows are authentic; the caller
 * supplies X and initial sprite shadows to exercise the bounded dispatch. */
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
    TheronV1SceneDirectionDispatchSource source;
    if (!theron_v1_scene_direction_dispatch_read(track,(size_t)length,md5,&source)) {
        free(track);
        return 77;
    }
    uint8_t bank[8192],window[256];
    size_t base=(source.coordinates.jp?0x81800u:0x82000u)+3u*8192u;
    assert(scene_media_copy_user(track,(size_t)length,md5,base,bank,sizeof bank));
    free(track);
    static const struct {
        uint8_t mode,x,a,y,c9,ca,cd,sy,flag,last,sx_jp,sx_us;
        TheronV1SceneDirectionDispatchRoute route;
    } cases[]={
        {1,0,0x80,7,0xff,2,0,0,0,0,0,0,THERON_DIRECTION_DISPATCH_RETURN},
        {4,0,1,0,3,5,0x78,0xf0,0,0x65,0x2c,0x2c,
            THERON_DIRECTION_DISPATCH_SPRITE_WRITTEN},
        {5,0,1,0,4,6,0x86,0x0c,1,0x6c,0x38,0x38,
            THERON_DIRECTION_DISPATCH_SPRITE_WRITTEN},
        {2,12,1,0,1,3,0x90,0x20,1,0x80,0x14,0x14,
            THERON_DIRECTION_DISPATCH_SPRITE_WRITTEN},
        {7,1,0,8,6,8,0,0,0,0,0,0,THERON_DIRECTION_DISPATCH_RETURN},
        {7,3,0,8,6,8,0,0,0,0,0,0,THERON_DIRECTION_DISPATCH_RETURN},
        {12,0,1,0,11,0xff,0x7b,0xf6,0,6,0xad,0xa5,
            THERON_DIRECTION_DISPATCH_SPRITE_WRITTEN},
        {12,1,1,0,11,0xff,0x8a,0x14,1,5,0xad,0xa5,
            THERON_DIRECTION_DISPATCH_SPRITE_WRITTEN}
    };
    for (size_t i=0;i<sizeof cases/sizeof cases[0];++i) {
        size_t off=(source.coordinates.jp?0x17ceu:0x17dcu)+2u*cases[i].mode;
        uint16_t p=(uint16_t)(bank[off] | (uint16_t)bank[off+1]<<8);
        assert(p>=0x6000u && p<=0x7f00u);
        memcpy(window,bank+(p&8191u),sizeof window);
        TheronV1SceneCoordinateResult coords;
        assert(theron_v1_scene_direction_coordinates(&source.coordinates,window,
            sizeof window,&coords)==THERON_COORDINATES_CONTINUE);
        TheronV1SceneDirectionSprite sprite={0x11,0x22,0xa4,0x33,0x44};
        TheronV1SceneDirectionDispatch out;
        assert(theron_v1_scene_direction_dispatch(&source,window,sizeof window,
            &coords,cases[i].x,&sprite,&out)==cases[i].route);
        assert(out.a==cases[i].a && out.y==cases[i].y &&
            out.c9==cases[i].c9 && out.ca==cases[i].ca);
        if (cases[i].route==THERON_DIRECTION_DISPATCH_SPRITE_WRITTEN) {
            assert(sprite.zp_cd==cases[i].cd && sprite.sprite_y_2e3a==cases[i].sy &&
                sprite.sprite_flags_2eba==(0xa4u|cases[i].flag) &&
                sprite.last_2911==cases[i].last &&
                sprite.sprite_x_2e7a==(source.coordinates.jp?cases[i].sx_jp:cases[i].sx_us));
        } else {
            assert(sprite.zp_cd==0x11 && sprite.sprite_y_2e3a==0x22 &&
                sprite.sprite_flags_2eba==0xa4 && sprite.last_2911==0x33 &&
                sprite.sprite_x_2e7a==0x44);
        }
        TheronV1SceneDirectionDispatch saved=out;
        assert(theron_v1_scene_direction_dispatch(&source,window,255,&coords,0,
            &sprite,&out)==THERON_DIRECTION_DISPATCH_INVALID);
        assert(out.c9==saved.c9 && out.ca==saved.ca && out.x==saved.x &&
            out.y==saved.y && out.a==saved.a);
    }
    printf("PASS: %s source direction dispatch\n",kind);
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
