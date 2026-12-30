/* F0107 text and F0108 floor marks must stay visible on a Modern view. */
#include "dm1_modern_marks.h"

#include <stdio.h>
#include <string.h>

enum { SCALE=4, W=224*SCALE, H=136*SCALE };
static uint8_t rgba[W*(H+8)*4],page[224*136];
static uint16_t ids[W*H];

static int at(int x,int y){return rgba[((y*SCALE+2+8)*W+x*SCALE+2)*4+1];}

int main(void)
{
    uint8_t palette[256][3]={{0}};
    int bad=0;
    memset(palette[20],200,3);memset(palette[21],20,3);
    memset(rgba,120,sizeof(rgba));
    for(int y=40;y<44;y++)page[y*224+60]=DM1_MODERN_MARK_TEXT|21u;
    for(int y=40;y<44;y++)page[y*224+61]=DM1_MODERN_MARK_TEXT|20u;
    for(int y=100;y<110;y++)for(int x=100;x<130;x++)page[y*224+x]=DM1_MODERN_MARK_FLOOR|20u;
    for(int y=0;y<136;y++)page[y*224]=page[y*224+223]=DM1_MODERN_MARK_FLOOR|21u;
    /* A pixel beside the plate that must keep its value. */
    page[105*224+99]=DM1_MODERN_MARK_KEEP;
    /* A mesh in front of the right part of the plate. */
    for(int y=0;y<H;y++)for(int x=120*SCALE;x<140*SCALE;x++)ids[y*W+x]=6;
    dm1_modern_draw_marks(rgba,W,0,8,SCALE,page,palette,ids);
    if(at(60,41)>60 || at(61,41)<140){fprintf(stderr,"text %d %d\n",at(60,41),at(61,41));bad=1;}
    if(at(110,105)<150){fprintf(stderr,"plate %d\n",at(110,105));bad=1;}
    for(int k=0;k<SCALE*SCALE;k++)
        if(rgba[((105*SCALE+k/SCALE+8)*W+99*SCALE+k%SCALE)*4]!=120){fprintf(stderr,"kept pixel changed\n");bad=1;break;}
    if(at(125,105)!=120 || at(70,70)!=120){fprintf(stderr,"mesh or bare wall changed\n");bad=1;}
    for(int i=0;i<W*8*4;i++)if(rgba[i]!=120){fprintf(stderr,"wrote above the view\n");return 1;}
    if(!bad)puts("modern marks: ok");
    return bad;
}
