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

int dm1_modern_effect_hidden(const Dm1ModernEffectCover *cover,int number,float x,float y)
{
    int hidden=0;
    if(!cover || !cover->order || number<1)return 0;
    x=x*cover->scale-cover->x;
    y=y*cover->scale-cover->y;
    if(x<0.5f || y<0.5f || x>=cover->width-0.5f || y>=cover->height-0.5f)return 0;
    /* Four samples around the place soften the outline. */
    for(int i=0;i<4;i++)
        hidden+=cover->order[(size_t)(y+(i&2?0.49f:-0.49f))*cover->width+
                             (size_t)(x+(i&1?0.49f:-0.49f))]>=number;
    return hidden;
}

/* Add the light of the effects to the scene around them. */
static void draw_light(uint8_t *canvas,int stride,int scale,int above,int below,
    float light[3][GLOW_W*GLOW_H])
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
    if(top==0)top=-above*scale;
    if(bottom==GLOW_H*cell)bottom+=below*scale;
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
        uint8_t *out=canvas+(ptrdiff_t)y*stride;
        for(int x=0;x<width*4;x+=4){
            /* Stone reflects the light and the air holds a little of it. */
            unsigned value[3],most=255u;
            for(int c=0;c<3;c++){
                value[c]=out[x+c]+(((out[x+c]+10u)*row[x+c])>>8);
                if(value[c]>most)most=value[c];
            }
            /* Light beyond white keeps most of its color. */
            for(int c=0;c<3;c++)
                out[x+c]=(uint8_t)(most==255u?value[c]:
                    ((value[c]>255u?255u:value[c])+3u*(value[c]*255u/most))/4u);
        }
    }
}

typedef struct { int left,top,right,bottom,pixels,boxed; float tint[3]; } Extent;

static int fills_view(const Extent *e)
{
    return !e->boxed && e->right-e->left+1>WIDTH*3/4 && e->bottom-e->top+1>HEIGHT*3/4;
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
    float strength=(kind==DM1_EFFECT_FIRE?1.5f:1.3f)*(fills_view(e)?0.7f:1.0f)*
        (0.92f+0.16f*noise(seconds*9.0f,(float)kind,0.5f));
    for(int i=0;i<GLOW_W*GLOW_H;i++)for(int c=0;c<3;c++)
        light[c][i]+=glow[i]/power*strength*e->tint[c]/255.0f;
}

static float layers(float x,float y,float z)
{
    return 0.52f*noise(x,y,z)+0.30f*noise(x*2.03f+7.1f,y*2.03f+7.1f,z*2.03f+7.1f)+
           0.18f*noise(x*4.1f+3.7f,y*4.1f+3.7f,z*4.1f+3.7f);
}

/* Sparks that leave the middle one after the other. */
enum { SPARKS=16, BRANCHES=7 };
typedef struct {
    int kind,sparks,around;           /* Around the eye. */
    float burst,seconds,tint[3];      /* tint is linear. */
    float spark[SPARKS][3],flash;     /* Place and strength. */
    float branch[BRANCHES][4];        /* Cosine, sine, reach and seed. */
    float root[BRANCHES][2];          /* Where a twig leaves the arc. */
} Volume;

/* The contacts of the altar lie at this share of the radius. */
static const float ARC_END=0.8f;

/* The height of a strand between the contacts. */
static float arc_height(float x,float seed)
{
    const float u=x/ARC_END,free=1.0f-u*u;
    if(free<=0.0f)return 0.0f;
    return sqrtf(free)*((noise(x*3.2f+9.0f,seed,1.0f)-0.5f)*0.42f+
        (noise(x*9.0f+9.0f,seed,4.0f)-0.5f)*0.28f+(noise(x*27.0f+9.0f,seed,7.0f)-0.5f)*0.12f);
}

