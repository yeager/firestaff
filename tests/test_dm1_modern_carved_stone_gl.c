/* Carved stone on a synthetic PC34 D1C wall. Uses no original media. */
#include "dm1_modern_fittings.h"
#include "dm1_modern_body_place.h"
#include "dm1_modern_gl_adapter.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { S=4,W=224*S,H=136*S,N=W*H };
/* ReDMCSB DUNVIEW.C G0163 D1C frame. */
enum { LEFT=32,RIGHT=191,TOP=9,BOTTOM=119 };

static Dm1ModernGlAdapter adapter;
static Dm1ModernScene scene;
static uint8_t owner[224*136];

static int draw(float *hdr)
{
    static float depth[N],normal[N*3],velocity[N*2];
    static uint16_t ids[N];
    Dm1ModernCamera camera={0};
    Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,ids};
    camera.x=camera.previousX=5.5f;camera.z=camera.previousZ=5.5f;
    camera.fieldOfViewRadians=1.1f;
    return dm1_modern_gl_adapter_render(&adapter,&scene,&camera,1,&frame);
}

/* Mean light of one source row within the wall. */
static double row_level(const float *hdr,int row,double rgb[3])
{
    double sum=0;
    if(rgb)rgb[0]=rgb[1]=rgb[2]=0;
    for(int y=row*S;y<(row+1)*S;y++)for(int x=LEFT*S;x<(RIGHT+1)*S;x++)for(int c=0;c<3;c++){
        double v=hdr[(y*W+x)*3+c];
        if(!isfinite(v) || v<0)return -1;
        sum+=v;if(rgb)rgb[c]+=v;
    }
    return sum/(3.0*S*S*(RIGHT+1-LEFT));
}

/* The 32:9 bands have no source page. Look east along the left wall of a
 * room that touches the west edge of the map. */
enum { BW=712*2,BH=200*2,BL=196*2,BR=BL+320*2,FLOOR=1 };
static float bandDepth[BW*BH]; /* Cleared pixels keep the far limit of 64 cells. */
static int bands(float *hdr,uint16_t *ids,uint8_t *shown,float x0,int pit)
{
    static Dm1ModernScene work;
    static float normal[BW*BH*3],velocity[BW*BH*2];
    Dm1ModernCamera camera={0},wide;
    Dm1ModernFrame frame={BW,BH,hdr,bandDepth,normal,velocity,ids};
    dm1_modern_scene_init(&scene);
    scene.sourceSmoothSurfaces=1;scene.carvedStone=1;
    for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++){
        int open=x<7&&z>=5&&z<=10;
        if(!dm1_modern_scene_set_cell(&scene,x,z,!open,0))return 0;
    }
    if(pit==1)scene.sourceClass[7][4]=2;
    if(pit==2){
        /* Moss on the same square: pure green over its whole graphic. */
        static uint8_t page[224*DM1_MODERN_TEXT_H*4];
        for(int y=90;y<DM1_MODERN_TEXT_H-4;y++)for(int x=30;x<130;x++){
            page[(y*224+x)*4+1]=170;page[(y*224+x)*4+3]=255;
        }
        scene.textPages=page;scene.textCount=scene.sourceFramePaint=1;
        scene.text[0].x=4;scene.text[0].z=7;scene.text[0].face=DM1_MODERN_TEXT_FLOOR;
        scene.text[0].code=221;scene.text[0].hash=1;
    }
    camera.x=camera.previousX=x0;camera.z=camera.previousZ=5.5f;
    camera.fieldOfViewRadians=1.1f;camera.jitterY=camera.previousJitterY=2.0f;
    return dm1_modern_scene_prepare_lateral(&scene,&camera,BW,BL,224*2,&work,&wide) &&
        dm1_modern_gl_adapter_render(&adapter,&work,&wide,1,&frame) &&
        (!shown || dm1_modern_gl_adapter_lateral(&adapter,&work,&wide,1,BW,BH,shown,4.0f));
}

static int check_bands(void)
{
    float *flat=calloc(BW*BH*3,sizeof(float)),*deep=calloc(BW*BH*3,sizeof(float));
    uint8_t *shown=calloc(BW*BH,4);
    uint16_t *ids=calloc(BW*BH,sizeof(*ids)),*pitIds=calloc(BW*BH,sizeof(*ids));
    int result=0,black=0,floors=0,opened=0,empty=0;
    if(!flat||!deep||!ids||!pitIds||!shown)return 20;
    /* No square lies behind the party at the map edge. */
    if(!bands(flat,ids,NULL,0.5f,0))result=21;
    for(int y=0;!result&&y<BH;y++)for(int x=0;x<BW;x++)
        if((x<BL||x>=BR)&&bandDepth[y*BW+x]>60.0f)empty++;
    if(!result&&(!bands(flat,ids,shown,2.5f,0)||!bands(deep,pitIds,NULL,2.5f,1)))result=21;
    for(int y=0;!result&&y<BH;y++)for(int x=0;x<BW;x++){
        int i=y*BW+x;
        if(x>=BL&&x<BR)continue;
        if(bandDepth[i]>60.0f)empty++;
        if(ids[i]==FLOOR){
            floors++;
            /* Floor reflections must not turn lit stone black. */
            if(flat[i*3]>0.002f && !(shown[i*4]|shown[i*4+1]|shown[i*4+2]))black++;
            if(pitIds[i]!=FLOOR)opened++;
        }
    }
    printf("bands: %d empty, %d of %d floor pixels black, %d open into the pit\n",
           empty,black,floors,opened);
    if(!result&&empty)result=22;
    if(!result&&(!floors||black))result=23;
    if(!result&&opened<200)result=24;
    if(!result&&!bands(deep,ids,NULL,2.5f,2))result=21;
    if(!result){
        int moss=0,stray=0;
        for(int y=0;y<BH;y++)for(int x=0;x<BW;x++){
            int i=y*BW+x;
            if(x>=BL&&x<BR)continue;
            if(deep[i*3+1]>1.2f*deep[i*3]&&deep[i*3+1]>4*deep[i*3+2])moss++;
            /* Nothing changes outside of the square. */
            else if((y<225||y>250)&&fabsf(deep[i*3]-flat[i*3])>0.002f)stray++;
        }
        printf("bands: %d pixels of moss, %d changes elsewhere\n",moss,stray);
        if(moss<150||stray>10)result=26;
    }
    /* The far wall of the room lies 5.8125 cells from the stone camera: ReDMCSB DUNVIEW.C G0163 focal length 290. Its floor edge at
     * that depth is row 37.1+0.518*290/5.8125 below the viewport top. */
    if(!result){
        int x=BR+4,edge=0;
        for(int y=33*2+80;y<BH&&!edge;y++)if(ids[y*BW+x]==FLOOR)edge=y;
        double want=(33+37.1+0.518*290/5.8125)*2;
        printf("bands: floor starts at row %d, expected %.1f\n",edge,want);
        if(fabs(edge-want)>4)result=25;
    }
    free(flat);free(deep);free(ids);free(pitIds);free(shown);
    return result;
}

