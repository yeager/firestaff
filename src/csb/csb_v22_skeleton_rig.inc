/* C12 only. The expanded packet retains the part order of Bob's
 * 12-skeleton.pipe. F0115 selects G619–622 before motion is applied.
 * Work along the forward axis, so the G620 mirror keeps its winding. */
#include "csb_v22_skeleton_bones.inc"

typedef struct SkeletonPitch {
    float c, s, y, z;
} SkeletonPitch;

static int skeleton_motion(float *vertices, size_t n, const float origin[3],
                           int dir, int state, float locomotion, uint32_t tick)
{
    if (n != 22428) return 0;
    if (dir != 2 && state == 2) state = 0;
    const int axis = dir & 1 ? 0 : 2;
    const float sign = dir < 2 ? -1 : 1;
    const int pose = dir & 1 ? 1 : !dir ? 2 : state == 2 ? 3 : 0;
    const float unit = 0.9f/80;
    const unsigned period = state == 1 ? 16 : 32;
    const float drive = sinf((tick%period)*(6.28318530718f/period)) *
                        (state == 1 ? locomotion : 1);
    if (drive == 0) return 1;

    /* fit_footprint recentres packed templates along both horizontal
     * axes. Fit the authored depth pivots to the actual forward span. */
    static const float limits[4][2] = {
        {-6.062f,27.126f}, {-25.401f,29.797f}, {-7.978f,25.940f}, {-12.508f,19.909f}
    };
    float lo = INFINITY, hi = -INFINITY;
    for (size_t i = 0; i < n; ++i) {
        float z = sign*(vertices[8*i+axis]-origin[axis]);
        if (z < lo) lo = z;
        if (z > hi) hi = z;
    }
    if (!(hi > lo)) return 0;
    float scale = (hi-lo)/(limits[pose][1]-limits[pose][0]);
    SkeletonPitch bone[11] = {{1,0,0,0}};
    for (int j = 1; j <= 10; ++j) {
        const int16_t *row = skeleton_bones[j-1];
        SkeletonPitch parent = bone[row[0]];
        /* Flex only the swinging leg, keeping the support leg fixed.
         * The two pitch pairs have opposite authored signs. */
        float t = j <= 6 ? drive : j <= 8 ? fmaxf(0,drive) : fminf(0,drive);
        float angle = row[1+state]*0.001f*t;
        float c = cosf(angle), s = sinf(angle);
        float y = row[4+2*pose]*unit;
        float z = lo + (row[5+2*pose]-limits[pose][0])*scale;
        float dy = y-c*y+s*z, dz = z-s*y-c*z;
        bone[j] = (SkeletonPitch){parent.c*c-parent.s*s, parent.c*s+parent.s*c,
            parent.y+parent.c*dy-parent.s*dz, parent.z+parent.s*dy+parent.c*dz};
    }
    /* Give all toes on one foot the same lift. Carry the shin with
     * the ankle instead of clipping the toes individually at the floor. */
    for (int j = 8; j <= 10; j += 2) {
        SkeletonPitch *knee = &bone[j];
        float swing = j == 8 ? fmaxf(0,drive) : fmaxf(0,-drive);
        if (state != 1 || swing == 0) continue;
        float lift = -INFINITY;
        for (int i = j == 8 ? 12726 : 13566; i < (j == 8 ? 13566 : 14406); ++i) {
            const float *v = vertices + i*8;
            float y = v[1]-origin[1], z = sign*(v[axis]-origin[axis]);
            lift = fmaxf(lift, (1-knee->c)*y + knee->s*z-knee->y);
        }
        knee->y += lift + swing*unit;
    }

    /* The blade tip is the limiting point in a packed profile and
     * the compact strike. Retract the sword shoulder and its child
     * together so the guard never slides along the grip. */
    if (lo >= -0.24001f && hi <= 0.24001f) {
        float reach = 0.24f;
        for (size_t j = 17742; j < 18024; ++j) {
            const float *v = vertices + j*8;
            float y = v[1]-origin[1], z = sign*(v[axis]-origin[axis]);
            reach = fmaxf(reach, bone[4].s*y+bone[4].c*z+bone[4].z);
        }
        bone[3].z -= reach-0.24f;
        bone[4].z -= reach-0.24f;
    }

    size_t i = 0;
    for (unsigned k = 0; k < sizeof(skeleton_skin)/sizeof(skeleton_skin[0]); ++k) {
        const uint16_t *span = skeleton_skin[k];
        unsigned joint = span[1];
        SkeletonPitch b = bone[joint];
        SkeletonPitch a = bone[joint ? skeleton_bones[joint-1][0] : 0];
        float w = span[2]*0.01f;
        float c = a.c+w*(b.c-a.c), s = a.s+w*(b.s-a.s);
        float dy = a.y+w*(b.y-a.y), dz = a.z+w*(b.z-a.z);
        if (c == 1 && s == 0 && dy == 0 && dz == 0) {
            i = span[0];
            continue;
        }
        float inv = 1/sqrtf(c*c+s*s);
        for (; i < span[0]; ++i) {
            float *v = vertices + i*8;
            float y = v[1]-origin[1], z = sign*(v[axis]-origin[axis]);
            float ny = v[6], nz = sign*v[5+axis];
            float moved = s*y+c*z+dz;
            v[1] = origin[1]+c*y-s*z+dy;
            v[axis] = origin[axis]+sign*moved;
            v[6] = (c*ny-s*nz)*inv;
            v[5+axis] = sign*(s*ny+c*nz)*inv;
        }
    }
    return 1;
}
