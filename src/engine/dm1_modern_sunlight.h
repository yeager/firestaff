#ifndef DM1_MODERN_SUNLIGHT_H
#define DM1_MODERN_SUNLIGHT_H

#include "dm1_modern_scene.h"
#include <math.h>

/* A valid opening makes the directional source conditional even
 * with no participating medium. A closed canopy then admits zero. */
static inline int dm1_modern_sun_authored(const Dm1ModernScene *s)
{
    const Dm1ModernSkyAperture *a=&s->skyAperture;
    return !s->sourceSurfaceOwner && a->maxX>a->minX && a->maxZ>a->minZ &&
        a->minX>=0.0f && a->minZ>=0.0f && a->maxX<=DM1_MODERN_GRID_SIZE &&
        a->maxZ<=DM1_MODERN_GRID_SIZE;
}

/* Sunlight travels down from y=0.5. The limit of four horizontal
 * cells per unit rise keeps the light-to-sample walk inside eight cells. */
static inline int dm1_modern_sun_direction(const Dm1ModernScene *s,float slope[2])
{
    if(!(s->lightIntensity>0.0f && s->lightDirection[1]>0.0001f))return 0;
    slope[0]=s->lightDirection[0]/s->lightDirection[1];
    slope[1]=s->lightDirection[2]/s->lightDirection[1];
    return fabsf(slope[0])+fabsf(slope[1])<=4.0f;
}

static inline int dm1_modern_sun_clip(float start,float delta,float lo,float hi,
                                      float *first,float *last)
{
    if(fabsf(delta)<0.000001f)return start>=lo && start<hi;
    float a=(lo-start)/delta,b=(hi-start)/delta;
    *first=fmaxf(*first,fminf(a,b));
    *last=fminf(*last,fmaxf(a,b));
    return *last>*first;
}

/* Only a bare, vertically sliding PC34 D1 G248 panel has a verified
 * cutout here. The preview texture carries F0111's transparent index
 * 10 in alpha (ReDMCSB DUNVIEW.C:4218–4339). All other solids block. */
static inline const uint8_t *dm1_modern_sun_grate(const Dm1ModernScene *s,int x,int z)
{
    const Dm1ModernSourceDoor *door=&s->sourceDoor[z][x];
    unsigned id=door->panelPreviewMaterialId,state=door->panelPreviewDoorState;
    if(s->sourceClass[z][x]!=4 || !door->present || !door->thingPresent ||
       !door->vertical || door->ornamentOrdinal || door->frontGraphic[0]!=248 ||
       (door->rawSquare>>5)!=4 || door->mapDoorSet!=0 ||
       state<1 || state>4 || (door->rawSquare&7)!=state ||
       door->panelPreviewDepthIndex!=0 || !id || id>=DM1_MODERN_MATERIAL_CAPACITY)return NULL;
    const Dm1ModernTexture *art=&s->materials[id].albedo;
    return art->width==96 && art->height==88 && art->strideBytes==384?art->rgba8:NULL;
}

/* DUNVIEW.C F0111:4317-4335 selects C696 D1 vertical children.
 * F0635 starts each lifted slice one row above the closed rectangle.
 * Its source offsets 65,43,21 thus become 66,44,22 at closed row 0. */
static inline int dm1_modern_sun_grate_lift(const Dm1ModernSourceDoor *door)
{
    return (4-door->panelPreviewDoorState)*22;
}

/* D1 closed parent in door_preview_slices. C696 clips the bottom two
 * rows (F0635). Outside the measured rectangle keep the frame opaque.
 * DUNGEON.C F0172:2698–2703 sets the axis. Anchor U to west and south views so
 * reversing the light ray does not change which bar it hits. */
static inline int dm1_modern_sun_grate_hole(const Dm1ModernScene *s,int cx,int cz,
                                           float x,float z,float sx,float sz,float rise)
{
    const uint8_t *art=dm1_modern_sun_grate(s,cx,cz);
    if(!art)return 0;
    int ns=s->sourceDoor[cz][cx].rawSquare&8;
    float span=ns?sz:sx;
    if(fabsf(span)<0.000001f)return 0;
    float t=(ns?cz+0.5f-z:cx+0.5f-x)/span;
    if(t<0.0f || t>1.0f)return 0;
    float across=ns?cx+1.0f-(x+t*sx):cz+1.0f-(z+t*sz);
    float u=(across-0.2375f)/0.525f,v=(0.2845f-(0.5f-rise*(1.0f-t)))/0.4705f;
    if(!(u>=0 && u<1 && v>=0 && v<1))return 0;
    int row=(int)(v*86)+dm1_modern_sun_grate_lift(&s->sourceDoor[cz][cx]);
    return row>=88 || art[4*(row*96+(int)(u*96))+3]<128;
}

