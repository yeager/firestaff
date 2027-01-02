#include "dm1_modern_side_marks.h"
#include "dm1_modern_soft_pixels.h"

#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

/* The canvas of 712 x 200 holds the 136-line view from line 33 on. The wall
 * ahead (view wall D1C) covers x 32 to 192 and y 9 to 120 of the view at a
 * distance of 1.8125 squares, and the horizon is at line 37.1. */
enum { WIDTH=712, HEIGHT=200, VIEW_Y=33, PAGE_W=224, PAGE_H=136,
       CELL=4, GRID_W=WIDTH/CELL, GRID_H=HEIGHT/CELL };
/* The material numbers of stone in the alpha channel. */
enum { WALL=0, FLOOR=1, LEAF=2, CEILING=7 };
#define WALL_DEPTH DM1_SIDE_WALL_DEPTH
#define HORIZON 37.1f
/* The middle column of the view and the focal length of the stone camera. */
#define CENTER 308.0f
#define FOCAL 290.0f
/* Brings the mean of the grain to one. */
#define WOOD 1.27f

static float ramp(float low,float high,float x)
{
    x=(x-low)/(high-low);
    x=x<0.0f?0.0f:x>1.0f?1.0f:x;
    return x*x*(3.0f-2.0f*x);
}

static uint16_t half(float value)
{
    union { float f; uint32_t u; } bits={value};
    if(!(value>6.1e-5f))return 0;
    if(value>65504.0f)return 0x7bffu;
    return (uint16_t)(((bits.u>>13)&0x3ffu)|((((bits.u>>23)&255u)-112u)<<10));
}

void dm1_modern_side_linear(uint16_t *out,const uint8_t *rgba,float gain)
{
    for(int c=0;c<3;c++)out[c]=half(powf(rgba[c]/255.0f,2.2f)*gain);
    out[3]=half(1.0f);
}

typedef struct { float cover,dark,light,color[3]; } Sample;

static Sample sample(const uint8_t *page,const float (*color)[3],const float *bright,
    float x,float y)
{
    Sample s={0};
    x-=0.5f;y-=0.5f;
    const int ix=(int)floorf(x),iy=(int)floorf(y);
    const float fx=x-ix,fy=y-iy;
    for(int j=0;j<2;j++)for(int i=0;i<2;i++){
        const int px=ix+i,py=iy+j;
        if(px<0 || py<0 || px>=PAGE_W || py>=PAGE_H)continue;
        const unsigned mark=page[py*PAGE_W+px];
        if(mark==255u)continue;
        const float w=(i?fx:1.0f-fx)*(j?fy:1.0f-fy);
        if(mark&128u){
            if(bright[mark&31u]>0.5f)s.light+=w;else s.dark+=w;
            continue;
        }
        s.cover+=w;
        for(int c=0;c<3;c++)s.color[c]+=w*color[mark&31u][c];
    }
    return s;
}

/* The opening that door_geometry in dm1_modern_gl.c leaves. The panel of a D1
 * door covers rows 18 to 104 of the original view and ends three rows below
 * the line where the floor of its square meets a wall at that depth. */
static const float DOOR_JAMB=0.12f,DOOR_TOP=0.033f,DOOR_WIDTH=0.76f,DOOR_HEIGHT=1.0f;

/* The light of the stone in coarse cells, without its joints and grain. With
 * doors set, stone that shows through the opening of a door is left out: it
 * lies further away, in another light. */
static float level[GRID_H][GRID_W];
static int left,right;

static int light_of_stone(const uint8_t *rgba,int scale,int first,int last,
    const Dm1ModernSideColumn *columns,int tag,int doors)
{
    static uint8_t used[GRID_W];
    const int cell=CELL*scale,step=scale>2?scale/2:1;
    left=GRID_W;right=-1;
    memset(used,0,sizeof(used));
    for(int x=first;x<last;x++)if(tag==FLOOR || columns[x].page!=-1)used[x/cell]=1;
    for(int gx=0;gx<GRID_W;gx++){
        int near=0;
        for(int i=-2;i<=2;i++)near|=gx+i>=0 && gx+i<GRID_W && used[gx+i];
        if(!near || gx*cell+cell>last || gx*cell<first){
            for(int gy=0;gy<GRID_H;gy++)level[gy][gx]=-1.0f;
            continue;
        }
        if(gx<left)left=gx;
        right=gx;
        for(int gy=0;gy<GRID_H;gy++){
            float sum=0.0f;
            int count=0;
            for(int x=0;x<cell;x+=step)for(int y=0;y<cell;y+=step){
                const Dm1ModernSideColumn *column=&columns[gx*cell+x];
                if(doors && column->page>=0 && column->along>DOOR_JAMB &&
                   column->along<DOOR_JAMB+DOOR_WIDTH)break;
                const uint8_t *p=rgba+((size_t)(gy*cell+y)*WIDTH*scale+gx*cell+x)*4u;
                if(p[3]!=tag)continue;
                sum+=0.2126f*p[0]+0.7152f*p[1]+0.0722f*p[2];
                count++;
            }
            level[gy][gx]=count?sum/count:-1.0f;
        }
    }
    if(right<left)return 0;
    /* A wide door or plate hides the stone behind it. Let the light around
     * it grow inward one cell at a time. */
    for(int again=1,round=0;again && round<GRID_H;round++){
        static float grown[GRID_H][GRID_W];
        again=0;
        for(int gy=0;gy<GRID_H;gy++)for(int gx=left;gx<=right;gx++){
            float sum=0.0f;
            int count=0;
            grown[gy][gx]=level[gy][gx];
            if(level[gy][gx]>=0.0f)continue;
            for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
                if(gy+j<0 || gy+j>=GRID_H || gx+i<left || gx+i>right ||
                   level[gy+j][gx+i]<0.0f)continue;
                sum+=level[gy+j][gx+i];
                count++;
            }
            if(count){grown[gy][gx]=sum/count;again=1;}
        }
        for(int gy=0;gy<GRID_H;gy++)
            memcpy(&level[gy][left],&grown[gy][left],sizeof(float)*(size_t)(right-left+1));
    }
    return 1;
}

