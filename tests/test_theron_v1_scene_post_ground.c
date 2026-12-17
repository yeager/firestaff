#include "theron_v1_scene_post_ground.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_intervening_draw.h"
#include "theron_v1_scene_live_stages.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Theron_V1_VdcDevice actual, expected, before;
typedef struct { uint64_t hash; size_t count; } Writes;
static void observe(void *context,uint16_t address,uint16_t word)
{
    Writes *w=context;
    w->hash=(w->hash ^ (((uint32_t)address<<16)|word))*UINT64_C(1099511628211);
    ++w->count;
}

static void test_repeat(const TheronV1ScenePostGroundSource *source,
    const TheronV1SceneAssets *assets,const TheronV1CompactFont *font,
    const TheronV1SceneStageTextSource *text,const uint8_t *name,
    const void *ram,bool jp)
{
    TheronV1SceneStageSlot slots[4]={{0}};
    slots[0].bound_2977=0xaf;
    uint8_t rows[16]={0},af[6],ef[6],visible[4];
    memcpy(af,assets->neighbors.initial_flags,sizeof af);
    memcpy(ef,af,sizeof ef);
    const uint8_t (*surfaces)[8]=(const uint8_t (*)[8])assets->surfaces.entries;
    size_t count=sizeof assets->surfaces.entries/sizeof surfaces[0];
    theron_v1_vdc_device_init(&actual);
    theron_v1_vdc_device_init(&expected);
    Writes a={0,0},e={0,0};
    theron_v1_vdc_device_set_vwr_observer(&actual,observe,&a);
    theron_v1_vdc_device_set_vwr_observer(&expected,observe,&e);
    assert(theron_v1_scene_stage_visibility(slots,1,visible));
    assert(theron_v1_scene_stage_bands_to_vdc(&expected,0,surfaces,count,&assets->stage_bands));
    assert(theron_v1_scene_stage_text_draw(&expected,text,&assets->surfaces,font,0,name,8));
    assert(theron_v1_scene_neighbors_to_vdc(&expected,0,visible,ef,surfaces,count,&assets->neighbors));
    assert(theron_v1_scene_intervening_draw_to_vdc(&expected,assets,font,0,0,rows));
    if (jp) {
        TheronV1ScenePostGroundState state={1,0,0,0xaf,{1,2,3},{1,2,3}};
        TheronV1ScenePostGroundCountersJP counters={0xff,0x12};
        assert(theron_v1_scene_post_ground_redraw_jp(source,&state,&counters,&actual,
            assets,font,text,ram,slots,1,af,0,rows));
        assert(counters.count_2923==0 && counters.count_2925==0x13 && !state.previous_2e39);
        before=actual; state.previous_2e39=0xff;
        assert(!theron_v1_scene_post_ground_redraw_jp(source,&state,&counters,&actual,
            assets,font,text,ram,slots,1,af,0,rows));
    } else {
        TheronV1ScenePostGroundStateUS state={1,0,0,0xaf,{1,2,3},{1,2,3}};
        TheronV1ScenePostGroundCountersUS counters={0xff,0x12};
        assert(theron_v1_scene_post_ground_redraw_us(source,&state,&counters,&actual,
            assets,font,text,ram,slots,1,af,0,rows));
        assert(counters.count_2923==0 && counters.count_2925==0x13 && !state.previous_2e3a);
        before=actual; state.previous_2e3a=0xff;
        assert(!theron_v1_scene_post_ground_redraw_us(source,&state,&counters,&actual,
            assets,font,text,ram,slots,1,af,0,rows));
    }
    assert(a.count && a.count==e.count && a.hash==e.hash);
    assert(!memcmp(af,ef,sizeof af) && !memcmp(&before,&actual,sizeof actual));
    assert(!memcmp(actual.vram,expected.vram,sizeof actual.vram));
}

