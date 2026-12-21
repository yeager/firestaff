#include "nexus_v1_flat_grid_project.h"
#include "nexus_v1_flat_grid_geometry.h"
#include "nexus_v1_scene_texture_upload.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { NV = 484, NF = 121 };
typedef struct {
    Nexus_V1_DgnStructure3Vector vertices[NV], normals[NF], camera[NV];
    Nexus_V1_DgnStructure3Face faces[NF];
    uint16_t screen[NV][2];
    unsigned masks[NV];
    uint32_t flags[NF];
} Workspace;

static void bind(Workspace *w, Nexus_V1_SceneNodeProjectionBuffers *b)
{
    b->vertices=w->vertices; b->normals=w->normals; b->faces=w->faces;
    b->camera=w->camera; b->screen=w->screen; b->masks=w->masks; b->flags=w->flags;
    b->vertex_capacity=b->projected_vertex_capacity=NV;
    b->normal_capacity=b->face_capacity=b->projected_face_capacity=NF;
}

static uint16_t word(const uint8_t *p) { return (uint16_t)((p[0]<<8)|p[1]); }
static int32_t signed_long(const uint8_t *p)
{
    uint32_t n=((uint32_t)word(p)<<16)|word(p+2);
    return n <= INT32_MAX ? (int32_t)n : (int32_t)((int64_t)n-INT64_C(4294967296));
}
static int load(const char *path, uint8_t *p, size_t n)
{
    FILE *f=fopen(path,"rb"); int ok;
    if (!f) return 0;
    ok=fread(p,1,n,f)==n && fgetc(f)==EOF;
    fclose(f); return ok;
}