static void volume_prepare(Volume *v,int kind,int burst,int around,const float tint[3],float seconds)
{
    memset(v,0,sizeof(*v));
    v->kind=kind;v->burst=(float)burst;v->around=around;v->seconds=seconds;
    for(int c=0;c<3;c++)v->tint[c]=powf(tint[c]/255.0f,2.2f);
    v->sparks=around?0:kind==DM1_EFFECT_FIRE?16:kind==DM1_EFFECT_MAGIC?14:0;
    for(int i=0;i<v->sparks;i++){
        const int fire=kind==DM1_EFFECT_FIRE;
        const float run=fire?seconds*(0.9f+hash(i,1,6))+hash(i,2,6):
            seconds*(0.8f+0.8f*hash(i,1,8))+hash(i,2,8);
        const int turn=(int)floorf(run);
        const float life=run-turn,a=6.2832f*hash(i,turn,fire?7:3);
        const float way=fire?0.25f+0.65f*life:0.12f+0.80f*life*sqrtf(hash(i,turn,4));
        v->spark[i][0]=cosf(a)*way;
        v->spark[i][1]=sinf(a)*way+(fire?0.14f*life:0.0f);
        v->spark[i][2]=fire?2.4f*(1.0f-life):2.8f*sinf(3.1416f*life);
    }
    if(kind!=DM1_EFFECT_BOLT && kind!=DM1_EFFECT_ARC)return;
    /* The branches jump several times a second. */
    const int beat=(int)floorf(seconds*13.0f);
    v->flash=0.65f+0.35f*hash(beat,3,9);
    if(kind==DM1_EFFECT_ARC){
        /* Twigs leave the strongest strand to either side. */
        for(int i=0;i<BRANCHES;i++){
            const float a=(0.5f+0.8f*hash(i,beat,4))*(hash(i,beat,6)<0.5f?-1.0f:1.0f);
            v->branch[i][0]=cosf(a)*(hash(i,beat,7)<0.5f?-1.0f:1.0f);v->branch[i][1]=sinf(a);
            v->branch[i][2]=0.10f+0.20f*hash(i,beat,5);
            v->branch[i][3]=hash(i,beat,11)*50.0f;
            v->root[i][0]=ARC_END*(-0.85f+1.7f*(i+hash(i,beat,12))/BRANCHES);
            v->root[i][1]=arc_height(v->root[i][0],v->branch[0][3]);
        }
        return;
    }
    for(int i=0;i<BRANCHES;i++){
        const float a=6.2832f*(i+0.8f*hash(i,beat,4))/BRANCHES;
        v->branch[i][0]=cosf(a);v->branch[i][1]=sinf(a);
        v->branch[i][2]=0.55f+0.42f*hash(i,beat,5);
        v->branch[i][3]=hash(i,beat,11)*50.0f;
    }
}

/* Linear light at x,y from the middle, y up and 1 at the rim, and how much of
 * the scene behind it hides. These are the spells of CSB Modern, as in the
 * shader spell_source of csb_v22_gl_volume.c. */