/* Stairs and pits must not open a gap in the carved floor around them. */
static int floor_gaps(float *hdr,unsigned kind)
{
    static uint8_t page[224*136];
    static float depth[N],normal[N*3],velocity[N*2];
    static uint16_t ids[N];
    Dm1ModernCamera camera={0};
    Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,ids};
    int gaps=0;
    dm1_modern_scene_init(&scene);
    scene.sourceSmoothSurfaces=1;scene.carvedStone=1;
    for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
        if(!dm1_modern_scene_set_cell(&scene,x,z,!(x>=5&&x<=8&&z==5),0))return -1;
    scene.sourceClass[5][7]=(uint8_t)kind;
    for(int y=0;y<136;y++)for(int x=0;x<224;x++)page[y*224+x]=y<70?1:2;
    scene.sourceSurfaceOwner=page;scene.sourceSurfaceOwnerStride=224;
    camera.x=camera.previousX=5.5f;camera.z=camera.previousZ=5.5f;
    camera.fieldOfViewRadians=1.1f;
    if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,1,&frame))return -1;
    /* Cleared pixels keep the far limit of 64 cells. */
    for(int i=0;i<N;i++)if(depth[i]>60.0f)gaps++;
    return gaps;
}

/* Mean light of a staff on the floor, turned with the party so only the light differs. */
static double item_level(float *hdr,int turn)
{
    const float yaw=(float)turn*1.570796327f;
    static float depth[N],normal[N*3],velocity[N*2];
    static uint16_t ids[N];
    static uint8_t clear[4]={0,0,0,0};
    Dm1ModernCamera camera={0};
    Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,ids};
    Dm1ModernPrimitive item={0};
    double sum=0;
    int count=0;
    dm1_modern_scene_init(&scene);
    scene.sourceSmoothSurfaces=1;scene.carvedStone=1;
    scene.sourceSurfaceOwner=owner;scene.sourceSurfaceOwnerStride=224;
    for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
        if(!dm1_modern_scene_set_cell(&scene,x,z,!(x>=2&&x<=8&&z>=2&&z<=8),0))return -1;
    camera.x=camera.previousX=5.5f;camera.z=camera.previousZ=5.5f;
    camera.yawRadians=camera.previousYawRadians=yaw;camera.fieldOfViewRadians=1.1f;
    item.kind=DM1_MODERN_ITEM;item.materialId=13u;
    item.x=item.previousX=5.5f+1.4f*cosf(yaw);item.z=item.previousZ=5.5f+1.4f*sinf(yaw);
    item.y=item.previousY=-0.5f;item.width=0.8f;item.height=0.1f;
    item.sprite=(Dm1ModernTexture){clear,1,1,4};
    item.sourceItemFacing=(uint8_t)((turn+1)&3);item.sourceMaskY=33;item.sourceItemMesh=1;item.sourceItemType=5;item.sourceItemSubtype=29;
    if(!dm1_modern_scene_add_primitive(&scene,&item)||
       !dm1_modern_gl_adapter_render(&adapter,&scene,&camera,1,&frame))return -1;
    for(int i=0;i<N;i++)if(ids[i]==13u){sum+=hdr[i*3]+hdr[i*3+1]+hdr[i*3+2];count++;}
    return count?sum/(3.0*count):-1;
}

/* Stairs, wood, metal and pits redrawn from marked source pixels. */
static int check_fixtures(float *hdr)
{
    enum { STONE=201,WOOD=205,METAL=209,PIT=213,FITTING=220 };
    static uint8_t page[224*136],paint[224*136*4],code[224*136];
    static float depth[N],normal[N*3],velocity[N*2];
    static uint16_t ids[N];
    Dm1ModernCamera camera={0};
    Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,ids};
    dm1_modern_scene_init(&scene);
    scene.sourceSmoothSurfaces=1;scene.carvedStone=1;
    for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
        if(!dm1_modern_scene_set_cell(&scene,x,z,!(x>=5&&x<=8&&z==5),0))return 30;
    scene.sourceClass[5][6]=5;
    memset(code,255,sizeof(code));memset(paint,0,sizeof(paint));
    for(int y=0;y<136;y++)for(int x=0;x<224;x++){
        int i=y*224+x,mark=0;
        page[i]=y<70?1:2;
        /* A wooden rail at 45 degrees, a stone block and a metal plate. */
        if(y>=20&&y<60&&x>=y+20&&x<y+32)mark=WOOD;
        if(y>=20&&y<60&&x>=100&&x<140)mark=STONE;
        if(y>=20&&y<60&&x>=150&&x<190)mark=METAL;
        if(y>=20&&y<60&&x>=196&&x<216)mark=FITTING;
        if(y>=95&&y<115&&x>=60&&x<164)mark=PIT;
        if(!mark)continue;
        page[i]=0;code[i]=(uint8_t)mark;paint[i*4+3]=255;
        memset(paint+i*4,mark==PIT?0:mark==STONE&&y<40?40:110,3);
        if(mark==FITTING){paint[i*4]=paint[i*4+2]=10;}
    }
    scene.sourceSurfaceOwner=page;scene.sourceSurfaceOwnerStride=224;
    scene.sourceFramePaint=1;scene.sourceWallOrnamentsRgba=paint;scene.sourceWallBevel=code;
    camera.x=camera.previousX=5.5f;camera.z=camera.previousZ=5.5f;
    camera.fieldOfViewRadians=1.1f;
    if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,1,&frame))return 31;
    double wood[3]={0},stone[3]={0},upper=0,lower=0;
    for(int y=24*S;y<56*S;y++){
        for(int x=y+24*S;x<y+28*S;x++)for(int c=0;c<3;c++)wood[c]+=hdr[(y*W+x)*3+c];
        for(int x=104*S;x<136*S;x++){
            double sum=0;
            for(int c=0;c<3;c++){double v=hdr[(y*W+x)*3+c];stone[c]+=v;sum+=v;}
            if(y<38*S)upper+=sum/14;
            else if(y>=42*S)lower+=sum/14;
        }
    }
    printf("fixtures: wood red to blue %.1f, stone %.1f, dark to lit stone %.2f\n",
           wood[0]/wood[2],stone[0]/stone[2],upper/lower);
    if(!(wood[0]/wood[2]>1.5*stone[0]/stone[2])){fputs("wood looks like stone\n",stderr);return 32;}
    /* The broad light and dark of the source page must survive. */
    if(!(upper<0.6*lower)){fputs("stone lost its shape\n",stderr);return 33;}
    /* A fitting keeps its color. */
    double fitting[3]={0};
    for(int y=24*S;y<56*S;y++)for(int x=0;x<12*S;x++){
        for(int c=0;c<3;c++)fitting[c]+=hdr[(y*W+x+200*S)*3+c];
    }
    printf("fixtures: fitting green to red %.1f\n",fitting[1]/fitting[0]);
    if(!(fitting[1]>2*fitting[0]&&fitting[1]>2*fitting[2])){fputs("fitting lost its color\n",stderr);return 38;}
    /* On a 45 degree edge the rail must not step in blocks of S pixels.
     * Material 12 marks the redrawn pixels. */
    int least=W,most=-W;
    for(int y=30*S;y<50*S;y++){
        int x=y+16*S;
        while(x<y+30*S&&ids[y*W+x]!=12)x++;
        if(x-y<least)least=x-y;
        if(x-y>most)most=x-y;
    }
    printf("fixtures: rail edge strays %d of %d pixels\n",most-least,S);
    if(most-least>1){fputs("the outline follows source squares\n",stderr);return 34;}
    /* The marked pixels show the shaft and not a flat floor. */
    double deep=0,flat=0;
    for(int x=100*S;x<124*S;x++)deep+=hdr[(110*S*W+x)*3];
    if(ids[105*S*W+112*S]==12){fputs("the pit is painted\n",stderr);return 35;}
    /* The rock of the shaft is no smear of one row from the floor's edge. */
    double rough=0,sum=0;
    for(int y=106*S;y<114*S;y++)for(int x=100*S;x<124*S;x++){
        const int i=(y*W+x)*3;
        rough+=fabsf(hdr[i]-0.5f*(hdr[i-W*3]+hdr[i+W*3]));sum+=hdr[i];
    }
    printf("fixtures: the shaft is %.3f rough\n",rough/sum);
    if(!(rough>0.085*sum)){fputs("the sides of the pit are smeared\n",stderr);return 148;}
    scene.sourceClass[5][6]=1;
    if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,1,&frame))return 36;
    for(int x=100*S;x<124*S;x++)flat+=hdr[(110*S*W+x)*3];
    printf("fixtures: pit has %.2f of the light of a floor\n",deep/flat);
    if(!(deep<0.7*flat)){fputs("no pit shaft\n",stderr);return 37;}
    /* The gray streaks of a mirror shine like its cyan glass, and a gray
     * fitting without glass stays stone. */
    double shine[2][3]={{0}};
    for(int mirror=0;mirror<2;mirror++){
        for(int y=20;y<60;y++)for(int x=196;x<216;x++){
            const int i=y*224+x,streak=x>=204&&x<208;
            code[i]=222;memset(paint+i*4,150,3);
            if(mirror&&!streak){paint[i*4]=0;paint[i*4+1]=paint[i*4+2]=220;}
        }
        if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,1,&frame))return 39;
        for(int y=24*S;y<56*S;y++)for(int x=205*S;x<207*S;x++)
            for(int c=0;c<3;c++)shine[mirror][c]+=hdr[(y*W+x)*3+c];
    }
    printf("fixtures: blue to red %.2f in the streak of a mirror, %.2f in stone\n",
           shine[1][2]/shine[1][0],shine[0][2]/shine[0][0]);
    if(!(shine[1][2]*shine[0][0]>1.5*shine[0][2]*shine[1][0]&&shine[1][1]>shine[0][1])){
        fputs("the glass of a mirror has stone in it\n",stderr);return 40;}
    return 0;
}

