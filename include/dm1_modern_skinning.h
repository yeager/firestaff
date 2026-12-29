#ifndef DM1_MODERN_SKINNING_H
#define DM1_MODERN_SKINNING_H

#include <math.h>
#include <stddef.h>

/* Rigid joint transforms in model space. Rotation must be orthonormal.
 * Translation is applied to positions only. */
typedef struct DM1SkinJoint {
    float rotation[3][3];
    float translation[3];
} DM1SkinJoint;

typedef struct DM1SkinWeights {
    unsigned joint[4];
    float weight[4];
    unsigned count;
} DM1SkinWeights;

static inline DM1SkinJoint dm1_skin_joint_identity(void)
{
    DM1SkinJoint joint = {{{1,0,0},{0,1,0},{0,0,1}}, {0,0,0}};
    return joint;
}

/* Rotate about a model-space pivot, then apply the joint's displacement. */
static inline DM1SkinJoint dm1_skin_joint_at_pivot(
    const float rotation[3][3], const float pivot[3], const float offset[3])
{
    DM1SkinJoint joint = dm1_skin_joint_identity();
    for (unsigned r = 0; r < 3; ++r) {
        joint.translation[r] = pivot[r] + offset[r];
        for (unsigned c = 0; c < 3; ++c) {
            joint.rotation[r][c] = rotation[r][c];
            joint.translation[r] -= rotation[r][c] * pivot[c];
        }
    }
    return joint;
}

/* Bind one vertex between a parent control and a joint. This helper
 * constructs weights only; callers own the model-specific joint assignment
 * and the bind-space positions. */
static inline int dm1_skin_bind_blend(unsigned parent, unsigned joint,
    float jointWeight, DM1SkinWeights *out)
{
    if (!out || !isfinite(jointWeight) || jointWeight < 0 || jointWeight > 1)
        return 0;
    DM1SkinWeights weights = {{parent,joint,0,0},
                              {1.0f-jointWeight,jointWeight,0,0},2};
    *out = weights;
    return 1;
}

/* Linear blend skinning for up to four rigid influences. Inputs and outputs
 * may alias. Normals are optional and are renormalized after blending.
 * Invalid weights or indices leave the output untouched. */
static inline int dm1_skin_vertex(const DM1SkinJoint *joints, unsigned jointCount,
    const DM1SkinWeights *weights, const float position[3], const float normal[3],
    float outPosition[3], float outNormal[3])
{
    float p[3] = {0,0,0}, n[3] = {0,0,0}, sum = 0;
    if (!joints || !weights || !position || !outPosition ||
        weights->count == 0 || weights->count > 4 || (outNormal && !normal)) return 0;
    for (unsigned i = 0; i < weights->count; ++i) {
        unsigned index = weights->joint[i];
        float w = weights->weight[i];
        if (index >= jointCount || !isfinite(w) || w < 0) return 0;
        sum += w;
        const DM1SkinJoint *joint = joints + index;
        for (unsigned r = 0; r < 3; ++r) {
            float x = joint->translation[r], y = 0;
            for (unsigned c = 0; c < 3; ++c) {
                x += joint->rotation[r][c] * position[c];
                if (outNormal) y += joint->rotation[r][c] * normal[c];
            }
            p[r] += w*x;
            n[r] += w*y;
        }
    }
    if (!isfinite(sum) || fabsf(sum-1.0f) > 0.0001f) return 0;
    if (outNormal) {
        float length = sqrtf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
        if (!isfinite(length) || length < 0.000001f) return 0;
        for (unsigned c = 0; c < 3; ++c) n[c] /= length;
    }
    for (unsigned c = 0; c < 3; ++c) {
        outPosition[c] = p[c];
        if (outNormal) outNormal[c] = n[c];
    }
    return 1;
}
#endif