static void test_draw_jp(const uint8_t *media,size_t size,const char *md5,
    const TheronV1ScenePostGroundSource *source)
{
    TheronV1SceneAssets assets;
    TheronV1CompactFont font;
    TheronV1SceneStageTextSource text;
    TheronV1SceneStageTextNamesJP names;
    TheronV1SceneStageTextRamJP ram={{0}};
    TheronV1SceneRecordPayload receipt={0};
    assert(theron_v1_scene_assets_read(media,size,md5,&assets));
    assert(theron_v1_compact_font_read(media,size,md5,&font));
    assert(theron_v1_scene_stage_text_source_read(media,size,md5,&text));
    assert(theron_v1_scene_stage_text_names_read_jp(media,size,md5,&names));
    unsigned index=0;
    while (index<17u && !names.valid[index]) ++index;
    assert(index<17u);
    receipt.record.selected_handle=(uint16_t)(0x0800u+index);
    receipt.record.packed=names.packed[index];
    assert(theron_v1_scene_stage_text_ram_write_jp(&names,&receipt,&ram));
    test_repeat(source,&assets,&font,&text,ram.bytes,&ram,true);
    TheronV1SceneStageSlot slots[4]={{0}};
    slots[0].bound_2977=0xaf;
    uint8_t rows[16]={0}, af[6], ef[6], previous=0xff;
    memcpy(af,assets.neighbors.initial_flags,sizeof af);
    memcpy(ef,af,sizeof ef);
    TheronV1ScenePostGroundState state={1,0,0xff,0xaf,{1,2,3},{1,2,3}};
    TheronV1ScenePostGroundCountersJP counters={0xff,0x12};
    theron_v1_vdc_device_init(&actual);
    theron_v1_vdc_device_init(&expected);
    Writes a={0,0},e={0,0};
    theron_v1_vdc_device_set_vwr_observer(&actual,observe,&a);
    theron_v1_vdc_device_set_vwr_observer(&expected,observe,&e);
    assert(theron_v1_scene_initial_draw_with_ram_jp(&expected,&assets,&font,&text,
        &ram,slots,1,&previous,0,ef,0,rows));
    assert(theron_v1_scene_post_ground_draw_jp(source,&state,&counters,&actual,
        &assets,&font,&text,&ram,slots,1,af,0,rows));
    assert(a.count && a.count==e.count && a.hash==e.hash);
    assert(state.previous_2e39==previous && previous==0 &&
        counters.count_2923==0 && counters.count_2925==0x13);
    assert(!memcmp(af,ef,sizeof af) && !memcmp(actual.vram,expected.vram,sizeof actual.vram));
    before=actual;
    state.previous_2e39=0xff;
    state.stage0_bounds=0;
    TheronV1ScenePostGroundCountersJP saved=counters;
    assert(!theron_v1_scene_post_ground_draw_jp(source,&state,&counters,&actual,
        &assets,&font,&text,&ram,slots,1,af,0,rows));
    assert(!memcmp(&actual,&before,sizeof actual) && a.count==e.count &&
        !memcmp(&saved,&counters,sizeof saved) && state.previous_2e39==0xff);
}

static void test_draw_us(const uint8_t *media,size_t size,const char *md5,
    const TheronV1ScenePostGroundSource *source)
{
    TheronV1SceneAssets assets;
    TheronV1CompactFont font;
    TheronV1SceneStageTextSource text;
    TheronV1SceneStageTextNamesUS names;
    TheronV1SceneStageTextRamUS ram={{0}};
    TheronV1SceneRecordPayload receipt={0};
    assert(theron_v1_scene_assets_read(media,size,md5,&assets));
    assert(theron_v1_compact_font_read(media,size,md5,&font));
    assert(theron_v1_scene_stage_text_source_read(media,size,md5,&text));
    assert(theron_v1_scene_stage_text_names_read_us(media,size,md5,&names));
    unsigned index=0;
    while (index<17u && !names.valid[index]) ++index;
    assert(index<17u);
    receipt.record.selected_handle=(uint16_t)(0x0800u+index);
    receipt.record.packed=names.packed[index];
    assert(theron_v1_scene_stage_text_ram_write_us(&names,&receipt,&ram));
    test_repeat(source,&assets,&font,&text,ram.bytes,&ram,false);
    TheronV1SceneStageSlot slots[4]={{0}};
    slots[0].bound_2977=0xaf;
    uint8_t rows[16]={0}, af[6], ef[6], previous=0xff;
    memcpy(af,assets.neighbors.initial_flags,sizeof af);
    memcpy(ef,af,sizeof ef);
    TheronV1ScenePostGroundStateUS state={1,0,0xff,0xaf,{1,2,3},{1,2,3}};
    TheronV1ScenePostGroundCountersUS counters={0xff,0x12};
    theron_v1_vdc_device_init(&actual);
    theron_v1_vdc_device_init(&expected);
    Writes a={0,0},e={0,0};
    theron_v1_vdc_device_set_vwr_observer(&actual,observe,&a);
    theron_v1_vdc_device_set_vwr_observer(&expected,observe,&e);
    assert(theron_v1_scene_initial_draw_with_ram_us(&expected,&assets,&font,&text,
        &ram,slots,1,&previous,0,ef,0,rows));
    assert(theron_v1_scene_post_ground_draw_us(source,&state,&counters,&actual,
        &assets,&font,&text,&ram,slots,1,af,0,rows));
    assert(a.count && a.count==e.count && a.hash==e.hash);
    assert(state.previous_2e3a==previous && previous==0 &&
        counters.count_2923==0 && counters.count_2925==0x13);
    assert(!memcmp(af,ef,sizeof af) && !memcmp(actual.vram,expected.vram,sizeof actual.vram));
    before=actual;
    state.previous_2e3a=0xff;
    state.stage0_bounds=0;
    TheronV1ScenePostGroundCountersUS saved=counters;
    assert(!theron_v1_scene_post_ground_draw_us(source,&state,&counters,&actual,
        &assets,&font,&text,&ram,slots,1,af,0,rows));
    assert(!memcmp(&actual,&before,sizeof actual) && a.count==e.count &&
        !memcmp(&saved,&counters,sizeof saved) && state.previous_2e3a==0xff);
}