/* Niches and stairs have real depth behind the wall ahead (F0104, F0107). */
static int check_rooms(float *plain,float *hdr)
{
    dm1_modern_scene_init(&scene);
    scene.sourceSmoothSurfaces=1;scene.carvedStone=1;
    for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
        if(!dm1_modern_scene_set_cell(&scene,x,z,!(x>=3&&x<=5&&z==5),0))return 40;
    scene.sourceSurfaceOwner=owner;scene.sourceSurfaceOwnerStride=224;
    if(!draw(plain))return 41;
    /* The party looks east, so the face of square 6,5 looks west. */
    scene.roomCount=1;scene.room[0].x=6;scene.room[0].z=5;scene.room[0].face=3;
    for(int kind=1;kind<=5;kind++){
        scene.room[0].kind=(uint8_t)kind;
        if(!draw(hdr))return 42;
        double inside=0,before=0;
        int stray=0,steps=0;
        /* The wall beside the opening stays as it is. */
        for(int y=(TOP+4)*S;y<(BOTTOM-4)*S;y++)for(int x=(LEFT+1)*S;x<(LEFT+7)*S;x++)
            stray+=fabsf(hdr[(y*W+x)*3]-plain[(y*W+x)*3])>0.0001f;
        for(int y=44*S;y<84*S;y++)for(int x=84*S;x<140*S;x++){
            if(!isfinite(hdr[(y*W+x)*3]) || hdr[(y*W+x)*3]<0)return 43;
            inside+=hdr[(y*W+x)*3];before+=plain[(y*W+x)*3];
        }
        /* Each step has a bright lip over a dark foot. */
        int bright=0;
        for(int y=20*S;y<(BOTTOM+1)*S;y++){
            double line=0,around=0;
            for(int x=90*S;x<134*S;x++){
                line+=hdr[(y*W+x)*3];
                for(int d=-5;d<=5;d++)around+=hdr[((y+d*S)*W+x)*3]/11;
            }
            if(!bright && line>1.15*around){bright=1;steps++;}
            else if(bright && line<around)bright=0;
        }
        printf("room %d: %.2f of the light of the wall, %d stray pixels, %d edges\n",
               kind,inside/before,stray,steps);
        if(stray){fputs("the room changes the wall beside it\n",stderr);return 44;}
        if(!(inside<0.85*before)){fputs("the room has no shadow\n",stderr);return 45;}
        if(kind==4&&steps<12){fputs("the stairs have no steps\n",stderr);return 46;}
    }
    /* Another side of the square does not open this face. */
    scene.room[0].face=0;
    if(!draw(hdr))return 47;
    if(memcmp(plain,hdr,N*3*sizeof(float))){fputs("a room opened the wrong face\n",stderr);return 48;}
    /* The rails of the stairs under the party. They hang on the walls beside
     * it, and climb or drop behind the knee. */
    scene.roomCount=0;
    double dropped=0;
    for(int rail=-1;rail<=1;rail+=2){
        scene.stairRail=rail;
        if(!draw(hdr))return 49;
        int middle=0,left=0,right=0,outer=0;
        double row=0;
        for(int y=0;y<136*S;y++)for(int x=0;x<224*S;x++){
            const int i=(y*W+x)*3;
            if(!isfinite(hdr[i]) || hdr[i]<0)return 50;
            if(fabsf(hdr[i]-plain[i])<=0.0001f)continue;
            if(x<45*S)left++;else if(x>=179*S)right++;else middle++;
            if(x<6*S){outer++;row+=y;}
        }
        row/=S*(outer?outer:1);
        printf("rail %+d: %d left, %d right, %d in the middle, row %.1f\n",
               rail,left,right,middle,row);
        if(rail<0)dropped=row;
        if(middle || !outer || left<200*S*S || right<200*S*S ||
           abs(left-right)*10>left || (rail>0 && row>dropped-8)){
            fputs("the rails are wrong\n",stderr);return 51;
        }
    }
    scene.stairRail=0;
    return 0;
}

/* A page that paints the wall a few rows too low still shows the floor. */
static int check_foot(const float *plain,float *hdr)
{
    static uint8_t kept[sizeof(owner)];
    memcpy(kept,owner,sizeof(owner));
    int added=0,wrong=0;
    for(int y=BOTTOM+1;y<=BOTTOM+2;y++)for(int x=LEFT+8;x<RIGHT-8;x++){owner[y*224+x]=1;added++;}
    if(!draw(hdr))return 70;
    memcpy(owner,kept,sizeof(owner));
    for(int i=0;i<N*3;i++)wrong+=fabsf(hdr[i]-plain[i])>0.01f*(plain[i]+0.001f);
    printf("foot: %d painted pixels too low, %d values differ\n",added,wrong);
    if(wrong){fputs("the foot of the wall is stretched\n",stderr);return 71;}
    return 0;
}

