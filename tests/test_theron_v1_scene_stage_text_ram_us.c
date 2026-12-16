#include "theron_v1_scene_stage_text_ram_us.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const char *path, const char *md5,
    TheronV1SceneStageTextNamesUS *out)
{
    FILE *f=fopen(path,"rb");
    assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f);
    assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)length);
    assert(raw && fread(raw,1,(size_t)length,f)==(size_t)length);
    fclose(f);
    TheronV1SceneStageTextSource source;
    assert(theron_v1_scene_stage_text_names_read_us(raw,(size_t)length,md5,out));
    assert(theron_v1_scene_stage_text_source_read(raw,(size_t)length,md5,&source));
    assert(!theron_v1_scene_stage_text_names_read_us(raw,(size_t)length,"invalid",out));
    free(raw);
    assert(out->valid[0] && out->packed[0]==0);
    TheronV1SceneRecordPayload receipt={0};
    receipt.record.selected_handle=0x0800;
    receipt.record.packed=out->packed[0];
    TheronV1SceneStageTextRamUS ram, original;
    memset(&ram,0xa5,sizeof ram); original=ram;
    receipt.stage=4;
    assert(!theron_v1_scene_stage_text_ram_write_us(out,&receipt,&ram));
    assert(!memcmp(&ram,&original,sizeof ram));
    receipt.stage=0;
    assert(theron_v1_scene_stage_text_ram_write_us(out,&receipt,&ram));
    assert(!memcmp(ram.bytes,"THERON",7));
    assert(ram.bytes[7]==0xa5 && ram.bytes[32]==0 && ram.bytes[33]==0xa5);
    TheronV1SceneStageTextMeasureUS measure;
    assert(theron_v1_scene_stage_text_measure_us(&source,&ram,0,&measure));
    assert(measure.text_pointer==0x2d15 && measure.auxiliary_pointer==0x2d35);
    assert(measure.name_length==6 && measure.name_width==0x24 &&
           measure.auxiliary_length==0 && measure.auxiliary_width==0);
    unsigned supported=0;
    for (unsigned i=0;i<17u;++i) {
        if (!out->valid[i]) continue;
        ++supported;
        receipt.record.selected_handle=(uint16_t)(0x0800u+i);
        receipt.record.packed=out->packed[i];
        for (unsigned stage=0;stage<4u;++stage) {
            receipt.stage=(uint8_t)stage;
            memset(&ram,0xa5,sizeof ram);
            assert(theron_v1_scene_stage_text_ram_write_us(out,&receipt,&ram));
            assert(theron_v1_scene_stage_text_measure_us(&source,&ram,(uint8_t)stage,&measure));
            assert(measure.name_length+1u==out->name_size[i]);
            assert(measure.auxiliary_length+1u==out->auxiliary_size[i]);
            assert(measure.name_width==6u*measure.name_length);
            assert(measure.auxiliary_width==6u*measure.auxiliary_length);
        }
    }
    assert(supported==8u);
    printf("PASS: %u authenticated US stage text records and cursor measures\n",supported);
}

int main(int argc, char **argv)
{
    if (argc!=3 && argc!=5 && argc!=7) return 77;
    TheronV1SceneStageTextNamesUS bin={0},iso={0};
    check(argv[1],argv[2],&bin);
    if (argc>=5) {
        check(argv[3],argv[4],&iso);
        assert(!memcmp(&bin,&iso,sizeof bin));
    }
    if (argc==7) {
        FILE *f=fopen(argv[5],"r"); assert(f);
        char line[1024]; unsigned count=0; bool nul=false;
        while (fgets(line,sizeof line,f)) {
            unsigned frame,addr,value,pc;
            if (sscanf(line,"seq=%*u frame=%u addr=%x value=%x pc=%x",
                       &frame,&addr,&value,&pc)==4 && frame==2952) {
                if (pc==0xd56e && addr>=0x1f0d15 && addr<=0x1f0d1a) {
                    assert(value==(unsigned char)"THERON"[addr-0x1f0d15]);
                    ++count;
                }
                if (pc==0xd578 && addr==0x1f0d1b && value==0) nul=true;
            }
        }
        fclose(f); assert(count==6 && nul);
        f=fopen(argv[6],"r"); assert(f); bool measured=false;
        while (fgets(line,sizeof line,f))
            if (strstr(line,"frame=2954 ptr=2d15 aux=2d35 a0=06 a1=24 a2=00 a3=00"))
                measured=true;
        fclose(f); assert(measured);
    }
    return 0;
}
