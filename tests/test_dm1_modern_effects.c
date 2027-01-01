/* Spells and explosions become fire, light and smoke over the scene. */
#include "dm1_modern_effects.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { WIDTH=224, HEIGHT=136, TOP=12 };
static uint8_t canvas[WIDTH*TOP*HEIGHT*TOP*4],owners[WIDTH*HEIGHT],colors[WIDTH*HEIGHT][3];

/* The front of the square ahead. */
static const Dm1ModernCage cages[2]={{0.0f,0.0f,0.0f,0.0f},{32.0f,9.0f,160.0f,111.0f}};

static double draw(int scale,int kind,float seconds)
{
    uint8_t kinds[2]={0,(uint8_t)kind};
    struct timespec a,b;
    memset(canvas,40,sizeof(canvas));
    timespec_get(&a,TIME_UTC);
    dm1_modern_effects_draw(canvas,WIDTH*scale*4,scale,owners,kinds,1,
                            (const uint8_t (*)[3])colors,112.0f,0,0,seconds,cages,NULL);
    timespec_get(&b,TIME_UTC);
    return (double)(b.tv_sec-a.tv_sec)*1e3+(double)(b.tv_nsec-a.tv_nsec)*1e-6;
}

static const uint8_t *at(int scale,int x,int y)
{
    return canvas+((size_t)(y*scale+scale/2)*WIDTH*scale+x*scale+scale/2)*4;
}

static void disc(int cx,int cy,int radius)
{
    memset(owners,0,sizeof(owners));
    for(int y=0;y<HEIGHT;y++)for(int x=0;x<WIDTH;x++){
        if((x-cx)*(x-cx)+(y-cy)*(y-cy)<=radius*radius)owners[y*WIDTH+x]=1;
        colors[y*WIDTH+x][0]=20;colors[y*WIDTH+x][1]=170;colors[y*WIDTH+x][2]=180;
    }
}

