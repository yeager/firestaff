#include "dm1_modern_effects.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

enum { WIDTH=224, HEIGHT=136, CELLS=WIDTH*HEIGHT, MAX_SCALE=12,
       FINE=4, COARSE=4, GLOW_W=WIDTH/COARSE, GLOW_H=HEIGHT/COARSE };

static float ramp(float low,float high,float x)
{
    x=(x-low)/(high-low);
    x=x<0.0f?0.0f:x>1.0f?1.0f:x;
    return x*x*(3.0f-2.0f*x);
}

/* Gaussian blur of a page. The border repeats, so an effect that leaves the
 * view does not fade at its edge. */
static void blur(float *page,int width,int height,float sigma)
{
    enum { REACH=40 };
    static float line[WIDTH+2*REACH];
    float weight[2*REACH+1],sum=0.0f;
    int reach=(int)ceilf(sigma*2.5f);
    if(reach>REACH)reach=REACH;
    for(int i=-reach;i<=reach;i++)sum+=weight[i+reach]=expf(-0.5f*i*i/(sigma*sigma));
    for(int i=0;i<=2*reach;i++)weight[i]/=sum;
    for(int axis=0;axis<2;axis++){
        const int length=axis?height:width,lines=axis?width:height;
        const int step=axis?width:1,next=axis?1:width;
        for(int n=0;n<lines;n++){
            float *cell=page+n*next;
            int any=0;
            for(int i=0;i<length;i++)any|=(line[i+reach]=cell[i*step])>0.0f;
            if(!any)continue;
            for(int i=0;i<reach;i++){
                line[i]=line[reach];
                line[length+reach+i]=line[length+reach-1];
            }
            for(int i=0;i<length;i++){
                float v=0.0f;
                for(int j=0;j<=2*reach;j++)v+=line[i+j]*weight[j];
                cell[i*step]=v;
            }
        }
    }
}

static float hash(int x,int y,int z)
{
    uint32_t h=(uint32_t)x*374761393u+(uint32_t)y*668265263u+(uint32_t)z*2246822519u;
    h=(h^(h>>13))*1274126177u;
    return ((h^(h>>16))&0xffffu)/65535.0f;
}

static float noise(float x,float y,float z)
{
    const int ix=(int)floorf(x),iy=(int)floorf(y),iz=(int)floorf(z);
    float fx=x-ix,fy=y-iy,fz=z-iz,v[2];
    fx=fx*fx*(3.0f-2.0f*fx);fy=fy*fy*(3.0f-2.0f*fy);fz=fz*fz*(3.0f-2.0f*fz);
    for(int k=0;k<2;k++){
        float a=hash(ix,iy,iz+k),b=hash(ix+1,iy,iz+k);
        float c=hash(ix,iy+1,iz+k),d=hash(ix+1,iy+1,iz+k);
        a+=(b-a)*fx;c+=(d-c)*fx;
        v[k]=a+(c-a)*fy;
    }
    return v[0]+(v[1]-v[0])*fz;
}

static float sample(const float *page,float x,float y)
{
    x=x<0.0f?0.0f:x>WIDTH-1.001f?WIDTH-1.001f:x;
    y=y<0.0f?0.0f:y>HEIGHT-1.001f?HEIGHT-1.001f:y;
    const int ix=(int)x,iy=(int)y;
    const float fx=x-ix,fy=y-iy;
    page+=iy*WIDTH+ix;
    float a=page[0]+(page[1]-page[0])*fx,b=page[WIDTH]+(page[WIDTH+1]-page[WIDTH])*fx;
    return a+(b-a)*fy;
}