/* The mean of the grid cells around that hold stone. */
static float light_at(int x,int y,int scale)
{
    float light=0.0f,weight=0.0f;
    const float gx=(x+0.5f)/(CELL*scale)-0.5f,gy=(y+0.5f)/(CELL*scale)-0.5f;
    const int ix=(int)floorf(gx),iy=(int)floorf(gy);
    for(int j=-1;j<=2;j++)for(int i=-1;i<=2;i++){
        const int cx=ix+i,cy=iy+j;
        if(cx<left || cx>right || cy<0 || cy>=GRID_H || level[cy][cx]<0.0f)continue;
        const float dx=(gx-cx)*0.5f,dy=(gy-cy)*0.5f;
        const float w=(1.0f-dx*dx)*(1.0f-dy*dy)+0.01f;
        light+=w*level[cy][cx];
        weight+=w;
    }
    light=weight>0.0f?light/weight/60.0f:0.3f;
    return light<0.10f?0.10f:light>1.25f?1.25f:light;
}

void dm1_modern_side_marks_draw(uint8_t *rgba,int scale,int first,int last,
    const Dm1ModernSideColumn *columns,const uint8_t (*pages)[224*136],
    const uint8_t (*palette)[3],uint16_t *linear,float gain)
{
    float color[32][3],bright[32],most=1.0f;
    if(!rgba || !columns || !pages || !palette || scale<1 || first<0 ||
       last>WIDTH*scale || first>=last)return;
    for(int i=0;i<32;i++){
        for(int c=0;c<3;c++)color[i][c]=palette[i][c];
        bright[i]=0.2126f*color[i][0]+0.7152f*color[i][1]+0.0722f*color[i][2];
        if(i>=16 && bright[i]>most)most=bright[i];
    }
    for(int i=0;i<32;i++)bright[i]/=most;
    if(!light_of_stone(rgba,scale,first,last,columns,WALL,0))return;
    for(int x=first;x<last;x++){
        const Dm1ModernSideColumn *column=&columns[x];
        if(column->page<0 || !(column->depth>0.1f))continue;
        const uint8_t *page=pages[column->page];
        const float sx=32.0f+160.0f*column->along,ratio=column->depth/WALL_DEPTH;
        int top=(int)((VIEW_Y+HORIZON+(9.0f-HORIZON)/ratio)*scale);
        int bottom=(int)((VIEW_Y+HORIZON+(120.0f-HORIZON)/ratio)*scale)+1;
        if(top<0)top=0;
        if(bottom>HEIGHT*scale)bottom=HEIGHT*scale;
        for(int y=top;y<bottom;y++){
            const size_t at=(size_t)y*WIDTH*scale+x;
            uint8_t *out=rgba+at*4u;
            if(out[3])continue;
            const float sy=((y+0.5f)/scale-VIEW_Y-HORIZON)*ratio+HORIZON;
            Sample s=sample(page,color,bright,sx,sy);
            /* Smooth the dither of a page in stone colors. */
            if(sx>=1.0f && sy>=1.0f && sx<PAGE_W-1 && sy<PAGE_H-1 &&
               page[(int)sy*PAGE_W+(int)sx]<16u)for(int i=0;i<4;i++){
                const Sample more=sample(page,color,bright,sx+(i&1?0.9f:-0.9f),sy+(i&2?0.6f:-0.6f));
                s.cover+=more.cover;
                for(int c=0;c<3;c++)s.color[c]+=more.color[c];
                if(i==3){s.cover/=5.0f;for(int c=0;c<3;c++)s.color[c]/=5.0f;}
            }
            const float shade=s.cover<0.98f?sample(page,color,bright,sx-1.6f,sy-1.8f).cover:0.0f;
            if(s.cover<=0.0f && s.dark<=0.0f && s.light<=0.0f && shade<=0.0f)continue;
            const float light=light_at(x,y,scale);
            const float cover=ramp(0.25f,0.75f,s.cover);
            const float shadow=1.0f-0.55f*ramp(0.1f,1.0f,shade)*(1.0f-cover);
            const float cut=1.0f-0.86f*ramp(0.15f,0.75f,s.dark);
            const float edge=0.55f*ramp(0.2f,0.9f,s.light);
            /* Light from above catches the upper edge of a fitting. */
            const float above=s.cover>0.0f?sample(page,color,bright,sx-0.8f,sy-0.9f).cover:0.0f;
            const float relief=1.0f+0.28f*(1.0f-ramp(0.2f,0.9f,above));
            for(int c=0;c<3;c++){
                float v=out[c]*shadow*cut;
                v+=edge*(0.6f*v+26.0f*light);
                if(cover>0.0f)
                    v+=(light*relief*s.color[c]/s.cover-v)*cover;
                out[c]=(uint8_t)(v>255.0f?255.0f:v);
            }
            if(linear)dm1_modern_side_linear(linear+at*4u,out,gain);
        }
    }
}

/* The colored part of a button picture, from its first to its last pixel. */
static int button_body(const uint8_t *page,const float (*color)[3],int body[4])
{
    int found=0;
    for(int y=0;y<DM1_MODERN_BUTTON_H;y++)for(int x=0;x<DM1_MODERN_BUTTON_W;x++){
        const uint8_t index=page[y*PAGE_W+DM1_MODERN_BUTTON_X+x];
        if(index==255u)continue;
        const float *c=color[index&31u];
        if(c[0]<64.0f || c[2]*2.0f>c[0])continue;
        if(!found || x<body[0])body[0]=x;
        if(!found || x>=body[1])body[1]=x+1;
        if(!found)body[2]=y;
        body[3]=y+1;
        found=1;
    }
    return found;
}

/* One column of a button on the right jamb. In the D1 view the 8x9 button
 * reaches from 0.29 to 0.40 of the height of the panel (DUNVIEW.C F0110,
 * GRAPHICS.DAT item 696 zone 1953) and fills half the width of the jamb.
 * It is bronze in a dark hole, as in the middle view. */
