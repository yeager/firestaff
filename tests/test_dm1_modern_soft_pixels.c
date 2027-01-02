/* Original pixels without a model get smooth outlines over the scene. */
#include "dm1_modern_soft_pixels.h"

#include <stdio.h>
#include <string.h>

enum { S=6, W=224*S, H=136*S };
static uint8_t canvas[W*H*4],kinds[224*136],colors[224*136][3];

static int at(int x,int y,int c){return canvas[(y*W+x)*4+c];}

static int draw(void)
{
    memset(canvas,40,sizeof(canvas));
    return dm1_modern_soft_pixels_draw(canvas,W*4,S,kinds,(const uint8_t (*)[3])colors);
}

int main(void)
{
    int bad=0;
    /* A block with one diagonal side, and speckles of a close color. */
    for(int y=20;y<60;y++)for(int x=20;x<20+y;x++){
        int i=y*224+x;
        kinds[i]=DM1_SOFT_SHAPE;
        memset(colors[i],(x+y)&1?120:140,3);
    }
    kinds[100*224+100]=DM1_SOFT_SPARK;colors[100*224+100][2]=255;
    if(draw()<=0)return 1;
    /* The diagonal must not step in blocks of S pixels. */
    int least=W,most=-W;
    for(int y=30*S;y<50*S;y++){
        int x=y+24*S;
        while(x>0 && at(x,y,0)<85)x--;
        if(x-y<least)least=x-y;
        if(x-y>most)most=x-y;
    }
    if(most-least>2){fprintf(stderr,"edge strays %d pixels\n",most-least);bad=1;}
    int low=255,high=0;
    for(int y=40*S;y<44*S;y++)for(int x=30*S;x<34*S;x++){
        if(at(x,y,0)<low)low=at(x,y,0);
        if(at(x,y,0)>high)high=at(x,y,0);
    }
    if(low<122 || high>138){fprintf(stderr,"speckles remain: %d..%d\n",low,high);bad=1;}
    /* A spark adds light, fades out and leaves the rest of the scene. */
    if(at(100*S+3,100*S+3,2)<200 || at(100*S+3,102*S+3,2)>at(100*S+3,101*S+3,2) ||
       at(110*S,100*S,2)!=40 || at(200*S,10*S,0)!=40){fputs("spark\n",stderr);bad=1;}
    /* The same page costs nothing, a changed one is drawn again. */
    if(draw()!=0){fputs("no cache\n",stderr);bad=1;}
    colors[40*224+30][0]=0;
    if(draw()<=0){fputs("stale cache\n",stderr);bad=1;}
    memset(kinds,0,sizeof(kinds));
    draw();
    for(int i=0;i<W*H*4;i++)if(canvas[i]!=40){fputs("scene changed\n",stderr);return 1;}
    /* A row of single dots, two apart, becomes one thread of light. A block
     * turns white in the middle, and the scene far away stays as it was. */
    for(int i=0;i<12;i++)kinds[(40+2*i)*224+40+i]=DM1_SOFT_BOLT;
    for(int i=0;i<36;i++)kinds[(80+i/6)*224+80+i%6]=DM1_SOFT_BOLT;
    memset(colors,0,sizeof(colors));
    for(int i=0;i<224*136;i++)colors[i][0]=colors[i][1]=255;
    draw();
    low=255;
    for(int y=46*S;y<58*S;y++){
        const int x=(int)((y/(float)S-40.5f)*0.5f*S+40.5f*S);
        if(at(x,y,0)<low)low=at(x,y,0);
    }
    if(low<70 || at(83*S,83*S,2)<200 || at(45*S,60*S,0)!=40 || at(40*S,43*S,2)>90){
        fprintf(stderr,"lightning: thread %d, block %d\n",low,at(83*S,83*S,2));bad=1;}
    memset(kinds,0,sizeof(kinds));
    /* The sparks of a field hang in a mist that reaches past their rectangle,
     * goes on to the edge of the view and never turns into plain light. */
    memset(colors,0,sizeof(colors));
    for(int y=40;y<90;y++)for(int x=0;x<60;x++)if((x*7+y*3)%11==0){
        kinds[y*224+x]=DM1_SOFT_SPARK;colors[y*224+x][2]=255;
    }
    draw();
    const int inside=at(30*S+1,65*S+1,2),past=at(64*S,65*S,2);
    if(past<45 || past>=inside || inside>240 || at(2,65*S+1,2)<60 || at(90*S,65*S,2)!=40 ||
       at(64*S,65*S,0)!=40 || at(64*S,65*S,3)!=40){
        fprintf(stderr,"mist: %d inside, %d past the edge\n",inside,past);bad=1;}
    memset(kinds,0,sizeof(kinds));
    /* CSB Modern enlarges single bitmaps with the same shapes. */
    static uint8_t icon[16*16*4],large[16*S*16*S*4];
    for(int i=0;i<256;i++){icon[i*4]=200;icon[i*4+3]=i%16<=i/16?255:0;}
    if(dm1_modern_soft_bitmap(icon,225,16,S,large) || !dm1_modern_soft_bitmap(icon,16,16,S,large))return 1;
    least=W;most=-W;
    for(int y=4*S;y<12*S;y++){
        int x=16*S-1;
        while(x>0 && large[(y*16*S+x)*4+3]<128)x--;
        if(x-y<least)least=x-y;
        if(x-y>most)most=x-y;
    }
    if(most-least>2 || large[(15*S*16*S+S)*4]!=200){fputs("bitmap\n",stderr);bad=1;}
    if(!bad)puts("soft pixels: ok");
    return bad;
}