/* Traverse the segment from the receiver to its projection on the aperture. */
static inline int dm1_modern_sun_visible(const Dm1ModernScene *s,float x,float z,
                                         float sx,float sz,float rise)
{
    int cx=(int)floorf(x),cz=(int)floorf(z);
    int ix=sx>=0.0f?1:-1,iz=sz>=0.0f?1:-1;
    float dx=fabsf(sx)>0.000001f?1.0f/fabsf(sx):1.0e8f;
    float dz=fabsf(sz)>0.000001f?1.0f/fabsf(sz):1.0e8f;
    float tx=dx*(ix>0?cx+1.0f-x:x-cx),tz=dz*(iz>0?cz+1.0f-z:z-cz);
    for(int i=0;i<8;i++){
        if((unsigned)cx>=DM1_MODERN_GRID_SIZE || (unsigned)cz>=DM1_MODERN_GRID_SIZE ||
           (s->solid[cz][cx] && !dm1_modern_sun_grate_hole(s,cx,cz,x,z,sx,sz,rise)))return 0;
        if(tx>=1.0f && tz>=1.0f)return 1;
        if(tx<tz){cx+=ix;tx+=dx;}else{cz+=iz;tz+=dz;}
    }
    return 0;
}

/* Project the receiver to the same canopy as the volume samples.
 * Start just inside the light-facing cell to avoid a wall shadowing
 * itself at its positive-X or positive-Z grid boundary. */
static inline float dm1_modern_sun_surface(const Dm1ModernScene *s,const float position[3])
{
    if(!dm1_modern_sun_authored(s))return 1.0f;
    const Dm1ModernSkyAperture *a=&s->skyAperture;
    float slope[2],rise=0.5f-position[1];
    if(!dm1_modern_sun_direction(s,slope) || rise<0.00001f || rise>1.00001f)return 0.0f;
    float dx=slope[0]*rise,dz=slope[1]*rise;
    float x=position[0]+dx,z=position[2]+dz;
    if(!(x>=a->minX && x<a->maxX && z>=a->minZ && z<a->maxZ))return 0.0f;
    int u=(int)(8.0f*(x-a->minX)/(a->maxX-a->minX));
    int v=(int)(8.0f*(z-a->minZ)/(a->maxZ-a->minZ));
    if((unsigned)u>=8 || (unsigned)v>=8 || !a->transmission[v][u])return 0.0f;
    float bx=dx==0.0f?0.0f:copysignf(fminf(0.0001f,fabsf(dx)),dx);
    float bz=dz==0.0f?0.0f:copysignf(fminf(0.0001f,fabsf(dz)),dz);
    return dm1_modern_sun_visible(s,position[0]+bx,position[2]+bz,dx-bx,dz-bz,rise)?
        a->transmission[v][u]/255.0f:0.0f;
}

/* Integrate only the part of the visible segment inside the projected
 * shaft. Even an aperture narrower than one ordinary march step gets
 * all eight samples. The artist supplies the transmittance field. */
static inline float dm1_modern_sun_scatter(const Dm1ModernScene *s,
                                            const float eye[3],const float ray[3])
{
    const Dm1ModernSkyAperture *a=&s->skyAperture;
    float slope[2];
    if(!dm1_modern_sun_authored(s) || !dm1_modern_sun_direction(s,slope))return 0.0f;
    float ox=eye[0]+0.5f*slope[0],oz=eye[2]+0.5f*slope[1];
    float dx=ray[0]-ray[1]*slope[0],dz=ray[2]-ray[1]*slope[1];
    float first=0.0f,last=fabsf(ray[1])>0.5f?0.5f/fabsf(ray[1]):1.0f;
    if(!dm1_modern_sun_clip(ox,dx,a->minX,a->maxX,&first,&last) ||
       !dm1_modern_sun_clip(oz,dz,a->minZ,a->maxZ,&first,&last))return 0.0f;
    float step=(last-first)/8.0f,light=0.0f;
    for(int i=0;i<8;i++){
        float t=first+(i+0.5f)*step,rise=0.5f-t*ray[1];
        int u=(int)(8.0f*(ox+t*dx-a->minX)/(a->maxX-a->minX));
        int v=(int)(8.0f*(oz+t*dz-a->minZ)/(a->maxZ-a->minZ));
        if((unsigned)u>=8 || (unsigned)v>=8 || !a->transmission[v][u])continue;
        if(dm1_modern_sun_visible(s,eye[0]+t*ray[0],eye[2]+t*ray[2],
                                  slope[0]*rise,slope[1]*rise,rise))
            light+=a->transmission[v][u]/255.0f;
    }
    return light*step*fminf(1.0f,s->lightIntensity/12.5663706f);
}

#endif
