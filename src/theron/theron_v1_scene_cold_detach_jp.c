#include "theron_v1_scene_cold_detach_jp.h"

#define COLD_DETACH_TAG UINT32_C(0x43445431)

typedef struct {
    TheronV1SceneGroundBank bank;
    uint16_t address;
    size_t offset;
} Record;

bool theron_v1_scene_cold_detach_read_jp(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneColdDetachSource *out)
{
    TheronV1SceneColdDetachSource r;
    if (!out || !theron_v1_scene_object_detach_read_jp(track,size,md5,&r.detach))
        return false;
    r.tag=COLD_DETACH_TAG;
    *out=r;
    return true;
}

static bool view(TheronV1SceneGroundBankView get,void *ctx,uint8_t bank,
    TheronV1SceneGroundBank *out)
{
    return get(ctx,bank,out) && out->bank==bank && out->bytes && out->size<=8192u;
}

/* $5142 indexes the live tables at $69E3/$69F3/$6A03/$6A13. */
static bool record(TheronV1SceneGroundBankView get,void *ctx,uint8_t base,
    uint16_t handle,Record *out)
{
    unsigned type=(handle>>10)&15u;
    TheronV1SceneGroundBank t,b;
    if (type>6u || !view(get,ctx,(uint8_t)(base+12u),&t) ||
        t.size<=0xa13u+type) return false;
    uint16_t start=(uint16_t)(t.bytes[0x9f3u+type] |
                              (uint16_t)t.bytes[0xa03u+type]<<8);
    uint16_t address=(uint16_t)(start+(uint32_t)(handle&0x3ffu)*t.bytes[0x9e3u+type]);
    uint8_t bank=(uint8_t)(base+t.bytes[0xa13u+type]);
    if (address<0x6000u || address>0x7ffeu || !view(get,ctx,bank,&b) ||
        (size_t)(address-0x6000u)+1u>=b.size) return false;
    *out=(Record){b,address,address-0x6000u};
    return true;
}

static uint16_t next_word(const Record *r)
{
    return (uint16_t)(r->bank.bytes[r->offset] |
                      (uint16_t)r->bank.bytes[r->offset+1u]<<8);
}

static bool same(uint16_t a,uint16_t b) { return (a&0x3fffu)==(b&0x3fffu); }

bool theron_v1_scene_cold_detach_jp(const TheronV1SceneColdDetachSource *source,
    uint8_t base,uint16_t ground,uint16_t candidate,TheronV1SceneGroundBankView get,
    void *ctx,uint8_t *mpr3,TheronV1SceneColdDetachResult *out)
{
    Record object,previous;
    uint16_t seen[64],current=ground,previous_handle=0;
    unsigned n=0;
    if (!source || source->tag!=COLD_DETACH_TAG || base!=0x68u || !get ||
        !mpr3 || !out || ((ground>>10)&15u)!=3u ||
        ((candidate>>10)&15u)!=6u || same(ground,candidate) ||
        !record(get,ctx,base,candidate,&object) || next_word(&object)!=0xfffeu)
        return false;
    while (n<64u) {
        if (current==0xfffeu || current==0xffffu) return false;
        for (unsigned i=0;i<n;++i) if (same(seen[i],current)) return false;
        seen[n++]=current;
        if (same(current,candidate)) {
            if (n<2u || (previous.bank.bank==object.bank.bank &&
                          previous.address==object.address)) return false;
            /* $CC56/$CC5B restore the successor into the predecessor,
             * then $CC79/$CC7E clear the candidate's next word. */
            previous.bank.bytes[previous.offset]=0xfe;
            previous.bank.bytes[previous.offset+1u]=0xff;
            object.bank.bytes[object.offset]=0xfe;
            object.bank.bytes[object.offset+1u]=0xff;
            *mpr3=object.bank.bank;
            *out=(TheronV1SceneColdDetachResult){candidate,previous_handle,
                previous.address,object.address,previous.bank.bank,object.bank.bank};
            return true;
        }
        if (n>1u && ((current>>10)&15u)!=6u) return false;
        if (!record(get,ctx,base,current,&previous)) return false;
        previous_handle=current;
        current=next_word(&previous);
    }
    return false;
}