static float volume_light(const Volume *v,float x,float y,float light[3])
{
    const float t=v->seconds,r=sqrtf(x*x+y*y),ux=x/(r+0.001f),uy=y/(r+0.001f);
    float cover=0.0f;
    light[0]=light[1]=light[2]=0.0f;
    if(r>=1.0f && !v->around)return 0.0f;
    if(v->kind==DM1_EFFECT_FIRE){
        /* A white-hot middle in rolling flames, with soot in a blast. */
        const float k=v->burst>0.0f?2.3f:3.4f;
        const float roll=layers(x*k,y*k-t*2.6f,t*1.5f),lick=layers(ux*2.6f,uy*2.6f,r*2.4f-t*3.4f);
        float edge=(v->burst>0.0f?0.80f:0.62f+0.16f*y)+(lick-0.5f)*0.75f;
        /* Around the eye the flames leave the middle of the view open. */
        const float d=v->around?0.34f+(lick-0.5f)*0.9f-0.72f*expf(-r*r*7.0f):
            1.0f-r/(edge<0.05f?0.05f:edge);
        const float heat=ramp(0.0f,v->burst>0.0f?0.80f:0.62f,d+(roll-0.5f)*0.85f);
        const float h3=heat*heat*heat,h9=h3*h3*h3;
        const float soot=1.0f-0.72f*v->burst*(1.0f-0.9f*h9)*ramp(0.44f,0.62f,roll)*ramp(0.0f,0.25f,d);
        const float glow=0.10f*expf(-r*r*3.4f);
        light[0]=(1.5f*heat+2.6f*h3+1.98f*h9)*soot+glow;
        light[1]=(0.195f*heat+1.3f*h3+1.76f*h9)*soot+0.08f*glow;
        light[2]=(0.018f*heat+0.208f*h3+1.1f*h9)*soot+0.006f*glow;
        cover=ramp(0.0f,0.30f,d)*ramp(0.05f,0.50f,heat)*0.86f;
    }else if(v->kind==DM1_EFFECT_BOLT){
        for(int i=0;i<BRANCHES;i++){
            const float *b=v->branch[i],along=b[0]*x+b[1]*y;
            if(along<-0.02f || along>b[2])continue;
            const float bend=(noise(along*9.0f,b[3],b[3]*3.1f)-0.5f)*0.30f+
                (noise(along*27.0f,b[3]+5.0f,b[3])-0.5f)*0.12f;
            const float off=fabsf(b[0]*y-b[1]*x-bend*ramp(0.0f,0.16f,along));
            const float on=ramp(-0.02f,0.03f,along)*(1.0f-ramp(b[2]*0.6f,b[2],along));
            const float wide=0.018f*(1.15f-along),white=3.4f*on*expf(-off*off/(wide*wide));
            const float halo=0.85f*on*expf(-off/0.055f);
            light[0]+=0.85f*white+v->tint[0]*halo;
            light[1]+=0.92f*white+v->tint[1]*halo;
            light[2]+=white+v->tint[2]*halo;
        }
        const float heart=2.2f*expf(-r*r/0.012f),around=0.55f*expf(-r*r*5.0f);
        light[0]=light[0]*v->flash+0.8f*heart+v->tint[0]*around;
        light[1]=light[1]*v->flash+0.9f*heart+v->tint[1]*around;
        light[2]=light[2]*v->flash+heart+v->tint[2]*around;
    }else if(v->kind==DM1_EFFECT_ARC){
        const float on=1.0f-ramp(ARC_END-0.02f,ARC_END+0.01f,fabsf(x));
        for(int i=0;i<3 && on>0.0f;i++){
            const float off=fabsf(y-arc_height(x,v->branch[i][3])),share=on*(i?0.38f:1.0f);
            const float wide=i?0.012f:0.018f,white=3.4f*share*expf(-off*off/(wide*wide));
            const float halo=0.55f*share*expf(-off/0.06f);
            light[0]+=0.95f*white+v->tint[0]*halo;
            light[1]+=0.95f*white+v->tint[1]*halo;
            light[2]+=0.80f*white+v->tint[2]*halo;
        }
        for(int i=0;i<BRANCHES;i++){
            const float *b=v->branch[i],dx=x-v->root[i][0],dy=y-v->root[i][1];
            const float along=b[0]*dx+b[1]*dy;
            if(along<0.0f || along>b[2])continue;
            const float bend=(noise(along*27.0f,b[3]+5.0f,b[3])-0.5f)*0.14f;
            const float off=fabsf(b[0]*dy-b[1]*dx-bend*ramp(0.0f,0.05f,along));
            const float left=1.0f-along/b[2],white=2.4f*left*expf(-off*off/0.00017f);
            const float halo=0.45f*left*expf(-off/0.045f);
            light[0]+=0.95f*white+v->tint[0]*halo;
            light[1]+=0.90f*white+v->tint[1]*halo;
            light[2]+=0.60f*white+v->tint[2]*halo;
        }
        /* Both contacts glow, and so does the air between them. */
        const float ex=fabsf(x)-ARC_END,end=ex*ex+y*y;
        const float flare=1.5f*expf(-end/0.0035f),around=0.30f*expf(-end/0.045f)+
            0.16f*on*expf(-y*y/0.05f);
        light[0]=light[0]*v->flash+flare+v->tint[0]*around;
        light[1]=light[1]*v->flash+0.9f*flare+v->tint[1]*around;
        light[2]=light[2]*v->flash+0.6f*flare+v->tint[2]*around;
    }else if(v->kind==DM1_EFFECT_MAGIC){
        /* A bright heart with wisps. */
        const float curl=layers(x*3.2f+sinf(t*0.9f),y*3.2f+cosf(t*0.8f),t*1.3f);
        const float body=0.60f*(0.72f+0.6f*curl),veil=1.0f-ramp(body*0.25f,body,r);
        const float haze=veil*curl*2.0f+0.40f*expf(-r*r*4.0f),heart=3.0f*expf(-r*r/0.020f);
        for(int c=0;c<3;c++)light[c]=v->tint[c]*haze+(0.3f*v->tint[c]+0.7f)*heart;
    }else if(v->kind==DM1_EFFECT_SLIME){
        /* A wet lump that wobbles. */
        const float skin=0.56f+0.13f*noise(ux*1.9f,uy*1.9f,t*1.8f)+0.06f*noise(ux*5.0f,uy*5.0f,t*2.6f);
        const float z2=1.0f-r*r/(skin*skin);
        if(z2<=0.0f)return 0.0f;
        const float z=sqrtf(z2);
        float nx=x/skin+0.5f*layers(x*5.0f,y*5.0f,t*0.7f)-0.25f;
        float ny=y/skin+0.5f*layers(x*5.0f+9.0f,y*5.0f+9.0f,t*0.7f+9.0f)-0.25f;
        const float n=1.0f/sqrtf(nx*nx+ny*ny+z*z);
        nx*=n;ny*=n;
        /* Lamp and half vector to the eye, both of length one. */
        float lit=0.352f*nx+0.554f*ny+0.755f*z*n,shine=0.188f*nx+0.296f*ny+0.937f*z*n;
        lit=lit<0.0f?0.0f:lit;shine=shine<0.0f?0.0f:powf(shine,60.0f)*0.85f;
        cover=ramp(0.0f,0.06f,z2)*0.96f;
        const float shade=0.05f+0.42f*lit+0.10f*(1.0f-z)*(1.0f-z);
        light[0]=cover*(v->tint[0]*shade+shine);
        light[1]=cover*(v->tint[1]*0.86f*shade+0.8f*shine);
        light[2]=cover*(v->tint[2]*0.62f*shade+0.55f*shine);
    }else{
        /* Poison and smoke: thick slow clouds in the torch light. */
        const float sway=0.15f*sinf(t*0.5f),px=x*2.4f+sway,py=y*2.4f-t*0.28f;
        const float puff=layers(px,py,t*0.33f),fine=layers(x*6.0f,y*6.0f-t*0.5f,t*0.5f+4.0f);
        const float body=(v->around?0.42f:1.0f-r/0.92f)+(puff-0.5f)*1.7f+(fine-0.5f)*0.5f;
        cover=ramp(0.05f,0.85f,body)*(v->around?0.70f:v->kind==DM1_EFFECT_POISON?0.80f:0.88f);
        if(cover<=0.0f)return 0.0f;
        float shade=0.42f+2.6f*(puff-layers(px+0.24f,py+0.312f,t*0.33f));
        shade=shade<0.06f?0.06f:shade>1.0f?1.0f:shade;
        const float lit=cover*(0.22f+1.15f*shade)*(0.65f+0.7f*fine);
        const float own=v->kind==DM1_EFFECT_POISON?0.10f*cover*fine*fine:0.0f;
        light[0]=v->tint[0]*(lit+own);
        light[1]=v->tint[1]*(0.84f*lit+own);
        light[2]=v->tint[2]*(0.62f*lit+own);
    }
    if(v->sparks){
        const int fire=v->kind==DM1_EFFECT_FIRE;
        for(int i=0;i<v->sparks;i++){
            const float dx=x-v->spark[i][0],dy=y-v->spark[i][1],far2=dx*dx+dy*dy;
            if(far2>0.004f)continue;
            const float g=v->spark[i][2]*expf(-far2/(fire?0.00035f:0.0005f));
            light[0]+=g*(fire?1.0f:0.45f*v->tint[0]+0.55f);
            light[1]+=g*(fire?0.42f:0.45f*v->tint[1]+0.55f);
            light[2]+=g*(fire?0.07f:0.45f*v->tint[2]+0.55f);
        }
    }
    const float fade=v->around?1.0f:1.0f-ramp(v->kind==DM1_EFFECT_ARC?0.88f:0.70f,1.0f,r);
    for(int c=0;c<3;c++)light[c]*=fade;
    return cover*fade;
}