static void button_column(uint8_t *rgba,int scale,int x,float jamb,float high,float lines,
    const int body[4],uint16_t *linear,float gain)
{
    static const float edge=0.28f,top=0.29f,tall=0.105f,bronze[3]={150.0f,80.0f,36.0f};
    const float px=(jamb-edge)/(1.0f-2.0f*edge)*DM1_MODERN_BUTTON_W;
    /* One pixel of hole around the button. */
    const float aside=fabsf(px-0.5f*(body[0]+body[1]))-0.5f*(body[1]-body[0]);
    if(aside>1.3f)return;
    int from=(int)floorf((high+(top-0.02f)*lines)*scale);
    int to=(int)ceilf((high+(top+tall+0.05f)*lines)*scale);
    if(from<0)from=0;
    if(to>HEIGHT*scale)to=HEIGHT*scale;
    for(int y=from;y<to;y++){
        const size_t at=(size_t)y*WIDTH*scale+x;
        uint8_t *out=rgba+at*4u;
        if(out[3]!=WALL)continue;
        const float py=(((y+0.5f)/scale-high)/lines-top)/tall*DM1_MODERN_BUTTON_H;
        const float over=fabsf(py-0.5f*(body[2]+body[3]))-0.5f*(body[3]-body[2]);
        const float beside=aside>over?aside:over;
        const float hole=1.0f-ramp(0.9f,1.2f,beside),cover=1.0f-ramp(-0.35f,0.15f,beside);
        if(hole<=0.0f)continue;
        /* The edge is round and turns away from the light. */
        const float light=light_at(x,y,scale)*(0.6f+0.4f*(1.0f-ramp(-1.2f,-0.1f,beside)));
        for(int c=0;c<3;c++){
            float v=out[c]*(1.0f-0.97f*hole);
            v+=(light*bronze[c]-v)*cover;
            out[c]=(uint8_t)(v>255.0f?255.0f:v);
        }
        if(linear)dm1_modern_side_linear(linear+at*4u,out,gain);
    }
}

/* Sixteenths of a square. */
static int distance_code(float depth)
{
    return depth<=0.0625f?1:depth>=15.9f?255:(int)(depth*16.0f+0.5f);
}

static int thing_material(int material)
{
    return material>LEAF && material!=CEILING;
}

/* A limb can reach out of the rectangle of its creature. Such a pixel takes
 * the distance of the thing that it hangs together with. */
static void note_limbs(uint8_t *out,const uint8_t *rgba,int width,int height,
    int first,int last)
{
    static uint32_t *queue;
    static size_t capacity;
    size_t tail=0;
    const size_t bytes=(size_t)width*height;
    int any=0;
    for(size_t at=0;at<bytes && !any;at++)any=out[at]!=0;
    if(!any)return;
    if(bytes>capacity){
        uint32_t *next=(uint32_t *)realloc(queue,bytes*sizeof(*queue));
        if(!next)return;
        queue=next;capacity=bytes;
    }
    for(int y=0;y<height;y++)for(int x=first;x<last;x++){
        const size_t at=(size_t)y*width+x;
        if(!out[at])continue;
        if((x>first && !out[at-1]) || (x+1<last && !out[at+1]) ||
           (y>0 && !out[at-width]) || (y+1<height && !out[at+width]))queue[tail++]=(uint32_t)at;
    }
    for(size_t head=0;head<tail;head++){
        static const int stepX[4]={1,-1,0,0},stepY[4]={0,0,1,-1};
        const size_t at=queue[head];
        const int x=(int)(at%(size_t)width),y=(int)(at/(size_t)width);
        for(int i=0;i<4;i++){
            const int nx=x+stepX[i],ny=y+stepY[i];
            if(nx<first || nx>=last || ny<0 || ny>=height)continue;
            const size_t next=(size_t)ny*width+nx;
            if(out[next] || !thing_material(rgba[next*4u+3u]))continue;
            out[next]=out[at];
            /* Every pixel enters once, and those with a distance before it. */
            if(tail<bytes)queue[tail++]=(uint32_t)next;
        }
    }
}

void dm1_modern_side_things_note(uint8_t *out,const uint8_t *rgba,int scale,
    int first,int last,const Dm1ModernSideThing *things,int count)
{
    if(!out || !rgba || !things || scale<1 || first<0 || last>WIDTH*scale || first>=last)return;
    for(int y=0;y<HEIGHT*scale;y++)
        memset(out+(size_t)y*WIDTH*scale+first,0,(size_t)(last-first));
    for(int i=0;i<count;i++){
        const Dm1ModernSideThing *thing=&things[i];
        const int code=distance_code(thing->depth);
        int left=(int)floorf(fmaxf(thing->left,0.0f)*scale);
        int right=(int)ceilf(fminf(thing->right,WIDTH)*scale);
        const int top=(int)floorf(fmaxf(thing->top,0.0f)*scale);
        const int bottom=(int)ceilf(fminf(thing->bottom,HEIGHT)*scale);
        if(left<first)left=first;
        if(right>last)right=last;
        for(int y=top;y<bottom;y++)for(int x=left;x<right;x++){
            const size_t at=(size_t)y*WIDTH*scale+x;
            if(thing_material(rgba[at*4u+3u]) && (!out[at] || out[at]>code))
                out[at]=(uint8_t)code;
        }
    }
    note_limbs(out,rgba,WIDTH*scale,HEIGHT*scale,first,last);
}

void dm1_modern_side_things_page(float *page,int pageWidth,int pageHeight,
    const uint8_t *things,int scale,int left,int top)
{
    if(!page || pageWidth<1 || pageHeight<1)return;
    memset(page,0,sizeof(*page)*(size_t)pageWidth*pageHeight);
    if(!things || scale<1 || left<0 || top<0 || left+pageWidth>WIDTH || top+pageHeight>HEIGHT)return;
    for(int y=0;y<pageHeight;y++)for(int x=0;x<pageWidth;x++){
        int covered=0,nearest=0;
        for(int row=0;row<scale;row++){
            const uint8_t *at=things+((size_t)(top+y)*scale+row)*WIDTH*scale+(left+x)*scale;
            for(int i=0;i<scale;i++)if(at[i]){
                covered++;
                if(!nearest || at[i]<nearest)nearest=at[i];
            }
        }
        if(covered*2>=scale*scale)page[y*pageWidth+x]=nearest/16.0f;
    }
}

/* Whether a panel holds the strokes of an energy door, which are drawn in
 * bright yellow and cyan only (G0693 set 3). Then they are made ready. */
static int energy_panel(const uint8_t *page,const uint8_t (*palette)[3])
{
    static uint8_t kinds[PAGE_W*PAGE_H],colors[PAGE_W*PAGE_H][3];
    int all=0,vivid=0;
    memset(kinds,DM1_SOFT_NONE,sizeof(kinds));
    for(int y=0;y<88;y++)for(int x=0;x<96;x++){
        const int at=y*PAGE_W+x;
        if(page[at]==255u)continue;
        const uint8_t *c=palette[page[at]&31u];
        const int high=c[0]>c[1]?c[0]>c[2]?c[0]:c[2]:c[1]>c[2]?c[1]:c[2];
        const int low=c[0]<c[1]?c[0]<c[2]?c[0]:c[2]:c[1]<c[2]?c[1]:c[2];
        all++;
        if(high<60 || 2*(high-low)<high || c[1]*3<high*2)continue;
        vivid++;
        kinds[at]=DM1_SOFT_BOLT;
        /* Light keeps its own color beside the warm stone. */
        for(int k=0;k<3;k++)colors[at][k]=2*c[k]>=high?255u:0u;
    }
    if(vivid*2<=all)return 0;
    dm1_modern_bolts_prepare(kinds,(const uint8_t (*)[3])colors);
    return 1;
}