/* A text cuts into its own wall face at its own place, and nowhere else. */
static int check_text(const float *plain,float *hdr)
{
    static uint8_t page[224*DM1_MODERN_TEXT_H*4];
    /* View wall D1C starts at column 32 and row 9 of the page (G0163). */
    for(int y=40;y<60;y++)for(int x=70;x<90;x++)page[(y*224+x)*4]=255;
    scene.textPages=page;scene.textCount=1;
    scene.text[0].x=6;scene.text[0].z=5;scene.text[0].face=3;scene.text[0].hash=1;
    if(!draw(hdr))return 60;
    double cut=0,before=0;
    int stray=0,wrong=0;
    for(int y=0;y<136*S;y++)for(int x=0;x<224*S;x++){
        const float a=hdr[(y*W+x)*3],b=plain[(y*W+x)*3];
        if(!isfinite(a) || a<0)return 61;
        if(x>=105*S && x<119*S && y>=52*S && y<66*S){cut+=a;before+=b;}
        if((x<98*S || x>=126*S || y<45*S || y>=73*S) && fabsf(a-b)>0.0001f)stray++;
    }
    printf("text: %.2f of the light of the wall, %d stray pixels\n",cut/before,stray);
    if(stray || !(cut<0.35*before)){fputs("the text is wrong\n",stderr);return 62;}
    /* A changed page with a new number replaces the old one. */
    memset(page,0,sizeof(page));scene.text[0].hash=2;
    if(!draw(hdr))return 63;
    for(int i=0;i<N*3;i++)wrong+=fabsf(hdr[i]-plain[i])>0.0001f;
    page[0]=255;scene.text[0].hash=3;scene.text[0].face=1;
    if(!draw(hdr))return 64;
    for(int i=0;i<N*3;i++)wrong+=fabsf(hdr[i]-plain[i])>0.0001f;
    scene.textCount=0;scene.textPages=NULL;
    if(wrong){fputs("an old or hidden text shows\n",stderr);return 65;}
    return 0;
}

/* DUNVIEW.C F0128 leaves 32 pixels beside the wall ahead (G0163 D1C). A model
 * on the square beside it shows there, and the stone does not change. */
static int check_beside(float *plain,float *hdr)
{
    static uint8_t clear[4]={0,0,0,0};
    static float depth[N],normal[N*3],velocity[N*2];
    static uint16_t ids[N];
    Dm1ModernCamera camera={0};
    Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,ids};
    Dm1ModernPrimitive item={0};
    int shown[2]={0},gaps=0,changed=0;
    dm1_modern_scene_init(&scene);
    scene.sourceSmoothSurfaces=1;scene.carvedStone=1;
    for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
        if(!dm1_modern_scene_set_cell(&scene,x,z,!(x>=3&&x<=6&&z>=5&&z<=6)||(x==6&&z==5),0))return 80;
    scene.sourceSurfaceOwner=owner;scene.sourceSurfaceOwnerStride=224;
    if(!draw(plain))return 81;
    camera.x=camera.previousX=5.5f;camera.z=camera.previousZ=5.5f;
    camera.fieldOfViewRadians=1.1f;
    item.kind=DM1_MODERN_ITEM;item.materialId=13u;
    item.x=item.previousX=6.3f;item.z=item.previousZ=5.93f;
    item.y=item.previousY=-0.2f;item.width=0.4f;item.height=0.1f;
    item.sprite=(Dm1ModernTexture){clear,1,1,4};
    item.sourceItemFacing=1;item.sourceMaskY=33;item.sourceItemMesh=1;item.sourceItemType=5;item.sourceItemSubtype=29;
    if(!dm1_modern_scene_add_primitive(&scene,&item))return 82;
    for(int narrow=0;narrow<2;narrow++){
        scene.narrowWallX=narrow?7:0;scene.narrowWallZ=5;
        if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,1,&frame))return 83;
        for(int y=0;y<H;y++)for(int x=0;x<W;x++){
            const int i=y*W+x;
            if(ids[i]==13u){shown[narrow]++;continue;}
            if(depth[i]>60.0f)gaps++;
            if(narrow && x>=(LEFT+1)*S && x<RIGHT*S && y>=TOP*S && y<(BOTTOM-8)*S &&
               fabsf(hdr[i*3]-plain[i*3])>0.0001f)changed++;
        }
    }
    scene.narrowWallX=0;
    printf("beside: %d and %d item pixels, %d gaps, %d wall pixels differ\n",
           shown[0],shown[1],gaps,changed);
    /* draw_wall_depth gives the wall its painted width in both cases. */
    if(shown[0]<20*S*S || shown[1]<20*S*S){fputs("the wall ahead hides the square beside it\n",stderr);return 84;}
    /* A few joints round differently because the wall has another shape. */
    if(gaps || changed>200){fputs("the wall ahead has changed\n",stderr);return 85;}
    return 0;
}

/* DUNVIEW.C G0163 paints the wall at D2C in columns 59 to 164. The projection
 * gives 60.4 to 163.6. The corner must be straight, also where a farther wall
 * is painted beside it, and only as wide as the source painted it. */
static int check_corner(float *hdr)
{
    static uint8_t page[224*136];
    static float depth[N],normal[N*3],velocity[N*2];
    static uint16_t ids[N];
    Dm1ModernCamera camera={0};
    Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,ids};
    for(int first=59;first<=60;first++){
        dm1_modern_scene_init(&scene);
        scene.sourceSmoothSurfaces=1;scene.carvedStone=1;
        for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
            if(!dm1_modern_scene_set_cell(&scene,x,z,!(x>=5&&x<=9&&z>=3&&z<=7&&!(x==7&&z==5)),0))return 70;
        for(int y=0;y<136;y++)for(int x=0;x<224;x++)
            page[y*224+x]=x>=first&&x<=223-first&&y>=20&&y<=89?1:y>=30&&y<=68?1:y<50?3:2;
        scene.sourceSurfaceOwner=page;scene.sourceSurfaceOwnerStride=224;
        camera.x=camera.previousX=5.5f;camera.z=camera.previousZ=5.5f;
        camera.fieldOfViewRadians=1.1f;
        if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,1,&frame))return 71;
        double level[3]={0};
        for(int c=0;c<3;c++)for(int y=34*S;y<64*S;y++)for(int x=0;x<S;x++)
            level[c]+=hdr[(y*W+(58+c)*S+x)*3];
        printf("corner from column %d: %.3f %.3f of column 60\n",first,level[0]/level[2],level[1]/level[2]);
        if(level[2]<=0 || level[0]>0.6*level[2])return 72;
        if(first==59?level[1]<0.7*level[2]:level[1]>0.6*level[2])return 73;
    }
    /* The far end of D2L reaches four columns beyond the projection, and the
     * front of D3R2 begins ten columns before it. No other wall shows there. */
    for(int side=0;side<2;side++){
        const int lane=side?2:1,ahead=side?8:7,at=side?217:76,beside=side?222:72;
        for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
            if(!dm1_modern_scene_set_cell(&scene,x,z,!(x>=5&&x<=14&&z>=1&&z<=9&&
                    !(x==ahead&&(z==5-lane||z==5+lane))),0))return 74;
        for(int y=0;y<136;y++)for(int x=0;x<224;x++){
            const int wall=side?x>=216:x<78;
            page[y*224+x]=wall&&y>=26&&y<=75?1:y<50?3:2;
        }
        if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,1,&frame))return 75;
        double level[2]={0},least=1e9;
        for(int y=30*S;y<66*S;y+=6*S){
            double row[2]={0};
            for(int j=0;j<6*S;j++)for(int x=0;x<S;x++){
                row[0]+=hdr[((y+j)*W+at*S+x)*3];row[1]+=hdr[((y+j)*W+beside*S+x)*3];
            }
            level[0]+=row[0];level[1]+=row[1];least=fmin(least,row[0]/row[1]);
        }
        printf("%s: overhang has %.2f of the light beside it, %.2f at least\n",
               side?"D3R2":"D2L",level[0]/level[1],least);
        if(!(least>0.35)){fputs("the far corner has steps\n",stderr);return 76;}
    }
    return 0;
}

/* The source page is black five squares ahead. The wall there shows faintly,
 * and so do the boards of a closed door that stands before it. */
