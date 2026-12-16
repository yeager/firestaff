#include "theron_v1_bitmap_callsite.h"
#include "theron_v1_bitmap_iterator.h"

#include <string.h>

typedef struct {
    uint16_t jp, us;
    uint8_t bank, record[5], mode;
    bool fixed_mode;
} Site;

static const Site sites[] = {
    {0xc800,0xc80e,0x6b,{0x00,0x00,0x00,0x60,0x28},0x08,true},
    {0xc871,0xc87f,0x6b,{0x00,0x0a,0x16,0x45,0x09},0x08,true},
    {0xda3a,0xdb83,0x6d,{0x00,0x00,0x00,0xa0,0x10},0x0b,true},
    {0xda42,0xdb8b,0x6d,{0x00,0xa0,0x00,0xa0,0x10},0x0b,true},
    {0xdac7,0xdada,0x6a,{0x02,0x00,0x00,0x2b,0x07},0x00,false}
};

static bool bind(TheronV1BitmapMappedBus *mapping, TheronV1BitmapBlockBus *bus)
{
    if (!mapping) return false;
    return theron_v1_bitmap_mapped_bus(mapping,mapping->mpr,mapping->context,
                                      mapping->read,mapping->write,bus);
}

bool theron_v1_bitmap_callsite_start(TheronV1BitmapCallsite *state,
    TheronV1BitmapMappedBus *mapping, uint16_t ret, bool us, bool decimal_mode)
{
    TheronV1BitmapBlockBus bus;
    if (!state || decimal_mode || !mapping || !mapping->mpr ||
        !mapping->read || !mapping->write || mapping->mpr[1]!=0xf8 ||
        mapping->mpr[5]!=0x70 || !bind(mapping,&bus)) return false;
    const Site *site=NULL;
    for (unsigned i=0;i<sizeof sites/sizeof sites[0];++i)
        if ((us ? sites[i].us : sites[i].jp)==ret) { site=&sites[i]; break; }
    if (!site || mapping->mpr[ret>>13u]!=site->bank) return false;
    uint16_t target=us ? 0xb9a3u : 0xb920u;
    if (bus.read(bus.context,(uint16_t)(ret-2u))!=0x20 ||
        bus.read(bus.context,(uint16_t)(ret-1u))!=(uint8_t)target ||
        bus.read(bus.context,ret)!=(uint8_t)(target>>8u)) return false;
    /* The US scene panel is six pixels high at these two sites. */
    bool short_panel=us && (ret==0xdb83u || ret==0xdb8bu);
    for (unsigned i=0;i<5;++i) {
        uint8_t expected=(short_panel && i==4u) ? 6u : site->record[i];
        if (bus.read(bus.context,(uint16_t)(ret+1u+i))!=expected) return false;
    }
    if (site->fixed_mode && bus.read(bus.context,0x2007)!=site->mode) return false;
    TheronV1BitmapCallsite next={0};
    next.mapping=mapping;
    memcpy(next.mpr,mapping->mpr,sizeof next.mpr);
    next.tile_limit=((site->record[1]%8u+site->record[3]+7u)/8u) *
                    ((site->record[2]%8u+(short_panel ? 6u : site->record[4])+7u)/8u);
    if (!theron_v1_bitmap_chain_start(&bus,ret,us,false,&next.chain) ||
        !next.chain.has_tiles || !next.tile_limit) return false;
    *state=next;
    return true;
}

bool theron_v1_bitmap_callsite_step(TheronV1BitmapCallsite *state,
    Theron_V1_VdcDevice *device)
{
    TheronV1BitmapBlockBus bus;
    TheronV1BitmapIteratorAction action;
    if (!state || !device || state->done || !state->chain.pending ||
        !state->mapping || !state->mapping->mpr ||
        memcmp(state->mpr,state->mapping->mpr,sizeof state->mpr) ||
        state->tiles>=state->tile_limit || !bind(state->mapping,&bus)) return false;
    if (!theron_v1_bitmap_iterator_tile(device,&bus,false,&action)) return false;
    ++state->tiles;
    if (action==THERON_BITMAP_ITERATION_DONE) {
        if (state->tiles!=state->tile_limit ||
            !theron_v1_bitmap_chain_finish(&bus,&state->chain,&state->next_pc,
                                          &state->accumulator)) return false;
        state->done=true;
    }
    return true;
}
