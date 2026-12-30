#include "dm1_modern_side_marks.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

/* The canvas of 712 x 200 holds the 136-line view from line 33 on. The wall
 * ahead (view wall D1C) covers x 32 to 192 and y 9 to 120 of the view at a
 * distance of 1.8125 squares, and the horizon is at line 37.1. */
enum { WIDTH=712, HEIGHT=200, VIEW_Y=33, PAGE_W=224, PAGE_H=136,
       CELL=4, GRID_W=WIDTH/CELL, GRID_H=HEIGHT/CELL };
#define WALL_DEPTH 1.8125f
#define HORIZON 37.1f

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

void dm1_modern_side_marks_draw(uint8_t *rgba,int scale,int first,int last,
    const Dm1ModernSideColumn *columns,const uint8_t (*pages)[224*136],
    const uint8_t (*palette)[3],uint16_t *linear,float gain)
{
    static float level[GRID_H][GRID_W];
    static uint8_t used[GRID_W];
    float color[32][3],bright[32],most=1.0f;
    if(!rgba || !columns || !pages || !palette || scale<1 || first<0 ||
       last>WIDTH*scale || first>=last)return;
    for(int i=0;i<32;i++){
        for(int c=0;c<3;c++)color[i][c]=palette[i][c];
        bright[i]=0.2126f*color[i][0]+0.7152f*color[i][1]+0.0722f*color[i][2];
        if(i>=16 && bright[i]>most)most=bright[i];
    }
    for(int i=0;i<32;i++)bright[i]/=most;
    /* The light of the stone, without its joints and grain. */
    const int cell=CELL*scale,step=scale>2?scale/2:1;
    int left=GRID_W,right=-1;
    memset(used,0,sizeof(used));
    for(int x=first;x<last;x++)if(columns[x].page>=0)used[x/cell]=1;
    for(int gx=0;gx<GRID_W;gx++){
        int near=0;
        for(int i=-2;i<=2;i++)near|=gx+i>=0 && gx+i<GRID_W && used[gx+i];
        if(!near || gx*cell+cell>last || gx*cell<first)continue;
        if(gx<left)left=gx;
        right=gx;
        for(int gy=0;gy<GRID_H;gy++){
            float sum=0.0f;
            int count=0;
            for(int y=0;y<cell;y+=step)for(int x=0;x<cell;x+=step){
                const uint8_t *p=rgba+((size_t)(gy*cell+y)*WIDTH*scale+gx*cell+x)*4u;
                if(p[3])continue;
                sum+=0.2126f*p[0]+0.7152f*p[1]+0.0722f*p[2];
                count++;
            }
            level[gy][gx]=count?sum/count:-1.0f;
        }
    }
    if(right<left)return;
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
            const Sample s=sample(page,color,bright,sx,sy);
            const float shade=s.cover<0.98f?sample(page,color,bright,sx-1.6f,sy-1.8f).cover:0.0f;
            if(s.cover<=0.0f && s.dark<=0.0f && s.light<=0.0f && shade<=0.0f)continue;
            /* The mean of the grid cells around that hold stone. */
            float light=0.0f,weight=0.0f;
            const float gx=(x+0.5f)/cell-0.5f,gy=(y+0.5f)/cell-0.5f;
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
            light=light<0.10f?0.10f:light>1.25f?1.25f:light;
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
