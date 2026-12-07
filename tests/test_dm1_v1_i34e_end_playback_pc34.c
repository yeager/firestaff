#ifdef NDEBUG
#undef NDEBUG
#endif
#include "dm1_v1_i34e_end_playback_pc34.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t script[512], graphics[17], initial[64000];
static size_t used;
static void be(uint8_t *p,unsigned n){p[0]=(uint8_t)(n>>8);p[1]=(uint8_t)n;}
static void rec(const char *tag,unsigned a,const uint8_t *p,size_t n){
 assert(used+6+n<=sizeof(script));script[used]=tag[0];script[used+1]=tag[1];
 be(script+used+2,(unsigned)n);be(script+used+4,a);if(n)memcpy(script+used+6,p,n);used+=6+n;
}
static void make(void){
 static const uint8_t an[]={1,64,0,200,0,4,0,0};
 static const uint8_t sd[]={0,3,0,128,255};
 uint8_t pl[66]={0,16},p8[16]={0},frame[]={1,64,0,200,0xc7,0xf9,0xff};
 used=0;rec("AN",0,an,sizeof(an));rec("P8",0,p8,sizeof(p8));
 for(unsigned i=0;i<16;i++){pl[2+i*4]=(uint8_t)i;pl[3+i*4]=(uint8_t)i;pl[5+i*4]=(uint8_t)(15-i);}
 rec("PL",0,pl,sizeof(pl));rec("TD",0,NULL,0);rec("SD",0,sd,sizeof(sd));
 rec("SO",1,NULL,0);rec("WA",1,NULL,0);rec("BR",0,NULL,0);
 rec("DL",4,frame,sizeof(frame));rec("SO",2,NULL,0);rec("WA",1,NULL,0);
 rec("BR",1,NULL,0);frame[4]=0xc8;rec("DL",1,frame,sizeof(frame));
 memset(graphics,0,sizeof(graphics));graphics[0]=1;graphics[1]=128;graphics[2]=1;
 graphics[4]=5;graphics[6]=5;memcpy(graphics+12,sd,sizeof(sd));memset(initial,9,sizeof(initial));
}
typedef struct {
 uint64_t now,busyUntil,keyAt,quitAt,frameTime[2];
 unsigned pumps,sounds,presents,visibleFrames,delayFirst;
 int failPresent,failSound,failedWait,keySent;
} Host;
static uint64_t ticks(void *v){return ((Host*)v)->now;}
static int pump(void *v,int *key){Host *h=v;assert(++h->pumps<100000);if(h->quitAt&&h->now>=h->quitAt)return 0;
 if(h->keyAt&&h->now>=h->keyAt&&!h->keySent){*key=1;h->keySent=1;}return 1;}