int main(int argc,char **argv)
{
    static uint8_t first[WIDTH*4*HEIGHT*4*4];
    int bad=0;
    /* A fireball is bright, and red light reaches the stone near it. */
    disc(100,60,9);
    draw(4,DM1_EFFECT_FIRE,1.0f);
    const uint8_t *core=at(4,100,60),*near=at(4,118,60),*far=at(4,220,130);
    if(core[0]<200 || near[0]<60 || near[0]<=near[2] || far[0]>48){
        fprintf(stderr,"fire: %d near %d,%d far %d\n",core[0],near[0],near[2],far[0]);bad=1;
    }
    memcpy(first,canvas,sizeof(first));
    draw(4,DM1_EFFECT_FIRE,1.0f);
    if(memcmp(first,canvas,sizeof(first))){fputs("not repeatable\n",stderr);bad=1;}
    draw(4,DM1_EFFECT_FIRE,1.2f);
    if(!memcmp(first,canvas,sizeof(first))){fputs("the flame stands still\n",stderr);bad=1;}
    /* Magic keeps the color of its bitmap. Poison gives no light. */
    draw(4,DM1_EFFECT_MAGIC,1.0f);
    near=at(4,113,60);
    if(near[2]<=near[0] || near[2]<=42){fputs("magic light\n",stderr);bad=1;}
    draw(4,DM1_EFFECT_POISON,1.0f);
    near=at(4,130,60);
    if(at(4,100,60)[1]<=at(4,100,60)[2] || near[0]!=40){fputs("poison\n",stderr);bad=1;}
    /* The caller draws sparks, so only their light appears. */
    draw(4,DM1_EFFECT_SPARKS,1.0f);
    if(at(4,100,60)[2]<=at(4,100,60)[0]){fputs("sparks\n",stderr);bad=1;}
    /* An effect at the corner stays inside the canvas at every scale. */
    disc(0,0,30);
    for(int scale=1;scale<=TOP;scale++)draw(scale,DM1_EFFECT_FIRE,2.0f);
    /* A model hides the effects behind it at its own outline, not those that
     * the game drew after it. */
    {
        static uint8_t order[40*40*4];
        const uint8_t kinds[3]={0,DM1_EFFECT_SMOKE,DM1_EFFECT_MAGIC};
        const Dm1ModernEffectCover cover={order,2,160,80,80,80};
        int inside[2]={0},outside=0;
        memset(owners,0,sizeof(owners));
        for(int y=30;y<90;y++)for(int x=70;x<150;x++)owners[y*WIDTH+x]=1;
        memset(order,1,sizeof(order));
        for(int pass=0;pass<2;pass++){
            if(pass)for(int i=0;i<WIDTH*HEIGHT;i++)owners[i]*=2;
            memset(canvas,40,sizeof(canvas));
            dm1_modern_effects_draw(canvas,WIDTH*4*4,4,owners,kinds,2,
                                    (const uint8_t (*)[3])colors,112.0f,0,0,1.0f,NULL,&cover);
            for(int y=45;y<75;y++)for(int x=85;x<115;x++)inside[pass]+=at(4,x,y)[1]!=40;
            if(!pass)for(int y=45;y<75;y++)for(int x=122;x<135;x++)outside+=at(4,x,y)[1]!=40;
        }
        if(inside[0] || !inside[1] || !outside){
            fprintf(stderr,"cover: %d %d %d\n",inside[0],inside[1],outside);bad=1;
        }
    }
    /* An explosion around the eye also fills the rows above and below a page
     * beside the view, and only those that the caller names. */
    {
        const uint8_t kinds[2]={0,DM1_EFFECT_FIRE};
        int changed[4]={0};
        memset(owners,1,sizeof(owners));
        memset(canvas,40,sizeof(canvas));
        dm1_modern_effects_draw(canvas+20*WIDTH*4,WIDTH*4,1,owners,kinds,1,
                                (const uint8_t (*)[3])colors,-150.0f,16,12,1.0f,NULL,NULL);
        for(int y=0;y<HEIGHT+40;y++)for(int i=0;i<WIDTH*4;i++)
            changed[y<4?0:y<20?1:y<HEIGHT+20?2:y<HEIGHT+32?1:3]+=canvas[y*WIDTH*4+i]!=40;
        if(changed[0] || !changed[1] || !changed[2] || changed[3]){
            fprintf(stderr,"rows: %d %d %d %d\n",changed[0],changed[1],changed[2],changed[3]);bad=1;
        }
    }
    /* A cage shows strands and gaps, and only where its square is open. */
    {
        int lit=0,open=0,outside=0;
        for(int i=0;i<WIDTH*HEIGHT;i++){
            const int x=i%WIDTH,y=i/WIDTH;
            owners[i]=x>=32 && x<112 && y>=9 && y<120;
            colors[i][0]=colors[i][1]=colors[i][2]=0;
        }
        draw(4,DM1_EFFECT_CAGE,1.0f);
        for(int i=0;i<WIDTH*HEIGHT;i++){
            const uint8_t *p=at(4,i%WIDTH,i/WIDTH);
            if(owners[i]){lit+=p[1]>150 && p[1]>p[2];open+=p[1]<90;}
            else if(i%WIDTH>150)outside+=p[1]>90;
        }
        if(lit<400 || open<800 || outside){
            fprintf(stderr,"cage: %d lit, %d open, %d outside\n",lit,open,outside);bad=1;
        }
    }
    /* A burst that the edge of the page cuts through its middle looks like
     * that half of the whole burst, so the view and the side band fit. */
    {
        static uint8_t whole[WIDTH*4*HEIGHT*4*4];
        const Dm1ModernCage boxes[2][2]={{{0},{70.0f,38.0f,60.0f,45.0f}},{{0},{-30.0f,38.0f,60.0f,45.0f}}};
        const uint8_t kinds[2]={0,DM1_EFFECT_FIRE};
        double apart=0;
        int lit=0,count=0;
        for(int cut=0;cut<2;cut++){
            memset(owners,0,sizeof(owners));
            for(int y=38;y<83;y++)for(int x=0;x<60;x++){
                const int px=x+(cut?-30:70);
                if(px<0)continue;
                owners[y*WIDTH+px]=1;
                colors[y*WIDTH+px][0]=255;colors[y*WIDTH+px][1]=180;colors[y*WIDTH+px][2]=60;
            }
            memset(canvas,40,sizeof(canvas));
            dm1_modern_effects_draw(canvas,WIDTH*4*4,4,owners,kinds,1,
                (const uint8_t (*)[3])colors,112.0f,0,0,1.0f,boxes[cut],NULL);
            if(!cut)memcpy(whole,canvas,sizeof(whole));
        }
        for(int y=30*4;y<90*4;y++)for(int x=0;x<40*4;x++,count++){
            const uint8_t *a=whole+((size_t)y*WIDTH*4+x+100*4)*4,*b=canvas+((size_t)y*WIDTH*4+x)*4;
            apart+=abs(a[0]-b[0])+abs(a[1]-b[1])+abs(a[2]-b[2]);
            lit+=b[0]>200;
        }
        printf("cut burst: %.2f apart, %d of %d lit\n",apart/(3.0*count),lit,count);
        if(apart/(3.0*count)>3.0 || lit<count/10){fputs("a cut burst changes\n",stderr);bad=1;}
    }
    /* The lightning of an altar reaches both contacts at the ends of its box
     * and crosses every column between them, but goes no further. */
    {
        const Dm1ModernCage box[2]={{0.0f,0.0f,0.0f,0.0f},{84.0f,66.0f,56.0f,10.0f}};
        const uint8_t kinds[2]={0,DM1_EFFECT_ARC};
        int dark=0,past=0;
        memset(owners,0,sizeof(owners));
        for(int y=66;y<76;y++)for(int x=84;x<140;x++){
            uint8_t *c=colors[y*WIDTH+x];
            owners[y*WIDTH+x]=1;c[0]=c[1]=240;c[2]=20;
        }
        memset(canvas,40,sizeof(canvas));
        dm1_modern_effects_draw(canvas,WIDTH*4*4,4,owners,kinds,1,
            (const uint8_t (*)[3])colors,112.0f,0,0,1.0f,box,NULL);
        for(int x=84;x<140;x++){
            int most=0;
            for(int y=50*4;y<92*4;y++){
                const int green=canvas[((size_t)y*WIDTH*4+x*4)*4+1];
                if(green>most)most=green;
            }
            dark+=most<180;
        }
        for(int y=50*4;y<92*4;y++)for(int side=0;side<2;side++)
            past+=canvas[((size_t)y*WIDTH*4+(side?152:72)*4)*4+1]>120;
        if(dark || past || at(4,84,71)[0]<200 || at(4,139,71)[0]<200){
            fprintf(stderr,"altar lightning: %d dark columns, %d past the contacts\n",dark,past);bad=1;
        }
    }
    memset(owners,0,sizeof(owners));
    draw(4,DM1_EFFECT_FIRE,1.0f);
    for(size_t i=0;i<sizeof(first);i++)if(canvas[i]!=40){fputs("scene changed\n",stderr);return 1;}
    if(argc>1){
        for(int scale=4;scale<=TOP;scale+=4){
            double t[2];
            disc(100,60,9);t[0]=draw(scale,DM1_EFFECT_FIRE,1.0f);
            memset(owners,1,sizeof(owners));t[1]=draw(scale,DM1_EFFECT_FIRE,1.0f);
            printf("scale %d: fireball %.1f ms, whole view %.1f ms, cage %.1f ms\n",
                   scale,t[0],t[1],draw(scale,DM1_EFFECT_CAGE,1.0f));
        }
    }
    if(!bad)puts("effects: ok");
    return bad;
}
