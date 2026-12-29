/* Included after the Bob mesh and humanoid rig tables in
 * csb_v22_bob_creature.c. Input is the expanded actor packet layout
 * (position XYZ, UV, normal XYZ). No allocation or GPU state is involved.
 *
 * The Bob builder emits faces in source order, omits degenerate quads,
 * optionally mirrors the winding, and can fit C18 to a quarter square.
 * Validate the complete packet against that contract before changing it.
 * Unknown or modified packets stay untouched. */
typedef struct CSB_RigTransform {
    float r[3][3], t[3];
} CSB_RigTransform;

typedef struct CSB_RigView {
    float c, s, mirror, sx, sz, mx, mz;
} CSB_RigView;

static void csb_rig_view_point(const CSB_RigView *v, const CSB_BobVertex *p,
                               float out[3])
{
    float x = v->mirror * (v->c*p->x + v->s*p->z);
    float z = -v->s*p->x + v->c*p->z;
    out[0] = (x-v->mx)*v->sx;
    out[1] = p->y;
    out[2] = (z-v->mz)*v->sz;
}

/* This is the same first-triangle degeneracy check as the Bob builder.
 * The view transform is a signed permutation, so length is invariant. */
static int csb_rig_face_visible(const CSB_RigPose *rig, const CSB_BobFace *f)
{
    const CSB_BobVertex *a=&rig->bind[f->vertex[0]],
        *b=&rig->bind[f->vertex[1]], *c=&rig->bind[f->vertex[2]];
    float ux=b->x-a->x, uy=b->y-a->y, uz=b->z-a->z;
    float vx=c->x-a->x, vy=c->y-a->y, vz=c->z-a->z;
    float x=uy*vz-uz*vy, y=uz*vx-ux*vz, z=ux*vy-uy*vx;
    return sqrtf(x*x+y*y+z*z) >= 0.0000001f;
}

/* Build the optional quarter-square fit exactly as the scene helper does,
 * using only emitted face corners. */
static void csb_rig_view_fit(const CSB_RigPose *rig, CSB_RigView *v)
{
    float lo[2]={1e30f,1e30f}, hi[2]={-1e30f,-1e30f};
    for (size_t f=0; f<rig->face_count; ++f) {
        const CSB_BobFace *face=&rig->faces[f];
        if (!csb_rig_face_visible(rig,face)) continue;
        for (int k=0;k<4;++k) {
            float p[3];
            csb_rig_view_point(v,&rig->bind[face->vertex[k]],p);
            if (p[0]<lo[0]) lo[0]=p[0];
            if (p[0]>hi[0]) hi[0]=p[0];
            if (p[2]<lo[1]) lo[1]=p[2];
            if (p[2]>hi[1]) hi[1]=p[2];
        }
    }
    v->mx=(lo[0]+hi[0])*0.5f; v->mz=(lo[1]+hi[1])*0.5f;
    v->sx=fminf(1.0f,0.48f/(hi[0]-lo[0]));
    v->sz=fminf(1.0f,0.48f/(hi[1]-lo[1]));
}

/* Match the Bob builder's winding and the actor packet's omission of
 * the second triangle when its last two positions coincide. Distinct
 * source indices can share a position, including after a mirror. */
static int csb_rig_packet_order(const CSB_RigPose *rig, const CSB_BobFace *face,
                                 const CSB_RigView *view, const int **order)
{
    static const int normal[4]={0,1,2,3};
    static const int mirror_quad[4]={0,3,2,1}, mirror_tri[4]={0,2,1,1};
    *order=view->mirror < 0 ?
        (face->vertex[2]==face->vertex[3] ? mirror_tri : mirror_quad) : normal;
    const CSB_BobVertex *a=&rig->bind[face->vertex[(*order)[2]]];
    const CSB_BobVertex *b=&rig->bind[face->vertex[(*order)[3]]];
    return a->x==b->x && a->y==b->y && a->z==b->z ? 3 : 6;
}

