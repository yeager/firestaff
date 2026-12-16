#include "theron_v1_scene_stage_text_ram_jp.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    if (argc != 3 && argc != 5) return 77;
    FILE *f=fopen(argv[1],"rb");
    assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f);
    assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)length);
    assert(raw && fread(raw,1,(size_t)length,f)==(size_t)length);
    fclose(f);
    TheronV1SceneStageTextNamesJP names;
    TheronV1SceneStageTextSource source;
    assert(theron_v1_scene_stage_text_names_read_jp(raw,(size_t)length,argv[2],&names));
    assert(theron_v1_scene_stage_text_source_read(raw,(size_t)length,argv[2],&source));
    TheronV1CompactFont font;
    TheronV1SceneSurfaces surfaces;
    assert(theron_v1_compact_font_read(raw,(size_t)length,argv[2],&font));
    assert(theron_v1_scene_read_surfaces(raw,(size_t)length,argv[2],&surfaces));
    free(raw);
    assert(names.valid[0] && names.packed[0]==0);
    TheronV1SceneRecordPayload receipt={0};
    receipt.record.selected_handle=0x0800;
    receipt.record.packed=names.packed[0];
    TheronV1SceneStageTextRamJP ram, original;
    memset(&ram,0xa5,sizeof ram); original=ram;
    receipt.stage=4;
    assert(!theron_v1_scene_stage_text_ram_write_jp(&names,&receipt,&ram));
    assert(!memcmp(&ram,&original,sizeof ram));
    receipt.stage=0;
    assert(theron_v1_scene_stage_text_ram_write_jp(&names,&receipt,&ram));
    assert(!memcmp(ram.bytes,"THERON",7));
    assert(ram.bytes[7]==0xa5 && ram.bytes[32]==0 && ram.bytes[33]==0xa5);
    TheronV1SceneStageTextMeasure measure;
    assert(theron_v1_scene_stage_text_measure_jp(&source,&ram,0,&measure));
    assert(measure.text_pointer==0x2d14 && measure.auxiliary_pointer==0x2d34);
    assert(measure.name_length==6 && measure.name_width==0x24 &&
           measure.auxiliary_length==0 && measure.auxiliary_width==0);
    static Theron_V1_VdcDevice actual, expected, before;
    theron_v1_vdc_device_init(&actual);
    theron_v1_vdc_device_init(&expected);
    assert(theron_v1_scene_stage_text_draw(&expected, &source, &surfaces,
        &font, 0, ram.bytes, 8));
    assert(theron_v1_scene_stage_text_ram_draw_jp(&actual, &source, &surfaces,
        &font, &ram, 0));
    assert(!memcmp(actual.vram, expected.vram, sizeof actual.vram));
    before=actual;
    assert(!theron_v1_scene_stage_text_ram_draw_jp(&actual, &source, &surfaces,
        &font, &ram, 4));
    assert(!memcmp(&actual, &before, sizeof actual));
    uint16_t word;
    assert(theron_v1_scene_stage_hex_word((const uint8_t *)"AAKP",&word) && word==0x00afu);
    assert(!theron_v1_scene_stage_hex_word((const uint8_t *)"AAA@",&word) && word==0x00afu);
    unsigned supported=0;
    for (unsigned i=0;i<17u;++i) {
        if (!names.valid[i]) continue;
        ++supported;
        receipt.record.selected_handle=(uint16_t)(0x0800u+i);
        receipt.record.packed=names.packed[i];
        for (unsigned stage=0;stage<4u;++stage) {
            receipt.stage=(uint8_t)stage;
            memset(&ram,0xa5,sizeof ram);
            assert(theron_v1_scene_stage_text_ram_write_jp(&names,&receipt,&ram));
            assert(theron_v1_scene_stage_text_measure_jp(&source,&ram,(uint8_t)stage,&measure));
            assert(measure.name_length+1u==names.name_size[i]);
            assert(measure.auxiliary_length+1u==names.auxiliary_size[i]);
            assert(measure.name_width==6u*measure.name_length);
            assert(measure.auxiliary_width==6u*measure.auxiliary_length);
        }
    }
    assert(supported>0);
    if (argc==5) {
        f=fopen(argv[3],"r"); assert(f);
        char line[1024]; unsigned count=0;
        while (fgets(line,sizeof line,f)) {
            unsigned frame,addr,value;
            if (sscanf(line,"seq=%*u frame=%u addr=%x value=%x",&frame,&addr,&value)==3 &&
                frame==4232 && addr>=0x1f0d14 && addr<=0x1f0d1a) {
                unsigned expected=(unsigned char)"THERON"[addr-0x1f0d14];
                if (addr==0x1f0d1a) assert(value==0u || value==0x0au);
                else assert(value==expected);
                ++count;
            }
        }
        fclose(f); assert(count>=7u);
        f=fopen(argv[4],"r"); assert(f); bool found=false;
        while (fgets(line,sizeof line,f))
            if (strstr(line,"frame=4234 ptr=2d14 aux=2d34 a0=06 a1=24 a2=00 a3=00"))
                found=true;
        fclose(f); assert(found);
    }
    printf("PASS: %u authenticated stage text records and cursor measures\n",supported);
    return 0;
}
