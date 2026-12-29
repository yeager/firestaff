/* C24 only. The bind packet is the expanded output of
 * csb_v22_shared_creature_build. G665–668 have different bind poses
 * and triangulation, so always skin one pose without interpolating
 * corners across poses. Angles and weights are Modern interpretations. */
#include "csb_v22_dragon_bones.inc"

typedef struct DragonPitch {
    float c, s, y, z;
} DragonPitch;

static float dragon_ramp(float a, float b, float v)
{
    float t = fmaxf(0, fminf(1, (v-a)/(b-a)));
    return t*t*(3-2*t);
}

static int dragon_motion(float *vertices, size_t n, const float origin[3],
                         int dir, int state, float locomotion, uint32_t tick)
{
    const float unit = 0.98f/120, depth = 0.98f/144;
    const int side = dir & 1;
    const int pose = side ? 1 : !dir ? 2 : state == 2 ? 3 : 0;
    /* F0115 and the viewport reflect the +X profile at delta 1. */
    const int forward = side ? 0 : 2;
    const int across = side ? 2 : 0;
    const float sign = dir < 2 ? -1 : 1;
    if (n != 22764) return 0;
    unsigned period = state == 1 ? 16 : 32;
    float phase = (tick % period)*(6.28318530718f/period);
    float wave = sinf(phase);
    float drive = state == 1 ? locomotion*wave : wave;
    float stride = state == 1 ? locomotion*cosf(phase) : 0;
    if (drive == 0 && stride == 0) return 1;
    DragonPitch bone[4];
    for (unsigned j = 0; j < 4; ++j) {
        float a = 0.001f*dragon_pitch[state][j]*drive;
        float c = cosf(a), s = sinf(a);
        float y = dragon_pivot[j][pose][0]*unit;
        float z = (dragon_pivot[j][pose][1]-72)*depth;
        float dy = y-c*y+s*z, dz = z-s*y-c*z;
        if (j == 1 || j == 2) {
            /* Compose the skull with its chest parent and the jaw
             * with the skull. Eyes and upper teeth follow the skull. */
            DragonPitch p = bone[j-1];
            bone[j] = (DragonPitch){p.c*c-p.s*s, p.s*c+p.c*s,
                p.y+p.c*dy-p.s*dz, p.z+p.s*dy+p.c*dz};
        } else {
            bone[j] = (DragonPitch){c, s, dy, dz};
        }
    }
    size_t i = 0;
    for (unsigned part = 0; part < sizeof(dragon_skin)/sizeof(dragon_skin[0]); ++part) {
        const int16_t *span = dragon_skin[part];
        int hind = span[0] == 5958, arm = span[0] == 19248, paw = span[0] == 21120;
        for (; i < (size_t)span[0]; ++i) {
            float *v = vertices + i*8;
            float y = v[1]-origin[1], z = sign*(v[forward]-origin[forward]);
            float w[4] = {span[1]*0.01f, span[2]*0.01f, span[3]*0.01f, span[4]*0.01f};
            if (arm || hind) w[0] *= dragon_ramp(18*unit, 52*unit, y);
            if (span[0] == 6864) {
                w[1] = dragon_ramp(4*depth, 42*depth, z);
                w[0] = 1-w[1];
            }
            if (span[0] == 22764)
                w[3] *= dragon_ramp((pose == 0 ? 52 : 24)*unit, 88*unit, y);
            float c = 1, s = 0, dy = 0, dz = 0;
            for (unsigned j = 0; j < 4; ++j) {
                c += w[j]*(bone[j].c-1);
                s += w[j]*bone[j].s;
                dy += w[j]*bone[j].y;
                dz += w[j]*bone[j].z;
            }
            if (state == 1 && (arm || hind || paw)) {
                /* Lift diagonal pairs in turn. Use the same weight
                 * for all three toes and their wrist. */
                float limb = (v[across] < origin[across] ? -1 : 1)*(hind ? -1 : 1);
                float blend = paw ? 1 : 1-dragon_ramp(23*unit, 55*unit, y);
                dy += blend*3.0f*unit*fmaxf(0, limb*drive);
                dz += blend*3.5f*depth*limb*stride;
            }
            if (c == 1 && s == 0 && dy == 0 && dz == 0) continue;
            v[1] = origin[1]+c*y-s*z+dy;
            v[forward] = origin[forward]+sign*(s*y+c*z+dz);
            float ny = v[6], nz = sign*v[5+forward];
            float inv = 1/sqrtf(c*c+s*s);
            v[6] = (c*ny-s*nz)*inv;
            v[5+forward] = sign*(s*ny+c*nz)*inv;
        }
    }
    return 1;
}
