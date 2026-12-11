#include "dm1_pc34_door_square_native_timeline.h"
#include "memory_timeline_pc34_compat.h"

#include <string.h>

static int door_square_type(const struct TimelineEvent_Compat *event)
{
    if (!event) return 0;
    switch (event->kind) {
    case TIMELINE_EVENT_DOOR_ANIMATE: return DM1_EVENT_DOOR_ANIMATION;
    case TIMELINE_EVENT_DOOR_DESTRUCTION: return DM1_EVENT_DOOR_DESTRUCTION;
    case TIMELINE_EVENT_SQUARE_STATE:
    case TIMELINE_EVENT_SENSOR_DELAYED:
        return event->aux0 >= DM1_EVENT_CORRIDOR && event->aux0 <= DM1_EVENT_DOOR
            ? event->aux0 : 0;
    default: return 0;
    }
}

static int door_square_fields_valid(const struct TimelineEvent_Compat *event,
                                     int type)
{
    if (!event || !type || event->fireAtTick > UINT32_C(0x00ffffff) ||
        event->mapIndex < 0 || event->mapIndex > 255 ||
        event->mapX < 0 || event->mapX > 255 ||
        event->mapY < 0 || event->mapY > 255 ||
        event->aux4 < 0 || event->aux4 > 255 ||
        (type != DM1_EVENT_DOOR_DESTRUCTION &&
         event->aux2 != 0 && event->aux2 != type)) return 0;
    if (type == DM1_EVENT_DOOR_DESTRUCTION) return 1;
    if (event->aux1 < DM1_EFFECT_SET ||
        event->aux1 > (type == DM1_EVENT_DOOR_ANIMATION
            ? DM1_EFFECT_CLEAR : DM1_EFFECT_TOGGLE)) return 0;
    if (type == DM1_EVENT_WALL) return event->cell >= 0 && event->cell <= 3;
    return 1;
}

/* TIMELINE.C F0241/F0243/F0244 consume B.Location; F0245/F0248 and
 * F0250/F0251 consume Effect, with Cell selected only by F0248 (C06).
 * Host aux0 for C01/C02 belongs to the animation/attack producer, not Type. */
int DM1_PC34_DoorSquare_PackNew(
    const struct TimelineEvent_Compat *payload, struct DM1_Event_V1 *source)
{
    struct DM1_Event_V1 packed;
    int type = door_square_type(payload);
    if (!source || !door_square_fields_valid(payload, type) ||
        (type == DM1_EVENT_DOOR_DESTRUCTION && payload->aux4 != 0) ||
        (type == DM1_EVENT_DOOR_DESTRUCTION
            ? (payload->cell < 0 || payload->cell > 3)
            : (type != DM1_EVENT_WALL && payload->cell != 0))) return 0;
    memset(&packed, 0, sizeof(packed));
    packed.map_time = DM1_MAP_TIME_MAKE(payload->mapIndex, payload->fireAtTick);
    packed.type = (unsigned char)type;
    packed.priority = (unsigned char)payload->aux4;
    packed.b_mapX = (unsigned char)payload->mapX;
    packed.b_mapY = (unsigned char)payload->mapY;
    if (type == DM1_EVENT_WALL) packed.c_cell = (unsigned char)payload->cell;
    if (type != DM1_EVENT_DOOR_DESTRUCTION)
        packed.c_effect = (unsigned char)payload->aux1;
    *source = packed;
    return 1;
}

int DM1_PC34_DoorSquare_BindingMatches(
    const struct DM1_Event_V1 *source,
    const struct TimelineEvent_Compat *payload)
{
    int type = door_square_type(payload);
    return source && door_square_fields_valid(payload, type) &&
        source->type == type &&
        payload->fireAtTick == DM1_MAP_TIME_TIME(source->map_time) &&
        payload->mapIndex == (int)DM1_MAP_TIME_MAP(source->map_time) &&
        payload->mapX == source->b_mapX && payload->mapY == source->b_mapY &&
        payload->aux4 == source->priority &&
        (type == DM1_EVENT_DOOR_DESTRUCTION ||
         payload->aux1 == source->c_effect) &&
        (type != DM1_EVENT_WALL || payload->cell == source->c_cell);
}
