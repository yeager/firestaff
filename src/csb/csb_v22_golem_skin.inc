/* Included after the Tripo Golem builder. The weights address the original
 * Tripo vertex indices, so all UV seam corners stay together. The existing
 * Bob pose offsets remain the bind shape for each F31 view. */
typedef struct GolemTransform {
    float r[3][3], t[3];
} GolemTransform;

static void golem_rotation(float r[3][3], float x, float y, float z)
{
    float cx=cosf(x), sx=sinf(x), cy=cosf(y), sy=sinf(y), cz=cosf(z), sz=sinf(z);
    r[0][0]=cz*cy; r[0][1]=cz*sy*sx-sz*cx; r[0][2]=cz*sy*cx+sz*sx;
    r[1][0]=sz*cy; r[1][1]=sz*sy*sx+cz*cx; r[1][2]=sz*sy*cx-cz*sx;
    r[2][0]=-sy;   r[2][1]=cy*sx;          r[2][2]=cy*cx;
}

static void golem_transforms(int dir, int attack, int state, float drive, float idle,
                             GolemTransform bones[17])
{
    memset(bones,0,17*sizeof(bones[0]));
    for (int c=0;c<3;++c) bones[0].r[c][c]=1;
    for (int b=1;b<17;++b) {
        const float *p=golem_rig_pivots[dir][attack][b];
        const GolemTransform *parent=&bones[(int)golem_rig_parent[b]];
        float r[3][3], t[3];
        float angle[3];
        for (int c=0;c<3;++c)
            angle[c]=0.001f*drive*golem_rig_angles[state][b][c]
                    +0.001f*idle*golem_rig_angles[0][b][c];
        golem_rotation(r,angle[0],angle[1],angle[2]);
        for (int i=0;i<3;++i) {
            t[i]=p[i];
            for (int j=0;j<3;++j) t[i]-=r[i][j]*p[j];
        }
        for (int i=0;i<3;++i) {
            bones[b].t[i]=parent->t[i];
            for (int k=0;k<3;++k) bones[b].t[i]+=parent->r[i][k]*t[k];
            for (int j=0;j<3;++j) {
                bones[b].r[i][j]=0;
                for (int k=0;k<3;++k) bones[b].r[i][j]+=parent->r[i][k]*r[k][j];
            }
        }
    }
}

/* Validate all expanded corners before writing any. The pose flag belongs to
 * the F31 aspect and need not equal the animation state. */
static int golem_match(const float (*posed)[3], const float *vertices,
                       const float origin[3])
{
    size_t i=0;
    for (size_t f=0;f<TRIPO_FACE_COUNT;++f)
        for (int k=0;k<3;++k,++i) {
            unsigned index=tripo_golem_faces[f].vertex[k];
            const float *q=vertices+8*i;
            for (int c=0;c<3;++c) {
                float expected=origin[c]+posed[index][c];
                if (!isfinite(q[c]) ||
                    fabsf(q[c]-expected)>0.000003f*(1+fabsf(expected))) return 0;
            }
            for (int c=3;c<8;++c) if (!isfinite(q[c])) return 0;
            if (q[5]*q[5]+q[6]*q[6]+q[7]*q[7]<1e-12f) return 0;
        }
    return 1;
}

int csb_v22_tripo_golem_skin(float *vertices, size_t count, const float origin[3],
    int dir, int state, float locomotion, uint32_t tick)
{
    enum { nv=sizeof(tripo_golem_vertices)/sizeof(tripo_golem_vertices[0]) };
    static const float cosine[4]={-1,0,1,0}, sine[4]={0,-1,0,1};
    float posed[nv][3], deformed[nv][3], normals[nv][3];
    GolemTransform bones[17];
    int attack=-1;
    if (!vertices || !origin || !count || dir<0 || dir>3 || state<0 || state>2 ||
        !isfinite(locomotion) || locomotion<0 || locomotion>1 ||
        !isfinite(origin[0]) || !isfinite(origin[1]) || !isfinite(origin[2])) return -1;
    if (count!=TRIPO_FACE_COUNT*3) return 0;
    for (int a=0;a<2;++a) {
        int candidate=state==2 ? 1-a : a;
        if (!golem_pose(dir,candidate,posed)) return 0;
        if (golem_match((const float (*)[3])posed,vertices,origin)) {
            attack=candidate; break;
        }
    }
    if (attack<0) return 0;
    unsigned period=state==1 ? 16u : state==2 ? 32u : 64u;
    float phase=(tick%period)*(6.28318530718f/period);
    float drive=state==2 ? 0.5f-0.5f*cosf(phase) : sinf(phase);
    /* ReDMCSB DUNVIEW.C G0219:1636 and F0115:5321-5346 select
     * G609-612. The six-tick gait fade is Modern only. Blend joint
     * angles toward the same idle phase the viewport resumes at rest.
     * An explicit zero-strength walk still requests the bind pose. */
    float idle=0;
    if (state==1) {
        if (locomotion==0) return 1;
        drive*=locomotion;
        idle=(1-locomotion)*sinf((tick%64u)*(6.28318530718f/64u));
    }
    if (drive==0 && idle==0) return 1;
    golem_transforms(dir,attack,state,drive,idle,bones);
    /* Invert the signed view rotation, skin in authored coordinates, then
     * rotate back. Compute each source vertex once, including at UV seams. */
    for (int i=0;i<nv;++i) {
        float p[3]={cosine[dir]*posed[i][0]-sine[dir]*posed[i][2],
                    posed[i][1],
                    sine[dir]*posed[i][0]+cosine[dir]*posed[i][2]};
        float moved[3]={0};
        const GolemRigWeight *w=&golem_rig_weights[i];
        for (int j=0;j<4;++j) if (w->weight[j]) {
            const GolemTransform *b=&bones[w->bone[j]];
            float f=w->weight[j]*(1.0f/255.0f);
            for (int c=0;c<3;++c) {
                float q=b->t[c];
                for (int k=0;k<3;++k) q+=b->r[c][k]*p[k];
                moved[c]+=f*q;
            }
        }
        deformed[i][0]=cosine[dir]*moved[0]+sine[dir]*moved[2];
        deformed[i][1]=moved[1];
        deformed[i][2]=-sine[dir]*moved[0]+cosine[dir]*moved[2];
    }
    /* Rebuild continuous source normals after bending. This also accounts
     * for the changing weights across the surface of the stone. */
    accumulate_normals((const float (*)[3])deformed,normals,nv);
    size_t i=0;
    for (size_t f=0;f<TRIPO_FACE_COUNT;++f)
        for (int k=0;k<3;++k,++i) {
            unsigned index=tripo_golem_faces[f].vertex[k];
            float *q=vertices+8*i;
            for (int c=0;c<3;++c) {
                q[c]=origin[c]+deformed[index][c];
                q[5+c]=normals[index][c];
            }
        }
    return 1;
}
