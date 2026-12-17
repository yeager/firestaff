#include "theron_v1_cd_toc.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static TheronV1CdMedia *open_media(const char *p,const char *md5,int track) {
    FILE *f=fopen(p,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    unsigned char *b=malloc((size_t)n); assert(b);
    assert(fread(b,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1CdMedia *m=track==2 ? theron_v1_cd_media_open(b,(size_t)n,md5) :
        theron_v1_cd_media_open_track19(b,(size_t)n,md5);
    free(b); assert(m); return m;
}
int main(int argc,char **argv) {
    assert(argc==7 || argc==8);
    TheronV1CdMedia *m=open_media(argv[1],argv[2],2);
    TheronV1CdMedia *m19=open_media(argv[3],argv[4],19);
    if (argc==8) {
        assert(!strcmp(argv[5],"--reject"));
        TheronV1CdToc before,after;
        memset(&before,0xa5,sizeof before); after=before;
        assert(!theron_v1_cd_toc_resolve(argv[6],argv[7],m,m19,&after));
        assert(!memcmp(&before,&after,sizeof before));
        theron_v1_cd_media_close(m); theron_v1_cd_media_close(m19);
        puts("Malformed CUE rejected without output mutation"); return 0;
    }
    TheronV1CdToc toc={0},expected={0};
    FILE *f=fopen(argv[6],"r"); assert(f);
    assert(fscanf(f,"%u %u",&expected.count,&expected.leadout)==2);
    for (unsigned i=0;i<expected.count;i++) {
        unsigned n,c,l; assert(fscanf(f,"%u %u %u",&n,&c,&l)==3);
        expected.tracks[i]=(TheronV1CdTocTrack){(uint8_t)n,(uint8_t)c,l};
    }
    fclose(f);
    assert(theron_v1_cd_toc_resolve(argv[5],NULL,m,m19,&toc));
    printf("count %u leadout %u (expected %u)\n",toc.count,toc.leadout,expected.leadout);
    int ok=toc.count==expected.count && toc.leadout==expected.leadout;
    for (unsigned i=0;i<toc.count;i++) {
        printf("%02u %u %u expected %u\n",toc.tracks[i].number,
            toc.tracks[i].control,toc.tracks[i].start_lba,expected.tracks[i].start_lba);
        ok &= toc.tracks[i].number==expected.tracks[i].number &&
            toc.tracks[i].control==expected.tracks[i].control &&
            toc.tracks[i].start_lba==expected.tracks[i].start_lba;
    }
    theron_v1_cd_media_close(m); theron_v1_cd_media_close(m19);
    return ok ? 0 : 1;
}
