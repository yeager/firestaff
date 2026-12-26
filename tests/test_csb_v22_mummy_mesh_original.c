#include "csb_v22_fmtowns_material.h"
#include "csb_v22_fmtowns_mummy_material.h"
#include "csb_v22_mummy_mesh.h"
#include "csb_v22_actor_packet.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *read_bounded(const char *path, size_t *size)
{
    FILE *file;
    long length;
    uint8_t *bytes;
    if (!path || !size || !(file = fopen(path, "rb"))) return NULL;
    if (fseek(file, 0, SEEK_END) != 0 ||
        (length = ftell(file)) <= 0 || length > 16 * 1024 * 1024 ||
        fseek(file, 0, SEEK_SET) != 0 ||
        !(bytes = (uint8_t *)malloc((size_t)length))) {
        fclose(file); return NULL;
    }
    if (fread(bytes, 1, (size_t)length, file) != (size_t)length) {
        free(bytes); fclose(file); return NULL;
    }
    fclose(file);
    *size = (size_t)length;
    return bytes;
}

static int check_edition(const char *graphics_path, const char *executable_path,
                         int counts[78])
{
    uint8_t *graphics = NULL, *executable = NULL;
    uint8_t palette[256][3];
    uint8_t rgba[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    CSB_V22_MummyMesh *mesh = NULL;
    CSB_V22_ActorPacket *packet = NULL;
    size_t graphics_size = 0, executable_size = 0;
    int aspect, width, height, quad, ok = 0;
    graphics = read_bounded(graphics_path, &graphics_size);
    executable = read_bounded(executable_path, &executable_size);
    mesh = (CSB_V22_MummyMesh *)malloc(sizeof(*mesh));
    packet = (CSB_V22_ActorPacket *)malloc(sizeof(*packet));
    if (!graphics || !executable || !mesh || !packet ||
        !csb_v22_fmtowns_base_palette_rgb6(
            executable, executable_size, 0, palette)) goto cleanup;
    for (aspect = 0; aspect < 78; ++aspect) {
        if (!(aspect < 4 ? csb_v22_fmtowns_mummy_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_MummyAspect)aspect, rgba, sizeof(rgba),
                &width, &height)
              : aspect < 6 ? csb_v22_fmtowns_rockpile_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_RockpileAspect)(aspect - 4), rgba,
                sizeof(rgba), &width, &height)
              : aspect < 8 ? csb_v22_fmtowns_screamer_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_ScreamerAspect)(aspect - 6), rgba,
                sizeof(rgba), &width, &height)
              : aspect < 10 ? csb_v22_fmtowns_ghost_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_GhostAspect)(aspect - 8), rgba,
                sizeof(rgba), &width, &height)
              : aspect < 14 ? csb_v22_fmtowns_skeleton_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_SkeletonAspect)(aspect - 10), rgba,
                sizeof(rgba), &width, &height)
              : aspect < 18 ? csb_v22_fmtowns_stone_golem_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_StoneGolemAspect)(aspect - 14), rgba,
                sizeof(rgba), &width, &height)
              : aspect < 20 ? csb_v22_fmtowns_black_flame_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_BlackFlameAspect)(aspect - 18), rgba,
                sizeof(rgba), &width, &height)
              : aspect < 24 ? csb_v22_fmtowns_couatl_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_CouatlAspect)(aspect - 20), rgba,
                sizeof(rgba), &width, &height)
              : aspect < 28 ? csb_v22_fmtowns_vexirk_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_VexirkAspect)(aspect - 24), rgba,
                sizeof(rgba), &width, &height)
              : aspect < 32 ? csb_v22_fmtowns_magenta_worm_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_MagentaWormAspect)(aspect - 28), rgba,
                sizeof(rgba), &width, &height)
              : aspect < 36 ? csb_v22_fmtowns_trolin_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_TrolinAspect)(aspect - 32), rgba,
                sizeof(rgba), &width, &height)
              : aspect < 40 ? csb_v22_fmtowns_giant_wasp_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_GiantWaspAspect)(aspect - 36), rgba,
                sizeof(rgba), &width, &height)
              : aspect < 44 ? csb_v22_fmtowns_animated_armour_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_AnimatedArmourAspect)(aspect - 40), rgba,
                sizeof(rgba), &width, &height)
              : aspect < 46 ? csb_v22_fmtowns_water_elemental_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_WaterElementalAspect)(aspect - 44), rgba,
                sizeof(rgba), &width, &height)
              : aspect < 50 ? csb_v22_fmtowns_oitu_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_OituAspect)(aspect - 46), rgba,
                sizeof(rgba), &width, &height)
              : aspect < 54 ? csb_v22_fmtowns_demon_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_DemonAspect)(aspect - 50), rgba,
                sizeof(rgba), &width, &height)
              : aspect < 58 ? csb_v22_fmtowns_lord_chaos_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_LordChaosAspect)(aspect - 54), rgba,
                sizeof(rgba), &width, &height)
              : aspect < 62 ? csb_v22_fmtowns_red_dragon_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_RedDragonAspect)(aspect - 58), rgba,
                sizeof(rgba), &width, &height)
              : aspect < 63 ? csb_v22_fmtowns_grey_lord_aspect_build(
                graphics, graphics_size, palette,
                CSB_V22_F31_GREY_LORD_FRONT, rgba,
                sizeof(rgba), &width, &height)
              : aspect < 67 ? csb_v22_fmtowns_giant_scorpion_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_GiantScorpionAspect)(aspect - 63), rgba,
                sizeof(rgba), &width, &height)
              : aspect < 69 ? csb_v22_fmtowns_swamp_slime_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_SwampSlimeAspect)(aspect - 67), rgba,
                sizeof(rgba), &width, &height)
              : aspect < 72 ? csb_v22_fmtowns_giggler_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_GigglerAspect)(aspect - 69), rgba,
                sizeof(rgba), &width, &height)
              : aspect < 74 ? csb_v22_fmtowns_wizard_eye_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_WizardEyeAspect)(aspect - 72), rgba,
                sizeof(rgba), &width, &height)
              : csb_v22_fmtowns_pain_rat_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_PainRatAspect)(aspect - 74), rgba,
                sizeof(rgba), &width, &height)) ||
            !csb_v22_mummy_mesh_build(
                rgba, (size_t)width * height * 4u, width, height, mesh) ||
            mesh->quad_count < 10 ||
            mesh->quad_count > CSB_V22_MUMMY_MESH_MAX_QUADS ||
            !csb_v22_actor_packet_from_mummy(
                mesh, 0.25f, -1.5f, packet) ||
            packet->vertex_count != mesh->quad_count * 6)
            goto cleanup;
        counts[aspect] = mesh->quad_count;
        for (quad = 0; quad < mesh->quad_count; ++quad) {
            const CSB_V22_MummyMeshQuad *q = &mesh->quads[quad];
            float ax = q->vertices[1].x - q->vertices[0].x;
            float ay = q->vertices[1].y - q->vertices[0].y;
            float az = q->vertices[1].z - q->vertices[0].z;
            float bx = q->vertices[2].x - q->vertices[0].x;
            float by = q->vertices[2].y - q->vertices[0].y;
            float bz = q->vertices[2].z - q->vertices[0].z;
            float dot = (ay*bz-az*by)*q->normal[0] +
                        (az*bx-ax*bz)*q->normal[1] +
                        (ax*by-ay*bx)*q->normal[2];
            if (!isfinite(dot) || dot <= 0.0f) goto cleanup;
            if (quad >= 2) {
                int x = (int)(q->vertices[0].u * width);
                int y = (int)(q->vertices[0].v * height);
                if (x < 0 || x >= width || y < 0 || y >= height ||
                    rgba[((size_t)y * width + x) * 4u + 3u] != 255u)
                    goto cleanup;
            }
        }
        if (!csb_v22_creature_volume_mesh_build(
                rgba, (size_t)width * height * 4u, width, height, mesh) ||
            mesh->quad_count < 2 ||
            !csb_v22_actor_packet_from_mummy(
                mesh, 0.25f, -1.5f, packet) ||
            packet->vertex_count != mesh->quad_count * 6) goto cleanup;
        {
            int sloped = 0;
            for (quad = 0; quad < mesh->quad_count; ++quad) {
                const CSB_V22_MummyMeshQuad *q = &mesh->quads[quad];
                float length = q->normal[0]*q->normal[0] +
                               q->normal[1]*q->normal[1] +
                               q->normal[2]*q->normal[2];
                if (!isfinite(length) || fabsf(length - 1.0f) > 0.001f)
                    goto cleanup;
                sloped += fabsf(q->normal[0]) > 0.01f ||
                          fabsf(q->normal[1]) > 0.01f;
            }
            if (!sloped) goto cleanup;
        }
        memset(mesh, 0xa5, sizeof(*mesh));
        {
            CSB_V22_MummyMesh *saved =
                (CSB_V22_MummyMesh *)malloc(sizeof(*mesh));
            if (!saved) goto cleanup;
            memcpy(saved, mesh, sizeof(*saved));
            if (csb_v22_mummy_mesh_build(rgba, 1u, width, height, mesh) ||
                memcmp(saved, mesh, sizeof(*saved)) != 0) {
                free(saved); goto cleanup;
            }
            free(saved);
        }
    }
    ok = 1;
