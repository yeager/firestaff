#include "theron_v1_startup_cf91.h"
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define C(x) do { if (!(x)) { fprintf(stderr,"line %d %s pc=%04x sp=%02x\n",__LINE__,#x,cpu.pc,cpu.sp); goto done; } } while (0)
static void word(uint8_t *ram,unsigned offset,uint16_t v)
{ ram[offset]=(uint8_t)v; ram[offset+1]=(uint8_t)(v>>8); }
static bool run(const char *path,const char *md5,bool jp)
{
    bool ok=false; FILE *f=fopen(path,"rb"); uint8_t *track=NULL,*ram=NULL,*cd=NULL;
    uint8_t backup[2048]={0}; TheronV1ColdCpu cpu={0};
    C(f && !fseek(f,0,SEEK_END)); long size=ftell(f);
    C(size>0 && !fseek(f,0,SEEK_SET)); track=malloc((size_t)size);
    ram=calloc(1,8192); cd=calloc(1,262144);
    C(track && ram && cd && fread(track,1,(size_t)size,f)==(size_t)size);
    fclose(f); f=NULL;
    C(theron_v1_track02_raw_bytes_match_md5(track,(size_t)size,md5));
    size_t base=jp?0x81800u:0x82000u;
    for (unsigned i=0;i<8u*8192u;i++) {
        size_t off=base+i, physical=off/2048u*2352u+16u+off%2048u;
        C(physical<(size_t)size); cd[i]=track[physical];
    }
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6e,0};
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
    TheronV1SceneColdMappedBus bus;
    C(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* Only the ABI frame and input registers are constructed. All executable
     * bytes come from the authenticated regional Track 02. */
    ram[0x36]=jp?0x4a:0x50;
    word(ram,0x1ee,jp?0x4621:0x4627); ram[0x1f0]=0x6a;
    word(ram,0x1f1,jp?0xd83d:0xd850); word(ram,0x1f3,jp?0x4577:0x457d);
    word(ram,0x1f5,jp?0xcc94:0xcca7); word(ram,0x1f7,jp?0x4577:0x457d);
    word(ram,0x1f9,jp?0x4621:0x4627); ram[0x1fb]=0x69;
    word(ram,0x1fc,jp?0x4204:0x4207); word(ram,0x1fe,0x403f);
    ram[0x8a]=0x34; ram[0x8b]=0x12; ram[0x37]=0x2c;
    cpu=(TheronV1ColdCpu){0xcf91,0x55,0x66,0x77,0,0xed};
    unsigned cycles=0;
    cd[6u*8192u+0xf94u]^=1;
    C(!theron_v1_startup_cf91_step(&bus,&cpu,jp,&cycles));
    cd[6u*8192u+0xf94u]^=1; ram[0x1f0]^=1;
    C(!theron_v1_startup_cf91_step(&bus,&cpu,jp,&cycles)); ram[0x1f0]^=1;
    unsigned steps=0;
    while (cpu.pc!=0xcfa6u && steps++<100u) {
        C(theron_v1_startup_cf91_step(&bus,&cpu,jp,&cycles) && cycles);
        if (cpu.pc==0xcf95u) C(cpu.sp==0xebu && cpu.a==0x55 && cpu.x==0x66 && cpu.y==0x77);
    }
    C(cpu.pc==0xcfa6 && cpu.sp==0xeb && cpu.a==0x0b && cpu.x==0x66 && cpu.y==0x77);
    C(ram[0xb9]==0x34 && ram[0xb8]==0x12 && ram[0xb6]==0);
    C(ram[0xba]==0x55 && ram[0xbb]==0x66);
    /* Exercise the classifier with authentic instructions and controlled
     * type/parameter values. No callee is simulated. */
    const uint8_t types[]={0,4,5,5,6,6,7};
    const uint8_t params[]={0,0,0,12,12,13,0};
    for (unsigned i=0;i<sizeof types;i++) {
        cpu=(TheronV1ColdCpu){0xcfa6,types[i],0x66,0x77,0,0xeb};
        ram[0xba]=params[i];
        unsigned count=0,total=0;
        while (cpu.pc!=0xcfba && cpu.pc!=0xcfc8 && count++<20u) {
            C(theron_v1_startup_cf91_classify_step(&bus,&cpu,jp,&cycles) && cycles);
            total+=cycles;
        }
        bool in_range=(types[i]==5 || types[i]==6) && params[i]<13;
        C(cpu.pc==(in_range?0xcfba:0xcfc8));
        C(cpu.sp==0xeb && cpu.x==0x66 && cpu.y==0x77 && ram[0xb7]==types[i]);
        C(total==(types[i]!=5 && types[i]!=6 ? 14u :
            (types[i]==5 ? 22u : 24u)+(in_range?0u:2u)));
    }
    cpu=(TheronV1ColdCpu){0xcfa6,5,0,0,0,0xeb};
    cd[6u*8192u+0xfa6u]^=1;
    C(!theron_v1_startup_cf91_classify_step(&bus,&cpu,jp,&cycles));
    cd[6u*8192u+0xfa6u]^=1;
    ram[0x1ec]^=1;
    C(!theron_v1_startup_cf91_classify_step(&bus,&cpu,jp,&cycles));
    ram[0x1ec]^=1;
    cpu=(TheronV1ColdCpu){0xcfba,0x55,0x66,0x77,0,0xeb};
    unsigned builder=jp?0x5142u:0x5147u, type=jp?0x510cu:0x5111u;
    unsigned count2=0;
    while (cpu.pc!=builder+6u && count2++<20u)
        C(theron_v1_startup_cf91_lookup_step(&bus,&cpu,jp,&cycles) && cycles);
    C(cpu.pc==builder+6u && cpu.sp==0xe9 && cpu.x==0x0b && cpu.a==12);
    C(ram[0x1ea]==0xbc && ram[0x1eb]==0xcf);
    C(!theron_v1_startup_cf91_lookup_step(&bus,&cpu,jp,&cycles));
    /* The selected builder maps MPR3 using the live bank shadow at $2000.
     * The mapper's PHP/PHA temporaries must not consume either return. */
    ram[0]=0x68;
    unsigned mapper=jp?0x4e7u:0x4edu;
    cd[mapper]^=1;
    C(!theron_v1_startup_cf91_builder_map_step(&bus,&cpu,jp,&cycles));
    cd[mapper]^=1; ram[0x1ea]^=1;
    C(!theron_v1_startup_cf91_builder_map_step(&bus,&cpu,jp,&cycles));
    ram[0x1ea]^=1;
    const unsigned mapoff[]={0,1,2,3,5,7,8,9};
    const unsigned mapcycles[]={3,3,2,4,5,4,4,7};
    C(theron_v1_startup_cf91_builder_map_step(&bus,&cpu,jp,&cycles) && cycles==7);
    C(cpu.pc==(jp?0x44e7u:0x44edu) && cpu.sp==0xe7);
    for (unsigned j=0;j<sizeof mapoff/sizeof mapoff[0];j++) {
        C(cpu.pc==(jp?0x44e7u:0x44edu)+mapoff[j]);
        C(theron_v1_startup_cf91_builder_map_step(&bus,&cpu,jp,&cycles) && cycles==mapcycles[j]);
    }
    C(cpu.pc==builder+9u && cpu.sp==0xe9 && cpu.a==12 && cpu.x==11 && bus.mpr[3]==0x74);
    C(ram[0x1ea]==0xbc && ram[0x1eb]==0xcf);
    /* The selected builder saves X across the source product. The
     * continuation reads the actual mapped table, not a copied fixture. */
    ram[0x16]=ram[0x17]=0; ram[0x36]=0x42; ram[0x37]=3;
    unsigned project=builder+9u;
    cd[project&8191u]^=1;
    C(!theron_v1_startup_cf91_project_step(&bus,&cpu,jp,&cycles));
    cd[project&8191u]^=1;
    ram[0x1ea]^=1;
    C(!theron_v1_startup_cf91_project_step(&bus,&cpu,jp,&cycles));
    ram[0x1ea]^=1;
    unsigned steps3=0;
    while(cpu.pc!=(jp?0x59b9u:0x59bbu) && steps3++<20u)
        C(theron_v1_startup_cf91_project_step(&bus,&cpu,jp,&cycles) && cycles);
    C(cpu.pc==(jp?0x59b9u:0x59bbu) && cpu.sp==0xe6u);
    C(ram[0x1e9]==0x0b && ram[0x14]==0x42 && ram[0x15]==3 && ram[0x17]==0);
    /* Execute the real multiply owner with the selected scene frame. */
    uint32_t lhs=ram[0x16]|((uint32_t)ram[0x17]<<8);
    uint32_t rhs=ram[0x14]|((uint32_t)ram[0x15]<<8);
    ram[0x1f0]^=1;
    C(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
    ram[0x1f0]^=1;
    unsigned product_steps=0;
    while(cpu.pc!=project+21u && product_steps++<10000u)
        C(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP && cycles);
    C(cpu.pc==project+21u && cpu.sp==0xe8u);
    uint32_t result=ram[0x1a]|((uint32_t)ram[0x1b]<<8)|
        ((uint32_t)ram[0x1c]<<16)|((uint32_t)ram[0x1d]<<24);
    C(result==lhs*rhs);
    steps3=0;
    while(cpu.pc!=project+42u && steps3++<20u)
        C(theron_v1_startup_cf91_project_step(&bus,&cpu,jp,&cycles) && cycles);
    C(cpu.pc==project+42u && cpu.sp==0xe9 && cpu.x==0x0b);
    uint8_t low,high,bank;
    C(theron_v1_scene_cold_bus_read(&bus,(uint16_t)((jp?0x69f3u:0x69c7u)+11u),&low));
    C(theron_v1_scene_cold_bus_read(&bus,(uint16_t)((jp?0x6a03u:0x69d7u)+11u),&high));
    C(theron_v1_scene_cold_bus_read(&bus,(uint16_t)((jp?0x6a13u:0x69e7u)+11u),&bank));
    unsigned sum=low+ram[0x1a];
    C(ram[0x3a]==(uint8_t)sum && ram[0x3b]==(uint8_t)(high+ram[0x1b]+(sum>>8)) && ram[0x3c]==bank);
    C(theron_v1_startup_cf91_project_step(&bus,&cpu,jp,&cycles) && cycles==7);
    C(cpu.pc==(jp?0x44e7u:0x44edu) && cpu.sp==0xe7u);
    for (unsigned j=0;j<sizeof mapoff/sizeof mapoff[0];j++)
        C(theron_v1_startup_cf91_builder_map_step(&bus,&cpu,jp,&cycles) && cycles==mapcycles[j]);
    C(cpu.pc==project+45u && cpu.sp==0xe9u);
    C(theron_v1_startup_cf91_project_step(&bus,&cpu,jp,&cycles) && cycles==7);
    C(cpu.pc==0xcfbdu && cpu.sp==0xebu);
    C(theron_v1_startup_cf91_lookup_step(&bus,&cpu,jp,&cycles) && cycles==7);
    C(cpu.pc==(jp?0x52c3u:0x52c8u) && cpu.sp==0xe9u);
    cd[(jp?0x12c3u:0x12c8u)]^=1;
    C(!theron_v1_startup_cf91_secondary_step(&bus,&cpu,jp,&cycles));
    cd[(jp?0x12c3u:0x12c8u)]^=1;
    steps3=0;
    while(cpu.pc!=builder && steps3++<10u)
        C(theron_v1_startup_cf91_secondary_step(&bus,&cpu,jp,&cycles) && cycles);
    C(cpu.pc==builder && cpu.sp==0xe3u);
    C(ram[0x1e4]==(uint8_t)((jp?0x51c5u:0x51cau)+4u) && ram[0x1e5]==0x51);
    /* Execute the recursive builder with the source reader's saved A/X.
     * Corrupt both the inner return and outer far frame independently. */
    ram[0x1e4]^=1;
    C(!theron_v1_startup_cf91_lookup_step(&bus,&cpu,jp,&cycles));
    ram[0x1e4]^=1; ram[0x1f0]^=1;
    C(!theron_v1_startup_cf91_lookup_step(&bus,&cpu,jp,&cycles));
    ram[0x1f0]^=1;
    steps3=0;
    while(cpu.pc!=builder+6u && steps3++<20u)
        C(theron_v1_startup_cf91_lookup_step(&bus,&cpu,jp,&cycles) && cycles);
    C(cpu.pc==builder+6u && cpu.sp==0xe3u);
    for (unsigned j=0;j<sizeof mapoff/sizeof mapoff[0]+1u;j++)
        C(theron_v1_startup_cf91_builder_map_step(&bus,&cpu,jp,&cycles) && cycles);
    C(cpu.pc==builder+9u && cpu.sp==0xe3u);
    steps3=0;
    while(cpu.pc!=(jp?0x59b9u:0x59bbu) && steps3++<20u)
        C(theron_v1_startup_cf91_project_step(&bus,&cpu,jp,&cycles) && cycles);
    C(cpu.sp==0xe0u);
    product_steps=0;
    while(cpu.pc!=project+21u && product_steps++<10000u)
        C(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP && cycles);
    C(cpu.pc==project+21u && cpu.sp==0xe2u);
    steps3=0;
    while(cpu.pc!=project+42u && steps3++<20u)
        C(theron_v1_startup_cf91_project_step(&bus,&cpu,jp,&cycles) && cycles);
    C(cpu.pc==project+42u && cpu.sp==0xe3u);
    for (unsigned j=0;j<sizeof mapoff/sizeof mapoff[0]+1u;j++)
        C(theron_v1_startup_cf91_builder_map_step(&bus,&cpu,jp,&cycles) && cycles);
    C(cpu.pc==project+45u && cpu.sp==0xe3u);
    C(theron_v1_startup_cf91_project_step(&bus,&cpu,jp,&cycles) && cycles==7);
    C(cpu.pc==(jp?0x51cau:0x51cfu) && cpu.sp==0xe5u);
    /* Execute the reader's data fetch and wrapper return. */
    ram[0x3a]=0x30; ram[0x3b]=0x20; ram[0x33]=1;
    steps3=0;
    while(cpu.pc!=0xcfc0u && steps3++<10u)
        C(theron_v1_startup_cf91_secondary_step(&bus,&cpu,jp,&cycles) && cycles);
    C(cpu.pc==0xcfc0u && cpu.sp==0xebu && cpu.a==1);
    C(theron_v1_startup_cf91_secondary_step(&bus,&cpu,jp,&cycles) && cpu.pc==0xcfc2u);
    C(cpu.sp==0xeb);
    cd[6u*8192u+0xfc2u]^=1;
    C(!theron_v1_startup_cf91_secondary_step(&bus,&cpu,jp,&cycles));
    cd[6u*8192u+0xfc2u]^=1;
    C(theron_v1_startup_cf91_secondary_step(&bus,&cpu,jp,&cycles) && cycles==2 && cpu.a==0 && cpu.pc==0xcfc4);
    C(theron_v1_startup_cf91_secondary_step(&bus,&cpu,jp,&cycles) && cycles==2 && cpu.x==0xfd && cpu.pc==0xcfc6);
    C(theron_v1_startup_cf91_secondary_step(&bus,&cpu,jp,&cycles) && cycles==4 && cpu.pc==0xcfe6 && cpu.sp==0xeb);
    bus.mpr[3]=0x69; ram[0]=0;
    cpu=(TheronV1ColdCpu){0xcfbd,0x55,0x66,0x77,0,0xeb};
    C(theron_v1_startup_cf91_lookup_step(&bus,&cpu,jp,&cycles) && cycles==7);
    C(cpu.pc==(jp?0x52c3u:0x52c8u) && cpu.sp==0xe9);
    C(ram[0x1ea]==0xbf && ram[0x1eb]==0xcf);
    C(theron_v1_startup_cf91_lookup_step(&bus,&cpu,jp,&cycles) && cycles==2);
    C(cpu.pc==(jp?0x52c5u:0x52cau) && cpu.a==3);
    C(!theron_v1_startup_cf91_lookup_step(&bus,&cpu,jp,&cycles));
    cpu=(TheronV1ColdCpu){0xcfba,0,0,0,0,0xeb};
    cd[(jp?0x1142u:0x1147u)]^=1;
    C(!theron_v1_startup_cf91_lookup_step(&bus,&cpu,jp,&cycles));
    cd[(jp?0x1142u:0x1147u)]^=1;
    (void)type;
    /* Fallback selection uses real source/table bytes with controlled RAM.
     * The external $D047 callee is not emulated here. */
    const uint8_t fallback[][4]={
        {0,0x3c,0,10},{1,0xfa,1,5},{2,0xfa,3,10},
        {2,0x3d,2,10},{3,0xfa,6,12},{4,0xfa,1,10},
        {1,0xfb,8,4},{1,0x1a,8,16},{1,0x99,8,0}
    };
    for (unsigned i=0;i<sizeof fallback/sizeof fallback[0];i++) {
        ram[0xba]=fallback[i][0]; ram[0xb9]=fallback[i][1];
        cpu=(TheronV1ColdCpu){0xcfc8,0x55,0x66,0x77,0,0xeb};
        unsigned steps3=0;
        while (cpu.pc!=0xd060 && cpu.pc!=0xd064 && cpu.pc!=0xd047 && steps3++<150u)
            C(theron_v1_startup_cf91_fallback_step(&bus,&cpu,jp,&cycles) && cycles);
        C(cpu.pc==0xd060 && cpu.a==fallback[i][2] && cpu.x==fallback[i][3]);
        C(cpu.sp==0xeb && cpu.y==0x77);
    }
    ram[0xba]=10; ram[0xb9]=0x99;
    cpu=(TheronV1ColdCpu){0xcfc8,0x55,0x66,0x77,0,0xeb};
    unsigned steps4=0;
    while (cpu.pc!=0xd047 && steps4++<30u)
        C(theron_v1_startup_cf91_fallback_step(&bus,&cpu,jp,&cycles) && cycles);
    C(cpu.pc==0xd047 && !theron_v1_startup_cf91_fallback_step(&bus,&cpu,jp,&cycles));
    /* Explicit post-call state checks both branch outcomes. */
    cpu.pc=0xd04a; cpu.p=0;
    C(theron_v1_startup_cf91_fallback_step(&bus,&cpu,jp,&cycles) && cpu.pc==0xd04c);
    cpu.pc=0xd04a; cpu.p=2;
    C(theron_v1_startup_cf91_fallback_step(&bus,&cpu,jp,&cycles) && cpu.pc==0xd052);
    cpu.pc=0xcfc8; cpu.p=0;
    cd[6u*8192u+0x10d3u]^=1;
    C(!theron_v1_startup_cf91_fallback_step(&bus,&cpu,jp,&cycles));
    cd[6u*8192u+0x10d3u]^=1;
    cd[6u*8192u+0x1048u]^=1;
    C(!theron_v1_startup_cf91_fallback_step(&bus,&cpu,jp,&cycles));
    cd[6u*8192u+0x1048u]^=1;
    const uint8_t values[]={0,0xf9,0xfa,0xfb,0xfc,0xff};
    for (unsigned i=0;i<sizeof values;i++) {
        cpu=(TheronV1ColdCpu){0xd047,values[i],0x66,0x77,0,0xeb};
        unsigned steps5=0,total=0;
        while (cpu.pc!=0xd04a && steps5++<20u) {
            C(theron_v1_startup_cf91_range_step(&bus,&cpu,jp,&cycles) && cycles);
            total+=cycles;
        }
        C(cpu.pc==0xd04a && cpu.sp==0xeb && cpu.x==0x66 && cpu.y==0xfc);
        C(cpu.a==(values[i]==0xfa || values[i]==0xfb));
        C(ram[0x8a]==0xfa && ram[0x8b]==0xfc);
        C(total==(values[i]<0xfa ? 46u : values[i]<0xfc ? 50u : 52u));
    }
    cpu=(TheronV1ColdCpu){0xd047,0xfa,0,0,0,0xeb};
    cd[6u*8192u+0x1048u]^=1;
    C(!theron_v1_startup_cf91_range_step(&bus,&cpu,jp,&cycles));
    cd[6u*8192u+0x1048u]^=1;
    cd[(jp?0x18fbu:0x18fdu)]^=1;
    C(!theron_v1_startup_cf91_range_step(&bus,&cpu,jp,&cycles));
    cd[(jp?0x18fbu:0x18fdu)]^=1;
    /* Post-classifier: controlled RAM, authentic code and return frame. */
    cpu=(TheronV1ColdCpu){0xd060,8,1,0x55,0,0xeb};
    unsigned k=0;
    while (cpu.pc!=0xd0a4 && k++<40u)
        C(theron_v1_startup_cf91_post_step(&bus,&cpu,jp,&cycles) && cycles);
    C(cpu.pc==0xd0a4 && cpu.a==10 && ram[0xb7]==8 && ram[0xb6]==1);
    C(!theron_v1_startup_cf91_post_step(&bus,&cpu,jp,&cycles));
    C(theron_v1_startup_cf91_post_step(&bus,&cpu,jp,&cycles)==false);
    cpu=(TheronV1ColdCpu){0xd064,0,0,0,0,0xeb}; ram[0xb6]=0;
    C(theron_v1_startup_cf91_post_step(&bus,&cpu,jp,&cycles) && cpu.pc==0xd066);
    C(theron_v1_startup_cf91_post_step(&bus,&cpu,jp,&cycles) && cpu.pc==0xd0a7);
    C(theron_v1_startup_cf91_post_step(&bus,&cpu,jp,&cycles) && cpu.sp==0xed);
    C(cpu.pc==(jp?0x4578u:0x457eu));
    word(ram,0x1ec,jp?0x4577:0x457d);
    for (unsigned negative=0;negative<2;negative++) {
        unsigned low=jp?0x99fu:0x9a0u, high=jp?0x9a3u:0x9a4u;
        ram[0xbb]=2; ram[0xb8]=negative?0x80:0;
        ram[low+2]=negative?1:0xff; ram[high+2]=0x20;
        cpu=(TheronV1ColdCpu){0xd060,8,3,0,0,0xeb};
        k=0;
        while (cpu.pc!=0xd0a4 && k++<40u)
            C(theron_v1_startup_cf91_post_step(&bus,&cpu,jp,&cycles) && cycles);
        C(cpu.pc==0xd0a4 && ram[low+2]==(negative?0xfe:2));
        C(ram[high+2]==(negative?0x1f:0x21));
        C(ram[0xb6]==(negative?0xfd:3));
    }
    ram[0xbb]=2; ram[0xb6]=2;
    unsigned row=jp?0x9d7u:0x9d8u;
    ram[row]=1; ram[row+28]=3; ram[row+56]=5;
    cpu=(TheronV1ColdCpu){0xd09a,0,2,0,0,0xeb}; k=0;
    while (cpu.pc!=0xd0a4 && k++<60u)
        C(theron_v1_startup_cf91_post_step(&bus,&cpu,jp,&cycles) && cycles);
    C(cpu.pc==0xd0a4 && cpu.sp==0xeb && cpu.y==84);
    C(ram[row]==3 && ram[row+28]==5 && ram[row+56]==7);
    cpu=(TheronV1ColdCpu){0xd060,0,0,0,0,0xeb};
    cd[6u*8192u+0x1060u]^=1;
    C(!theron_v1_startup_cf91_post_step(&bus,&cpu,jp,&cycles));
    cd[6u*8192u+0x1060u]^=1;
    ok=true;
done:
    if(f) fclose(f);
    free(track); free(ram); free(cd); return ok;
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp || !us) return 77;
    if (!run(jp,THERON_TRACK02_MD5_JP_BIN,true) || !run(us,THERON_TRACK02_MD5_US_BIN,false)) return 1;
    puts("PASS authentic JP/US $6E:$CF91 inline helper and type prefix"); return 0;
}
