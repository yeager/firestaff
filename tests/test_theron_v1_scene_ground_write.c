#include "theron_v1_scene_ground_write.h"
#include "theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check_writes(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)length); assert(track);
    assert(fread(track,1,(size_t)length,f)==(size_t)length); fclose(f);
    TheronV1SceneGroundWriteSource source;
    assert(theron_v1_scene_ground_write_read_jp(track,(size_t)length,
        md5,&source));
    uint8_t bank[8192];
    assert(scene_media_copy_user(track,(size_t)length,md5,
        0x81800u+12u*8192u,bank,sizeof bank));
    track[0]^=1;
    assert(!theron_v1_scene_ground_write_read_jp(track,(size_t)length,
        md5,&source));
    free(track);
    TheronV1SceneGroundTables tables={0x74,bank,sizeof bank};
    TheronV1SceneGroundBank target={0x74,bank,sizeof bank};
    TheronV1SceneGroundWrite result={0};
    uint8_t mpr=0;
    assert(!theron_v1_scene_ground_link_write_jp(&source,0x68,0x1806,0xfffe,
        &tables,&target,&mpr,&result));
    assert(!mpr);
    assert(theron_v1_scene_ground_link_write_jp(&source,0x68,0xcc02,0xfffe,
        &tables,&target,&mpr,&result));
    assert(mpr==0x74 && result.address==0x77a3 && bank[0x17a3]==0xfe &&
        bank[0x17a4]==0xff);
    assert(theron_v1_scene_ground_attribute_write_jp(&source,0x68,0xcc02,
        &tables,&target,&mpr,&result));
    assert(result.address==0x77a5 && result.after==(result.before&0x80) &&
        bank[0x17a5]==result.after);
    const char *trace=getenv("FIRESTAFF_THERON_GROUND_WRITE_TRACE");
    if (trace) {
        f=fopen(trace,"r"); assert(f);
        unsigned frame,b,off,val,pc,phys,count=0;
        while (fscanf(f,"%u %x %x %x %x %x",&frame,&b,&off,&val,&pc,&phys)==6) {
            if (frame<4200 || b!=0x74) continue;
            assert(count<3 && off==0x17a3+count && bank[off]==val);
            assert(pc==(count==0?0xcc56u:count==1?0xcc5bu:0xcdebu));
            assert(phys==(count<2?0xdc000u:0xd4000u)+(pc&8191u));
            ++count;
        }
        fclose(f); assert(count==3);
    }
}

int main(void)
{
    const char *raw=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *iso=getenv("FIRESTAFF_THERON_TRACK02_JP_ISO");
    if (!raw && !iso) return 77;
    if (raw) check_writes(raw,THERON_TRACK02_MD5_JP_BIN);
    if (iso) check_writes(iso,THERON_TRACK02_MD5_JP_ISO);
    puts("PASS: authenticated JP ground writes and optional replay");
    return 0;
}
