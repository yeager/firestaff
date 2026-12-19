#include "../src/theron/theron_v1_host_inventory_target.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifdef NDEBUG
#error This test requires assertions
#endif

/* Test-only mapped bus carrying the authenticated source windows. The
 * register/RAM setup exercises projection guards, not gameplay execution.
 */
static void check_view(bool jp,const uint8_t tables[2][128])
{
    static uint8_t main_ram[8192], cd_ram[THERON_COLD_BUS_CD_BYTES], backup[2048];
    memset(main_ram,0,sizeof main_ram); memset(cd_ram,0,sizeof cd_ram);
    TheronV1SceneColdBusStorage storage={
        .main_ram=main_ram,.main_size=sizeof main_ram,
        .cd_ram=cd_ram,.cd_size=sizeof cd_ram,
        .backup_ram=backup,.backup_size=sizeof backup
    };
    const uint8_t mpr[8]={0xff,0xf8,0x80,0x6b,0,0,0,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    main_ram[0x90d]=0x0f; main_ram[0x90e]=2; main_ram[0xdb]=1;
    main_ram[0xe3a+(jp?0:1)]=0x48;
    main_ram[0xe7a+(jp?0:1)]=jp?0x59:0x51;
    unsigned base=3u*8192u, lut=(jp?0x77ceu:0x77dcu)&8191u;
    unsigned ptr=jp?0x7918u:0x7926u;
    cd_ram[base+lut+2u*0x0fu]=(uint8_t)ptr;
    cd_ram[base+lut+2u*0x0fu+1u]=(uint8_t)(ptr>>8);
    memcpy(cd_ram+base+(ptr&8191u),tables[0],20);
    TheronV1HostInventoryView view;
    assert(theron_v1_host_inventory_read(&bus,jp,&view) && view.valid);
    assert(view.mode==0x0f && view.aux==2 && view.x==0x48 &&
        view.y==(jp?0x59:0x51) && !memcmp(view.table,tables[0],20));
    main_ram[0x922]=1;
    assert(theron_v1_host_inventory_read(&bus,jp,&view) && !view.valid);
    main_ram[0x922]=0;
    main_ram[0xeba+(jp?0:1)]=2;
    assert(theron_v1_host_inventory_read(&bus,jp,&view) && !view.valid);
    main_ram[0xeba+(jp?0:1)]=1;
    assert(theron_v1_host_inventory_read(&bus,jp,&view) && !view.valid);
    main_ram[0xeba+(jp?0:1)]=0;
    cd_ram[base+lut+2u*0x0fu]^=1;
    assert(theron_v1_host_inventory_read(&bus,jp,&view) && !view.valid);
    cd_ram[base+lut+2u*0x0fu]^=1;
    main_ram[0xdb]=0;
    assert(theron_v1_host_inventory_read(&bus,jp,&view) && !view.valid);
    main_ram[0xdb]=1; bus.mpr[3]=0x6a;
    assert(theron_v1_host_inventory_read(&bus,jp,&view) && !view.valid);
    bus.mpr[3]=0x6b; main_ram[0xeba+(jp?0:1)]=0;
    main_ram[0x90d]=0;
    assert(!theron_v1_host_inventory_read(&bus,jp,&view) && !view.valid);
    assert(!theron_v1_host_inventory_read(NULL,jp,&view));
}

int main(int argc, char **argv)
{
    /* Input is supplied by the hash-checked original image test. JP targets
     * were observed in a state-loaded PCE Fast replay. US is source-derived.
     */
    if (argc!=2 || (strcmp(argv[1],"jp") && strcmp(argv[1],"us"))) return 2;
    bool jp=!strcmp(argv[1],"jp");
    uint8_t y0=jp?0x59:0x51, y1=jp?0x6d:0x65, y2=jp?0x66:0x5e;
    uint8_t tables[2][128];
    if (fread(tables,1,sizeof tables,stdin)!=sizeof tables || fgetc(stdin)!=EOF)
        return 2;
    const TheronV1InventoryTarget observed[][3]={
        {{0x29,0x48,y0},{0x32,0x5a,y0},{0x33,0x6a,y0}},
        {{0x1c,0x0c,y1},{0x1f,0x28,y2},{0,0,0}}
    };
    check_view(jp,tables);
    assert(theron_v1_host_inventory_latch_valid(0,false,0));
    assert(theron_v1_host_inventory_latch_valid(0x0f,true,0x0f));
    assert(theron_v1_host_inventory_latch_valid(0x10,true,0x10));
    assert(!theron_v1_host_inventory_latch_valid(0x0f,true,0x10));
    assert(!theron_v1_host_inventory_latch_valid(0x10,false,0));
    assert(theron_v1_host_inventory_latch_valid(THERON_INVENTORY_LATCH_OTHER,false,0));
    assert(!theron_v1_host_inventory_latch_valid(THERON_INVENTORY_LATCH_OTHER,true,0x0f));
    assert(!theron_v1_host_inventory_latch_valid(THERON_INVENTORY_LATCH_OTHER,true,0x10));
    for (unsigned i=0;i<3;i++) {
        TheronV1InventoryTarget r;
        assert(theron_v1_host_inventory_target(0x0f,(uint8_t)(i+2),
            tables[0],128,&r));
        assert(!memcmp(&r,&observed[0][i],sizeof r));
    }
    for (unsigned i=0;i<2;i++) {
        TheronV1InventoryTarget r;
        assert(theron_v1_host_inventory_target(0x10,(uint8_t)i,tables[1],128,&r));
        assert(!memcmp(&r,&observed[1][i],sizeof r));
    }
    assert(theron_v1_host_inventory_steer(0x0f,2,tables[0],128,
        0x48,y0,0x6a,y0,false)==THERON_INVENTORY_RIGHT);
    assert(theron_v1_host_inventory_steer(0x0f,3,tables[0],128,
        0x5a,y0,0x48,y0,false)==THERON_INVENTORY_LEFT);
    assert(theron_v1_host_inventory_steer(0x0f,4,tables[0],128,
        0x6a,y0,0x6a,y0,false)==THERON_INVENTORY_ARRIVED);
    assert(theron_v1_host_inventory_steer(0x10,0,tables[1],128,
        0x0c,y1,0x28,y2,false)==THERON_INVENTORY_RIGHT);
    assert(theron_v1_host_inventory_steer(0x10,1,tables[1],128,
        0x28,y2,0x0c,y1,false)==THERON_INVENTORY_LEFT);
    assert(theron_v1_host_inventory_steer(0x10,1,tables[1],128,
        0x28,y2,0x0c,y1,true)==THERON_INVENTORY_WAIT);
    assert(theron_v1_host_inventory_steer(0x10,1,tables[1],128,
        0x0c,y1,0x0c,y1,false)==THERON_INVENTORY_WAIT);
    assert(theron_v1_host_inventory_steer(0x10,1,tables[1],128,
        0x28,y2,0,0,false)==THERON_INVENTORY_UNSUPPORTED);
    /* Every point of the source SAT marker is addressable, including the
     * far edges. Test both rows and both movement directions.
     */
    for (unsigned mode=0;mode<2;mode++) {
        unsigned first=mode?0u:2u, last=mode?1u:4u;
        uint8_t m=mode?0x10u:0x0fu;
        for (unsigned i=first;i<=last;i++) {
            TheronV1InventoryTarget t;
            assert(theron_v1_host_inventory_target(m,(uint8_t)i,tables[mode],128,&t));
            for (int dy=0;dy<16;dy++) for (int dx=0;dx<16;dx++) {
                int x=t.sprite_x+dx,y=t.sprite_y+dy;
                assert(theron_v1_host_inventory_steer(m,(uint8_t)i,tables[mode],128,
                    t.sprite_x,t.sprite_y,x,y,false)==THERON_INVENTORY_ARRIVED);
            }
            assert(theron_v1_host_inventory_steer(m,(uint8_t)i,tables[mode],128,
                t.sprite_x,t.sprite_y,t.sprite_x,t.sprite_y+16,false)==THERON_INVENTORY_UNSUPPORTED);
            if (i<last) {
                TheronV1InventoryTarget next;
                assert(theron_v1_host_inventory_target(m,(uint8_t)(i+1),tables[mode],128,&next));
                assert(theron_v1_host_inventory_steer(m,(uint8_t)i,tables[mode],128,
                    t.sprite_x,t.sprite_y,next.sprite_x+8,next.sprite_y+8,false)==THERON_INVENTORY_RIGHT);
                assert(theron_v1_host_inventory_steer(m,(uint8_t)(i+1),tables[mode],128,
                    next.sprite_x,next.sprite_y,t.sprite_x+8,t.sprite_y+8,false)==THERON_INVENTORY_LEFT);
            }
        }
    }
    /* Reject ambiguous source-marker overlaps rather than choosing by order. */
    uint8_t saved=tables[0][15];
    tables[0][15]=tables[0][12];
    assert(theron_v1_host_inventory_steer(0x0f,2,tables[0],128,
        0x48,y0,0x48,y0,false)==THERON_INVENTORY_UNSUPPORTED);
    tables[0][15]=saved;
    TheronV1InventorySample sample=theron_v1_host_inventory_sample(
        THERON_INVENTORY_RIGHT,0,1,1,true);
    assert(sample.pad==0x20 && !sample.consumed && !sample.block);
    sample=theron_v1_host_inventory_sample(THERON_INVENTORY_WAIT,0,1,1,true);
    assert(!sample.pad && !sample.consumed && !sample.block);
    sample=theron_v1_host_inventory_sample(THERON_INVENTORY_ARRIVED,0,0,1,false);
    assert(sample.pad==1 && !sample.consumed);
    sample=theron_v1_host_inventory_sample(THERON_INVENTORY_ARRIVED,0,0,1,true);
    assert(sample.pad==1 && sample.consumed==1);
    sample=theron_v1_host_inventory_sample(THERON_INVENTORY_ARRIVED,0,2,0,true);
    assert(sample.pad==2 && !sample.consumed);
    sample=theron_v1_host_inventory_sample(THERON_INVENTORY_ARRIVED,0x80,1,1,true);
    assert(sample.pad==0x80 && !sample.consumed && sample.block);
    sample=theron_v1_host_inventory_sample(THERON_INVENTORY_UNSUPPORTED,0,1,1,true);
    assert(!sample.pad && !sample.consumed && sample.block);
    TheronV1InventoryTarget r={0x77,0x77,0x77};
    assert(!theron_v1_host_inventory_target(0x0f,1,tables[0],128,&r));
    assert(!theron_v1_host_inventory_target(0x10,2,tables[1],128,&r));
    assert(!theron_v1_host_inventory_target(0x0f,4,tables[0],19,&r));
    tables[0][8]=0xff;
    assert(!theron_v1_host_inventory_target(0x0f,2,tables[0],128,&r));
    tables[1][7]|=0x80;
    assert(!theron_v1_host_inventory_target(0x10,0,tables[1],128,&r));
    assert(r.command==0x77 && r.sprite_x==0x77 && r.sprite_y==0x77);
    puts("PASS: authenticated inventory targets");
    return 0;
}