static int check_distance(float *hdr)
{
    static uint8_t page[224*136];
    static float depth[N],normal[N*3],velocity[N*2];
    static uint16_t ids[N];
    Dm1ModernCamera camera={0};
    Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,ids};
    double level[3]={0},blue[3]={0};
    for(int y=0;y<136;y++)for(int x=0;x<224;x++)
        page[y*224+x]=(x<60||x>163)?1:y<47?3:2;
    for(int mode=0;mode<3;mode++){
        dm1_modern_scene_init(&scene);
        scene.sourceSmoothSurfaces=1;scene.carvedStone=1;
        for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
            if(!dm1_modern_scene_set_cell(&scene,x,z,!(z==5&&x>=5&&x<=(mode==2?20:9)),0))return 110;
        if(mode==1){scene.sourceClass[5][9]=4;scene.floorSet[5][9]=2;}
        scene.sourceSurfaceOwner=page;scene.sourceSurfaceOwnerStride=224;
        camera.x=camera.previousX=5.5f;camera.z=camera.previousZ=5.5f;
        camera.fieldOfViewRadians=1.1f;
        if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,1,&frame))return 111;
        for(int y=42*S;y<54*S;y++)for(int x=105*S;x<119*S;x++){
            level[mode]+=hdr[(y*W+x)*3]/(12*S*14*S);blue[mode]+=hdr[(y*W+x)*3+2]/(12*S*14*S);
        }
    }
    printf("wall five squares ahead %.5f, a closed door %.5f, open corridor %.5f\n",level[0],level[1],level[2]);
    printf("red to blue: wall %.2f, door %.2f\n",level[0]/blue[0],level[1]/blue[1]);
    if(!(level[0]>0.002) || !(level[1]>0.001) || level[2]>0.1*level[0] ||
       level[1]/blue[1]<1.3*level[0]/blue[0])return 112;
    return 0;
}

/* A pit in the ceiling opens a shaft, and a gray plate looks like the floor. */
static int check_roof_and_plate(float *hdr)
{
    enum { ROOF_PIT=214,PLATE=221 };
    static uint8_t page[224*136],paint[224*136*4],code[224*136],relief[224*136*3];
    double roof[2]={0},plate=0,ground=0;
    dm1_modern_scene_init(&scene);
    scene.sourceSmoothSurfaces=1;scene.carvedStone=1;
    for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
        if(!dm1_modern_scene_set_cell(&scene,x,z,!(x>=5&&x<=8&&z==5),0))return 90;
    memset(code,255,sizeof(code));memset(relief,128,sizeof(relief));
    for(int y=0;y<136;y++)for(int x=0;x<224;x++){
        const int i=y*224+x;
        page[i]=y<40?3:y<70?1:2;relief[i*3+2]=0;
        if(y>=9&&y<18&&x>=60&&x<164){page[i]=0;code[i]=ROOF_PIT;paint[i*4+3]=255;}
        if(y>=100&&y<112&&x>=90&&x<134){code[i]=PLATE;memset(paint+i*4,109,3);paint[i*4+3]=255;}
    }
    scene.sourceSurfaceOwner=page;scene.sourceSurfaceOwnerStride=224;
    scene.sourceFramePaint=1;scene.sourceWallOrnamentsRgba=paint;scene.sourceWallBevel=code;
    scene.sourceFloorRelief=relief;
    for(int open=0;open<2;open++){
        scene.ceilingPit[5]=open?1u<<6:0u;
        if(!draw(hdr))return 91;
        for(int y=11*S;y<16*S;y++)for(int x=80*S;x<144*S;x++)roof[open]+=hdr[(y*W+x)*3];
    }
    for(int y=102*S;y<110*S;y++)for(int x=94*S;x<130*S;x++)plate+=hdr[(y*W+x)*3+1];
    for(int y=102*S;y<110*S;y++)for(int x=50*S;x<86*S;x++)ground+=hdr[(y*W+x)*3+1];
    printf("roof pit has %.2f of the light of a ceiling, plate %.2f of a floor\n",
           roof[1]/roof[0],plate/ground);
    scene.sourceFloorRelief=NULL;
    if(!(roof[1]<0.8*roof[0])){fputs("no shaft in the ceiling\n",stderr);return 92;}
    if(!(plate>0.5*ground&&plate<2.5*ground)){fputs("the plate does not match the floor\n",stderr);return 93;}
    return 0;
}

/* A fire pit takes the place of its painted graphic: embers in a ring of
 * stone, and no square steps of the page. */
static int check_fire_pit(float *hdr)
{
    enum { PLATE=221 };
    static uint8_t page[224*136],paint[224*136*4],code[224*136],relief[224*136*3];
    static float bare[N*3];
    double ember[2]={0},rim[2]={0};
    float most=0.0f;
    dm1_modern_scene_init(&scene);
    scene.sourceSmoothSurfaces=1;scene.carvedStone=1;
    for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
        if(!dm1_modern_scene_set_cell(&scene,x,z,!(x>=5&&x<=8&&z==5),0))return 94;
    memset(code,255,sizeof(code));memset(relief,128,sizeof(relief));
    for(int y=0;y<136;y++)for(int x=0;x<224;x++){
        const int i=y*224+x;
        page[i]=y<40?3:y<70?1:2;relief[i*3+2]=0;
    }
    scene.sourceSurfaceOwner=page;scene.sourceSurfaceOwnerStride=224;
    scene.sourceFramePaint=1;scene.sourceWallOrnamentsRgba=paint;scene.sourceWallBevel=code;
    scene.sourceFloorRelief=relief;
    /* The party stands at 5,5 and looks along x. */
    scene.floorSet[5][6]=DM1_MODERN_FIRE_PIT;
    if(!draw(bare))return 95;
    for(int y=96;y<116;y++)for(int x=84;x<141;x++){
        const int i=y*224+x;
        code[i]=PLATE;memset(paint+i*4,(x/4+y/4)&1?0:200,3);paint[i*4+3]=255;
    }
    if(!draw(hdr))return 96;
    for(int y=92*S;y<118*S;y++)for(int x=78*S;x<146*S;x++)
        most=fmaxf(most,fabsf(hdr[(y*W+x)*3]-bare[(y*W+x)*3]));
    for(int y=104*S;y<108*S;y++)for(int x=100*S;x<124*S;x++)
        for(int c=0;c<2;c++)ember[c]+=hdr[(y*W+x)*3+2*c];
    for(int y=112*S;y<113*S;y++)for(int x=106*S;x<118*S;x++)
        for(int c=0;c<2;c++)rim[c]+=hdr[(y*W+x)*3+2*c];
    printf("fire pit: red over blue %.1f in the embers, %.1f on the ring, paint shows by %.4f\n",
           ember[0]/ember[1],rim[0]/rim[1],most);
    /* Plates and grates replace the same paint. Plates stay as light as the
     * floor inside a dark joint; grates are dark between their bars. */
    float level[7]={0};
    int covered[7]={0};
    static float plain[N*3];
    for(int kind=0;kind<=DM1_MODERN_ROUND_GRATE;kind++){
        if(kind==DM1_MODERN_FIRE_PIT)continue;
        scene.floorSet[5][6]=(uint8_t)kind;
        if(kind){
            if(!draw(hdr))return 99;
            memcpy(bare,hdr,sizeof(bare));
        }
        for(int y=96;y<116;y++)for(int x=84;x<141;x++)paint[(y*224+x)*4+3]=0;
        if(!draw(hdr))return 99;
        for(int y=96;y<116;y++)for(int x=84;x<141;x++)paint[(y*224+x)*4+3]=255;
        if(!kind)memcpy(plain,hdr,sizeof(plain));
        for(int y=92*S;y<118*S;y++)for(int x=78*S;x<146*S;x++){
            const int i=(y*W+x)*3;
            if(kind)most=fmaxf(most,fabsf(hdr[i]-bare[i]));
            covered[kind]+=fabsf(hdr[i]-plain[i])>0.05f*plain[i];
        }
        for(int y=104*S;y<108*S;y++)for(int x=103*S;x<121*S;x++)level[kind]+=hdr[(y*W+x)*3+1];
    }
    printf("floor sets: light %.2f %.2f %.2f %.2f %.2f, pixels %d %d %d %d %d, paint shows by %.4f\n",
           level[1]/level[0],level[2]/level[0],level[3]/level[0],level[5]/level[0],level[6]/level[0],
           covered[1],covered[2],covered[3],covered[5],covered[6],most);
    memset(scene.floorSet,0,sizeof(scene.floorSet));
    scene.sourceFloorRelief=NULL;
    for(int kind=1;kind<=2;kind++)if(!(level[kind]>0.7f*level[0]&&level[kind]<1.6f*level[0])){
        fputs("a plate is not stone\n",stderr);return 100;}
    for(int kind=5;kind<=6;kind++)if(!(level[kind]<0.6f*level[0])){
        fputs("a grate has no holes\n",stderr);return 101;}
    if(!(covered[1]>covered[2]&&covered[2]>covered[3]&&covered[3]>0)){
        fputs("the plates have the wrong size\n",stderr);return 102;}
    if(!(ember[0]>12.0*ember[1]&&ember[0]/ember[1]>2.0*rim[0]/rim[1])){
        fputs("no embers in the fire pit\n",stderr);return 97;}
    if(most>0.002f){fputs("the painted pit shows through\n",stderr);return 98;}
    return 0;
}

