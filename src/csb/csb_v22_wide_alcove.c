#include "csb_v22_wide_alcove.h"
#include "csb_v22_source_projection.h"
#include "csb_v1_inscription_presentation.h"
#include "csb_v1_viewport_pc34_compat.h"

#include <math.h>

int csb_v22_wide_alcove_object_build(
    const uint8_t *layout, size_t layout_size, const CSB_V22_WideCell *cell,
    const CSB_V22_SceneThing *thing, int party_direction, int source_slot,
    int pile_ordinal, int native_width, int native_height,
    CSB_V22_WideAlcoveObject *output)
{
    static const int8_t shifts[16][2] = {
        {2,5},{0,6},{5,7},{3,0},{7,1},{1,2},{6,3},{3,3},
        {5,5},{2,6},{7,7},{1,0},{3,1},{6,2},{1,3},{5,3}
    };
    static const int8_t shift_sets[3][8] = {
        {0,1,2,3,0,-3,-2,-1},{0,1,1,2,0,-2,-1,-1},
        {0,1,1,1,0,-1,-1,-1}
    };
    static const int8_t lane[15] = {-2,2,-1,1,-1,0,1,-1,1,-1,0,1,-1,1,0};
    CSB_V22_WideAlcoveObject next = {0};
    CSB_V1_F0115AlcovePlan plan;
    int expected, native, scale, x, y, shift_set;
    double plane_z, w;
    if (!layout || !cell || !thing || !output || party_direction < 0 ||
        party_direction > 3 || pile_ordinal < 0 ||
        pile_ordinal >= CSB_V22_SCENE_MAX_THINGS || native_width < 1 ||
        native_width > 512 || native_height < 1 || native_height > 512 ||
        thing->type < 5 || thing->type > 10 || thing->cell != ((party_direction+2)&3) ||
        thing->map_x != cell->map_x || thing->map_y != cell->map_y ||
        thing->depth != cell->depth || thing->lateral != cell->lateral ||
        cell->depth < 1 || cell->depth > 3 || cell->lateral < -16 ||
        cell->lateral > 16) return 0;
    expected = cell->depth == 3 ? (cell->lateral < 0 ? 4 : cell->lateral > 0 ? 6 : 5) :
               cell->depth == 2 ? (cell->lateral < 0 ? 9 : cell->lateral > 0 ? 11 : 10) : 14;
    if (source_slot != expected) return 0;
    native = csb_v1_viewport_f0115_first_object_native_graphic_pc34(
        thing->type, thing->object_subtype);
    if (!csb_v1_viewport_f0115_alcove_plan_pc34(native, source_slot,
            party_direction, pile_ordinal, &plan)) return 0;
    /* G2029 indexes view squares, not the wall-face slots. Its D3C/L/R
     * rows are 0/1/2 and D2C/L/R rows are 3/4/5. The legacy plan
     * exchanges the center and left row at D3 and D2. */
    if (source_slot == 4 || source_slot == 9) ++plan.zone;
    if (source_slot == 5 || source_slot == 10) --plan.zone;
    /* F0115: MEDIA720 G2030[2*depth-2], G0217 and G0223.
     * F0675 rounds each scaled dimension independently. */
    scale = plan.scale_index == 0 ? 27 : plan.scale_index == 2 ? 18 : 12;
    shift_set = cell->depth - 1;
    next.width = (native_width*scale + (scale>>1)) >> 5;
    next.height = (native_height*scale + (scale>>1)) >> 5;
    next.graphic = plan.graphic;
    next.zone = plan.zone;
    next.mirror = plan.mirror;
    if (!next.width || !next.height ||
        !csb_v1_media720_f0635_object_origin(layout, layout_size, plan.zone,
            next.width, next.height, shift_sets[shift_set][shifts[plan.shift_index][0]],
            shift_sets[shift_set][shifts[plan.shift_index][1]], &x, &y)) return 0;
    next.world.source_slot = source_slot;
    next.world.zone_index = plan.zone;
    next.world.width = next.width;
    next.world.height = next.height;
    next.world.mirror = next.mirror;
    next.world.normal[2] = 1;
    /* Invert the native viewport projection on the front wall plane.
     * The alcove is recessed in the source bitmap; this 3D plane is a
     * conservative approximation of its shelf depth. */
    plane_z = 0.5 - cell->depth;
    w = CSB_V22_PROJECTION_A - CSB_V22_PROJECTION_B*plane_z;
    if (w <= 0.05) return 0;
    for (int i=0; i<4; ++i) {
        int right = i == 1 || i == 2, bottom = i >= 2;
        double nx = 2.0*(x+(right ? next.width : 0))/224.0-1.0;
        double ny = 1.0-2.0*(y+(bottom ? next.height : 0))/136.0;
        double wx = nx*w/(160.0/224.0) + cell->lateral-lane[source_slot];
        double wy = CSB_V22_PROJECTION_EYE_Y +
            (ny-CSB_V22_PROJECTION_HORIZON)*w/(111.0/136.0);
        if (!isfinite(wx) || !isfinite(wy)) return 0;
        next.world.position[i][0] = (float)wx;
        next.world.position[i][1] = (float)wy;
        next.world.position[i][2] = (float)plane_z;
        next.world.uv[i][0] = (float)(next.mirror ? !right : right);
        next.world.uv[i][1] = (float)bottom;
        next.world.q[i] = (float)w;
    }
    *output = next;
    return 1;
}