/* The colors around a point of a panel vote on its own color, as in the shader
 * of the middle view. An edge between two colors stays sharp, but it does not
 * follow the squares of the page. */
static Sample panel_sample(const uint8_t *page,const float (*color)[3],float x,float y)
{
    Sample s={0};
    float vote[32]={0},total=0.0f,sum=0.0f;
    x-=0.5f;y-=0.5f;
    const int ix=(int)floorf(x),iy=(int)floorf(y);
    for(int j=-1;j<=2;j++)for(int i=-1;i<=2;i++){
        const int px=ix+i,py=iy+j;
        const float dx=px-x,dy=py-y,d=dx*dx+dy*dy,near=1.0f-d*0.25f;
        if(near<=0.0f)continue;
        const float w=near*near*near;
        total+=w;
        if(px<0 || py<0 || px>=PAGE_W || py>=PAGE_H || page[py*PAGE_W+px]==255u)continue;
        vote[page[py*PAGE_W+px]&31u]+=w;
        s.cover+=w;
    }
    if(s.cover<=0.0f)return s;
    for(int k=0;k<32;k++)if(vote[k]>0.0f){
        const float share=vote[k]/s.cover,w=share*share*share;
        sum+=w;
        for(int c=0;c<3;c++)s.color[c]+=w*color[k][c];
    }
    s.cover/=total;
    for(int c=0;c<3;c++)s.color[c]*=s.cover/sum;
    return s;
}

static unsigned scatter(int x,int y,int z)
{
    unsigned h=(unsigned)x*374761393u+(unsigned)y*668265263u+(unsigned)z*1274126177u;
    h=(h^(h>>13))*1103515245u;
    return h^(h>>16);
}

/* The height of the plain rock in the stone maps (kind 3 in the bake shader of
 * dm1_modern_stone_gl.inc), on a coarse tile. The shader of the middle view
 * bends the rings of wood with it, so the same numbers give the same boards on
 * both sides of its edge. */
enum { ROCK=256, ROCK_SALT=250 };
static float rock[ROCK][ROCK];

static float rock_hash(int x,int y,int salt)
{
    uint32_t h=(uint32_t)x*0x8da6b343u^(uint32_t)y*0xd8163841u^(uint32_t)salt*0xcb1ab31fu;
    h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;
    return (float)((h^(h>>16))>>8)/16777215.0f;
}

static float rock_noise(float u,float v,int period,int salt)
{
    const float x=u*period,y=v*period;
    const int ix=(int)floorf(x),iy=(int)floorf(y);
    float fx=x-ix,fy=y-iy;
    fx=fx*fx*fx*(fx*(fx*6.0f-15.0f)+10.0f);
    fy=fy*fy*fy*(fy*(fy*6.0f-15.0f)+10.0f);
    const int x0=(ix%period+period)%period,y0=(iy%period+period)%period;
    const int x1=(x0+1)%period,y1=(y0+1)%period;
    const float a=rock_hash(x0,y0,salt),b=rock_hash(x1,y0,salt);
    const float c=rock_hash(x0,y1,salt),d=rock_hash(x1,y1,salt);
    return ((a+(b-a)*fx)*(1.0f-fy)+(c+(d-c)*fx)*fy)*2.0f-1.0f;
}

static float rock_sum(float u,float v,int period,int octaves,int salt,int ridge)
{
    float sum=0.0f,gain=0.5f;
    for(int i=0;i<octaves;i++,period*=2,gain*=0.5f){
        const float n=rock_noise(u,v,period,salt+i*17),top=1.0f-fabsf(n);
        sum+=gain*(ridge?top*top:n);
    }
    return sum;
}

static float rock_pits(float u,float v,int period,float amount,int salt)
{
    const float x=u*period,y=v*period;
    const int ix=(int)floorf(x),iy=(int)floorf(y);
    float depth=0.0f;
    for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
        const int qx=ix+i,qy=iy+j;
        const int wx=(qx%period+period)%period,wy=(qy%period+period)%period;
        if(rock_hash(wx,wy,salt+2)>amount)continue;
        const float r=0.16f+0.42f*rock_hash(wx,wy,salt+3);
        const float stretch=0.7f+0.6f*rock_hash(wx,wy,salt+4);
        const float dx=(x-qx-rock_hash(wx,wy,salt))*stretch;
        const float dy=(y-qy-rock_hash(wx,wy,salt+1))/stretch;
        const float d=sqrtf(dx*dx+dy*dy)/r;
        const float deep=(1.0f-ramp(0.35f,1.0f,d))*(0.45f+0.55f*rock_hash(wx,wy,salt+5));
        if(deep>depth)depth=deep;
    }
    return depth;
}

static void make_rock(void)
{
    static int made;
    if(made)return;
    made=1;
    const float moveX=floorf(rock_hash(0,0,ROCK_SALT+13)*64.0f)/64.0f;
    const float moveY=floorf(rock_hash(0,0,ROCK_SALT+14)*64.0f)/64.0f;
    const float offset=rock_hash(0,0,ROCK_SALT+10)-0.5f;
    for(int y=0;y<ROCK;y++)for(int x=0;x<ROCK;x++){
        const float u=(x+0.5f)/ROCK,v=(y+0.5f)/ROCK,a=u+moveX,b=v+moveY;
        const float warpX=rock_sum(u,v,10,3,11,0),warpY=rock_sum(u,v,10,3,23,0);
        const float broad=rock_sum(a,b,8,4,51,0);
        const float worn=rock_sum(a+0.02f*warpX,b+0.02f*warpY,12,4,61,1);
        const float cluster=ramp(-0.25f,0.35f,rock_sum(a,b,9,3,103,0));
        const float big=rock_pits(a,b,30,0.34f,81)*cluster;
        const float mid=0.62f*rock_pits(a,b,72,0.40f,91)*(0.35f+0.65f*cluster);
        const float height=0.036f+0.008f*offset+0.016f*broad+0.011f*(worn-0.55f)-
            0.015f*(big>mid?big:mid);
        const float value=height/0.0625f;
        rock[y][x]=value<0.0f?0.0f:value>1.0f?1.0f:value;
    }
}

