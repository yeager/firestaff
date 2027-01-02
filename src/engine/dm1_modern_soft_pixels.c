#include "dm1_modern_soft_pixels.h"

#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

enum { WIDTH=224, HEIGHT=136, CELLS=WIDTH*HEIGHT, MAX_SCALE=12 };

/* Colors closer than NEAR shade one surface. Beyond FAR they are apart. */
static const float NEAR_COLOR=38.0f,FAR_COLOR=105.0f;

typedef struct { uint8_t color[4]; } Sample;

/* The last picture of the shapes. Most frames repeat it. */
static struct {
    int scale,count;
    size_t capacity;
    uint8_t kinds[CELLS];
    uint8_t colors[CELLS][3];
    uint16_t cells[CELLS];
    Sample *samples;
} s_layer;

static float ramp(float low,float high,float x)
{
    x=(x-low)/(high-low);
    x=x<0.0f?0.0f:x>1.0f?1.0f:x;
    return x*x*(3.0f-2.0f*x);
}

static float spline(float x)
{
    x=fabsf(x);
    if(x<0.5f)return 0.75f-x*x;
    return x<1.5f?0.5f*(1.5f-x)*(1.5f-x):0.0f;
}

static float alike(const uint8_t *a,const uint8_t *b)
{
    float r=(float)a[0]-b[0],g=(float)a[1]-b[1],c=(float)a[2]-b[2];
    return 1.0f-ramp(NEAR_COLOR,FAR_COLOR,sqrtf(0.30f*r*r+0.59f*g*g+0.11f*c*c));
}

static int solid(uint8_t kind)
{
    return kind==DM1_SOFT_SHAPE || kind==DM1_SOFT_GLOW;
}

/* One source pixel of a shape or beside it. The nearest 3 x 3 pixels give
 * the outline. Shading comes from 5 x 5, so speckles of the original melt
 * together, while a group of distinct colors keeps its border. */
static void draw_cell(int x,int y,int scale,const uint8_t *kinds,
    const uint8_t (*colors)[3],Sample *out)
{
    enum { REACH=2, SIDE=2*REACH+1, TAPS=SIDE*SIDE };
    const uint8_t *tone[TAPS];
    float match[TAPS][TAPS],shade[MAX_SCALE][SIDE],place[MAX_SCALE][SIDE];
    int row[TAPS],column[TAPS],index[TAPS],taps=0,tones=0;
    for(int j=0;j<SIDE;j++)for(int i=0;i<SIDE;i++){
        int px=x+i-REACH,py=y+j-REACH,t=0;
        if(px<0 || py<0 || px>=WIDTH || py>=HEIGHT || !solid(kinds[py*WIDTH+px]))continue;
        /* The page has few colors, so sum the weights of each of them. */
        while(t<tones && memcmp(tone[t],colors[py*WIDTH+px],3))t++;
        if(t==tones)tone[tones++]=colors[py*WIDTH+px];
        index[taps]=t;row[taps]=j;column[taps++]=i;
    }
    for(int a=0;a<tones;a++)for(int b=0;b<tones;b++)match[a][b]=alike(tone[a],tone[b]);
    for(int p=0;p<scale;p++)for(int i=0;i<SIDE;i++){
        float d=(float)(i-REACH)-((p+0.5f)/scale-0.5f);
        place[p][i]=spline(d);
        shade[p][i]=spline(d*0.68f);
    }
    /* The edge is about one output pixel wide. */
    const float soft=0.55f/scale;
    for(int py=0;py<scale;py++){
        /* Outside the view the shape goes on, and not the scene. */
        float insideRow=0.0f,near[SIDE][TAPS]={{0}},wide[SIDE][TAPS]={{0}};
        for(int j=1;j<SIDE-1;j++)if(y+j>=REACH && y+j<HEIGHT+REACH)insideRow+=place[py][j];
        for(int a=0;a<taps;a++){
            near[column[a]][index[a]]+=place[py][row[a]];
            wide[column[a]][index[a]]+=shade[py][row[a]];
        }
        for(int px=0;px<scale;px++,out++){
            float local[TAPS]={0},weight[TAPS]={0};
            float inside=0.0f,cover=0.0f,top=-1.0f,total=0.0f,mix[3]={0};
            int best=0;
            memset(out,0,sizeof(*out));
            for(int i=0;i<SIDE;i++){
                if(i && i<SIDE-1 && x+i>=REACH && x+i<WIDTH+REACH)inside+=place[px][i];
                for(int t=0;t<tones;t++){
                    local[t]+=near[i][t]*place[px][i];
                    weight[t]+=wide[i][t]*shade[px][i];
                }
            }
            for(int t=0;t<tones;t++)cover+=local[t];
            cover/=inside*insideRow;
            /* Slightly below one half, so lines of one pixel stay joined. */
            float alpha=ramp(0.42f-soft,0.42f+soft,cover);
            if(alpha<=0.0f)continue;
            /* The strongest group of similar colors here owns the point. */
            for(int a=0;a<tones;a++){
                float score=0.0f;
                for(int b=0;b<tones;b++)score+=(local[b]+0.15f*weight[b])*match[a][b];
                if(score>top){top=score;best=a;}
            }
            for(int t=0;t<tones;t++){
                float share=weight[t]*match[best][t];
                total+=share;
                for(int c=0;c<3;c++)mix[c]+=share*tone[t][c];
            }
            /* The middle of a glowing stroke is close to white. */
            const float hot=kinds[y*WIDTH+x]==DM1_SOFT_GLOW?0.65f*ramp(0.55f,1.0f,cover):0.0f;
            for(int c=0;c<3;c++){
                float v=mix[c]/total;
                out->color[c]=(uint8_t)(v+(255.0f-v)*hot+0.5f);
            }
            out->color[3]=(uint8_t)(alpha*255.0f+0.5f);
        }
    }
}