/* The cage as a lattice of glowing strands in the front face of its square
 * and a dimmer one in the back. U and v span the front face. Eye is where the
 * party looks and back the size of a step in the front in the back face. */
static float cage_light(float u,float v,const float eye[2],float back,
    const float thin[2],float seconds,float light[3])
{
    static const float tone[3]={0.68f,1.0f,0.08f},white[3]={1.0f,1.0f,0.75f};
    float cover=0.0f;
    light[0]=light[1]=light[2]=0.0f;
    for(int layer=0;layer<2;layer++){
        const float px=layer?eye[0]+(u-eye[0])*back:u;
        const float py=layer?eye[1]+(v-eye[1])*back:v;
        const float turn=seconds*1.9f+layer;
        if(px<=0.0f || py<=0.0f || px>=1.0f || py>=1.0f)continue;
        const float edgeX=px<0.5f?px:1.0f-px,edgeY=py<0.5f?py:1.0f-py;
        const float edge=ramp(0.0f,0.06f,edgeX)*ramp(0.0f,0.06f,edgeY);
        const float qx=px*6.0f+layer*0.5f+0.055f*sinf(py*21.0f+turn);
        const float qy=py*5.0f+layer*0.5f+0.055f*sinf(px*23.0f-turn);
        const float dx=(qx-floorf(qx)-0.5f)/6.0f,dy=(qy-floorf(qy)-0.5f)/5.0f;
        const float ax=dx*dx/(thin[0]*thin[0]),ay=dy*dy/(thin[1]*thin[1]);
        const float cx=1.0f/((1.0f+0.5f*ax)*(1.0f+0.5f*ax));
        const float cy=1.0f/((1.0f+0.5f*ay)*(1.0f+0.5f*ay));
        /* Pulses run along the strands. */
        float runX=0.5f+0.5f*cosf(6.2832f*(py*2.0f+seconds*0.8f+0.37f*floorf(qx)));
        float runY=0.5f+0.5f*cosf(6.2832f*(px*2.0f-seconds*0.8f+0.41f*floorf(qy)));
        runX=0.55f+0.9f*runX*runX*runX;runY=0.55f+0.9f*runY*runY*runY;
        const float near2=(dx*dx+dy*dy)/0.0003f,knot=1.0f/((1.0f+near2)*(1.0f+near2));
        const float hot=cx*runX+cy*runY+knot;
        const float soft=runX/(4.0f+ax)+runY/(4.0f+ay)+0.5f*knot;
        const float here=layer?0.38f*edge:0.35f+0.65f*edge;
        for(int c=0;c<3;c++)light[c]+=here*(tone[c]*(0.55f*soft*soft+0.42f*hot)+
            white[c]*hot*hot*hot*0.16f)+tone[c]*0.002f*edge;
        cover+=here*0.35f*(hot<1.0f?hot:1.0f);
    }
    return cover<0.6f?cover:0.6f;
}

