/* ReDMCSB DUNVIEW.C G0219:1641, F0115:5321-5334. Only the front
 * can use G630. Pitch pivots in G627 samples and amplitudes in
 * milliradians are Modern choices fitted to 14-vexirk.pipe. */
static int vexirk_motion(float *v, size_t n, const float origin[3],
                         int dir, int state, float gait, uint32_t tick)
{
    if (dir != 2 && state == 2) state = 0;
    const int casting = n == 24258;
    if (casting ? dir != 2 : n != 23994) return 0;
    const int axis = dir & 1 ? 0 : 2;
    const float sign = dir < 2 ? -1 : 1;
    const float unit = 0.9f/82;
    const unsigned period = state == 1 ? 16 : 32;
    const float drive = sinf((tick%period)*(6.28318530718f/period)) *
                        (state == 1 ? gait : 1);
    if (drive == 0) return 1;

    enum { ROBE, HOOD, LEFT, RIGHT };
    static const int joint[][4] = {
        /* height, idle, walk, cast */
        {17, 15,  32,  38}, {30, -24, -45, -58},
        {32, 24, 105, -88}, {32,  24,-105, -88}
    };
    /* Exclusive expanded corner ends, in Bob scene order. Keep eyes,
     * irises and seam on the hood. Both arms share one transform during
     * G630 so even arcs spanning both palms retain their shape. */
    static const uint16_t spans[][2] = {
        {10074,HOOD}, {13902,ROBE}, {14610,LEFT}, {15318,RIGHT},
        {15678,LEFT}, {16038,RIGHT}, {16278,LEFT}, {16518,RIGHT},
        {18564,LEFT}, {20610,RIGHT}, {20838,LEFT}, {21066,RIGHT},
        {22098,HOOD}, {22518,LEFT}, {22938,RIGHT}, {24258,LEFT}
    };
    typedef struct Pitch { float c, s, y, z; } Pitch;
    Pitch bones[4];
    for (int j = 0; j < 4; ++j) {
        Pitch p = j ? bones[ROBE] : (Pitch){1,0,0,0};
        float a = joint[j][1+state]*0.001f*drive;
        float c = cosf(a), s = sinf(a), pivot = joint[j][0]*unit;
        float y = (1-c)*pivot, z = -s*pivot;
        bones[j] = (Pitch){p.c*c-p.s*s, p.s*c+p.c*s,
                            p.y+p.c*y-p.s*z, p.z+p.s*y+p.c*z};
    }
    for (size_t i = 0, span = 0; i < n; ++i, v += 8) {
        if (i == spans[span][0]) ++span;
        int j = spans[span][1];
        Pitch b = bones[casting && j == RIGHT ? LEFT : j];
        float y = v[1]-origin[1], z = sign*(v[axis]-origin[axis]);
        /* Fade the robe and sash together from a stationary hem. */
        float w = j == ROBE ? smooth_weight(4*unit, 17*unit, y) : 1;
        if (w == 0) continue;
        float c = 1+w*(b.c-1), s = w*b.s;
        v[1] += (c-1)*y-s*z+w*b.y;
        v[axis] += sign*(s*y+(c-1)*z+w*b.z);
        float ny = v[6], nz = sign*v[axis+5];
        float norm = 1/sqrtf(c*c+s*s);
        v[6] = (c*ny-s*nz)*norm;
        v[axis+5] = sign*(s*ny+c*nz)*norm;
    }
    return 1;
}