int main(int argc, char **argv)
{
    if (argc!=3) return 2;
    const char *md5=!strcmp(argv[1],"bin") ? THERON_TRACK02_MD5_JP_BIN :
        !strcmp(argv[1],"iso") ? THERON_TRACK02_MD5_JP_ISO :
        !strcmp(argv[1],"us-bin") ? THERON_TRACK02_MD5_US_BIN :
        !strcmp(argv[1],"us-iso") ? THERON_TRACK02_MD5_US_ISO : NULL;
    FILE *f;
    if (!md5 || !(f=fopen(argv[2],"rb"))) return 2;
    if (fseek(f,0,SEEK_END)) { fclose(f); return 2; }
    long n=ftell(f);
    if (n<=0 || fseek(f,0,SEEK_SET)) { fclose(f); return 2; }
    uint8_t *media=malloc((size_t)n);
    if (!media || fread(media,1,(size_t)n,f)!=(size_t)n) {
        free(media); fclose(f); return 2;
    }
    fclose(f);
    bool us=!strcmp(argv[1],"us-bin") || !strcmp(argv[1],"us-iso");
    TheronV1ScenePostGroundSource source;
    if (us) {
        assert(theron_v1_scene_post_ground_read_us(media,(size_t)n,md5,&source));
        test_draw_us(media,(size_t)n,md5,&source);
        TheronV1ScenePostGroundStateUS state={1,0,0xff,0xaf,{1,2,3},{4,5,6}};
        assert(theron_v1_scene_post_ground_initial_us(&source,&state));
        assert(!memcmp(state.old_292b,state.new_292e,3));
        TheronV1ScenePostGroundStateUS before=state;
        state.selected_2df4=1;
        assert(!theron_v1_scene_post_ground_initial_us(&source,&state));
        state=before; state.previous_2e3a=0;
        assert(!theron_v1_scene_post_ground_initial_us(&source,&state));
        state=before; state.stage0_bounds=0;
        assert(!theron_v1_scene_post_ground_initial_us(&source,&state));
        state=before; state.count_da=2;
        assert(!theron_v1_scene_post_ground_initial_us(&source,&state));
        assert(!memcmp(state.new_292e,before.new_292e,3));
        TheronV1ScenePostGroundState jp={1,0,0xff,0xaf,{1,2,3},{4,5,6}};
        assert(!theron_v1_scene_post_ground_initial_jp(&source,&jp));
        media[0]^=1u;
        assert(!theron_v1_scene_post_ground_read_us(media,(size_t)n,md5,&source));
        free(media);
        return 0;
    }
    assert(theron_v1_scene_post_ground_read_jp(media,(size_t)n,md5,&source));
    test_draw_jp(media,(size_t)n,md5,&source);
    /* Cold path inputs, with distinct bytes to exercise the TII copy. */
    TheronV1ScenePostGroundState state={1,0,0xff,0xaf,{1,2,3},{4,5,6}};
    assert(theron_v1_scene_post_ground_initial_jp(&source,&state));
    assert(!memcmp(state.old_292b,state.new_292e,3));
    TheronV1ScenePostGroundState before=state;
    state.selected_2df3=1;
    assert(!theron_v1_scene_post_ground_initial_jp(&source,&state));
    state=before; state.previous_2e39=0;
    assert(!theron_v1_scene_post_ground_initial_jp(&source,&state));
    state=before; state.stage0_bounds=0;
    assert(!theron_v1_scene_post_ground_initial_jp(&source,&state));
    state=before; state.count_da=2;
    assert(!theron_v1_scene_post_ground_initial_jp(&source,&state));
    assert(!memcmp(state.new_292e,before.new_292e,3));
    media[0]^=1u;
    assert(!theron_v1_scene_post_ground_read_jp(media,(size_t)n,md5,&source));
    free(media);
    return 0;
}
