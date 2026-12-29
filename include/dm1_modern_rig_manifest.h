#ifndef DM1_MODERN_RIG_MANIFEST_H
#define DM1_MODERN_RIG_MANIFEST_H

#include "dm1_modern_skinning.h"
#include "dm1_modern_creature_mesh.h"

/* Joints and runs use the same assembled rest-vertex order as the editable
 * GLB. A run ends at the exclusive vertex index. */
typedef struct DM1RigJointBinding {
    const char *name;
    int parent;
    float head[3];
} DM1RigJointBinding;

typedef struct DM1RigWeightRun {
    unsigned end;
    DM1SkinWeights weights;
} DM1RigWeightRun;

typedef struct DM1RigManifest {
    const DM1RigJointBinding *joints;
    unsigned jointCount;
    const DM1RigWeightRun *runs;
    unsigned runCount, vertexCount;
} DM1RigManifest;

static inline const DM1SkinWeights *dm1_rig_weights_at(
    const DM1RigManifest *rig, unsigned vertex)
{
    if (!rig || !rig->runs || vertex >= rig->vertexCount) return NULL;
    unsigned lo=0, hi=rig->runCount;
    while (lo<hi) {
        unsigned mid=lo+(hi-lo)/2;
        if (vertex < rig->runs[mid].end) hi=mid;
        else lo=mid+1;
    }
    return lo<rig->runCount ? &rig->runs[lo].weights : NULL;
}

/* Return whether a joint is the specified ancestor, including itself.
 * Bounded traversal rejects malformed or cyclic hierarchies. */
static inline int dm1_rig_descends_from(const DM1RigManifest *rig,
    unsigned joint, unsigned ancestor)
{
    if (!rig || !rig->joints || ancestor>=rig->jointCount) return 0;
    for (unsigned step=0; step<rig->jointCount && joint<rig->jointCount; ++step) {
        if (joint==ancestor) return 1;
        int parent=rig->joints[joint].parent;
        if (parent<0) return 0;
        joint=(unsigned)parent;
    }
    return 0;
}
/* Shared authored GLB bindings. The returned data has static lifetime. */
const DM1RigManifest *dm1_modern_rig_manifest(int type);
int dm1_modern_rig_joint(const DM1RigManifest *rig,const char *name);

/* Evaluate the shared, global-space joint keys without modifying geometry.
 * The output transforms act on the rest mesh. Returns the joint count or 0
 * on invalid input. These keys omit the GLB's residual shape animation. */
unsigned dm1_modern_rig_pose(int type,float phase,float attack,
    DM1SkinJoint *joints,unsigned capacity);

/* Apply absolute rest-space skin transforms once to a full rest mesh.
 * This is a separate rig-only path and must never be applied to an already
 * posed mesh. The caller supplies one transform per manifest joint. */
int dm1_modern_rig_apply(int type,const DM1SkinJoint *joints,unsigned count,
    DM1ModernCreatureMesh *rest);
/* Factor the source pose into a corrective shape and the evaluated skin,
 * then apply replacement global transforms. This preserves the source pose
 * when the transforms are unchanged. Replacements affect the specified
 * joints only. Set descendants explicitly when changing a whole chain. */
int dm1_modern_rig_correct(int type,const DM1SkinJoint *baseline,
    const DM1SkinJoint *replacement,unsigned count,DM1ModernCreatureMesh *posed);

/* Build the source animation with optional absolute global joint overrides.
 * The ordinary renderer uses the equivalent no-override fast path. */
typedef struct DM1RigOverride {
    unsigned joint;
    DM1SkinJoint transform;
} DM1RigOverride;
int dm1_modern_rig_build_pose(int type,float phase,float attack,
    const DM1RigOverride *overrides,unsigned overrideCount,
    DM1ModernCreatureMesh *out);
#endif