static float rock_at(float u,float v)
{
    const float x=(u-floorf(u))*ROCK-0.5f,y=(v-floorf(v))*ROCK-0.5f;
    const int ix=(int)floorf(x),iy=(int)floorf(y);
    const float fx=x-ix,fy=y-iy;
    const int x0=ix&(ROCK-1),x1=(ix+1)&(ROCK-1),y0=iy&(ROCK-1),y1=(iy+1)&(ROCK-1);
    return (rock[y0][x0]*(1.0f-fx)+rock[y0][x1]*fx)*(1.0f-fy)+
        (rock[y1][x0]*(1.0f-fx)+rock[y1][x1]*fx)*fy;
}

/* The tone of a board from 0 to 1: bent growth rings and fine fibres, as in the
 * shader of the middle view. The place is in squares, the grain along y. */
static float grain_of_wood(float x,float y)
{
    const float bend=rock_at(x*0.8f,y*0.16f);
    const float fibre=rock_at(x*6.0f+0.3f,y*0.32f+0.1f);
    const float ring=0.5f+0.5f*sinf(95.0f*x+34.0f*bend);
    const float tone=0.25f+0.55f*(1.0f-ring*ring)+0.9f*(fibre-0.5f);
    return tone<0.0f?0.0f:tone>1.0f?1.0f:tone;
}

/* How much of a point lies on a crossed beam, with soft edges, and which one. */
static float on_beam(float x,float y,unsigned *kind)
{
    float part=0.0f;
    for(int j=0;j<3;j++)for(int i=0;i<3;i++){
        const unsigned found=dm1_modern_door_beam(x+0.5f*(i-1),y+2.0f+0.5f*(j-1));
        part+=found?1.0f/9.0f:0.0f;
        if(found && kind)*kind=found;
    }
    return part;
}

/* G0693's wooden panel draws its grain and the shade of its boards in the dark
 * gray of iron. Turn that gray into wood, and the white shine of gold into
 * gold. Dark gray between light gray belongs to a fitting. */
static int wooden_panel(const uint8_t *page,const uint8_t (*palette)[3],uint8_t *boards,uint8_t *stones)
{
    static uint8_t kinds[PAGE_W*88]; /* 1 wood, 2 dark, 3 bright, 4 gold */
    int count[32]={0},all=0,wood=0,brown=-1,gold=-1;
    for(int i=0;i<PAGE_W*88;i++){
        kinds[i]=0;
        if(page[i]==255u)continue;
        const uint8_t *c=palette[page[i]&31u];
        const int high=c[0]>c[1]?c[0]>c[2]?c[0]:c[2]:c[1]>c[2]?c[1]:c[2];
        const int low=c[0]<c[1]?c[0]<c[2]?c[0]:c[2]:c[1]<c[2]?c[1]:c[2];
        const int neutral=(high-low)*2<=high; /* The palette is warm. */
        all++;
        if(!neutral && c[0]*2>=c[1]*3 && c[0]*2>=c[2]*3 && c[1]*4>=c[0]){
            kinds[i]=1;wood++;
            if(++count[page[i]&31u]>(brown<0?0:count[brown]))brown=page[i]&31;
        }else if(neutral && high<93)kinds[i]=2;
        else if(c[2]*3<c[0] && c[1]*3>=c[0]*2){kinds[i]=4;gold=page[i]&31;}
        else kinds[i]=3;
    }
    if(wood*4<=all)return 0;
    memcpy(boards,page,PAGE_W*PAGE_H);
    for(int y=0;y<88;y++)for(int x=0;x<PAGE_W;x++){
        const int at=y*PAGE_W+x;
        int sides=0,yellow=0;
        if(kinds[at]<2 || kinds[at]>3)continue;
        for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++){
            if(x+i<0 || y+j<0 || x+i>=PAGE_W || y+j>=88)continue;
            const int kind=kinds[(y+j)*PAGE_W+x+i];
            if((kind>=3 || !kind) && !(i && j))sides|=i<0?1:i>0?2:j<0?4:j>0?8:0;
            yellow+=kind==4;
        }
        const uint8_t *c=palette[page[at]&31u];
        if(kinds[at]==2 && c[1]>=20u && (sides&3)!=3 && (sides&12)!=12)boards[at]=(uint8_t)brown;
        if(kinds[at]==3 && c[1]>=200u && yellow>=3)boards[at]=(uint8_t)gold;
    }
    /* Red between light gray or gold is a stone, and so are the dark pixels
     * between it and the gold: 1 is the lit side, 2 the other. */
    memset(stones,0,PAGE_W*PAGE_H);
    for(int turn=0;turn<9;turn++)for(int y=1;y<87;y++)for(int x=1;x+1<PAGE_W;x++){
        const int at=y*PAGE_W+x;
        const uint8_t *c=page[at]==255u?NULL:palette[page[at]&31u];
        const int red=c && c[0]>=160u && c[1]*5<c[0] && c[2]*5<c[0];
        int held=0,metal=-1;
        if(!c || stones[at] || (turn?kinds[at]!=1 && kinds[at]!=2 && c[0]>=48u:!red) ||
           (turn && !stones[at-1] && !stones[at+1] && !stones[at-PAGE_W] && !stones[at+PAGE_W]))continue;
        for(int way=-1;way<=1;way+=2)for(int step=1;step<=8 && x+way*step>=0 && x+way*step<PAGE_W;step++){
            const int next=at+way*step;
            if(page[next]==255u)break;
            const uint8_t *by=palette[page[next]&31u];
            if(kinds[next]==4 || (!turn && kinds[next]==3 && by[1]*5>=by[0]*2)){held++;metal=next;break;}
        }
        if(held==2){stones[at]=turn?2u:1u;boards[at]=page[metal];}
    }
    /* A rivet is a pixel or two. */
    for(int y=2;y<86;y++)for(int x=2;x<PAGE_W-2;x++){
        const int at=y*PAGE_W+x;
        int around=0;
        if(!stones[at] || stones[at]>2u)continue;
        for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++)around+=stones[at+j*PAGE_W+i]!=0;
        if(around<6)stones[at]=(uint8_t)(stones[at]+2u);
    }
    for(int at=0;at<PAGE_W*PAGE_H;at++)if(stones[at]>2u){stones[at]=0u;boards[at]=page[at];}
    /* The ragged rim of the picture is black or open. The boards go on there,
     * with the joints of the next whole row. */
    for(int y=0;y<88;y++)for(int x=0;x<PAGE_W;x++){
        const int inX=x<2?2:x>=PAGE_W-2?PAGE_W-3:x,inY=y<2?2:y>=84?83:y;
        const int at=y*PAGE_W+x;
        if((inX!=x || inY!=y) && (page[at]==255u || palette[page[at]&31u][0]<48u))
            boards[at]=boards[inY*PAGE_W+inX];
    }
    return 1;
}

