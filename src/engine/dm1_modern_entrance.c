/* The painted entrance of DM1 in Modern. See dm1_modern_entrance.h. */
#include "dm1_modern_entrance.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifdef FIRESTAFF_DM1_PARALLEL_SCENE
#include <SDL3/SDL.h>
#endif

enum { W=DM1_ENTRANCE_W, H=DM1_ENTRANCE_H, FINE=4, FW=W*FINE, FH=H*FINE, GRAIN=512 };

/* What a pixel of the original shows. */
enum { RED_,GREEN_,BLUE_,TRIM,BRONZE,RUBY,LEAF,LEAF_TONE,DOOR,PLATE,STUD,SMOOTH };
/* The same after smoothing, with the slope of the relief. */
enum { F_R,F_G,F_B,F_TRIM,F_BRONZE,F_RUBY,F_LEAF,F_TONE,F_DOOR,F_PLATE,F_STUD,F_DX,F_DY,
       F_DARK,F_SHADE,F_LEAFSHADE,F_COUNT };

typedef struct Painter {
    float source[H][W][SMOOTH];
    float broad[3][H][W]; /* The colors without their detail. */
    float blurTrim[H][W],blurDoor[H][W],blurLeaf[H][W];
    float flowX[H][W],flowY[H][W]; /* Doubled angle times coherence. */
    float (*fine)[F_COUNT];
    float (*relief);
    uint8_t *rgba;
    int scale,x0,y0,x1,y1; /* The part to paint, in original pixels. */
    int corridor,left; /* Nothing of the page shows before column left. */
} Painter;

static float grain[GRAIN][GRAIN];

static float clamp01(float v){return v<0.0f?0.0f:v>1.0f?1.0f:v;}
static float ramp(float a,float b,float v){v=clamp01((v-a)/(b-a));return v*v*(3.0f-2.0f*v);}
static float mix(float a,float b,float t){return a+(b-a)*t;}

static float hash(int x,int y,unsigned salt)
{
    uint32_t h=(uint32_t)x*374761393u+(uint32_t)y*668265263u+salt*2246822519u;
    h=(h^(h>>13))*1274126177u;h^=h>>16;
    return (float)(h&0xffffffu)/16777216.0f;
}

/* Repeating noise with cells cells across the tile. */
static float waves(float u,float v,int cells,unsigned salt)
{
    const float x=u*cells,y=v*cells;
    const int ix=(int)floorf(x),iy=(int)floorf(y);
    float a=x-ix,b=y-iy;a=a*a*(3.0f-2.0f*a);b=b*b*(3.0f-2.0f*b);
    const int x0=((ix%cells)+cells)%cells,y0=((iy%cells)+cells)%cells,x1=(x0+1)%cells,y1=(y0+1)%cells;
    return mix(mix(hash(x0,y0,salt),hash(x1,y0,salt),a),mix(hash(x0,y1,salt),hash(x1,y1,salt),a),b);
}

/* Small holes, as in the stone of the dungeon. */
static float holes(float u,float v,int cells,float share,unsigned salt)
{
    const float x=u*cells,y=v*cells;
    const int ix=(int)floorf(x),iy=(int)floorf(y);
    float deep=0.0f;
    for(int j=iy-1;j<=iy+1;j++)for(int i=ix-1;i<=ix+1;i++){
        const int cx=((i%cells)+cells)%cells,cy=((j%cells)+cells)%cells;
        if(hash(cx,cy,salt)>share)continue;
        const float dx=x-i-0.2f-0.6f*hash(cx,cy,salt+1),dy=y-j-0.2f-0.6f*hash(cx,cy,salt+2);
        const float r=0.16f+0.36f*hash(cx,cy,salt+3);
        const float d=1.0f-(dx*dx+dy*dy*1.5f)/(r*r);
        if(d>deep)deep=d;
    }
    return ramp(0.0f,0.8f,deep);
}

static void make_grain(void)
{
    static int made;
    if(made)return;
    for(int y=0;y<GRAIN;y++)for(int x=0;x<GRAIN;x++){
        const float u=(x+0.5f)/GRAIN,v=(y+0.5f)/GRAIN;
        const float bend=0.03f*(waves(u,v,7,5)-0.5f);
        float sum=0.0f,part=0.5f;
        for(int i=0,cells=6;i<7;i++,cells*=2,part*=0.58f)sum+=part*(waves(u+bend,v-bend,cells,11u+(unsigned)i)-0.5f);
        const float cluster=ramp(0.42f,0.70f,waves(u,v,8,31));
        const float rx=0.016f*(waves(u,v,45,61)-0.5f),ry=0.016f*(waves(u,v,45,62)-0.5f);
        sum-=0.055f*cluster*holes(u+bend+rx,v+ry,26,0.34f,41)+0.035f*cluster*holes(u+rx,v+bend+ry,64,0.34f,51);
        grain[y][x]=clamp01(0.55f+sum);
    }
    made=1;
}

static float grain_at(float u,float v)
{
    const float x=(u-floorf(u))*GRAIN,y=(v-floorf(v))*GRAIN;
    const int ix=(int)x,iy=(int)y;
    const float a=x-ix,b=y-iy;
    const int x0=ix&(GRAIN-1),x1=(ix+1)&(GRAIN-1),y0=iy&(GRAIN-1),y1=(iy+1)&(GRAIN-1);
    return mix(mix(grain[y0][x0],grain[y0][x1],a),mix(grain[y1][x0],grain[y1][x1],a),b);
}

