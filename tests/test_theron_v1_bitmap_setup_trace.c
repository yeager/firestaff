#include "theron_v1_bitmap_setup.h"

#include <stdio.h>
#include <string.h>

static uint8_t memory[65536];
static uint8_t read_byte(void *context, uint16_t address)
{
    (void)context; return memory[address];
}
static void write_byte(void *context, uint16_t address, uint8_t value)
{
    (void)context; memory[address]=value;
}
static TheronV1BitmapBlockBus bus={NULL,read_byte,write_byte,NULL};

typedef struct {
    unsigned pc,p,mode,ba,bb,b6,b2,aa,b4,mpr[8];
} Event;

static int parse(const char *line, Event *e)
{
    int n=sscanf(line,"event pc=%x p=%x mode=%x ba=%x bb=%x b6=%x b2=%x "
      "aa=%x b4=%x mpr=%x,%x,%x,%x,%x,%x,%x,%x",
      &e->pc,&e->p,&e->mode,&e->ba,&e->bb,&e->b6,&e->b2,&e->aa,&e->b4,
      &e->mpr[0],&e->mpr[1],&e->mpr[2],&e->mpr[3],&e->mpr[4],&e->mpr[5],
      &e->mpr[6],&e->mpr[7]);
    return n==17 && e->p<=255 && !(e->p&8) && e->mode<=255 && e->ba<=255 &&
      e->bb<=255 && e->b6<=255 && e->b2<=65535 && e->aa<=65535 &&
      e->b4<=65535 && e->mpr[5]==0x70;
}

static unsigned word(unsigned a)
{
    return memory[a]|((unsigned)memory[a+1]<<8u);
}

int main(int argc, char **argv)
{
    char line[1024], entry[9];
    unsigned runs=0, phase=0, next=0, index=0, data[4]={0}, rows=0, cols=0;
    unsigned nr=0,nc=0,total_rows=0,total_cols=0;
    Event e, first;
    if(argc!=2) { fprintf(stderr,"Usage: %s setup.tsv\n",argv[0]); return 2; }
    FILE *f=fopen(argv[1],"r"); if(!f) { perror(argv[1]); return 2; }
    if(!fgets(line,sizeof line,f) ||
       strcmp(line,"source=mednafen-pce-fast-theron-setup-v1\n")) goto fail;
    while(fgets(line,sizeof line,f)) {
        if(!strncmp(line,"begin ",6)) {
            unsigned frame,run;
            if(phase || sscanf(line,"begin frame=%u run=%u index=%x entry=%8[0-9a-f]",
                &frame,&run,&index,entry)!=4 || frame>10000000 || run!=runs+1 ||
                index>255 || (index&7u) || strlen(entry)!=8) goto fail;
            for(unsigned i=0;i<4;++i)
              if(sscanf(entry+2u*i,"%2x",&data[i])!=1) goto fail;
            ++runs; phase=1; next=0xb8c3; nr=nc=0;
        } else if(!strncmp(line,"event ",6)) {
            if(!phase || !parse(line,&e) || e.pc!=next) goto fail;
            if(e.pc==0xb8c3) {
                first=e;
                if(index!=((e.mode<<3u)&255u)) goto fail;
                memset(memory,0,sizeof memory);
                memory[0x2007]=(uint8_t)e.mode;
                for(unsigned i=0;i<4;++i) memory[0x4842u+index+i]=(uint8_t)data[i];
                if(!theron_v1_bitmap_setup_parameters(&bus,false,false)) goto fail;
                next=0xb8df;
            } else {
                for(unsigned i=0;i<8;++i) if(e.mpr[i]!=first.mpr[i]) goto fail;
                if(e.mode!=first.mode || e.b6!=memory[0x20b6] ||
                   e.b2!=word(0x20b2)) goto fail;
                if(e.pc==0xb8df) {
                    /* Caller may update $BA/$BB between the two subroutines. */
                    memory[0x20ba]=(uint8_t)e.ba; memory[0x20bb]=(uint8_t)e.bb;
                    rows=e.ba>>3u; cols=e.bb>>3u;
                    total_rows+=rows; total_cols+=cols;
                    if(!theron_v1_bitmap_setup_destination(&bus,false,false)) goto fail;
                    next=rows ? 0xb8a9 : 0xb8f8;
                } else if(e.pc==0xb8a9) {
                    if(e.aa!=((data[2]|(data[3]<<8u))+nr*(data[0]<<4u) & 65535u)) goto fail;
                    ++nr; next=nr<rows ? 0xb8a9 : 0xb8f8;
                } else if(e.pc==0xb8f8) {
                    unsigned origin=(data[2]|(data[3]<<8u)) + rows*(data[0]<<4u);
                    if(e.aa!=(origin&65535u)) goto fail;
                    next=cols ? 0xb8b7 : 0xb913;
                } else if(e.pc==0xb8b7) {
                    unsigned origin=(data[2]|(data[3]<<8u)) + rows*(data[0]<<4u);
                    if(e.b4!=((origin+16u*nc)&65535u)) goto fail;
                    ++nc; next=nc<cols ? 0xb8b7 : 0xb913;
                } else if(e.pc==0xb913) {
                    if(e.aa!=word(0x20aa) || e.b4!=word(0x20b4) ||
                       e.ba>>3u!=rows || e.bb>>3u!=cols) goto fail;
                    next=0xb91f;
                } else if(e.pc==0xb91f) {
                    if(e.aa!=word(0x20aa) || e.b4!=word(0x20b4) ||
                       e.ba!=memory[0x20ba] || e.bb!=memory[0x20bb]) goto fail;
                    next=0;
                } else goto fail;
            }
        } else if(!strncmp(line,"end ",4)) {
            unsigned complete;
            if(!phase || next || sscanf(line,"end complete=%u",&complete)!=1 || complete!=1)
                goto fail;
            phase=0;
        } else goto fail;
    }
    if(ferror(f) || phase || !runs || !total_rows || !total_cols) goto fail;
    fclose(f);
    printf("PASS: %u setups, %u row and %u column additions\n",runs,total_rows,total_cols);
    return 0;
fail:
    fprintf(stderr,"Invalid setup trace at run %u expected PC %04x: %s",runs,next,line);
    fclose(f); return 1;
}