static int update_layer(int scale,const uint8_t *kinds,const uint8_t (*colors)[3])
{
    static uint8_t shape[CELLS],kept[CELLS];
    int same=s_layer.scale==scale,count=0;
    static uint16_t cells[CELLS];
    for(int i=0;i<CELLS;i++){
        shape[i]=(uint8_t)solid(kinds[i]);
        kept[i]=shape[i]?kinds[i]:0u;
        if(kept[i]!=s_layer.kinds[i] || (shape[i] && memcmp(colors[i],s_layer.colors[i],3)))same=0;
    }
    if(same)return 0;
    for(int y=0;y<HEIGHT;y++)for(int x=0;x<WIDTH;x++){
        int near=0;
        for(int j=y>0?-1:0;j<=(y<HEIGHT-1) && !near;j++)
            for(int i=x>0?-1:0;i<=(x<WIDTH-1);i++)if(shape[(y+j)*WIDTH+x+i])near=1;
        if(near)cells[count++]=(uint16_t)(y*WIDTH+x);
    }
    size_t each=(size_t)scale*scale,needed=each*(size_t)count;
    if(needed>s_layer.capacity){
        Sample *next=realloc(s_layer.samples,needed*sizeof(*next));
        if(!next)return -1;
        s_layer.samples=next;s_layer.capacity=needed;
    }
    for(int i=0;i<count;i++)
        draw_cell(cells[i]%WIDTH,cells[i]/WIDTH,scale,kinds,colors,s_layer.samples+each*(size_t)i);
    memcpy(s_layer.kinds,kept,sizeof(kept));
    memcpy(s_layer.colors,colors,sizeof(s_layer.colors));
    memcpy(s_layer.cells,cells,sizeof(uint16_t)*(size_t)count);
    s_layer.scale=scale;s_layer.count=count;
    return count;
}

/* The sparks of a teleporter field hang in a faint mist of their own light,
 * which also hides the straight edges of the original rectangle. */