static int at_edge(int v,int size){return v<0?0:v>=size?size-1:v;}

static void blur(float *out,const float *in,int stride,float sigma)
{
    static float between[H][W];
    float weight[13],sum=0.0f;
    const int r=(int)ceilf(sigma*2.5f)>6?6:(int)ceilf(sigma*2.5f);
    for(int i=-r;i<=r;i++)sum+=weight[i+r]=expf(-0.5f*i*i/(sigma*sigma));
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        float v=0.0f;
        for(int i=-r;i<=r;i++)v+=weight[i+r]*in[(y*W+at_edge(x+i,W))*stride];
        between[y][x]=v/sum;
    }
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        float v=0.0f;
        for(int i=-r;i<=r;i++)v+=weight[i+r]*between[at_edge(y+i,H)][x];
        out[y*W+x]=v/sum;
    }
}

enum { BLACK_,GRAY_,RUST_,RED_KIND,GREEN_KIND,OTHER_ };

/* Name the colors by what they are, as every computer has its own shades. */
static int kind_of(const uint8_t *c)
{
    const int r=c[0],g=c[1],b=c[2],most=r>g?(r>b?r:b):(g>b?g:b),least=r<g?(r<b?r:b):(g<b?g:b);
    if(most<28)return BLACK_;
    if(g>r+40 && g>b+40)return GREEN_KIND;
    if(r>190 && g<70 && b<70)return RED_KIND;
    if(most-least<24 && most<100)return GRAY_;
    if(r>g+20 && b<48 && g*5<r*3 && r<190)return RUST_;
    return OTHER_;
}

/* The direction of the lines, from the slopes around each pixel. */
static void read_flow(Painter *p,float (*tone)[W])
{
    static float xx[H][W],xy[H][W],yy[H][W],soft[H][W];
    blur(soft[0],tone[0],1,0.7f);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        const float dx=0.5f*(soft[y][at_edge(x+1,W)]-soft[y][at_edge(x-1,W)]);
        const float dy=0.5f*(soft[at_edge(y+1,H)][x]-soft[at_edge(y-1,H)][x]);
        xx[y][x]=dx*dx;xy[y][x]=dx*dy;yy[y][x]=dy*dy;
    }
    blur(soft[0],xx[0],1,1.8f);memcpy(xx,soft,sizeof(xx));
    blur(soft[0],xy[0],1,1.8f);memcpy(xy,soft,sizeof(xy));
    blur(soft[0],yy[0],1,1.8f);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        const float sum=xx[y][x]+soft[y][x]+1e-5f;
        p->flowX[y][x]=(xx[y][x]-soft[y][x])/sum;
        p->flowY[y][x]=2.0f*xy[y][x]/sum;
    }
}

/* Sort the pixels of a page. */
static void read_page(Painter *p,const uint8_t *page,const uint8_t palette[256][3],
    const Dm1ModernEntranceDoors *doors)
{
    static uint8_t kind[H][W],door[H][W],stud[H][W],plate[H][W],grown[H][W];
    static float tone[H][W],xx[H][W],xy[H][W],yy[H][W],soft[H][W];
    const int bottom=doors->top+doors->height;
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        kind[y][x]=(uint8_t)kind_of(palette[page[y*W+x]]);
        door[y][x]=(uint8_t)(x<doors->right && y>=10 && y<bottom && kind[y][x]!=OTHER_ && kind[y][x]!=GREEN_KIND);
    }
#define GRAY(y_,x_) ((x_)>=0 && (x_)<W && (y_)>=0 && (y_)<H && kind[y_][x_]==GRAY_)
#define DARK(y_,x_) ((x_)<0 || (x_)>=W || (y_)<0 || (y_)>=H || kind[y_][x_]==BLACK_)
    /* The plates of the doors are dark with a gray dot at every second pixel
     * of every second row, in turns. Those dots become studs. */
    for(int y=0;y<H;y++)for(int x=0;x<W;x++)
        stud[y][x]=(uint8_t)(door[y][x] && y>doors->top && GRAY(y,x) &&
            ((DARK(y,x+1) && GRAY(y,x+2)) || (DARK(y,x-1) && GRAY(y,x-2))) &&
            (DARK(y+1,x) || DARK(y-1,x)) &&
            (GRAY(y+2,x+1) || GRAY(y+2,x-1) || GRAY(y-2,x+1) || GRAY(y-2,x-1)));
