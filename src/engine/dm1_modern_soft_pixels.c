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
    for(int sy=0;sy<HEIGHT;sy++)for(int sx=0;sx<WIDTH;sx++)if(kinds[sy*WIDTH+sx]>=DM1_SOFT_SPARK){
        const int glow=kinds[sy*WIDTH+sx]==DM1_SOFT_GLOW;
        const uint8_t *color=colors[sy*WIDTH+sx];
        unsigned strongest=color[0]>color[1]?color[0]:color[1];
        if(color[2]>strongest)strongest=color[2];
        if(strongest<24)continue;
        for(int y=0;y<side;y++){
            int row=(sy-REACH)*scale+y,left=(sx-REACH)*scale,from=first[y],to=last[y];
            if(row<0 || row>=HEIGHT*scale)continue;
            if(left+from<0)from=-left;
            if(left+to>WIDTH*scale)to=WIDTH*scale-left;
            uint8_t *out=canvas+(size_t)row*stride+(ptrdiff_t)(left+from)*4;
            for(int x=from;x<to;x++,out+=4){
                unsigned gain=light[glow][y][x],more=glow?0u:white[y][x]*strongest;
                for(int c=0;c<3;c++){
                    unsigned v=out[c]+((color[c]*gain+more)>>8);
                    out[c]=(uint8_t)(v>255u?255u:v);
                }
            }
        }
    }
}

int dm1_modern_soft_pixels_draw(uint8_t *canvas,int stride,int scale,
    const uint8_t *kinds,const uint8_t (*colors)[3])
{
    if(!canvas || !kinds || !colors || scale<1 || scale>MAX_SCALE || stride<WIDTH*scale*4)return -1;
    draw_sparks(canvas,stride,scale,kinds,colors);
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
