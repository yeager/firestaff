#include "theron_v1_scene_record_stream.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint32_t hash; uint16_t length; uint8_t lines, fits; } Expected;
/* Independently computed from the authenticated track's source tables. */
static const Expected jp[17]={
    {0x19e7d920u,56,7,1},{0xc4a5b540u,72,7,1},{0x278e1260u,67,7,1},{0x1712a434u,68,7,1},
    {0x443f8c7au,64,7,1},{0x01d7c555u,73,7,1},{0xea12cdb4u,73,7,1},{0x23bc8ce5u,68,7,1},
    {0x77f52a21u,37,1,0},{0x5a493a6cu,31,3,0},{0xe410dfe0u,41,1,0},{0xf7202887u,39,1,0},
    {0x9bc60ee6u,23,3,1},{0x75cf4c4eu,35,3,0},{0x3efdb4d6u,40,3,0},{0x51274bf4u,43,3,0},
    {0x11a7d809u,26,2,0}
};
static const Expected us[17]={
    {0x348cf66au,55,6,1},{0xc779bdcau,71,6,1},{0xc266a02au,66,6,1},{0xbf973b76u,67,6,1},
    {0x102275d4u,63,6,1},{0x46db0e7du,72,6,1},{0x55b65bf6u,72,6,1},{0xfd2222adu,67,6,1},
    {0xbaab8eb0u,66,3,0},{0x0aea41b5u,36,2,0},{0x71e94bf6u,48,2,0},{0xc77f08f0u,35,2,0},
    {0x38bee679u,23,1,0},{0xcea93a31u,31,5,1},{0x279fd699u,62,5,0},{0x9bc0e0d3u,42,6,0},
    {0xf6d6c5afu,57,4,0}
};
static void check(const char *path,const char *md5,bool is_jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    TheronV1SceneRecordStreams result,original;
    memset(&result,0xa5,sizeof result); original=result;
    bool ok=is_jp ? theron_v1_scene_record_streams_read_jp(raw,(size_t)len,md5,&result) :
                    theron_v1_scene_record_streams_read_us(raw,(size_t)len,md5,&result);
    assert(ok && result.ready);
    bool bad=is_jp ? theron_v1_scene_record_streams_read_jp(raw,(size_t)len,"invalid",&original) :
                     theron_v1_scene_record_streams_read_us(raw,(size_t)len,"invalid",&original);
    assert(!bad);
    free(raw);
    const Expected *expected=is_jp ? jp : us;
    for (unsigned i=0;i<17u;++i) {
        assert(result.valid[i] && result.length[i]==expected[i].length);
        assert(result.newlines[i]==expected[i].lines && result.first_three_fit[i]==expected[i].fits);
        assert(!result.bytes[i][result.length[i]] && !result.bytes[i][result.length[i]+1u]);
        uint32_t hash=2166136261u;
        for (unsigned n=0;n<result.length[i];++n) hash=(hash^result.bytes[i][n])*16777619u;
        assert(hash==expected[i].hash);
    }
    printf("PASS: 17 authenticated %s source streams\n",is_jp ? "JP" : "US");
}
int main(int argc,char **argv)
{
    if (argc!=9) return 77;
    check(argv[1],argv[2],true); check(argv[3],argv[4],true);
    check(argv[5],argv[6],false); check(argv[7],argv[8],false);
    return 0;
}
