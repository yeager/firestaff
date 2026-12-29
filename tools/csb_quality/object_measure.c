/* Measure expanded Modern viewport object packets before placement.
 * See docs/CSB_MODERN_OBJECT_SCORECARD.md for limits and scoring. */
#include "csb_v22_shared_chest.h"
#include "csb_v22_shared_gem.h"
#include "csb_v22_shared_food.h"
#include "csb_v22_shared_potion.h"
#include "csb_v22_shared_scroll.h"
#include "csb_v22_coin.h"
#include "csb_v22_key.h"
#include "csb_v22_sword.h"
#include "csb_v22_waterskin.h"
#include "csb_v22_amulet.h"
#include "csb_v22_wooden_shield.h"
#include "csb_v22_iron_helmet.h"
#include "csb_v22_closed_helmet.h"
#include "csb_v22_jeweled_crown.h"
#include "csb_v22_golden_halter.h"
#include "csb_v22_boulder.h"
#include "csb_v22_compass.h"
#include "csb_v22_firestaff.h"
#include "csb_v22_torch.h"
#include "csb_v22_leather_sandals.h"
#include "csb_v22_upright_boots.h"
#include "csb_v22_boots.h"
#include "csb_v22_mail_aketon.h"
#include "csb_v22_plate_cuirass.h"
#include "csb_v22_plate_gauntlets.h"
#include "csb_v22_plate_greaves.h"
#include "csb_v22_leather_jerkin.h"
#include "csb_v22_woven_robe.h"
#include "csb_v22_actor_packet.h"
#include "csb_v22_corbum.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

typedef int (*Builder)(float *, size_t, int *);
typedef int (*Variant)(int, float *, size_t, int *);
typedef struct Object {
    const char *name;
    Builder build;
    Variant variant;
    int first, last;
} Object;

#define ITEM(name) {#name, csb_v22_##name##_build, NULL, 0, 0}
#define RANGE(name, lo, hi) {#name, NULL, csb_v22_##name##_build, lo, hi}
static const Object objects[] = {
    ITEM(amulet),
    ITEM(arrow),
    ITEM(ashes),
    ITEM(axe),
    ITEM(blue_box),
    ITEM(bones),
    ITEM(boots),
    ITEM(boulder),
    ITEM(bow),
    ITEM(choker),
    ITEM(closed_helmet),
    ITEM(compass),
    ITEM(complete_staff),
    ITEM(corbum),
    ITEM(crossbow),
    ITEM(dagger),
    ITEM(dart),
    ITEM(dawn_mirror),
    ITEM(distant_arrow),
    ITEM(distant_ashes),
    ITEM(distant_axe),
    ITEM(distant_bones),
    ITEM(distant_bow),
    RANGE(distant_chest, 0, 1),
    ITEM(distant_choker),
    ITEM(distant_corbum),
    ITEM(distant_crossbow),
    ITEM(distant_dagger),
    ITEM(distant_dart),
    ITEM(distant_dawn_mirror),
    ITEM(distant_dragon_spit),
    ITEM(distant_flamitt),
    RANGE(distant_food, 29, 36),
    ITEM(distant_horn),
    ITEM(distant_lock_picks),
    ITEM(distant_moonstone),
    ITEM(distant_pendant),
    ITEM(distant_rock),
    ITEM(distant_rope),
    ITEM(distant_round_potion),
    ITEM(distant_sceptre),
    ITEM(distant_serpent_staff),
    ITEM(distant_slayer),
    ITEM(distant_staff),
    ITEM(distant_stick),
    ITEM(distant_stone_club),
    ITEM(distant_sword),
    ITEM(distant_throwing_star),
    ITEM(distant_vorpal_blade),
    ITEM(distant_waterskin),
    ITEM(distant_wood_club),
    ITEM(dragon_spit),
    RANGE(f31_coin, 6, 8),
    ITEM(f31_flask),
    ITEM(f31_waterskin),
    ITEM(firestaff),
    ITEM(flamitt),
    ITEM(golden_halter),
    ITEM(green_box),
    ITEM(horn),
    ITEM(iron_helmet),
    ITEM(jeweled_crown),
    ITEM(key),
    ITEM(leather_jerkin),
    ITEM(leather_sandals),
    ITEM(lock_picks),
    ITEM(mace),
    ITEM(magnifier),
    ITEM(mail_aketon),
    ITEM(moonstone),
    ITEM(morningstar),
    ITEM(pendant),
    ITEM(plate_cuirass),
    ITEM(plate_gauntlets),
    ITEM(plate_greaves),
    ITEM(rabbit_foot),
    ITEM(ring),
    ITEM(rock),
    ITEM(rope),
    ITEM(round_shield),
    ITEM(sceptre),
    ITEM(serpent_staff),
    RANGE(shared_chest, 0, 1),
    RANGE(shared_food, 29, 36),
    RANGE(shared_gem, 26, 28),
    ITEM(shared_round_potion),
    ITEM(shared_scroll),
    ITEM(slayer),
    ITEM(staff),
    ITEM(stick),
    ITEM(stone_club),
    ITEM(sword),
    ITEM(throwing_star),
    ITEM(torch),
    ITEM(torch_lit),
    ITEM(upright_boots),
    ITEM(vorpal_blade),
    ITEM(wand),
    ITEM(wood_club),
    ITEM(wooden_shield),
    ITEM(woven_robe),
};