static int csb_rig_match(const CSB_RigPose *rig, const CSB_RigView *view,
                         const float *vertices, size_t count,
                         const float origin[3])
{
    static const int triangles[6]={0,1,2,0,2,3};
    size_t i=0;
    for (size_t f=0;f<rig->face_count;++f) {
        const CSB_BobFace *face=&rig->faces[f];
        if (!csb_rig_face_visible(rig,face)) continue;
        const int *order;
        int limit=csb_rig_packet_order(rig,face,view,&order);
        if (count-i < (size_t)limit) return 0;
        for (int k=0;k<limit;++k) {
            float p[3];
            const float *q=vertices+8*(i+(size_t)k);
            csb_rig_view_point(view,&rig->bind[face->vertex[order[triangles[k]]]],p);
            for (int c=3;c<8;++c) if (!isfinite(q[c])) return 0;
            if (q[5]*q[5]+q[6]*q[6]+q[7]*q[7] < 1e-12f) return 0;
            for (int c=0;c<3;++c) {
                float expected=p[c]+origin[c];
                /* World translation introduces float rounding. */
                float tolerance=0.000003f*(1.0f+fabsf(expected));
                if (!isfinite(q[c]) || fabsf(q[c]-expected)>tolerance) return 0;
            }
        }
        i+=(size_t)limit;
    }
    if (i!=count) return 0;
    return 1;
}

static void csb_rig_identity(CSB_RigTransform *m)
{
    memset(m,0,sizeof(*m));
    for (int c=0;c<3;++c) m->r[c][c]=1.0f;
}

static void csb_rig_rotation(float r[3][3], float x, float y, float z)
{
    /* Local pitch, yaw and roll in the authored bind frame. */
    float cx=cosf(x), sx=sinf(x), cy=cosf(y), sy=sinf(y), cz=cosf(z), sz=sinf(z);
    r[0][0]=cz*cy; r[0][1]=cz*sy*sx-sz*cx; r[0][2]=cz*sy*cx+sz*sx;
    r[1][0]=sz*cy; r[1][1]=sz*sy*sx+cz*cx; r[1][2]=sz*sy*cx-cz*sx;
    r[2][0]=-sy;   r[2][1]=cy*sx;          r[2][2]=cy*cx;
}

/* Interpolate adjacent authored curve samples at each simulation tick.
 * Using only the quotient holds a pose for 2, 3 or 8 ticks. */
static float csb_rig_curve(const float curve[8], uint32_t tick, unsigned step)
{
    unsigned i=(tick/step)&7u;
    float t=(float)(tick%step)/(float)step;
    return curve[i]+t*(curve[(i+1u)&7u]-curve[i]);
}