static void draw_field_haze(uint8_t *canvas,int stride,int scale,
    const uint8_t *kinds,const uint8_t (*colors)[3])
{
    enum { REACH=12 };
    const float gain=1.8f;
    static float sum[HEIGHT][WIDTH][3],row[HEIGHT][WIDTH][3];
    float weight[REACH+1],total=0.0f;
    int any=0;
    for(int i=0;i<CELLS && !any;i++)any=kinds[i]==DM1_SOFT_SPARK;
    if(!any)return;
    for(int k=0;k<=REACH;k++){weight[k]=expf(-k*k/50.0f);total+=weight[k]*(k?2.0f:1.0f);}
    for(int k=0;k<=REACH;k++)weight[k]/=total;
    memset(row,0,sizeof(row));memset(sum,0,sizeof(sum));
    for(int y=0;y<HEIGHT;y++)for(int x=0;x<WIDTH;x++)if(kinds[y*WIDTH+x]==DM1_SOFT_SPARK)
        for(int k=-REACH;k<=REACH;k++)if(x+k>=0 && x+k<WIDTH)
            for(int c=0;c<3;c++)row[y][x+k][c]+=weight[abs(k)]*colors[y*WIDTH+x][c];
    /* The view can cut a field. The mist goes on past the edge. */
    for(int x=0;x<WIDTH;x++){
        float kept=0.0f;
        for(int k=-REACH;k<=REACH;k++)if(x+k>=0 && x+k<WIDTH)kept+=weight[abs(k)];
        if(kept<0.999f)for(int y=0;y<HEIGHT;y++)for(int c=0;c<3;c++)row[y][x][c]/=kept;
    }
    for(int y=0;y<HEIGHT;y++)for(int k=-REACH;k<=REACH;k++)if(y+k>=0 && y+k<HEIGHT)
        for(int x=0;x<WIDTH;x++)for(int c=0;c<3;c++)
            sum[y][x][c]+=weight[abs(k)]*row[y+k][x][c];
    /* Fields behind each other do not add up without an end. */
    for(int y=0;y<HEIGHT;y++)for(int x=0;x<WIDTH;x++){
        float *at=sum[y][x],most=fmaxf(at[0],fmaxf(at[1],at[2]));
        if(most>0.0f)for(int c=0;c<3;c++)at[c]*=50.0f*(1.0f-expf(-gain*most/50.0f))/most;
    }
    /* The mist changes slowly, so four rows share its light, in parts of 128. */
    static int16_t line[WIDTH*MAX_SCALE*4];
    static uint8_t noise[16*4];
    for(int i=0;i<16;i++)for(int c=0;c<3;c++)noise[i*4+c]=(uint8_t)((i*7&15)*8);
    for(int top=0;top<HEIGHT*scale;top+=4){
        const float v=(top+2.0f)/scale-0.5f;
        const int y0=v<0.0f?0:(int)v,y1=y0+1<HEIGHT?y0+1:y0;
        const float fy=v<0.0f?0.0f:v-y0;
        int lit=0;
        for(int x=-1;x<WIDTH;x++){
            const int x0=x<0?0:x,x1=x+1<WIDTH?x+1:x;
            /* Cell centres lie half a cell in. */
            const int left=x*scale+scale/2;
            for(int c=0;c<3;c++){
                const float a=sum[y0][x0][c]+(sum[y1][x0][c]-sum[y0][x0][c])*fy;
                const float b=sum[y0][x1][c]+(sum[y1][x1][c]-sum[y0][x1][c])*fy;
                lit|=a>0.5f;
                for(int i=0;i<scale;i++)if(left+i>=0 && left+i<WIDTH*scale)
                    line[(left+i)*4+c]=(int16_t)(128.0f*(a+(b-a)*i/scale));
            }
        }
        if(!lit)continue;
        for(int y=top;y<top+4 && y<HEIGHT*scale;y++){
            uint8_t *out=canvas+(size_t)y*stride;
            /* Ordered noise keeps the faint slope free of steps. */
            const int shift=y*5;
            for(int x=0;x<WIDTH*scale;x+=16){
                uint8_t grain[16*4];
                const int count=(WIDTH*scale-x<16?WIDTH*scale-x:16)*4;
                for(int i=0;i<16*4;i++)grain[i]=noise[(i+shift*4)&63];
                for(int i=0;i<count;i++){
                    const int value=out[x*4+i]+((line[x*4+i]+grain[i])>>7);
                    out[x*4+i]=(uint8_t)(value>255?255:value);
                }
            }
        }
    }
}