#undef GRAY
#undef DARK
    memcpy(plate,stud,sizeof(plate));
    for(int turn=0;turn<2;turn++){
        for(int y=0;y<H;y++)for(int x=0;x<W;x++){
            int near_=0;
            for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)
                near_+=x+i>=0 && x+i<W && y+j>=0 && y+j<H && plate[y+j][x+i];
            grown[y][x]=(uint8_t)(near_>=2 && door[y][x] && (stud[y][x] || kind[y][x]==BLACK_));
        }
        memcpy(plate,grown,sizeof(plate));
    }
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        const uint8_t *c=palette[page[y*W+x]];
        float *s=p->source[y][x];
        const int k=kind[y][x],in=door[y][x];
        /* The green button is a gem and no leaf. */
        const int leaf=k==GREEN_KIND && !(x>=240 && x<260 && y>=40 && y<66);
        for(int i=0;i<3;i++)s[i]=stud[y][x]?0.0f:c[i]/255.0f;
        tone[y][x]=s[0]*0.30f+s[1]*0.59f+s[2]*0.11f;
        s[TRIM]=(float)(in && !stud[y][x] && (k==GRAY_ || k==RUST_));
        s[BRONZE]=(float)(in && k==RUST_);
        s[RUBY]=(float)(in && k==RED_KIND);
        s[LEAF]=(float)leaf;
        s[LEAF_TONE]=leaf?clamp01((c[1]-140.0f)/80.0f):0.0f;
        s[DOOR]=(float)in;
        s[PLATE]=(float)(plate[y][x] || s[TRIM]>0.0f);
        s[STUD]=(float)stud[y][x];
    }
    /* Behind the leaves the stone goes on. */
    for(int y=0;y<H;y++)for(int x=0;x<W;x++)xx[y][x]=1.0f-p->source[y][x][LEAF];
    blur(xy[0],xx[0],1,2.4f);
    for(int c=0;c<3;c++){
        for(int y=0;y<H;y++)for(int x=0;x<W;x++)yy[y][x]=xx[y][x]*p->source[y][x][c];
        blur(soft[0],yy[0],1,2.4f);
        for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(p->source[y][x][LEAF]>0.0f){
            static const float stone[3]={0.60f,0.45f,0.31f};
            p->source[y][x][c]=(soft[y][x]+0.15f*stone[c])/(xy[y][x]+0.15f);
        }
    }
    read_flow(p,tone);
    for(int c=0;c<3;c++)blur(p->broad[c][0],&p->source[0][0][c],SMOOTH,2.4f);
    blur(p->blurTrim[0],&p->source[0][0][TRIM],SMOOTH,1.1f);
    blur(p->blurDoor[0],&p->source[0][0][DOOR],SMOOTH,1.8f);
    blur(p->blurLeaf[0],&p->source[0][0][LEAF],SMOOTH,1.6f);
}

static float between(const float *map,float x,float y)
{
    x=x<0.0f?0.0f:x>W-1.001f?W-1.001f:x;y=y<0.0f?0.0f:y>H-1.001f?H-1.001f:y;
    const int ix=(int)x,iy=(int)y;
    const float a=x-ix,b=y-iy,*m=map+iy*W+ix;
    return mix(mix(m[0],m[1],a),mix(m[W],m[W+1],a),b);
}

/* Cubic B-spline of first to last - 1. It blurs by about half a pixel. */
static void spline(const Painter *p,float x,float y,float weight,int first,int last,float *out)
{
    const int ix=(int)floorf(x),iy=(int)floorf(y);
    float a[4],b[4];
    for(int i=0;i<2;i++){
        const float t=i?y-iy:x-ix,u=1.0f-t;
        float *w=i?b:a;
        w[0]=u*u*u/6.0f;w[1]=(4.0f-6.0f*t*t+3.0f*t*t*t)/6.0f;
        w[2]=(4.0f-6.0f*u*u+3.0f*u*u*u)/6.0f;w[3]=t*t*t/6.0f;
    }
    for(int j=0;j<4;j++)for(int i=0;i<4;i++){
        const float *s=p->source[at_edge(iy+j-1,H)][at_edge(ix+i-1,W)],w=weight*a[i]*b[j];
        for(int c=first;c<last;c++)out[c]+=w*s[c];
    }
}

