#include "graphics_dat_snd3_loader_v1.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);return 1;}}while(0)
int main(void)
{
    unsigned char output;
    /* Exhaustive table oracle uses the original 8086 SAR semantics written
     * as unsigned bits/sign extension, independently of implementation. */
    for(int volume=-1;volume<=3;volume++)for(unsigned byte=0;byte<256;byte++) {
        unsigned bits=(byte+128)&255, shift=(unsigned)(3-volume);
        unsigned shifted=bits>>shift;
        if((bits&128)&&shift)shifted|=(255u<<(8-shift))&255;
        unsigned expected=(shifted+128)&255;
        CHECK(V1_GraphicsSnd3_SoundBlasterByte((unsigned char)byte,volume,&output)&&output==expected);
    }
    CHECK(V1_GraphicsSnd3_SoundBlasterByte(127,-1,&output)&&output==127); /* negative floor, not zero */
    CHECK(V1_GraphicsSnd3_SoundBlasterByte(255,-1,&output)&&output==135);
    CHECK(!V1_GraphicsSnd3_SoundBlasterByte(255,-2,&output)&&!V1_GraphicsSnd3_SoundBlasterByte(255,4,&output));
    unsigned char bytes[]={0,127,128,255}; V1_GraphicsSnd3View source={bytes,4};
    float samples[15];size_t count;
    CHECK(V1_GraphicsSnd3_RenderSoundBlasterPcm(&source,-1,samples,15,&count)&&count==15);
    CHECK(samples[0]==-0.0625f&&samples[14]==0.0546875f);
    CHECK(!V1_GraphicsSnd3_RenderSoundBlasterPcm(&source,-1,samples,14,&count)&&count==0);
    unsigned char bank[5714];memset(bank,0,sizeof(bank));bank[0]=1;bank[1]=128;bank[2]=201;bank[3]=2;
    bank[4+2*685]=6;bank[5708]=0;bank[5709]=4;memcpy(bank+5710,bytes,4);
    V1_GraphicsSnd3View view;
    CHECK(V1_GraphicsSnd3_BorrowItemFromMemory(bank,sizeof(bank),685,&view)&&view.count==4&&view.samples==bank+5710);
    CHECK(!V1_GraphicsSnd3_BorrowItemFromMemory(bank,sizeof(bank)-1,685,&view)&&!view.samples);
    CHECK(!V1_GraphicsSnd3_BorrowItemFromMemory(bank,sizeof(bank),999,&view));
    bank[5709]=7;CHECK(!V1_GraphicsSnd3_BorrowItemFromMemory(bank,sizeof(bank),685,&view));
    puts("PASS PC34 resident payload bounds, 1280 byte/volume cases, pre-resample quantization");return 0;
}
