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
    /* A lock with bare wall above and below it, a plate with a white edge and
     * a lone piece of a joint. */
    static uint8_t art[224*136*4],cover[224*136];
    for(int y=30;y<60;y++)for(int x=98;x<126;x++){
        const int lock=y>=36&&y<50,strip=x>=110&&x<114;
        if(!lock && !strip)continue;
        uint8_t *p=art+(y*224+x)*4;
        p[0]=lock?146:182;p[1]=lock?73:182;p[2]=lock?0:182;p[3]=255;
    }
    for(int y=70;y<82;y++)for(int x=100;x<122;x++)if(x<103 || x>=119 || (y>74 && y<78 && x>108 && x<112))
        {uint8_t *p=art+(y*224+x)*4;p[0]=p[1]=p[2]=x<101||x>120?255:182;p[3]=255;}
    for(int y=70;y<82;y++)for(int x=160;x<163;x++)
        {uint8_t *p=art+(y*224+x)*4;p[0]=p[1]=p[2]=x==160?255:182;p[3]=255;}
    dm1_modern_joint_covers(art,cover);
    if(!cover[32*224+111] || !cover[55*224+113] || cover[40*224+111] || cover[32*224+109]){
        fprintf(stderr,"strip beside the lock\n");bad=1;}
    if(cover[73*224+101] || cover[73*224+120]){fprintf(stderr,"edge of the plate removed\n");bad=1;}
    if(!cover[73*224+160] || !cover[73*224+162]){fprintf(stderr,"lone joint stays\n");bad=1;}
    /* Five pixels of bare wall with specks above a gem, and the shaded foot of
     * a hook, also five pixels wide. */
    static const uint8_t foot[5]={146,73,73,73,109};
    memset(art,0,sizeof(art));
    for(int y=37;y<42;y++)for(int x=0;x<5;x++)for(int c=0;c<4;c++){
        art[(y*224+109+x)*4+c]=c==3?255:x==y-37?146:182;
        art[((y+50)*224+110+x)*4+c]=c==3?255:foot[x];
    }
    dm1_modern_joint_covers(art,cover);
    if(!cover[38*224+111] || !cover[41*224+113]){fprintf(stderr,"strip above the gem\n");bad=1;}
    if(cover[88*224+112]){fprintf(stderr,"foot of the hook removed\n");bad=1;}
    /* A black lock with one row of bare wall below it, and a mask with a gap. */
    static uint8_t closed[224*136];
    memset(art,0,sizeof(art));
    for(int y=30;y<41;y++)for(int x=98;x<126;x++){
        uint8_t *p=art+(y*224+x)*4;
        if(y==40 && (x<110 || x>=114))continue;
        p[0]=p[1]=p[2]=y==40?182:0;p[3]=255;
    }
    dm1_modern_joint_covers(art,cover);
    if(!cover[40*224+111] || cover[39*224+111]){fprintf(stderr,"one row below the lock\n");bad=1;}
    for(int y=70;y<90;y++)for(int x=60;x<100;x++)if(y!=80 || x<64){
        uint8_t *p=art+(y*224+x)*4;p[0]=p[1]=p[2]=y<80?100:140;p[3]=255;}
    dm1_modern_close_joint(art,closed);
    if(!closed[80*224+80] || art[(80*224+80)*4]!=126 || art[(79*224+80)*4]!=113 || art[(80*224+80)*4+3]!=255 ||
       closed[80*224+62] || closed[60*224+80] || closed[41*224+111]){fprintf(stderr,"gap in the mask\n");bad=1;}
    /* A stone lock: cracks over its upper edge, dashes down its left side. */
    memset(art,0,sizeof(art));
    for(int x=60;x<90;x++){
        uint8_t *p=art+(40*224+x)*4;p[0]=p[1]=p[2]=x==70?255:136;p[3]=255;
        if(x==70)memcpy(p-224*4,p,4);
    }
    for(int y=41;y<60;y++)if(y%4){
        uint8_t *p=art+(y*224+60)*4;p[0]=p[1]=p[2]=y%4==1?136:255;p[3]=255;}
    memcpy(cover,art,sizeof(cover));
    dm1_modern_mend_plate(art,224,136,24);
    if(memcmp(cover,art,sizeof(cover))){fprintf(stderr,"other fitting mended\n");bad=1;}
    dm1_modern_mend_plate(art,224,136,22);
    if(art[(39*224+70)*4+3] || art[(40*224+70)*4]!=136){fprintf(stderr,"cracks stay\n");bad=1;}
    if(!art[(44*224+60)*4+3] || art[(44*224+60)*4]!=art[(46*224+60)*4] || art[(39*224+60)*4+3] ||
       art[(60*224+60)*4+3]){fprintf(stderr,"side of the lock\n");bad=1;}
    /* A hidden switch on a piece of painted wall with a joint through it. */
    static const char drawing[4][13]={"666664466666","..864.8468..","..6486468...","....466....."};
    memset(art,0,sizeof(art));
    for(int y=0;y<4;y++)for(int x=0;x<12;x++){
        const char c=drawing[y][x];uint8_t *p=art+((40+y)*224+60+x)*4;
        p[0]=p[1]=p[2]=c=='.'?182:c=='8'?146:c=='6'?109:73;p[3]=255;
    }
    dm1_modern_mend_plate(art,224,136,14);
    for(int y=0;y<4;y++)for(int x=0;x<12;x++){
        static const char left[4][13]={"     ##     ","   ##oo##   ","  ##o###    ","    ###     "};
        const uint8_t *p=art+((40+y)*224+60+x)*4;
        const int want=left[y][x]==' '?0:left[y][x]=='#'?30:200;
        if(want?(p[0]!=want || !p[3]):p[3]!=0){fprintf(stderr,"switch at %d %d: %d\n",x,y,p[0]);bad=1;}
    }
    /* A brass slot with a white and a red edge line around a black slit, and
     * a bronze button in a dark hole. A stone lock has no metal. */
    memset(art,0,sizeof(art));
    for(int y=0;y<8;y++)for(int x=0;x<8;x++){
        uint8_t *p=art+((40+y)*224+60+x)*4;
        p[0]=255;p[1]=y==7?0:255;p[2]=y==0?255:0;p[3]=255;
        if(x==4 && y>1 && y<6)p[0]=p[1]=p[2]=0;
    }
    if(!dm1_modern_plain_metal(art,224,136)){fprintf(stderr,"brass not seen\n");bad=1;}
    for(int y=0;y<8;y+=7){
        const uint8_t *p=art+((40+y)*224+62)*4;
        if(p[0]<p[1] || p[1]<p[2]+48 || p[1]*2<p[0]){fprintf(stderr,"painted edge at %d\n",y);bad=1;}
    }
    if(art[(44*224+64)*4]){fprintf(stderr,"slit filled\n");bad=1;}
    memset(art,0,sizeof(art));
    for(int y=0;y<9;y++)for(int x=0;x<9;x++){
        uint8_t *p=art+((40+y)*224+60+x)*4;
        const int metal=x>2 && x<6 && y>2 && y<6;
        p[0]=metal?146:109;p[1]=metal?73:109;p[2]=metal?0:109;p[3]=255;
    }
    if(!dm1_modern_plain_metal(art,224,136) || art[(40*224+60)*4+2]!=109){fprintf(stderr,"hole of the button\n");bad=1;}
    for(int i=0;i<224*136;i++)if(art[i*4+3])art[i*4]=art[i*4+1]=art[i*4+2]=146;
    if(dm1_modern_plain_metal(art,224,136)){fprintf(stderr,"stone taken for metal\n");bad=1;}
    /* A turquoise lock: its patches and ragged frame go, the keyhole stays. */
    memset(art,0,sizeof(art));
    for(int y=0;y<16;y++)for(int x=0;x<28;x++){
        uint8_t *p=art+((40+y)*224+60+x)*4;
        const int frame=x==0 || x==27 || y==0 || y==15,hole=x==13 && y>4 && y<11;
        p[0]=frame?255:0;p[1]=frame?255:hole?0:(x+y)%5?219:0;p[2]=frame?255:hole?0:255;p[3]=255;
    }
    if(dm1_modern_plain_metal(art,224,136) || !dm1_modern_turquoise_plate(art,224,136) ||
       art[(40*224+70)*4+3] || art[(47*224+73)*4+2]>24){fprintf(stderr,"turquoise lock\n");bad=1;}
    for(int y=1;y<15;y++)for(int x=1;x<27;x++){
        const uint8_t *p=art+((40+y)*224+60+x)*4;
        if(!p[3] || (p[2]>24 && p[1]*4<p[2]*3)){fprintf(stderr,"turquoise at %d %d\n",x,y);bad=1;}
    }
    for(int i=0;i<224*136;i++)if(art[i*4+3])art[i*4]=art[i*4+1]=art[i*4+2]=146;
    if(dm1_modern_turquoise_plate(art,224,136)){fprintf(stderr,"stone taken for turquoise\n");bad=1;}
    /* A stone lock with an open lower edge becomes one slab with a keyhole. */
    memset(art,0,sizeof(art));
    for(int y=0;y<18;y++)for(int x=0;x<30;x++){
        uint8_t *p=art+((40+y)*224+60+x)*4;
        const int frame=x<3 || x>26 || y<3,hole=x==13 && y>5 && y<12;
        if(!frame && !hole)continue;
        p[0]=p[1]=p[2]=hole?0:x==1 || x==28 || y==1?109:255;p[3]=255;
    }
    dm1_modern_stone_lock(art,224,136);
    for(int y=0;y<18;y++)for(int x=0;x<30;x++){
        const uint8_t *p=art+((40+y)*224+60+x)*4;
        const int hole=x==13 && y>5 && y<12,out=x<1 || x>28;
        if(out?p[3]!=0:!p[3] || p[0]!=(hole?0:180)){fprintf(stderr,"stone lock at %d %d\n",x,y);bad=1;}
    }
    if(!bad)puts("modern marks: ok");
    return bad;
}