/* The dressed stone above a door, four rows one square ahead (F0111's frame
 * top), with the dark joint to the leaf. */
static void lintel_column(uint8_t *rgba,int scale,int x,float depth,float high,
    float rows,float seen,uint16_t *linear,float gain,const uint8_t *things)
{
    static const float stone[3]={150.0f,109.0f,69.0f};
    const float px=((x+0.5f)/scale-CENTER)*depth/FOCAL;
    make_rock();
    for(int y=(int)((high-rows)*scale);y<(int)ceilf((high+(depth<2.8f?0.3f:0.6f)*rows)*scale);y++){
        if(y<0 || y>=HEIGHT*scale)continue;
        const size_t at=(size_t)y*WIDTH*scale+x;
        uint8_t *out=rgba+at*4u;
        if((out[3]!=CEILING && out[3]!=WALL && out[3]!=LEAF) ||
           (things && things[at] && things[at]<=distance_code(depth)))continue;
        /* Below its edge only what the leaf leaves open. */
        if((y+0.5f)/scale>=high && out[3]!=WALL)continue;
        const float v=((y+0.5f)/scale-high+rows)/rows;
        const float joint=1.0f-(depth<2.8f?0.82f:0.4f)*ramp(0.45f,0.90f,v),edge=1.0f-0.5f*(1.0f-ramp(0.0f,0.15f,v));
        const float pale=2.4f*rock_at(px*2.6f,(VIEW_Y-(y+0.5f)/scale)*depth/FOCAL*2.6f)-0.46f;
        const float light=(depth<2.8f?0.76f:0.50f)*seen*light_at(x,y,scale)*joint*edge*pale;
        for(int c=0;c<3;c++){
            const float lit=light*stone[c];
            out[c]=(uint8_t)(lit>255.0f?255.0f:lit);
        }
        if(linear)dm1_modern_side_linear(linear+at*4u,out,gain);
    }
}