static void draw_sparks(uint8_t *canvas,int stride,int scale,
    const uint8_t *kinds,const uint8_t (*colors)[3])
{
    enum { REACH=2, SPAN=(2*REACH+1)*MAX_SCALE };
    /* A bright core and a faint halo, added to the scene. Parts of 256. */
    static int builtScale;
    static uint16_t light[2][SPAN][SPAN],white[SPAN][SPAN];
    static int first[SPAN],last[SPAN];
    const int side=(2*REACH+1)*scale;
    if(builtScale!=scale)for(int y=0;y<side;y++){
        first[y]=side;last[y]=0;
        for(int x=0;x<side;x++){
            float dx=(x+0.5f)/scale-REACH-0.5f,dy=(y+0.5f)/scale-REACH-0.5f,d=dx*dx+dy*dy;
            float core=exp2f(-7.0f*d),halo=0.17f*exp2f(-0.9f*d)*(1.0f-ramp(1.8f,5.0f,d));
            light[0][y][x]=(uint16_t)(256.0f*(core+halo)+0.5f);
            light[1][y][x]=(uint16_t)(256.0f*1.5f*halo+0.5f);
            white[y][x]=(uint16_t)(256.0f*0.35f*core*core+0.5f);
            if(light[1][y][x]){if(x<first[y])first[y]=x;last[y]=x+1;}
        }
    }
    builtScale=scale;
    draw_field_haze(canvas,stride,scale,kinds,colors);
    for(int sy=0;sy<HEIGHT;sy++)for(int sx=0;sx<WIDTH;sx++)if(kinds[sy*WIDTH+sx]==DM1_SOFT_SPARK || kinds[sy*WIDTH+sx]==DM1_SOFT_GLOW){
        const int glow=kinds[sy*WIDTH+sx]==DM1_SOFT_GLOW;
        const uint8_t *color=colors[sy*WIDTH+sx];
        unsigned strongest=color[0]>color[1]?color[0]:color[1];
        if(color[2]>strongest)strongest=color[2];
        if(strongest<24)continue;
        /* The sparks of a field are of many strengths, or they look like dots
         * on a grid. */
        const unsigned mixed=(unsigned)(sy*WIDTH+sx)*2654435761u,own=mixed>>24;
        const unsigned share=glow?256u:90u+(own*own*own>>16)*310u/253u;
        for(int y=0;y<side;y++){
            int row=(sy-REACH)*scale+y,left=(sx-REACH)*scale,from=first[y],to=last[y];
            if(row<0 || row>=HEIGHT*scale)continue;
            if(left+from<0)from=-left;
            if(left+to>WIDTH*scale)to=WIDTH*scale-left;
            uint8_t *out=canvas+(size_t)row*stride+(ptrdiff_t)(left+from)*4;
            for(int x=from;x<to;x++,out+=4){
                unsigned gain=light[glow][y][x]*share>>8,more=glow?0u:(white[y][x]*share>>8)*strongest;
                for(int c=0;c<3;c++){
                    unsigned v=out[c]+((color[c]*gain+more)>>8);
                    out[c]=(uint8_t)(v>255u?255u:v);
                }
            }
        }
    }
}

/* Lightning of an energy door. The original drew bolts that end in rows of
 * single dots. A filter that is long along a line and narrow across it, in
 * twelve directions, joins the dots to thin threads. A round filter gives
 * the thick parts. The CSB shader energy_door repeats these numbers. */
enum { BOLT_REACH=4, BOLT_SIDE=2*BOLT_REACH+1, BOLT_TAPS=BOLT_SIDE*BOLT_SIDE,
       BOLT_TURNS=12, BOLT_PARTS=BOLT_TURNS+2, BOLT_FINE=4,
       BOLT_W=WIDTH*BOLT_FINE, BOLT_H=HEIGHT*BOLT_FINE };

/* The linear light of the bolts, 0 to 4095, at BOLT_FINE samples per source pixel. */
typedef struct {
    uint16_t light[BOLT_H+2][BOLT_W+2][3];
    uint8_t cells[CELLS],shape[CELLS],seen[CELLS][3];
    int ready;
} Bolts;
/* The view, and the last door of a side band. */
static Bolts s_bolts[2];
static uint16_t s_linear[256];
static uint8_t s_shown[4096];