/* Smooth along the lines, so that steps of pixels become straight edges. */
static void smooth_rows(Painter *p,int first,int last)
{
    enum { REACH=5 };
    for(int y=first;y<last;y++)for(int x=0;x<FW;x++){
        const float sx=(x+0.5f)/FINE-0.5f,sy=(y+0.5f)/FINE-0.5f;
        float *out=p->fine[y*FW+x],s[SMOOTH]={0},sum=0.0f;
        if(sx<p->left-2 || sx>p->x1+2 || sy<p->y0-2 || sy>p->y1+2)continue;
        const float u=between(p->flowX[0],sx,sy),v=between(p->flowY[0],sx,sy);
        const float coherence=u*u+v*v,angle=0.5f*atan2f(v,u);
        /* The signs above the doors are too small to be drawn out. */
        const float length=(sy<28.0f?1.6f:4.2f)*coherence/REACH;
        const float stepX=-sinf(angle)*length,stepY=cosf(angle)*length;
        for(int i=-REACH;i<=REACH;i++){
            const float w=expf(-0.08f*i*i);
            spline(p,sx+i*stepX,sy+i*stepY,w,TRIM,STUD,s);sum+=w;
        }
        for(int c=TRIM;c<STUD;c++)s[c]/=sum;
        sum=0.0f;
        for(int i=-1;i<=1;i++){
            const float w=i?0.6f:1.0f;
            spline(p,sx+0.7f*i*stepX,sy+0.7f*i*stepY,w,RED_,TRIM,s);sum+=w;
        }
        /* Smoothing takes strength from thin lines. Give it back, or the
         * words on the buttons fade away. */
        float thin=0.0f;
        for(int c=RED_;c<TRIM;c++){
            s[c]/=sum;
            thin+=(s[c]-between(p->broad[c][0],sx,sy))*(c?c==1?0.59f:0.11f:0.30f);
        }
        for(int c=RED_;c<TRIM;c++)s[c]=clamp01(s[c]*(1.0f+0.9f*thin/(0.15f+s[RED_]*0.30f+s[GREEN_]*0.59f+s[BLUE_]*0.11f)));
        spline(p,sx,sy,1.0f,STUD,SMOOTH,s);
        for(int c=0;c<3;c++)out[F_R+c]=s[RED_+c];
        out[F_TRIM]=ramp(0.28f,0.44f,s[TRIM]);
        out[F_BRONZE]=clamp01(s[BRONZE]/(s[TRIM]+0.02f));
        out[F_RUBY]=ramp(0.34f,0.50f,s[RUBY]);
        out[F_LEAF]=ramp(0.40f,0.56f,s[LEAF]);
        out[F_TONE]=s[LEAF_TONE]/(s[LEAF]+0.02f);
        out[F_DOOR]=ramp(0.42f,0.58f,s[DOOR]);
        out[F_PLATE]=ramp(0.45f,0.60f,s[PLATE])*(1.0f-out[F_TRIM]);
        out[F_STUD]=ramp(0.10f,0.50f,s[STUD])*(1.0f-out[F_TRIM]);
        out[F_DARK]=between(p->blurTrim[0],sx,sy)*(1.0f-out[F_TRIM]);
        out[F_SHADE]=between(p->blurDoor[0],sx,sy);
        out[F_LEAFSHADE]=between(p->blurLeaf[0],sx,sy);
        const float metal=1.15f*(s[TRIM]<0.8f?s[TRIM]:0.8f)+0.30f*ramp(0.35f,0.75f,s[PLATE])+
            0.40f*out[F_STUD]+1.6f*s[RUBY];
        const float light=s[0]*0.30f+s[1]*0.59f+s[2]*0.11f;
        const float stone=mix(1.15f*light,0.85f*out[F_TONE]+0.55f*ramp(0.3f,0.8f,s[LEAF]),out[F_LEAF]);
        p->relief[y*FW+x]=mix(stone,metal,out[F_DOOR]);
    }
}

static void slope_rows(Painter *p,int first,int last)
{
    for(int y=first;y<last;y++)for(int x=0;x<FW;x++){
        const float *r=p->relief;
        p->fine[y*FW+x][F_DX]=(r[y*FW+at_edge(x+1,FW)]-r[y*FW+at_edge(x-1,FW)])*FINE*0.5f;
        p->fine[y*FW+x][F_DY]=(r[at_edge(y+1,FH)*FW+x]-r[at_edge(y-1,FH)*FW+x])*FINE*0.5f;
    }
}

/* Light from above on the left, as in the original picture. */
static float shine(float dx,float dy,float power,float *gloss)
{
    const float n=1.0f/sqrtf(dx*dx+dy*dy+1.0f);
    const float d=(dx*0.450f+dy*0.600f+0.661f)*n;
    const float h=(dx*0.247f+dy*0.329f+0.911f)*n;
    *gloss=h>0.0f?powf(h,power):0.0f;
    return d>0.0f?d:0.0f;
}

/* A slope of the grain: how fast it rises to the right and downwards. */
static float grain_slope(float u,float v,float step,float *dx,float *dy)
{
    const float g=grain_at(u,v);
    *dx=grain_at(u+step,v)-g;*dy=grain_at(u,v+step)-g;
    return g;
}

/* The corridor of F0797 from its entrance, in the stone of the dungeon. It
 * uses the camera of the carved stone: 290 pixels of focal length, 1.3125
 * squares behind the party. There is an opening to the right two squares
 * ahead, and a wall ends the corridor after three. */
