/* Wall fittings and texts of the wide side views. */
#include "dm1_modern_side_marks.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { SCALE=2, WIDTH=712*SCALE, HEIGHT=200*SCALE };
static uint8_t canvas[WIDTH*HEIGHT*4],pages[2][224*136],palette[32][3];
static uint16_t linear[WIDTH*HEIGHT*4];
static Dm1ModernSideColumn columns[WIDTH];

#define CHECK(x) do { if(!(x)){fprintf(stderr,"line %d: %s\n",__LINE__,#x);return 1;} } while(0)

static uint8_t *pixel(int x,int y){return canvas+(y*WIDTH+x)*4;}

static void clear(void)
{
    for(int i=0;i<WIDTH*HEIGHT;i++){
        canvas[i*4]=60;canvas[i*4+1]=50;canvas[i*4+2]=40;canvas[i*4+3]=0;
    }
    memset(linear,0,sizeof(linear));
}

int main(void)
{
    palette[17][0]=200;                          /* A red fitting. */
    memset(palette[31],255,3);
    memset(pages,255,sizeof(pages));
    for(int y=50;y<70;y++)for(int x=92;x<132;x++){
        pages[0][y*224+x]=17;
        pages[1][y*224+x]=0x80u|16u;             /* A dark text. */
    }
    for(int x=0;x<WIDTH;x++)columns[x].page=-1;
    /* A wall ahead at its own distance covers 160 source pixels. */
    for(int x=0;x<160*SCALE;x++){
        columns[x].depth=1.8125f;
        columns[x].along=(x+0.5f)/(160*SCALE);
        columns[x].page=0;
    }
    clear();
    pixel(162,186)[3]=6;                         /* A creature in front. */
    dm1_modern_side_marks_draw(canvas,SCALE,0,196*SCALE,columns,
        (const uint8_t (*)[224*136])pages,(const uint8_t (*)[3])palette,linear,1.0f);
    /* Page x 112 and y 60 lie at column 80 and line 93. */
    CHECK(pixel(160,186)[0]>100 && pixel(160,186)[1]<20);
    CHECK(linear[(186*WIDTH+160)*4]>0 && linear[(186*WIDTH+160)*4+3]==0x3c00u);
    CHECK(pixel(162,186)[0]==60 && pixel(162,186)[1]==50 && pixel(162,186)[3]==6);
    CHECK(pixel(20,186)[0]==60 && pixel(160,120)[0]==60 && pixel(160,320)[0]==60);
    CHECK(!linear[(186*WIDTH+20)*4]);

    /* Twice as far away the fitting is half as high. */
    clear();
    for(int x=0;x<160*SCALE;x++)columns[x].depth=3.625f;
    dm1_modern_side_marks_draw(canvas,SCALE,0,196*SCALE,columns,
        (const uint8_t (*)[224*136])pages,(const uint8_t (*)[3])palette,NULL,1.0f);
    int lines=0;
    for(int y=0;y<HEIGHT;y++)lines+=pixel(160,y)[0]>100;
    CHECK(lines>=17 && lines<=23);

    clear();
    for(int x=0;x<160*SCALE;x++){columns[x].depth=1.8125f;columns[x].page=1;}
    dm1_modern_side_marks_draw(canvas,SCALE,0,196*SCALE,columns,
        (const uint8_t (*)[224*136])pages,(const uint8_t (*)[3])palette,NULL,1.0f);
    CHECK(pixel(160,186)[0]<20 && pixel(20,186)[0]==60);
    puts("side marks ok");
    return 0;
}
