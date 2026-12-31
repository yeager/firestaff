#ifndef DM2_INVENTORY_GLYPH_ORACLE_H
#define DM2_INVENTORY_GLYPH_ORACLE_H

/* Compare the live opaque character-sheet glyph against the edition's
 * own GDAT pixels and RAW4 placement, independent of the M11 glyph drawer. */
static int inventory_glyph_matches(const DM2_V1_AssetLoader *loader,
                                   const uint8_t *frame, int field,
                                   uint16_t rect_id, unsigned expected_bpp)
{
    DM2_V1_QueryGdatSummaryImageReceipt summary = {0};
    DM2_V1_GdatRaw4BlitPlacement placement = {0};
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    int width = 0, height = 0, ok = 0;
    uint8_t *pixels = NULL;
    if (!loader || !frame ||
        !dm2_v1_query_gdat_summary_image_receipt(loader,
            DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, field, &summary) ||
        !summary.accepted || summary.colors != 16u ||
        summary.metadata.bits_per_pixel != expected_bpp ||
        (expected_bpp != 4u && expected_bpp != 8u) ||
        !(pixels = dm2_v1_asset_load_image_field(loader,
            DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, field,
            &width, &height, &format)) ||
        !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
            loader, rect_id, width, height, &placement)) goto done;
    if (placement.source_x < 0 || placement.source_y < 0 ||
        placement.destination.x < 0 || placement.destination.y < 0 ||
        placement.destination.w <= 0 || placement.destination.h <= 0 ||
        placement.source_x + placement.destination.w > width ||
        placement.source_y + placement.destination.h > height ||
        placement.destination.x + placement.destination.w > 320 ||
        placement.destination.y + placement.destination.h > 200) goto done;
    for (int y = 0; y < placement.destination.h; ++y)
        for (int x = 0; x < placement.destination.w; ++x) {
            uint8_t index = pixels[(size_t)(placement.source_y + y) *
                (size_t)width + (size_t)(placement.source_x + x)];
            if ((expected_bpp == 4u && index >= 16u) ||
                frame[(size_t)(placement.destination.y + y) * 320u +
                      (size_t)(placement.destination.x + x)] !=
                    /* While the champion sheet covers the screen, the
                     * 4-bit editions show colours 0-15 as the interface
                     * colours 16-31 (m11_dm2_use_interface_colors). */
                    (expected_bpp == 8u ? index
                        : summary.palette16[index] < 16u
                            ? summary.palette16[index] + 16u
                            : summary.palette16[index])) goto done;
        }
    ok = 1;
done:
    dm2_v1_asset_free_pixels(pixels);
    return ok;
}

#endif
