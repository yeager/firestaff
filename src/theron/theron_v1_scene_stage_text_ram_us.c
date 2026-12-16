#include "theron_v1_scene_stage_text_ram_us.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_map_chain_step.h"
#include <string.h>

/* US $6D:DB9F..DCxx expands packed five-bit symbols, including the
 * one-byte and four-byte dictionaries. Stop after the three newline fields
 * consumed by $6C:D56B. The source copy has no destination bounds, so this
 * projection accepts only fields fitting the retained source slots. */
static bool fields(const uint8_t bank[8192], uint16_t packed,
    uint8_t name[8], uint8_t *name_size, uint8_t auxiliary[20], uint8_t *aux_size)
{
    if (packed & 7u) return false;
    unsigned start=0x11d8u+((packed & 0xfff8u)>>2u);
    unsigned mode=0, field=0, n=0, a=0;
    for (unsigned symbol_index=0; symbol_index<384u; ++symbol_index) {
        unsigned at=start+2u*(symbol_index/3u);
        if (at+1u>=8192u) return false;
        unsigned pair=bank[at] | (unsigned)bank[at+1u]<<8u;
        unsigned symbol=(pair>>(10u-5u*(symbol_index%3u))) & 31u;
        uint8_t chars[4];
        unsigned count=0;
        if (mode) {
            unsigned index=mode==30u ? 32u+symbol*4u : symbol;
            unsigned limit=mode==30u ? 4u : 1u;
            for (unsigned k=0;k<limit;++k) {
                uint8_t c=bank[0x1450u+index+k];
                if (!c) break;
                chars[count++]=c;
            }
            mode=0;
        } else if (symbol==31u) return false;
        else if (symbol>=29u) { mode=symbol; continue; }
        else chars[count++]=symbol<26u ? (uint8_t)(0x41u+symbol) :
                            symbol==26u ? 0x20u : symbol==27u ? 0x2eu : 0x0au;
        for (unsigned k=0;k<count;++k) {
            uint8_t c=chars[k];
            if (!c || (c & 0x80u)) return false;
            if (c==0x0au) {
                if (++field==3u) {
                    name[n]=0; auxiliary[a]=0;
                    *name_size=(uint8_t)(n+1u); *aux_size=(uint8_t)(a+1u);
                    return true;
                }
            } else if (!field) {
                if (n>=7u) return false;
                name[n++]=c;
            } else {
                if (a>=19u) return false;
                auxiliary[a++]=c;
            }
        }
    }
    return false;
}

bool theron_v1_scene_stage_text_names_read_us(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneStageTextNamesUS *out)
{
    /* The payload reader authenticates the complete US BIN/ISO and checks
     * the decoder, pointer-selection and destination-store instructions. */
    static const uint8_t copy_code[] = {
        0xbd,0xf3,0x27,0x91,0x8a,0xc8,0xe8,0xc9,0x0a,0xd0,0xf5,
        0x88,0x62,0x91,0x8a,0xc2,0xbd,0xf3,0x27,0x91,0x8c,
        0xc8,0xe8,0xc9,0x0a,0xd0,0xf5,0x88,0xbd,0xf3,0x27,0x91,0x8c,
        0xc8,0xe8,0xc9,0x0a,0xd0,0xf5,0x88,0x62,0x91,0x8c,0xe8,0xe8,0xa0,0x04
    };
    static const uint8_t measure_code[] = {
        0xc2,0xb1,0x8a,0xf0,0x03,0xc8,0xd0,0xf9,0x84,0xa0,
        0x98,0x0a,0x85,0xa1,0x0a,0x65,0xa1,0x85,0xa1,0xc2,
        0xb1,0x8c,0xf0,0x03,0xc8,0xd0,0xf9,0x84,0xa2,0x98,
        0x0a,0x85,0xa3,0x0a,0x65,0xa3,0x85,0xa3,0xc2,0x60
    };
    TheronV1SceneRecordPayloadUS payload;
    TheronV1SceneStageTextNamesUS result={0};
    uint8_t bank[8192], code[sizeof copy_code], measure[sizeof measure_code];
    size_t base=0x82000u+4u*8192u;
    if (!track || !md5 || !out ||
        !theron_v1_scene_record_payload_read_us(track,size,md5,&payload) ||
        !scene_media_copy_user(track,size,md5,base+0x156bu,code,sizeof code) ||
        memcmp(code,copy_code,sizeof code) ||
        !scene_media_copy_user(track,size,md5,0x82000u+6u*8192u+0x1dc9u,measure,sizeof measure) ||
        memcmp(measure,measure_code,sizeof measure) ||
        !scene_media_copy_user(track,size,md5,0x82000u+13u*8192u,bank,sizeof bank))
        return false;
    for (unsigned i=0;i<17u;++i) {
        if (!payload.valid_tail[i]) continue;
        result.packed[i]=payload.records.entries[99u+i];
        result.valid[i]=(uint8_t)fields(bank,result.packed[i],result.names[i],
            &result.name_size[i],result.auxiliary[i],&result.auxiliary_size[i]);
    }
    result.ready=true;
    *out=result;
    return true;
}

bool theron_v1_scene_stage_text_ram_write_us(
    const TheronV1SceneStageTextNamesUS *names,
    const TheronV1SceneRecordPayload *record, TheronV1SceneStageTextRamUS *ram)
{
    if (!names || !names->ready || !record || !ram || record->stage>=4u)
        return false;
    Theron_V1_MapChainStep step=theron_v1_map_chain_step(record->record.selected_handle);
    if ((step.kind!=THERON_MAP_CHAIN_NEXT &&
         step.kind!=THERON_MAP_CHAIN_ATTRIBUTE_NEXT) ||
        step.type!=2u || step.index>=17u) return false;
    unsigned i=step.index, stage=record->stage;
    if (!names->valid[i] || names->packed[i]!=record->record.packed ||
        !names->name_size[i] || names->name_size[i]>8u ||
        !names->auxiliary_size[i] || names->auxiliary_size[i]>20u)
        return false;
    memcpy(ram->bytes+8u*stage,names->names[i],names->name_size[i]);
    memcpy(ram->bytes+32u+20u*stage,names->auxiliary[i],names->auxiliary_size[i]);
    return true;
}

bool theron_v1_scene_stage_text_measure_us(
    const TheronV1SceneStageTextSource *source,
    const TheronV1SceneStageTextRamUS *ram, uint8_t stage,
    TheronV1SceneStageTextMeasureUS *out)
{
    if (!source || !source->ready || !ram || !out || stage>=4u ||
        source->text_pointer[stage]!=0x2d15u+8u*stage ||
        source->auxiliary_pointer[stage]!=0x2d35u+20u*stage) return false;
    unsigned n=0,a=0;
    while (n<8u && ram->bytes[8u*stage+n]) ++n;
    while (a<20u && ram->bytes[32u+20u*stage+a]) ++a;
    if (n==8u || a==20u) return false;
    TheronV1SceneStageTextMeasureUS result={
        source->text_pointer[stage],source->auxiliary_pointer[stage],
        (uint8_t)n,(uint8_t)(6u*n),(uint8_t)a,(uint8_t)(6u*a)
    };
    *out=result;
    return true;
}
