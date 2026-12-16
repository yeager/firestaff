#include "theron_v1_scene_initial_draw.h"
#include "theron_v1_track02.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_exact(const char *prefix, const char *suffix, void *out, size_t size)
{
    char path[4096];
    int n=snprintf(path,sizeof path,"%s.%s",prefix,suffix);
    if (n<0 || (size_t)n>=sizeof path) return 0;
    FILE *f=fopen(path,"rb");
    if (!f) return 0;
    int ok=fread(out,1,size,f)==size && fgetc(f)==EOF && !ferror(f);
    fclose(f);
    return ok;
}

static int write_file(const char *path, const void *data, size_t size)
{
    FILE *f=fopen(path,"wb");
    if (!f) return 0;
    int ok=fwrite(data,1,size,f)==size;
    return fclose(f)==0 && ok;
}

typedef struct {
    FILE *file;
    unsigned count;
    int failed;
} VwrSink;

static void observe(void *context, uint16_t address, uint16_t word)
{
    VwrSink *sink=context;
    uint8_t bytes[4]={(uint8_t)address,(uint8_t)(address>>8),
                      (uint8_t)word,(uint8_t)(word>>8)};
    if (fwrite(bytes,1,sizeof bytes,sink->file)!=sizeof bytes) sink->failed=1;
    ++sink->count;
}

int main(int argc, char **argv)
{
    if (argc!=6 ||
        (strcmp(argv[2],THERON_TRACK02_MD5_JP_BIN) &&
         strcmp(argv[2],THERON_TRACK02_MD5_JP_ISO))) {
        fprintf(stderr,"usage: %s TRACK JP_MD5 CAPTURE_PREFIX VWR_OUT VRAM_OUT\n",argv[0]);
        return 2;
    }
    int result=1;
    FILE *f=fopen(argv[1],"rb");
    uint8_t *raw=NULL, ram[8192];
    Theron_V1_VdcDevice *vdc=NULL;
    TheronV1SceneAssets *assets=NULL;
    VwrSink sink={0};
    if (!f || fseek(f,0,SEEK_END)) goto done;
    long length=ftell(f);
    if (length<=0 || length>128L*1024L*1024L || fseek(f,0,SEEK_SET)) goto done;
    raw=malloc((size_t)length);
    vdc=malloc(sizeof *vdc);
    assets=malloc(sizeof *assets);
    if (!raw || !vdc || !assets || fread(raw,1,(size_t)length,f)!=(size_t)length ||
        fgetc(f)!=EOF || ferror(f)) goto done;
    fclose(f); f=NULL;
    TheronV1CompactFont font;
    TheronV1SceneStageTextSource text;
    if (!theron_v1_scene_assets_read(raw,(size_t)length,argv[2],assets) ||
        !theron_v1_compact_font_read(raw,(size_t)length,argv[2],&font) ||
        !theron_v1_scene_stage_text_source_read(raw,(size_t)length,argv[2],&text) ||
        !read_exact(argv[3],"before.ram",ram,sizeof ram)) goto done;
    theron_v1_vdc_device_init(vdc);
    if (!read_exact(argv[3],"before.vram",vdc->vram,sizeof vdc->vram)) goto done;
    /* The authenticated capture's before.regs has CR=$00C8 and MWR=$005A. */
    vdc->ports.registers[5]=0xc8;
    vdc->ports.registers[9]=0x5a;
    if (ram[0xe39]!=0xff || ram[0xda]!=1 || ram[0x957]>=4) goto done;
    TheronV1SceneStageSlot slots[4];
    for (unsigned i=0;i<4;i++) {
        slots[i]=(TheronV1SceneStageSlot){ram[0x947+i],ram[0x95b+i],
            ram[0x96f+i],ram[0x977+i],ram[0x97b+i]};
    }
    uint8_t previous=ram[0xe39], flags[6];
    memcpy(flags,assets->neighbors.initial_flags,sizeof flags);
    sink.file=fopen(argv[4],"wb");
    if (!sink.file) goto done;
    theron_v1_vdc_device_set_vwr_observer(vdc,observe,&sink);
    if (!theron_v1_scene_initial_draw_with_text_to_vdc(vdc,assets,&font,&text,
            ram+0xd14,8,slots,ram[0xda],&previous,0,flags,ram[0x957],ram+0xcfb) ||
        sink.failed || sink.count!=3392u) goto done;
    if (fclose(sink.file)!=0) { sink.file=NULL; goto done; }
    sink.file=NULL;
    if (!write_file(argv[5],vdc->vram,sizeof vdc->vram)) goto done;
    result=0;
done:
    if (f) fclose(f);
    if (sink.file) fclose(sink.file);
    free(raw); free(vdc); free(assets);
    if (result) fprintf(stderr,"cold scene runner failed\n");
    return result;
}
