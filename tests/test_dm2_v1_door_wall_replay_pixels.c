/* Exercise the renderer's private replay helpers with a small opaque/keyed
 * surface. This checks pass ordering, not original-executable pixel parity. */
#include "../src/dm2/dm2_v1_viewport_renderer.c"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    enum { STRIDE = DM2_VP_WIDTH };
    static DM2_V1_ViewportState viewport;
    static DM2_V1_WallReplayPlan walls;
    uint8_t frame[STRIDE], before_objects[STRIDE], passes[STRIDE];
    uint8_t door_pixels[STRIDE], wall_pixels[5] = {1, 1, 1, 0, 0};
    DM2_V1_StairDoorReplay doors = {passes, door_pixels, STRIDE, 1};

    memset(&viewport, 0, sizeof(viewport));
    memset(&walls, 0, sizeof(walls));
    memset(frame, 90, sizeof(frame));
    memset(before_objects, 0, sizeof(before_objects));
    memset(passes, 0, sizeof(passes));
    memset(door_pixels, 0, sizeof(door_pixels));
    viewport.framebuffer = frame;
    viewport.fb_stride = STRIDE;
    viewport.gdat_scene_colorkey = 0;
    walls.plan.panel_count = 1;
    walls.plan.panels[0].render_step = 8;
    walls.valid[0] = 1;
    walls.materials[0].pixels = wall_pixels;
    walls.materials[0].width = 5;
    walls.materials[0].height = 1;
    walls.materials[0].stride = 5;
    walls.materials[0].destination_rect = (DM2_V1_ViewportRect){0, 0, 5, 1};
    walls.materials[0].source_rect = (DM2_V1_ViewportRect){0, 0, 5, 1};

    /* The wall is nearer than the second door, but behind the first.
     * The fourth door is visible through a transparent wall pixel.
     * The fifth door is at the object's own pass and must not replay. */
    passes[0] = 12; door_pixels[0] = 40;
    passes[1] = 8;  door_pixels[1] = 41;
    passes[3] = 12; door_pixels[3] = 43;
    passes[4] = 4;  door_pixels[4] = 44;
    for (int i = 0; i < 5; ++i) before_objects[i] = (uint8_t)(20 + i);
    dm2_v1_replay_stair_doors(&viewport, &doors, 3);
    assert(frame[0] == 40 && frame[1] == 41 && frame[2] == 90 &&
           frame[3] == 43 && frame[4] == 90);
    dm2_v1_replay_nearer_walls_with_doors(&viewport, &walls, before_objects,
                                          3, 1, &doors);
    assert(frame[0] == 40 && frame[1] == 21 && frame[2] == 22 &&
           frame[3] == 43 && frame[4] == 90);
    /* A nearer object must remain in front of both surfaces. */
    memset(frame, 90, sizeof(frame));
    dm2_v1_replay_stair_doors(&viewport, &doors, 12);
    dm2_v1_replay_nearer_walls_with_doors(&viewport, &walls, before_objects,
                                          12, 1, &doors);
    assert(frame[0] == 90 && frame[1] == 90 && frame[2] == 90 &&
           frame[3] == 90 && frame[4] == 90);

    /* Cell 3 uses the center order. Display index 1 is position 4
     * (behind the door), and index 10 is position 10 (in front). */
    {
        int pass = dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(3);
        assert(pass >= 0 && pass < 20);
        viewport.squares[DM2_SQ_D1C].flags = DM2_SQF_HAS_DOOR;
        memset(passes, 0, sizeof(passes));
        passes[0] = (uint8_t)(pass + 1);
        passes[1] = (uint8_t)(pass + 2);
        door_pixels[0] = 40;
        door_pixels[1] = 41;
        dm2_v1_replay_same_pass_door_before_static(&viewport, &doors, pass, 1);
        assert(frame[0] == 40 && frame[1] == 90);
        frame[0] = 90;
        dm2_v1_replay_same_pass_door_before_static(&viewport, &doors, pass, 10);
        assert(frame[0] == 90 && frame[1] == 90);
        viewport.squares[DM2_SQ_D1C].flags = 0;
        dm2_v1_replay_same_pass_door_before_static(&viewport, &doors, pass, 1);
        assert(frame[0] == 90);

        /* Position 12 is included in the final post-door mask too. */
        frame[1] = 90;
        passes[1] = (uint8_t)(pass + 1);
        dm2_v1_replay_same_pass_door_before_static(&viewport, &doors, pass, 14);
        assert(frame[1] == 90);

        viewport.squares[DM2_SQ_D0C].flags = DM2_SQF_HAS_DOOR;
        viewport.squares[DM2_SQ_D0C].door_tile_head_valid = 1;
        viewport.squares[DM2_SQ_D0C].door_tile_head = 6;
        assert(dm2_v1_player_door_static_slot_admitted(&viewport, 20, 1));
        assert(!dm2_v1_player_door_static_slot_admitted(&viewport, 20, 10));
        assert(dm2_v1_player_door_static_slot_admitted(&viewport, 20, 14));
        viewport.squares[DM2_SQ_D0C].door_tile_head = 5;
        assert(!dm2_v1_player_door_static_slot_admitted(&viewport, 20, 14));
        passes[0] = 21;
        dm2_v1_replay_same_pass_door_before_static(&viewport, &doors, 20, 1);
        assert(frame[0] == 40);
    }
    /* A missile can occupy a slot with no item/creature event. Its
     * raster must obey both same-pass and strictly nearer door masks. */
    {
        int pass = dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(3);
        memset(frame, 90, sizeof(frame));
        memset(passes, 0, sizeof(passes));
        viewport.squares[DM2_SQ_D1C].flags = DM2_SQF_HAS_DOOR;
        passes[0] = (uint8_t)(pass + 1);
        passes[1] = (uint8_t)(pass + 2);
        door_pixels[0] = 40;
        door_pixels[1] = 41;
        dm2_v1_replay_missile_occluders(&viewport, NULL, NULL, &doors,
                                        pass, 1);
        assert(frame[0] == 40 && frame[1] == 41);
        memset(frame, 90, sizeof(frame));
        dm2_v1_replay_missile_occluders(&viewport, NULL, NULL, &doors,
                                        pass, 10);
        assert(frame[0] == 90 && frame[1] == 41);
    }
    puts("PASS: DM2 nearer door/wall pixel replay");
    return 0;
}