static void idle(void *v){++((Host*)v)->now;}
static int present(void *v,const uint8_t *p,const uint8_t (*palette)[3],DM1_V1I34EEndEventKindPc34 op,uint32_t frame){
 Host *h=v;++h->presents;if(h->failPresent)return 0;
 if(op==DM1_V1_I34E_END_CURTAIN&&palette&&palette[7][0]==31&&frame>0&&frame<=2){
  for(unsigned i=0;i<64000;i++)assert(p[i]==6+frame);
  assert(palette[7][1]==3&&palette[7][2]==35);
  assert(h->visibleFrames==frame-1);h->frameTime[frame-1]=h->now;++h->visibleFrames;
  if(frame==1)h->now+=h->delayFirst;
 }return 1;
}
static int sound(void *v,const uint8_t *p,size_t count,int sign,unsigned divisor,unsigned volume){
 Host *h=v;assert(count==3&&p[0]==0&&p[1]==128&&p[2]==255&&divisor==238&&volume==3);
 assert(sign==(h->sounds!=0));++h->sounds;h->busyUntil=h->now+3;return !h->failSound;
}
static int sound_done(void *v){Host *h=v;return h->failedWait?-1:h->now>=h->busyUntil;}
static int run(Host *h,int erases,DM1_V1I34EEndPlaybackReceiptPc34 *r){
 DM1_V1I34EEndPlaybackHostPc34 host={h,ticks,pump,idle,present,sound,sound_done};
 return dm1_v1_i34e_end_playback_pc34_run(script,used,graphics,sizeof(graphics),initial,erases,erases,0,&host,r);
}
int main(void){
 DM1_V1I34EEndPlaybackReceiptPc34 r;Host h={0};uint8_t oldScript[512],oldGraphics[17];
 char path[128];
 assert(dm1_v1_pc34_end_virtual_path("a.zip::DATA/GRAPHICS.DAT",path,sizeof(path))&&!strcmp(path,"a.zip::END"));
 assert(dm1_v1_pc34_end_virtual_path("a.zip::one/DATA/GRAPHICS.DAT",path,sizeof(path))&&!strcmp(path,"a.zip::one/END"));
 assert(dm1_v1_pc34_end_virtual_path("a.zip::two/graphics.dat",path,sizeof(path))&&!strcmp(path,"a.zip::two/END"));
 assert(dm1_v1_pc34_end_virtual_path("a.zip::inner.zip::DATA/GRAPHICS.DAT",path,sizeof(path))&&!strcmp(path,"a.zip::inner.zip::END"));
 assert(dm1_v1_pc34_end_virtual_path("C:\\games\\a.zip::one\\dAtA\\Graphics.dat",path,sizeof(path))&&!strcmp(path,"C:\\games\\a.zip::one/END"));
 assert(dm1_v1_pc34_end_virtual_path("a.zip::one/DATA/renamed.bin",path,sizeof(path))&&!strcmp(path,"a.zip::one/END"));
 assert(dm1_v1_pc34_end_virtual_path("a.zip::setup.exe::game/EUDATA/GRAPHICS.DAT",path,sizeof(path))&&!strcmp(path,"a.zip::setup.exe::game/END"));
 assert(dm1_v1_pc34_end_virtual_path("a.zip::game/eUdAtA/graphics.dat",path,sizeof(path))&&!strcmp(path,"a.zip::game/END"));
 assert(dm1_v1_pc34_end_virtual_path("a.zip::EUDATA/other/GRAPHICS.DAT",path,sizeof(path))&&!strcmp(path,"a.zip::EUDATA/other/END"));
 assert(dm1_v1_pc34_end_virtual_path("a.zip::game/EUDATA2/GRAPHICS.DAT",path,sizeof(path))&&!strcmp(path,"a.zip::game/EUDATA2/END"));
 assert(!dm1_v1_pc34_end_virtual_path("a.zip::one/DATA/",path,sizeof(path))&&!path[0]);
 assert(!dm1_v1_pc34_end_virtual_path("DATA/GRAPHICS.DAT",path,sizeof(path))&&!path[0]);
 assert(!dm1_v1_pc34_end_virtual_path("a.zip::DATA/GRAPHICS.DAT",path,5)&&!path[0]);

 make();memcpy(oldScript,script,sizeof(script));memcpy(oldGraphics,graphics,sizeof(graphics));h.delayFirst=70;
 assert(run(&h,0,&r)==1&&r.completed&&!r.interrupted&&!r.host_quit);
 assert(r.frames==2&&r.sounds==2&&r.resources==2&&r.counter_waits==2&&r.sound_waits==2&&r.erases==0);
 /* Source counter is assigned before decode/presentation. A 70-ms draw
  * belongs to its wait. After callback2 (110ms), the next SO/WA consumes3ms;
  * frame2 starts at113ms, not after a second post-presentation counter wait. */
 assert(h.frameTime[0]==3&&h.frameTime[1]==113&&h.now==165);
 assert(!memcmp(oldScript,script,sizeof(script))&&!memcmp(oldGraphics,graphics,sizeof(graphics)));
 memset(&h,0,sizeof(h));assert(run(&h,1,&r)==1&&r.erases==2&&r.frames==2&&r.completed);
 /* Pending keyboard input survives BR0, waits through the first frame and
  * sound, then BR1 admits it before the second frame. Cleanup still runs. */
 memset(&h,0,sizeof(h));h.keyAt=10;assert(run(&h,0,&r)==2&&r.interrupted&&!r.completed&&r.frames==1&&h.sounds==2);
 memset(&h,0,sizeof(h));h.quitAt=10;assert(run(&h,0,&r)==3&&r.host_quit&&!r.completed);
 /* A source break inside FO abandons loop bookkeeping and performs EOF
  * cleanup; it must not become an invalid unbalanced-loop error. */
 make();used=14;rec("BR",1,NULL,0);rec("FO",3,NULL,0);
 {const uint8_t frame[]={1,64,0,200,0xc7,0xf9,0xff};rec("DL",4,frame,sizeof(frame));}
 rec("NE",0,NULL,0);rec("DO",0,NULL,0);
 memset(&h,0,sizeof(h));h.keyAt=10;assert(run(&h,0,&r)==2&&r.interrupted&&r.frames==1&&!r.completed);
 make();
 memset(&h,0,sizeof(h));h.failPresent=1;assert(run(&h,0,&r)==0&&!r.completed);
 memset(&h,0,sizeof(h));h.failSound=1;assert(run(&h,0,&r)==0&&!r.completed);
 memset(&h,0,sizeof(h));h.failedWait=1;assert(run(&h,0,&r)==0&&!r.completed);
 make();graphics[4]=6;memset(&h,0,sizeof(h));assert(run(&h,0,&r)==0&&!r.completed&&h.presents==0);
 puts("PASS END playback: real operation callbacks, predecode PIT counter, PCM ownership, BR boundary, cleanup and backend failures");return 0;
}