/* A flask on the floor. The shadow touches it, fades out a little further
 * away, and vanishes when the flask hangs in the air. */
static uint16_t lyingIds[N];
static int lying_picture(uint8_t *rgba,float *hdr,unsigned subtype,float lift,float shadow)
{
    static float depth[N],normal[N*3],velocity[N*2];
    uint16_t *ids=lyingIds;
    Dm1ModernCamera camera={0};
    Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,ids};
    Dm1ModernPostFx post={0};
    Dm1ModernPrimitive p={0};
    static uint8_t clear[4]={0,0,0,0};
    p.kind=DM1_MODERN_ITEM;p.materialId=13;p.sourceItemMesh=1;
    p.sprite=(Dm1ModernTexture){clear,1,1,4};
    p.sourceItemType=8;p.sourceItemSubtype=(uint8_t)subtype;p.sourceItemFacing=2;p.sourceMaskY=33;
    p.width=0.12f;p.height=0.16f;
    p.x=p.previousX=6.25f;p.z=p.previousZ=5.5f;
    /* The stone floor lies 42 source pixels below the horizon here. */
    p.y=p.previousY=-0.18f+0.5f*p.height+lift;
    scene.primitiveCount=0;scene.primitiveContactShadowStrength=shadow;
    if(!dm1_modern_scene_add_primitive(&scene,&p))return 0;
    camera.x=camera.previousX=5.5f;camera.z=camera.previousZ=5.5f;
    camera.fieldOfViewRadians=1.1f;
    return dm1_modern_gl_adapter_render(&adapter,&scene,&camera,1,&frame) &&
           dm1_modern_gl_adapter_present(&adapter,&scene,&camera,rgba,W*4,1.0f,&post,0.0f,1);
}

static int check_lying(float *hdr)
{
    static uint8_t without[N*4],with[N*4];
    for(int air=0;air<2;air++){
        int darker=0,brighter=0,left=W,right=0;
        if(!lying_picture(without,hdr,2,air?0.3f:0.0f,0.0f) ||
           !lying_picture(with,hdr,2,air?0.3f:0.0f,0.6f))return 60;
        for(int i=0;i<N;i++){
            int change=with[i*4]-without[i*4];
            if(change<-4){darker++;if(i%W<left)left=i%W;if(i%W>right)right=i%W;}
            if(change>1)brighter++;
        }
        printf("flask %s: %d pixels darker, columns %d to %d\n",air?"in the air":"on the floor",
               darker,left,right);
        if(brighter)return 61;
        if(air?darker!=0:(darker<300 || darker>N/20 || left<W/4 || right>3*W/4)){
            fputs("wrong shadow under the flask\n",stderr);return 62;}
    }
    /* The stone shows through an empty flask (20), not through a full one. */
    scene.primitiveCount=0;
    static float plain[N*3],seen[N*3];
    if(!draw(plain))return 63;
    double through[2];
    for(int full=0;full<2;full++){
        double sum[5]={0};int n=0;
        if(!lying_picture(with,seen,full?2:20,0.0f,0.0f))return 64;
        /* Steps between neighbours follow the grain. A rim or a glint is
         * far stronger than the grain and says nothing about it. */
        for(int i=0;i+1<N;i++)if(lyingIds[i]==13 && lyingIds[i+1]==13){
            const double a=plain[i*3+3]-plain[i*3],b=seen[i*3+3]-seen[i*3];
            if(fabs(b)>2.0*fabs(a)+0.002)continue;
            sum[0]+=a;sum[1]+=b;sum[2]+=a*a;sum[3]+=b*b;sum[4]+=a*b;n++;
        }
        if(n<300)return 65;
        through[full]=(sum[4]-sum[0]*sum[1]/n)/
            sqrt((sum[2]-sum[0]*sum[0]/n)*(sum[3]-sum[1]*sum[1]/n)+1e-12);
    }
    printf("stone seen through an empty flask %.2f, through a full one %.2f\n",through[0],through[1]);
    if(!(through[0]>through[1]+0.15)){fputs("an empty flask is not clear\n",stderr);return 66;}
    scene.primitiveCount=0;scene.primitiveContactShadowStrength=0;
    return 0;
}

/* The water of a fountain on the wall ahead moves with the clock, and nothing
 * else does. The same time gives the same picture. */
static int check_fountain(float *still,float *later)
{
    static float again[N*3];
    int moved=0,left=W,right=-1,top=H,bottom=-1;
    scene.fittingCount=1;
    memset(scene.fitting,0,sizeof(scene.fitting));
    scene.fitting[0].x=6;scene.fitting[0].z=5;scene.fitting[0].face=3;
    scene.fitting[0].kind=DM1_FITTING_MEDUSA;
    scene.fitting[0].left=72;scene.fitting[0].width=80;
    scene.fitting[0].top=32;scene.fitting[0].height=66;
    scene.waterTimeSeconds=0.0f;
    if(!draw(still))return 70;
    scene.waterTimeSeconds=0.4f;
    if(!draw(later))return 71;
    scene.waterTimeSeconds=0.0f;
    if(!draw(again))return 72;
    scene.fittingCount=0;
    for(int i=0;i<N;i++){
        float change=0;
        for(int c=0;c<3;c++){
            change+=fabsf(still[i*3+c]-later[i*3+c]);
            if(fabsf(still[i*3+c]-again[i*3+c])>1e-4f){fputs("the water is not repeatable\n",stderr);return 73;}
        }
        if(change<0.002f)continue;
        moved++;
        if(i%W<left)left=i%W;
        if(i%W>right)right=i%W;
        if(i/W<top)top=i/W;
        if(i/W>bottom)bottom=i/W;
    }
    printf("fountain: %d pixels move, columns %d to %d, rows %d to %d\n",moved,left/S,right/S,top/S,bottom/S);
    /* The basin lies in the lower half, and the stream reaches the mouth. */
    return moved>60*S*S&&left>=70*S&&right<154*S&&top>=60*S&&bottom<90*S?0:74;
}

