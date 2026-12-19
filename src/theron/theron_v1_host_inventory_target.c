#include "theron_v1_host_inventory_target.h"
#include "theron_v1_host_pad_adapter.h"

bool theron_v1_host_inventory_target(uint8_t mode, uint8_t aux,
    const uint8_t *table, size_t size, TheronV1InventoryTarget *out)
{
    if (!table || !out ||
        !((mode==0x0fu && aux>=2u && aux<=4u) ||
          (mode==0x10u && aux<=1u))) return false;
    /* $D539..$D54E walks three-byte entries from offset 5.
     * $D550..$D57B doubles the second byte for the X shadow and
     * sign-extends the seven-bit third byte before adding the base Y.
     */
    size_t pos=5u+3u*aux;
    if (size<=pos+2u) return false;
    for (size_t i=5u;i<=pos;i+=3u)
        if (!table[i] || table[i]==0xffu) return false;
    if ((table[pos+2u]&0x80u) || table[pos+1u]>=0x80u) return false;
    unsigned dy=table[pos+2u];
    if (dy&0x40u) dy|=0x80u;
    TheronV1InventoryTarget result={table[pos],
        (uint8_t)(table[pos+1u]<<1), (uint8_t)(table[0]+dy)};
    *out=result;
    return true;
}

TheronV1InventorySteer theron_v1_host_inventory_steer(
    uint8_t mode, uint8_t aux, const uint8_t *table, size_t size,
    int sprite_x, int sprite_y, int target_x, int target_y, bool physical_held)
{
    TheronV1InventoryTarget current, candidate;
    if (!theron_v1_host_inventory_target(mode,aux,table,size,&current))
        return THERON_INVENTORY_UNSUPPORTED;
    if (target_x<0 || target_x>255 || target_y<0 || target_y>255)
        return THERON_INVENTORY_UNSUPPORTED;
    if (physical_held) return THERON_INVENTORY_WAIT;
    if (sprite_x!=current.sprite_x || sprite_y!=current.sprite_y)
        return THERON_INVENTORY_WAIT;
    unsigned first=mode==0x0f?2u:0u, last=mode==0x0f?4u:1u;
    int selected=-1;
    for (unsigned i=first;i<=last;i++) {
        if (!theron_v1_host_inventory_target(mode,(uint8_t)i,table,size,&candidate))
            return THERON_INVENTORY_UNSUPPORTED;
        int dx=target_x-(int)candidate.sprite_x, dy=target_y-(int)candidate.sprite_y;
        /* $D65F/$D6C1 emits the selection marker with SAT attributes
         * $0080/$0082, both 16x16. $D55D/$D57B supply its origin.
         * This is a host affordance bounded by the source marker's
         * rectangle, not a claim about original mouse hit testing.
         * Overlapping rectangles remain ambiguous.
         */
        if (dx>=0 && dx<16 && dy>=0 && dy<16) {
            if (selected>=0) return THERON_INVENTORY_UNSUPPORTED;
            selected=(int)i;
        }
    }
    if (selected<0) return THERON_INVENTORY_UNSUPPORTED;
    if (selected<(int)aux) return THERON_INVENTORY_LEFT;
    if (selected>(int)aux) return THERON_INVENTORY_RIGHT;
    return THERON_INVENTORY_ARRIVED;
}

TheronV1InventorySample theron_v1_host_inventory_sample(
    TheronV1InventorySteer route, uint8_t physical, uint8_t buttons,
    uint8_t pending, bool button_read)
{
    TheronV1InventorySample r={0};
    if (physical) { r.pad=physical; r.block=true; return r; }
    switch (route) {
    case THERON_INVENTORY_LEFT: r.pad=THERON_PAD_LEFT; break;
    case THERON_INVENTORY_RIGHT: r.pad=THERON_PAD_RIGHT; break;
    case THERON_INVENTORY_ARRIVED:
        r.pad=(uint8_t)((buttons|pending)&(THERON_PAD_I|THERON_PAD_II));
        if (button_read) r.consumed=(uint8_t)(pending&r.pad);
        break;
    case THERON_INVENTORY_WAIT: break;
    default: r.block=true; break;
    }
    return r;
}

bool theron_v1_host_inventory_latch_valid(uint8_t latched, bool inventory_mode,
    uint8_t current_mode)
{
    if (latched==THERON_INVENTORY_LATCH_OTHER) return !inventory_mode;
    return !latched || (inventory_mode && latched==current_mode);
}

bool theron_v1_host_inventory_read(TheronV1SceneColdMappedBus *bus,
    bool jp,TheronV1HostInventoryView *out)
{
    if (!out) return false;
    *out=(TheronV1HostInventoryView){0};
    uint8_t mode,aux;
    if (!bus || !bus->bound || bus->mpr[1]!=0xf8u ||
        !theron_v1_scene_cold_bus_read(bus,0x290d,&mode) ||
        (mode!=0x0fu && mode!=0x10u)) return false;
    out->mode=mode;
    if (!theron_v1_scene_cold_bus_read(bus,0x290e,&aux)) return true;
    out->aux=aux;
    /* $D515 indexes the live MPR3 table. Restrict this projection to
     * the authenticated game bank and the two observed source pointers.
     */
    if (bus->mpr[3]!=0x6bu) return true;
    uint8_t db,lo,hi,flags;
    uint16_t entry=(uint16_t)((jp?0x77ceu:0x77dcu)+2u*mode);
    if (!theron_v1_scene_cold_bus_read(bus,0x20db,&db) || !db ||
        !theron_v1_scene_cold_bus_read(bus,entry,&lo) ||
        !theron_v1_scene_cold_bus_read(bus,(uint16_t)(entry+1u),&hi))
        return true;
    uint16_t ptr=(uint16_t)(lo|((uint16_t)hi<<8));
    uint16_t expected=jp?(mode==0x0fu?0x7918u:0x793fu):
        (mode==0x0fu?0x7926u:0x794du);
    if (ptr!=expected || ptr<0x6000u || ptr>0x7fecu) return true;
    uint16_t d=jp?0u:1u;
    uint8_t hidden;
    /* $D65F hides sprite zero when $2922 is nonzero. Sprite kind $02
     * also replaces its Y with $FF before the SAT write.
     */
    if (!theron_v1_scene_cold_bus_read(bus,0x2922,&hidden) || hidden) return true;
    if (!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2e3au+d),&out->x) ||
        !theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2e7au+d),&out->y) ||
        !theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2ebau+d),&flags) ||
        (flags&1u) || (flags&0xfeu)==2u || out->y==0xffu) return true;
    for (unsigned i=0;i<sizeof out->table;i++)
        if (!theron_v1_scene_cold_bus_read(bus,(uint16_t)(ptr+i),out->table+i))
            return true;
    out->valid=true;
    return true;
}