void dm1_modern_side_doors_draw(uint8_t *rgba,int scale,int first,int last,
    const Dm1ModernSideColumn *columns,const Dm1ModernSideDoor *doors,
    const uint8_t (*pages)[224*136],const uint8_t (*palette)[3],
    uint16_t *linear,float gain,const uint8_t *things)
{
    const float jamb=DOOR_JAMB,top=DOOR_TOP,width=DOOR_WIDTH,height=DOOR_HEIGHT;
    /* Steel and painted wood look darker beside the stone than their colors
     * do. The middle view shows brown as the same red wood. */
    static const float steel[3]={0.46f,0.49f,0.61f},paint=0.80f,wood[3]={1.27f,0.65f,0.34f};
    float color[32][3],grate[32][3],panel[32][3],bright[32]={0};
    if(!rgba || !columns || !doors || !pages || !palette || scale<1 || first<0 ||
       last>WIDTH*scale || first>=last)return;
    for(int i=0;i<32;i++){
        const uint8_t *p=palette[i];
        const float luma=0.30f*p[0]+0.59f*p[1]+0.11f*p[2];
        const int brown=p[0]*2>=p[1]*3 && p[0]*2>=p[2]*3 && p[1]*4>=p[0];
        const int neutral=p[2]*2>=p[0] && p[1]*5>=p[0]*4 && p[0]>=p[2];
        for(int c=0;c<3;c++){
            color[i][c]=p[c];
            grate[i][c]=steel[c]*p[c];
            panel[i][c]=brown?luma*wood[c]:neutral?1.15f*steel[c]*p[c]:paint*p[c];
        }
        /* Yellow fittings are gold there, and their red rivets dark bronze. */
        const int yellow=p[2]*2<p[0] && p[1]*10>=p[0]*7 && p[1]*10<=p[0]*13;
        const int red=p[0]>=64u && p[1]*7<p[0] && p[2]*7<p[0];
        static const float gold[3]={0.98f,0.76f,0.40f},bronze[3]={0.30f,0.17f,0.08f};
        if(yellow || red)for(int c=0;c<3;c++)
            grate[i][c]=panel[i][c]=paint*(yellow?gold[c]:bronze[c])*p[0];
        /* Sapphires on a lock. */
        static const float blue[3]={0.14f,0.25f,0.95f};
        if(p[2]>=64u && p[0]*5<p[2] && p[1]*5<p[2])for(int c=0;c<3;c++)panel[i][c]=blue[c]*p[2];
    }
    if(!light_of_stone(rgba,scale,first,last,columns,WALL,1))return;
    static uint8_t boards[PAGE_W*PAGE_H],stones[PAGE_W*PAGE_H];
    int ready=-1,energy=0,timber=0,body[4]={0},button=0;
    for(int x=first;x<last;x++){
        const Dm1ModernSideColumn *column=&columns[x];
        if((column->page<0 && column->page!=DM1_SIDE_DOORWAY) || !(column->depth>0.1f))continue;
        /* An open door shows only the lintel it hangs in. */
        static const Dm1ModernSideDoor open={0.0f,1,0,0,0};
        const int shown=column->page>=0;
        const Dm1ModernSideDoor *door=shown?&doors[column->page]:&open;
        const uint8_t *page=shown?pages[column->page]:NULL;
        if(shown && ready!=column->page){
            ready=column->page;
            energy=door->seeThrough && energy_panel(page,palette);
            timber=!energy && wooden_panel(page,palette,boards,stones);
            if(timber)make_rock();
            button=door->button && button_body(page,(const float (*)[3])color,body);
        }
        if(shown && timber)page=boards;
        /* A wooden door with a barred window is see-through as well. */
        const float (*tone)[3]=(const float (*)[3])(door->seeThrough && !timber?grate:panel);
        const float gone=1.0f-door->closed;
        float u=(column->along-jamb)/width,bottom=1.0f;
        /* One square is 111 lines high at the depth of the wall ahead. */
        const float unit=111.0f*WALL_DEPTH/column->depth;
        const float high=VIEW_Y+HORIZON+(9.0f-HORIZON)*WALL_DEPTH/column->depth+top*unit;
        const float lines=height*unit;
        /* The stone of the shader goes black at this distance. */
        const float seen=powf(1.0f-ramp(4.6f,9.0f,column->depth),1.0f/2.2f);
        if(u>1.0f && button && seen>0.5f)button_column(rgba,scale,x,
            (column->along-jamb-width)/(1.0f-jamb-width),high,lines,body,linear,gain);
        if(u<0.0f || u>1.0f)continue;
        lintel_column(rgba,scale,x,column->depth,high,(column->depth<2.8f?0.045f:0.032f)*unit,seen,linear,gain,things);
        if(door->closed<=0.0f)continue;
        if(door->vertical)bottom=door->closed;
        else if(u<0.5f){u+=0.5f*gone;if(u>0.5f)continue;}
        else{u-=0.5f*gone;if(u<0.5f)continue;}
        int from=(int)floorf(high*scale),to=(int)ceilf((high+bottom*lines)*scale);
        if(from<0)from=0;
        if(to>HEIGHT*scale)to=HEIGHT*scale;
        for(int y=from;y<to;y++){
            const size_t at=(size_t)y*WIDTH*scale+x;
            uint8_t *out=rgba+at*4u;
            const int foot=out[3]==FLOOR && !door->seeThrough && y+1>=(high+0.967f*unit)*scale;
            if(out[3]!=LEAF && !foot && !(door->seeThrough && (out[3]<=LEAF || out[3]==CEILING ||
               (things && things[at]>distance_code(column->depth)))))continue;
            const float v=((y+0.5f)/scale-high)/lines;
            if(v<0.0f || v>=bottom)continue;
            const float px=u*96.0f,py=(door->vertical?v+gone:v)*88.0f;
            if(energy){
                dm1_modern_bolts_add(out,px,py);
                if(linear)dm1_modern_side_linear(linear+at*4u,out,gain);
                continue;
            }
            Sample s=panel_sample(page,tone,px,py);
            const float cover=ramp(0.25f,0.75f,s.cover);
            if(cover<=0.0f)continue;
            const float above=sample(page,tone,bright,px-0.8f,py-0.9f).cover;
            const float relief=1.0f+0.28f*(1.0f-ramp(0.2f,0.9f,above));
            float light=0.85f*seen*light_at(x,y,scale);
            /* The torch leaves the boards sooner than the stone. */
            if(timber && column->depth>2.8f)light*=0.72f;
            if(timber){
                /* Only the brown of the boards has grain, no metal. */
                const float brown=ramp(2.7f,3.4f,s.color[0]/(s.color[2]+1.0f));
                /* The same place in the wood as in the shader. */
                const float z=1.1125f+floorf(column->depth-0.8125f),wx=
                    ((x+0.5f)/scale-CENTER)*z/FOCAL,wy=(VIEW_Y-(y+0.5f)/scale)*z/FOCAL;
                const float plain=0.30f+0.70f*grain_of_wood(wx,wy);
                if(door->beams){
                    /* As in the shader: darker, with grain along the beam and
                     * a soft shadow on the boards below. */
                    static const float aged[3]={0.80f,0.74f,0.68f};
                    unsigned kind=1u;
                    const float beam=on_beam(px,py,&kind);
                    const float ax=kind==1u?1.0f:0.83f,ay=kind==1u?0.0f:kind==2u?0.558f:-0.558f;
                    const float shade=beam<1.0f?(1.0f-beam)*on_beam(px+1.0f,py-2.4f,NULL):0.0f;
                    const float along=0.30f+0.70f*grain_of_wood(
                        wx*ay-wy*ax+0.37f*(1.0f+ay),wx*ax+wy*ay+0.21f*(1.0f+ay));
                    light*=(1.0f+brown*(WOOD*(plain+(along-plain)*beam)-1.0f))*(1.0f-0.6f*shade);
                    for(int c=0;c<3;c++)s.color[c]*=1.0f+brown*beam*(aged[c]-1.0f);
                }else light*=1.0f+brown*(WOOD*plain-1.0f);
            }
            if(timber){
                float any=0.0f,side=0.0f;
                for(int j=-1;j<=2;j++)for(int i=-1;i<=2;i++){
                    const int qx=(int)floorf(px-0.5f)+i,qy=(int)floorf(py-0.5f)+j;
                    if(qx<0 || qy<0 || qx>=PAGE_W || qy>=88 || !stones[qy*PAGE_W+qx])continue;
                    const float dx=qx+0.5f-px,dy=qy+0.5f-py,d=1.0f-(dx*dx+dy*dy)*0.25f;
                    if(d<=0.0f)continue;
                    any+=d*d*d;
                    if(stones[qy*PAGE_W+qx]==1u)side+=d*d*d;
                }
                if(any>0.0f){
                    /* The weights add up to about pi. */
                    static const float ruby[3]={175.0f,24.0f,18.0f};
                    const float gem=ramp(0.38f,0.62f,any/3.14f);
                    const float facet=0.62f+0.38f*ramp(0.35f,0.65f,side/any);
                    for(int c=0;c<3;c++)s.color[c]+=(ruby[c]*facet*s.cover-s.color[c])*gem;
                }
            }
            for(int c=0;c<3;c++){
                const float lit=out[c]+(light*relief*s.color[c]/s.cover-out[c])*cover;
                out[c]=(uint8_t)(lit>255.0f?255.0f:lit);
            }
            if(linear)dm1_modern_side_linear(linear+at*4u,out,gain);
        }
    }
}