static void update_bolts(Bolts *bolts,const uint8_t *kinds,const uint8_t (*colors)[3])
{
    static float weight[BOLT_FINE*BOLT_FINE][BOLT_TAPS][BOLT_PARTS];
    static int ready;
    uint8_t *shape=bolts->shape,(*seen)[3]=bolts->seen;
    int same=bolts->ready;
    for(int i=0;i<CELLS;i++){
        const uint8_t on=kinds[i]==DM1_SOFT_BOLT;
        if(on!=shape[i] || (on && memcmp(seen[i],colors[i],3)))same=0;
        shape[i]=on;
        if(on)memcpy(seen[i],colors[i],3);
    }
    if(same)return;
    bolts->ready=1;
    if(!ready){
        for(int i=0;i<256;i++)s_linear[i]=(uint16_t)(4095.0f*powf(i/255.0f,2.2f)+0.5f);
        for(int i=0;i<4096;i++)s_shown[i]=(uint8_t)(255.0f*powf(i/4095.0f,1.0f/2.2f)+0.5f);
        for(int s=0;s<BOLT_FINE*BOLT_FINE;s++)for(int t=0;t<BOLT_TAPS;t++){
            const float dx=(float)(t%BOLT_SIDE-BOLT_REACH)+0.5f-(s%BOLT_FINE+0.5f)/BOLT_FINE;
            const float dy=(float)(t/BOLT_SIDE-BOLT_REACH)+0.5f-(s/BOLT_FINE+0.5f)/BOLT_FINE;
            const float d2=dx*dx+dy*dy,rim=1.0f-d2/12.25f;
            if(rim<=0.0f)continue;
            for(int k=0;k<BOLT_TURNS;k++){
                const float a=3.14159265f*k/BOLT_TURNS,along=dx*cosf(a)+dy*sinf(a);
                weight[s][t][k]=rim*0.25f*expf(-along*along/6.48f-(d2-along*along)/0.405f);
            }
            weight[s][t][BOLT_TURNS]=0.22f*expf(-d2/1.445f);
            weight[s][t][BOLT_TURNS+1]=rim*rim*0.078f;
        }
        ready=1;
    }
    memset(bolts->light,0,sizeof(bolts->light));
    memset(bolts->cells,0,sizeof(bolts->cells));
    for(int y=0;y<HEIGHT;y++)for(int x=0;x<WIDTH;x++){
        int tap[BOLT_TAPS],taps=0,strongest=1;
        float tone[3]={0};
        for(int j=-BOLT_REACH;j<=BOLT_REACH;j++)for(int i=-BOLT_REACH;i<=BOLT_REACH;i++){
            const int px=x+i,py=y+j;
            if(px<0 || py<0 || px>=WIDTH || py>=HEIGHT || !shape[py*WIDTH+px])continue;
            tap[taps++]=(j+BOLT_REACH)*BOLT_SIDE+i+BOLT_REACH;
            for(int c=0;c<3;c++)tone[c]+=colors[py*WIDTH+px][c];
        }
        if(!taps)continue;
        bolts->cells[y*WIDTH+x]=1u;
        for(int c=0;c<3;c++)if(tone[c]>strongest)strongest=(int)tone[c];
        for(int c=0;c<3;c++)tone[c]=powf(tone[c]/strongest,2.2f);
        for(int s=0;s<BOLT_FINE*BOLT_FINE;s++){
            float sum[BOLT_PARTS]={0},line=0.0f;
            for(int t=0;t<taps;t++){
                const float *w=weight[s][tap[t]];
                for(int k=0;k<BOLT_PARTS;k++)sum[k]+=w[k];
            }
            for(int k=0;k<BOLT_TURNS;k++){const float v=sum[k]*sum[k]*sum[k];line+=v*v;}
            line=ramp(0.16f,0.75f,1.25f*powf(line/BOLT_TURNS,1.0f/6.0f));
            const float white=0.9f*line*line*line+1.3f*ramp(0.42f,0.72f,sum[BOLT_TURNS]);
            const float color=0.9f*line+0.75f*sum[BOLT_TURNS+1];
            static const float hot[3]={1.0f,0.96f,0.78f};
            uint16_t *out=bolts->light[y*BOLT_FINE+s/BOLT_FINE+1][x*BOLT_FINE+s%BOLT_FINE+1];
            for(int c=0;c<3;c++){
                /* The toe hides the rim of the glow. */
                const float v=tone[c]*color+hot[c]*white;
                out[c]=(uint16_t)(4095.0f*(1.0f-expf(-1.6f*v*v/(v+0.03f))));
            }
        }
    }
}

/* Add the light between four samples to a pixel of the scene. */
static void add_bolt(const Bolts *bolts,uint8_t *out,int row,int at,int fx,int fy)
{
    const uint16_t (*first)[3]=&bolts->light[row][at],(*next)[3]=&bolts->light[row+1][at];
    for(int c=0;c<3;c++){
        const int a=first[0][c]*(256-fx)+first[1][c]*fx,b=next[0][c]*(256-fx)+next[1][c]*fx;
        const int v=(a*(256-fy)+b*fy)>>16,under=s_linear[out[c]];
        if(v)out[c]=s_shown[under+(4095-under)*v/4095];
    }
}

