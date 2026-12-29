/* G0243:733, G0219:1653 and F0115:5321–5346 give C26 one front
 * image and no strike. These joints are a Modern idle interpretation.
 * Positions are in G670 samples relative to the actor's ground anchor. */
typedef struct GreyJoint {
    float x, y, z, low, high, milliradians;
} GreyJoint;
#include "csb_v22_grey_joints.inc"

/* Rotate in the a,b plane. The angle varies along one weight axis.
 * For local coordinates p, the Jacobian is R(I + (-p[b], p[a])
 * times the angle gradient). Apply its inverse transpose to normals. */
static void grey_turn(float *v, const float origin[3], int joint, float wave)
{
    const GreyJoint *g = grey_joints + joint;
    const float unit = 0.9f/82;
    const int arm = joint == 1 || joint == 2;
    const int pitch = joint == 0 || joint == 2;
    const int a = pitch ? 1 : 0, b = a+1, axis = arm ? 0 : 1;
    const float side = arm && v[0] < origin[0] ? -1 : 1;
    float sample = side*(v[axis]-origin[axis])/unit;
    float lo = g->low, hi = g->high;
    if (joint == 3 && sample < lo) {
        /* Pin the hem while the folds above it follow the waist. */
        hi = 0;
    }
    float t = fminf(1, fmaxf(0, (sample-lo)/(hi-lo)));
    float weight = t*t*(3-2*t);
    float rate = 6*t*(1-t)*side/(hi-lo);
    if (joint >= 3) {
        weight = 1-weight;
        rate = -rate;
    }
    if (weight == 0) return;
    float amplitude = wave*g->milliradians*0.001f*(joint == 1 ? side : 1);
    float angle = weight*amplitude, c = cosf(angle), s = sinf(angle);
    float centre[3] = {origin[0]+side*g->x*unit, origin[1]+g->y*unit, origin[2]+g->z*unit};
    float x = v[a]-centre[a], y = v[b]-centre[b];
    float slope = amplitude*rate/unit;
    float det = 1+slope*(axis==a ? -y : axis==b ? x : 0);
    v[5+axis] -= slope*(x*v[5+b]-y*v[5+a])/det;
    float nx = v[5+a], ny = v[5+b];
    v[a] = centre[a]+c*x-s*y;
    v[b] = centre[b]+s*x+c*y;
    v[5+a] = c*nx-s*ny;
    v[5+b] = s*nx+c*ny;
}

static int grey_lord_motion(float *vertices, size_t count, const float origin[3],
                            int state, float locomotion, uint32_t tick)
{
    if (count != 23274) return 0;
    float phase = (tick%64u)*(6.28318530718f/64);
    float breath = sinf(phase)*(state == 1 ? locomotion : 1);
    if (breath == 0) return 1;
    /* Expanded spans of 26-grey-lord.pipe. Hands inherit the sleeve
     * rotation after the wrist bend. The knot stays with the belt. */
    for (size_t i = 0; i < count; ++i) {
        float *v = vertices+8*i;
        int hand = i >= 6540 && i < 10632;
        if (hand || (i >= 16434 && i < 17946) || (i >= 18990 && i < 20142)) {
            if (hand) grey_turn(v, origin, 2, breath);
            grey_turn(v, origin, 1, breath);
        } else if (i < 14034) {
            grey_turn(v, origin, 0, breath);
        } else if ((i >= 14034 && i < 16434) || (i >= 17946 && i < 18666) ||
                   (i >= 20142 && i < 21426)) {
            grey_turn(v, origin, 3, -breath);
        } else if (i >= 22758 && i < 23070) {
            grey_turn(v, origin, 4, breath);
        } else continue;
        float len = sqrtf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]);
        if (!(len > 0) || !isfinite(len)) return 0;
        for (int j = 5; j < 8; ++j) v[j] /= len;
    }
    return 1;
}