static void corridor(float sx,float sy,float *color)
{
    const float dx=(sx-111.5f)/290.0f,dy=(sy-71.5f)/290.0f;
    float z=4.8125f,u,v,facing=1.0f;
    int wall=0; /* 0 across, 1 left or right, 2 floor, 3 ceiling. */
    if(dx<0.0f && -0.5f/dx<z){z=-0.5f/dx;wall=1;}
    if(dx>0.0f){
        const float side=0.5f/dx;
        if(side<2.8125f){z=side;wall=1;}
        else if(side<3.8125f)z=3.8125f;
        else if(side<z){z=side;wall=1;}
    }
    if(dy>0.0f && 0.511f/dy<z){z=0.511f/dy;wall=2;}
    if(dy<0.0f && -0.182f/dy<z){z=-0.182f/dy;wall=3;}
    const float x=dx*z,y=dy*z;
    float along,across,length=0.5f,height=0.1733f;
    if(wall==1){along=z+(dx<0.0f?0.21f:0.0f);across=y+0.182f;facing=fabsf(dx)/sqrtf(dx*dx+1.0f);}
    else if(wall==0){along=x+0.13f;across=y+0.182f;}
    else{along=x+(wall==3?0.3f:0.05f);across=z+0.1f;length=0.55f;height=0.3333f;facing=fabsf(dy)/sqrtf(dy*dy+1.0f);}
    const int course=(int)floorf(across/height);
    along+=length*(0.5f*(course&1)+0.16f*hash(course,wall,71));
    const int block=(int)floorf(along/length);
    /* The joints run a little crooked. */
    const float bend=0.022f*(grain_at(along*0.9f,across*0.9f)-0.5f)+0.012f*(grain_at(along*3.1f+0.2f,across*3.1f)-0.5f);
    const float a=along-block*length+bend,b=across-course*height+bend;
    float gap=a<length-a?a:length-a;
    const float other=b<height-b?b:height-b;
    if(other<gap)gap=other;
    const float pixel=0.35f*z/290.0f;
    u=along*0.9f+0.37f*hash(block,course,73);v=across*0.9f+0.41f*hash(block,course,74);
    float gx,gy;
    const float g=grain_slope(u,v,0.0035f+pixel,&gx,&gy);
    /* The torch stands beside the eye, so what turns towards it is bright. */
    const float lean=wall==1?gx:gy;
    const float rough=0.0035f/(0.0035f+pixel);
    const float bump=1.0f+rough*((wall?11.0f:5.0f)*lean+6.0f*(gx-gy));
    const float far2=x*x*0.6f+y*y*0.6f+(z-1.0f)*(z-1.0f);
    float light=1.05f/(far2*1.15f+0.55f)*(0.42f+0.58f*sqrtf(facing))*clamp01(0.30f+0.70f*bump);
    light*=(0.45f+1.05f*g)*(0.90f+0.20f*hash(block,course,75+(unsigned)wall));
    /* Worn edges round off towards a narrow joint. */
    light*=(0.55f+0.45f*ramp(0.0f,0.050f,gap))*(0.30f+0.70f*ramp(0.0015f,0.0085f+pixel,gap));
    if(wall==2)light*=0.78f;
    /* Dark corners. */
    const float low=0.511f-y,high=y+0.182f,side=0.5f-fabsf(x);
    float corner=1.0f;
    if(wall!=2)corner*=0.55f+0.45f*ramp(0.0f,0.11f,low);
    if(wall!=3)corner*=0.55f+0.45f*ramp(0.0f,0.11f,high);
    if(wall!=1)corner*=0.55f+0.45f*ramp(0.0f,0.13f,side);
    light*=corner;
    const float warm=0.96f+0.08f*hash(block,course,79);
    color[0]=light*0.86f;color[1]=light*0.60f*warm;color[2]=light*0.34f*warm*warm;
}

static void paint_rows(Painter *p,int first,int last)
{
    const int scale=p->scale,width=W*scale;
    for(int y=first;y<last;y++){
        if(y<p->y0*scale || y>=p->y1*scale)continue;
        for(int x=p->x0*scale;x<p->x1*scale;x++){
            const float sx=(x+0.5f)/scale-0.5f,sy=(y+0.5f)/scale-0.5f;
            uint8_t *out=p->rgba+((size_t)y*width+x)*4u;
            float color[3];
            if(p->corridor && sx<DM1_ENTRANCE_VIEW_W-0.5f)corridor(sx,sy,color);
            else{
                float f[F_COUNT],gloss,gx,gy;
                float fx=(x+0.5f)*FINE/scale-0.5f,fy=(y+0.5f)*FINE/scale-0.5f;
                fx=fx<0.0f?0.0f:fx>FW-1.001f?FW-1.001f:fx;fy=fy<0.0f?0.0f:fy>FH-1.001f?FH-1.001f:fy;
                const int ix=(int)fx,iy=(int)fy;
                const float a=fx-ix,b=fy-iy,(*m)[F_COUNT]=p->fine+iy*FW+ix;
                for(int c=0;c<F_COUNT;c++)
                    f[c]=mix(mix(m[0][c],m[1][c],a),mix(m[FW][c],m[FW+1][c],a),b);
                const float broad=grain_at(sx/260.0f+0.3f,sy/260.0f+0.2f);
                const float step=1.0f/(150.0f*(scale<6?scale:6));
                float stone[3]={0},metal[3]={0};
                if(f[F_DOOR]<1.0f){
                    const float g=grain_slope(sx/150.0f,sy/150.0f,step,&gx,&gy);
                    const float k=150.0f*step;
                    const float rough=1.25f*(1.0f-f[F_LEAF]);
                    const float dx=0.55f*f[F_DX]+rough*gx/k,dy=0.55f*f[F_DY]+rough*gy/k;
                    const float light=(0.24f+1.12f*shine(dx,dy,18.0f,&gloss))*(0.72f+0.5f*broad);
                    const float shade=(1.0f-0.55f*f[F_LEAFSHADE])*(1.0f-0.55f*f[F_SHADE])*(0.72f+0.5f*g);
                    /* White and gray ground takes the color of the sand. */
                    const float pale=ramp(0.10f,0.02f,f[F_R]-f[F_B]-0.02f)*ramp(0.25f,0.6f,f[F_G]);
                    const float tint[3]={1.06f-0.30f*pale,0.97f-0.33f*pale,0.84f-0.34f*pale};
                    const float low[3]={0.045f,0.13f,0.025f},high[3]={0.27f,0.45f,0.08f};
                    for(int c=0;c<3;c++){
                        const float rock=f[F_R+c]*light*shade*tint[c];
                        const float leaf=mix(low[c],high[c],clamp01(f[F_TONE]))*light*(0.75f+0.5f*g)+0.07f*gloss;
                        stone[c]=mix(rock,leaf,f[F_LEAF]);
                    }
                }
                if(f[F_DOOR]>0.0f){
                    const float g=grain_slope(sx/95.0f+0.5f,sy/95.0f,step,&gx,&gy);
                    const float k=95.0f*step,rough=0.30f*(1.0f-0.5f*f[F_TRIM]);
                    const float dx=0.60f*f[F_DX]+rough*gx/k,dy=0.60f*f[F_DY]+rough*gy/k;
                    const float light=shine(dx,dy,20.0f,&gloss);
                    const float iron[3]={0.150f,0.145f,0.145f},plate[3]={0.235f,0.205f,0.175f};
                    const float steel[3]={0.47f,0.455f,0.43f},bronze[3]={0.58f,0.33f,0.12f};
                    const float worn=(0.55f+0.9f*broad)*(0.70f+0.55f*g);
                    const float dark=1.0f-0.75f*f[F_DARK];
                    for(int c=0;c<3;c++){
                        const float trim=mix(steel[c],bronze[c],f[F_BRONZE]);
                        float v=mix(mix(iron[c],plate[c],f[F_PLATE]),trim,f[F_TRIM])*worn*dark*(0.20f+1.10f*light);
                        v+=gloss*(0.02f+0.50f*f[F_TRIM]+0.10f*f[F_STUD])*trim;
                        const float ruby=(c?0.015f:0.75f)*(0.35f+1.1f*light)+0.55f*gloss*gloss;
                        metal[c]=mix(v,ruby,f[F_RUBY]);
                    }
                }
                for(int c=0;c<3;c++)color[c]=mix(stone[c],metal[c],f[F_DOOR]);
            }
            for(int c=0;c<3;c++){
                /* A soft shoulder, so that bright stone keeps its grain. */
                const float v=color[c]<0.0f?0.0f:color[c]*1.12f/(1.0f+0.16f*color[c]);
                out[c]=(uint8_t)(v>=1.0f?255.0f:v*255.0f+0.5f);
            }
            out[3]=255;
        }
    }
}