/* Manacles three squares ahead and one to the left reach behind the wall
 * beside the party. They must not show through it. */
static int check_hidden_fitting(float *bare,float *hung)
{
    static uint8_t page[224*136];
    int through=0,seen=0;
    dm1_modern_scene_init(&scene);
    scene.sourceSmoothSurfaces=1;scene.carvedStone=1;
    for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
        if(!dm1_modern_scene_set_cell(&scene,x,z,!((z==5&&x>=5&&x<=8)||(z==4&&x>=6&&x<=7)),0))return 120;
    for(int y=0;y<136;y++)for(int x=0;x<224;x++)
        page[y*224+x]=x<32||x>=192||(y>=25&&y<=74&&(x<74||x>150))?1:y<50?3:2;
    scene.sourceSurfaceOwner=page;scene.sourceSurfaceOwnerStride=224;
    if(!draw(bare))return 121;
    scene.fittingCount=1;
    scene.fitting[0].x=8;scene.fitting[0].z=4;scene.fitting[0].face=3;
    scene.fitting[0].kind=DM1_FITTING_MANACLES;
    scene.fitting[0].left=56;scene.fitting[0].width=112;
    scene.fitting[0].top=32;scene.fitting[0].height=66;
    if(!draw(hung))return 122;
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        const int i=(y*W+x)*3;
        if(fabsf(bare[i]-hung[i])<0.004f)continue;
        if(x<31*S)through++;else seen++;
    }
    printf("distant manacles: %d pixels, %d through the nearest wall\n",seen,through);
    return seen>50*S*S&&!through?0:123;
}

/* A painted grate one square ahead covers manacles on the wall behind it, and
 * a painted door three squares ahead has its own light where the corridor goes
 * on behind it. */
static int check_painted_door(float *bare,float *hung)
{
    static uint8_t page[224*136],paint[224*136*4],code[224*136];
    int behind=0,over=0,black=0,cool=0;
    dm1_modern_scene_init(&scene);
    scene.sourceSmoothSurfaces=1;scene.carvedStone=1;
    for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
        if(!dm1_modern_scene_set_cell(&scene,x,z,!(z==5&&x>=5&&x<=7),0))return 130;
    memset(code,255,sizeof(code));memset(paint,0,sizeof(paint));
    for(int y=0;y<136;y++)for(int x=0;x<224;x++){
        const int i=y*224+x;
        page[i]=x<60||x>=164||(y>=20&&y<90)?1:y<50?3:2;
        if(x<66||x>=158||y<18||y>=100||(x%22>=8&&y%20>=8))continue;
        page[i]=0;code[i]=209;memset(paint+i*4,110,3);paint[i*4+3]=255;
    }
    scene.sourceSurfaceOwner=page;scene.sourceSurfaceOwnerStride=224;
    scene.sourceFramePaint=1;scene.sourceWallOrnamentsRgba=paint;scene.sourceWallBevel=code;
    if(!draw(bare))return 131;
    scene.fittingCount=1;
    scene.fitting[0].x=7;scene.fitting[0].z=5;scene.fitting[0].face=3;
    scene.fitting[0].kind=DM1_FITTING_MANACLES;
    scene.fitting[0].left=56;scene.fitting[0].width=112;
    scene.fitting[0].top=32;scene.fitting[0].height=66;
    if(!draw(hung))return 132;
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        const int i=(y*W+x)*3,at=(y/S)*224+x/S;
        /* The edge of a bar lies within one source pixel. */
        if(x/S<1||x/S>222||y/S<1||y/S>134)continue;
        const int bar=code[at]==209&&code[at-1]==209&&code[at+1]==209&&code[at-224]==209&&code[at+224]==209;
        if(bar)cool+=hung[i+2]*3.0f>hung[i];
        if(fabsf(bare[i]-hung[i])<0.004f)continue;
        if(bar)over++;else behind++;
    }
    /* A long corridor behind a wooden door. */
    scene.fittingCount=0;
    for(int x=8;x<15;x++)if(!dm1_modern_scene_set_cell(&scene,x,5,0,0))return 133;
    memset(code,255,sizeof(code));memset(paint,0,sizeof(paint));
    for(int y=0;y<136;y++)for(int x=0;x<224;x++){
        const int i=y*224+x;
        page[i]=x<80||x>=144?1:y<50?3:2;
        if(x<90||x>=134||y<30||y>=68)continue;
        page[i]=0;code[i]=207;memset(paint+i*4,110,3);paint[i*4+3]=255;
    }
    if(!draw(bare))return 134;
    for(int y=34*S;y<64*S;y++)for(int x=94*S;x<130*S;x++)black+=bare[(y*W+x)*3]<0.002f;
    printf("painted doors: manacles %d pixels behind and %d over the bars, %d cool, %d black\n",behind,over,cool,black);
    return behind>20*S*S&&!over&&cool&&!black?0:135;
}

/* The frame of the door the party stands in, seen from its side (G086): lit
 * stone like the wall behind it, with the black slot of the door. */
static int check_own_door(float *out)
{
    static uint8_t page[224*136],paint[224*136*4],code[224*136];
    double post=0,wall=0,slot=0;
    dm1_modern_scene_init(&scene);
    scene.sourceSmoothSurfaces=1;scene.carvedStone=1;
    for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
        if(!dm1_modern_scene_set_cell(&scene,x,z,!(x==5&&z==5),0))return 140;
    memset(code,255,sizeof(code));memset(paint,0,sizeof(paint));
    for(int y=0;y<136;y++)for(int x=0;x<224;x++){
        const int i=y*224+x;
        page[i]=y<9?3:y<119?1:2;
        if(x<96||x>=128||y<7||y>=123)continue;
        page[i]=0;code[i]=200;memset(paint+i*4,x>=109&&x<115?0:170,3);paint[i*4+3]=255;
    }
    scene.sourceSurfaceOwner=page;scene.sourceSurfaceOwnerStride=224;
    scene.sourceFramePaint=1;scene.sourceWallOrnamentsRgba=paint;scene.sourceWallBevel=code;
    if(!draw(out))return 141;
    for(int y=20*S;y<110*S;y++)for(int x=0;x<8*S;x++){
        post+=out[(y*W+x+98*S)*3]+out[(y*W+x+118*S)*3];
        wall+=out[(y*W+x+84*S)*3]+out[(y*W+x+132*S)*3];
        if(x<4*S)slot+=4*out[(y*W+x+110*S)*3];
    }
    printf("own door: post %.2f and slot %.3f of the wall\n",post/wall,slot/wall);
    return post>0.5*wall&&post<1.6*wall&&slot<0.05*wall?0:142;
}

