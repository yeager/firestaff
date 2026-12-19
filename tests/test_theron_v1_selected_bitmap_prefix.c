#include "theron_v1_selected_bitmap_prefix.h"
#include "theron_v1_selected_rect_address.h"
#include "theron_v1_scene_media_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while (0)
static void put(uint8_t *ram,unsigned offset,uint16_t v)
{ ram[offset]=(uint8_t)v; ram[offset+1]=(uint8_t)(v>>8); }
static bool run(const char *path,const char *md5,bool jp)
{
    bool ok=false;
    FILE *f=fopen(path,"rb"); uint8_t *track=NULL,*cd=NULL,*ram=NULL;
    uint8_t backup[2048]={0};
    CHECK(f && !fseek(f,0,SEEK_END)); long n=ftell(f);
    CHECK(n>0 && !fseek(f,0,SEEK_SET));
    track=malloc((size_t)n); cd=calloc(1,262144); ram=calloc(1,8192);
    CHECK(track && cd && ram && fread(track,1,(size_t)n,f)==(size_t)n);
    fclose(f); f=NULL;
    TheronV1SelectedBitmapSource source;
    CHECK(theron_v1_selected_bitmap_read(track,(size_t)n,md5,&source));
    size_t base=jp?0x81800u:0x82000u;
    for (unsigned bank=0;bank<9;bank++)
        CHECK(scene_media_copy_user(track,(size_t)n,md5,base+bank*8192u,
            cd+bank*8192u,8192));
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x75,0x70,0x6b,0};
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
    TheronV1SceneColdMappedBus bus;
    CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    cd[0x36]=jp?0x4a:0x50;
    put(ram,0x1e0,jp?0xc800:0xc80e);
    put(ram,0x1e2,jp?0x4621:0x4627); ram[0x1e4]=0x6b;
    put(ram,0x1e5,jp?0x492b:0x4931);
    put(ram,0x1e7,jp?0x4621:0x4627); ram[0x1e9]=0x6b;
    put(ram,0x1ea,jp?0xc7e9:0xc7f7);
    put(ram,0x1ec,jp?0x4577:0x457d);
    put(ram,0x1ee,jp?0x4621:0x4627); ram[0x1f0]=0x6a;
    put(ram,0x1f1,jp?0xce0b:0xce1e); put(ram,0x1f3,jp?0x4577:0x457d);
    put(ram,0x1f5,jp?0xcca9:0xccbc); put(ram,0x1f7,jp?0x4577:0x457d);
    put(ram,0x1f9,jp?0x4621:0x4627); ram[0x1fb]=0x69;
    put(ram,0x1fc,jp?0x4204:0x4207); put(ram,0x1fe,0x403f);
    ram[1]=0x34; ram[2]=0x12;
    for (unsigned i=0;i<21;i++) ram[0xa7+i]=(uint8_t)(i+0x40);
    TheronV1ColdCpu cpu={jp?0xb920:0xb9a3,8,0x13,8,0,0xdf};
    unsigned cycles=0;
    for (unsigned i=0x1e2;i<=0x1fe;i++) {
        ram[i]^=1; CHECK(!theron_v1_selected_bitmap_step(&source,&bus,&cpu,&cycles));
        ram[i]^=1;
    }
    bus.mpr[5]=0x71;
    CHECK(!theron_v1_selected_bitmap_step(&source,&bus,&cpu,&cycles)); bus.mpr[5]=0x70;
    unsigned surf=8*8192+((jp?0xb920:0xb9a3)&8191);
    cd[surf]^=1; CHECK(!theron_v1_selected_bitmap_step(&source,&bus,&cpu,&cycles)); cd[surf]^=1;
    CHECK(theron_v1_selected_bitmap_step(&source,&bus,&cpu,&cycles) && cycles==143 &&
        cpu.pc==(jp?0xb927:0xb9aa) && cpu.sp==0xdf && cpu.a==8 && cpu.x==0x13 && cpu.y==8);
    CHECK(!memcmp(ram+0xa7,ram+0xf2c,21));
    CHECK(theron_v1_selected_bitmap_step(&source,&bus,&cpu,&cycles) && cycles==7 &&
        cpu.pc==(jp?0x5981:0x5983) && cpu.sp==0xdd);
    unsigned count=0;
    while(cpu.pc!=(jp?0xb92a:0xb9ad) && count++<30)
        CHECK(theron_v1_selected_bitmap_step(&source,&bus,&cpu,&cycles) && cycles>0);
    CHECK(count<30 && cpu.sp==0xdf && ram[1]==(jp?0x00:0x0e) && ram[2]==0xc8 &&
        ram[0x1e0]==0x34 && ram[0x1e1]==0x12);
    CHECK(!theron_v1_selected_bitmap_step(&source,&bus,&cpu,&cycles));
    ram[7]=8;
    unsigned body=8u*8192u+((jp?0xb92au:0xb9adu)&8191u);
    unsigned rect=8u*8192u+((jp?0xb8c3u:0xb946u)&8191u);
    for (unsigned i=0;i<28;i++) {
        cd[body+i]^=1;
        CHECK(!theron_v1_selected_bitmap_body_step(&source,&bus,&cpu,&cycles));
        cd[body+i]^=1;
        cd[rect+i]^=1;
        CHECK(!theron_v1_selected_bitmap_body_step(&source,&bus,&cpu,&cycles));
        cd[rect+i]^=1;
    }
    count=0;
    while(cpu.pc!=(jp?0xb946:0xb9c9) && count++<60)
        CHECK(theron_v1_selected_bitmap_body_step(&source,&bus,&cpu,&cycles) && cycles>0);
    CHECK(count<60 && cpu.sp==0xdf && ram[0xba]==0 && ram[0xb9]==0x60 &&
        ram[0xb8]==0x28 && ram[0xb6]==0x40);
    CHECK(!theron_v1_selected_bitmap_body_step(&source,&bus,&cpu,&cycles));
    TheronV1SelectedRectAddressSource rect_source={0};
    CHECK(theron_v1_selected_rect_address_read(track,(size_t)n,md5,&rect_source));
    uint8_t saved_ram[8192]; memcpy(saved_ram,ram,sizeof saved_ram);
    TheronV1ColdCpu saved_cpu=cpu;
    const uint8_t xs[]={0,7,8,16,63,255},ys[]={0,8,16,24,7,255};
    for (unsigned k=0;k<sizeof xs;k++) {
        memcpy(ram,saved_ram,sizeof saved_ram); cpu=saved_cpu;
        ram[0xba]=xs[k]; ram[0xbb]=ys[k];
        unsigned addr=8u*8192u+((jp?0xb946u:0xb9c9u)&8191u);
        cd[addr]^=1; CHECK(!theron_v1_selected_rect_address_step(&rect_source,&bus,&cpu,&cycles)); cd[addr]^=1;
        ram[0x1e2]^=1; CHECK(!theron_v1_selected_rect_address_step(&rect_source,&bus,&cpu,&cycles)); ram[0x1e2]^=1;
        unsigned t=(jp?0x844u:0x84au)+ram[0xb6];
        unsigned initial=cd[t]|((unsigned)cd[t+1u]<<8);
        unsigned stride=ram[0xb2]|((unsigned)ram[0xb3]<<8);
        unsigned expected=(initial+(xs[k]>>3)*stride+(ys[k]>>3)*16u)&65535u;
        unsigned steps=0; bool saw_tii=false,saw_bsr=false;
        while(cpu.pc!=(jp?0xb9a1u:0xba24u) && steps++<2000) {
            uint16_t pc=cpu.pc;
            CHECK(theron_v1_selected_rect_address_step(&rect_source,&bus,&cpu,&cycles) && cycles);
            if(pc==(jp?0xb8f8u:0xb97bu)) { CHECK(cycles==29); saw_tii=true; }
            if(pc==(jp?0xb946u:0xb9c9u)) { CHECK(cycles==8 && cpu.sp==0xdd); saw_bsr=true; }
        }
        CHECK(steps<2000 && saw_tii && saw_bsr && cpu.sp==0xdd);
        CHECK((ram[0xaa]|((unsigned)ram[0xab]<<8))==expected);
        CHECK((ram[0xb4]|((unsigned)ram[0xb5]<<8))==expected);
        CHECK(ram[0xba]==(xs[k]&7u) && ram[0xbb]==(ys[k]&7u) &&
            ram[0xb1]==(ys[k]&7u) && ram[0xad]==ram[0xb9]);
        CHECK(ram[0x1de]==(jp?0x5a:0xdd) && ram[0x1df]==0xb9);
    }
    /* Zero width and height take distinct branches before the rectangle call. */
    unsigned data=3u*8192u+0x800u+(jp ? 0u : 0x0eu);
    uint8_t saved[3]; memcpy(saved,cd+data+3,3);
    for (unsigned zero=0;zero<2;zero++) {
        memcpy(ram,saved_ram,sizeof saved_ram);
        cpu=saved_cpu;
        cd[data+3]=0x40; cd[data+4]=zero ? 0x20 : 0;
        cd[data+5]=0;
        cpu.pc=jp?0xb92a:0xb9ad; cpu.sp=0xdf; cpu.p=0;
        uint16_t base=cpu.pc;
        unsigned branch=zero?20u:13u;
        uint16_t target=(uint16_t)(base+branch+2u+(int8_t)source.body[branch+1u]);
        count=0;
        while(cpu.pc!=target && count++<30)
            CHECK(theron_v1_selected_bitmap_body_step(&source,&bus,&cpu,&cycles) && cycles);
        CHECK(count<30 && cpu.sp==0xdf && (cpu.p&2u));
    }
    memcpy(cd+data+3,saved,3);
    ok=true;
done:
    if(f) fclose(f);
    free(track); free(cd); free(ram); return ok;
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp || !us) return 77;
    return run(jp,THERON_TRACK02_MD5_JP_BIN,true) &&
        run(us,THERON_TRACK02_MD5_US_BIN,false) ? 0 : 1;
}
