/* Modern joint rig in actor-local (lateral, height, forward) coordinates.
 * Parent transforms are composed in bind space. Smooth spatial weights
 * approximate the source silhouettes where authored skin data is absent. */
enum MotionBone { ROOT, BODY, HEAD, LEFT, RIGHT, TIP, TAIL, BONE_COUNT };
static const int motion_parent[BONE_COUNT]={-1,ROOT,BODY,BODY,BODY,HEAD,ROOT};

typedef struct MotionTransform {
    float r[3][3], t[3];
} MotionTransform;

static MotionTransform motion_joint(float angle, int axis, const float pivot[3])
{
    float c=cosf(angle), s=sinf(angle);
    MotionTransform m={{{1,0,0},{0,1,0},{0,0,1}},{0,0,0}};
    int a=axis==0 ? 1 : 0, b=axis==0 ? 2 : 1;
    m.r[a][a]=c; m.r[a][b]=-s; m.r[b][a]=s; m.r[b][b]=c;
    for(int i=0;i<3;++i) {
        m.t[i]=pivot[i];
        for(int j=0;j<3;++j) m.t[i]-=m.r[i][j]*pivot[j];
    }
    return m;
}

static MotionTransform motion_compose(const MotionTransform *a,const MotionTransform *b)
{
    MotionTransform c={0};
    for(int i=0;i<3;++i) {
        c.t[i]=a->t[i];
        for(int k=0;k<3;++k) {
            c.t[i]+=a->r[i][k]*b->t[k];
            for(int j=0;j<3;++j) c.r[i][j]+=a->r[i][k]*b->r[k][j];
        }
    }
    return c;
}