typedef void (*Rows)(Painter *,int,int);

#ifdef FIRESTAFF_DM1_PARALLEL_SCENE
enum { BAND=16, MAX_WORKERS=8 };
typedef struct Queue { Painter *painter; Rows rows; int height; SDL_AtomicInt next; } Queue;

static int SDLCALL worker(void *argument)
{
    Queue *q=argument;
    for(;;){
        const int first=SDL_AddAtomicInt(&q->next,BAND);
        if(first>=q->height)return 0;
        q->rows(q->painter,first,first+BAND<q->height?first+BAND:q->height);
    }
}
#endif

static void run(Painter *p,Rows rows,int height)
{
#ifdef FIRESTAFF_DM1_PARALLEL_SCENE
    Queue q={.painter=p,.rows=rows,.height=height};
    SDL_Thread *threads[MAX_WORKERS]={0};
    int count=SDL_GetNumLogicalCPUCores();
    if(count>MAX_WORKERS)count=MAX_WORKERS;
    SDL_SetAtomicInt(&q.next,0);
    for(int i=1;i<count;i++)threads[i]=SDL_CreateThread(worker,"Modern entrance",&q);
    (void)worker(&q);
    for(int i=1;i<count;i++)if(threads[i])SDL_WaitThread(threads[i],NULL);
#else
    rows(p,0,height);
#endif
}

static int paint(const uint8_t *page,const uint8_t palette[256][3],
    const Dm1ModernEntranceDoors *doors,int open,int scale,uint8_t *rgba)
{
    Painter *p=calloc(1,sizeof(*p));
    int ok=0;
    if(!p)return 0;
    p->fine=calloc((size_t)FW*FH,sizeof(*p->fine));
    p->relief=calloc((size_t)FW*FH,sizeof(*p->relief));
    if(p->fine && p->relief){
        p->rgba=rgba;p->scale=scale;p->corridor=open;
        p->x0=0;p->left=open?DM1_ENTRANCE_VIEW_W:0;p->y0=open?doors->top:0;
        p->x1=open?doors->right:W;p->y1=open?doors->top+doors->height:H;
        read_page(p,page,palette,doors);
        run(p,smooth_rows,FH);
        run(p,slope_rows,FH);
        run(p,paint_rows,H*scale);
        ok=1;
    }
    free(p->fine);free(p->relief);free(p);
    return ok;
}

void dm1_modern_entrance_free(Dm1ModernEntrance *e)
{
    if(!e)return;
    free(e->shut);free(e->open);
    memset(e,0,sizeof(*e));
}

/* A page whose shades are speckles of two or more colors (ANIM END). Each pixel
 * becomes the mean of those around it that look alike, both by themselves and
 * in a softened copy of the page, where speckles are gone but edges are not. */
enum { NEAR_=4, PW=W+2*NEAR_, PH=H+2*NEAR_ };
static struct Speckles { float page[3][PH][PW],guide[3][PH][PW],space,alike,same; int reach; } speckles;

static void speckle_pages(Painter *p,float (*guide)[H][W])
{
    for(int c=0;c<3;c++)for(int y=0;y<PH;y++)for(int x=0;x<PW;x++){
        const int sx=at_edge(x-NEAR_,W),sy=at_edge(y-NEAR_,H);
        speckles.page[c][y][x]=p->source[sy][sx][c];
        speckles.guide[c][y][x]=guide?guide[c][sy][sx]:p->source[sy][sx][c];
    }
}

