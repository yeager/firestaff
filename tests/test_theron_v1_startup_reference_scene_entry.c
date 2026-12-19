#include "theron_v1_startup_reference_scene_entry.h"
#include "theron_v1_startup_cf3a.h"
#include "theron_v1_native_startup_index.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if(!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while(0)
static void word(uint8_t *ram,unsigned at,uint16_t v)
{ ram[at]=(uint8_t)v; ram[at+1u]=(uint8_t)(v>>8); }
static uint8_t nz(uint8_t p,uint8_t v)
{ return (uint8_t)((p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static uint8_t cmp(uint8_t p,uint8_t a,uint8_t v)
{ return nz((uint8_t)((p&~1u)|(a>=v)),(uint8_t)(a-v)); }

static bool run(const char *path,const char *md5,bool jp)
{
 bool ok=false;
 FILE *f=fopen(path,"rb"); uint8_t *raw=NULL,*ram=NULL,*cd=NULL;
 uint8_t backup[2048]={0};
 CHECK(f && !fseek(f,0,SEEK_END)); long len=ftell(f);
 CHECK(len>0 && !fseek(f,0,SEEK_SET)); raw=malloc((size_t)len);
 ram=calloc(1,8192); cd=calloc(1,262144);
 CHECK(raw && ram && cd && fread(raw,1,(size_t)len,f)==(size_t)len);
 fclose(f); f=NULL;
 CHECK(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
 size_t source=(jp?0x81800u:0x82000u)+2u*8192u;
 for(unsigned i=0;i<8192;i++) {
  size_t u=source+i, p=(u/2048u)*2352u+16u+u%2048u;
  CHECK(p<(size_t)len); cd[2u*8192u+i]=raw[p];
 }
 for(unsigned i=0;i<8192;i++) {
  size_t u=(jp?0x81800u:0x82000u)+i, p=(u/2048u)*2352u+16u+u%2048u;
  CHECK(p<(size_t)len); cd[i]=raw[p];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x69,0x6a,0x6a,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 word(ram,0x1f3,jp?0x4577:0x457d); word(ram,0x1f5,jp?0xcc94:0xcca7);
 word(ram,0x1f7,jp?0x4577:0x457d); word(ram,0x1f9,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; word(ram,0x1fc,jp?0x4204:0x4207); word(ram,0x1fe,0x403f);
 /* The draw's RTS resumes at $D8D2/$D8E5 with the far frame. */
 for(unsigned mode=0;mode<2;mode++) {
  unsigned n=0,steps=0;
  TheronV1ColdCpu tail={(uint16_t)(jp?0xd8d2:0xd8e5),0,0,0,0,0xf2};
  ram[0xb8]=(uint8_t)mode; ram[0xba]=2; ram[0x926]=0xff;
  while(tail.pc!=(jp?0x4578u:0x457eu) && steps++<20u) {
   if(tail.pc>=(jp?0x5ba3u:0x5ba5u) && tail.pc<=(jp?0x5ba9u:0x5babu)) {
    CHECK(theron_v1_startup_cf3a_step(&bus,&tail,&n,jp));
   } else {
    CHECK(theron_v1_startup_reference_scene_entry_step(&bus,&tail,&n,jp));
   }
   CHECK(n);
  }
  CHECK(tail.sp==0xf4 && steps<20 && ram[0x926]==0);
  if(mode) CHECK(ram[(jp?0x96f:0x970)+2]==0);
 }
 uint16_t gateway=jp?0xd7d7u:0xd7eau, base=(uint16_t)(gateway+4u);
 TheronV1ColdCpu c={base,0x1d,0xff,0x5a,0x45,0xf2},before=c;
 unsigned n=0;
 for(unsigned i=0;i<4;i++) {
  unsigned at=2u*8192u+((gateway+i)&8191u);
  cd[at]^=1;
  CHECK(!theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp));
  CHECK(!memcmp(&c,&before,sizeof c)); cd[at]^=1;
 }
 static const unsigned offsets_all[]={0,2,4,5,6,8,15,17,19,21,22,24,26,28,
  30,31,33,34,35,37,40,42,45,47,49,52,54,57,59,62};
 static const unsigned lengths_all[]={2,2,1,1,2,7,2,2,2,1,2,2,2,2,1,2,1,1,
  2,3,2,3,2,2,3,2,3,2,3,2};
 for(unsigned i=0;i<sizeof offsets_all/sizeof *offsets_all;i++)
  for(unsigned k=0;k<lengths_all[i];k++) {
   c=(TheronV1ColdCpu){(uint16_t)(base+offsets_all[i]),0,0,0,0,0xf2};
   before=c;
   unsigned at=2u*8192u+((base+offsets_all[i]+k)&8191u);
   cd[at]^=1;
   CHECK(!theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp));
   CHECK(!memcmp(&c,&before,sizeof c)); cd[at]^=1;
  }
 c=(TheronV1ColdCpu){base,0x1d,0xff,0x5a,0x45,0xf2}; before=c;
 for(unsigned i=0xf3;i<=0xff;i++) {
  ram[0x100u+i]^=1;
  CHECK(!theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp));
  CHECK(!memcmp(&c,&before,sizeof c)); ram[0x100u+i]^=1;
 }
 bus.mpr[6]=0x69;
 CHECK(!theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp));
 bus.mpr[6]=0x6a; bus.mpr[3]=0x67;
 CHECK(!theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp));
 bus.mpr[3]=0x88;
 CHECK(!theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp));
 bus.mpr[3]=0x74;
 c.p|=0x08;
 CHECK(!theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp)); c=before;
 c.pc=base+1;
 CHECK(!theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp)); c=before;
 const uint8_t aval[]={0x1d,0x1e,0xff}, xval[]={0xff,0x7f,0x80};
 const unsigned offsets[]={0,2,4,5,6,8,15,17,19};
 const unsigned ticks[]={4,4,2,2,4,29,4,2,0};
 for(unsigned mode=0;mode<3;mode++) {
  c=(TheronV1ColdCpu){base,aval[mode],xval[mode],0x5a,0x45,0xf2};
  ram[0x36]=mode==0?0xff:0x10; ram[0x37]=0x27;
  ram[0xb5]=ram[0xb6]=ram[0xb7]=ram[0xba]=ram[0xbb]=0;
  uint8_t p=0x45;
  for(unsigned i=0;i<9;i++) {
   CHECK(c.pc==base+offsets[i] && c.sp==0xf2);
   uint8_t oldp=c.p,olda=c.a,oldx=c.x,oldy=c.y;
   if(!theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp)) {
    fprintf(stderr,"jp=%d mode=%u i=%u pc=%04x p=%02x sp=%02x\n",jp,mode,i,c.pc,c.p,c.sp);
    CHECK(false);
   }
   CHECK(n==(i==8?(mode==0?2u:4u):ticks[i]));
   if(i==2) p=nz(p,xval[mode]);
   if(i==3) p=nz(p,(uint8_t)(xval[mode]+1u));
   if(i==5) {
    CHECK(c.p==oldp && c.a==olda && c.x==oldx && c.y==oldy);
    CHECK(ram[0xb5]==ram[0x36] && ram[0xb6]==ram[0x37]);
   }
   if(i==6) p=nz(p,ram[0x36]);
   if(i==7) p=cmp(p,ram[0x36],0xff);
   CHECK(c.p==p && c.x==xval[mode] && c.y==0x5a);
  }
  CHECK(ram[0xbb]==aval[mode] && ram[0xba]==xval[mode] &&
        ram[0xb7]==(uint8_t)(xval[mode]+1u));
  if(mode==0) {
   CHECK(c.pc==base+21u && c.sp==0xf2);
   if(!theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp)) {
    fprintf(stderr,"RTS failed jp=%d pc=%04x sp=%02x\n",jp,c.pc,c.sp);
    CHECK(false);
   }
   CHECK(n==7 && c.pc==(jp?0x4578u:0x457eu) && c.sp==0xf4 && c.p==p);
  } else {
   CHECK(c.pc==base+22u);
   CHECK(theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp) && n==4);
   p=nz(p,aval[mode]); CHECK(c.a==aval[mode] && c.p==p);
   CHECK(theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp) && n==2);
   p=cmp(p,aval[mode],0x1e); CHECK(c.p==p);
   CHECK(theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp) && n==2);
   CHECK(c.pc==base+28u && c.sp==0xf2);
  }
 }
 /* Exercise both full record stores, including the nested index call
  * for values below $1E, and stop at the next JSR. */
 for(unsigned value=0;value<256;value++) for(unsigned variant=0;variant<3;variant++) {
  memset(ram,0,8192);
  word(ram,0x1f3,jp?0x4577:0x457d); word(ram,0x1f5,jp?0xcc94:0xcca7);
  word(ram,0x1f7,jp?0x4577:0x457d); word(ram,0x1f9,jp?0x4621:0x4627);
  ram[0x1fb]=0x69; word(ram,0x1fc,jp?0x4204:0x4207); word(ram,0x1fe,0x403f);
  ram[0x36]=0x12; ram[0x37]=0xab;
  uint8_t x=(uint8_t[]){0,0x7f,0xff}[variant];
  c=(TheronV1ColdCpu){base,(uint8_t)value,x,0x5a,0x45,0xf2};
  unsigned steps=0; bool indexed=false;
  while(c.pc!=base+64u && steps++<40u) {
   if(c.pc==(jp?0x5b8du:0x5b8fu)) {
    indexed=true;
    CHECK(theron_v1_native_startup_index_step(&bus,&c,&n,jp));
   } else if(c.pc>=(jp?0x5b8du:0x5b8fu) && c.pc<=(jp?0x5b96u:0x5b98u)) {
    CHECK(theron_v1_native_startup_index_step(&bus,&c,&n,jp));
   } else CHECK(theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp));
   CHECK(n);
  }
  CHECK(steps<40 && c.sp==0xf2 && c.x==x && indexed==(value<30u));
  if(value<30u) {
   uint8_t index=(uint8_t)(value*4u+x);
   CHECK(ram[0xc0bu+(jp?0u:1u)+index]==0x12 &&
         ram[0xc83u+(jp?0u:1u)+index]==0xab && c.y==index);
  } else {
   uint8_t index=(uint8_t)((value-30u)*2u);
   CHECK(ram[0xe0au+(jp?0u:1u)+index]==0x12 &&
         ram[0xe0bu+(jp?0u:1u)+index]==0xab && c.x==x);
  }
  CHECK((c.p&0x82u)==(nz(0,x)&0x82u));
 }
 /* The taken BCC hands off beyond the prefix. */
 c=(TheronV1ColdCpu){(uint16_t)(base+26u),0x1d,0,0,0x80,0xf2};
 CHECK(theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp) &&
       n==4 && c.pc==base+47u && c.p==0x80 && c.sp==0xf2);
 /* Selected scene resumes after $D663/$D676. Exercise the actual
  * $5BE4/$5BE6 call and both outcomes of the slot-count comparison.
  * The callee return is explicitly constructed, not a live traversal. */
 memset(ram,0,8192);
 word(ram,0x1f3,jp?0x4577:0x457d); word(ram,0x1f5,jp?0xcc94:0xcca7);
 word(ram,0x1f7,jp?0x4577:0x457d); word(ram,0x1f9,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; word(ram,0x1fc,jp?0x4204:0x4207); word(ram,0x1fe,0x403f);
 c=(TheronV1ColdCpu){(uint16_t)(base+64u),0x51,0x73,0x19,0x41,0xf2};
 for(unsigned i=0;i<3;i++) {
  unsigned at=2u*8192u+((base+64u+i)&8191u);
  cd[at]^=1;
  CHECK(!theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp));
  cd[at]^=1;
 }
 CHECK(theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp));
 CHECK(n==7 && c.pc==(jp?0xd663u:0xd676u) && c.sp==0xf0 &&
       ram[0x1f1]==(uint8_t)(base+66u) && ram[0x1f2]==(uint8_t)((base+66u)>>8));
 word(ram,0x1f3,jp?0x4577:0x457d);
 static const unsigned tail_offsets[]={67,70,72,74,76,78,80,82,84,86,88,90,92,94};
 static const unsigned tail_lengths[]={3,2,2,2,2,2,2,2,2,2,2,2,2,3};
 for(unsigned i=0;i<sizeof tail_offsets/sizeof *tail_offsets;i++)
  for(unsigned k=0;k<tail_lengths[i];k++) {
   c=(TheronV1ColdCpu){(uint16_t)(base+tail_offsets[i]),0,0,0,0x01,0xf2};
   before=c;
   unsigned at=2u*8192u+((base+tail_offsets[i]+k)&8191u);
   cd[at]^=1;
   CHECK(!theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp));
   CHECK(!memcmp(&c,&before,sizeof c)); cd[at]^=1;
  }
 for(unsigned i=0xf3;i<=0xff;i++) {
  c=(TheronV1ColdCpu){(uint16_t)(base+67u),0x51,0x73,0x19,0x41,0xf2};
  before=c; ram[0x100u+i]^=1;
  CHECK(!theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp));
  CHECK(!memcmp(&c,&before,sizeof c)); ram[0x100u+i]^=1;
 }
 for(unsigned equal=0;equal<2;equal++) {
  ram[0xb7]=0x42; ram[0xdb]=equal?0x42:0x41; ram[0xbb]=0x23;
  ram[0xba]=0x34; ram[0xb8]=0x99;
  c=(TheronV1ColdCpu){(uint16_t)(base+67u),0x51,0x73,0x19,0x41,0xf2};
  CHECK(theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp));
  CHECK(n==7 && c.pc==(jp?0x5be4:0x5be6) && c.sp==0xf0 && c.p==0x41);
  CHECK(ram[0x1f1]==(uint8_t)(base+69u) &&
        ram[0x1f2]==(uint8_t)((base+69u)>>8));
  /* Model only the already verified child RTS; no synthetic game bytes. */
  c.pc=(uint16_t)(base+70u); c.sp=0xf2; c.a=0x5a;
  const unsigned path[]={70,72,74,76,78,80,82,84,86,88,90,92,94};
  const unsigned ticks[]={4,4,4,4,2,6,4,4,2,4,4,4,7};
  for(unsigned i=0;i<13;i++) {
   if(i==5 && !equal) continue;
   CHECK(c.pc==base+path[i] && c.sp==0xf2);
   CHECK(theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp));
   CHECK(n==(i==4 && !equal?4u:ticks[i]));
  }
  CHECK(c.pc==(jp?0x45dd:0x45e3) && c.sp==0xf0);
  CHECK(ram[0xb9]==0x5a && ram[0xb8]==equal && ram[0x8a]==0x5a &&
        ram[0x8b]==1 && c.a==0x23 && c.x==0x34 && c.y==0x19);
  CHECK(ram[0x1f1]==(uint8_t)(base+96u) &&
        ram[0x1f2]==(uint8_t)((base+96u)>>8));
 }
 /* Resume after the inline $CF91 gateway returns. */
 for(unsigned stage=0;stage<4;stage++) {
  ram[0xbb]=(uint8_t)stage; ram[0xba]=0x34;
  c=(TheronV1ColdCpu){(uint16_t)(base+99u),0,0,0,0x01,0xf2};
  for(unsigned k=0;k<16;k++) {
   if(c.pc==base+196u || !theron_v1_startup_reference_scene_entry_pc(c.pc,jp)) break;
   if(!theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp)) { fprintf(stderr,"stage %u pc %04x sp %02x\n",stage,c.pc,c.sp); CHECK(false); }
  }
  if(stage==1) {
   CHECK(c.pc==(jp?0x5ba3u:0x5ba5u) && c.sp==0xf0 && c.a==0x80 && c.x==0x34);
  } else {
   CHECK(c.pc==(uint16_t)(base+(stage>=2?196u:146u)) && c.sp==0xf2);
  }
 }
 /* Stage $0A calls facing; other stages reach the common draw call. */
 for(unsigned stage=0;stage<12;stage++) {
  ram[0xbb]=(uint8_t)stage; ram[0xba]=0x34; ram[0xb9]=0x55;
  c=(TheronV1ColdCpu){(uint16_t)(base+196u),0,0,0,0,0xf2};
  unsigned k=0;
  while(c.sp==0xf2 && k++<10) {
   CHECK(theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp) && n);
  }
  CHECK(k<10 && c.sp==0xf0 && c.pc==(stage==10u?
        (jp?0x58f7u:0x58f9u):(jp?0xd69cu:0xd6afu)));
  CHECK(c.a==(stage==10u?0x55u:(uint8_t)stage));
  if(stage!=10u) CHECK(c.x==0x34);
 }
 /* Execute the selected draw prologue and inline-copy gateway.
  * A clear mask returns to the scene; a set mask calls $5B97/$5B99. */
 for(unsigned mask=0;mask<2;mask++) {
  uint8_t old_b5=ram[0xb5],old_ba=ram[0xba],old_bb=ram[0xbb];
  word(ram,0x1f1,jp?0xd8d1:0xd8e4);
  ram[0x977+(jp?0u:1u)]=mask; ram[0x97b+(jp?0u:1u)]=0;
  c=(TheronV1ColdCpu){jp?0xd69c:0xd6af,2,0,0x19,0,0xf0};
  CHECK(theron_v1_startup_scene_draw_frame(&bus,jp));
  for(unsigned i=0xf1;i<=0xff;i++) {
   ram[0x100u+i]^=1;
   CHECK(!theron_v1_startup_scene_draw_owns(&bus,c.pc,jp));
   ram[0x100u+i]^=1;
  }
  unsigned count=0;
  while(c.pc!=(jp?0x5b97u:0x5b99u) && theron_v1_startup_scene_draw_owns(&bus,c.pc,jp) && count++<100u)
   if(!theron_v1_startup_scene_draw_step(&bus,&c,&n,jp)) { fprintf(stderr,"draw jp=%d mask=%u pc=%04x sp=%02x count=%u stack=%02x%02x%02x%02x\n",jp,mask,c.pc,c.sp,count,ram[0x1f1],ram[0x1f2],ram[0x1f3],ram[0x1f4]); CHECK(false); }
  CHECK(count<100u && c.pc==(mask?(jp?0x5b97u:0x5b99u):(jp?0xd8d2u:0xd8e5u)));
  CHECK(c.sp==(mask?0xecu:0xf2u));
  if(mask) {
   CHECK(ram[0xbb]==2 && ram[0xba]==0 && ram[0xb5]==0xff);
   ram[0xdb]=0;
   unsigned more=0;
   while(theron_v1_startup_scene_draw_owns(&bus,c.pc,jp) && more++<100u)
    CHECK(theron_v1_startup_scene_draw_step(&bus,&c,&n,jp) && n);
   CHECK(more<100u && c.pc==(jp?0xd8d2u:0xd8e5u) && c.sp==0xf2u);
  }
  CHECK(ram[0xbb]==old_bb && ram[0xba]==old_ba && ram[0xb5]==old_b5);
 }
 /* A matching predicate takes the longer draw path and calls
  * $5B8D/$5B8F with its synthetic return frame intact. */
 word(ram,0x1f1,jp?0xd8d1:0xd8e4);
 word(ram,0x1ef,jp?0x4577:0x457d);
 word(ram,0x1ed,jp?0xd6b3:0xd6c6);
 ram[0xbb]=2; ram[0xba]=0; ram[0xdb]=1;
 c=(TheronV1ColdCpu){jp?0x5b97:0x5b99,0,0,0,0,0xec};
 for(unsigned i=0xed;i<=0xff;i++) {
  ram[0x100u+i]^=1;
  CHECK(!theron_v1_startup_scene_draw_step(&bus,&c,&n,jp));
  ram[0x100u+i]^=1;
 }
 unsigned draws=0;
 while(theron_v1_startup_scene_draw_owns(&bus,c.pc,jp) && draws++<100u)
  CHECK(theron_v1_startup_scene_draw_step(&bus,&c,&n,jp) && n);
 CHECK(draws<100u && c.pc==(jp?0x5b8du:0x5b8fu) && c.sp==0xec &&
       ram[0xb7]==10 && ram[0xb8]==1 && ram[0xb9]==1);

 /* Resume from the $5BA3/$5BA5 RTS with the selected scene frame.
  * Both the inline-gateway and ordinary helper branches are distinct
  * handoffs, so the prefix stops before either JSR. */
 for(unsigned equal=0;equal<2;equal++) {
  c=(TheronV1ColdCpu){(uint16_t)(base+118u),0x51,3,7,0x41,0xf2};
  ram[jp?0xe1c:0xe1d]=0x31; ram[0xb7]=equal?0x31:0x32; ram[0xb9]=0x0b;
  unsigned off[]={118,121,123};
  unsigned len[]={3,2,2},ticks[]={5,4,0};
  for(unsigned i=0;i<3;i++) {
   CHECK(c.pc==base+off[i]);
   for(unsigned j=0;j<len[i];j++) {
    unsigned at=2u*8192u+((c.pc+j)&8191u); cd[at]^=1;
    CHECK(!theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp)); cd[at]^=1;
   }
   CHECK(theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp));
   CHECK(n==(i==2?(equal?2u:4u):ticks[i]));
  }
  CHECK(c.pc==(jp?(equal?0xd858u:0xd85du):(equal?0xd86bu:0xd870u)));
  if(!equal) {
   CHECK(theron_v1_startup_reference_scene_entry_step(&bus,&c,&n,jp) &&
         n==4 && c.a==0x0b && c.pc==(jp?0xd85fu:0xd872u));
  }
 }
 ok=true;
done:
 if(f) fclose(f);
 free(raw);
 free(ram);
 free(cd);
 return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
 if(!jp || !us) return 77;
 return run(jp,THERON_TRACK02_MD5_JP_BIN,true) &&
        run(us,THERON_TRACK02_MD5_US_BIN,false)?0:1;
}
