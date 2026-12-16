#include "theron_v1_scene_direction_coordinates.h"
#include "theron_v1_scene_direction_select.h"
#include "theron_v1_scene_media_internal.h"

#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Static, conditional bank-$6B table projection. This does not claim that
 * MPR3, the source mode, or the pointer is live during gameplay. */
static int run(const char *kind,const char *path)
{
    const char *md5=!strcmp(kind,"jp-bin")?THERON_TRACK02_MD5_JP_BIN:
        !strcmp(kind,"jp-iso")?THERON_TRACK02_MD5_JP_ISO:
        !strcmp(kind,"us-bin")?THERON_TRACK02_MD5_US_BIN:
        !strcmp(kind,"us-iso")?THERON_TRACK02_MD5_US_ISO:NULL;
    if (!md5) return 77;
    FILE *f=fopen(path,"rb");
    if (!f) return 77;
    assert(!fseek(f,0,SEEK_END));
    long length=ftell(f);
    assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)length);
    assert(track && fread(track,1,(size_t)length,f)==(size_t)length);
    fclose(f);
    TheronV1SceneCoordinateSource source;
    TheronV1SceneDirectionSource selector;
    if (!theron_v1_scene_coordinate_source_read(track,(size_t)length,md5,&source) ||
        !theron_v1_scene_direction_source_read(track,(size_t)length,md5,&selector)) {
        free(track);
        return 77;
    }
    const size_t bank=(source.jp?0x81800u:0x82000u)+3u*8192u;
    uint8_t pointers[26],window[256],bank_bytes[8192];
    assert(scene_media_copy_user(track,(size_t)length,md5,bank,bank_bytes,
        sizeof bank_bytes));
    assert(scene_media_copy_user(track,(size_t)length,md5,
        bank+((source.jp?0x77ceu:0x77dcu)&8191u),pointers,sizeof pointers));
    static const uint8_t expected[12][3]={
        {0xff,2,0x10},{1,0,0x14},{2,4,0x64},{3,5,0x65},
        {4,6,0x6c},{5,7,0x74},{6,8,0x70},{7,9,0x71},
        {8,10,0x72},{9,11,0x73},{10,12,1},{11,0xff,6}
    };
    for (unsigned mode=1;mode<=12;++mode) {
        uint16_t pointer=(uint16_t)(pointers[2*mode] |
            (uint16_t)pointers[2*mode+1]<<8);
        assert(pointer>=0x6000u && pointer<=0x7f00u);
        memcpy(window,bank_bytes+(pointer&8191u),sizeof window);
        TheronV1SceneCoordinateResult r,from_window;
        uint16_t resolved=0;
        assert(theron_v1_scene_direction_coordinates_bank(&source,bank_bytes,
            sizeof bank_bytes,(uint8_t)mode,&resolved,&r)==THERON_COORDINATES_CONTINUE);
        assert(resolved==pointer);
        assert(theron_v1_scene_direction_coordinates(&source,window,sizeof window,
            &from_window)==THERON_COORDINATES_CONTINUE);
        assert(r.c9==from_window.c9 && r.ca==from_window.ca &&
            r.control==from_window.control && r.y==from_window.y &&
            r.records==from_window.records);
        assert(r.records==1 && r.y==5 && r.c9==expected[mode-1][0] &&
            r.ca==expected[mode-1][1] && r.control==expected[mode-1][2]);
        if (mode==12) {
            assert(pointer==(source.jp?0x78d3u:0x78e1u));
            TheronV1SceneDirectionSelect s={.input_28b8=0x10,
                .zp_c9=r.c9,.zp_ca=r.ca};
            assert(theron_v1_scene_direction_select(&selector,&s)==THERON_SELECT_MODE);
            s.input_28b8=0x40;
            assert(theron_v1_scene_direction_select(&selector,&s)==THERON_SELECT_RECHECK);
        }
    }
    uint16_t untouched_pointer=0x1234;
    TheronV1SceneCoordinateResult untouched={1,2,3,4,5};
    assert(theron_v1_scene_direction_coordinates_bank(&source,bank_bytes,
        sizeof bank_bytes,0,&untouched_pointer,&untouched)==THERON_COORDINATES_INVALID);
    assert(theron_v1_scene_direction_coordinates_bank(&source,bank_bytes,
        sizeof bank_bytes-1,12,&untouched_pointer,&untouched)==THERON_COORDINATES_INVALID);
    assert(untouched_pointer==0x1234 && untouched.c9==1 && untouched.ca==2 &&
        untouched.control==3 && untouched.y==4 && untouched.records==5);
    /* Exercise the $FF loop using a slice of real bank bytes. This slice is
     * a branch fixture, not a claimed live $C5/$C6 pointer. */
    unsigned offset=0;
    while (offset+sizeof window<=sizeof bank_bytes &&
           (bank_bytes[offset+5]!=0xff || bank_bytes[offset+8]==0xff)) ++offset;
    assert(offset+sizeof window<=sizeof bank_bytes);
    memcpy(window,bank_bytes+offset,sizeof window);
    TheronV1SceneCoordinateResult r={0};
    TheronV1SceneCoordinateRoute route=
        theron_v1_scene_direction_coordinates(&source,window,sizeof window,&r);
    assert(route==(window[8]?THERON_COORDINATES_CONTINUE:THERON_COORDINATES_RETURN));
    assert(r.records==2 && r.y==8 && r.c9==window[6] &&
        r.ca==window[7] && r.control==window[8]);
    TheronV1SceneCoordinateResult saved=r;
    assert(theron_v1_scene_direction_coordinates(&source,window,255,&r)==
        THERON_COORDINATES_INVALID);
    assert(r.c9==saved.c9 && r.ca==saved.ca && r.control==saved.control &&
        r.y==saved.y && r.records==saved.records);
    free(track);
    printf("PASS: %s source coordinate table and selector projection\n",kind);
    return 0;
}

int main(void)
{
    static const struct { const char *kind,*env; } variants[]={
        {"jp-bin","FIRESTAFF_THERON_TRACK02_JP_RAW"},
        {"jp-iso","FIRESTAFF_THERON_TRACK02_JP_ISO"},
        {"us-bin","FIRESTAFF_THERON_TRACK02_US_RAW"},
        {"us-iso","FIRESTAFF_THERON_TRACK02_US_ISO"}
    };
    bool ran=false;
    for (size_t i=0;i<sizeof variants/sizeof variants[0];++i) {
        const char *path=getenv(variants[i].env);
        if (path) {
            int result=run(variants[i].kind,path);
            if (result) return result;
            ran=true;
        }
    }
    return ran?0:77;
}