static void csb_rig_transforms(const CSB_RigPose *rig, int type, int state,
                               float locomotion, uint32_t tick,
                               CSB_RigTransform out[CSB_RIG_BONE_COUNT])
{
    static const float wave[8]={0,0.70710678f,1,0.70710678f,0,-0.70710678f,-1,-0.70710678f};
    static const float rise[8]={0,0.14644661f,0.5f,0.85355339f,1,0.85355339f,0.5f,0.14644661f};
    float gait=csb_rig_curve(wave,tick,2u)*locomotion;
    float attack=csb_rig_curve(rise,tick,3u);
    float idle=csb_rig_curve(wave,tick,8u);
    float pitch[CSB_RIG_BONE_COUNT]={0}, yaw[CSB_RIG_BONE_COUNT]={0},
          roll[CSB_RIG_BONE_COUNT]={0};
    float strength=type==10 ? 1.0f : 0.78f;
    if (state==1) {
        pitch[CSB_RIG_PELVIS]=0.025f*fabsf(gait);
        yaw[CSB_RIG_PELVIS]=0.045f*gait;
        pitch[CSB_RIG_SPINE]=0.045f*fabsf(gait);
        yaw[CSB_RIG_SPINE]=-0.075f*gait;
        for (int side=0;side<2;++side) {
            int thigh=side ? CSB_RIG_THIGH_R : CSB_RIG_THIGH_L;
            int shin=side ? CSB_RIG_SHIN_R : CSB_RIG_SHIN_L;
            int foot=side ? CSB_RIG_FOOT_R : CSB_RIG_FOOT_L;
            int arm=side ? CSB_RIG_UPPER_ARM_R : CSB_RIG_UPPER_ARM_L;
            int fore=side ? CSB_RIG_FOREARM_R : CSB_RIG_FOREARM_L;
            float g=(side ? -1.0f : 1.0f)*gait*strength;
            pitch[thigh]=0.34f*g;
            pitch[shin]=-0.28f*fmaxf(0.0f,-g);
            pitch[foot]=-0.10f*g;
            pitch[arm]=-0.25f*g;
            pitch[fore]=-0.05f*fabsf(g);
        }
    } else if (state==2) {
        pitch[CSB_RIG_PELVIS]=0.035f*attack;
        pitch[CSB_RIG_SPINE]=0.16f*attack*strength;
        yaw[CSB_RIG_SPINE]=0.08f*attack;
        pitch[CSB_RIG_UPPER_ARM_L]=-0.32f*attack*strength;
        pitch[CSB_RIG_UPPER_ARM_R]=-0.20f*attack*strength;
        pitch[CSB_RIG_FOREARM_L]=-0.14f*attack;
        pitch[CSB_RIG_FOREARM_R]=-0.10f*attack;
        roll[CSB_RIG_HAND_L]=0.06f*attack;
    } else {
        pitch[CSB_RIG_SPINE]=0.018f*idle;
        pitch[CSB_RIG_HEAD]=-0.012f*idle;
        roll[CSB_RIG_UPPER_ARM_L]=0.012f*idle;
        roll[CSB_RIG_UPPER_ARM_R]=-0.012f*idle;
    }
    csb_rig_identity(&out[0]);
    for (int b=1;b<CSB_RIG_BONE_COUNT;++b) {
        float r[3][3], t[3];
        const float *p=rig->pivots[b];
        const CSB_RigTransform *parent=&out[(int)csb_rig_parent[b]];
        csb_rig_rotation(r,pitch[b],yaw[b],roll[b]);
        for (int i=0;i<3;++i) {
            t[i]=p[i];
            for (int j=0;j<3;++j) t[i]-=r[i][j]*p[j];
        }
        for (int i=0;i<3;++i) {
            out[b].t[i]=parent->t[i];
            for (int k=0;k<3;++k) out[b].t[i]+=parent->r[i][k]*t[k];
            for (int j=0;j<3;++j) {
                out[b].r[i][j]=0;
                for (int k=0;k<3;++k) out[b].r[i][j]+=parent->r[i][k]*r[k][j];
            }
        }
    }
}

static void csb_rig_deform_vertex(float *q, const CSB_BobVertex *bind,
                                  const CSB_RigWeight *weight,
                                  const CSB_RigView *view,
                                  const CSB_RigTransform *bones)
{
    float p[3]={bind->x,bind->y,bind->z}, delta[3]={0}, normal[3]={0};
    /* Pull the packet normal into bind space. Fitted positions use D*R,
     * so normals use inverse-transpose(D*R) on the way out. */
    float x=q[5]*view->sx*view->mirror, z=q[7]*view->sz;
    float n[3]={view->c*x-view->s*z,q[6],view->s*x+view->c*z};
    for (int j=0;j<4;++j) {
        if (!weight->weight[j]) continue;
        const CSB_RigTransform *m=&bones[weight->bone[j]];
        float w=weight->weight[j]*(1.0f/255.0f);
        for (int a=0;a<3;++a) {
            float moved=m->t[a], rotated=0;
            for (int b=0;b<3;++b) {
                moved+=m->r[a][b]*p[b];
                rotated+=m->r[a][b]*n[b];
            }
            delta[a]+=w*(moved-p[a]);
            normal[a]+=w*rotated;
        }
    }
    q[0]+=view->sx*view->mirror*(view->c*delta[0]+view->s*delta[2]);
    q[1]+=delta[1];
    q[2]+=view->sz*(-view->s*delta[0]+view->c*delta[2]);
    x=view->mirror*(view->c*normal[0]+view->s*normal[2])/view->sx;
    z=(-view->s*normal[0]+view->c*normal[2])/view->sz;
    float len=sqrtf(x*x+normal[1]*normal[1]+z*z);
    if (len>1e-12f) { q[5]=x/len; q[6]=normal[1]/len; q[7]=z/len; }
}