static void even_rows(Painter *p,int first,int last)
{
    const struct Speckles *s=&speckles;
    const int r=s->reach,x0=p->x0,x1=p->x1;
    for(int y=first>p->y0?first:p->y0;y<last && y<p->y1;y++){
        float sum[3][W]={{0}},all[W]={0};
        for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++){
            const float away=(float)(i*i+j*j)*s->space;
            const float *a[3],*b[3],*g[3],*h[3];
            for(int c=0;c<3;c++){
                a[c]=&s->page[c][y+NEAR_][NEAR_];b[c]=&s->page[c][y+NEAR_+j][NEAR_+i];
                g[c]=&s->guide[c][y+NEAR_][NEAR_];h[c]=&s->guide[c][y+NEAR_+j][NEAR_+i];
            }
            for(int x=x0;x<x1;x++){
                const float d0=h[0][x]-g[0][x],d1=h[1][x]-g[1][x],d2=h[2][x]-g[2][x];
                const float e0=b[0][x]-a[0][x],e1=b[1][x]-a[1][x],e2=b[2][x]-a[2][x];
                /* (1-t/16)^16 stands in for exp(-t). */
                float w=1.0f-0.0625f*(away+(d0*d0+d1*d1+d2*d2)*s->alike+(e0*e0+e1*e1+e2*e2)*s->same);
                w=w>0.0f?w:0.0f;w*=w;w*=w;w*=w;w*=w;
                sum[0][x]+=w*b[0][x];sum[1][x]+=w*b[1][x];sum[2][x]+=w*b[2][x];all[x]+=w;
            }
        }
        for(int x=x0;x<x1;x++)for(int c=0;c<3;c++)p->source[y][x][c]=sum[c][x]/all[x];
    }
}

/* Only the part to paint has changed since the last call. */
static void even_out(Painter *p)
{
    static float soft[3][H][W],kept[H][W][3];
    const int x0=p->x0,y0=p->y0,x1=p->x1,y1=p->y1;
    for(int c=0;c<3;c++)blur(soft[c][0],&p->source[0][0][c],SMOOTH,0.9f);
    speckle_pages(p,soft);
    speckles.reach=4;speckles.space=0.5f/(2.2f*2.2f);
    speckles.alike=0.5f/(0.07f*0.07f);speckles.same=0.5f/(0.22f*0.22f);
    /* The second round reads three pixels beyond its own. */
    p->x0=x0>3?x0-3:0;p->y0=y0>3?y0-3:0;p->x1=x1<W-3?x1+3:W;p->y1=y1<H-3?y1+3:H;
    run(p,even_rows,H);
    speckle_pages(p,NULL);
    speckles.reach=3;speckles.space=0.5f/(1.8f*1.8f);
    speckles.alike=0.5f/(0.05f*0.05f);speckles.same=0.0f;
    p->x0=x0;p->y0=y0;p->x1=x1;p->y1=y1;
    run(p,even_rows,H);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++)for(int c=0;c<3;c++){
        if(y>=y0 && y<y1 && x>=x0 && x<x1)kept[y][x][c]=p->source[y][x][c];
        else p->source[y][x][c]=kept[y][x][c];
    }
}

static void title_rows(Painter *p,int first,int last)
{
    enum { REACH=4, WIDE=W*DM1_TITLE_SCALE };
    for(int y=first;y<last;y++)for(int x=p->x0*DM1_TITLE_SCALE;x<p->x1*DM1_TITLE_SCALE;x++){
        if(y<p->y0*DM1_TITLE_SCALE || y>=p->y1*DM1_TITLE_SCALE)break;
        const float sx=(x+0.5f)/DM1_TITLE_SCALE-0.5f,sy=(y+0.5f)/DM1_TITLE_SCALE-0.5f;
        uint8_t *out=p->rgba+((size_t)y*WIDE+x)*4u;
        const int cx=x/DM1_TITLE_SCALE,cy=y/DM1_TITLE_SCALE;
        float s[SMOOTH]={0},sum=0.0f,thin=0.0f;
        out[3]=255;
        if(p->blurTrim[cy][cx]==0.0f){
            for(int c=0;c<3;c++)out[c]=(uint8_t)(p->source[cy][cx][c]*255.0f+0.5f);
            continue;
        }
        const float u=between(p->flowX[0],sx,sy),v=between(p->flowY[0],sx,sy);
        const float angle=0.5f*atan2f(v,u),length=3.4f*(u*u+v*v)/REACH;
        const float stepX=-sinf(angle)*length,stepY=cosf(angle)*length;
        for(int i=-REACH;i<=REACH;i++){
            const float w=expf(-0.11f*i*i);
            spline(p,sx+i*stepX,sy+i*stepY,w,RED_,TRIM,s);sum+=w;
        }
        for(int c=0;c<3;c++){
            static const float part[3]={0.30f,0.59f,0.11f};
            s[c]/=sum;thin+=part[c]*(s[c]-between(p->broad[c][0],sx,sy));
        }
        const float tone=s[0]*0.30f+s[1]*0.59f+s[2]*0.11f;
        for(int c=0;c<3;c++)out[c]=(uint8_t)(clamp01(s[c]*(1.0f+0.9f*thin/(0.12f+tone)))*255.0f+0.5f);
    }
}

