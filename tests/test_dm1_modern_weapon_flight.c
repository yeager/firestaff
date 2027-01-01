/* The models of weapons in the air point along their course and keep the size
 * of the original's projectile graphics (G454-G481, DUNVIEW.C F0115). */
#include "dm1_modern_item_mesh.h"
#include "dm1_modern_scene.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int fail(const char *what,unsigned subtype,int direction)
{
    fprintf(stderr,"FAIL: %s (weapon %u, direction %d)\n",what,subtype,direction);
    return 1;
}

int main(void)
{
    /* first graphic of the kind, columns of the one seen from the side, and
     * the point or heavy end on the floor: x to the right, z towards us. */
    static const struct { unsigned subtype;int first,columns;float x,z;int leaning; } kinds[]={
        {27,454,54,1.0f,0.0f,0},{8,457,32,0.95f,-0.30f,0},{18,460,45,-1.0f,0.0f,1},
        {28,465,55,-1.0f,0.0f,0},{24,468,43,-0.97f,-0.22f,1},{23,471,42,1.0f,0.0f,1},
        {31,474,28,-1.0f,0.0f,0},{9,477,84,1.0f,0.0f,0}
    };
    for(unsigned k=0;k<sizeof(kinds)/sizeof(kinds[0]);k++){
        const unsigned subtype=kinds[k].subtype;
        const DM1ModernItemImport *floor=dm1_modern_floor_weapon_import(subtype);
        if(!floor)return fail("no floor model",subtype,0);
        unsigned tip=0,butt=0;
        for(unsigned i=0;i<floor->rest->vertexCount;i++){
            const DM1ModernCreatureVertex *v=floor->rest->vertices;
            const float t=v[i].x*kinds[k].x+v[i].z*kinds[k].z;
            if(t>v[tip].x*kinds[k].x+v[tip].z*kinds[k].z)tip=i;
            if(t<v[butt].x*kinds[k].x+v[butt].z*kinds[k].z)butt=i;
        }
        for(int direction=0;direction<4;direction++)for(int flips=0;flips<2;flips++){
            /* F0115: back graphic away, front graphic towards us, else the side one. */
            const int delta=direction&1?(kinds[k].leaning?0:2):direction==0?1:0;
            Dm1ModernPrimitive p;
            memset(&p,0,sizeof(p));
            p.width=2.0f;p.height=1.0f;
            if(!dm1_modern_fit_flight(&p,subtype,kinds[k].first+delta,20,direction,flips))
                return fail("no flight",subtype,direction);
            const DM1ModernItemImport *asset=dm1_modern_item_drawn_pose(&p);
            if(!asset||!dm1_modern_item_import_valid(asset))return fail("bad model",subtype,direction);
            if(dm1_modern_scan_graphic(asset)!=dm1_modern_weapon_graphic(subtype))
                return fail("lost its surface maps",subtype,direction);
            const DM1ModernCreatureVertex *v=asset->rest->vertices;
            const float right=v[tip].x-v[butt].x,nearer=v[tip].z-v[butt].z;
            const int left=(delta!=0)!=(flips!=0);
            if(left?right>=0:right<=0)return fail("points the wrong way",subtype,direction);
            if(direction==0&&nearer>=0)return fail("comes instead of leaving",subtype,direction);
            if(direction==2&&nearer<=0)return fail("leaves instead of coming",subtype,direction);
            if(direction&1){
                /* width 2 covers 20 columns, so a column is 0.1. */
                float low=INFINITY,high=-INFINITY;
                for(unsigned i=0;i<asset->rest->vertexCount;i++){
                    low=fminf(low,v[i].x);high=fmaxf(high,v[i].x);
                }
                float radius=0;
                for(unsigned i=0;i<asset->rest->vertexCount;i++)
                    radius=fmaxf(radius,hypotf(v[i].x,v[i].z));
                const float columns=(high-low)/(2.0f*radius)*p.width/0.1f;
                if(fabsf(columns-kinds[k].columns)>0.2f*kinds[k].columns){
                    fprintf(stderr,"%.1f columns instead of %d\n",columns,kinds[k].columns);
                    return fail("wrong size",subtype,direction);
                }
            }
        }
    }
    Dm1ModernPrimitive p;
    memset(&p,0,sizeof(p));p.width=1.0f;
    if(dm1_modern_fit_flight(&p,27,457,20,0,0)||dm1_modern_fit_flight(&p,27,453,20,0,0)||
       dm1_modern_fit_flight(&p,27,454,0,0,0)||dm1_modern_fit_flight(&p,27,454,20,4,0)||
       dm1_modern_fit_flight(&p,0xFFu,454,20,0,0)||p.sourceItemFlight||p.sourceItemMesh)
        return fail("a graphic of another kind was taken",27,0);
    puts("PASS dm1_modern_weapon_flight");
    return 0;
}