int csb_v22_humanoid_skin(float *vertices, size_t count, const float origin[3],
    int type, int dir, int state, float locomotion, uint32_t tick)
{
    static const float cosine[4]={-1,0,1,0}, sine[4]={0,-1,0,1};
    const CSB_RigPose *poses[2]={NULL,NULL};
    CSB_RigView chosen={0};
    const CSB_RigPose *rig=NULL;
    if (!vertices || !origin || !count || count > SIZE_MAX/(8*sizeof(float)) ||
        dir<0 || dir>3 || state<0 || state>2 || !isfinite(locomotion) ||
        locomotion<0 || locomotion>1 ||
        !isfinite(origin[0]) || !isfinite(origin[1]) || !isfinite(origin[2])) return -1;
    if (type==10) {
        if (dir&1) poses[0]=&csb_rig_mummy_walk;
        else if (!dir) poses[0]=&csb_rig_mummy_rear;
        else { poses[0]=&csb_rig_mummy; poses[1]=&csb_rig_mummy_attack; }
    } else if (type==18) {
        if (dir&1) poses[0]=&csb_rig_animated_armour_walk;
        else if (!dir) poses[0]=&csb_rig_animated_armour_rear;
        else { poses[0]=&csb_rig_animated_armour; poses[1]=&csb_rig_animated_armour_attack; }
    } else if (type==25) {
        /* Transparent G669 supplies no alternate poses. The Bob builder
         * rotates one unmirrored mesh with the opposite side-view sine. */
        poses[0]=&csb_rig_lord_order;
    } else return 0;
    /* The F31 aspect owns the attack bit and the mirror independently of
     * motion state. Match both only where the Bob builder can emit them. */
    for (int p=0;p<2 && poses[p] && !rig;++p) {
        for (int mirror=0;mirror<(type==25 ? 1 : 2) && !rig;++mirror) {
            if (mirror && (dir!=2 || (type==10 && p==0))) continue;
            for (int fit=0;fit<(type==18 ? 2 : 1);++fit) {
                CSB_RigView v={cosine[dir],type==25 ? -sine[dir] : sine[dir],mirror ? -1.0f : 1.0f,
                               1,1,0,0};
                if (fit) csb_rig_view_fit(poses[p],&v);
                if (csb_rig_match(poses[p],&v,vertices,count,origin)) {
                    chosen=v; rig=poses[p]; break;
                }
            }
        }
    }
    if (!rig) return 0;
    CSB_RigTransform bones[CSB_RIG_BONE_COUNT];
    csb_rig_transforms(rig,type,state,locomotion,tick,bones);
    static const int triangles[6]={0,1,2,0,2,3};
    size_t i=0;
    for (size_t f=0;f<rig->face_count;++f) {
        const CSB_BobFace *face=&rig->faces[f];
        if (!csb_rig_face_visible(rig,face)) continue;
        const int *order;
        int limit=csb_rig_packet_order(rig,face,&chosen,&order);
        for (int k=0;k<limit;++k) {
            unsigned short index=face->vertex[order[triangles[k]]];
            csb_rig_deform_vertex(vertices+8*i,&rig->bind[index],&rig->weights[index],
                                  &chosen,bones);
            ++i;
        }
    }
    return 1;
}
