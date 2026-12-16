#include "theron_v1_scene_stage_text_ram_jp.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_map_chain_step.h"
#include "theron_v1_track02.h"

#include <string.h>

static bool parse_fields(const uint8_t bank[8192], uint16_t packed,
    uint8_t name[8], uint8_t *name_size, uint8_t auxiliary[20], uint8_t *aux_size)
{
    if (packed & 7u) return false;
    size_t pos = 0x11d8u + (packed >> 3u);
    unsigned field = 0, n = 0, a = 0, consumed = 0;
    while (field < 3u && pos < 8192u && consumed++ < 256u) {
        uint8_t c = bank[pos++];
        if (!c || (c & 0x80u)) return false;
        if (c == 0x0au) { ++field; continue; }
        if (!field) {
            if (n >= 7u) return false;
            name[n++] = c;
        } else {
            if (a >= 19u) return false;
            auxiliary[a++] = c;
        }
    }
    if (field != 3u) return false;
    name[n] = 0; auxiliary[a] = 0;
    *name_size = (uint8_t)(n + 1u);
    *aux_size = (uint8_t)(a + 1u);
    return true;
}

bool theron_v1_scene_stage_text_names_read_jp(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneStageTextNamesJP *out)
{
    static const uint8_t copy_code[] = {
        0xbd,0xf3,0x27,0x91,0x8a,0xc8,0xe8,0xc9,0x0a,0xd0,0xf5,
        0x88,0x62,0x91,0x8a,0xc2,0xbd,0xf3,0x27,0x91,0x8c,0xc8,
        0xe8,0xc9,0x0a,0xd0,0xf5,0x88,0xbd,0xf3,0x27,0x91,0x8c,
        0xc8,0xe8,0xc9,0x0a,0xd0,0xf5,0x88,0x62,0x91,0x8c,0xe8,0xe8,0xa0,0x04
    };
    static const uint8_t measure_code[] = {
        0xc2,0xb1,0x8a,0xf0,0x03,0xc8,0xd0,0xf9,0x84,0xa0,
        0x98,0x0a,0x85,0xa1,0x0a,0x65,0xa1,0x85,0xa1,0xc2,
        0xb1,0x8c,0xf0,0x03,0xc8,0xd0,0xf9,0x84,0xa2,0x98,
        0x0a,0x85,0xa3,0x0a,0x65,0xa3,0x85,0xa3,0xc2,0x60
    };
    static const uint8_t hex_code[] = {
        0x64,0x8c,0x64,0x8d,0xbd,0xf3,0x27,0x38,0xe9,0x41,
        0x18,0x65,0x8c,0x85,0x8c,0x90,0x02,0xe6,0x8d,0xe8
    };
    TheronV1SceneRecordPayloadJP payload;
    TheronV1SceneStageTextNamesJP result = {0};
    uint8_t bank[8192], code[sizeof copy_code], hex[sizeof hex_code], measure[sizeof measure_code];
    size_t base = 0x81800u + 4u*8192u;
    if (!track || !md5 || !out || !scene_media_jp(md5) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !scene_media_copy_user(track,size,md5,base+0x156bu,code,sizeof code) ||
        memcmp(code,copy_code,sizeof code) ||
        !scene_media_copy_user(track,size,md5,base+0x14bau,hex,sizeof hex) ||
        memcmp(hex,hex_code,sizeof hex) ||
        !scene_media_copy_user(track,size,md5,0x81800u+6u*8192u+0x1dc9u,measure,sizeof measure) ||
        memcmp(measure,measure_code,sizeof measure) ||
        !theron_v1_scene_record_payload_read_jp(track,size,md5,&payload) ||
        !scene_media_copy_user(track,size,md5,0x81800u+13u*8192u,bank,sizeof bank))
        return false;
    for (unsigned i=0; i<17u; ++i) {
        if (!payload.valid_tail[i]) continue;
        result.packed[i]=payload.records.entries[99u+i];
        result.valid[i]=(uint8_t)parse_fields(bank,result.packed[i],result.names[i],
            &result.name_size[i],result.auxiliary[i],&result.auxiliary_size[i]);
    }
    result.ready=true;
    *out=result;
    return true;
}

bool theron_v1_scene_stage_text_ram_write_jp(
    const TheronV1SceneStageTextNamesJP *names,
    const TheronV1SceneRecordPayload *record, TheronV1SceneStageTextRamJP *ram)
{
    if (!names || !names->ready || !record || !ram || record->stage >= 4u)
        return false;
    Theron_V1_MapChainStep step=theron_v1_map_chain_step(record->record.selected_handle);
    if ((step.kind != THERON_MAP_CHAIN_NEXT &&
         step.kind != THERON_MAP_CHAIN_ATTRIBUTE_NEXT) ||
        step.type != 2u || step.index >= 17u) return false;
    unsigned i=step.index, stage=record->stage;
    if (!names->valid[i] || names->packed[i] != record->record.packed ||
        !names->name_size[i] || names->name_size[i] > 8u ||
        !names->auxiliary_size[i] || names->auxiliary_size[i] > 20u)
        return false;
    memcpy(ram->bytes+8u*stage,names->names[i],names->name_size[i]);
    memcpy(ram->bytes+32u+20u*stage,names->auxiliary[i],names->auxiliary_size[i]);
    return true;
}

bool theron_v1_scene_stage_text_measure_jp(
    const TheronV1SceneStageTextSource *source,
    const TheronV1SceneStageTextRamJP *ram, uint8_t stage,
    TheronV1SceneStageTextMeasure *out)
{
    if (!source || !source->ready || !ram || !out || stage >= 4u ||
        source->text_pointer[stage] != 0x2d14u+8u*stage ||
        source->auxiliary_pointer[stage] != 0x2d34u+20u*stage) return false;
    unsigned n=0, a=0;
    while (n<8u && ram->bytes[8u*stage+n]) ++n;
    while (a<20u && ram->bytes[32u+20u*stage+a]) ++a;
    if (n==8u || a==20u) return false;
    TheronV1SceneStageTextMeasure result = {
        source->text_pointer[stage],source->auxiliary_pointer[stage],
        (uint8_t)n,(uint8_t)(6u*n),(uint8_t)a,(uint8_t)(6u*a)
    };
    *out=result;
    return true;
}

bool theron_v1_scene_stage_hex_word(const uint8_t digits[4], uint16_t *out)
{
    if (!digits || !out) return false;
    uint16_t value=0;
    for (unsigned i=0; i<4u; ++i) {
        if (digits[i]<0x41u || digits[i]>0x50u) return false;
        value=(uint16_t)((value<<4u)+(digits[i]-0x41u));
    }
    *out=value;
    return true;
}

bool theron_v1_scene_stage_text_ram_draw_jp(Theron_V1_VdcDevice *device,
    const TheronV1SceneStageTextSource *source,
    const TheronV1SceneSurfaces *surfaces, const TheronV1CompactFont *font,
    const TheronV1SceneStageTextRamJP *ram, uint8_t stage)
{
    TheronV1SceneStageTextMeasure measure;
    if (!theron_v1_scene_stage_text_measure_jp(source, ram, stage, &measure))
        return false;
    return theron_v1_scene_stage_text_draw(device, source, surfaces, font, stage,
                                           ram->bytes + 8u * stage, 8u);
}