enum { MAX_VERTICES = CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES };
static float vertices[MAX_VERTICES * 8];

/* Ignore UV and shading seams. A closed oriented edge has exactly
 * two uses, traversed in opposite directions. */
typedef struct Edge {
    const float *lo, *hi;
    int sign;
} Edge;
static Edge edges[MAX_VERTICES];

static int compare_point(const float *a, const float *b)
{
    for (int i=0; i<3; ++i) {
        long x=lroundf(a[i]*1000000), y=lroundf(b[i]*1000000);
        if (x != y) return x < y ? -1 : 1;
    }
    return 0;
}

static int compare_edge(const void *p, const void *q)
{
    const Edge *a=p, *b=q;
    int order=compare_point(a->lo,b->lo);
    return order ? order : compare_point(a->hi,b->hi);
}

static float dot(const float *a, const float *b)
{
    return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
}

static int measure(const Object *object, int variant)
{
    int n=0, solid=0, uv=0, unit=0, aligned=0, paired=0;
    int extended=object->variant==csb_v22_shared_food_build ||
                 object->variant==csb_v22_shared_chest_build;
    size_t capacity=(extended ? MAX_VERTICES : CSB_V22_ACTOR_PACKET_MAX_VERTICES)*8u;
    int ok=object->build ? object->build(vertices,capacity,&n) :
        object->variant(variant,vertices,capacity,&n);
    if (!ok || n<=0 || n>(int)(capacity/8) || n%3) return 0;
    float low[3]={0}, high[3]={0};
    for (int i=0; i<n; ++i) {
        const float *p=vertices+8*i;
        for (int j=0; j<8; ++j) if (!isfinite(p[j])) return 0;
        for (int j=0; j<3; ++j) {
            if (fabsf(p[j])>1000) return 0;
            if (!i || p[j]<low[j]) low[j]=p[j];
            if (!i || p[j]>high[j]) high[j]=p[j];
        }
        uv += p[3]>=-1e-5f && p[3]<=1.00001f && p[4]>=-1e-5f && p[4]<=1.00001f;
        float len=sqrtf(dot(p+5,p+5));
        unit += len>=0.85f && len<=1.15f;
        const float *q=p+(i%3==2 ? -16 : 8);
        int order=compare_point(p,q);
        edges[i]=(Edge){order<0?p:q, order<0?q:p, order};
    }
    int volume=1;
    for (int i=0; i<3; ++i) volume &= high[i]-low[i]>0.0001f;
    for (int i=0; i<n; i+=3) {
        const float *p=vertices+8*i;
        float a[3], b[3], normal[3];
        for (int j=0; j<3; ++j) {
            a[j]=p[j+8]-p[j];
            b[j]=p[j+16]-p[j];
            normal[j]=(p[j+5]+p[j+13]+p[j+21])/3;
        }
        float cross[]={a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};
        float area=sqrtf(dot(cross,cross));
        if (volume && area>1e-10f) {
            ++solid;
            aligned += dot(cross,normal)>0.1f*area;
        }
    }
    qsort(edges,n,sizeof(*edges),compare_edge);
    for (int i=0,j; i<n; i=j) {
        for (j=i+1; j<n && !compare_edge(edges+i,edges+j); ++j) {}
        if (j==i+2 && edges[i].sign*edges[i+1].sign==-1) paired+=2;
    }
    printf("%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n",object->name,
           object->variant ? variant : -1,n/3,solid,uv,unit,aligned,paired);
    return 1;
}

int main(void)
{
    puts("builder\tvariant\ttriangles\tsolid\tuv\tunit\taligned\tpaired");
    for (size_t i=0; i<sizeof(objects)/sizeof(objects[0]); ++i)
        for (int v=objects[i].first; v<=objects[i].last; ++v)
            if (!measure(objects+i,v)) {
                fprintf(stderr,"Invalid object packet: %s (%d)\n",objects[i].name,v);
                return 1;
            }
    return fflush(stdout)!=0;
}
