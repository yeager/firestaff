#include "theron_v1_bitmap_iterator.h"
#include "theron_v1_bitmap_upload_transaction.h"

#include <stdio.h>
#include <string.h>

/* The trace starts each replay at $B95B, after the independently tested
 * transaction. This stub preserves its observed post-transaction bus state. */
static unsigned calls;
bool theron_v1_bitmap_upload_transaction(Theron_V1_VdcDevice *device,
    const TheronV1BitmapBlockBus *bus, bool decimal)
{
    if (!device || !bus || decimal) return false;
    ++calls; return true;
}

static uint8_t memory[65536];
static Theron_V1_VdcDevice device;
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
    unsigned pc,p,a7,aa,b4,b2,b9,b8,b1,ad,ba,bb,b7,mpr[8];
} Event;

static int parse(const char *line, Event *e)
{
    int n=sscanf(line,"event pc=%x p=%x a7=%x aa=%x b4=%x b2=%x b9=%x b8=%x "
      "b1=%x ad=%x ba=%x bb=%x b7=%x mpr=%x,%x,%x,%x,%x,%x,%x,%x",
      &e->pc,&e->p,&e->a7,&e->aa,&e->b4,&e->b2,&e->b9,&e->b8,
      &e->b1,&e->ad,&e->ba,&e->bb,&e->b7,&e->mpr[0],&e->mpr[1],
      &e->mpr[2],&e->mpr[3],&e->mpr[4],&e->mpr[5],&e->mpr[6],&e->mpr[7]);
    return n==21 && e->p<=255 && !(e->p&8) && e->a7<=255 && e->aa<=65535 &&
      e->b4<=65535 && e->b2<=65535 && e->b9<=255 && e->b8<=255 &&
      e->b1<8 && e->ad<=255 && e->ba<8 && e->bb<8 && e->b7<=255 &&
      e->mpr[5]==0x70;
}

static void load(const Event *e)
{
    memset(memory,0,sizeof memory);
    memory[0x20a7]=(uint8_t)e->a7;
    memory[0x20aa]=(uint8_t)e->aa; memory[0x20ab]=(uint8_t)(e->aa>>8);
    memory[0x20b4]=(uint8_t)e->b4; memory[0x20b5]=(uint8_t)(e->b4>>8);
    memory[0x20b2]=(uint8_t)e->b2; memory[0x20b3]=(uint8_t)(e->b2>>8);
    memory[0x20b9]=(uint8_t)e->b9; memory[0x20b8]=(uint8_t)e->b8;
    memory[0x20b1]=(uint8_t)e->b1; memory[0x20ad]=(uint8_t)e->ad;
    memory[0x20ba]=(uint8_t)e->ba; memory[0x20bb]=(uint8_t)e->bb;
    memory[0x20b7]=(uint8_t)e->b7;
}

static int matches(const Event *e)
{
    Event copy=*e;
    uint8_t saved[sizeof memory];
    memcpy(saved,memory,sizeof saved);
    load(&copy);
    int ok=!memcmp(saved,memory,sizeof saved);
    memcpy(memory,saved,sizeof saved);
    return ok;
}

int main(int argc, char **argv)
{
    char line[1024]; Event e, prior;
    unsigned phase=0, next=0, runs=0, tiles=0, rows=0, cols=0, done=0;
    TheronV1BitmapIteratorAction action=THERON_BITMAP_ITERATION_DONE;
    int pending=0, row_pending=0;
    if(argc!=2) { fprintf(stderr,"Usage: %s iterator.tsv\n",argv[0]); return 2; }
    FILE *f=fopen(argv[1],"r"); if(!f) { perror(argv[1]); return 2; }
    if(!fgets(line,sizeof line,f) ||
       strcmp(line,"source=mednafen-pce-fast-theron-iterator-v1\n")) goto fail;
    while(fgets(line,sizeof line,f)) {
        if(!strncmp(line,"begin ",6)) {
            unsigned frame,run;
            if(phase || sscanf(line,"begin frame=%u run=%u",&frame,&run)!=2 ||
               frame>10000000 || run!=runs+1) goto fail;
            ++runs; phase=1; next=0xb948;
        } else if(!strncmp(line,"event ",6)) {
            if(!phase || !parse(line,&e) || e.pc!=next) goto fail;
            if(pending && (e.pc==0xb959 || e.pc==0xb985)) {
                if(!matches(&e)) goto fail;
                pending=0;
            }
            if(row_pending && e.pc==0xb959) {
                if(!matches(&e)) goto fail;
                row_pending=0;
            }
            if(phase>1) for(unsigned i=0;i<8;++i)
                if(e.mpr[i]!=prior.mpr[i]) goto fail;
            prior=e; ++phase;
            switch(e.pc) {
            case 0xb948:
                load(&e);
                if(!theron_v1_bitmap_iterator_row_start(&bus)) goto fail;
                row_pending=1; next=0xb959; break;
            case 0xb959: next=0xb9a1; break;
            case 0xb9a1: {
                int interior=!(e.b1|e.ba) && e.ad>=8 && e.b8>=8;
                next=interior && e.a7 ? 0xb9f0 : 0xb9b9; break;
            }
            case 0xb9b9: next=0xb9f0; break;
            case 0xb9f0: next=0xb95b; break;
            case 0xb95b:
                load(&e);
                if(!theron_v1_bitmap_iterator_tile(&device,&bus,false,&action)) goto fail;
                ++tiles; pending=1;
                if(action==THERON_BITMAP_NEXT_COLUMN) { ++cols; next=0xb8b7; }
                else if(action==THERON_BITMAP_NEXT_ROW) { ++rows; next=0xb970; }
                else { ++done; next=0xb970; }
                break;
            case 0xb8b7: next=0xb959; break;
            case 0xb970: next=action==THERON_BITMAP_NEXT_ROW ? 0xb980 : 0xb985; break;
            case 0xb980: next=0xb8a9; break;
            case 0xb8a9: next=0xb948; break;
            case 0xb985: next=0; break;
            default: goto fail;
            }
        } else if(!strncmp(line,"end ",4)) {
            unsigned complete;
            if(!phase || next || pending || row_pending ||
               sscanf(line,"end complete=%u",&complete)!=1 || complete!=1) goto fail;
            phase=0;
        } else goto fail;
    }
    if(ferror(f) || phase || !runs || !tiles || !rows || !cols || done!=runs ||
       calls!=tiles) goto fail;
    fclose(f);
    printf("PASS: %u complete runs, %u tiles, %u row and %u column advances\n",
           runs,tiles,rows,cols);
    return 0;
fail:
    fprintf(stderr,"Invalid iterator trace at run %u, expected PC %04x, line %s",
            runs,next,line);
    fclose(f); return 1;
}
