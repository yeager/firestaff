#include "csb_v22_wall_ornament_clip.h"
#include "csb_v22_source_projection.h"
#include "csb_v1_fmtowns_graphics_dat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int near(double a,double b) { return fabs(a-b)<0.00015; }

static int local(void)
{
    CSB_V22_WideCell cell={1,0,0,0,0};
    CSB_V22_WallOrnamentWorld w={0};
    CSB_V22_WallClippedOrnament out,saved;
    const float xy[4][2]={{-1,1.5f},{1,1.5f},{1,-.5f},{-1,-.5f}};
    w.normal[2]=1;
    for (int i=0;i<4;++i) {
        w.position[i][0]=xy[i][0]; w.position[i][1]=xy[i][1];
        w.position[i][2]=-.5f; w.q[i]=1;
        w.uv[i][0]=(xy[i][0]+1)/2; w.uv[i][1]=(1.5f-xy[i][1])/2;
    }
    if (!csb_v22_wall_ornament_clip(&w,&cell,CSB_V22_WALL_ORNAMENT_FRONT,&out) ||
        out.count!=4) return 0;
    for (int i=0;i<out.count;++i) {
        const CSB_V22_WallClipVertex *v=&out.vertex[i];
        if (!near(fabs(v->position[0]),.5) ||
            !(near(v->position[1],0)||near(v->position[1],1)) ||
            !near(v->uv[0],(v->position[0]+1)/2) ||
            !near(v->uv[1],(1.5-v->position[1])/2)) return 0;
    }
    for (int i=0;i<4;++i) w.position[i][0]+=3;
    if (!csb_v22_wall_ornament_clip(&w,&cell,CSB_V22_WALL_ORNAMENT_FRONT,&out) ||
        out.count!=0) return 0;
    memset(&out,0x5a,sizeof(out)); saved=out;
    w.q[0]=0;
    if (csb_v22_wall_ornament_clip(&w,&cell,CSB_V22_WALL_ORNAMENT_FRONT,&out) ||
        memcmp(&out,&saved,sizeof(out))) return 0;
    w.q[0]=1; w.normal[2]=0;
    if (csb_v22_wall_ornament_clip(&w,&cell,CSB_V22_WALL_ORNAMENT_FRONT,&out) ||
        memcmp(&out,&saved,sizeof(out))) return 0;
    /* A rotated quad can intersect all four face edges, producing eight
     * vertices. The GPU caller must triangulate the polygon as a fan. */
    memset(&w,0,sizeof(w)); w.normal[2]=1;
    const float diamond[4][2]={{0,1.25f},{.75f,.5f},{0,-.25f},{-.75f,.5f}};
    for (int i=0;i<4;++i) {
        w.position[i][0]=diamond[i][0]; w.position[i][1]=diamond[i][1];
        w.position[i][2]=-.5f; w.q[i]=1;
        w.uv[i][0]=diamond[i][0]; w.uv[i][1]=diamond[i][1];
    }
    if (!csb_v22_wall_ornament_clip(&w,&cell,CSB_V22_WALL_ORNAMENT_FRONT,&out) ||
        out.count!=8) return 0;
    for (int i=0;i<out.count;++i)
        if (!near(out.vertex[i].uv[0],out.vertex[i].position[0]) ||
            !near(out.vertex[i].uv[1],out.vertex[i].position[1])) return 0;
    w.position[0][2]=0;
    if (csb_v22_wall_ornament_clip(&w,&cell,CSB_V22_WALL_ORNAMENT_FRONT,&out) ||
        out.count!=8) return 0;
    /* Side face with nonconstant perspective denominator. */
    memset(&w,0,sizeof(w)); w.normal[0]=1; cell.lateral=-1;
    for (int i=0;i<4;++i) {
        float z=xy[i][0];
        w.position[i][0]=-.5f; w.position[i][1]=xy[i][1]; w.position[i][2]=z;
        w.q[i]=z+2;
        w.uv[i][0]=(z+1)/2; w.uv[i][1]=(1.5f-xy[i][1])/2;
    }
    if (!csb_v22_wall_ornament_clip(&w,&cell,CSB_V22_WALL_ORNAMENT_RIGHT,&out) ||
        out.count!=4) return 0;
    for (int i=0;i<out.count;++i) {
        const CSB_V22_WallClipVertex *v=&out.vertex[i];
        /* q and uv*q are affine in position across the original face. */
        if (!near(v->q,v->position[2]+2) ||
            !near(v->uv[0]*v->q,(v->position[2]+1)*1.5) ||
            !near(v->uv[1]*v->q,(1.5-v->position[1])*.5*(v->position[2]+2)))
            return 0;
    }
    return 1;
}

