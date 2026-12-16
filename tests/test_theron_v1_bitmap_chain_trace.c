#include "theron_v1_bitmap_chain.h"
#include "theron_v1_bitmap_upload_transaction.h"

#include <stdio.h>
#include <string.h>

/* This checker stops at $B948 and resumes at $B985. Tile transactions
 * and iterator transitions are verified by their own trace tests. */
bool theron_v1_bitmap_upload_transaction(Theron_V1_VdcDevice *device,
    const TheronV1BitmapBlockBus *bus, bool decimal)
{
    (void)device; (void)bus; (void)decimal; return false;
}
static uint8_t memory[65536], table[260];
static uint8_t read_byte(void *context, uint16_t a)
{
    (void)context; return memory[a];
}
static void write_byte(void *context, uint16_t a, uint8_t v)
{
    (void)context; memory[a]=v;
}
static TheronV1BitmapBlockBus bus={NULL,read_byte,write_byte,NULL};
typedef struct {
    unsigned pc,p,sp,ptr,jump,b7,bb,ba,b9,b8,b6,b2,aa,b4,a7,mpr[8];
} Event;
static int parse(const char *line, Event *e)
{
    int n=sscanf(line,"event pc=%x p=%x sp=%x ptr=%x jump=%x b7=%x bb=%x "
      "ba=%x b9=%x b8=%x b6=%x b2=%x aa=%x b4=%x a7=%x mpr=%x,%x,%x,%x,%x,%x,%x,%x",
      &e->pc,&e->p,&e->sp,&e->ptr,&e->jump,&e->b7,&e->bb,&e->ba,&e->b9,&e->b8,
      &e->b6,&e->b2,&e->aa,&e->b4,&e->a7,&e->mpr[0],&e->mpr[1],&e->mpr[2],
      &e->mpr[3],&e->mpr[4],&e->mpr[5],&e->mpr[6],&e->mpr[7]);
    return n==23 && e->p<=255 && !(e->p&8) && e->sp<=255 &&
      e->ptr<=65535 && e->jump<=65535 && e->b7<=255 && e->bb<=255 &&
      e->ba<=255 && e->b9<=255 && e->b8<=255 && e->b6<=255 &&
      e->b2<=65535 && e->aa<=65535 && e->b4<=65535 && e->a7<=255 &&
      e->mpr[2]==0x68 && e->mpr[5]==0x70;
}
static unsigned word(unsigned a) { return memory[a]|((unsigned)memory[a+1]<<8u); }
static void putword(unsigned a, unsigned v)
{
    memory[a]=(uint8_t)v; memory[a+1]=(uint8_t)(v>>8u);
}
static void seed(const Event *e)
{
    memory[0x20b7]=(uint8_t)e->b7; memory[0x20bb]=(uint8_t)e->bb;
    memory[0x20ba]=(uint8_t)e->ba; memory[0x20b9]=(uint8_t)e->b9;
    memory[0x20b8]=(uint8_t)e->b8; memory[0x20b6]=(uint8_t)e->b6;
    putword(0x20b2,e->b2); putword(0x20aa,e->aa); putword(0x20b4,e->b4);
    memory[0x20a7]=(uint8_t)e->a7;
}
static int matches(const Event *e, int a7)
{
    return memory[0x20b7]==e->b7 && memory[0x20bb]==e->bb &&
      memory[0x20ba]==e->ba && memory[0x20b9]==e->b9 && memory[0x20b8]==e->b8 &&
      memory[0x20b6]==e->b6 && word(0x20b2)==e->b2 &&
      word(0x20aa)==e->aa && word(0x20b4)==e->b4 &&
      (!a7 || memory[0x20a7]==e->a7);
}
static int load_table(const char *path)
{
    FILE *f=fopen(path,"rb"); if(!f) { perror(path); return 0; }
    for(unsigned i=0;i<sizeof table;++i) {
        unsigned user=0x82042u+i, raw=(user/2048u)*2352u+16u+user%2048u;
        if(fseek(f,(long)raw,SEEK_SET) || fread(table+i,1,1,f)!=1) {
            fclose(f); return 0;
        }
    }
    fclose(f); return 1;
}
int main(int argc, char **argv)
{
    char line[1024], rec[11];
    unsigned runs=0,phase=0,ret=0,saved=0,sp=0,nonempty=0;
    uint16_t pc=0; uint8_t a=0;
    TheronV1BitmapChain chain={0}; Event e,initial;
    uint8_t record[5];
    if(argc!=3) { fprintf(stderr,"Usage: %s chain.tsv JP-track02.bin\n",argv[0]); return 2; }
    if(!load_table(argv[2])) return 2;
    FILE *f=fopen(argv[1],"r"); if(!f) { perror(argv[1]); return 2; }
    if(!fgets(line,sizeof line,f) ||
       strcmp(line,"source=mednafen-pce-fast-theron-chain-v1\n")) goto fail;
    while(fgets(line,sizeof line,f)) {
        if(!strncmp(line,"begin ",6)) {
            unsigned frame,run;
            if(phase || sscanf(line,"begin frame=%u run=%u ret=%x saved=%x sp=%x record=%10[0-9a-f]",
                &frame,&run,&ret,&saved,&sp,rec)!=6 || frame>10000000 ||
                run!=runs+1 || ret>65535 || saved>65535 || sp>255 || strlen(rec)!=10) goto fail;
            for(unsigned i=0;i<5;++i) {
                unsigned v;
                if(sscanf(rec+2*i,"%2x",&v)!=1) goto fail;
                record[i]=(uint8_t)v;
            }
            ++runs; phase=1;
        } else if(!strncmp(line,"event ",6)) {
            if(!phase || !parse(line,&e)) goto fail;
            if(phase==1) {
                if(e.pc!=0xb920 || e.ptr!=saved || e.sp!=sp) goto fail;
                initial=e;
                memset(memory,0,sizeof memory); seed(&e); putword(0x2001,saved);
                for(unsigned i=0;i<sizeof table;++i) memory[0x4842+i]=table[i];
                for(unsigned i=0;i<5;++i) memory[(uint16_t)(ret+i+1)]=record[i];
                phase=2;
            } else {
                for(unsigned i=0;i<8;++i) if(e.mpr[i]!=initial.mpr[i]) goto fail;
                if(phase==2) {
                    if(e.pc!=0xb92a || e.ptr!=ret || e.jump!=0xb92a || e.sp!=sp ||
                       !matches(&e,1)) goto fail;
                    phase=3;
                } else if(phase==3) {
                    if(e.pc!=0xb8c3 || e.ptr!=ret || e.sp!=((sp-2u)&255u) ||
                       e.b7!=record[0] || e.bb!=record[1] || e.ba!=record[2] ||
                       e.b9!=record[3] || e.b8!=record[4]) goto fail;
                    phase=4;
                } else if(phase==4) {
                    if(e.pc!=0xb8df || e.sp!=((sp-2u)&255u)) goto fail;
                    memory[0x2007]=(uint8_t)(e.b6>>3u);
                    if(!theron_v1_bitmap_chain_start(&bus,(uint16_t)ret,false,false,&chain) ||
                       !chain.has_tiles || chain.saved_pointer!=saved ||
                       memory[0x20b6]!=e.b6 || word(0x20b2)!=e.b2) goto fail;
                    ++nonempty; phase=5;
                } else if(phase==5) {
                    if(e.pc!=0xb948 || e.ptr!=ret || e.jump!=0xb92a || e.sp!=sp ||
                       !matches(&e,0)) goto fail;
                    phase=6;
                } else if(phase==6) {
                    if(e.pc==0xb948) continue;
                    if(e.pc!=0xb985 || e.ptr!=ret || e.sp!=sp ||
                       !theron_v1_bitmap_chain_finish(&bus,&chain,&pc,&a)) goto fail;
                    phase=7;
                } else if(phase==7) {
                    if(e.pc!=0x59a3 || e.ptr!=ret || e.jump!=0xb92a ||
                       e.sp!=sp || !matches(&e,1)) goto fail;
                    phase=8;
                } else if(phase==8) {
                    if(e.pc!=pc || e.ptr!=saved || e.jump!=pc ||
                       e.sp!=((sp+2u)&255u) || a!=6 || !matches(&e,1) ||
                       word(0x2001)!=saved || word(0x2003)!=pc) goto fail;
                    phase=9;
                } else goto fail;
            }
        } else if(!strncmp(line,"end ",4)) {
            unsigned complete;
            if(phase!=9 || sscanf(line,"end complete=%u",&complete)!=1 || complete!=1)
                goto fail;
            phase=0;
        } else goto fail;
    }
    if(ferror(f) || phase || !runs || nonempty!=runs) goto fail;
    fclose(f); printf("PASS: %u complete bitmap chains\n",runs); return 0;
fail:
    fprintf(stderr,"Invalid chain trace at run %u phase %u: %s",runs,phase,line);
    fclose(f); return 1;
}