/* One effect as a glowing or thick volume in the place of its bitmap. The
 * pixels that the original shows of the bitmap also bound the volume, so a
 * nearer wall, door or creature keeps hiding its part. Cover does that for a
 * creature with a 3D model, whose outline differs from its bitmap. */
static void draw_volume(uint8_t *canvas,int stride,int scale,const uint8_t *owners,
    int number,int kind,const Extent *e,
    float middle,int above,int below,float seconds,const Dm1ModernCage *cage,
    const Dm1ModernEffectCover *cover)
{
    static float shown[CELLS];
    static uint8_t encode[1025];
    static float texture[2][WIDTH*FINE+2][4];
    const int wide=e->right-e->left+1,high=e->bottom-e->top+1;
    const float size=(float)(wide<high?wide:high);
    /* On the party's own square the bitmap covers the view (F0115). */
    const int around=!cage && fills_view(e);
    const int bolt=kind==DM1_EFFECT_BOLT || kind==DM1_EFFECT_ARC;
    const int burst=!bolt && kind!=DM1_EFFECT_MAGIC &&
        kind!=DM1_EFFECT_SLIME && size>24.0f;
    const float radius=around?138.0f:kind==DM1_EFFECT_ARC?0.5f*wide/ARC_END:
        kind==DM1_EFFECT_BOLT?(1.55f*high>0.36f*wide?1.55f*high:0.36f*wide):
        kind==DM1_EFFECT_SMOKE || kind==DM1_EFFECT_POISON?0.66f*high:
        burst?0.72f*high:kind==DM1_EFFECT_MAGIC?1.3f*size:0.95f*size;
    /* A bitmap that the page cuts off keeps its middle. The bitmap of a burst
     * is about 1.3 times as wide as high. */
    float midX=(e->left+e->right)*0.5f;
    const float midY=around?50.0f:(e->top+e->bottom)*0.5f,half=0.66f*high;
    if(around)midX=middle;
    else if(burst && e->left==0 && e->right<WIDTH-1 && midX>e->right-half)midX=e->right-half;
    if(!around && burst && e->right==WIDTH-1 && e->left>0 && midX<e->left+half)midX=e->left+half;
    float most=0.0f,sigma=radius/(bolt?4.0f:7.0f);
    sigma=sigma<1.0f?1.0f:sigma>15.0f?15.0f:sigma;
    for(int i=0;i<CELLS;i++)shown[i]=around || owners[i]==number;
    if(!around && !cage)blur(shown,WIDTH,HEIGHT,sigma);
    for(int i=0;i<CELLS;i++)if(shown[i]>most)most=shown[i];
    if(most<=0.0f || radius<1.0f)return;
    if(!encode[1024])for(int i=0;i<=1024;i++)
        encode[i]=(uint8_t)(255.0f*powf(1.0f-expf(-i/256.0f*1.3f),1.0f/2.2f)+0.5f);
    Volume volume;
    float tint[3];
    /* Clouds are dark in e->tint. The lamp of the volume lights them. */
    for(int c=0;c<3;c++)tint[c]=e->tint[c]*(kind==DM1_EFFECT_SMOKE?1.9f:
                                           kind==DM1_EFFECT_POISON?1.25f:1.0f);
    volume_prepare(&volume,kind,burst,around,tint,seconds);
    /* Large flames are soft enough for fewer samples. */
    int fine=around && kind!=DM1_EFFECT_FIRE?1:radius>44.0f?2:radius>24.0f?3:FINE;
    if(bolt)fine=radius>44.0f?3:FINE;
    if(fine>scale)fine=scale;
    int left=(int)floorf(midX-radius),right=(int)ceilf(midX+radius)+1;
    int top=(int)floorf(midY-radius),bottom=(int)ceilf(midY+radius)+1;
    if(left<0 || around)left=0;
    if(right>WIDTH || around)right=WIDTH;
    if(top<=0 || around)top=-above;
    if(bottom>=HEIGHT || around)bottom=HEIGHT+below;
    float eye[2]={0.0f,0.0f},thin[2]={0.0f,0.0f},back=1.0f;
    if(cage){
        const float right0=cage->left+cage->width,bottom0=cage->top+cage->height;
        if(cage->width<4.0f || cage->height<4.0f)return;
        left=cage->left<=0.0f?0:cage->left<WIDTH?(int)cage->left:WIDTH;
        right=right0>=WIDTH?WIDTH:right0>0.0f?(int)ceilf(right0):0;
        top=cage->top<=0.0f?(cage->top<-above?-above:(int)floorf(cage->top)):(int)cage->top;
        bottom=bottom0>HEIGHT+below?HEIGHT+below:(int)ceilf(bottom0);
        if(right<=left || bottom<=top)return;
        fine=cage->width>90.0f?2:FINE;
        if(fine>scale)fine=scale;
        /* One square of the first face spans the focal length over its depth. */
        eye[0]=(middle-cage->left)/cage->width;
        eye[1]=(37.1f-cage->top)/cage->height;
        back=1.0f+0.8f*cage->width/290.0f;
        thin[0]=0.004f+0.45f/(cage->width*fine);
        thin[1]=0.006f+0.45f/(cage->height*fine);
    }
    const int columns=(right-left)*fine;
    int have=-1000000;
    for(int y=top*scale;y<bottom*scale;y++){
        const float v=(y+0.5f)*fine/scale-0.5f;
        const int row=(int)floorf(v);
        const float fy=v-row;
        for(int k=0;k<2;k++){
            if(have==row)break;
            if(have==row-1 && !k){memcpy(texture[0],texture[1],sizeof(texture[0]));continue;}
            const float sy=(row+k+0.5f)/fine-0.5f;
            for(int i=0;i<columns+2;i++){
                const float sx=left+(i-0.5f)/fine-0.5f;
                float *t=texture[k][i],light[3];
                t[0]=t[1]=t[2]=t[3]=0.0f;
                const float there=cage?sample(shown,sx,sy):
                    ramp(0.02f,bolt?0.12f:0.22f,sample(shown,sx,sy)/most);
                if(there<=0.0f)continue;
                t[3]=there*(cage?
                    cage_light((sx+0.5f-cage->left)/cage->width,(sy+0.5f-cage->top)/cage->height,
                        eye,back,thin,seconds,light):
                    volume_light(&volume,(sx-midX)/radius,(midY-sy)/radius,light));
                for(int c=0;c<3;c++){
                    /* The toe keeps the faint rim of a glow from showing. */
                    const float l=there*light[c]*light[c]/(light[c]+0.03f)*256.0f;
                    t[c]=encode[l>1024.0f?1024:(int)l]/255.0f;
                }
                /* A flame keeps its red in front of a wall that it lights up.
                 * Added light alone would turn both yellow. */
                if(kind==DM1_EFFECT_FIRE && t[3]<0.8f*t[0]*t[0])t[3]=0.8f*t[0]*t[0];
            }
        }
        have=row;
        static int32_t line[WIDTH*FINE+2][4];
        for(int i=0;i<columns+2;i++)for(int c=0;c<4;c++)
            line[i][c]=(int32_t)(256.0f*(texture[0][i][c]+(texture[1][i][c]-texture[0][i][c])*fy));
        uint8_t *out=canvas+(ptrdiff_t)y*stride+(size_t)left*scale*4u;
        const int32_t step=65536*fine/scale;
        int32_t u=step/2+32768;
        const float coverY=(y+0.5f)/scale;
        const int covered=cover && coverY*cover->scale>=cover->y &&
            coverY*cover->scale<cover->y+cover->height;
        for(int x=0;x<(right-left)*scale;x++,out+=4,u+=step){
            const int32_t *a=line[u>>16],fx=(u>>8)&255;
            if(!(a[0]|a[1]|a[2]|a[3]|a[4]|a[5]|a[6]|a[7]))continue;
            const int32_t open=covered?4-dm1_modern_effect_hidden(cover,number,
                left+(x+0.5f)/scale,coverY):4;
            if(!open)continue;
            const int32_t keep=65536-(a[3]*(256-fx)+a[7]*fx)/4*open;
            for(int c=0;c<3;c++){
                /* Light screens over what still shows of the scene. */
                const int32_t add=(a[c]*(256-fx)+a[c+4]*fx)/4*open;
                const int32_t behind=(out[c]*keep+32768)>>16;
                out[c]=(uint8_t)(behind+(((255-behind)*add+32768)>>16));
            }
        }
    }
}

