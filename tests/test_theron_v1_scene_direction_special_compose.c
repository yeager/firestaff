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
    TheronV1SceneDirectionSpecialSource special;
    assert(theron_v1_scene_direction_check_read(track,(size_t)length,md5,&source));
    assert(theron_v1_scene_direction_special_read(track,(size_t)length,md5,&special));
    bool jp=source.dispatch.coordinates.jp;
    size_t base=(jp?0x81800u:0x82000u)+3u*8192u;
    uint8_t bank[8192], table[14];
    assert(scene_media_copy_user(track,(size_t)length,md5,base,bank,sizeof bank));
    assert(scene_media_copy_user(track,(size_t)length,md5,
        base+((jp?0xd5a7u:0xd5b5u)&8191u),table,sizeof table));
    free(track);
    unsigned tested=0, ordinary=0;
    /* The initial directory entries do not select $FE in the authenticated
     * bank. For the second pass redirect one directory entry in this private
     * copy to a real $FE record inside the mode-7 source records. This tests
     * the $D530 branch without asserting a live game selects that entry. */
    for (unsigned pass=0;pass<2;++pass) {
        if (pass) {
            unsigned off=jp?0x17ceu:0x17dcu;
            unsigned mode7=bank[off+14u] | (unsigned)bank[off+15u]<<8;
            unsigned record=jp?0x78e2u:0x78f0u;
            assert(mode7<=record && (record-mode7)%3u==0 &&
                bank[(record&8191u)+2u]==0xfeu);
            bank[off+2u]=(uint8_t)record;
            bank[off+3u]=(uint8_t)(record>>8);
        }
        for (unsigned mode=1;mode<=12;++mode) {
            size_t off=(jp?0x17ceu:0x17dcu)+2u*mode;
            unsigned ptr=bank[off] | (unsigned)bank[off+1]<<8;
            if (ptr<0x6000u || ptr>0x7f00u) continue;
            const uint8_t *window=bank+(ptr&8191u);
            if (window[2]!=0xfeu) {
                TheronV1SceneDirectionSprite a={0},b=a;
                TheronV1SceneDirectionCheckReceipt ra,rb;
                bool old=theron_v1_scene_direction_check(&source,bank,sizeof bank,
                    (uint8_t)mode,0,&a,&ra);
                bool extended=theron_v1_scene_direction_check_with_special(&source,
                    bank,sizeof bank,(uint8_t)mode,0,NULL,&b,&rb);
                assert(old==extended);
                if (old) {
                    ++ordinary;
                    assert(ra.pointer==rb.pointer && ra.c7==rb.c7 && ra.c8==rb.c8 &&
                        ra.cpu.a==rb.cpu.a && ra.cpu.x==rb.cpu.x &&
                        ra.cpu.y==rb.cpu.y && ra.cpu.c9==rb.cpu.c9 && ra.cpu.ca==rb.cpu.ca);
                    assert(!memcmp(&a,&b,sizeof a));
                }
                continue;
            }
            static const uint8_t xs[]={0,0x40,0x4b,0x5e,0x71,0x86,0xa2,0xff};
            static const uint8_t vs[]={0,1,0x80};
            for (size_t xi=0;xi<sizeof xs;++xi) for (size_t vi=0;vi<sizeof vs;++vi) {
                TheronV1SceneDirectionSprite initial={0x11,0x40,0,0x33,xs[xi]};
                TheronV1SceneDirectionSprite actual=initial, expected=initial;
                TheronV1SceneDirectionCheckReceipt receipt={.c8=0x55};
                TheronV1SceneDirectionSpecialInputs in={&special,table,sizeof table,
                    xs[xi],vs[vi]};
                assert(!theron_v1_scene_direction_check(&source,bank,sizeof bank,
                    (uint8_t)mode,0,&actual,&receipt));
                assert(receipt.c8==0x55 && !memcmp(&actual,&initial,sizeof actual));
                TheronV1SceneDirectionSpecialResult setup;
                assert(theron_v1_scene_direction_special(&special,table,sizeof table,
                    xs[xi],vs[vi],&setup));
                TheronV1SceneCoordinateResult coords;
                TheronV1SceneCoordinateRoute cr=theron_v1_scene_direction_coordinates(
                    &source.dispatch.coordinates,window,256,&coords);
                TheronV1SceneDirectionDispatch cpu;
                bool expected_ok=cr!=THERON_COORDINATES_INVALID;
                if (cr==THERON_COORDINATES_RETURN) {
                    cpu=(TheronV1SceneDirectionDispatch){coords.c9,coords.ca,0,coords.y,0};
                } else if (cr==THERON_COORDINATES_CONTINUE) {
                    expected_ok=theron_v1_scene_direction_dispatch(&source.dispatch,
                        window,256,&coords,0,&expected,&cpu)!=THERON_DIRECTION_DISPATCH_INVALID;
                }
                bool ok=theron_v1_scene_direction_check_with_special(&source,bank,
                    sizeof bank,(uint8_t)mode,0,&in,&actual,&receipt);
                assert(ok==expected_ok);
                if (ok) {
                    ++tested;
                    assert(receipt.pointer==ptr && receipt.c7==window[1] &&
                        receipt.c8==setup.a && receipt.cpu.a==cpu.a &&
                        receipt.cpu.x==cpu.x && receipt.cpu.y==cpu.y &&
                        receipt.cpu.c9==cpu.c9 && receipt.cpu.ca==cpu.ca &&
                        !memcmp(&actual,&expected,sizeof actual));
                }
                actual=initial; receipt.c8=0x55; in.sprite_x^=1u;
                assert(!theron_v1_scene_direction_check_with_special(&source,bank,
                    sizeof bank,(uint8_t)mode,0,&in,&actual,&receipt));
                assert(receipt.c8==0x55 && !memcmp(&actual,&initial,sizeof actual));
                in.sprite_x=xs[xi]; in.table_size=13;
                assert(!theron_v1_scene_direction_check_with_special(&source,bank,
                    sizeof bank,(uint8_t)mode,0,&in,&actual,&receipt));
                assert(receipt.c8==0x55 && !memcmp(&actual,&initial,sizeof actual));
            }
        }
    }
    assert(tested>0 && ordinary>0);
    printf("PASS: %s special composition (%u cases, %u ordinary modes)\n",
        kind,tested,ordinary);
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
