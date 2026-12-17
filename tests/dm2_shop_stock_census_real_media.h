#ifndef FIRESTAFF_TEST_DM2_SHOP_STOCK_CENSUS_REAL_MEDIA_H
#define FIRESTAFF_TEST_DM2_SHOP_STOCK_CENSUS_REAL_MEDIA_H

#include "dm2_v1_boot.h"
#include "dm2_v1_asset_loader.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_skproject_core.h"
#include "dm2_v1_shop_npc_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static void dm2_v1_test_report_shop_stock_census(
    const DM2_V1_BootProfile *profile, const char *edition)
{
    const DM2_V1_DungeonData *dungeon = profile
        ? (const DM2_V1_DungeonData *)profile->dungeon_data : NULL;
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(profile);
    unsigned panels = 0u, linked = 0u, renderable = 0u;
    if (!dungeon || !loader || !dungeon->record_graph_complete) return;
    for (int map = 0; map < dungeon->level_count; ++map) {
        uint8_t graphics[16];
        int graphic_count = dm2_v1_dungeon_get_map_wall_gfx_list(
            dungeon, map, graphics, 16);
        if (graphic_count <= 0) continue;
        for (int y = 0; y < dungeon->level_heights[map]; ++y) {
            for (int x = 0; x < dungeon->level_widths[map]; ++x) {
                int walk = dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
                int budget = 256;
                while (walk != DM2_V1_RECORD_HANDLE_END &&
                       walk != DM2_V1_RECORD_HANDLE_NULL && budget-- > 0) {
                    int type = -1;
                    const uint8_t *panel = dm2_v1_dungeon_get_thing_record(
                        dungeon, (uint16_t)walk, &type, NULL, NULL);
                    if (panel && type == 3 &&
                        (dm2_v1_dungeon_read_record_u16(
                            dungeon, panel + 2) & 0x7fu) == 0x3fu) {
                        int ordinal = (dm2_v1_dungeon_read_record_u16(
                            dungeon, panel + 4) >> 12) & 15;
                        uint16_t gfx_type = 0u;
                        if (ordinal > 0 && ordinal <= graphic_count &&
                            dm2_v1_asset_load_word_value(
                                loader, DM2_GDAT_CATEGORY_WALL_GFX,
                                graphics[ordinal - 1], 0x0a, &gfx_type) &&
                            gfx_type == 2u) {
                            uint16_t w6 = dm2_v1_dungeon_read_record_u16(
                                dungeon, panel + 6);
                            uint16_t wall_w4 = dm2_v1_dungeon_read_record_u16(
                                dungeon, panel + 4);
                            int shop_x = (w6 >> 6) & 0x1f;
                            int shop_y = (w6 >> 11) & 0x1f;
                            int link = (shop_x < dungeon->level_widths[map] &&
                                shop_y < dungeon->level_heights[map])
                                ? dm2_v1_dungeon_get_first_thing(
                                    dungeon, map, shop_x, shop_y) : -1;
                            uint16_t item = 0xffffu;
                            while (link >= 0 &&
                                   link != DM2_V1_RECORD_HANDLE_END &&
                                   link != DM2_V1_RECORD_HANDLE_NULL) {
                                int db = -1;
                                const uint8_t *floor =
                                    dm2_v1_dungeon_get_thing_record(
                                        dungeon, (uint16_t)link, &db,
                                        NULL, NULL);
                                if (!floor) break;
                                if (db == 3 &&
                                    (dm2_v1_dungeon_read_record_u16(
                                        dungeon, floor + 2) & 0x7fu) == 0x30u) {
                                    item = (uint16_t)(
                                        (dm2_v1_dungeon_read_record_u16(
                                            dungeon, floor + 2) >> 7) & 0x1ffu);
                                    ++linked;
                                    break;
                                }
                                link = dm2_v1_dungeon_get_next_thing(
                                    dungeon, (uint16_t)link);
                            }
                            ++panels;
                            uint16_t mask_creature = (uint16_t)(
                                (dm2_v1_dungeon_read_record_u16(
                                    dungeon, panel + 2) >> 7) & 0x01ffu);
                            uint16_t mask_field = (uint16_t)(
                                (((dm2_v1_dungeon_read_record_u16(
                                    dungeon, panel + 4) >> 7) & 0x0fu) * 3u) +
                                0x10u);
                            DM2_V1_CreaturesItemMaskReceipt mask_receipt;
                            size_t mask_text_size = 0u;
                            const uint8_t *mask_text =
                                dm2_v1_asset_load_text_sized(
                                    loader, DM2_GDAT_CATEGORY_CREATURES,
                                    mask_creature, mask_field + 0x10u,
                                    &mask_text_size);
                            memset(&mask_receipt, 0, sizeof(mask_receipt));
                            (void)dm2_v1_query_creatures_item_mask_receipt(
                                loader,
                                mask_creature, mask_field,
                                0, &mask_receipt);
                            size_t stock_list_size = 0u;
                            const uint8_t *stock_list =
                                dm2_v1_query_gdat_entry_data_ptr(
                                    loader, DM2_GDAT_CATEGORY_WALL_GFX,
                                    graphics[ordinal - 1],
                                    DM2_GDAT_ENTRY_TYPE_RAW8, 0x13,
                                    &stock_list_size);
                            size_t stock_count = stock_list
                                ? stock_list_size / 2u : 0u;
                            DM2_V1_ShopStockSelection stock_preview;
                            memset(&stock_preview, 0, sizeof(stock_preview));
                            if (mask_receipt.accepted)
                                (void)dm2_v1_shop_select_masked_stock(
                                    stock_list, stock_count,
                                    loader->big_endian, item,
                                    mask_receipt.mask, 1, NULL, NULL,
                                    &stock_preview);
                            uint16_t item_db = 0xffffu, item_type = 0xffffu;
                            uint16_t preview_db = 0xffffu;
                            uint16_t preview_type = 0xffffu;
                            DM2_V1_SkprojectItemdbOfItemspecReceipt db_receipt;
                            DM2_V1_SkprojectItemtypeOfItemspecReceipt type_receipt;
                            DM2_V1_QueryGdatSummaryImageReceipt image;
                            DM2_V1_SkprojectItemdbOfItemspecReceipt preview_db_receipt;
                            DM2_V1_SkprojectItemtypeOfItemspecReceipt preview_type_receipt;
                            DM2_V1_QueryGdatSummaryImageReceipt preview_image;
                            if (item != 0xffffu &&
                                dm2_v1_skproject_get_itemdb_of_itemspec_actuator(
                                    item, &item_db, &db_receipt) &&
                                db_receipt.valid &&
                                dm2_v1_skproject_get_itemtype_of_itemspec_actuator(
                                    item, &item_type, &type_receipt) &&
                                type_receipt.valid &&
                                dm2_v1_query_gdat_summary_image_receipt(
                                    loader, item_db, item_type, 0, &image) &&
                                image.accepted) {
                                ++renderable;
                            }
                            int preview_has_image = stock_preview.item != 0u &&
                                stock_preview.item != 0xffffu &&
                                dm2_v1_skproject_get_itemdb_of_itemspec_actuator(
                                    stock_preview.item, &preview_db,
                                    &preview_db_receipt) &&
                                preview_db_receipt.valid &&
                                dm2_v1_skproject_get_itemtype_of_itemspec_actuator(
                                    stock_preview.item, &preview_type,
                                    &preview_type_receipt) &&
                                preview_type_receipt.valid &&
                                dm2_v1_query_gdat_summary_image_receipt(
                                    loader, preview_db, preview_type, 0,
                                    &preview_image) && preview_image.accepted;
                            printf("%s SHOP_GLASS map=%d xy=%d,%d panel=%04x gfx=%u w4=%04x stock=%03x mask=%u/%u owner=%03x field=%u text=%u/%zu list=%zu next=%03x nextimage=%u\n",
                                   edition ? edition : "DM2",
                                   map, x, y, (uint16_t)walk,
                                   graphics[ordinal - 1], wall_w4, item,
                                   mask_receipt.accepted,
                                   mask_receipt.set_bits, mask_creature,
                                   mask_field, mask_text && mask_text_size > 0u,
                                   mask_text_size, stock_count,
                                   stock_preview.item, preview_has_image);
                        }
                    }
                    walk = dm2_v1_dungeon_get_next_thing(
                        dungeon, (uint16_t)walk);
                }
            }
        }
    }
    printf("%s SHOP_GLASS census: panels=%u linked=%u renderable-stock=%u\n",
           edition ? edition : "DM2", panels, linked, renderable);
}

#endif