static void draw_bolts(uint8_t *canvas,int stride,int scale,
    const uint8_t *kinds,const uint8_t (*colors)[3])
{
    Bolts *bolts=&s_bolts[0];
    int column[MAX_SCALE],share[MAX_SCALE];
    update_bolts(bolts,kinds,colors);
    /* Place of each output pixel among the samples of its cell, from -1. */
    for(int p=0;p<scale;p++){
        const float at=(p+0.5f)*BOLT_FINE/scale-0.5f;
        column[p]=(int)floorf(at);
        share[p]=(int)((at-column[p])*256.0f);
    }
    for(int y=0;y<HEIGHT;y++)for(int x=0;x<WIDTH;x++)if(bolts->cells[y*WIDTH+x])
        for(int py=0;py<scale;py++){
            uint8_t *out=canvas+(size_t)(y*scale+py)*stride+(size_t)x*scale*4u;
            const int row=y*BOLT_FINE+column[py]+1,fy=share[py];
            for(int px=0;px<scale;px++,out+=4){
                const int at=x*BOLT_FINE+column[px]+1,fx=share[px];
                add_bolt(bolts,out,row,at,fx,fy);
            }
        }
}

void dm1_modern_bolts_prepare(const uint8_t *kinds,const uint8_t (*colors)[3])
{
    if(kinds && colors)update_bolts(&s_bolts[1],kinds,colors);
}

void dm1_modern_bolts_add(uint8_t *out,float x,float y)
{
    x=x*BOLT_FINE+0.5f;y=y*BOLT_FINE+0.5f;
    if(!out || !s_bolts[1].ready || !(x>=0.0f) || !(y>=0.0f) || x>=BOLT_W || y>=BOLT_H)return;
    add_bolt(&s_bolts[1],out,(int)y,(int)x,(int)((x-(int)x)*256.0f),(int)((y-(int)y)*256.0f));
}

int dm1_modern_soft_pixels_draw(uint8_t *canvas,int stride,int scale,
    const uint8_t *kinds,const uint8_t (*colors)[3])
{
    if(!canvas || !kinds || !colors || scale<1 || scale>MAX_SCALE || stride<WIDTH*scale*4)return -1;
    draw_sparks(canvas,stride,scale,kinds,colors);
    if(memchr(kinds,DM1_SOFT_BOLT,CELLS))draw_bolts(canvas,stride,scale,kinds,colors);
    int drawn=update_layer(scale,kinds,colors);
    if(drawn<0)return drawn;
    const size_t each=(size_t)scale*scale;
    for(int i=0;i<s_layer.count;i++){
        int x=s_layer.cells[i]%WIDTH,y=s_layer.cells[i]/WIDTH;
        const Sample *in=s_layer.samples+each*(size_t)i;
        for(int py=0;py<scale;py++){
            uint8_t *out=canvas+(size_t)(y*scale+py)*stride+(size_t)x*scale*4u;
            for(int px=0;px<scale;px++,in++,out+=4){
                unsigned a=in->color[3];
                if(a==255u)memcpy(out,in->color,3);
                else if(a)for(int c=0;c<3;c++)
                    out[c]=(uint8_t)((in->color[c]*a+out[c]*(255u-a)+127u)/255u);
            }
        }
    }
    return drawn;
}

int dm1_modern_soft_bitmap(const uint8_t *rgba,int width,int height,int scale,uint8_t *output)
{
    if(!rgba || !output || width<1 || width>WIDTH || height<1 || height>HEIGHT ||
       scale<1 || scale>MAX_SCALE)return 0;
    uint8_t *kinds=calloc(CELLS,4u);
    Sample *cell=malloc((size_t)scale*scale*sizeof(*cell));
    if(!kinds || !cell){free(kinds);free(cell);return 0;}
    uint8_t (*colors)[3]=(uint8_t (*)[3])(kinds+CELLS);
    /* A bitmap that touches the edge of the view would continue beyond it. */
    const int left=(WIDTH-width)/2,top=(HEIGHT-height)/2;
    for(int y=0;y<height;y++)for(int x=0;x<width;x++){
        const uint8_t *in=rgba+((size_t)y*width+x)*4u;
        const int at=(top+y)*WIDTH+left+x;
        if(in[3]>=128u)kinds[at]=DM1_SOFT_SHAPE;
        memcpy(colors[at],in,3);
    }
    for(int y=0;y<height;y++)for(int x=0;x<width;x++){
        draw_cell(left+x,top+y,scale,kinds,(const uint8_t (*)[3])colors,cell);
        for(int py=0;py<scale;py++)
            memcpy(output+((size_t)(y*scale+py)*width+x)*scale*4u,cell+(size_t)py*scale,
                (size_t)scale*4u);
    }
    free(kinds);free(cell);
    return 1;
}
