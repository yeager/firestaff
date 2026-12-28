#include "csb_v22_ceiling_pbr.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    enum { S=256, N=S*S*4 };
    uint8_t *a=malloc(N*3), *b=malloc(N*3);
    int varied=0, slopes=0, rough_min=255, rough_max=0;
    if (!a || !b) return 1;
    memset(a,0x5a,N*3);
    if (csb_v22_ceiling_pbr_build(255,a,a+N,a+2*N,N) ||
        csb_v22_ceiling_pbr_build(S,a,a+N,a+2*N,N-1) ||
        csb_v22_ceiling_pbr_build(S,a,a,a+2*N,N)) return 1;
    for (int i=0;i<N*3;++i) if (a[i]!=0x5a) return 1;
    if (!csb_v22_ceiling_pbr_build(S,a,a+N,a+2*N,N) ||
        !csb_v22_ceiling_pbr_build(S,b,b+N,b+2*N,N) ||
        memcmp(a,b,N*3)) return 1;
    for (int i=0;i<S*S;++i) {
        const uint8_t *c=a+i*4,*n=a+N+i*4,*o=a+2*N+i*4;
        varied += abs((int)c[1]-a[1])>4;
        slopes += abs((int)n[0]-128)>3 || abs((int)n[1]-128)>3;
        if (o[1]<rough_min) rough_min=o[1];
        if (o[1]>rough_max) rough_max=o[1];
        if (c[3]!=255 || n[3]!=255 || o[2]!=0 || o[3]!=255 ||
            n[2]<190 || o[0]<160) {
            fprintf(stderr,"invalid pixel %d normal=%u occlusion=%u\n",i,n[2],o[0]);
            return 1;
        }
    }
    if (varied<S*S/4 || slopes<S*S/4 || rough_max-rough_min<5) {
        fprintf(stderr,"varied=%d slopes=%d rough=%d..%d\n",varied,slopes,rough_min,rough_max);
        return 1;
    }
    printf("CSB ceiling PBR: varied=%d slopes=%d roughness=%d..%d deterministic=yes\n",
           varied,slopes,rough_min,rough_max);
    free(a); free(b); return 0;
}