static void motion_skeleton(float *v,size_t n,const float origin[3],int dir,
    const MotionProfile *p,float amplitude,float height,float width)
{
    static const float cs[4]={-1,0,1,0}, sn[4]={0,1,0,-1};
    float piv[BONE_COUNT][3]={{0}};
    float angle[BONE_COUNT]={0};
    int axis[BONE_COUNT]={0};
    int animal=p->anatomy;
    /* C07: ReDMCSB DUNVIEW.C G0219:1634, F0115:5321-5346 and
     * DUNGEON.C G0243:686 select G605/G606. Modern motion uses the
     * 2224-triangle core followed by details/07-rockpile.pipe in Bob
     * order (combine_rockpile). Keep the core, low stones and timber
     * planted. Pitch stones 09-18, 21-22 and 29 together. Advance
     * wood_face through spark_low_r rigidly without dipping the hooks
     * into the floor. Retain the spatial fallback for other packets. */
    const int rockpile=animal==ROCK && n==15600;
    if(rockpile && amplitude==0) return;
    /* C06: DUNVIEW.C G0219:1633, F0115:5321-5334 and DUNGEON.C
     * G0243:685 select front/attack sprites only. Modern bend limits
     * follow the fan below row 41 (screamer_pose) and the crown base
     * near 1.10 in 06-screamer.pipe. Keep each authored pose intact
     * below the bend and rotate the whole cap as one piece. */
    const float root_top=.32f, crown_base=.58f;
    if(animal==ROOTED && amplitude==0) return;
    piv[BODY][1]=height*(animal==ROOTED ? root_top : animal==ROCK ? .20f : .45f);
    piv[HEAD][1]=height*.72f;
    piv[HEAD][2]=width*.18f;
    piv[LEFT][0]=-width*.42f; piv[RIGHT][0]=width*.42f;
    piv[LEFT][1]=piv[RIGHT][1]=height*.55f;
    piv[TIP][2]=width*.55f;
    piv[TAIL][2]=-width*.38f;
    angle[BODY]=amplitude*.35f;
    angle[HEAD]=amplitude*.55f;
    angle[LEFT]=amplitude;
    angle[RIGHT]=-amplitude;
    angle[TIP]=amplitude*.5f;
    angle[TAIL]=-amplitude*.6f;
    if(animal==AIRBORNE) {
        axis[LEFT]=axis[RIGHT]=1;
        angle[LEFT]=amplitude; angle[RIGHT]=-amplitude;
    }
    if(animal==ROOTED || animal==ROCK) {
        angle[BODY]=amplitude;
        angle[HEAD]=amplitude*.3f;
    }
    MotionTransform bone[BONE_COUNT];
    bone[ROOT]=motion_joint(0,0,piv[ROOT]);
    for(int k=1;k<BONE_COUNT;++k) {
        MotionTransform local=motion_joint(angle[k],axis[k],piv[k]);
        bone[k]=motion_compose(&bone[motion_parent[k]],&local);
    }
    for(size_t i=0;i<n;++i) {
        float *q=v+8*i, x=q[0]-origin[0], z=q[2]-origin[2];
        float pos[3]={cs[dir]*x-sn[dir]*z,q[1]-origin[1],sn[dir]*x+cs[dir]*z};
        float norm[3]={cs[dir]*q[5]-sn[dir]*q[7],q[6],sn[dir]*q[5]+cs[dir]*q[7]};
        /* Rescale extreme bind normals before rotation so the blended
         * length can be squared safely. Preserve zero normals. */
        float scale=fmaxf(fabsf(norm[0]),fmaxf(fabsf(norm[1]),fabsf(norm[2])));
        if(scale>0 && (scale<1e-4f || scale>1e4f))
            for(int a=0;a<3;++a) norm[a]/=scale;
        float h=pos[1]/height, lat=pos[0]/width, fwd=pos[2]/width;
        float w[BONE_COUNT]={0};
        if(animal==ROOTED) {
            if(h<=root_top) continue;
            w[BODY]=smooth_weight(root_top,crown_base,h);
            w[ROOT]=1-w[BODY];
        } else if(rockpile) {
            if(i>=12588) {
                float advance=height*.5f*amplitude;
                q[0]+=sn[dir]*advance;
                q[2]+=cs[dir]*advance;
                continue;
            }
            if(!((i>=8052 && i<9876) || (i>=10212 && i<10548) ||
                 (i>=11520 && i<11724))) continue;
            w[BODY]=1;
        } else if(animal==ROCK) {
            float upper=smooth_weight(.18f,.82f,h);
            w[ROOT]=1-upper; w[BODY]=upper*.65f; w[HEAD]=upper*.35f;
        } else if(animal==SERPENT) {
            /* C13: ReDMCSB DUNVIEW.C G0219:1640 and F0115:5313-5331,
             * 5356-5359 select views. Modern pitch blends the body with
             * one end at a time, keeping complementary weights. */
            if(fwd<-.2f) {
                w[BODY]=smooth_weight(-.8f,-.2f,fwd);
                w[TAIL]=1-w[BODY];
            } else {
                w[HEAD]=smooth_weight(-.12f,.62f,fwd);
                w[BODY]=1-w[HEAD];
            }
        } else {
            float side=smooth_weight(.18f,.65f,fabsf(lat));
            float limb=side*(animal==AIRBORNE ? 1.0f :
                animal==FOUR_LEG ? 1-smooth_weight(.15f,.50f,h) :
                smooth_weight(.48f,.80f,h));
            float head=smooth_weight(.68f,.95f,h)*(1-limb);
            float body=(1-limb-head)*smooth_weight(.10f,.58f,h);
            w[LEFT]=lat<0 ? limb : 0; w[RIGHT]=lat>=0 ? limb : 0;
            w[HEAD]=head; w[BODY]=body; w[ROOT]=1-limb-head-body;
        }
        float out[3]={0}, no[3]={0};
        for(int k=0;k<BONE_COUNT;++k) if(w[k]>0) {
            for(int a=0;a<3;++a) {
                float t=bone[k].t[a], r=0;
                for(int b=0;b<3;++b) {
                    t+=bone[k].r[a][b]*pos[b];
                    r+=bone[k].r[a][b]*norm[b];
                }
                out[a]+=w[k]*t; no[a]+=w[k]*r;
            }
        }
        q[0]=origin[0]+cs[dir]*out[0]+sn[dir]*out[2];
        q[1]=origin[1]+out[1];
        q[2]=origin[2]-sn[dir]*out[0]+cs[dir]*out[2];
        float len=sqrtf(no[0]*no[0]+no[1]*no[1]+no[2]*no[2]);
        if(len>1e-8f) {
            q[5]=(cs[dir]*no[0]+sn[dir]*no[2])/len;
            q[6]=no[1]/len;
            q[7]=(-sn[dir]*no[0]+cs[dir]*no[2])/len;
        }
    }
}