/* Add the light of the effects to the scene around them. */
static void draw_light(uint8_t *canvas,int stride,int scale,float light[3][GLOW_W*GLOW_H])
{
    static uint16_t row[WIDTH*MAX_SCALE*4];
    const int width=WIDTH*scale,cell=COARSE*scale;
    int top=GLOW_H,bottom=-1;
    for(int i=0;i<GLOW_W*GLOW_H;i++)
        if(light[0][i]+light[1][i]+light[2][i]>1.0f/256.0f){
            if(i/GLOW_W<top)top=i/GLOW_W;
            bottom=i/GLOW_W;
        }
    if(bottom<0)return;
    top=(top>0?top-1:0)*cell;
    bottom=(bottom<GLOW_H-2?bottom+2:GLOW_H)*cell;
    for(int y=top;y<bottom;y++){
        float v=(y+0.5f)/cell-0.5f;
        v=v<0.0f?0.0f:v>GLOW_H-1.001f?GLOW_H-1.001f:v;
        const int iy=(int)v;
        const float fy=v-iy;
        for(int c=0;c<3;c++){
            const float *a=light[c]+iy*GLOW_W,*b=a+GLOW_W;
            for(int gx=-1;gx<GLOW_W;gx++){
                const int l=gx<0?0:gx,r=gx+1<GLOW_W?gx+1:gx;
                const float left=a[l]+(b[l]-a[l])*fy,right=a[r]+(b[r]-a[r])*fy;
                for(int i=0;i<cell;i++){
                    const int x=gx*cell+cell/2+i;
                    if(x<0 || x>=width)continue;
                    float g=left+(right-left)*(i+0.5f)/cell;
                    row[x*4+c]=(uint16_t)(256.0f*(g>4.0f?4.0f:g));
                }
            }
        }
        uint8_t *out=canvas+(size_t)y*stride;
        for(int x=0;x<width*4;x++){
            /* Stone reflects the light and the air holds a little of it. */
            unsigned value=out[x]+(((out[x]+10u)*row[x])>>8);
            out[x]=(uint8_t)(value>255u?255u:value);
        }
    }
}

typedef struct { int left,top,right,bottom,pixels; float tint[3]; } Extent;

static int fills_view(const Extent *e)
{
    return e->right-e->left+1>WIDTH*3/4 && e->bottom-e->top+1>HEIGHT*3/4;
}

/* A small spell is as bright as a large one, but its light reaches less far. */
static void add_light(const uint8_t *owners,int number,int kind,const Extent *e,
    float seconds,float light[3][GLOW_W*GLOW_H])
{
    static float glow[GLOW_W*GLOW_H];
    const int wide=e->right-e->left+1,high=e->bottom-e->top+1;
    float reach=1.4f+(wide<high?wide:high)/(2.2f*COARSE),power=0.0f;
    if(reach>8.0f)reach=8.0f;
    memset(glow,0,sizeof(glow));
    for(int i=0;i<CELLS;i++)if(owners[i]==number)
        glow[i/WIDTH/COARSE*GLOW_W+i%WIDTH/COARSE]+=1.0f/(COARSE*COARSE);
    blur(glow,GLOW_W,GLOW_H,reach);
    for(int i=0;i<GLOW_W*GLOW_H;i++)if(glow[i]>power)power=glow[i];
    float strength=(kind==DM1_EFFECT_FIRE?1.9f:1.3f)*(fills_view(e)?0.7f:1.0f)*
        (0.92f+0.16f*noise(seconds*9.0f,(float)kind,0.5f));
    for(int i=0;i<GLOW_W*GLOW_H;i++)for(int c=0;c<3;c++)
        light[c][i]+=glow[i]/power*strength*e->tint[c]/255.0f;
}