static void draw_title(const uint8_t *indexed,const uint8_t palette[256][3],int speckled,uint8_t *rgba)
{
    static Painter p;
    static float tone[H][W];
    /* Most frames of an animation change a small part. */
    static uint8_t last[H][W],colors[256][3],*kept;
    static int lastSpeckled;
    const size_t bytes=(size_t)W*H*DM1_TITLE_SCALE*DM1_TITLE_SCALE*4u;
    if(!indexed || !palette || !rgba)return;
    p.x0=0;p.y0=0;p.x1=W;p.y1=H;
    if(kept && speckled==lastSpeckled && !memcmp(colors,palette,sizeof(colors))){
        /* So far does one pixel show: 10, and 10 more when speckles go. */
        const int REACH=speckled?20:10;
        p.x0=W;p.y0=H;p.x1=0;p.y1=0;
        for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(last[y][x]!=indexed[y*W+x]){
            if(x<p.x0)p.x0=x;
            if(x>=p.x1)p.x1=x+1;
            if(y<p.y0)p.y0=y;
            if(y>=p.y1)p.y1=y+1;
        }
        if(p.x0>=p.x1){
            memcpy(rgba,kept,bytes);
            return;
        }
        p.x0=p.x0>REACH?p.x0-REACH:0;p.y0=p.y0>REACH?p.y0-REACH:0;
        p.x1=p.x1<W-REACH?p.x1+REACH:W;p.y1=p.y1<H-REACH?p.y1+REACH:H;
    }
    const int keep=kept || (kept=malloc(bytes))!=NULL;
    memcpy(last,indexed,sizeof(last));memcpy(colors,palette,sizeof(colors));
    lastSpeckled=speckled;
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        for(int c=0;c<3;c++)p.source[y][x][c]=palette[indexed[y*W+x]][c]/255.0f;
    }
    if(speckled)even_out(&p);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++)
        tone[y][x]=p.source[y][x][0]*0.30f+p.source[y][x][1]*0.59f+p.source[y][x][2]*0.11f;
    /* Flat areas need no work. Blur of trim marks the rest here. */
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        int flat=!speckled;
        for(int j=-4;j<=4 && flat;j++)for(int i=-4;i<=4 && flat;i++)
            flat=indexed[at_edge(y+j,H)*W+at_edge(x+i,W)]==indexed[y*W+x];
        p.blurTrim[y][x]=(float)!flat;
    }
    read_flow(&p,tone);
    for(int c=0;c<3;c++)blur(p.broad[c][0],&p.source[0][0][c],SMOOTH,1.6f);
    p.rgba=keep?kept:rgba;
    run(&p,title_rows,H*DM1_TITLE_SCALE);
    if(keep)memcpy(rgba,kept,bytes);
}

void dm1_modern_title_draw(const uint8_t *indexed,const uint8_t palette[256][3],uint8_t *rgba)
{
    draw_title(indexed,palette,0,rgba);
}

void dm1_modern_film_draw(const uint8_t *indexed,const uint8_t palette[256][3],uint8_t *rgba)
{
    draw_title(indexed,palette,1,rgba);
}

int dm1_modern_entrance_draw(Dm1ModernEntrance *e,const uint8_t *closed,
    const uint8_t *screen,const uint8_t palette[256][3],
    const Dm1ModernEntranceDoors *d,int brightness,int scale,uint8_t *rgba)
{
    const size_t row=(size_t)W*scale*4u;
    if(!e || !closed || !screen || !palette || !d || !rgba || scale<2 || scale>16 ||
       d->top<0 || d->height<=0 || d->top+d->height>H || d->seam<=0 || d->right<=d->seam ||
       d->right>W || d->moved<0)return 0;
    if(!e->ready || e->scale!=scale || memcmp(e->closed,closed,sizeof(e->closed)) ||
       memcmp(e->screen,screen,sizeof(e->screen)) || memcmp(e->palette,palette,sizeof(e->palette))){
        make_grain();
        dm1_modern_entrance_free(e);
        e->shut=malloc(row*H*scale);e->open=malloc(row*H*scale);
        if(!e->shut || !e->open || !paint(closed,palette,d,0,scale,e->shut) ||
           !paint(screen,palette,d,1,scale,e->open)){
            dm1_modern_entrance_free(e);
            return 0;
        }
        memcpy(e->closed,closed,sizeof(e->closed));
        memcpy(e->screen,screen,sizeof(e->screen));
        memcpy(e->palette,palette,sizeof(e->palette));
        e->scale=scale;e->ready=1;
    }
    memcpy(rgba,e->shut,row*H*scale);
    if(d->moved>0)for(int y=d->top*scale;y<(d->top+d->height)*scale;y++){
        uint8_t *to=rgba+(size_t)y*row;
        const uint8_t *from=e->shut+(size_t)y*row;
        const size_t cell=(size_t)scale*4u;
        const int left=d->seam-d->moved,start=d->seam+d->moved;
        memcpy(to,e->open+(size_t)y*row,(size_t)d->right*cell);
        if(left>0)memcpy(to,from+(size_t)d->moved*cell,(size_t)left*cell);
        if(start<d->right)memcpy(to+(size_t)start*cell,from+(size_t)d->seam*cell,(size_t)(d->right-start)*cell);
    }
    if(brightness<256){
        const int b=brightness<0?0:brightness;
        for(size_t i=0;i<row*H*scale;i++)if((i&3u)!=3u)rgba[i]=(uint8_t)(rgba[i]*b/256);
    }
    return 1;
}
