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
    memset(palette[18],220,3);                   /* Steel. */
    palette[19][0]=palette[19][1]=240;           /* A yellow plate. */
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
    /* A red plate on the square ahead of the lane to the left. */
    static Dm1ModernSideFloor floor;
    memset(pages,255,sizeof(pages));
    for(int y=92;y<112;y++)for(int x=80;x<144;x++)pages[0][y*224+x]=17;
    memset(floor.page,-1,sizeof(floor.page));
    floor.center=356.0f;floor.focal=290.0f;floor.back=1.3125f;
    floor.page[1][DM1_SIDE_FLOOR_LANES-1]=0;
    clear();
    for(int i=0;i<WIDTH*HEIGHT;i++)canvas[i*4+3]=1;
    for(int x=0;x<WIDTH;x++)columns[x].depth=9.0f;
    pixel(480,268)[3]=6;
    dm1_modern_side_floor_draw(canvas,SCALE,0,WIDTH,columns,&floor,
        (const uint8_t (*)[224*136])pages,(const uint8_t (*)[3])palette,linear,1.0f);
    int plate=0,outside=0;
    for(int y=0;y<HEIGHT;y++)for(int x=0;x<WIDTH;x++)if(pixel(x,y)[1]<20){
        plate++;
        outside+=y<120*SCALE || x<120*SCALE || x>320*SCALE;
    }
    /* Its size stays that of the page. */
    CHECK(plate>1000*SCALE*SCALE && plate<1600*SCALE*SCALE && !outside);
    /* A wall before it, or another material, hides it. */
    clear();
    for(int i=0;i<WIDTH*HEIGHT;i++)canvas[i*4+3]=1;
    for(int x=0;x<WIDTH;x++)columns[x].depth=1.5f;
    dm1_modern_side_floor_draw(canvas,SCALE,0,WIDTH,columns,&floor,
        (const uint8_t (*)[224*136])pages,(const uint8_t (*)[3])palette,NULL,1.0f);
    for(int i=0;i<WIDTH*HEIGHT;i++)CHECK(canvas[i*4+1]==50);

    /* A field stays between floor and ceiling and never stands still. */
    static uint8_t before[sizeof(canvas)];
    for(int x=0;x<WIDTH;x++)columns[x].page=-1;
    for(int x=0;x<160*SCALE;x++){
        columns[x].depth=1.8125f;columns[x].along=(x+0.5f)/(160*SCALE);columns[x].page=65;
    }
    clear();
    dm1_modern_side_field_draw(canvas,SCALE,0,WIDTH,columns,3.0f,NULL);
    memcpy(before,canvas,sizeof(canvas));
    int blue=0;
    for(int y=0;y<HEIGHT;y++)for(int x=0;x<WIDTH;x++){
        blue+=pixel(x,y)[2]>150;
        if(x>=160*SCALE || y<41*SCALE || y>=155*SCALE)CHECK(pixel(x,y)[2]==40);
    }
    CHECK(blue>300 && blue<160*111*SCALE*SCALE/4);
    clear();
    dm1_modern_side_field_draw(canvas,SCALE,0,WIDTH,columns,3.4f,NULL);
    CHECK(memcmp(before,canvas,sizeof(canvas)));
    /* A creature in front of the field hides it, one behind does not. */
    static uint8_t things[WIDTH*HEIGHT];
    for(int behind=0;behind<2;behind++){
        const Dm1ModernSideThing thing={40.0f,80.0f,60.0f,140.0f,behind?2.8f:1.0f};
        clear();
        for(int y=60*SCALE;y<140*SCALE;y++)for(int x=50*SCALE;x<70*SCALE;x++)pixel(x,y)[3]=6;
        pixel(100*SCALE,100*SCALE)[3]=6;             /* Not in the place of a thing. */
        for(int x=70*SCALE;x<92*SCALE;x++)pixel(x,110*SCALE)[3]=6; /* A limb out of its place. */
        dm1_modern_side_things_note(things,canvas,SCALE,0,WIDTH,&thing,1);
        CHECK(!things[100*SCALE*WIDTH+45*SCALE] && !things[100*SCALE*WIDTH+100*SCALE]);
        CHECK(things[100*SCALE*WIDTH+60*SCALE]==(behind?45:16));
        CHECK(things[110*SCALE*WIDTH+90*SCALE]==(behind?45:16) && !things[110*SCALE*WIDTH+93*SCALE]);
        static float nearest[224*136];
        dm1_modern_side_things_page(nearest,224,136,things,SCALE,0,33);
        CHECK(nearest[(100-33)*224+60]==(behind?45:16)/16.0f && !nearest[(100-33)*224+45]);
        dm1_modern_side_things_page(nearest,224,136,NULL,SCALE,0,33);
        CHECK(!nearest[(100-33)*224+60]);
        dm1_modern_side_field_draw(canvas,SCALE,0,WIDTH,columns,3.0f,things);
        int changed=0;
        for(int y=60*SCALE;y<140*SCALE;y++)for(int x=50*SCALE;x<70*SCALE;x++)
            changed+=pixel(x,y)[2]!=40;
        CHECK(behind?changed>1000:!changed);
        CHECK(pixel(45*SCALE,100*SCALE)[2]!=40);
    }
    /* Four squares ahead a field is faint, and after that it is gone. */
    for(int away=0;away<2;away++){
        for(int x=0;x<160*SCALE;x++)columns[x].depth=away?5.7f:4.8f;
        clear();
        dm1_modern_side_field_draw(canvas,SCALE,0,WIDTH,columns,3.0f,NULL);
        int changed=0,bright=0;
        for(int i=0;i<WIDTH*HEIGHT;i++){changed+=canvas[i*4+2]!=40;bright+=canvas[i*4+2]>225;}
        CHECK(away?!changed:bright<changed/100);
    }
    /* A door panel: 88 rows of 96 pixels with a hole in the middle. The door
     * square covers columns 0 to 160 at the depth of the wall ahead. */
    memset(pages[0],255,sizeof(pages[0]));
    for(int y=0;y<88;y++)for(int x=0;x<96;x++)
        if(x<40 || x>=56 || y<40 || y>=48)pages[0][y*224+x]=18;
    for(int x=0;x<WIDTH;x++)columns[x].page=-1;
    for(int x=0;x<160*SCALE;x++){
        columns[x].depth=1.8125f;
        columns[x].along=(x+0.5f)/(160*SCALE);
        columns[x].page=0;
    }
    for(int rising=0;rising<2;rising++)for(int open=0;open<2;open++){
        const Dm1ModernSideDoor door={open?0.5f:1.0f,(uint8_t)rising,1};
        clear();
        pixel(60,120)[3]=6;                      /* A creature in front. */
        dm1_modern_side_doors_draw(canvas,SCALE,0,196*SCALE,columns,&door,
            (const uint8_t (*)[224*136])pages,(const uint8_t (*)[3])palette,linear,1.0f,NULL);
        CHECK(pixel(60,120)[0]==60 && pixel(62,120)[0]>66);
        CHECK(pixel(30,120)[0]==60 && pixel(290,120)[0]==60);         /* Jambs. */
        CHECK((pixel(62,280)[0]>66)==(!open || !rising));            /* Below. */
        CHECK((pixel(140,120)[0]>66)==(!open || rising));            /* Middle. */
        if(!open)CHECK(pixel(160,196)[0]==60);                        /* Hole. */
        /* The bars cover a creature behind them. */
        memset(things,0,sizeof(things));
        clear();
        pixel(60,120)[3]=pixel(62,120)[3]=6;
        things[120*WIDTH+60]=16;things[120*WIDTH+62]=45;
        dm1_modern_side_doors_draw(canvas,SCALE,0,196*SCALE,columns,&door,
            (const uint8_t (*)[224*136])pages,(const uint8_t (*)[3])palette,linear,1.0f,things);
        CHECK(pixel(60,120)[0]==60 && pixel(62,120)[0]>66);
    }
    /* A solid panel only covers the leaf. */
    {
        const Dm1ModernSideDoor door={1.0f,1,0};
        clear();
        pixel(62,120)[3]=2;
        dm1_modern_side_doors_draw(canvas,SCALE,0,196*SCALE,columns,&door,
            (const uint8_t (*)[224*136])pages,(const uint8_t (*)[3])palette,NULL,1.0f,NULL);
        CHECK(pixel(62,120)[0]>66 && pixel(64,120)[0]==60);
    }

    /* A button stands on the right jamb of an open door as well, and the
     * middle of a wide panel takes the light of the stone around it. */
    {
        const Dm1ModernSideDoor door={0.0f,1,0,1};
        for(int y=0;y<DM1_MODERN_BUTTON_H;y++)for(int x=0;x<DM1_MODERN_BUTTON_W;x++)
            pages[0][y*224+DM1_MODERN_BUTTON_X+x]=17;
        clear();
        dm1_modern_side_doors_draw(canvas,SCALE,0,196*SCALE,columns,&door,
            (const uint8_t (*)[224*136])pages,(const uint8_t (*)[3])palette,linear,1.0f,NULL);
        int red=0,stone=0,first=HEIGHT,last=0;
        for(int y=0;y<HEIGHT;y++)for(int x=0;x<WIDTH;x++)if(pixel(x,y)[0]>100){
            /* The stone above an open doorway: a thin row in the wall. */
            if(y<60*SCALE){
                stone++;
                if(y<first)first=y;
                if(y>last)last=y;
                continue;
            }
            red++;
            CHECK(x>140*SCALE && x<160*SCALE && y>60*SCALE && y<100*SCALE);
        }
        CHECK(red>50*SCALE*SCALE && red<150*SCALE*SCALE);
        printf("lintel: %d pixels in %d rows\n",stone,last-first+1);
        CHECK(stone>100*SCALE && last-first<6*SCALE);

        const Dm1ModernSideDoor closed={1.0f,1,0,0};
        for(int y=0;y<88;y++)for(int x=0;x<96;x++)pages[0][y*224+x]=18;
        clear();
        for(int y=0;y<HEIGHT;y++)for(int x=20*SCALE;x<141*SCALE;x++)pixel(x,y)[3]=2;
        dm1_modern_side_doors_draw(canvas,SCALE,0,196*SCALE,columns,&closed,
            (const uint8_t (*)[224*136])pages,(const uint8_t (*)[3])palette,NULL,1.0f,NULL);
        const int edge=pixel(26*SCALE,90*SCALE)[0],middle=pixel(80*SCALE,90*SCALE)[0];
        CHECK(middle>66 && middle-edge<4 && edge-middle<4);
        /* A distant leaf goes into the dark with the stone. */
        const float depth=columns[80*SCALE].depth;
        for(int i=0;i<2;i++){
            columns[80*SCALE].depth=i?9.5f:6.8f;
            clear();
            for(int y=0;y<HEIGHT;y++)for(int x=20*SCALE;x<141*SCALE;x++)pixel(x,y)[3]=2;
            dm1_modern_side_doors_draw(canvas,SCALE,0,196*SCALE,columns,&closed,
                (const uint8_t (*)[224*136])pages,(const uint8_t (*)[3])palette,NULL,1.0f,NULL);
            const int dim=pixel(80*SCALE,80*SCALE)[0];
            CHECK(i?dim==0:dim>middle/2 && dim<middle*9/10);
        }
        columns[80*SCALE].depth=depth;
        /* A yellow plate is gold and its red rivet bronze. */
        for(int y=0;y<88;y++)for(int x=0;x<48;x++)
            pages[0][y*224+x]=x>=22 && x<26 && y>=42 && y<46?17:19;
        clear();
        for(int y=0;y<HEIGHT;y++)for(int x=20*SCALE;x<141*SCALE;x++)pixel(x,y)[3]=2;
        dm1_modern_side_doors_draw(canvas,SCALE,0,196*SCALE,columns,&closed,
            (const uint8_t (*)[224*136])pages,(const uint8_t (*)[3])palette,NULL,1.0f,NULL);
        int plate=0,rivet=0;
        for(int y=60*SCALE;y<140*SCALE;y++)for(int x=24*SCALE;x<78*SCALE;x++){
            const uint8_t *p=pixel(x,y);
            plate+=p[0]>100 && p[1]*100>p[0]*72 && p[1]*100<p[0]*82 && p[2]*100>p[0]*35 && p[2]*100<p[0]*48;
            rivet+=p[0]<90 && p[1]*2>p[0];
        }
        CHECK(plate>45*75*SCALE*SCALE && rivet>6*SCALE*SCALE && rivet<40*SCALE*SCALE);
    }

    /* The dark gray grain of a wooden panel becomes brown wood, and so does the
     * dark rim around a light gray lock. The lock and its hole stay gray. */
    {
        const Dm1ModernSideDoor closed={1.0f,1,0,0};
        static const uint8_t brown[3]={142,59,0},shade[3]={70,59,45},iron[3]={179,149,113};
        memcpy(palette[20],brown,3);memcpy(palette[21],shade,3);memcpy(palette[22],iron,3);
        for(int y=0;y<88;y++)for(int x=0;x<96;x++)
            pages[0][y*224+x]=x==47 && y==40?21:x>=40 && x<56 && y>=36 && y<52?22:
                x>=39 && x<57 && y>=35 && y<53?21:x%4==0?21:20;
        clear();
        for(int y=0;y<HEIGHT;y++)for(int x=20*SCALE;x<141*SCALE;x++)pixel(x,y)[3]=2;
        dm1_modern_side_doors_draw(canvas,SCALE,0,196*SCALE,columns,&closed,
            (const uint8_t (*)[224*136])pages,(const uint8_t (*)[3])palette,NULL,1.0f,NULL);
        int wood=0,gray=0,lock=0;
        for(int y=60*SCALE;y<75*SCALE;y++)for(int x=24*SCALE;x<136*SCALE;x++){
            const uint8_t *p=pixel(x,y);
            if(p[0]>p[2]*3)wood++;else gray++;
        }
        for(int y=94*SCALE;y<99*SCALE;y++)for(int x=76*SCALE;x<84*SCALE;x++)
            lock+=pixel(x,y)[0]<pixel(x,y)[2]*3/2;
        const uint8_t *rim=pixel((int)(69.2f*SCALE),97*SCALE);
        CHECK(rim[0]>rim[2]*5/2);
        CHECK(wood==15*112*SCALE*SCALE && !gray && lock==5*8*SCALE*SCALE);
        /* A black rim around the boards is no part of them. */
        for(int y=0;y<88;y++)for(int x=0;x<96;x++)
            pages[0][y*224+x]=x<1 || x>94 || y<1 || y>84?0:20;
        clear();
        for(int y=0;y<HEIGHT;y++)for(int x=20*SCALE;x<141*SCALE;x++)pixel(x,y)[3]=2;
        dm1_modern_side_doors_draw(canvas,SCALE,0,196*SCALE,columns,&closed,
            (const uint8_t (*)[224*136])pages,(const uint8_t (*)[3])palette,NULL,1.0f,NULL);
        int teeth=0,changed=0;
        for(int y=51*SCALE;y<HEIGHT;y++)for(int x=22*SCALE;x<138*SCALE;x++){
            const uint8_t *p=pixel(x,y);
            /* The leaf starts at line 51, below the joint of its lintel. */
            teeth+=p[0]<30;changed+=p[0]>p[2]*3;
        }
        printf("boards: %d pixels, %d black\n",changed,teeth);
        CHECK(changed>100*100*SCALE*SCALE && !teeth);
        /* A red stone in a gold lock stays red, with its brown shadow side.
         * A red rivet does not. */
        for(int y=0;y<88;y++)for(int x=0;x<96;x++)
            pages[0][y*224+x]=x==30 && y==45?17:x>=44 && x<48 && y>=42 && y<47?17:
                x>=48 && x<51 && y>=42 && y<47?20:x>=26 && x<70 && y>=36 && y<54?19:20;
        clear();
        for(int y=0;y<HEIGHT;y++)for(int x=20*SCALE;x<141*SCALE;x++)pixel(x,y)[3]=2;
        dm1_modern_side_doors_draw(canvas,SCALE,0,196*SCALE,columns,&closed,
            (const uint8_t (*)[224*136])pages,(const uint8_t (*)[3])palette,NULL,1.0f,NULL);
        int ruby=0;
        for(int y=51*SCALE;y<HEIGHT;y++)for(int x=22*SCALE;x<138*SCALE;x++){
            const uint8_t *p=pixel(x,y);
            ruby+=p[0]>45 && p[1]*4<p[0] && p[2]*4<p[0];
        }
        printf("stone: %d pixels\n",ruby/(SCALE*SCALE));
        CHECK(ruby>30*SCALE*SCALE && ruby<75*SCALE*SCALE);
        /* Crossed beams are darker than the same boards without them, and the
         * boards between them keep their color. */
        float lit[2][2]={{0}};
        for(int turn=0;turn<2;turn++){
            const Dm1ModernSideDoor door={1.0f,1,0,0,(uint8_t)turn};
            clear();
            for(int y=0;y<HEIGHT;y++)for(int x=20*SCALE;x<141*SCALE;x++)pixel(x,y)[3]=2;
            dm1_modern_side_doors_draw(canvas,SCALE,0,196*SCALE,columns,&door,
                (const uint8_t (*)[224*136])pages,(const uint8_t (*)[3])palette,NULL,1.0f,NULL);
            int first=HEIGHT,last=0;
            for(int y=0;y<HEIGHT;y++)if(pixel(80*SCALE,y)[0]>pixel(80*SCALE,y)[2]*3){
                if(y<first)first=y;
                last=y;
            }
            const float line=(last+1-first)/88.0f;
            for(int x=40*SCALE;x<120*SCALE;x++){
                for(int y=first+(int)(10*line);y<first+(int)(17*line);y++)lit[turn][0]+=pixel(x,y)[0];
                for(int y=first+(int)(2*line);y<first+(int)(6*line);y++)lit[turn][1]+=pixel(x,y)[0];
            }
        }
        printf("beams: %.2f of the boards, %.2f above\n",lit[1][0]/lit[0][0],lit[1][1]/lit[0][1]);
        CHECK(lit[1][0]<0.90f*lit[0][0] && lit[1][0]>0.60f*lit[0][0]);
        CHECK(lit[1][1]>0.98f*lit[0][1] && lit[1][1]<1.02f*lit[0][1]);
    }

    puts("side marks ok");
    return 0;
}