void dm1_modern_effects_draw(uint8_t *canvas,int stride,int scale,
    const uint8_t *owners,const uint8_t *kinds,int count,
    const uint8_t (*colors)[3],float middle,int above,int below,float seconds,
    const Dm1ModernCage *cages,const Dm1ModernEffectCover *cover)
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
        /* A burst that an edge cuts off still has its whole size. */
        if(cages && kinds[n]!=DM1_EFFECT_CAGE && cages[n].width>=1.0f && cages[n].height>=1.0f){
            e->left=(int)floorf(cages[n].left+0.5f);e->top=(int)floorf(cages[n].top+0.5f);
            e->right=e->left+(int)(cages[n].width-0.5f);e->bottom=e->top+(int)(cages[n].height-0.5f);
            e->boxed=1;
        }
        float strongest=1.0f;
        if(kinds[n]==DM1_EFFECT_CAGE){
            /* The strands cover little of the face, so they light up less. */
            e->tint[0]=52.0f;e->tint[1]=62.0f;e->tint[2]=17.0f;
            add_light(owners,n,kinds[n],e,seconds,light);
            continue;
        }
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
    draw_light(canvas,stride,scale,above,below,light);
    for(int n=1;n<=count;n++)if(extents[n].pixels &&
        kinds[n]!=DM1_EFFECT_SPARKS && kinds[n]!=DM1_EFFECT_THING &&
        (kinds[n]!=DM1_EFFECT_CAGE || cages))
        draw_volume(canvas,stride,scale,owners,n,kinds[n],&extents[n],middle,
            above,below,seconds,kinds[n]==DM1_EFFECT_CAGE?&cages[n]:NULL,cover);
}