static const int depth[15]={3,3,3,3,3,3,3,2,2,2,2,1,1,1,1};
static const int lane[15]={-2,2,-1,1,-1,0,1,-1,1,-1,0,1,-1,1,0};
static const CSB_V22_WallOrnamentFace faces[15]={
    1,2,1,2,0,0,0,1,2,0,0,0,1,2,0
};

static int compare(const uint8_t *layout,size_t size,int set,int slot,int width,
                   int height,int *cut,int *empty,int *whole)
{
    CSB_V22_WideCell cell={depth[slot],lane[slot],0,0,0};
    CSB_V22_WallOrnamentWorld w;
    CSB_V22_WallClippedOrnament out;
    float p[16];
    if (!csb_v22_wall_ornament_world_build(layout,size,set,&cell,faces[slot],
            width,height,0,&w) || !csb_v22_source_projection(224,136,p) ||
        !csb_v22_wall_ornament_clip(&w,&cell,faces[slot],&out)) return 0;
    if (!out.count) { ++*empty; return 1; }
    if (out.count<3 || out.count>8) return 0;
    if (out.count==4) {
        int matches=0;
        for (int i=0;i<4;++i) for (int j=0;j<4;++j)
            if (near(out.vertex[i].position[0],w.position[j][0]) &&
                near(out.vertex[i].position[1],w.position[j][1]) &&
                near(out.vertex[i].position[2],w.position[j][2])) { ++matches; break; }
        if (matches==4) ++*whole; else ++*cut;
    } else ++*cut;
    /* Original projection has screen-linear UV. Check each resulting
     * vertex against the original uncut projected rectangle. */
    double ow[4],ox[4],oy[4];
    for (int j=0;j<4;++j) {
        const float *v=w.position[j];
        ow[j]=p[11]*v[2]+p[15];
        ox[j]=(p[0]*v[0]+p[12])/ow[j];
        oy[j]=(p[5]*v[1]+p[9]*v[2]+p[13])/ow[j];
    }
    for (int i=0;i<out.count;++i) {
        const CSB_V22_WallClipVertex *v=&out.vertex[i];
        double x=v->position[0], y=v->position[1], z=v->position[2];
        double qw=p[11]*z+p[15], px=(p[0]*x+p[12])/qw;
        double py=(p[5]*y+p[9]*z+p[13])/qw;
        double u=(px-ox[0])/(ox[1]-ox[0]), t=(py-oy[0])/(oy[3]-oy[0]);
        if (y<-.00001 || y>1.00001 ||
            x<cell.lateral-.50001 || x>cell.lateral+.50001 ||
            z< -cell.depth-.50001 || z> -cell.depth+.50001 ||
            !near(qw,v->q) || !near(v->uv[0],w.uv[0][0]+u*(w.uv[1][0]-w.uv[0][0])) ||
            !near(v->uv[1],t*w.uv[3][1])) return 0;
    }
    return 1;
}

static int original(const char *path)
{
    static uint8_t layout[65536],pixels[65536];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    uint8_t *graphics;
    FILE *f=fopen(path,"rb");
    long n;
    int cut=0,empty=0,whole=0,checks=0,result=1;
    if (!f) return 77;
    if (fseek(f,0,SEEK_END) || (n=ftell(f))<=0 || n>1048576 ||
        fseek(f,0,SEEK_SET) || !(graphics=malloc((size_t)n))) { fclose(f); return 1; }
    if (fread(graphics,1,(size_t)n,f)!=(size_t)n) { fclose(f); free(graphics); return 1; }
    fclose(f);
    if (!csb_v1_fmtowns_graphics_copy_raw_item(graphics,(size_t)n,696,
            layout,sizeof(layout),&receipt) || !receipt.valid) goto done;
    size_t size=receipt.stream_byte_count;
    for (int set=0;set<=8;++set) for (int slot=0;slot<15;++slot)
        for (int global=0;global<60;++global) {
            int graphic=259+2*global+(faces[slot]==CSB_V22_WALL_ORNAMENT_FRONT);
            if (!csb_v1_fmtowns_graphics_decode_item(graphics,(size_t)n,
                    (uint16_t)graphic,pixels,sizeof(pixels),&receipt) ||
                !receipt.width || !receipt.height ||
                !compare(layout,size,set,slot,receipt.width,receipt.height,&cut,&empty,&whole)) {
                fprintf(stderr,"Clip failed set=%d slot=%d graphic=%d\n",set,slot,graphic);
                goto done;
            }
            ++checks;
        }
    printf("F31 wall clipping: %d checks, %d clipped, %d empty, %d whole\n",
           checks,cut,empty,whole);
    if (cut && empty && whole) result=0;
done:
    free(graphics); return result;
}

int main(int argc,char **argv)
{
    if (!local()) { fputs("Synthetic wall clipping failed\n",stderr); return 1; }
    if (argc==2 && !strcmp(argv[1],"--local")) return 0;
    if (argc!=2) return 1;
    return original(argv[1]);
}