cleanup:
    free(mesh); free(packet); free(graphics); free(executable);
    return ok;
}

int main(int argc, char **argv)
{
    int english[78], japanese[78];
    if (argc != 5 || !check_edition(argv[1], argv[2], english) ||
        !check_edition(argv[3], argv[4], japanese) ||
        english[8] != 220 || english[9] != 752 ||
        japanese[8] != 220 || japanese[9] != 752) {
        fputs("FAIL: CSB V2.2 original creature silhouette mesh\n", stderr);
        return 1;
    }
    printf("CSB V2.2 creature mesh quads: Mummy EN=%d/%d/%d/%d JP=%d/%d/%d/%d Rockpile EN=%d/%d JP=%d/%d Screamer EN=%d/%d JP=%d/%d Ghost EN=%d/%d JP=%d/%d Skeleton EN=%d/%d/%d/%d JP=%d/%d/%d/%d Golem EN=%d/%d/%d/%d JP=%d/%d/%d/%d Flame EN=%d/%d JP=%d/%d Couatl EN=%d/%d/%d/%d JP=%d/%d/%d/%d Vexirk EN=%d/%d/%d/%d JP=%d/%d/%d/%d Worm EN=%d/%d/%d/%d JP=%d/%d/%d/%d Trolin EN=%d/%d/%d/%d JP=%d/%d/%d/%d Wasp EN=%d/%d/%d/%d JP=%d/%d/%d/%d Armour EN=%d/%d/%d/%d JP=%d/%d/%d/%d Water EN=%d/%d JP=%d/%d\n",
           english[0],english[1],english[2],english[3],
           japanese[0],japanese[1],japanese[2],japanese[3],
           english[4],english[5],japanese[4],japanese[5],
           english[6],english[7],japanese[6],japanese[7],
           english[8],english[9],japanese[8],japanese[9],
           english[10],english[11],english[12],english[13],
           japanese[10],japanese[11],japanese[12],japanese[13],
           english[14],english[15],english[16],english[17],
           japanese[14],japanese[15],japanese[16],japanese[17],
           english[18],english[19],japanese[18],japanese[19],
           english[20],english[21],english[22],english[23],
           japanese[20],japanese[21],japanese[22],japanese[23],
           english[24],english[25],english[26],english[27],
           japanese[24],japanese[25],japanese[26],japanese[27],
           english[28],english[29],english[30],english[31],
           japanese[28],japanese[29],japanese[30],japanese[31],
           english[32],english[33],english[34],english[35],
           japanese[32],japanese[33],japanese[34],japanese[35],
           english[36],english[37],english[38],english[39],
           japanese[36],japanese[37],japanese[38],japanese[39],
           english[40],english[41],english[42],english[43],
           japanese[40],japanese[41],japanese[42],japanese[43],
           english[44],english[45],japanese[44],japanese[45]);
    printf("CSB V2.2 Oitu mesh quads: EN=%d/%d/%d/%d JP=%d/%d/%d/%d\n",
           english[46], english[47], english[48], english[49],
           japanese[46], japanese[47], japanese[48], japanese[49]);
    printf("CSB V2.2 Demon mesh quads: EN=%d/%d/%d/%d JP=%d/%d/%d/%d\n",
           english[50], english[51], english[52], english[53],
           japanese[50], japanese[51], japanese[52], japanese[53]);
    printf("CSB V2.2 Lord Chaos mesh quads: EN=%d/%d/%d/%d JP=%d/%d/%d/%d\n",
           english[54], english[55], english[56], english[57],
           japanese[54], japanese[55], japanese[56], japanese[57]);
    printf("CSB V2.2 Red Dragon mesh quads: EN=%d/%d/%d/%d JP=%d/%d/%d/%d\n",
           english[58], english[59], english[60], english[61],
           japanese[58], japanese[59], japanese[60], japanese[61]);
    printf("CSB V2.2 Grey Lord mesh quads: EN=%d JP=%d\n",
           english[62], japanese[62]);
    printf("CSB V2.2 Giant Scorpion mesh quads: EN=%d/%d/%d/%d JP=%d/%d/%d/%d\n",
           english[63], english[64], english[65], english[66],
           japanese[63], japanese[64], japanese[65], japanese[66]);
    printf("CSB V2.2 Swamp Slime mesh quads: EN=%d/%d JP=%d/%d\n",
           english[67], english[68], japanese[67], japanese[68]);
    printf("CSB V2.2 Giggler mesh quads: EN=%d/%d/%d JP=%d/%d/%d\n",
           english[69], english[70], english[71],
           japanese[69], japanese[70], japanese[71]);
    printf("CSB V2.2 Wizard Eye mesh quads: EN=%d/%d JP=%d/%d\n",
           english[72], english[73], japanese[72], japanese[73]);
    printf("CSB V2.2 Pain Rat mesh quads: EN=%d/%d/%d/%d JP=%d/%d/%d/%d\n",
           english[74], english[75], english[76], english[77],
           japanese[74], japanese[75], japanese[76], japanese[77]);
    return 0;
}
