
#include <cstdint>
#include <cstdio>
#include <cstring>
#define _Static_assert static_assert
extern "C" {
#include "dm2_v1_wound_source.h"
}
using x16=int16_t;
using ui16=uint16_t;
#define con(x) (x)
#define unsignedlong(x) ((uint32_t)(x))
#define signedword(x) ((int16_t)(x))
#define CUTX16(x) ((uint16_t)(x))
#define CUTX8(x) ((uint8_t)(x))
struct c_hero { int8_t b20[2], b42[2], b102; int16_t w103, w36; };
struct { c_hero hero[4]; int v1e0288, v1e0240, v1e0238;
 uint8_t v1e0ba8[4]; int16_t v1e0bb0[4]; } ddata;
struct State { uint32_t rng; int defense, skill, ability, calls; } st;
uint32_t roll() { st.rng=st.rng*1664525u+1013904223u; st.calls++; return st.rng >> 8; }
#define SKW_RAND() roll()
int16_t SKW_QUERY_PLAYER_SKILL_LV(int, bool, int) { return st.skill; }
int16_t SKW_GET_PLAYER_ABILITY(c_hero*, int, int) { return st.ability; }
int16_t SKW_0cd5_0176(x16 a,x16 b,uint8_t n) { return ((uint32_t)(uint16_t)a*(uint16_t)b)>>n; }
int16_t SKW_2c1d_0f2a(c_hero* h,x16 b,x16 a) {
 int16_t f=170-SKW_GET_PLAYER_ABILITY(h,0,a);
 return f<16?b/8:SKW_0cd5_0176(b,f,7);
}
int16_t SKW_2c1d_135d(int, x16 slot) { return st.defense + ((uint16_t)slot & 7) + (((uint16_t)slot & 0x8000) ? 3 : 0); }
void SKW_RESUME_FROM_WAKE() { ddata.v1e0238=0; }
#define THROW_DMABORT 0
#include "skproject_wound_oracle.inc"

static int16_t def(void*,int slot,int used) { return st.defense+slot+(used ? 3 : 0); }
static int16_t skill(void*,int) { return st.skill; }
static int16_t ability(void*,DM2_Ability) { return st.ability; }
static uint32_t random_value(void*) { return roll(); }
static uint16_t random16(void*,uint16_t n) { return n?roll()%n:0; }
static int dir(void*) { return 0; }
int main() {
 DM2_V1_WoundSourceOps ops={nullptr,def,skill,ability,random_value,random16,dir};
 for(int i=1;i<=20000;i++) {
  memset(&ddata,0,sizeof ddata); DM2_V1_Hero h={};
  ddata.hero[0].w36=100;
  h.handcmd[0]=ddata.hero[0].b20[0]=(i>>2)&1;
  h.handcmd[1]=ddata.hero[0].b20[1]=(i>>3)&1;
  h.handdefenseclass[0]=ddata.hero[0].b42[0]=i%17;
  h.handdefenseclass[1]=ddata.hero[0].b42[1]=i%9;
  h.ench_aura=ddata.hero[0].b102=i%7;
  h.ench_power=ddata.hero[0].w103=i%30;
  int sleeping=ddata.v1e0238=(i>>4)&1;
  int mask=(i*173)&0x803f, type=(i%12) | ((i & 16) ? 0x8000 : 0), damage=1+i%300;
  st={uint32_t(i),i%101,i%15,10+i%111,0}; State initial=st;
  int expected=SKW_WOUND_PLAYER(0,mask,type,damage);
  State end=st; int injury=ddata.v1e0ba8[0], awake=!ddata.v1e0238;
  st=initial; DM2_V1_WoundSourceResult out;
  dm2_v1_wound_source_resolve(&h,damage,mask,type,sleeping,&ops,&out);
  if(out.damage!=expected || out.injury_mask!=injury ||
     out.wake!=(sleeping && awake) || st.rng!=end.rng) {
   fprintf(stderr,"mismatch i=%d mask=%x type=%d dmg=%d got=%d/%d/%d expected=%d/%d/%d rng=%u/%u\n",
    i,mask,type,damage,out.damage,out.injury_mask,out.wake,expected,injury,sleeping&&awake,st.rng,end.rng);
   return 1;
  }
 }
 puts("20,000 source-oracle comparisons passed");
}