int main(int argc, char **argv)
{
    static uint8_t ram[1048576], dgn[147456];
    static Workspace a, b;
    Nexus_V1_SceneNodeProjectionBuffers buffers;
    Nexus_V1_FlatGridProjection receipt;
    Nexus_V1_GridTextureFlags texture_flags = {0};
    uint16_t base;
    const int32_t matrix[12]={65536,0,0,-0x280000, 0,65536,0,0, 0,0,65536,-0x300000};
    const int32_t direction[3]={0,0,0};
    size_t i;
    if ((argc!=3 && argc!=4) || !load(argv[1],ram,sizeof(ram)) || !load(argv[2],dgn,sizeof(dgn))) return 2;
    if (!nexus_v1_scene_grid_texture_flags(dgn,sizeof(dgn),&texture_flags) ||
        texture_flags.written_mask!=UINT32_MAX || texture_flags.descriptor_count!=82 ||
        texture_flags.allocated_count!=word(ram+0x49b08)) return 8;
    for (i=0;i<32;++i) if (texture_flags.flags[i]!=word(ram+0x64588+2*i)) return 8;
    base=word(ram+0x49b0a);
    {
        static uint8_t live_grid[32768];
        size_t start=(size_t)word(dgn+12)*2048u;
        size_t grid=start+(((uint32_t)word(dgn+start+0x14)<<16)|word(dgn+start+0x16));
        memcpy(live_grid,dgn+grid,sizeof(live_grid));
        memset(&a,0,sizeof(a)); memset(&b,0,sizeof(b));
        bind(&a,&buffers);
        if (!nexus_v1_grid_project(dgn,sizeof(dgn),27,26,11,11,base,texture_flags.flags,
                matrix,direction,-0x140000,-0x1999,-0x3e800,-0x3e800,256,256,
                &buffers,&receipt)) return 12;
        bind(&b,&buffers);
        if (!nexus_v1_grid_project_live(live_grid,sizeof(live_grid),dgn+start+8,0,
                27,26,11,11,base,texture_flags.flags,matrix,direction,
                -0x140000,-0x1999,-0x3e800,-0x3e800,256,256,&buffers,&receipt) ||
            memcmp(&a,&b,sizeof(a))) return 13;
        live_grid[(26u*64u+27u)*8u+3u]^=1u;
        if (!nexus_v1_grid_project_live(live_grid,sizeof(live_grid),dgn+start+8,0,
                27,26,11,11,base,texture_flags.flags,matrix,direction,
                -0x140000,-0x1999,-0x3e800,-0x3e800,256,256,&buffers,&receipt) ||
            a.vertices[0].y == b.vertices[0].y) return 14;
    }
    {
        Nexus_V1_GridTextureFlags before=texture_flags;
        uint8_t original[4];
        memcpy(original,dgn+0x18,4);
        dgn[0x18]=dgn[0x19]=dgn[0x1a]=0; dgn[0x1b]=20;
        if (nexus_v1_scene_grid_texture_flags(dgn,sizeof(dgn),&texture_flags) ||
            memcmp(&before,&texture_flags,sizeof(before))) return 8;
        memcpy(dgn+0x18,original,4);
    }
    for (i=0;i<NV;++i) {
        const uint8_t *p=ram+0x6ce38+12*i;
        b.vertices[i].x=signed_long(p); b.vertices[i].y=signed_long(p+4);
        b.vertices[i].z=signed_long(p+8);
    }
    for (i=0;i<NF;++i) {
        const uint8_t *f=ram+0x6ee48+12*i, *n=ram+0x700b4+12*i;
        unsigned j;
        for (j=0;j<4;++j) b.faces[i].vertex_indexes[j]=word(f+2*j);
        b.faces[i].flags=f[8]; b.faces[i].raw_byte_9=f[9];
        b.faces[i].fill_selector=word(f+10); b.faces[i].triangle=0;
        b.normals[i].x=signed_long(n); b.normals[i].y=signed_long(n+4);
        b.normals[i].z=signed_long(n+8);
    }
    bind(&a,&buffers);
    if (!nexus_v1_flat_grid_project(dgn,sizeof(dgn),27,26,11,11,base,texture_flags.flags,
            matrix,direction,-0x140000,-0x1999,-0x3e800,-0x3e800,256,256,
            &buffers,&receipt) || receipt.vertex_count!=NV || receipt.face_count!=NF)
        return 3;
    if (memcmp(a.vertices,b.vertices,sizeof(a.vertices)) ||
        memcmp(a.normals,b.normals,sizeof(a.normals)) ||
        memcmp(a.faces,b.faces,sizeof(a.faces))) return 4;
    if (!nexus_v1_scene_project_geometry(b.vertices,NV,b.faces,NF,b.normals,NF,
            matrix,direction,-0x140000,-0x1999,-0x3e800,-0x3e800,256,256,
            b.camera,b.screen,b.masks,NV,b.flags,NF)) return 5;
    if (memcmp(a.camera,b.camera,sizeof(a.camera)) || memcmp(a.screen,b.screen,sizeof(a.screen)) ||
        memcmp(a.masks,b.masks,sizeof(a.masks)) || memcmp(a.flags,b.flags,sizeof(a.flags)))
        return 6;
    {
        size_t start=(size_t)word(dgn+12)*2048u;
        uint32_t grid=((uint32_t)word(dgn+start+0x14)<<16)|word(dgn+start+0x16);
        size_t cell=start+grid+8u*(26u*64u+27u);
        uint8_t old=dgn[cell+3];
        dgn[cell+3]=1;
        receipt.vertex_count=123;
        if (nexus_v1_flat_grid_project(dgn,sizeof(dgn),27,26,11,11,base,texture_flags.flags,
                matrix,direction,-0x140000,-0x1999,-0x3e800,-0x3e800,256,256,
                &buffers,&receipt) || receipt.vertex_count!=123) return 7;
        dgn[cell+3]=old;
    }
    {
        const char *path = getenv("FIRESTAFF_NEXUS_CEILING_LEVEL");
        if (path) {
            static uint8_t level[272384];
            uint64_t hash = UINT64_C(1469598103934665603);
            size_t start, grid;
            if (!load(path,level,sizeof(level))) return 15;
            for (i=0;i<sizeof(level);++i) { hash ^= level[i]; hash *= UINT64_C(1099511628211); }
            if (hash != UINT64_C(0xb821ceec23676e93)) return 15;
            start=(size_t)word(level+12)*2048u;
            grid=start+(((uint32_t)word(level+start+0x14)<<16)|word(level+start+0x16));
            memset(&a,0,sizeof(a)); memset(&b,0,sizeof(b));
            bind(&a,&buffers);
            if (!nexus_v1_grid_ceiling_project(level,sizeof(level),27,26,11,11,base,
                    texture_flags.flags,matrix,direction,-0x140000,-0x1999,-0x3e800,-0x3e800,
                    256,256,&buffers,&receipt) || receipt.face_count!=NF) return 16;
            bind(&b,&buffers);
            if (!nexus_v1_grid_project_live(level+grid,32768,level+start+8,1,27,26,11,11,
                    base,texture_flags.flags,matrix,direction,-0x140000,-0x1999,-0x3e800,
                    -0x3e800,256,256,&buffers,&receipt) || receipt.face_count!=NF ||
                memcmp(&a,&b,sizeof(a))) return 17;
        }
    }
    if (argc == 4) {
        static uint8_t level[280576];
        const unsigned cells[2][2] = {{38,12},{17,11}};
        size_t start, grid;
        unsigned cell_index;
        if (!load(argv[3], level, sizeof(level))) return 9;
        start=(size_t)word(level+12)*2048u;
        grid=start+((uint32_t)word(level+start+0x14)<<16)+word(level+start+0x16);
        for (cell_index=0;cell_index<2;++cell_index) {
            Nexus_V1_GridVertex vertices[4];
            Nexus_V1_GridFace face;
            Nexus_V1_GridMaterial material;
            unsigned x=cells[cell_index][0], z=cells[cell_index][1], j;
            const uint8_t *cell=level+grid+8u*(z*64u+x);
            if (!nexus_v1_grid_geometry(level,sizeof(level),x,z,1,1,vertices,4,&face,1) ||
                !nexus_v1_grid_material(cell,8,base,texture_flags.flags,&material)) return 10;
            bind(&a,&buffers);
            if (!nexus_v1_grid_project(level,sizeof(level),x,z,1,1,base,texture_flags.flags,
                    matrix,direction,-0x140000,-0x1999,-0x3e800,-0x3e800,256,256,
                    &buffers,&receipt) || receipt.vertex_count!=4 || receipt.face_count!=1)
                return 11;
            for (j=0;j<4;++j) {
                b.vertices[j].x=vertices[j].x; b.vertices[j].y=vertices[j].y;
                b.vertices[j].z=vertices[j].z;
                b.faces[0].vertex_indexes[j]=face.vertex[j];
            }
            b.faces[0].flags=(uint8_t)(material.flags>>8);
            b.faces[0].raw_byte_9=(uint8_t)material.flags;
            b.faces[0].fill_selector=material.selector; b.faces[0].triangle=0;
            b.normals[0].x=face.normal[0]; b.normals[0].y=face.normal[1]; b.normals[0].z=face.normal[2];
            if (memcmp(a.vertices,b.vertices,4*sizeof(a.vertices[0])) ||
                memcmp(a.faces,b.faces,sizeof(a.faces[0])) ||
                memcmp(a.normals,b.normals,sizeof(a.normals[0])) ||
                !nexus_v1_scene_project_geometry(b.vertices,4,b.faces,1,b.normals,1,
                    matrix,direction,-0x140000,-0x1999,-0x3e800,-0x3e800,256,256,
                    b.camera,b.screen,b.masks,NV,b.flags,NF) ||
                memcmp(a.camera,b.camera,4*sizeof(a.camera[0])) ||
                memcmp(a.screen,b.screen,4*sizeof(a.screen[0])) ||
                memcmp(a.masks,b.masks,4*sizeof(a.masks[0])) || a.flags[0]!=b.flags[0])
                return 12;
        }
    }
    puts("PASS: generated grid geometry, materials and projections match captured inputs");
    return 0;
}