/* A burning creature one square ahead lights the stone around it. */
static int check_fire(float *plain,float *lit)
{
    Dm1ModernCamera camera={0};
    float at[DM1_MODERN_FIRES][4],color[DM1_MODERN_FIRES][4];
    Dm1ModernPrimitive *flame=&scene.primitives[0];
    double red=0,blue=0;
    int darker=0;
    if(!draw(plain))return 80;
    scene.fireCount=1;
    scene.fireAt[0][0]=5.9f;scene.fireAt[0][1]=-0.2f;scene.fireAt[0][2]=5.5f;scene.fireAt[0][3]=0.6f;
    scene.fireColor[0][0]=1.0f;scene.fireColor[0][1]=0.26f;scene.fireColor[0][2]=0.045f;
    if(!draw(lit))return 81;
    scene.fireCount=0;
    for(int i=0;i<N;i++){
        red+=lit[i*3]-plain[i*3];blue+=lit[i*3+2]-plain[i*3+2];
        darker+=lit[i*3]<plain[i*3]-0.001f;
    }
    printf("fire: %.1f red and %.1f blue added, %d pixels darker\n",red,blue,darker);
    if(red<0.002*N||red<5*blue||darker)return 82;
    camera.x=5.5f;camera.z=5.5f;camera.fieldOfViewRadians=1.1f;
    const int count=scene.primitiveCount;
    const Dm1ModernPrimitive kept=*flame;
    memset(flame,0,sizeof(*flame));
    flame->kind=DM1_MODERN_CREATURE;flame->sourceCreatureMesh=1;flame->sourceCreatureType=11;
    flame->x=7.0f;flame->z=5.5f;flame->y=-0.1f;flame->width=0.7f;flame->height=0.8f;
    scene.primitiveCount=1;
    int fires=dm1_modern_resting_fires(&scene,&camera,at,color);
    printf("fire: %d, %.2f ahead and %.2f beside\n",fires,at[0][0]-5.5f,at[0][2]-5.5f);
    /* A band repeats the flame, but the view has lit it already. */
    scene.fireCount=1;
    if(fire_lights(&scene,&camera,1).count!=1||fire_lights(&scene,&camera,0).count!=2)fires=0;
    scene.fireCount=0;
    flame->sourceCreatureType=10;
    if(fires!=1||dm1_modern_resting_fires(&scene,&camera,at,color))fires=0;
    *flame=kept;scene.primitiveCount=count;
    return fires==1?0:83;
}

int main(void)
{
    float *base=calloc(N*3,sizeof(float)),*carved=calloc(N*3,sizeof(float));
    float *again=calloc(N*3,sizeof(float));
    if(!base||!carved||!again)return 1;
    if(!SDL_Init(SDL_INIT_VIDEO)){
        SDL_Quit();SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"offscreen");
        if(!SDL_Init(SDL_INIT_VIDEO))return 77;
    }
    dm1_modern_scene_init(&scene);
    scene.sourceSmoothSurfaces=1;
    for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
        if(!dm1_modern_scene_set_cell(&scene,x,z,!(x>=3&&x<=5&&z==5),0))return 2;
    for(int y=0;y<136;y++)for(int x=0;x<224;x++)
        owner[y*224+x]=x>=LEFT&&x<=RIGHT&&y>=TOP&&y<=BOTTOM?1:y<40?3:2;
    scene.sourceSurfaceOwner=owner;scene.sourceSurfaceOwnerStride=224;
    if(!draw(base)){
        if(adapter.unavailable)return 77;
        return 3;
    }
    scene.carvedStone=1;
    if(!draw(carved)){fputs("carved render failed\n",stderr);return 4;}
    if(!memcmp(base,carved,N*3*sizeof(float))){fputs("carving changed nothing\n",stderr);return 5;}

    /* PC34 walls have four courses. Three joints must stay on their rows. */
    double courses=0,rgb[3],sum[3]={0};
    for(int k=0;k<4;k++){
        double level=row_level(carved,TOP+(2*k+1)*(BOTTOM+1-TOP)/8,rgb);
        if(level<=0)return 6;
        courses+=level/4;
        for(int c=0;c<3;c++)sum[c]+=rgb[c];
    }
    for(int k=1;k<4;k++){
        double joint=1e9;
        for(int d=-5;d<=5;d++){
            double level=row_level(carved,TOP+k*(BOTTOM+1-TOP)/4+d,NULL);
            if(level<0)return 7;
            if(level<joint)joint=level;
        }
        printf("joint %d: %.3f of the course level\n",k,joint/courses);
        if(joint>0.75*courses){fputs("course joint missing\n",stderr);return 8;}
    }
    /* The party torch is warm, and stronger near the top right. */
    if(sum[0]<1.5*sum[2]){fputs("torch is not warm\n",stderr);return 9;}
    double near=0,far=0;
    for(int y=0;y<30*S;y++)for(int x=0;x<40*S;x++){
        near+=carved[(((TOP+2)*S+y)*W+(RIGHT-42)*S+x)*3];
        far+=carved[(((BOTTOM-32)*S+y)*W+(LEFT+2)*S+x)*3];
    }
    if(near<1.2*far){fputs("torch has no falloff\n",stderr);return 10;}

    /* F0337 selects a darker palette bank. The stone must follow it. */
    scene.sourceRoomWhite=scene.sourceRoomWhite/2;
    if(!draw(again))return 11;
    if(row_level(again,64,NULL)>0.5*row_level(carved,64,NULL)){
        fputs("stone ignores the palette light\n",stderr);return 12;}
    dm1_modern_scene_init(&scene);
    scene.sourceSmoothSurfaces=1;
    for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
        if(!dm1_modern_scene_set_cell(&scene,x,z,!(x>=3&&x<=5&&z==5),0))return 13;
    scene.sourceSurfaceOwner=owner;scene.sourceSurfaceOwnerStride=224;
    /* Without the request the shared materials return exactly. */
    if(!draw(again))return 14;
    if(memcmp(base,again,N*3*sizeof(float))){fputs("shared materials changed\n",stderr);return 15;}
    /* The carried light must reach items whichever way the party faces. */
    double least=1e9,most=0;
    for(int k=0;k<4;k++){
        double level=item_level(again,k);
        if(level<=0)return 16;
        if(level<least)least=level;
        if(level>most)most=level;
    }
    printf("floor item: darkest facing has %.2f of the brightest\n",least/most);
    if(least<0.6*most){fputs("floor item ignores the torch\n",stderr);return 17;}
    for(unsigned kind=2;kind<=3;kind++){
        int gaps=floor_gaps(again,kind);
        printf("%s: %d pixels without a surface\n",kind==2?"pit":"stairs",gaps);
        if(gaps){fputs("the floor has a gap\n",stderr);return 18;}
    }
    int marked=check_fixtures(again);
    if(marked)return marked;
    int rooms=check_rooms(carved,again);
    if(rooms)return rooms;
    int foot=check_foot(carved,again);
    if(foot)return foot;
    int text=check_text(carved,again);
    if(text)return text;
    int beside=check_beside(carved,again);
    if(beside)return beside;
    int roof=check_roof_and_plate(again);
    if(roof)return roof;
    int pit=check_fire_pit(again);
    if(pit)return pit;
    int corner=check_corner(again);
    if(corner){fprintf(stderr,"wall corner failed: %d\n",corner);return corner;}
    int distance=check_distance(again);
    if(distance){fprintf(stderr,"distant wall failed: %d\n",distance);return distance;}
    int hidden=check_hidden_fitting(carved,again);
    if(!hidden)hidden=check_own_door(again);
    if(!hidden)hidden=check_painted_door(carved,again);
    if(hidden){fprintf(stderr,"hidden fitting failed: %d\n",hidden);return hidden;}
    int lying=check_lying(again);
    if(lying){fprintf(stderr,"flask on the floor failed: %d\n",lying);return lying;}
    scene.carvedStone=1;
    int fountain=check_fountain(carved,again);
    if(fountain){fprintf(stderr,"fountain failed: %d\n",fountain);return fountain;}
    int fire=check_fire(carved,again);
    if(fire){fprintf(stderr,"fire light failed: %d\n",fire);return fire;}
    int side=check_bands();
    if(side){fprintf(stderr,"side bands failed: %d\n",side);return side;}
    dm1_modern_gl_adapter_destroy(&adapter);
    free(base);free(carved);free(again);
    SDL_Quit();
    puts("carved stone: ok");
    return 0;
}