/* The body of one effect, drawn at up to four samples per source pixel. */
static void draw_body(uint8_t *canvas,int stride,int scale,const uint8_t *owners,
    int number,int kind,const Extent *e,int origin,float seconds)
{
    static float body[CELLS],dome[CELLS],texture[2][WIDTH*FINE+2][4];
    const int wide=e->right-e->left+1,high=e->bottom-e->top+1,fills=fills_view(e);
    const float size=(float)(wide<high?wide:high);
    float sigma=size/(kind>=DM1_EFFECT_POISON?7.0f:8.0f),most=0.0f;
    if(kind==DM1_EFFECT_BOLT)sigma=0.9f;
    sigma=sigma<0.9f?0.9f:sigma>6.0f?6.0f:sigma;
    for(int i=0;i<CELLS;i++)body[i]=owners[i]==number;
    blur(body,WIDTH,HEIGHT,sigma);
    for(int i=0;i<CELLS;i++)if(body[i]>most)most=body[i];
    if(most<=0.0f)return;
    /* A fire explosion is hottest in the middle and throws rays outward. */
    const int burst=kind==DM1_EFFECT_FIRE && size>24.0f && !fills;
    /* A burst that the page cuts off keeps its middle. Its bitmap is about
     * 1.3 times as wide as high. */
    float midX=(e->left+e->right)*0.5f;
    const float midY=(e->top+e->bottom)*0.5f,half=0.66f*high;
    if(e->left==0 && e->right<WIDTH-1 && midX>e->right-half)midX=e->right-half;
    if(e->right==WIDTH-1 && e->left>0 && midX<e->left+half)midX=e->left+half;
    if(burst){
        float peak=0.0f;
        for(int i=0;i<CELLS;i++)dome[i]=owners[i]==number;
        blur(dome,WIDTH,HEIGHT,size/6.0f>15.0f?15.0f:size/6.0f);
        for(int i=0;i<CELLS;i++)if(dome[i]>peak)peak=dome[i];
        for(int i=0;i<CELLS;i++)body[i]=body[i]/most*0.42f+dome[i]/peak*0.58f;
        most=1.0f;
    }
    /* Colors from the edge over the body to the core. */
    float edge[3],middle[3],core[3];
    for(int c=0;c<3;c++){
        static const float fireEdge[3]={150,24,4},fire[3]={255,112,18},fireCore[3]={255,232,160};
        if(kind==DM1_EFFECT_FIRE){edge[c]=fireEdge[c];middle[c]=fire[c];core[c]=fireCore[c];}
        else{
            edge[c]=e->tint[c]*0.45f;
            middle[c]=e->tint[c];
            core[c]=e->tint[c]+(255.0f-e->tint[c])*(kind<=DM1_EFFECT_SPARKS?0.85f:0.18f);
        }
    }
    const int fine=fills?(scale<2?scale:2):scale<FINE?scale:FINE;
    const float pad=2.6f*sigma+1.0f,detail=fills?0.055f:1.1f/(sigma+0.6f);
    const float rise=kind>=DM1_EFFECT_SLIME?0.5f:3.0f;
    const float rough=kind==DM1_EFFECT_BOLT?0.35f:kind==DM1_EFFECT_SLIME?0.4f:0.95f;
    int left=(int)floorf(e->left-pad),right=(int)ceilf(e->right+pad)+1;
    int top=(int)floorf(e->top-pad),bottom=(int)ceilf(e->bottom+pad)+1;
    if(left<0)left=0;
    if(top<0)top=0;
    if(right>WIDTH)right=WIDTH;
    if(bottom>HEIGHT)bottom=HEIGHT;
    const int columns=(right-left)*fine;
    int have=-2;
    for(int y=top*scale;y<bottom*scale;y++){
        const float v=(y+0.5f)*fine/scale-0.5f;
        const int row=(int)floorf(v);
        const float fy=v-row;
        /* Keep the two rows of the fine texture around this line. */
        for(int k=0;k<2;k++){
            if(have==row)break;
            if(have==row-1 && !k){memcpy(texture[0],texture[1],sizeof(texture[0]));continue;}
            const float sy=(row+k+0.5f)/fine-0.5f;
            for(int i=0;i<columns+2;i++){
                const float sx=left+(i-0.5f)/fine-0.5f;
                float *t=texture[k][i];
                float density=sample(body,sx,sy)/most;
                t[0]=t[1]=t[2]=t[3]=0.0f;
                if(density<0.03f)continue;
                const float nx=(sx+origin)*detail,ny=(sy*detail)+seconds*rise;
                /* On the party's own square the flames surround the view. */
                float n=0.62f*noise(nx,ny,seconds*1.3f+kind*7.0f)+
                        0.38f*noise(nx*2.3f,ny*2.1f,seconds*2.1f+kind*3.0f);
                if(burst){
                    const float dx=sx-midX,dy=sy-midY,far=sqrtf(dx*dx+dy*dy)+0.01f;
                    /* All rays meet in the middle, so they start outside it. */
                    const float rays=0.34f*ramp(0.10f*size,0.32f*size,far);
                    n+=rays*(noise(4.0f*dx/far+40.0f,4.0f*dy/far+40.0f,
                                   far*0.09f-seconds*3.0f+100.0f)-n);
                }
                float heat=1.25f*density+(n-0.5f)*rough*(density<0.5f?density*2.0f:1.0f);
                if(fills){
                    n+=0.30f*(noise(nx*5.0f,ny*4.0f,seconds*3.0f)-0.5f);
                    heat=0.62f+(n-0.5f)*2.3f;
                }
                float alpha;
                if(kind>=DM1_EFFECT_POISON){
                    alpha=0.86f*ramp(0.10f,0.80f,heat);
                    for(int c=0;c<3;c++)t[c]=e->tint[c]*(0.50f+0.85f*n)*alpha;
                }else{
                    alpha=ramp(0.20f,0.55f,heat);
                    const float warm=ramp(0.28f,0.68f,heat),hot=ramp(0.78f,1.42f,heat);
                    for(int c=0;c<3;c++){
                        float color=edge[c]+(middle[c]-edge[c])*warm;
                        t[c]=(color+(core[c]-color)*hot)*alpha;
                    }
                    /* A flame hides little of what is behind its edge. */
                    if(kind<=DM1_EFFECT_SPARKS)alpha*=fills?0.80f:0.35f+0.65f*warm;
                }
                t[3]=alpha;
            }
        }
        have=row;
        /* Mix the two rows once, then the columns in parts of 256. */
        static int32_t line[WIDTH*FINE+2][4];
        for(int i=0;i<columns+2;i++)for(int c=0;c<4;c++)
            line[i][c]=(int32_t)(256.0f*(texture[0][i][c]+(texture[1][i][c]-texture[0][i][c])*fy));
        uint8_t *out=canvas+(size_t)y*stride+(size_t)left*scale*4u;
        const int32_t step=65536*fine/scale;
        int32_t u=step/2+32768;
        for(int x=0;x<(right-left)*scale;x++,out+=4,u+=step){
            const int32_t *a=line[u>>16],fx=(u>>8)&255;
            if(!(a[3]|a[7]))continue;
            const int32_t keep=256*256-(a[3]*(256-fx)+a[7]*fx);
            for(int c=0;c<3;c++){
                int32_t value=(out[c]*keep+a[c]*(256-fx)+a[c+4]*fx+32768)>>16;
                out[c]=(uint8_t)(value>255?255:value);
            }
        }
    }
}

