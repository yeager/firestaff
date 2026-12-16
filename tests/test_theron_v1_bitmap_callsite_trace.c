#include "theron_v1_bitmap_callsite.h"

#include <stdio.h>
#include <string.h>

static uint8_t physical[256][8192], allowed[256], final_ram[8192], final_vram[65536];
static Theron_V1_VdcDevice device;
static uint16_t addresses[2048], words[2048];
static unsigned count;
static int invalid;
static uint8_t read_byte(void *context, uint8_t bank, uint16_t offset)
{
    (void)context;
    if(!allowed[bank] || offset>=8192) { invalid=1; return 0; }
    return physical[bank][offset];
}
static void write_byte(void *context, uint8_t bank, uint16_t offset, uint8_t value)
{
    (void)context;
    if(bank!=0xf8 || offset>=8192) { invalid=1; return; }
    physical[bank][offset]=value;
}
static void commit(void *context, uint16_t address, uint16_t word)
{
    (void)context;
    if(count>=2048) { invalid=1; return; }
    addresses[count]=address; words[count++]=word;
}

int main(int argc, char **argv)
{
    char line[1024], path[4096];
    unsigned runs=0, commits=0, total=0;
    if(argc!=2) { fprintf(stderr,"Usage: %s callsite.tsv\n",argv[0]); return 2; }
    FILE *trace=fopen(argv[1],"r"), *initial=NULL, *final=NULL;
    if(snprintf(path,sizeof path,"%s.initial",argv[1])>=(int)sizeof path) return 2;
    initial=fopen(path,"rb");
    if(snprintf(path,sizeof path,"%s.final",argv[1])>=(int)sizeof path) return 2;
    final=fopen(path,"rb");
    if(!trace || !initial || !final) { perror("open trace"); return 2; }
    if(!fgets(line,sizeof line,trace) ||
       strcmp(line,"source=mednafen-pce-fast-theron-callsite-v1\n")) goto fail;
    int active=0;
    while(fgets(line,sizeof line,trace)) {
        if(!strncmp(line,"begin ",6)) {
            unsigned frame,run,ret,p,cr,m[8];
            if(active || sscanf(line,"begin frame=%u run=%u ret=%x p=%x cr=%x "
              "mpr=%x,%x,%x,%x,%x,%x,%x,%x",&frame,&run,&ret,&p,&cr,&m[0],&m[1],
              &m[2],&m[3],&m[4],&m[5],&m[6],&m[7])!=13 ||
              run!=runs+1 || frame>10000000 || ret>65535 || p>255 || (p&8) ||
              cr>65535 || m[1]!=0xf8 || m[2]!=0x68 || m[5]!=0x70 ||
              (ret!=0xc800 && ret!=0xc871 && ret!=0xda3a && ret!=0xda42 && ret!=0xdac7))
                goto fail;
            uint8_t mpr[8];
            for(unsigned i=0;i<8;++i) {
                if(m[i]>255) goto fail;
                mpr[i]=(uint8_t)m[i];
            }
            memset(allowed,0,sizeof allowed);
            allowed[0xf8]=allowed[0x68]=allowed[mpr[ret>>13u]]=1;
            if(fread(physical[0xf8],1,8192,initial)!=8192 ||
               fread(physical[0x68],1,8192,initial)!=8192 ||
               fread(physical[mpr[ret>>13u]],1,8192,initial)!=8192) goto fail;
            theron_v1_vdc_device_init(&device);
            if(fread(device.vram,1,sizeof device.vram,initial)!=sizeof device.vram) goto fail;
            device.ports.registers[5]=(uint16_t)cr;
            theron_v1_vdc_device_set_vwr_observer(&device,commit,NULL);
            TheronV1BitmapMappedBus mapping; TheronV1BitmapBlockBus bus;
            TheronV1BitmapCallsite state={0};
            count=commits=0; invalid=0;
            if(!theron_v1_bitmap_mapped_bus(&mapping,mpr,NULL,read_byte,write_byte,&bus) ||
               !theron_v1_bitmap_callsite_start(&state,&mapping,(uint16_t)ret,false,false))
                goto fail;
            while(!state.done)
                if(!theron_v1_bitmap_callsite_step(&state,&device) || invalid) goto fail;
            if(state.next_pc!=(uint16_t)(ret+6u) || state.accumulator!=6 ||
               count!=state.tile_limit*16u) goto fail;
            active=1; ++runs;
        } else if(!strncmp(line,"commit ",7)) {
            unsigned pc,address,word;
            if(!active || sscanf(line,"commit pc=%x address=%x word=%x",&pc,&address,&word)!=3 ||
               pc!=0xb9fc || commits>=count || addresses[commits]!=address ||
               words[commits]!=word) goto fail;
            ++commits; ++total;
        } else if(!strncmp(line,"end ",4)) {
            unsigned complete;
            if(!active || sscanf(line,"end complete=%u",&complete)!=1 || complete!=1 ||
               commits!=count || fread(final_ram,1,sizeof final_ram,final)!=sizeof final_ram ||
               fread(final_vram,1,sizeof final_vram,final)!=sizeof final_vram ||
               memcmp(final_ram+1,physical[0xf8]+1,4) ||
               memcmp(final_ram+0xa7,physical[0xf8]+0xa7,21) ||
               memcmp(final_ram+0xf2c,physical[0xf8]+0xf2c,21) ||
               memcmp(final_vram,device.vram,sizeof final_vram)) goto fail;
            active=0;
        } else goto fail;
    }
    if(ferror(trace) || active || !runs || !total || fgetc(initial)!=EOF ||
       fgetc(final)!=EOF || ferror(initial) || ferror(final)) goto fail;
    fclose(trace); fclose(initial); fclose(final);
    printf("PASS: %u complete call sites, %u VWR commits and final VRAM\n",runs,total);
    return 0;
fail:
    fprintf(stderr,"Invalid or mismatched callsite trace at run %u commit %u/%u: %s",
            runs,commits,count,line);
    fclose(trace); fclose(initial); fclose(final); return 1;
}
