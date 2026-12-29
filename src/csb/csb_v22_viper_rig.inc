/* C22 uses distinct F31 G657..660 poses. The Bob guides in
 * tools/csb_models/viper_demon.pipe:11-24 put the coil junction at
 * point(3), 19..24 source pixels above the floor. Keep the low coil
 * planted and bend the trunk above that junction. G657 is the Tripo
 * hull, while G658..660 are Bob exports. These are Modern motions,
 * not additional frames in ReDMCSB DUNVIEW.C F0115:5321-5346. */
static int viper_motion(float *vertices, size_t n, const float origin[3],
                        int dir, int state, float locomotion, uint32_t tick)
{
    /* Reject incomplete packets before touching any vertex. */
    const size_t expected = (dir & 1) ? 3u*5052u :
                            !dir ? 3u*5216u :
                            state == 2 ? 3u*5052u : 3u*7938u;
    if (n != expected) return 0;
    unsigned period = state == 1 ? 16 : 32;
    float phase = (tick % period) * (6.28318530718f / period);
    float wave = sinf(phase);
    float sway = state == 1 ? 0.026f * locomotion * wave : 0.009f * wave;
    float lean = state == 2 ? 0.042f * (0.6f + 0.4f * wave) :
                 state == 1 ? 0.016f * locomotion * cosf(phase) : 0;
    if (sway == 0 && lean == 0) return 1;
    /* Delta one is the reflected G658 profile. F0115's optional
     * reflection reverses lateral motion along with the geometry. */
    if (dir == 1) sway = -sway;
    const float low = 19 * (0.9f/82), high = 58 * (0.9f/82);
    for (size_t i = 0; i < n; ++i) {
        float *v = vertices + i*8;
        float t = (v[1] - origin[1] - low) / (high - low);
        if (t <= 0) continue;
        float w, derivative;
        if (t >= 1) {
            w = 1;
            derivative = 0;
        } else {
            w = t*t*(3-2*t);
            derivative = 6*t*(1-t)/(high-low);
        }
        v[0] += sway*w;
        v[2] += lean*w;
        /* Inverse transpose of the height-dependent shear Jacobian.
         * This keeps shading aligned with the deformed surface. */
        v[6] -= derivative*(sway*v[5] + lean*v[7]);
        float length = sqrtf(v[5]*v[5] + v[6]*v[6] + v[7]*v[7]);
        if (length > 0) {
            v[5] /= length;
            v[6] /= length;
            v[7] /= length;
        }
    }
    return 1;
}