void dm1_modern_effects_draw(uint8_t *canvas,int stride,int scale,
    const uint8_t *owners,const uint8_t *kinds,int count,
    const uint8_t (*colors)[3],int origin,float seconds)
{
    static float light[3][GLOW_W*GLOW_H];
    Extent extents[DM1_MODERN_EFFECT_MAX+1];
    float weights[DM1_MODERN_EFFECT_MAX+1]={0};
    if(!canvas || !owners || !kinds || !colors || scale<1 || scale>MAX_SCALE ||
       stride<WIDTH*scale*4 || count<1 || count>DM1_MODERN_EFFECT_MAX)return;
    memset(extents,0,sizeof(extents));
    for(int i=0;i<CELLS;i++)if(owners[i] && owners[i]<=count){
        Extent *e=&extents[owners[i]];
        const int x=i%WIDTH,y=i/WIDTH;
        const uint8_t *c=colors[i];
        /* Dark pixels of a bitmap say little about its color. */
        const float bright=(float)(c[0]>c[1]?c[0]:c[1]),weight=1.0f+(bright>c[2]?bright:c[2]);
        if(!e->pixels++){e->left=e->right=x;e->top=e->bottom=y;}
        if(x<e->left)e->left=x;
        if(x>e->right)e->right=x;
        if(y<e->top)e->top=y;
        if(y>e->bottom)e->bottom=y;
        for(int k=0;k<3;k++)e->tint[k]+=weight*c[k];
        weights[owners[i]]+=weight;
    }
    memset(light,0,sizeof(light));
    for(int n=1;n<=count;n++){
        Extent *e=&extents[n];
        if(!e->pixels || kinds[n]==DM1_EFFECT_THING)continue;
        float strongest=1.0f;
        for(int k=0;k<3;k++){
            e->tint[k]/=weights[n];
            if(e->tint[k]>strongest)strongest=e->tint[k];
        }
        if(kinds[n]>=DM1_EFFECT_POISON){
            /* The dark palettes leave these bitmaps almost black. */
            static const float cloud[2][3]={{104,158,58},{132,126,118}};
            const float shade=strongest<90.0f?0.35f:strongest>210.0f?0.82f:strongest/255.0f;
            for(int k=0;k<3;k++)e->tint[k]=cloud[kinds[n]==DM1_EFFECT_SMOKE][k]*shade;
            continue;
        }
        /* What gives light does not follow the light of the room. */
        const float target=kinds[n]<=DM1_EFFECT_SPARKS?255.0f:strongest*1.15f;
        for(int k=0;k<3;k++){
            e->tint[k]*=target/strongest;
            if(e->tint[k]>255.0f)e->tint[k]=255.0f;
        }
        if(kinds[n]==DM1_EFFECT_FIRE){e->tint[0]=255.0f;e->tint[1]=130.0f;e->tint[2]=45.0f;}
        if(kinds[n]<=DM1_EFFECT_SPARKS)add_light(owners,n,kinds[n],e,seconds,light);
    }
    draw_light(canvas,stride,scale,light);
    for(int n=1;n<=count;n++)if(extents[n].pixels &&
        kinds[n]!=DM1_EFFECT_SPARKS && kinds[n]!=DM1_EFFECT_THING)
        draw_body(canvas,stride,scale,owners,n,kinds[n],&extents[n],origin,seconds);
}