void dm1_modern_side_floor_draw(uint8_t *rgba,int scale,int first,int last,
    const Dm1ModernSideColumn *columns,const Dm1ModernSideFloor *floor,
    const uint8_t (*pages)[224*136],const uint8_t (*palette)[3],
    uint16_t *linear,float gain)
{
    /* The near edge of the square ahead lies at line 120 of the view. */
    static const float drop=(120.0f-HORIZON)*WALL_DEPTH;
    float color[32][3],bright[32]={0};
    if(!rgba || !columns || !floor || !pages || !palette || scale<1 || first<0 ||
       last>WIDTH*scale || first>=last || !(floor->focal>0.0f))return;
    for(int i=0;i<32;i++){
        for(int c=0;c<3;c++)color[i][c]=palette[i][c];
        /* The pure green is moss and the pure blue a puddle, as in the shader
         * of dm1_modern_gl.c, which draws most of these marks. */
        const float red=color[i][0],green=color[i][1],blue=color[i][2];
        if(green>1.5f*red && green>1.5f*blue){
            color[i][0]=0.30f*green;color[i][1]=0.35f*green;color[i][2]=0.10f*green;
        }else if(blue>1.5f*red && blue>1.5f*green){
            color[i][0]=0.18f*blue;color[i][1]=0.22f*blue;color[i][2]=0.25f*blue;
        }
    }
    if(!light_of_stone(rgba,scale,first,last,columns,FLOOR,0))return;
    for(int y=(int)((VIEW_Y+HORIZON+8.0f)*scale);y<HEIGHT*scale;y++){
        const float depth=drop/((y+0.5f)/scale-VIEW_Y-HORIZON);
        const int forward=(int)floorf(depth-floor->back+0.5f);
        if(forward<0 || forward>=DM1_SIDE_FLOOR_AHEAD)continue;
        const float near=depth-(float)(forward-1);
        const float sy=HORIZON+drop/near;
        for(int x=first;x<last;x++){
            const size_t at=(size_t)y*WIDTH*scale+x;
            uint8_t *out=rgba+at*4u;
            if(out[3]!=FLOOR || depth>columns[x].depth-0.01f)continue;
            const float across=((x+0.5f)/scale-floor->center)*depth/floor->focal;
            const int lane=(int)floorf(across+0.5f);
            if(lane<-DM1_SIDE_FLOOR_LANES || lane>DM1_SIDE_FLOOR_LANES)continue;
            const int page=floor->page[forward][lane+DM1_SIDE_FLOOR_LANES];
            if(page<0)continue;
            const Sample s=sample(pages[page],color,bright,
                112.0f+(across-lane)*floor->focal/near,sy);
            const float cover=ramp(0.25f,0.75f,s.cover);
            if(cover<=0.0f)continue;
            const float light=light_at(x,y,scale);
            /* The grain of the stone shows through what lies flat on it. */
            const float stone=(0.2126f*out[0]+0.7152f*out[1]+0.0722f*out[2])/(60.0f*light);
            const float grain=0.55f+0.45f*(stone>1.6f?1.6f:stone);
            for(int c=0;c<3;c++){
                const float v=out[c]+(light*grain*s.color[c]/s.cover-out[c])*cover;
                out[c]=(uint8_t)(v>255.0f?255.0f:v<0.0f?0.0f:v);
            }
            if(linear)dm1_modern_side_linear(linear+at*4u,out,gain);
        }
    }
}

/* The light of the spark in one cell. It comes and goes, each time at another
 * place, but never leaves its cell. */
static void spark(int iu,int iv,float u,float v,int layer,float seconds,float add[3])
{
    static const float reach=0.0784f;
    const unsigned own=scatter(iu,iv,layer);
    const float run=seconds*(1.4f+(own&255u)/200.0f)+(own>>8&255u)/255.0f;
    const int turn=(int)run;
    const unsigned h=scatter(iu,iv,turn*7+layer);
    const float dx=u-0.28f-0.44f*(h&255u)/255.0f,dy=v-0.28f-0.44f*(h>>8&255u)/255.0f;
    const float d2=dx*dx+dy*dy;
    if(d2>=reach || (h>>18&3u)==0)return;
    const float life=run-(float)turn,fall=1.0f-d2/reach,soft=fall*fall;
    const float core=soft*soft*soft,glow=4.0f*life*(1.0f-life)*(0.4f*soft+core);
    add[0]+=glow*(25.0f+90.0f*core);
    add[1]+=glow*((h>>16&3u)==0?240.0f:108.0f);
    add[2]+=glow*255.0f;
}

void dm1_modern_side_field_draw(uint8_t *rgba,int scale,int first,int last,
    const Dm1ModernSideColumn *columns,float seconds,const uint8_t *things)
{
    /* Two layers of cells of 6 pixels of the wall ahead. One has its rows and
     * one its columns moved, so that no grid shows. */
    enum { CELL_SIZE=6 };
    if(!rgba || !columns || scale<1 || first<0 || last>WIDTH*scale)return;
    for(int x=first;x<last;x++){
        const Dm1ModernSideColumn *column=&columns[x];
        if(column->page<0 || !(column->depth>0.1f))continue;
        const float ratio=column->depth/WALL_DEPTH,u=160.0f*column->along/CELL_SIZE+1.0f;
        const int iu=(int)u,layer=column->page*2;
        const float shift=(scatter(iu,0,layer+1)&255u)/256.0f;
        int top=(int)((VIEW_Y+HORIZON+(9.0f-HORIZON)/ratio)*scale);
        int bottom=(int)((VIEW_Y+HORIZON+(120.0f-HORIZON)/ratio)*scale)+1;
        if(top<0)top=0;
        if(bottom>HEIGHT*scale)bottom=HEIGHT*scale;
        const int code=distance_code(column->depth);
        /* The middle view shows no field more than three squares ahead. */
        const float share=1.0f-ramp(4.0f,5.6f,column->depth);
        if(share<=0.0f)continue;
        for(int y=top;y<bottom;y++){
            const size_t at=(size_t)y*WIDTH*scale+x;
            uint8_t *out=rgba+at*4u;
            if(things && things[at] && things[at]<code)continue;
            const float v=(((y+0.5f)/scale-VIEW_Y-HORIZON)*ratio+HORIZON-9.0f)/CELL_SIZE+1.0f;
            const int iv=(int)v;
            const float moved=u+(scatter(iv,1,layer)&255u)/256.0f,down=v+shift;
            /* A blue mist lies between them, as in draw_field_haze. */
            float add[3]={0.0f,8.0f,26.0f};
            /* A cell that the edge of the square cuts has no spark. */
            const float from=(int)moved-(moved-u);
            if(from>=1.0f && from<=160.0f/CELL_SIZE)
                spark((int)moved,iv,moved-(int)moved,v-iv,layer,seconds,add);
            if(iu<=(int)(160.0f/CELL_SIZE))spark(iu,(int)down,u-iu,down-(int)down,layer+1,seconds,add);
            for(int c=0;c<3;c++){
                const float value=out[c]*(1.0f-0.08f*share)+add[c]*share;
                out[c]=(uint8_t)(value>255.0f?255.0f:value);
            }
        }
    }
}
