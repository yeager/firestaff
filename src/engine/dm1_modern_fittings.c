/* Modelled wall fittings of DM1 Modern. */
#include "dm1_modern_fittings.h"

#include <stddef.h>

typedef Dm1ModernFittingVertex FittingVertex;
#include "dm1_modern_fitting_medusa.inc"
#include "dm1_modern_fitting_demon.inc"
#include "dm1_modern_fitting_torch.inc"
#include "dm1_modern_fitting_holder.inc"
#include "dm1_modern_fitting_manacles.inc"
#include "dm1_modern_fitting_skull.inc"
#include "dm1_modern_fitting_ring.inc"
#include "dm1_modern_fitting_lever.inc"

#define FITTING(name,skin,down,gain,depth) {name##_vertices,name##_indices, \
    sizeof(name##_vertices)/sizeof(name##_vertices[0]), \
    sizeof(name##_indices)/sizeof(name##_indices[0]),skin,down,gain,depth}
static const Dm1ModernFittingMesh meshes[]={
    [DM1_FITTING_RING]=FITTING(ring,906u,0,1.7f,0.25f),
    [DM1_FITTING_SKULL]=FITTING(skull,905u,0,2.3f,0.45f),
    [DM1_FITTING_MEDUSA]=FITTING(medusa,900u,0,4.2f,0.40f),
    [DM1_FITTING_MANACLES]=FITTING(manacles,904u,0,1.7f,0.28f),
    [DM1_FITTING_DEMON]=FITTING(demon,901u,0,3.2f,0.44f),
    [DM1_FITTING_HOLDER]=FITTING(holder,903u,0,1.9f,0.25f),
    [DM1_FITTING_LEVER_UP]=FITTING(lever,907u,0,1.6f,0.25f),
    [DM1_FITTING_LEVER_DOWN]=FITTING(lever,907u,1,1.6f,0.25f),
    [DM1_FITTING_TORCH]=FITTING(torch,902u,0,2.0f,0.20f)
};

const Dm1ModernFittingMesh *dm1_modern_fitting_mesh(unsigned kind)
{
    return kind && kind<sizeof(meshes)/sizeof(meshes[0])?meshes+kind:NULL;
}
