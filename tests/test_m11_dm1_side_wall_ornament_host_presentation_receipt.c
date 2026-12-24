#include "m11_game_view.h"
#include "asset_find_by_hash.h"
#include "render_sdl_m11.h"
#include "asset_status_m12.h"
#include "memory_combat_pc34_compat.h"
#include "vga_palette_pc34_compat.h"
#include "dm1_v1_atari_st_graphics_dat.h"
#include "dm1_v1_legacy_graphics_dat.h"
#include "dm1_v1_viewport_floor_ceiling_items_pc34_compat.h"
#include "dm1_modern_scene.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int check_original_legacy_materials(M11_GameViewState* state, const char* edition);

/* Independent MEDIA009 F0115 original-M558 oracle. These are isolated
 * material parameters; the second check below walks the untouched world. */
static int check_original_native_objects(M11_GameViewState* state, const char* edition)
{
    static const int objects[][2] = {{10,1},{5,0},{8,0},{9,0},{10,51}};
    static const unsigned char shifts[16][2] = {
        {2,5},{0,6},{5,7},{3,0},{7,1},{1,2},{6,3},{3,3},
        {5,5},{2,6},{7,7},{1,0},{3,1},{6,2},{1,3},{5,3}};
    static const signed char values[3][8] = {
        {0,1,2,3,0,-3,-2,-1},{0,1,1,2,0,-2,-1,-1},{0,1,1,1,0,-1,-1,-1}};
    unsigned char raw[4720], actual[64000], expected[64000];
    size_t length = 0;
    int cases = 0;
    if (state->assetLoader.atariStDm1) {
        DM1_V1_AtariStGraphicsDat dat;
        if (!dm1_v1_atari_st_graphics_open(state->assetLoader.atariStData,
                (size_t)state->assetLoader.atariStDataSize,&dat)) return 0;
        int count = dm1_v1_atari_st_graphics_read(&dat,558,raw,sizeof(raw));
        if (count != (int)sizeof(raw)) return 0;
        length = (size_t)count;
    } else if (!dm1_v1_legacy_graphics_read_raw(state->assetLoader.legacyData,
        (size_t)state->assetLoader.legacyDataSize,1,558,raw,sizeof(raw),&length)) return 0;
    if (length != sizeof(raw)) return 0;
    for (int projectile = 0; projectile < 2; ++projectile)
    for (unsigned object=0; object<sizeof(objects)/sizeof(objects[0]); ++object)
    for (int square=0; square<10; ++square)
    for (int cell=0; cell<5; ++cell)
    for (int parity=0; parity<2; ++parity) {
        if (projectile && cell == 4) continue;
        const int aspectIndex=dm1_item_aspect_index(objects[object][0],objects[object][1]);
        const unsigned char* aspect=raw+1642+aspectIndex*6;
        const unsigned char* xy=raw+1156+(((projectile ? 0 : aspect[5])*10+square)*5+cell)*2;
        const int forward=square==9?0:3-square/3;
        const int side=square%3==1?-1:square%3==2?1:0;
        const int alcove=!projectile && cell==4;
        const int alt=alcove && square%3==0 && (aspect[4]&16);
        const int graphic=360+aspect[0]+(alt!=0);
        const int pile=(alcove?2:0)+parity*8;
        const M11_AssetSlot* slot=M11_AssetLoader_Load(&state->assetLoader,(unsigned)graphic);
        int width=aspect[2],height=aspect[3],set=0,padding=0;
        int flip=(aspect[4]&1) && !alt &&
            (square%3==2 || (square%3==0 && (cell==1 || cell==2)));
        const unsigned char* palette=NULL;
        if (!slot || !slot->pixels || slot->width!=width*2 || slot->height!=height) return 0;
        if (!(square==9 || (square>=6 && cell>=2))) {
            int scale=square>=6 || (square>=3 && cell>=2)?20:16;
            width=(width*scale+scale/2)/32;
            height=(height*scale+scale/2)/32;
            set=scale==20?1:2;
            palette=raw+(scale==20?1534:1518);
            if (flip) padding=(7-((width-1)&7))*2;
        }
        memset(actual,17,sizeof(actual));
        memset(expected,17,sizeof(expected));
        if (projectile ? xy[0] != 0 : xy[1] != 0) {
            int center=xy[0]+(projectile ? 0 : values[set][shifts[pile][0]]);
            int bottom=projectile ? 47 : xy[1]+values[set][shifts[pile][1]];
            int top=bottom-height+1,left=center-width+1,right=center+width;
            if (left<0) left=0;
            if (right>223) right=223;
            if (bottom>135) bottom=135;
            int sourceX=left?padding:width-center-1;
            unsigned xs=((unsigned)slot->width*1024u/(unsigned)(width*2))*64u;
            unsigned ys=((unsigned)slot->height*1024u/(unsigned)height)*64u;
            for (int y=top;y<=bottom;++y) for(int x=left;x<=right;++x) {
                int sx=sourceX+x-left;
                if(flip)sx=((width+7)&~7)*2-1-sx;
                if(sx<0||sx>=width*2||y<0)continue;
                unsigned u=(xs/2+32767+(unsigned)sx*xs)>>16;
                unsigned v=(ys/2+32767+(unsigned)(y-top)*ys)>>16;
                if(u>=slot->width||v>=slot->height)return 0;
                unsigned char color=slot->pixels[v*slot->width+u];
                if(palette)color=palette[color&15]/10;
                if(color!=10)expected[(33+y)*320+x]=color;
            }
        }
        if (projectile) {
            M11_Dm1FloorItemHostPresentationReceipt floorBefore, floorAfter;
            M11_Dm1FloorItemHostPresentationReceipt alcoveBefore, alcoveAfter;
            M11_GameView_GetDm1FloorItemHostPresentationReceipt(&floorBefore);
            M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(&alcoveBefore);
            (void)M11_GameView_ProbeDrawDm1Media009Projectile(state, actual,
                320, 200, aspectIndex, cell, forward, side);
            M11_GameView_GetDm1FloorItemHostPresentationReceipt(&floorAfter);
            M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(&alcoveAfter);
            if (memcmp(&floorBefore, &floorAfter, sizeof(floorBefore)) ||
                memcmp(&alcoveBefore, &alcoveAfter, sizeof(alcoveBefore))) return 0;
        } else {
            (void)M11_GameView_ProbeDrawDm1Media009Object(state,actual,320,200,
                objects[object][0],objects[object][1],alcove?2:cell,pile,forward,side,alcove);
        }
        if(memcmp(actual,expected,sizeof(actual))) {
            fprintf(stderr,"FAIL: original %s F0115 object%d square%d cell%d parity%d graphic%d projectile%d\n",
                edition,object,square,cell,parity,graphic,projectile);return 0;
        }
        ++cases;
    }
    printf("PASS: original %s F0115 %d full-raster floor/alcove/projectile cases, native M558 positions/palettes/flip/C10\n",edition,cases);
    return 1;
}

/* Independent original M558 G0191/G0195/G0206, including the native
 * STARTUP2 footprints family. No replacement game map or image is supplied. */
static int check_original_native_floor_ornaments(M11_GameViewState* state, const char* edition)
{
    unsigned char raw[4720], actual[64000], expected[64000];
    size_t length = 0;
    int cases = 0;
    if (state->assetLoader.atariStDm1) {
        DM1_V1_AtariStGraphicsDat dat;
        if (!dm1_v1_atari_st_graphics_open(state->assetLoader.atariStData,
                (size_t)state->assetLoader.atariStDataSize,&dat)) return 0;
        int count = dm1_v1_atari_st_graphics_read(&dat,558,raw,sizeof(raw));
        if (count != (int)sizeof(raw)) return 0;
        length = (size_t)count;
    } else if (!dm1_v1_legacy_graphics_read_raw(state->assetLoader.legacyData,
        (size_t)state->assetLoader.legacyDataSize,1,558,raw,sizeof(raw),&length)) return 0;
    if (length != sizeof(raw)) return 0;
    for (int ornament=0;ornament<10;++ornament)
    for (int view=0;view<9;++view)
    for (int parity=0;parity<2;++parity) {
        int global=ornament==9?15:ornament;
        int set=global==15?1:raw[3136+global];
        int graphic=(global==15?241:247+global*6)+raw[3212+view];
        const unsigned char* coordinate=raw+2248+(set*9+view)*6;
        const M11_AssetSlot* slot=M11_AssetLoader_Load(&state->assetLoader,(unsigned)graphic);
        int flip=view%3==2 || (global==15&&view%3==1&&parity);
        if(!slot||!slot->pixels||slot->width!=coordinate[4]*2||
           slot->height!=coordinate[5])return 0;
        memset(actual,17,sizeof(actual));memset(expected,17,sizeof(expected));
        for(int y=coordinate[2];y<=coordinate[3];++y)
        for(int x=coordinate[0];x<=coordinate[1];++x) {
            int sx=x-coordinate[0],sy=y-coordinate[2];
            if(flip)sx=slot->width-1-sx;
            if(sx<0||sx>=slot->width||sy<0||sy>=slot->height)return 0;
            unsigned char color=slot->pixels[sy*slot->width+sx];
            if(color!=10)expected[(33+y)*320+x]=color;
        }
        if(!M11_GameView_ProbeDrawDm1Media009FloorOrnament(state,actual,320,200,
                global,view,parity)||memcmp(actual,expected,sizeof(actual))) {
            fprintf(stderr,"FAIL: original %s F0108 global%d view%d parity%d graphic%d\n",
                edition,global,view,parity,graphic);return 0;
        }
        ++cases;
    }
    printf("PASS: original %s F0108 %d full-raster ornament/footprints cases, native G0191/G0195/G0206/C10\n",edition,cases);
    return 1;
}

/* Real C127 recruitment and WATER pickup/throw. The compact strings encode
 * the existing original Hall route, not assigned party coordinates or things. */
/* MEDIA009 F0107 frame/scaled-source oracle, consuming the selected
 * original M558 rather than PC C696 or production coordinate helpers. */
static int native_wall_oracle(M11_GameViewState* state, const unsigned char raw[4720],
    int global, int view, unsigned char expected[64000], int* outGraphic)
{
    const int set = raw[3146 + global];
    const int side = view == 0 || view == 1 || view == 5 || view == 6 || view == 10 || view == 11;
    const int flip = view == 1 || view == 6 || view == 11;
    const int graphic = 121 + global * 2 + !side;
    const unsigned char* target;
    const unsigned char* source;
    const unsigned char* palette = view < 5 ? raw + 3106 : view < 10 ? raw + 3090 : NULL;
    const M11_AssetSlot* slot = M11_AssetLoader_Load(&state->assetLoader, (unsigned)graphic);
    int scaledWidth, scaledHeight, sourceX = 0, sourceWidth, sourceHeight;
    if (set >= 8 || view < 0 || view >= 13 || !slot || !slot->pixels) return 0;
    target = raw + 2410 + (set * 13 + view) * 6;
    source = raw + 2410 + (set * 13 + (side ? (flip ? 11 : 10) : 12)) * 6;
    sourceWidth = source[4] * 2;
    sourceHeight = source[5];
    scaledWidth = sourceWidth;
    scaledHeight = sourceHeight;
    if (view < 10) {
        const unsigned char* sizing = raw + 2410 + (set * 13 + (view == 7 || view == 9 ? 8 : view)) * 6;
        scaledWidth = sizing[1] - sizing[0] + 1;
        scaledHeight = target[5];
        if (flip) sourceX = 15 - ((scaledWidth - 1) & 15);
        else if (view == 7) sourceX = scaledWidth - (target[1] - target[0] + 1);
    }
    if (scaledWidth <= 0 || scaledHeight <= 0 || !sourceWidth || !sourceHeight ||
        slot->width > sourceWidth || slot->height < sourceHeight) return 0;
    for (int y = 0; y <= target[3] - target[2]; ++y)
    for (int x = 0; x <= target[1] - target[0]; ++x) {
        int sx = sourceX + x;
        unsigned int u, v;
        unsigned char color;
        const int dx = target[0] + x, dy = target[2] + y;
        if (flip) sx = (view < 10 ? (scaledWidth + 15) & ~15 : sourceWidth) - 1 - sx;
        if (sx < 0 || sx >= scaledWidth || y >= scaledHeight) continue;
        if (view < 10) {
            const unsigned int xs = ((unsigned int)sourceWidth * 1024 / (unsigned int)scaledWidth) * 64;
            const unsigned int ys = ((unsigned int)sourceHeight * 1024 / (unsigned int)scaledHeight) * 64;
            u = (xs / 2 + 32767u + (unsigned int)sx * xs) >> 16;
            v = (ys / 2 + 32767u + (unsigned int)y * ys) >> 16;
        } else { u = (unsigned int)sx; v = (unsigned int)y; }
        if (u >= (unsigned int)sourceWidth || v >= (unsigned int)sourceHeight) return 0;
        color = u < slot->width ? slot->pixels[v * slot->width + u] : 0;
        if (palette) color = palette[color & 15] / 10;
        if (color != 10 && dx < 224 && dy < 136) expected[(33 + dy) * 320 + dx] = color;
    }
    *outGraphic = graphic;
    return 1;
}

static int check_original_native_wall_ornaments(M11_GameViewState* state, const char* edition)
{
    static const int globals[] = {0,1,4,11,38,40,43,56};
    unsigned char raw[4720], actual[64000], expected[64000];
    size_t length = 0;
    int cases = 0;
    if (state->assetLoader.atariStDm1) {
        DM1_V1_AtariStGraphicsDat dat;
        if (!dm1_v1_atari_st_graphics_open(state->assetLoader.atariStData,
                (size_t)state->assetLoader.atariStDataSize, &dat) ||
            dm1_v1_atari_st_graphics_read(&dat, 558, raw, sizeof(raw)) != (int)sizeof(raw)) return 0;
        length = sizeof(raw);
    } else if (!dm1_v1_legacy_graphics_read_raw(state->assetLoader.legacyData,
        (size_t)state->assetLoader.legacyDataSize, 1, 558, raw, sizeof(raw), &length)) return 0;
    if (length != sizeof(raw)) return 0;
    for (size_t i = 0; i < sizeof(globals) / sizeof(globals[0]); ++i)
    for (int view = 0; view < 13; ++view) {
        M11_Dm1WallOrnamentHostPresentationReceipt receipt;
        int graphic;
        memset(actual, 0x55, sizeof(actual)); memset(expected, 0x55, sizeof(expected));
        if (!native_wall_oracle(state, raw, globals[i], view, expected, &graphic) ||
            !M11_GameView_ProbeDrawDm1WallOrnamentAt(state, actual, 320, 200, globals[i], view)) {
            fprintf(stderr, "%s native F0107 unavailable global%d view%d\n", edition, globals[i], view);
            return 0;
        }
        M11_GameView_GetDm1WallOrnamentHostPresentationReceipt(&receipt);
        if (!receipt.valid || receipt.graphicIndex != graphic || receipt.viewWallIndex != view) {
            fprintf(stderr, "%s native F0107 receipt global%d view%d valid%d graphic%d expected%d receiptView%d\n",
                edition, globals[i], view, receipt.valid, receipt.graphicIndex, graphic, receipt.viewWallIndex);
            return 0;
        }
        for (size_t pixel = 0; pixel < sizeof(actual); ++pixel) if (actual[pixel] != expected[pixel]) {
            fprintf(stderr, "%s native F0107 global%d view%d pixel%zu,%zu got%u expected%u\n",
                edition, globals[i], view, pixel % 320, pixel / 320, actual[pixel], expected[pixel]);
            return 0;
        }
        ++cases;
    }
    for (int view = 13; view < 15; ++view) {
        M11_Dm1WallOrnamentHostPresentationReceipt receipt;
        memset(actual, 0x55, sizeof(actual));
        if (M11_GameView_ProbeDrawDm1WallOrnamentAt(state, actual, 320, 200, 38, view)) return 0;
        M11_GameView_GetDm1WallOrnamentHostPresentationReceipt(&receipt);
        if (receipt.valid) { fprintf(stderr, "%s unsupported native outer%d retains receipt global%d view%d\n", edition, view, receipt.globalOrnamentIndex, receipt.viewWallIndex); return 0; }
        for (size_t pixel = 0; pixel < sizeof(actual); ++pixel) if (actual[pixel] != 0x55) return 0;
    }
    printf("PASS: original %s F0107 %d full-raster native G0194/G0205/121-bank views and unsupported outer views\n", edition, cases);
    return 1;
}

static int replay_native_cast_route(M11_GameViewState* state, const char* route)
{
    for (size_t i = 0; route[i]; ++i) {
        M12_MenuInput input = route[i] == 'U' ? M12_MENU_INPUT_UP :
            route[i] == 'D' ? M12_MENU_INPUT_DOWN :
            route[i] == 'L' ? M12_MENU_INPUT_STRAFE_LEFT : M12_MENU_INPUT_TURN_RIGHT;
        if (M11_GameView_HandleInput(state, input) == M11_GAME_INPUT_IGNORED) return 0;
        for (int tick = 0; tick < 5; ++tick) M11_GameView_AdvanceIdleTick(state);
    }
    return 1;
}

static int check_original_native_cast(const M11_GameLaunchSpec* spec, const char* edition)
{
    M11_GameViewState* state = calloc(1, sizeof(*state));
    M11_Dm1ProjectileHostPresentationReceipt receipt = {0};
    unsigned char framebuffer[64000];
    const M11_AssetSlot* water;
    int ok = 0, opaque = 0, projectileClick, tickBeforeThrow;
    if (!state) return 0;
    M11_GameView_Init(state);
    if (!M11_GameView_Start(state, spec) || state->world.party.championCount ||
        !replay_native_cast_route(state, "UUUUULLLDDDDDLLULLULLLLLDLRR") ||
        state->world.party.mapX != 14 || state->world.party.mapY != 3 ||
        state->world.party.direction != 0 ||
        M11_GameView_HandlePointerButton(state, 112, 83, M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_IGNORED ||
        !state->candidateMirrorPanelActive || state->candidateMirrorOrdinal != 5 ||
        M11_GameView_HandlePointerButton(state, 130, 115, M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_IGNORED ||
        state->world.party.championCount != 1 ||
        !replay_native_cast_route(state, "DLLLDDDLLDDLLLLLDDDDDD") ||
        state->world.party.mapIndex != 0 || state->world.party.mapX != 4 ||
        state->world.party.mapY != 15 || state->world.party.direction != 0) goto done;
    M11_GameView_Draw(state, framebuffer, 320, 200);
    if (M11_GameView_HandlePointerButton(state, 66, 160, M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_IGNORED ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state) != 0x280bu) goto done;
    tickBeforeThrow = (int)state->world.gameTick;
    projectileClick = M11_GameView_HandlePointerButton(
        state, 80, 80, M11_DM1_MOUSE_MASK_LEFT);
    if (state->assetLoader.atariStDm1 &&
        state->world.things->projectileCount == 0) {
        if (projectileClick != M11_GAME_INPUT_REDRAW ||
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state) != THING_NONE ||
            state->world.things->thingCounts[THING_TYPE_PROJECTILE] != 0 ||
            state->world.things->projectiles ||
            state->world.things->rawThingData[THING_TYPE_PROJECTILE] ||
            state->world.projectiles.count != 0 ||
            state->world.projectileDisabledMovementTicks != 4 ||
            state->world.lastProjectileDisabledMovementDirection !=
                state->world.party.direction ||
            state->world.gameTick != (unsigned int)tickBeforeThrow) goto done;
        printf("PASS: original %s F0328 accepts leader-hand WATER0x280b; S12E zero G0236/base C14 makes F0212 silently omit projectile, publish G0311/G0312, and not tick\n",
            edition);
        ok = 1;
        goto done;
    }
    if (projectileClick == M11_GAME_INPUT_IGNORED ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state) != THING_NONE ||
        state->world.projectiles.count != 1) goto done;
    {
        const struct ProjectileInstance_Compat* projectile = &state->world.projectiles.entries[0];
        if (projectile->slotIndex != 0 || projectile->reserved1 != 0x280b ||
            projectile->mapIndex != 0 || projectile->mapX != 4 || projectile->mapY != 14 ||
            projectile->cell != 3 || projectile->direction != 0) goto done;
    }
    M11_GameView_Draw(state, framebuffer, 320, 200);
    M11_GameView_GetDm1ProjectileHostPresentationReceipt(&receipt);
    /* Original M558 aspect6={7,16,24,13,0,0}; G0218 set0/D1C/cell3
     * supplies X76. F0115:5893-5900 substitutes Y47, without pile shifts. */
    if (!receipt.valid || !receipt.projectileLane || !receipt.objectMaterial ||
        receipt.graphicsId != 367 || receipt.objectAspectIndex != 6 ||
        receipt.transparentColor != 10 || receipt.sourceZoneRow != -1 ||
        receipt.destinationX != 53 || receipt.destinationY != 68 ||
        receipt.destinationW != 48 || receipt.destinationH != 13 ||
        receipt.assetWidth != 48 || receipt.assetHeight != 13) goto done;
    water = M11_AssetLoader_Load(&state->assetLoader, 367);
    if (!water || !water->pixels || water->width != 48 || water->height != 13) goto done;
    {
        /* Source DATA.C row0. Amiga expands native RGB4 directly; Atari
         * uses the corresponding RGB3 nibbles through its RGB6 DAC bridge.
         * Atari's existing shared F0097 transport tags bank1, whose palette
         * duplicates its native row; this does not claim Atari hardware banks. */
        static const unsigned short rgb4[16] = {0x000,0x666,0x888,0x620,
            0x0cc,0x840,0x080,0x0c0,0xf00,0xfa0,0xc86,0xff0,0x444,0xaaa,0x00f,0xfff};
        uint8_t rgb8[256][3];
        if (M11_GameView_GetDungeonPaletteIndex(state) != 0 ||
            !M11_Render_CopyIndexedPaletteRgb8(rgb8)) goto done;
        for (int color = 0; color < 16; ++color) for (int channel = 0; channel < 3; ++channel) {
            const unsigned int nibble = (rgb4[color] >> (8 - channel * 4)) & 15;
            const unsigned int dac = (nibble >> 1) * 9;
            const unsigned char expected = state->assetLoader.atariStDm1
                ? (unsigned char)((dac << 2) | (dac >> 4)) : (unsigned char)(nibble * 17);
            if (rgb8[color + 16][channel] != expected) goto done;
        }
    }
    for (int y = 0; y < 13; ++y) for (int x = 0; x < 48; ++x) {
        const unsigned char pixel = water->pixels[y * 48 + x];
        const int bank = 1;
        if (pixel == 10) continue;
        if (framebuffer[(68 + y) * 320 + 53 + x] != (unsigned char)((bank << 4) | pixel)) {
            fprintf(stderr, "%s native cast pixel%d,%d got%u expected%u bank%d\n", edition, x, y, framebuffer[(68 + y) * 320 + 53 + x], (bank << 4) | pixel, bank);
            goto done;
        }
        ++opaque;
    }
    if (!opaque) goto done;
    {
        static const int floorGlobals[4]={2,8,6,1};
        static const int wallGlobals[10]={4,33,34,6,2,59,38,46,36,43};
        const M11_AssetSlot* puddle=M11_AssetLoader_Load(&state->assetLoader,300);
        int puddlePixels=0;
        if(!state->ornamentCacheLoaded[0]||!puddle||!puddle->pixels||
           puddle->width!=64||puddle->height!=25)goto done;
        for(int i=0;i<4;++i)if(state->floorOrnamentIndices[0][i]!=floorGlobals[i])goto done;
        for(int i=0;i<10;++i)if(state->wallOrnamentIndices[0][i]!=wallGlobals[i])goto done;
        /* Original F0108 D1C puddle: the previous compressed-metadata /
         * PC-bank route accidentally drew creature498 in this rectangle. */
        for(int y=0;y<25;++y)for(int x=0;x<64;++x) {
            unsigned char color=puddle->pixels[y*64+x];
            if(color==10)continue;
            if(framebuffer[(125+y)*320+80+x]!=(unsigned char)(16|color))goto done;
            ++puddlePixels;
        }
        if(!puddlePixels)goto done;
        printf("PASS: original %s actual F0108 D1C puddle300 at80,125; %d opaque native pixels and same-owner map ornament lists\n",
            edition,puddlePixels);
    }
    {
        unsigned char raw[4720], expectedWall[64000];
        size_t length = 0;
        int graphic, wallPixels = 0;
        M11_Dm1WallOrnamentHostPresentationReceipt wall;
        if (state->assetLoader.atariStDm1) {
            DM1_V1_AtariStGraphicsDat dat;
            if (!dm1_v1_atari_st_graphics_open(state->assetLoader.atariStData,
                    (size_t)state->assetLoader.atariStDataSize, &dat) ||
                dm1_v1_atari_st_graphics_read(&dat, 558, raw, sizeof(raw)) != (int)sizeof(raw)) goto done;
            length = sizeof(raw);
        } else if (!dm1_v1_legacy_graphics_read_raw(state->assetLoader.legacyData,
            (size_t)state->assetLoader.legacyDataSize, 1, 558, raw, sizeof(raw), &length)) goto done;
        memset(expectedWall, 0x55, sizeof(expectedWall));
        if (length != sizeof(raw) || !native_wall_oracle(state, raw, 38, 10, expectedWall, &graphic) ||
            graphic != 197 || state->world.gameTick != 301) goto done;
        M11_GameView_GetDm1WallOrnamentHostPresentationReceipt(&wall);
        if (!wall.valid || wall.globalOrnamentIndex != 38 || wall.viewWallIndex != 10 ||
            wall.graphicIndex != 197 || wall.width != 32 || wall.height != 48) {
            fprintf(stderr, "%s native live torchholder receipt global%d view%d graphic%d %dx%d\n",
                edition, wall.globalOrnamentIndex, wall.viewWallIndex, wall.graphicIndex, wall.width, wall.height);
            goto done;
        }
        for (size_t i = 0; i < sizeof(framebuffer); ++i) {
            if (expectedWall[i] == 0x55) continue;
            if (framebuffer[i] != (unsigned char)(16 | expectedWall[i])) {
                fprintf(stderr, "%s native live torchholder197 pixel%zu,%zu got%u expected%u\n",
                    edition, i % 320, i / 320, framebuffer[i], 16 | expectedWall[i]);
                goto done;
            }
            ++wallPixels;
        }
        if (!wallPixels) goto done;
        printf("PASS: original %s actual HoC(4,15,N) tick301 torchholder197 32x48, %d opaque native pixels\n",
            edition, wallPixels);
    }
    printf("PASS: original %s C127 recruitment, WATER0x280b pickup and live C14slot0 cast at tick%u; native367 48x13@(53,68), G0218/Y47/C10/bank ownership\n", edition, state->world.gameTick);
    ok = 1;
done:
    if (!ok) fprintf(stderr, "FAIL: original %s actual native projectile route pose%d,%d,%d champions%d projectiles%d receipt%d graphic%d aspect%d rect%d,%d,%d,%d bank%d\n", edition, state->world.party.mapX, state->world.party.mapY, state->world.party.direction, state->world.party.championCount, state->world.projectiles.count, receipt.valid, receipt.graphicsId, receipt.objectAspectIndex, receipt.destinationX, receipt.destinationY, receipt.destinationW, receipt.destinationH, M11_GameView_GetDungeonPaletteIndex(state));
    M11_GameView_Shutdown(state);
    free(state);
    return ok;
}

static int check_original_native_item_pose(const M11_GameLaunchSpec* spec, const char* edition)
{
    M11_GameViewState* state=calloc(1,sizeof(*state));
    unsigned char framebuffer[64000];
    unsigned char sourcePixels[32u * 13u];
    unsigned char projectedPixels[32u * 13u];
    unsigned char projectedRgba[20u * 8u * 4u];
    unsigned int sourceWidth=0, sourceHeight=0;
    unsigned int projectedWidth=0, projectedHeight=0;
    int transparentColor=-1;
    M11_Dm1FloorItemHostPresentationReceipt receipt={0};
    M11_Dm1Media009ItemTransportReceipt transport={0};
    int ok=0;
    if(!state)return 0;
    M11_GameView_Init(state);
    if(!M11_GameView_Start(state,spec)||state->world.party.mapIndex!=0||
       state->world.party.mapX!=1||state->world.party.mapY!=3||state->world.party.direction!=2)goto done;
    /* A20E/ST12 map 0 blocks the former 35-step route at the original
     * buttonless door `(5,9)`. Keep this as a source-owned item render probe:
     * change only the party pose, retaining the original map and Thing list. */
    if(F0511_DUNGEON_GetSquareFirstThing_Compat(
           state->world.dungeon,state->world.things,0,2,11)!=0x6892)goto done;
    state->world.partyMapIndex=0;
    state->world.newPartyMapIndex=0;
    state->world.party.mapIndex=0;
    state->world.party.mapX=1;
    state->world.party.mapY=11;
    state->world.party.direction=1;
    M11_GameView_Draw(state,framebuffer,320,200);
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&receipt);
    M11_GameView_GetDm1Media009ItemTransportReceipt(state,&transport);
    if (!transport.valid || !transport.afterF0128Valid ||
        !transport.afterComposeValid || transport.graphicsId != 388 ||
        transport.sourceThing != 0x6892u || transport.sourceMapIndex != 0 ||
        transport.sourceMapX != 2 || transport.sourceMapY != 11 ||
        transport.sourceCell != 1 ||
        transport.destinationX != 72 || transport.destinationY != 120 ||
        transport.width != 20 || transport.height != 8 ||
        !transport.opaqueCount ||
        transport.afterF0132SameCount != transport.opaqueCount ||
        transport.afterF0128SameCount != transport.opaqueCount ||
        transport.afterComposeSameCount != transport.opaqueCount ||
        (!strcmp(edition,"st12-en") && transport.opaqueCount != 66))
        goto done;
    if(!receipt.valid||!receipt.floorItemLane||receipt.graphicsId!=388||
       receipt.assetWidth!=32||receipt.assetHeight!=13||receipt.transparentColor!=10||
       receipt.usesF0791Blit||!receipt.destinationPixelsChanged||
       receipt.destinationX!=72||receipt.destinationY!=120||
       receipt.destinationW!=20||receipt.destinationH!=8)goto done;
    if (!M11_GameView_CopyDm1FloorItemSourceIndexed(
            state, sourcePixels, sizeof(sourcePixels), &sourceWidth,
            &sourceHeight, &transparentColor) || sourceWidth != 32u ||
        sourceHeight != 13u || transparentColor != 10 ||
        !memchr(sourcePixels, 10, sizeof(sourcePixels)) ||
        M11_GameView_CopyDm1FloorItemSourceIndexed(
            state, sourcePixels, sizeof(sourcePixels)-1, &sourceWidth,
            &sourceHeight, &transparentColor)) goto done;
    if (!M11_GameView_CopyDm1FloorItemProjectedIndexed(
            state, projectedPixels, sizeof(projectedPixels), &projectedWidth,
            &projectedHeight, &transparentColor) || projectedWidth != 20u ||
        projectedHeight != 8u || transparentColor != 10 ||
        M11_GameView_CopyDm1FloorItemProjectedIndexed(
            state, projectedPixels, projectedWidth * projectedHeight - 1u,
            &projectedWidth, &projectedHeight, &transparentColor)) goto done;
    if (!M11_GameView_CopyDm1Media009ItemProjectedRgba(
            state,projectedRgba,sizeof(projectedRgba),&projectedWidth,
            &projectedHeight) || projectedWidth!=20u || projectedHeight!=8u ||
        M11_GameView_CopyDm1Media009ItemProjectedRgba(
            state,projectedRgba,sizeof(projectedRgba)-1u,&projectedWidth,
            &projectedHeight)) goto done;
    {
        unsigned char rgb8[256][3];
        if (!M11_Render_CopyIndexedPaletteRgb8(rgb8)) goto done;
        for (unsigned int i=0;i<20u*8u;++i) {
            unsigned char index=projectedPixels[i];
            const unsigned int pixel=(unsigned int)(receipt.destinationY+(int)(i/20u))*320u+
                (unsigned int)(receipt.destinationX+(int)(i%20u));
            if (index==10u) {
                if (projectedRgba[i*4u+3u]!=0u) goto done;
            } else {
                unsigned char banked=(unsigned char)(0x10u | index);
                if (framebuffer[pixel]!=banked || projectedRgba[i*4u]!=rgb8[banked][0] ||
                    projectedRgba[i*4u+1u]!=rgb8[banked][1] ||
                    projectedRgba[i*4u+2u]!=rgb8[banked][2] ||
                    projectedRgba[i*4u+3u]!=255u) goto done;
            }
        }
    }
    {
        int opaque=0, finalMatches=0;
        unsigned int hash=2166136261u;
        for (unsigned int y=0; y<projectedHeight; ++y)
            for (unsigned int x=0; x<projectedWidth; ++x) {
                unsigned char pixel=projectedPixels[y*projectedWidth+x];
                hash ^= pixel;
                hash *= 16777619u;
                if (pixel == (unsigned char)transparentColor) continue;
                ++opaque;
                finalMatches += framebuffer[(receipt.destinationY+(int)y)*320+
                    receipt.destinationX+(int)x] == pixel;
            }
        if (!opaque ||
            (!strcmp(edition,"st12-en") &&
             (opaque != 66 || hash != 0x06454f1fu || finalMatches != 0)))
            goto done;
    }
    if (!strcmp(edition,"st12-en")) {
        /* Differential source oracle: alter only this decoded bitmap in the
         * test state, render the same Thing twice, and restore it before exit.
         * A later same-color write cannot follow both distinct patterns. */
        const M11_AssetSlot* slot=M11_AssetLoader_Load(&state->assetLoader,388);
        unsigned char variants[2][20u*8u];
        if (!slot || !slot->pixels || slot->width!=32 || slot->height!=13)
            goto done;
        for (int variant=0; variant<2; ++variant) {
            unsigned char marker=variant ? 15u : 0u;
            unsigned int w=0,h=0;
            int key=-1;
            M11_Dm1Media009ItemTransportReceipt t={0};
            for (unsigned int i=0;i<32u*13u;++i)
                slot->pixels[i]=sourcePixels[i]==10u ? 10u : marker;
            M11_GameView_Draw(state,framebuffer,320,200);
            M11_GameView_GetDm1Media009ItemTransportReceipt(state,&t);
            if (!M11_GameView_CopyDm1FloorItemProjectedIndexed(state,
                    variants[variant],sizeof(variants[variant]),&w,&h,&key) ||
                w!=20u || h!=8u || key!=10 || !t.valid ||
                t.sourceThing!=0x6892u || t.opaqueCount!=66u ||
                t.afterComposeSameCount!=66u) goto done;
            for (unsigned int i=0;i<20u*8u;++i) {
                if (projectedPixels[i]==10u) continue;
                if (variants[variant][i]==10u ||
                    framebuffer[(receipt.destinationY+(int)(i/20u))*320+
                        receipt.destinationX+(int)(i%20u)] !=
                        (unsigned char)(0x10u | variants[variant][i]))
                    goto done;
            }
        }
        for (unsigned int i=0;i<20u*8u;++i)
            if (projectedPixels[i]!=10u && variants[0][i]==variants[1][i])
                goto done;
        memcpy(slot->pixels,sourcePixels,sizeof(sourcePixels));
        /* A second source-visible corridor pose still has a diagonal wall
         * sensor in the Modern guard cone. Do not infer a 3D art permit from
         * the valid F0132 item draw alone. */
        state->world.party.mapX=1;
        state->world.party.mapY=13;
        state->world.party.direction=0;
        M11_GameView_Draw(state,framebuffer,320,200);
        M11_GameView_GetDm1Media009ItemTransportReceipt(state,&transport);
        if (transport.sourceThing!=0x6892u ||
            transport.destinationX!=210 || transport.destinationY!=105 ||
            transport.width!=14 || transport.height!=6 ||
            transport.opaqueCount!=39 ||
            F0511_DUNGEON_GetSquareFirstThing_Compat(
                state->world.dungeon,state->world.things,0,3,9)!=0x4c3fu)
            goto done;
        state->world.party.mapX=1;
        state->world.party.mapY=11;
        state->world.party.direction=1;
    }
    printf("PASS: original %s controlled map0 pose (1,11,E) renders unmodified Thing0x6892 at (2,11) through live F0115 graphic388, rect72,120 20x8; party pose only, no records synthesized\n",edition);
    ok=1;
done:
    if(!ok)fprintf(stderr,"FAIL: original %s controlled native item pose at %d,%d,%d\n",edition,
        state->world.party.mapX,state->world.party.mapY,state->world.party.direction);
    if(!ok)fprintf(stderr,"native object receipt valid%d floor%d graphic%d asset%dx%d destination%d,%d %dx%d changed%d F0791%d source%d row%d\n",
        receipt.valid,receipt.floorItemLane,receipt.graphicsId,receipt.assetWidth,receipt.assetHeight,
        receipt.destinationX,receipt.destinationY,receipt.destinationW,receipt.destinationH,
        receipt.destinationPixelsChanged,receipt.usesF0791Blit,receipt.sourceZone,receipt.sourceZoneRow);
    M11_GameView_Shutdown(state);free(state);return ok;
}

/* Reuse one public M11 state across real native owners. Start must
 * invalidate metadata even if malloc later reuses an address. */
static int check_original_native_object_rebind(M11_GameViewState* state,
                                                const M11_GameLaunchSpec* amiga)
{
    const char* atari=getenv("FIRESTAFF_DM1_ATARI_ARROWS_ARCHIVE");
    M12_AssetStatus* scan;
    M11_GameLaunchSpec spec={0};
    const M12_AssetVersionStatus* version;
    char runtime[M12_ASSET_DATA_DIR_CAPACITY];
    int index,ok=0;
    if(!atari||!atari[0])return 1;
    scan=calloc(1,sizeof(*scan));
    if(!scan)return 0;
    M12_AssetStatus_ScanGame(scan,atari,"dm1");
    index=M12_AssetStatus_FindVersionIndex("dm1","st12-en");
    version=index<0?NULL:M12_AssetStatus_GetVersion(scan,"dm1",(size_t)index);
    if(!version||!version->matched||strcmp(version->matchedMd5,"9ce2eaf7a9e78620e3f17594437caffa")||
       !M12_AssetStatus_PrepareDM1RuntimeVersion(scan,"st12-en",runtime,sizeof(runtime)))goto done;
    spec.title="Dungeon Master";spec.gameId=spec.sourceId="dm1";
    spec.dataDir=runtime;spec.verifiedAssetPath=version->matchedPath;
    spec.verifiedAssetMd5=version->matchedMd5;
    for(int route=0;route<2;++route) {
        if(!M11_GameView_Start(state,route?amiga:&spec)||
           state->dm1NativeObjectMetadataValid||state->dm1NativeObjectMetadataSource||
           !check_original_native_objects(state,route?"A20E rebound":"S12E rebound")||
           state->dm1NativeObjectPalettes[21]!=50)goto done;
    }
    puts("PASS: original same-state A20E -> S12E -> A20E metadata invalidation and original native D2 palette");
    ok=1;
done:
    if(!ok)fputs("FAIL: original native object owner rebind\n",stderr);
    free(scan);return ok;
}

/* Real original Hall entrance door: two accepted turns reach its view from
 * the original start. Its square N/S axis differs from Door.Vertical; no
 * tile, door record, party position or map is replaced by this regression. */
static int check_original_door_orientation(const M11_GameLaunchSpec* spec,
                                           const char* edition)
{
    M11_GameViewState* state=calloc(1,sizeof(*state));
    unsigned char framebuffer[64000];
    M11_Dm1F0128PerSquareSchedulerReceipt receipt;
    unsigned short thing;
    int square, index, ok=0;
    if(!state)return 0;
    M11_GameView_Init(state);
    if(!M11_GameView_Start(state,spec)||!state->world.dungeon||
       state->world.party.mapIndex!=0||state->world.party.mapX!=1||
       state->world.party.mapY!=3||state->world.party.direction!=2)goto done;
    square=state->world.dungeon->tiles[0].squareData[
        state->world.dungeon->maps[0].height+2];
    thing=F0511_DUNGEON_GetSquareFirstThing_Compat(
        state->world.dungeon,state->world.things,0,1,2);
    index=thing&1023;
    if((square>>5)!=DUNGEON_ELEMENT_DOOR||((thing>>10)&15)!=0||
       index>=state->world.things->doorCount||
       ((square&8)!=0)==(state->world.things->doors[index].vertical!=0))goto done;
    if(M11_GameView_HandleInput(state,M12_MENU_INPUT_LEFT)!=M11_GAME_INPUT_REDRAW||
       M11_GameView_HandleInput(state,M12_MENU_INPUT_LEFT)!=M11_GAME_INPUT_REDRAW||
       state->world.party.mapX!=1||state->world.party.mapY!=3||
       state->world.party.direction!=0)goto done;
    M11_GameView_Draw(state,framebuffer,320,200);
    M11_GameView_GetDm1F0128PerSquareSchedulerReceipt(&receipt);
    if(!receipt.valid||!receipt.planReady||!receipt.sourcePlanDispatched||
       receipt.doorMaterialCallbackStepCount!=1||receipt.doorFrameCallbackStepCount!=1)goto done;
    printf("PASS: original %s actual Hall door square-axis%d animation-axis%d reached by two turns, F0111/frame callbacks=1\n",
        edition,(square&8)!=0,state->world.things->doors[index].vertical!=0);
    ok=1;
done:
    if(!ok)fprintf(stderr,"FAIL: original %s actual door orientation route\n",edition);
    M11_GameView_Shutdown(state);free(state);return ok;
}

/* Original HoC world and material bytes, through the full production Draw.
 * Advance once using accepted input to change source wall parity. */
static int check_original_pc34_d0_walls(const M11_GameLaunchSpec* spec)
{
    M11_GameViewState* state = calloc(1, sizeof(*state));
    unsigned char framebuffer[64000];
    /* ReDMCSB VIDEODRV.C G8175 default sets 8/12, C00_LIGHT0.
     * Hall map 0 has no creature types to override F0093 colors 9/10. */
    static const unsigned char replacementRgb6[2][3] = {
        {0x38, 0x28, 0x00}, {0x30, 0x20, 0x18}
    };
    int ok = 0;
    if (!state) return 0;
    M11_GameView_Init(state);
    if (!M11_GameView_Start(state, spec) || !state->world.dungeon) goto done;
    for (int pose = 0; pose < 2; ++pose) {
        M11_Dm1F0128PerSquareSchedulerReceipt receipt;
        const int px = state->world.party.mapX;
        const int py = state->world.party.mapY;
        const int parity = (px + py + state->world.party.direction) & 1;
        const int height = state->world.dungeon->maps[0].height;
        int walls = 0;
        if (px != 1 || py != 3 + pose || state->world.party.direction != 2) goto done;
        M11_GameView_Draw(state, framebuffer, 320, 200);
        M11_GameView_GetDm1F0128PerSquareSchedulerReceipt(&receipt);
        {
            uint8_t rgb8[256][3];
            const int level = M11_GameView_GetDungeonPaletteIndex(state);
            if (level != 0 || state->world.dungeon->maps[0].creatureTypeCount != 0 ||
                !M11_Render_CopyIndexedPaletteRgb8(rgb8)) goto done;
            for (int color = 0; color < 16; ++color) for (int channel = 0; channel < 3; ++channel) {
                const unsigned int dac = color == 9 || color == 10
                    ? replacementRgb6[color - 9][channel]
                    : G9010_auc_VgaPaletteAll_Compat[level][color][channel] >> 2;
                if (rgb8[color + 16][channel] != (unsigned char)((dac << 2) | (dac >> 4))) goto done;
            }
        }
        for (int right = 0; right < 2; ++right) {
            const int mx = right ? px - 1 : px + 1;
            const unsigned char square = state->world.dungeon->tiles[0].squareData[mx * height + py];
            const unsigned int graphic = parity ? (right ? 94u : 93u) : (right ? 93u : 94u);
            const M11_AssetSlot* slot;
            const int left = right ? 191 : 0;
            if ((square >> 5) != DUNGEON_ELEMENT_WALL) continue;
            ++walls;
            slot = M11_AssetLoader_Load(&state->assetLoader, graphic);
            if (!slot || slot->width != 33 || slot->height != 136) goto done;
            /* I34E VIDEODRV.C F8161 adds16 to C007 viewport indices;
             * assert the source-owned bank as well as all material nibbles. */
            for (int y = 0; y < 136; ++y) for (int x = 0; x < 33; ++x) {
                const unsigned char pixel = slot->pixels[y * 33 + (parity ? 32 - x : x)];
                if (pixel != 10 && framebuffer[(33 + y) * 320 + left + x] != (unsigned char)(pixel + 16)) {
                    fprintf(stderr, "PC34 D0 parity%d side%d pixel%d,%d got%u expected%u callbacks%d mismatch\n", parity, right, x, y, framebuffer[(33 + y) * 320 + left + x], pixel, receipt.d0WallMaterialCallbackStepCount);
                    goto done;
                }
            }
        }
        for (int right = 0; right < 2; ++right) {
            const int mx = right ? px - 1 : px + 1;
            const int square = state->world.dungeon->tiles[0].squareData[mx * height + py + 2];
            const unsigned int graphic = parity ? (right ? 101u : 100u) : (right ? 100u : 101u);
            const M11_AssetSlot* slot = M11_AssetLoader_Load(&state->assetLoader, graphic);
            if ((square >> 5) != DUNGEON_ELEMENT_WALL) continue;
            if (!slot || slot->width != 78 || slot->height != 74) goto done;
            /* D1L/R cover the adjacent60columns; these18columns expose
             * C710/C711's full native width and authored y19 anchor. */
            for (int y = 0; y < 74; ++y) for (int x = 0; x < 18; ++x) {
                const int dx = right ? 146 + x : 60 + x;
                const int localX = right ? x : 60 + x;
                const int sx = parity ? 77 - localX : localX;
                const unsigned char pixel = slot->pixels[y * 78 + sx];
                if (pixel != 10 && framebuffer[(52 + y) * 320 + dx] != (unsigned char)(pixel + 16)) {
                    fprintf(stderr, "PC34 route%d D2 side%d parity%d pixel%d,%d mismatch\n", state->sourceKind, right, parity, dx, 52 + y);
                    goto done;
                }
            }
        }
        if (!walls || receipt.d0WallMaterialCallbackStepCount != walls) goto done;
        printf("PASS: original PC34 HoC(%d,%d,S) parity%d D0 wall callbacks%d, complete native C716/C717 and exposed C710/C711 pixels route%d\n", px, py, parity, walls, state->sourceKind);
        if (!pose && M11_GameView_HandleInput(state, M12_MENU_INPUT_UP) != M11_GAME_INPUT_REDRAW) goto done;
    }
    ok = 1;
done:
    if (!ok) fprintf(stderr, "FAIL: original PC34 D0 wall production route\n");
    M11_GameView_Shutdown(state);
    free(state);
    return ok;
}

static const char* pc34_graphics_path(void)
{
    static char path[2048];
    const char* root = getenv("FIRESTAFF_DM1_DATA_DIR");
    if (!root || !root[0]) return NULL;
    snprintf(path, sizeof(path), "%s/GRAPHICS.DAT", root);
    return path;
}

static int check_original_d2_pixels(M11_GameViewState* state)
{
    unsigned char framebuffer[320 * 200];
    int right, flip;
    DM1_ViewportLaneVisibilityReceiptPc34 visibility =
        dm1_viewport_3d_lane_visibility_from_cells_pc34(NULL, NULL, NULL, NULL, NULL);
    for (right = 0; right < 2; ++right) {
        for (flip = 0; flip < 2; ++flip) {
            DM1_ViewportSideWallHostReceiptPc34 receipt;
            const M11_AssetSlot* source;
            int x, y, opaque = 0, transparent = 0;
            const int left = right ? 146 : 0;
            if (!dm1_viewport_3d_build_side_wall_host_receipt_pc34(
                    right ? DM1_VIEW_SQUARE_D2R : DM1_VIEW_SQUARE_D2L,
                    0, flip != 0, true, false, 3, &visibility, &receipt)) return 0;
            source = M11_AssetLoader_Load(&state->assetLoader,
                                          (unsigned int)receipt.material.graphic_index);
            if (!source || source->width != 78 || source->height != 74) return 0;
            memset(framebuffer, 0xe7, sizeof(framebuffer));
            if (!M11_GameView_ProbeDrawDm1SideWallHostReceipt(
                    state, &receipt, framebuffer, 320, 200)) return 0;
            /* Independent original C696 oracle: C710 left0/y19, C711
             * right223/y19, native78x74. Check the entire destination,
             * including all four edges and C10 holes, against decoded
             * original pixels. The old75x71 crop cannot satisfy this. */
            for (y = 0; y < 200; ++y) {
                for (x = 0; x < 320; ++x) {
                    unsigned char expected = 0xe7;
                    if (x >= left && x < left + 78 && y >= 33 + 19 && y < 33 + 19 + 74) {
                        const int sx = flip ? 77 - (x - left) : x - left;
                        unsigned char pixel = source->pixels[(y - 33 - 19) * 78 + sx];
                        if (pixel != 10) { expected = pixel; ++opaque; }
                        else ++transparent;
                    }
                    if (framebuffer[y * 320 + x] != expected) {
                        fprintf(stderr, "D2%s flip%d pixel%d,%d got%u expected%u\n",
                            right ? "R" : "L", flip, x, y,
                            framebuffer[y * 320 + x], expected);
                        return 0;
                    }
                }
            }
            if (!opaque || !transparent) return 0;
            printf("PASS: original D2%s flip=%d rect=(%d,19,78,74) opaque=%d C10holes=%d\n",
                right ? "R" : "L", flip, left, opaque, transparent);
        }
    }
    return 1;
}

/* The archive is original A20E media; production startup supplies both the
 * dungeon map/floor-set and its admitted graphics loader. No fixture map or
 * reconstructed raster is used. */
static int check_original_amiga_background(void)
{
    const char* archive = getenv("FIRESTAFF_DM1_AMIGA_BACKGROUND_ARCHIVE");
    M11_GameViewState state;
    unsigned char framebuffer[320 * 200];
    const M11_AssetSlot *floor, *ceiling;
    int parity, x, y, ok = 0, index;
    M12_AssetStatus* scan;
    const M12_AssetVersionStatus* version;
    M11_GameLaunchSpec spec = {0};
    char runtime[M12_ASSET_DATA_DIR_CAPACITY];
    if (!archive || !archive[0]) return 1;
    scan = calloc(1, sizeof(*scan));
    if (!scan) return 0;
    M11_GameView_Init(&state);
    M12_AssetStatus_ScanGame(scan, archive, "dm1");
    index = M12_AssetStatus_FindVersionIndex("dm1", "amiga20-en");
    version = index < 0 ? NULL : M12_AssetStatus_GetVersion(scan, "dm1", (size_t)index);
    if (!version || !version->matched ||
        strcmp(version->matchedMd5, "6a2f135b53c2220f0251fa103e2a6e7e") ||
        !M12_AssetStatus_PrepareDM1RuntimeVersion(scan, "amiga20-en", runtime, sizeof(runtime))) goto done;
    spec.title = "Dungeon Master";
    spec.gameId = spec.sourceId = "dm1";
    spec.dataDir = runtime;
    spec.verifiedAssetPath = version->matchedPath;
    spec.verifiedAssetMd5 = version->matchedMd5;
    if (!M11_GameView_Start(&state, &spec) || !state.assetsAvailable ||
        !state.assetLoader.legacyDm1 || !state.assetLoader.legacyBigEndian ||
        !state.world.dungeon || !state.world.dungeon->maps ||
        state.world.dungeon->maps[state.world.party.mapIndex].floorSet != 0 ||
        !asset_file_matches_md5(state.assetLoader.graphicsDatPath,
                               "6a2f135b53c2220f0251fa103e2a6e7e")) goto done;
    if (!check_original_door_orientation(&spec,"A20E") ||
        !check_original_native_objects(&state,"A20E") ||
        !check_original_native_floor_ornaments(&state,"A20E") ||
        !check_original_native_wall_ornaments(&state,"A20E") ||
        !check_original_native_item_pose(&spec,"A20E") ||
        !check_original_native_cast(&spec,"A20E")) goto done;
    floor = M11_AssetLoader_Load(&state.assetLoader, 75u);
    ceiling = M11_AssetLoader_Load(&state.assetLoader, 76u);
    if (!floor || !ceiling || floor->width != 224 || floor->height != 70 ||
        ceiling->width != 224 || ceiling->height != 29) goto done;
    /* The original78/79 are door frames, not an alternate floor pair.
     * Their real dimensions cannot satisfy the complete75/76 raster oracle. */
    for (x = 78; x <= 79; ++x) {
        const M11_AssetSlot* wrong = M11_AssetLoader_Load(&state.assetLoader, (unsigned)x);
        if (!wrong || !wrong->pixels ||
            (wrong->width == 224 && (wrong->height == 70 || wrong->height == 29))) goto done;
    }
    for (parity = 0; parity < 2; ++parity) {
        state.world.party.mapX = parity;
        state.world.party.mapY = state.world.party.direction = 0;
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_ProbeDrawDm1ViewportBackground(&state, framebuffer, 320, 200);
        for (y = 0; y < 200; ++y) for (x = 0; x < 320; ++x) {
            unsigned char expected = 0;
            if (x < 224 && y >= 33 && y < 33 + 29) {
                const int sx = parity ? x : 223 - x;
                expected = ceiling->pixels[(y - 33) * 224 + sx];
            } else if (x < 224 && y >= 33 + 66 && y < 33 + 136) {
                const int sx = parity ? 223 - x : x;
                expected = floor->pixels[(y - 33 - 66) * 224 + sx];
            }
            if (framebuffer[y * 320 + x] != expected) {
                fprintf(stderr, "Amiga F0098 parity%d pixel%d,%d got%u expected%u\n",
                    parity, x, y, framebuffer[y * 320 + x], expected);
                goto done;
            }
        }
        printf("PASS: original A20E F0098 parity%d floor75=224x70 ceiling76=224x29\n", parity);
    }
    if (!check_original_legacy_materials(&state,"A20E") ||
        !check_original_native_object_rebind(&state,&spec) ||
        !asset_file_matches_md5(state.assetLoader.graphicsDatPath,
                               "6a2f135b53c2220f0251fa103e2a6e7e")) goto done;
    ok = 1;
done:
    M11_GameView_Shutdown(&state);
    free(scan);
    if (!ok) fprintf(stderr, "original A20E background oracle failed\n");
    return ok;
}

/* Original MEDIA009 C013, not a generated arrow raster. Optional so the
 * ordinary PC-only test keeps its existing corpus requirement. */
static unsigned int source_pixel_hash(const M11_AssetSlot* slot)
{
    unsigned int hash=2166136261u;
    for (size_t i=0; i<(size_t)slot->width*slot->height; ++i) hash=(hash^slot->pixels[i])*16777619u;
    return hash;
}

/* Independent MEDIA009 DUNVIEW.C:526-717 original frame oracle. */
static const int oracle_g0110[8] = {0,79,25,70,40,46,0,0};
static const int oracle_g0111[8] = {64,159,25,70,48,46,0,0};
static const int oracle_g0112[8] = {149,223,25,70,40,46,5,0};
static const int oracle_g0113[8] = {0,63,22,83,32,62,0,0};
static const int oracle_g0114[8] = {64,159,22,83,48,62,0,0};
static const int oracle_g0115[8] = {160,223,22,83,32,62,0,0};
static const int oracle_g0116[8] = {0,31,9,108,16,100,0,0};
static const int oracle_g0117[8] = {32,191,9,108,80,100,0,0};
static const int oracle_g0118[8] = {192,223,9,108,16,100,0,0};
static const int oracle_g0119[8] = {0,31,58,101,16,44,0,0};
static const int oracle_g0120[8] = {192,223,58,101,16,44,0,0};
static const int oracle_g0121[8] = {0,79,28,68,40,41,0,0};
static const int oracle_g0122[8] = {64,159,28,70,48,43,0,0};
static const int oracle_g0123[8] = {149,223,28,68,40,41,5,0};
static const int oracle_g0124[8] = {0,63,24,85,32,62,0,0};
static const int oracle_g0125[8] = {64,159,24,85,48,62,0,0};
static const int oracle_g0126[8] = {160,223,24,85,32,62,0,0};
static const int oracle_g0127[8] = {0,31,18,108,16,91,0,0};
static const int oracle_g0128[8] = {32,191,18,108,80,91,0,0};
static const int oracle_g0129[8] = {192,223,18,108,16,91,0,0};
static const int oracle_g0130[8] = {0,31,76,135,16,60,0,0};
static const int oracle_g0131[8] = {192,223,76,135,16,60,0,0};
static const int oracle_g0132[8] = {60,75,57,61,8,5,0,0};
static const int oracle_g0133[8] = {148,163,57,61,8,5,0,0};
static const int oracle_g0134[8] = {32,63,57,99,16,43,0,0};
static const int oracle_g0135[8] = {160,191,57,99,16,43,0,0};
static const int oracle_g0136[8] = {32,63,60,98,16,39,0,0};
static const int oracle_g0137[8] = {160,191,60,98,16,39,0,0};
static const int oracle_g0138[8] = {0,15,73,85,8,13,0,0};
static const int oracle_g0139[8] = {208,223,73,85,8,13,0,0};
static const int oracle_g0164[8] = {0,31,28,70,16,43,0,0};
static const int oracle_g0165[8] = {192,223,28,70,16,43,0,0};
static const int oracle_g0166[8] = {64,95,27,70,16,44,0,0};
static const int oracle_g0167[8] = {128,159,27,70,16,44,0,0};
static const int oracle_g0168[8] = {48,95,22,86,24,65,0,0};
static const int oracle_g0169[8] = {128,175,22,86,24,65,0,0};
static const int oracle_g0170[8] = {43,74,14,107,16,94,0,0};
static const int oracle_g0171[8] = {149,180,14,107,16,94,0,0};
static const int oracle_g0172[8] = {96,127,0,122,16,123,0,0};
static const int oracle_g0173[8] = {0,59,22,24,48,3,16,0};
static const int oracle_g0174[8] = {64,159,22,24,48,3,0,0};
static const int oracle_g0175[8] = {164,223,22,24,48,3,16,0};
static const int oracle_g0176[8] = {0,31,14,17,64,4,16,0};
static const int oracle_g0177[8] = {48,175,14,17,64,4,0,0};
static const int oracle_g0178[8] = {192,223,14,17,64,4,16,0};
static const int oracle_g0179[80] = {24,71,28,67,24,41,0,0,24,71,28,38,24,41,0,30,24,71,28,48,24,41,0,20,24,71,28,58,24,41,0,10,24,29,28,67,24,41,18,0,24,35,28,67,24,41,12,0,24,41,28,67,24,41,6,0,66,71,28,67,24,41,24,0,60,71,28,67,24,41,24,0,54,71,28,67,24,41,24,0};
static const int oracle_g0180[80] = {88,135,28,67,24,41,0,0,88,135,28,38,24,41,0,30,88,135,28,48,24,41,0,20,88,135,28,58,24,41,0,10,88,93,28,67,24,41,18,0,88,99,28,67,24,41,12,0,88,105,28,67,24,41,6,0,130,135,28,67,24,41,24,0,124,135,28,67,24,41,24,0,118,135,28,67,24,41,24,0};
static const int oracle_g0181[80] = {150,197,28,67,24,41,0,0,150,197,28,38,24,41,0,30,150,197,28,48,24,41,0,20,150,197,28,58,24,41,0,10,150,153,28,67,24,41,18,0,150,161,28,67,24,41,12,0,150,167,28,67,24,41,6,0,192,197,28,67,24,41,24,0,186,197,28,67,24,41,24,0,180,197,28,67,24,41,24,0};
static const int oracle_g0182[80] = {0,63,24,82,32,61,0,0,0,63,24,39,32,61,0,45,0,63,24,54,32,61,0,30,0,63,24,69,32,61,0,15,0,7,24,82,32,61,24,0,0,15,24,82,32,61,16,0,0,23,24,82,32,61,8,0,56,63,24,82,32,61,32,0,48,63,24,82,32,61,32,0,40,63,24,82,32,61,32,0};
static const int oracle_g0183[80] = {80,143,24,82,32,61,0,0,80,143,24,39,32,61,0,45,80,143,24,54,32,61,0,30,80,143,24,69,32,61,0,15,80,87,24,82,32,61,24,0,80,95,24,82,32,61,16,0,80,103,24,82,32,61,8,0,136,143,24,82,32,61,32,0,128,143,24,82,32,61,32,0,120,143,24,82,32,61,32,0};
static const int oracle_g0184[80] = {160,223,24,82,32,61,0,0,160,223,24,39,32,61,0,45,160,223,24,54,32,61,0,30,160,223,24,69,32,61,0,15,160,167,24,82,32,61,24,0,160,175,24,82,32,61,16,0,160,183,24,82,32,61,8,0,216,223,24,82,32,61,32,0,208,223,24,82,32,61,32,0,200,223,24,82,32,61,32,0};
static const int oracle_g0185[80] = {0,31,17,102,48,88,64,0,0,31,17,38,48,88,64,66,0,31,17,60,48,88,64,44,0,31,17,82,48,88,64,22,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,20,31,17,102,48,88,48,0,8,31,17,102,48,88,48,0,0,31,17,102,48,88,52,0};
static const int oracle_g0186[80] = {64,159,17,102,48,88,0,0,64,159,17,38,48,88,0,66,64,159,17,60,48,88,0,44,64,159,17,82,48,88,0,22,64,75,17,102,48,88,36,0,64,87,17,102,48,88,24,0,64,99,17,102,48,88,12,0,148,159,17,102,48,88,48,0,136,159,17,102,48,88,48,0,124,159,17,102,48,88,48,0};
static const int oracle_g0187[80] = {192,223,17,102,48,88,0,0,192,223,17,38,48,88,0,66,192,223,17,60,48,88,0,44,192,223,17,82,48,88,0,22,192,203,17,102,48,88,36,0,192,215,17,102,48,88,24,0,192,223,17,102,48,88,12,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};

static void oracle_native_frame(unsigned char* output,
    const unsigned char* pixels,int width,int height,const int* frame,int flip)
{
    if (!frame[4]) return;
    for(int y=frame[2];y<=frame[3];++y) for(int x=frame[0];x<=frame[1];++x) {
        int sx=frame[6]+x-frame[0],sy=frame[7]+y-frame[2];
        if(flip&1)sx=width-1-sx;
        if(flip&2)sy=height-1-sy;
        if(sx>=0&&sx<width&&sy>=0&&sy<height&&x<224&&y<136&&pixels[sy*width+sx]!=10)
            output[(y+33)*320+x]=pixels[sy*width+sx];
    }
}
static int oracle_native_record(M11_GameViewState* state,unsigned char* output,
    int graphic,const int* frame,int flip)
{
    const M11_AssetSlot* source=M11_AssetLoader_Load(&state->assetLoader,(unsigned)graphic);
    if(!source||!source->pixels||source->width!=frame[4]*2||source->height!=frame[5])return 0;
    oracle_native_frame(output,source->pixels,source->width,source->height,frame,flip);
    return 1;
}
static int oracle_native_mask(M11_GameViewState* state,unsigned char* pixels,
    int width,int height,int graphic,int view)
{
    static const int palette[2][16]={
        {0,12,1,3,4,3,0,6,3,9,10,11,0,2,0,13},
        {0,1,2,3,4,3,6,7,5,9,10,11,12,13,14,15}};
    const M11_AssetSlot* source=M11_AssetLoader_Load(&state->assetLoader,(unsigned)graphic);
    if(!source||!source->pixels||source->width!=96||source->height!=88)return 0;
    /* G0207 set1 covers the entire native door. F0129 samples source-cell
     * centres with a truncated 10-bit increment before the C9 blit. */
    unsigned xr=((96u<<10)/(unsigned)width)<<6,yr=((88u<<10)/(unsigned)height)<<6;
    for(int y=0;y<height;++y)for(int x=0;x<width;++x){
        unsigned sx=(xr/2+32767u+(unsigned)x*xr)>>16;
        unsigned sy=(yr/2+32767u+(unsigned)y*yr)>>16;
        unsigned char pixel=source->pixels[sy*96+sx];
        if(view<2)pixel=(unsigned char)palette[view][pixel&15];
        if(pixel!=9)pixels[y*width+x]=pixel;
    }
    return 1;
}

static int check_original_legacy_materials(M11_GameViewState* state,const char* edition)
{
    static const int* front[2][11]={
        {oracle_g0110,oracle_g0111,oracle_g0112,oracle_g0113,oracle_g0114,oracle_g0115,
         oracle_g0116,oracle_g0117,oracle_g0118,oracle_g0119,oracle_g0120},
        {oracle_g0121,oracle_g0122,oracle_g0123,oracle_g0124,oracle_g0125,oracle_g0126,
         oracle_g0127,oracle_g0128,oracle_g0129,oracle_g0130,oracle_g0131}};
    static const int* lateral[8]={oracle_g0132,oracle_g0133,oracle_g0134,oracle_g0135,
        oracle_g0136,oracle_g0137,oracle_g0138,oracle_g0139};
    static const int* doorFrames[3][3]={
        {oracle_g0185,oracle_g0186,oracle_g0187},
        {oracle_g0182,oracle_g0183,oracle_g0184},
        {oracle_g0179,oracle_g0180,oracle_g0181}};
    static const int* left[3]={oracle_g0170,oracle_g0168,oracle_g0166};
    static const int* right[3]={oracle_g0171,oracle_g0169,oracle_g0167};
    unsigned char output[64000],expected[64000],pixels[96*88];
    unsigned int hashes[43];
    M11_Dm1LegacyMaterialProbe input={0};
    int mapIndex=state->world.party.mapIndex,checks=0;
    struct RngState_Compat savedRng=state->world.masterRng;
    const int wallSet=state->world.dungeon->maps[mapIndex].wallSet;
    if(wallSet!=0)return 0;
    for(int record=77;record<120;++record){
        const M11_AssetSlot* source=M11_AssetLoader_Load(&state->assetLoader,(unsigned)record);
        if(!source||!source->pixels)return 0;
        hashes[record-77]=source_pixel_hash(source);
    }
    for(int down=0;down<2;++down)for(int facing=0;facing<2;++facing)
    for(int forward=0;forward<=3;++forward)for(int side=-1;side<=1;++side){
        int member,index; const int* frame;
        if(!facing&&(forward==3||!side))continue;
        input.kind=0;input.forward=forward;input.side=side;
        input.square=0x60|(down?0:4)|
            (((state->world.party.direction&1)==0)==facing?8:0);
        if(facing && !forward && !side) {
            member=6+down*7;
            memset(output,0xe7,sizeof(output));memset(expected,0xe7,sizeof(expected));
            if(!oracle_native_record(state,expected,90+member,front[down][9],0)||
               !oracle_native_record(state,expected,90+member,front[down][10],1)||
               !M11_GameView_ProbeDrawDm1LegacyMaterial(state,&input,output,320,200)||
               memcmp(output,expected,sizeof(output)))goto failed;
            ++checks;
            continue;
        } else if(facing){
            index=forward?(3-forward)*3+side+1:(side<0?9:10);
            member=(forward?(3-forward)*2+(side==0):6)+down*7;
            frame=front[down][index];
        }else{
            index=forward==2?(side>0):forward==1?2+down*2+(side>0):6+(side>0);
            member=forward==2?14:forward==1?15+down:17;
            frame=lateral[index];
        }
        memset(output,0xe7,sizeof(output));memset(expected,0xe7,sizeof(expected));
        if(!oracle_native_record(state,expected,90+member,frame,side>0)||
           !M11_GameView_ProbeDrawDm1LegacyMaterial(state,&input,output,320,200)||
           memcmp(output,expected,sizeof(output)))goto failed;
        ++checks;
    }
    input.kind=1;
    input.square=0x80|((state->world.party.direction&1)?8:0);
    for(int forward=0;forward<=3;++forward)for(int side=-1;side<=1;++side){
        if(!forward&&side)continue;
        input.forward=forward;input.side=side;
        memset(output,0xe7,sizeof(output));memset(expected,0xe7,sizeof(expected));
        if(!forward){if(!oracle_native_record(state,expected,77,oracle_g0172,0))goto failed;}
        else if(!side){
            if(!oracle_native_record(state,expected,77+forward,left[forward-1],0)||
               !oracle_native_record(state,expected,77+forward,right[forward-1],1))goto failed;
            if(forward<3&&!oracle_native_record(state,expected,forward==1?82:83,
                forward==1?oracle_g0177:oracle_g0174,0))goto failed;
        }else if(forward==3){
            if(!oracle_native_record(state,expected,81,side<0?oracle_g0164:oracle_g0165,side>0))goto failed;
        }else if(!oracle_native_record(state,expected,forward==1?82:83,
            forward==1?(side<0?oracle_g0176:oracle_g0178):(side<0?oracle_g0173:oracle_g0175),0))goto failed;
        if(!M11_GameView_ProbeDrawDm1LegacyMaterial(state,&input,output,320,200)||
           memcmp(output,expected,sizeof(output)))goto failed;
        ++checks;
    }
    {
        int direction=state->world.party.direction;
        input.forward=input.side=0;
        for(int axis=0;axis<2;++axis)for(int facing=0;facing<4;++facing){
            int sourceSide=axis==(facing&1);
            state->world.party.direction=facing;input.square=0x80|(axis?8:0);
            memset(output,0xe7,sizeof(output));memset(expected,0xe7,sizeof(expected));
            if(sourceSide&&!oracle_native_record(state,expected,77,oracle_g0172,0))goto failed;
            int drawn=M11_GameView_ProbeDrawDm1LegacyMaterial(state,&input,output,320,200);
            if((drawn!=0)!=sourceSide||memcmp(output,expected,sizeof(output)))goto failed;
            ++checks;
        }
        state->world.party.direction=direction;
    }
    input.kind=2;
    for(int set=0;set<4;++set){
        int found=0;
        for(int map=0;map<state->world.dungeon->header.mapCount&&!found;++map){
            const struct DungeonMapDesc_Compat* desc=&state->world.dungeon->maps[map];
            for(int type=0;type<2;++type)if((type?desc->doorSet1:desc->doorSet0)==set){
                state->world.party.mapIndex=map;input.doorType=type;found=1;break;
            }
        }
        if(!found){fprintf(stderr,"missing authentic map DoorSet%d\n",set);goto failed;}
        for(int forward=1;forward<=3;++forward)for(int side=-1;side<=1;++side)
        for(int vertical=0;vertical<2;++vertical)for(int doorState=0;doorState<=5;++doorState){
            const int* table=doorFrames[forward-1][side+1];
            const M11_AssetSlot* source=M11_AssetLoader_Load(&state->assetLoader,(unsigned)(108+set*3+3-forward));
            struct RngState_Compat expectedRng=state->world.masterRng;
            int flip=0,first=0,last=0;
            input.forward=forward;input.side=side;input.doorVertical=vertical;input.doorState=doorState;
            if(!source||source->width!=table[4]*2||source->height!=table[5])goto failed;
            memset(output,0xe7,sizeof(output));memset(expected,0xe7,sizeof(expected));
            memcpy(pixels,source->pixels,(size_t)source->width*source->height);
            if(doorState){
                if(set==3){
                    flip=F0732_COMBAT_RngRandom_Compat(&expectedRng,2)!=0;
                    flip|=(F0732_COMBAT_RngRandom_Compat(&expectedRng,2)!=0)*2;
                    for(int y=0;y<source->height;++y)for(int x=0;x<source->width;++x)
                        pixels[y*source->width+x]=source->pixels[
                            ((flip&2)?source->height-1-y:y)*source->width+
                            ((flip&1)?source->width-1-x:x)];
                }
                if(doorState==5&&!oracle_native_mask(state,pixels,source->width,source->height,301,3-forward))goto failed;
                if(doorState<4){first=doorState+(vertical?0:3);last=vertical?first:first+3;}
                for(int row=first;row<=last;row+=3)
                    oracle_native_frame(expected,pixels,source->width,source->height,table+row*8,0);
            }
            if(!M11_GameView_ProbeDrawDm1LegacyMaterial(state,&input,output,320,200)||
               memcmp(output,expected,sizeof(output))||
               memcmp(&expectedRng,&state->world.masterRng,sizeof(expectedRng)))goto failed;
            ++checks;
        }
    }
    state->world.party.mapIndex=mapIndex;state->world.masterRng=savedRng;
    for(int record=77;record<120;++record)if(hashes[record-77]!=source_pixel_hash(
        M11_AssetLoader_Load(&state->assetLoader,(unsigned)record)))goto failed;
    printf("PASS: original %s MEDIA009 %d full-raster stairs/frame/door state cases, native pixels unchanged\n",edition,checks);
    return 1;
failed:
    fprintf(stderr,"FAIL: original %s MEDIA009 material kind%d forward%d side%d state%d vertical%d after%d cases\n",
        edition,input.kind,input.forward,input.side,input.doorState,input.doorVertical,checks);
    state->world.party.mapIndex=mapIndex;state->world.masterRng=savedRng;
    return 0;
}

/* Independent G0163/F0096 oracle, using only pixels decoded from originals.
 * DUNVIEW.C:581-594 and2389-2408 specify padded source strides and crops. */
static int check_original_legacy_walls(M11_GameViewState* state, const char* edition)
{
    static const struct {
        DM1_ViewSquareIndex square; int record, stride, height, left, top, width, sourceX; int center;
    } cases[] = {
        {DM1_VIEW_SQUARE_D3L,88,128,51,0,25,84,32,0},
        {DM1_VIEW_SQUARE_D3C,88,128,51,74,25,76,18,1},
        {DM1_VIEW_SQUARE_D3R,88,128,51,139,25,85,0,0},
        {DM1_VIEW_SQUARE_D2L,87,144,71,0,20,75,61,0},
        {DM1_VIEW_SQUARE_D2C,87,144,71,60,20,104,16,1},
        {DM1_VIEW_SQUARE_D2R,87,144,71,149,20,75,0,0},
        {DM1_VIEW_SQUARE_D1L,86,256,111,0,9,64,192,0},
        {DM1_VIEW_SQUARE_D1C,86,256,111,32,9,160,48,1},
        {DM1_VIEW_SQUARE_D1R,86,256,111,160,9,64,0,0},
        {DM1_VIEW_SQUARE_D0L,85,32,136,0,0,32,0,0},
        {DM1_VIEW_SQUARE_D0R,84,32,136,192,0,32,0,0}
    };
    const M11_AssetSlot* originals[5];
    unsigned int hashes[5];
    unsigned char framebuffer[320*200];
    int mapX=state->world.party.mapX, mapY=state->world.party.mapY;
    int direction=state->world.party.direction;
    int wallSet=state->world.dungeon->maps[state->world.party.mapIndex].wallSet;
    for (int i=0;i<5;++i) {
        originals[i]=M11_AssetLoader_Load(&state->assetLoader,(unsigned int)(84+i+wallSet*13));
        if (!originals[i] || !originals[i]->pixels) return 0;
        hashes[i]=source_pixel_hash(originals[i]);
    }
    /* The preceding full Draw may already own the real cache. Release it
     * before deliberately exercising a failed-allocation capability. */
    free(state->dm1LegacyWallCache);
    state->dm1LegacyWallCache = NULL;
    for (int capability=0;capability<2;++capability) {
        /* Deliberately exercise the allocation-failure/native capability
         * state. This changes ownership policy, never original media bytes. */
        state->dm1LegacyWallCacheCapability=capability ? 0 : -1;
        for (int parity=0;parity<2;++parity) for (size_t c=0;c<sizeof(cases)/sizeof(cases[0]);++c) {
            const int flipped=capability && parity;
            int record=cases[c].record;
            const M11_AssetSlot* source;
            state->world.party.mapX=parity;
            state->world.party.mapY=state->world.party.direction=0;
            if (flipped && record==84) record=85;
            else if (flipped && record==85) record=84;
            source=originals[record-84];
            if (source->width!=cases[c].stride || source->height!=cases[c].height) return 0;
            memset(framebuffer,0xe7,sizeof(framebuffer));
            if (!M11_GameView_ProbeDrawDm1LegacyWall(state,cases[c].square,framebuffer,320,200) ||
                state->dm1LegacyWallCacheCapability!=(capability ? 1 : -1)) return 0;
            for (int y=0;y<200;++y) for (int x=0;x<320;++x) {
                unsigned char expected=0xe7;
                if (x>=cases[c].left && x<cases[c].left+cases[c].width &&
                    y>=33+cases[c].top && y<33+cases[c].top+cases[c].height) {
                    int sx=cases[c].sourceX+x-cases[c].left;
                    const int sy=y-33-cases[c].top;
                    unsigned char pixel;
                    if (flipped) {
                        int content=record==88 ? 116 : record==87 ? 136 : cases[c].stride;
                        int shift=record==88 ? 11 : record==87 ? 8 : 0;
                        pixel=sx>=content ? 10 : source->pixels[sy*cases[c].stride+cases[c].stride-1-sx-shift];
                    } else pixel=source->pixels[sy*cases[c].stride+sx];
                    if (cases[c].center || pixel!=10) expected=pixel;
                }
                if (framebuffer[y*320+x]!=expected) {
                    fprintf(stderr,"%s legacy wall capability%d parity%d case%zu pixel%d,%d got%u expected%u\n",
                        edition,capability,parity,c,x,y,framebuffer[y*320+x],expected);
                    return 0;
                }
            }
        }
        printf("PASS: original %s MEDIA009 capability%d eleven full wall rasters both parities\n",edition,capability);
    }
    for (int i=0;i<5;++i) if (source_pixel_hash(originals[i])!=hashes[i]) return 0;
    state->world.party.mapX=mapX;
    state->world.party.mapY=mapY;
    state->world.party.direction=direction;
    return 1;
}

/* Original demo dm contains the complete source G0021 RGB4 table at
 * file0x1142. Compare the renderer's actual RGB8 palette, not a copy of the
 * C constants, and preserve the real frame's pixel indices through copper
 * tagging at all six source light levels and the inventory switch. */
static int check_original_amiga_palette(
    M11_GameViewState* state, const char* archive,
    const unsigned char* originalFrame)
{
    char programPath[M12_ASSET_DATA_DIR_CAPACITY];
    unsigned char* program = NULL;
    size_t programBytes = 0;
    unsigned char frame[320 * 200];
    uint8_t rgb8[256][3];
    int ok = 0;
    const int length = snprintf(programPath, sizeof(programPath), "%s::dm", archive);
    if (length < 0 || (size_t)length >= sizeof(programPath) ||
        !asset_file_matches_md5(programPath,"f402d7fe70d1df20141e6e520a242f74") ||
        !asset_read_path_alloc(programPath,&program,&programBytes) ||
        programBytes != 163236u) goto done;
    for (int inventory = 0; inventory < 2; ++inventory) {
        for (int level = 0; level < 6; ++level) {
            memcpy(frame,originalFrame,sizeof(frame));
            if (!M11_GameView_ProbeApplyDm1AmigaRuntimePalette(
                    frame,320,200,level,inventory) ||
                !M11_Render_CopyIndexedPaletteRgb8(rgb8)) goto done;
            for (int raw = 0; raw < 256; ++raw) {
                const int bank = raw >> 4;
                const size_t offset = 0x1142u + 2u *
                    ((size_t)(bank >= 1 && bank <= 6 ? bank - 1 : 0) * 16u + (unsigned)(raw & 15));
                const unsigned int source = ((unsigned)program[offset] << 8) | program[offset+1];
                for (int channel = 0; channel < 3; ++channel) {
                    const unsigned char expected = (unsigned char)(((source >> (8-4*channel)) & 15u) * 17u);
                    if (rgb8[raw][channel] != expected) goto done;
                }
            }
            for (int y = 0; y < 200; ++y) {
                const int bank = !inventory && y >= 31 && y < 170 ? level + 1 : 0;
                for (int x = 0; x < 320; ++x) {
                    const unsigned char expected = (unsigned char)
                        ((bank << 4) | (originalFrame[y*320+x] & 15));
                    if (frame[y*320+x] != expected) goto done;
                }
            }
        }
    }
    /* Verify the public live Draw actually publishes the source palette
     * and full-width band tags, rather than only the test producer. */
    M11_GameView_Draw(state,frame,320,200);
    if (!M11_Render_CopyIndexedPaletteRgb8(rgb8)) goto done;
    for (int y = 0; y < 200; ++y) {
        const int bank = y >= 31 && y < 170 ? M11_GameView_GetDungeonPaletteIndex(state) + 1 : 0;
        for (int x = 0; x < 320; ++x) {
            if ((frame[y*320+x] >> 4) != bank) goto done;
        }
    }
    if (rgb8[15][0] != 255 || rgb8[15][1] != 255 || rgb8[15][2] != 255 ||
        rgb8[2][0] != 136 || rgb8[2][1] != 136 || rgb8[2][2] != 136) goto done;
    puts("PASS: original demo executable RGB4 palette all256 RGB8 entries, six light levels, copper boundaries and inventory switch");
    ok = 1;
done:
    free(program);
    if (!ok) fprintf(stderr,"original Amiga palette/copper oracle failed\n");
    return ok;
}

static int check_original_legacy_arrows(const char *env_name,
                                        const char *edition,
                                        const char *graphics_md5,
                                        int atari)
{
    const char *path = getenv(env_name);
    const M12_AssetVersionStatus *version;
    M12_AssetStatus *scan;
    M11_GameViewState *state;
    M11_GameLaunchSpec spec = {0};
    const M11_AssetSlot *arrows;
    unsigned char framebuffer[320 * 200];
    char runtime[M12_ASSET_DATA_DIR_CAPACITY];
    int index, result = 0, nonblack = 0;
    if (!path || !path[0]) return 1;
    scan = calloc(1, sizeof(*scan));
    state = calloc(1, sizeof(*state));
    if (!scan || !state) { free(scan); free(state); return 0; }
    M11_GameView_Init(state);
    M12_AssetStatus_ScanGame(scan, path, "dm1");
    index = M12_AssetStatus_FindVersionIndex("dm1", edition);
    version = index < 0 ? NULL :
        M12_AssetStatus_GetVersion(scan, "dm1", (size_t)index);
    if (!version || !version->matched ||
        strcmp(version->matchedMd5, graphics_md5) ||
        !M12_AssetStatus_PrepareDM1RuntimeVersion(scan, edition,
                                               runtime, sizeof(runtime))) goto done;
    spec.title = "Dungeon Master";
    spec.gameId = "dm1";
    spec.sourceId = "dm1";
    spec.dataDir = runtime;
    spec.verifiedAssetPath = version->matchedPath;
    spec.verifiedAssetMd5 = version->matchedMd5;
    if (!M11_GameView_Start(state, &spec) ||
        (atari ? !state->assetLoader.atariStDm1 :
         (!state->assetLoader.legacyDm1 || !state->assetLoader.legacyBigEndian)))
        goto done;
    arrows = M11_AssetLoader_Load(&state->assetLoader, 13);
    if (!arrows || !arrows->loaded || !arrows->pixels ||
        arrows->width != 96 || arrows->height != 45) goto done;
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(state, framebuffer, 320, 200);
    for (int y = 0; y < 45; ++y) {
        for (int x = 0; x < 96; ++x) {
            unsigned char source = arrows->pixels[y * 96 + x] & 15;
            if ((framebuffer[(124 + y) * 320 + 224 + x] & 15) != source)
                goto done;
            nonblack += source != 0;
        }
    }
    if (!nonblack) goto done;
    if (!check_original_legacy_walls(state,edition)) goto done;
    if (atari && (!check_original_door_orientation(&spec,edition) ||
        !check_original_native_item_pose(&spec,edition) ||
        !check_original_native_cast(&spec,edition) ||
        !check_original_native_objects(state,edition) ||
        !check_original_native_floor_ornaments(state,edition) ||
        !check_original_native_wall_ornaments(state,edition))) goto done;
    if (atari && (!check_original_legacy_materials(state,edition) ||
        !asset_file_matches_md5(state->assetLoader.graphicsDatPath,graphics_md5))) goto done;
    if (!atari && !check_original_amiga_palette(state,path,framebuffer)) goto done;
    printf("PASS: original %s C013 matches all 4320 presented indices\n", edition);
    {
        static const int turn_x[4] = { 257, 243, 314, 300 };
        for (int click = 0; click < 4; ++click) {
            int direction, expected;
            M11_GameView_Shutdown(state);
            M11_GameView_Init(state);
            if (!M11_GameView_Start(state, &spec)) goto done;
            direction = state->world.party.direction;
            expected = (direction + (click < 2 ? 3 : 1)) & 3;
            if (M11_GameView_HandlePointer(state, turn_x[click], 135, 1) !=
                    M11_GAME_INPUT_REDRAW ||
                state->world.party.direction != expected) {
                fprintf(stderr, "FAIL: %s turn click at %d,135 direction %d expected %d\n",
                    edition, turn_x[click], state->world.party.direction, expected);
                goto done;
            }
        }
        printf("PASS: original %s native turn edges and centers change direction\n", edition);
    }
    result = 1;
done:
    if (!result) fprintf(stderr, "FAIL: original %s native movement arrows\n", edition);
    M11_GameView_Shutdown(state);
    free(state);
    free(scan);
    return result;
}

/* Independent original I34E C696/F0635/F0791 oracle. Only the source
 * record forms actually used by these wall ornaments are admitted. */
static unsigned int pc_ornament_u16(const unsigned char* p)
{
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
}

static const unsigned char* pc_ornament_record(const unsigned char* bytes,
    size_t size, int index)
{
    const size_t base = 0x47a6fu;
    size_t cursor, count;
    if (size < base + 4 || pc_ornament_u16(bytes + base) != 0xfc0du) return NULL;
    count = pc_ornament_u16(bytes + base + 2);
    if (count > 256 || size - base - 4 < count * 4) return NULL;
    cursor = base + 4 + count * 4;
    for (size_t i = 0; i < count; ++i) {
        const int first = (int)pc_ornament_u16(bytes + base + 4 + i * 4);
        const int last = (int)pc_ornament_u16(bytes + base + 6 + i * 4);
        size_t length;
        if (last < first) return NULL;
        length = (size_t)(last - first + 1) * 8;
        if (cursor > size || length > size - cursor) return NULL;
        if (index >= first && index <= last) return bytes + cursor + (index - first) * 8;
        cursor += length;
    }
    return NULL;
}

static int pc_ornament_oracle(M11_GameViewState* state,
    const unsigned char* original, size_t originalSize,
    int global, int set, int view, unsigned char* expected,
    int* outGraphic, int* outX, int* outY, int* outWidth, int* outHeight)
{
    static const unsigned char d3[16] = {0,0,12,3,4,3,0,6,3,9,10,11,0,1,0,2};
    static const unsigned char d2[16] = {0,12,1,3,4,3,6,7,5,9,10,11,0,2,14,13};
    const int sourceView = view >= 13 ? view - 13 : view + 2;
    const int side = view == 0 || view == 1 || view == 5 || view == 6 ||
                     view >= 13;
    const int flip = view == 1 || view == 6 || view == 11 || view == 14;
    const int graphic = 259 + global * 2 + !side;
    const int scaleX = view >= 13 ? 30 : view < 5 ? 14 : view < 10 ? 21 : 32;
    const int scaleY = view >= 13 ? 14 : scaleX;
    const unsigned char* palette = view >= 13 || view < 5 ? d3 : view < 10 ? d2 : NULL;
    const unsigned char* record = pc_ornament_record(original, originalSize, 1004 + set * 15 + sourceView);
    const unsigned char* parent = pc_ornament_record(original, originalSize, 4);
    const unsigned char* root = pc_ornament_record(original, originalSize, 3);
    const M11_AssetSlot* slot = M11_AssetLoader_Load(&state->assetLoader, (unsigned)graphic);
    int type, width, height, left, top;
    unsigned int stepX, stepY;
    if (!record || !parent || !root || !slot || !slot->pixels ||
        pc_ornament_u16(record + 2) != 4 || pc_ornament_u16(parent) != 1 ||
        pc_ornament_u16(parent + 2) != 3 || pc_ornament_u16(parent + 4) ||
        pc_ornament_u16(parent + 6) || pc_ornament_u16(root) != 9 ||
        pc_ornament_u16(root + 2) || pc_ornament_u16(root + 4) != 224 ||
        pc_ornament_u16(root + 6) != 136) return 0;
    type = (int)pc_ornament_u16(record);
    width = (slot->width * scaleX + scaleX / 2) >> 5;
    height = (slot->height * scaleY + scaleY / 2) >> 5;
    if (width <= 0 || height <= 0) return 0;
    left = (short)pc_ornament_u16(record + 4) - ((width + 1) >> 1);
    top = (short)pc_ornament_u16(record + 6);
    if (type == 0) top -= (height + 1) >> 1;
    else if (type == 7) top -= height - 1;
    else if (type != 5) return 0;
    stepX = ((unsigned int)slot->width << 6) / (unsigned int)width;
    stepY = ((unsigned int)slot->height << 6) / (unsigned int)height;
    for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        const int dx = left + x, dy = top + y;
        const unsigned int sx = (stepX / 2 + (unsigned int)(flip ? width - 1 - x : x) * stepX) >> 6;
        const unsigned int sy = (stepY / 2 + (unsigned int)y * stepY) >> 6;
        unsigned char color;
        if (sx >= slot->width || sy >= slot->height) return 0;
        color = slot->pixels[sy * slot->width + sx];
        if (palette) color = palette[color & 15];
        if (dx >= 0 && dx < 224 && dy >= 0 && dy < 136 && color != 10)
            expected[(dy + 33) * 320 + dx] = color;
    }
    *outGraphic = graphic;
    *outX = left < 0 ? 0 : left;
    *outY = (top < 0 ? 0 : top) + 33;
    *outWidth = (left + width > 224 ? 224 : left + width) - *outX;
    *outHeight = (top + height > 136 ? 136 : top + height) - (*outY - 33);
    if (*outWidth < 0) *outWidth = 0;
    if (*outHeight < 0) *outHeight = 0;
    return 1;
}

static int check_original_pc34_wall_ornaments(M11_GameViewState* state, const char* path)
{
    /* ReDMCSB DUNVIEW.C G0194, MEDIA720 I34E. Keep this independent
     * of the production coordinate-set lookup so all 60 selectors are checked.
     * C696 and every bitmap are read from the authenticated local media. */
    static const unsigned char coordinateSets[60] = {
        7, 1, 1, 1, 0, 0, 0, 8, 0, 8, 0, 2,
        2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 1,
        1, 1, 1, 1, 4, 4, 4, 5, 0, 0, 1, 0,
        0, 0, 2, 0, 0, 0, 0, 2, 6, 6, 6, 6
    };
    unsigned char actual[64000], expected[64000];
    unsigned char* original = NULL;
    size_t size = 0;
    int result = 0, cases = 0;
    if (!asset_read_path_alloc(path, &original, &size)) return 0;
    for (size_t i = 0; i < sizeof(coordinateSets) / sizeof(coordinateSets[0]); ++i)
    for (int view = 0; view < 15; ++view) {
        M11_Dm1WallOrnamentHostPresentationReceipt receipt;
        int graphic, x, y, width, height;
        memset(actual, 0x55, sizeof(actual));
        memset(expected, 0x55, sizeof(expected));
        int drawn;
        if (!pc_ornament_oracle(state, original, size, (int)i, coordinateSets[i], view,
                expected, &graphic, &x, &y, &width, &height)) {
            fprintf(stderr, "PC34 original oracle unavailable global%d view%d\n", (int)i, view);
            goto done;
        }
        drawn = M11_GameView_ProbeDrawDm1WallOrnamentAt(state, actual, 320, 200,
            (int)i, view);
        M11_GameView_GetDm1WallOrnamentHostPresentationReceipt(&receipt);
        if (!width || !height) {
            if (drawn || receipt.valid || memcmp(actual, expected, sizeof(actual))) goto done;
            ++cases;
            continue;
        }
        if (!drawn || !receipt.valid || receipt.graphicIndex != graphic || receipt.viewWallIndex != view ||
            receipt.destinationX != x || receipt.destinationY != y ||
            receipt.width != width || receipt.height != height) {
            fprintf(stderr, "PC34 original F0107 geometry global%d view%d got%d (%d,%d,%d,%d) expected%d (%d,%d,%d,%d)\n",
                (int)i, view, receipt.graphicIndex, receipt.destinationX, receipt.destinationY,
                receipt.width, receipt.height, graphic, x, y, width, height);
            goto done;
        }
        for (size_t pixel = 0; pixel < sizeof(actual); ++pixel) if (actual[pixel] != expected[pixel]) {
            fprintf(stderr, "PC34 original F0107 global%d view%d pixel%zu,%zu got%u expected%u\n",
                (int)i, view, pixel % 320, pixel / 320, actual[pixel], expected[pixel]);
            goto done;
        }
        ++cases;
    }
    printf("PASS: original PC34 F0107 %d full-raster source C696 views, native side/front, scale, C10 and viewport clipping\n", cases);
    result = 1;
done:
    free(original);
    return result;
}

static int check_original_pc34_trace_receipts(M11_GameViewState* state,
                                             M11_BootProbeReceipt* outFull)
{
    M11_BootProbeReceipt full, light, again, normalized;
    const size_t captureStart = offsetof(M11_BootProbeReceipt, dm1HoCFullGraphicsReady);
    const size_t captureBytes = offsetof(M11_BootProbeReceipt, startupInitializeV2Runtime) - captureStart;
    const unsigned char* lightBytes = (const unsigned char*)&light;
    if (!M11_GameView_GetBootProbeReceipt(state,&full) ||
        !M11_GameView_GetStartupTraceReceipt(state,&light) ||
        !M11_GameView_GetBootProbeReceipt(state,&again)) return 0;
    for (size_t i = 0; i < captureBytes; ++i) {
        if (lightBytes[captureStart+i]) {
            fprintf(stderr,"PC34 lightweight trace published capture byte%zu\n",i);
            return 0;
        }
    }
    normalized = full;
    memset((unsigned char*)&normalized+captureStart,0,captureBytes);
    if (memcmp(&normalized,&light,sizeof(light)) || memcmp(&full,&again,sizeof(full)) ||
        light.partyX != state->world.party.mapX || light.partyY != state->world.party.mapY ||
        light.partyDir != state->world.party.direction ||
        light.runtimeTick != (int)state->world.gameTick) {
        fprintf(stderr,"PC34 lightweight/full startup receipt mismatch or mutated full capture\n");
        return 0;
    }
    *outFull = full;
    return 1;
}

/* Exercise the actual CPU nearest presentation with a completed original
 * HoC page. Division here is independent of the production remainder walk. */
static int check_original_pc34_presented_rgba(M11_GameViewState* state,
                                             const unsigned char frame[64000])
{
    static const int sizes[][2] = {{640,400},{1920,1080},{853,479},{157,93},{3840,2160}};
    int result = 0;
    unsigned char source[64000], rgb[256][3];
    M11_BootProbeReceipt before, after;
    if (M11_Render_IsInitialized() ||
        M11_Render_Init(640,400,0) != M11_RENDER_OK) return 0;
    if (M11_Render_SetScaleFilter(M11_SCALE_FILTER_NEAREST) != M11_RENDER_OK ||
        M11_Render_SetDisplayAspectMode(M11_DISPLAY_ASPECT_CONTENT) != M11_RENDER_OK)
        goto done;
    for (size_t route = 0; route < sizeof(sizes)/sizeof(sizes[0]); ++route) {
        const int wantedW = sizes[route][0], wantedH = sizes[route][1];
        int width = 0, height = 0;
        const unsigned char* actual;
        if (M11_Render_SetWindowSize(wantedW,wantedH) != M11_RENDER_OK) goto done;
        M11_GameView_Draw(state,source,320,200);
        if (memcmp(frame,source,sizeof(source)) ||
            !M11_Render_CopyIndexedPaletteRgb8(rgb) ||
            M11_Render_PresentIndexedToResolution(source,320,200,wantedW,wantedH) != M11_RENDER_OK ||
            memcmp(frame,source,sizeof(source))) goto done;
        if (!check_original_pc34_trace_receipts(state,&before)) goto done;
        actual = M11_Render_GetPresentedRGBA(&width,&height);
        if (!actual || width != wantedW || height != wantedH) {
            fprintf(stderr,"PC34 RGBA requested%dx%d actual%dx%d\n",wantedW,wantedH,width,height);
            goto done;
        }
        for (int y = 0; y < height; ++y) {
            const size_t sy = (size_t)y*200u/(size_t)height;
            for (int x = 0; x < width; ++x) {
                const size_t sx = (size_t)x*320u/(size_t)width;
                const unsigned char color = frame[sy*320u+sx];
                const unsigned char* pixel = actual+((size_t)y*width+x)*4u;
                if (pixel[0] != rgb[color][0] || pixel[1] != rgb[color][1] ||
                    pixel[2] != rgb[color][2] || pixel[3] != 255) {
                    fprintf(stderr,"PC34 RGBA %dx%d mismatch(%d,%d) source(%zu,%zu) index%u\n",
                        width,height,x,y,sx,sy,color);
                    goto done;
                }
            }
        }
        printf("PASS: original PC34 HoC complete nearest RGBA %dx%d (%zu bytes), independent floor sampling and source palette\n",
            width,height,(size_t)width*height*4u);
    }
    if (!state->dm1V1MovementOutcomeSerial || state->dm1V1MovementOutcomeCounter) {
        fprintf(stderr,"PC34 movement diagnostic identity/timing invalid with debug disabled\n");
        goto done;
    }
    {
        const uint64_t previousSerial = state->dm1V1MovementOutcomeSerial;
        state->debugMovementTraceEnabled = 1;
        if (!replay_native_cast_route(state,"R") ||
            state->dm1V1MovementOutcomeSerial <= previousSerial ||
            !state->dm1V1MovementOutcomeCounter) {
            fprintf(stderr,"PC34 movement outcome did not publish fresh debug timing\n");
            goto done;
        }
        state->debugMovementTraceEnabled = 0;
    }
    M11_GameView_Draw(state,source,320,200);
    if (!memcmp(frame,source,sizeof(source)) ||
        M11_Render_SetWindowSize(640,400) != M11_RENDER_OK ||
        M11_Render_PresentIndexedToResolution(source,320,200,640,400) != M11_RENDER_OK ||
        !check_original_pc34_trace_receipts(state,&after) ||
        after.partyDir != ((before.partyDir+1)&3) ||
        after.runtimeTick <= before.runtimeTick ||
        (before.dm1HoCPresentedCaptureHash &&
         after.dm1HoCPresentedCaptureHash == before.dm1HoCPresentedCaptureHash)) {
        fprintf(stderr,"PC34 explicit capture receipt stale after original turn/present\n");
        goto done;
    }
    printf("PASS: original PC34 lightweight/full startup receipts match, capture omitted only in trace, turn %d->%d tick%d->%d capturehash%u->%u\n",
        before.partyDir,after.partyDir,before.runtimeTick,after.runtimeTick,
        before.dm1HoCPresentedCaptureHash,after.dm1HoCPresentedCaptureHash);
    result = 1;
done:
    M11_Render_Shutdown();
    return result;
}

/* Original I34E C696 1093 and 737, DUNVIEW F0107:3913-3928.
 * This oracle uses full native C346 and the selected C026 portrait, never
 * the production ornament plan or its perspective palette mapping. */
static int check_original_pc34_front_mirror(const M11_GameLaunchSpec* spec)
{
    M11_GameViewState* state = calloc(1, sizeof(*state));
    unsigned char frame[64000], rgb[256][3];
    unsigned char* original = NULL;
    size_t originalSize = 0;
    const M11_AssetSlot *mirror, *portraits;
    const unsigned char *zone, *portraitZone;
    /* ReDMCSB VIDEODRV.C G8175 set 8/set 12, row C00_LIGHT0.
     * DUNVIEW.C F0093/F0097 installs these for colors 9/10 on a map
     * with no allowed creature types (the original Hall map 0). */
    static const unsigned char replacementRgb6[2][3] = {
        {0x38, 0x28, 0x00}, {0x30, 0x20, 0x18}
    };
    int result = 0, pixels = 0, portraitPixels = 0;
    if (!state) return 0;
    M11_GameView_Init(state);
    if (!asset_read_path_alloc(spec->verifiedAssetPath, &original, &originalSize) ||
        !M11_GameView_Start(state, spec) ||
        !replay_native_cast_route(state, "UUUUULLLDDDDDLLULLULLLLLDLRR")) goto done;
    M11_GameView_Draw(state, frame, 320, 200);
    if (state->world.party.mapIndex != 0 || state->world.party.mapX != 14 ||
        state->world.party.mapY != 3 || state->world.party.direction != 0 ||
        M11_GameView_GetFrontMirrorOrdinal(state) != 5 ||
        !state->world.dungeon ||
        state->world.dungeon->header.mapCount == 0 ||
        state->world.dungeon->maps[0].creatureTypeCount != 0) {
        fprintf(stderr, "PC34 initial mirror pose (%d,%d,%d,%d) ordinal%d\n",
            state->world.party.mapIndex, state->world.party.mapX,
            state->world.party.mapY, state->world.party.direction,
            M11_GameView_GetFrontMirrorOrdinal(state));
        goto done;
    }
    zone = pc_ornament_record(original, originalSize, 1093);
    portraitZone = pc_ornament_record(original, originalSize, 737);
    mirror = M11_AssetLoader_Load(&state->assetLoader, 346);
    portraits = M11_AssetLoader_Load(&state->assetLoader, 26);
    if (!zone || !portraitZone || !mirror || !portraits ||
        !mirror->pixels || !portraits->pixels || mirror->width != 48 ||
        mirror->height != 43 || portraits->width != 256 || portraits->height != 87 ||
        pc_ornament_u16(zone) != 0 || pc_ornament_u16(zone+2) != 4 ||
        pc_ornament_u16(zone+4) != 112 || pc_ornament_u16(zone+6) != 51 ||
        pc_ornament_u16(portraitZone) != 15 || pc_ornament_u16(portraitZone+2) != 4 ||
        pc_ornament_u16(portraitZone+4) != 0 || pc_ornament_u16(portraitZone+6) != 35)
        goto done;
    M11_GameView_Draw(state, frame, 320, 200);
    if (!M11_Render_CopyIndexedPaletteRgb8(rgb)) goto done;
    for (int y = 0; y < 43; ++y) {
        for (int x = 0; x < 48; ++x) {
            const int dx = 88+x, dy = 29+y;
            unsigned char color = mirror->pixels[y*48+x] & 15;
            int portrait = 0;
            if (dx >= 96 && dx < 128 && dy >= 35 && dy < 64) {
                const unsigned char pc = portraits->pixels[(dy-35)*256+160+dx-96] & 15;
                if (pc != 1) { color = pc; portrait = 1; }
            }
            if (!portrait && color == 10) continue;
            if (frame[(dy+33)*320+dx] != (unsigned char)(16 | color)) {
                fprintf(stderr, "PC34 C127 native pixel(%d,%d) got%u expected%u portrait%d\n",
                    dx,dy,frame[(dy+33)*320+dx],16|color,portrait);
                goto done;
            }
            for (int channel = 0; channel < 3; ++channel) {
                const unsigned int level = M11_GameView_GetDungeonPaletteIndex(state);
                unsigned int dac;
                if (level > 5) goto done;
                dac = color == 9 || color == 10
                    ? replacementRgb6[color - 9][channel]
                    : G9010_auc_VgaPaletteAll_Compat[level][color][channel] >> 2;
                if (rgb[16|color][channel] != (unsigned char)((dac<<2)|(dac>>4)))
                    goto done;
            }
            ++pixels;
            portraitPixels += portrait;
        }
    }
    if (!pixels || !portraitPixels ||
        !check_original_pc34_presented_rgba(state, frame)) goto done;
    printf("PASS: original PC34 HoC(14,3,N) C127 ordinal5 native346 48x43@(88,29), C026 32x29@(96,35), %d source pixels (%d portrait), source replacement bank16 RGB\n", pixels, portraitPixels);
    result = 1;
done:
    free(original);
    M11_GameView_Shutdown(state);
    free(state);
    return result;
}

static int check_original_pc34_live_wall_ornament(const M11_GameLaunchSpec* spec)
{
    M11_GameViewState* state = calloc(1, sizeof(*state));
    unsigned char actual[64000], expected[64000], rgb[256][3];
    unsigned char* original = NULL;
    size_t originalSize = 0;
    M11_Dm1WallOrnamentHostPresentationReceipt receipt;
    /* ReDMCSB VIDEODRV.C G8175 default sets 8/12 at C00_LIGHT0.
     * Hall map 0 has no creature types to override F0093 colors 9/10. */
    static const unsigned char replacementRgb6[2][3] = {
        {0x38, 0x28, 0x00}, {0x30, 0x20, 0x18}
    };
    int result = 0, graphic, left, top, width, height, opaque = 0;
    int mapX = -1, mapY = -1, elementType = -1, ordinal = -1;
    int portrait = -1, inscription = -1, floor = -1;
    unsigned char rawSquare = 0;
    if (!state) return 0;
    M11_GameView_Init(state);
    if (!asset_read_path_alloc(spec->verifiedAssetPath, &original, &originalSize) ||
        !M11_GameView_Start(state, spec) || state->world.party.championCount ||
        !replay_native_cast_route(state, "UUUUULLLDDDDDLLULLULLLLLDLRR") ||
        state->world.party.mapX != 14 || state->world.party.mapY != 3 ||
        state->world.party.direction != 0 ||
        M11_GameView_HandlePointerButton(state, 112, 83, M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_IGNORED ||
        !state->candidateMirrorPanelActive || state->candidateMirrorOrdinal != 5 ||
        M11_GameView_HandlePointerButton(state, 130, 115, M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_IGNORED ||
        state->world.party.championCount != 1 ||
        !replay_native_cast_route(state, "DLLLDDDLLDDLLLLLDDDDDD")) goto done;
    M11_GameView_Draw(state, actual, 320, 200);
    if (M11_GameView_HandlePointerButton(state, 66, 160, M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_IGNORED ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state) != 0x280bu ||
        M11_GameView_HandlePointerButton(state, 80, 80, M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_IGNORED ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state) != THING_NONE ||
        state->world.projectiles.count != 1 || state->world.party.mapIndex != 0 ||
        state->world.party.mapX != 4 || state->world.party.mapY != 15 ||
        state->world.party.direction != 0 || state->world.gameTick != 301) {
        fprintf(stderr, "PC34 original wall ornament route failed at(%d,%d,%d) tick%u\n",
            state->world.party.mapX, state->world.party.mapY, state->world.party.direction, state->world.gameTick);
        goto done;
    }
    M11_GameView_Draw(state, actual, 320, 200);
    {
        M11_Dm1WallSensorDrawFrameReceipt sensorFrame;
        int found = 0;
        M11_GameView_GetDm1WallSensorDrawFrameReceipt(&sensorFrame);
        if (!sensorFrame.valid || sensorFrame.mapIndex != 0 ||
            sensorFrame.partyX != 4 || sensorFrame.partyY != 15 ||
            sensorFrame.direction != 0 || sensorFrame.overflow) goto done;
        for (int draw = 0; draw < sensorFrame.count; ++draw) {
            const M11_Dm1WallSensorDrawEntry* entry = &sensorFrame.entries[draw];
            if (entry->mapX == 3 && entry->mapY == 14 &&
                entry->viewWallIndex == 10 && entry->sensorThing == 0x4c07u) {
                if (!entry->opaqueWritePixelCount ||
                    entry->opaqueWritePixelCount < entry->changedPixelCount)
                    goto done;
                if (getenv("FIRESTAFF_DM1_SENSOR_FINAL_THING") &&
                    (!entry->finalCompareValid ||
                     entry->changedPixelCount != 526 ||
                     entry->finalSameValueCount != 521 ||
                     entry->finalDifferentValueCount != 5)) goto done;
                found = 1;
            }
        }
        if (!found) goto done;
    }
    if (getenv("FIRESTAFF_DM1_SENSOR_RECEIPT_ONLY")) {
        result = 1;
        goto done;
    }
    if (!M11_GameView_ProbeViewportCellClass(state, 1, -1,
            &mapX, &mapY, &rawSquare, &elementType, NULL, NULL, NULL) ||
        !M11_GameView_ProbeViewportRenderMetadata(state, 1, -1,
            &mapX, &mapY, &elementType, &ordinal, &portrait,
            &inscription, &floor) ||
        mapX != 3 || mapY != 14 || rawSquare != 0x10 || ordinal != 8 ||
        !state->ornamentCacheLoaded[0] || state->wallOrnamentIndices[0][7] != 46 ||
        !state->world.dungeon || state->world.dungeon->maps[0].creatureTypeCount != 0)
        goto done;
    memset(expected, 0x55, sizeof(expected));
    if (!pc_ornament_oracle(state, original, originalSize, 46, 1, 10,
            expected, &graphic, &left, &top, &width, &height) ||
        graphic != 352 || left != 34 || top != 67 ||
        width != 24 || height != 53) goto done;
    M11_GameView_GetDm1WallOrnamentHostPresentationReceipt(&receipt);
    if (!receipt.valid || receipt.globalOrnamentIndex != 46 || receipt.viewWallIndex != 10 ||
        receipt.graphicIndex != 352 || receipt.destinationX != left || receipt.destinationY != top ||
        receipt.width != 24 || receipt.height != 53 || receipt.sourceScaleX32 != 32 ||
        receipt.sourceScaleY32 != 32 || receipt.paletteMapValid) {
        fprintf(stderr, "PC34 original live wall receipt global%d view%d graphic%d rect%d,%d %dx%d\n",
            receipt.globalOrnamentIndex, receipt.viewWallIndex, receipt.graphicIndex,
            receipt.destinationX, receipt.destinationY, receipt.width, receipt.height);
        goto done;
    }
    /* F0128 draws D1R/D1C after D1L, so compare this isolated F0107 raster
     * with the original-media oracle instead of mistaking later source-order
     * overdraw in the completed frame for a wall-ornament raster defect. */
    memset(actual, 0x55, sizeof(actual));
    if (!M11_GameView_ProbeDrawDm1WallOrnamentAt(
            state, actual, 320, 200, 46, 10)) goto done;
    M11_GameView_GetDm1WallOrnamentHostPresentationReceipt(&receipt);
    if (!receipt.valid || receipt.globalOrnamentIndex != 46 ||
        receipt.viewWallIndex != 10 || receipt.graphicIndex != 352 ||
        receipt.destinationX != left || receipt.destinationY != top ||
        receipt.width != width || receipt.height != height) goto done;
    for (int y = 0; y < 200; ++y) for (int x = 0; x < 320; ++x) {
        const size_t i = (size_t)y * 320 + x;
        if (expected[i] == 0x55) continue;
        if (actual[i] != expected[i]) {
            fprintf(stderr, "PC34 original isolated F0107 pixel%d,%d got%u expected%u\n",
                x, y, actual[i], expected[i]);
            goto done;
        }
        ++opaque;
    }
    /* Verify the source VGA palette separately: the isolated F0107 probe
     * compares pre-transport palette indices, while the live frame is banked. */
    if (!opaque || !M11_Render_CopyIndexedPaletteRgb8(rgb)) goto done;
    {
        const unsigned int level = M11_GameView_GetDungeonPaletteIndex(state);
        if (level != 0) goto done;
        for (int color = 0; color < 16; ++color) for (int channel = 0; channel < 3; ++channel) {
            const unsigned int dac = color == 9 || color == 10
                ? replacementRgb6[color - 9][channel]
                : G9010_auc_VgaPaletteAll_Compat[level][color][channel] >> 2;
            if (rgb[color + 16][channel] != (unsigned char)((dac << 2) | (dac >> 4))) goto done;
        }
    }
    printf("PASS: original PC34 HoC(4,15,N) D1L-right samples (3,14), sensor ordinal8 -> global46/graphic352, isolated F0107 raster %dx%d with %d opaque original pixels and bank16\n", width, height, opaque);
    result = 1;
done:
    free(original);
    M11_GameView_Shutdown(state);
    free(state);
    return result;
}

/* Original I34E DUNGEON.DAT (MD5 766450c940651fc021c92fe5d0d0b3a6)
 * map 2 (29,25) is a closed fake wall with bit 3 set. ReDMCSB
 * DUNGEON.C F0172 skips F0171 random ornaments on 3.x fake walls,
 * regardless of that bit. These three source squares exercise that rule. */
static int check_original_pc34_fake_wall_random_ornament(const M11_GameLaunchSpec* spec)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    static const struct { int map, x, y, square; } cases[] = {
        {2, 29, 25, 0xc8}, {1, 14, 29, 0xc0}, {11, 24, 9, 0xc4}
    };
    M11_GameViewState* state = calloc(1, sizeof(*state));
    int ok = 0;
    if (!state) return 0;
    M11_GameView_Init(state);
    if (!M11_GameView_Start(state, spec) || !state->world.dungeon ||
        state->world.dungeon->header.mapCount <= 11) goto done;
    state->camera_offset_x = state->camera_offset_y = 0;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        const int map = cases[i].map;
        const struct DungeonMapDesc_Compat* desc = &state->world.dungeon->maps[map];
        const unsigned char* squares = state->world.dungeon->tiles[map].squareData;
        if (!squares || cases[i].x >= desc->width ||
            cases[i].y >= desc->height ||
            squares[cases[i].x * desc->height + cases[i].y] != cases[i].square)
            goto done;
        for (int dir = 0; dir < 4; ++dir) {
            int x = -1, y = -1, squareType = -1, ordinal = -1;
            state->world.party.mapIndex = map;
            state->world.party.mapX = cases[i].x - dx[dir];
            state->world.party.mapY = cases[i].y - dy[dir];
            state->world.party.direction = dir;
            if (!M11_GameView_ProbeViewportRenderMetadata(state, 1, 0, &x, &y,
                    &squareType, &ordinal, NULL, NULL, NULL) ||
                x != cases[i].x || y != cases[i].y || squareType != 6 ||
                (ordinal > 0 ? ordinal : 0) != 0) {
                fprintf(stderr, "PC34 fake wall map%d dir%d got ordinal%d\n", map, dir, ordinal);
                goto done;
            }
        }
    }
    ok = 1;
done:
    M11_GameView_Shutdown(state);
    free(state);
    return ok;
}

static int check_original_pc34_unguarded_item(const M11_GameLaunchSpec* spec)
{
    M11_GameViewState* state=calloc(1,sizeof(*state));
    unsigned char frame[320u*200u],rgba[27u*10u*4u],indexed[27u*10u];
    M11_Dm1FloorItemHostPresentationReceipt item={0};
    unsigned int width=0,height=0,opaque=0,finalMatches=0;
    int key=-1,ok=0;
    const struct DungeonMapDesc_Compat* map;
    const struct DungeonMapTiles_Compat* tiles;
    if(!state)return 0;
    M11_GameView_Init(state);
    if(!M11_GameView_Start(state,spec)||!state->world.dungeon||
        !state->world.things)goto done;
    map=&state->world.dungeon->maps[0];
    tiles=&state->world.dungeon->tiles[0];
    if(!map->height||!tiles->squareData||
       tiles->squareData[0*map->height+16]!=0x38u||
       tiles->squareData[0*map->height+17]!=0x0cu||
       tiles->squareData[1*map->height+17]!=0x28u||
       tiles->squareData[2*map->height+17]!=0x28u)goto done;
    {
        const DM1_ViewportWallDrawSpec* d2c=
            dm1_viewport_3d_get_wall_draw_spec_for_square(DM1_VIEW_SQUARE_D2C);
        const DM1_ViewportWallDrawSpec* d1c=
            dm1_viewport_3d_get_wall_draw_spec_for_square(DM1_VIEW_SQUARE_D1C);
        const DM1_ViewportWallDrawSpec* d2r=
            dm1_viewport_3d_get_wall_draw_spec_for_square(DM1_VIEW_SQUARE_D2R);
        const DM1_ViewportWallDrawSpec* d3r=
            dm1_viewport_3d_get_wall_draw_spec_for_square(DM1_VIEW_SQUARE_D3R);
        /* F0128 draws each right-side square before its center wall. The
         * bounded PC34 center wall stops immediately before this F0115
         * item's right-side source rectangle at each depth. */
        if(!d2c||!d1c||!d2r||!d3r||
           d2c->pc34_zone!=709u||d1c->pc34_zone!=712u||
           d2c->runtime_dst_x!=59||d2c->runtime_width!=106||
           d1c->runtime_dst_x!=32||d1c->runtime_width!=160||
           d2c->runtime_dst_x+d2c->runtime_width>=166||
           d1c->runtime_dst_x+d1c->runtime_width>192||
           d2r->runtime_dst_x!=149||d2r->runtime_width!=75||
           d3r->runtime_dst_x!=134||d3r->runtime_width!=83||
           d2r->runtime_dst_x>192||
           d2r->runtime_dst_x+d2r->runtime_width<210||
           d3r->runtime_dst_x>166||
           d3r->runtime_dst_x+d3r->runtime_width<178)goto done;
    }
    {
        /* Read-only CPU depth/material receipt for the two source-visible
         * rectangles. The wall at (0,17) wins depth over the F0115 Thing,
         * although the original final indexed pixels still retain it. */
        static Dm1ModernScene scene;
        static float hdr[448*272*3],dep[448*272],nor[448*272*3],vel[448*272*2];
        static unsigned short ids[448*272];
        Dm1ModernFrame mf={448,272,hdr,dep,nor,vel,ids};
        Dm1ModernCamera cam={0};
        dm1_modern_scene_init(&scene);
        for(int gx=0;gx<map->width;++gx)for(int gy=0;gy<map->height;++gy){
            unsigned char raw=tiles->squareData[gx*map->height+gy];
            int solid=(raw>>5)==0;
            dm1_modern_scene_set_cell(&scene,gx,gy,solid,0);
            scene.sourceClass[gy][gx]=solid?0:1;
        }
        for(int pose=0;pose<2;++pose){
            cam.x=pose==0?2.5f:1.5f;cam.z=17.5f;
            cam.previousX=cam.x;cam.previousZ=cam.z;
            cam.yawRadians=cam.previousYawRadians=3.141592654f;
            cam.fieldOfViewRadians=1.10f;
            if(!dm1_modern_scene_render(&scene,&cam,&mf))goto done;
            int y=pose==0?150:188;
            for(int x=pose==0?330:382;x<=(pose==0?342:422);x+=4)
                if(ids[y*448+x]!=0u||
                   dep[y*448+x]>=(pose==0?2.22f:1.22f))goto done;
            if(pose==0 && (ids[y*448+346]!=1u||
                            dep[y*448+346]<=2.22f))goto done;
        }
        printf("PASS: original item pixels survive where Modern wall depth occludes them at two poses\n");
    }
    if(!map->height||!tiles->squareData||
       F0511_DUNGEON_GetSquareFirstThing_Compat(
           state->world.dungeon,state->world.things,0,0,16)!=0xe8f2u)
        goto done;
    /* Controlled source pose only. No dungeon square or Thing is modified. */
    state->world.partyMapIndex=state->world.newPartyMapIndex=0;
    state->world.party.mapIndex=0;
    state->world.party.mapX=1;
    state->world.party.mapY=16;
    state->world.party.direction=3;
    /* This exact Modern cone is the source guard's accepted corridor case. */
    for(int x=0;x<map->width;++x)for(int y=0;y<map->height;++y){
        int dx=x-1,dz=y-16,forward=-dx,side=-dz;
        unsigned char square;
        unsigned short thing;
        if(forward<=0||forward>5||abs(side)>forward+1)continue;
        if(!dz){
            int blocked=0,steps=abs(dx)*16;
            for(int i=1;i<steps;++i){
                int cx=(int)(1.5f+dx*(float)i/steps);
                if(cx==1||cx==x)continue;
                unsigned char mid=tiles->squareData[cx*map->height+16];
                int element=mid>>5;
                if(element==0||(element==4&&(mid&7)!=0&&(mid&7)!=5)){
                    blocked=1;break;
                }
            }
            if(blocked)continue;
        }
        square=tiles->squareData[x*map->height+y];
        if((square>>5)==4&&(square&7)>=1&&(square&7)<=3)goto done;
        thing=F0511_DUNGEON_GetSquareFirstThing_Compat(
            state->world.dungeon,state->world.things,0,x,y);
        for(int guard=0;guard<64&&thing!=THING_NONE&&thing!=THING_ENDOFLIST;++guard){
            if(THING_GET_TYPE(thing)==THING_TYPE_SENSOR)goto done;
            thing=F0512_DUNGEON_GetThingNext_Compat(state->world.things,thing);
        }
    }
    M11_GameView_Draw(state,frame,320,200);
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&item);
    if(!item.valid||!item.floorItemLane||item.sourceThing!=0xe8f2u||
       item.sourceMapIndex!=0||item.sourceMapX!=0||item.sourceMapY!=16||
       item.sourceCell!=3||item.graphicsId!=527||
       item.destinationX!=72||item.destinationY!=119||
       item.destinationW!=27||item.destinationH!=10||
       item.assetWidth!=27||item.assetHeight!=10||
       item.sourceScaleIndex!=-1||item.sourceScaleUnits!=32||
       item.sourcePaletteIndex!=0||item.sourceMirrored||
       !M11_GameView_CopyDm1FloorItemProjectedIndexed(state,indexed,
           sizeof(indexed),&width,&height,&key)||width!=27u||height!=10u||
       key!=10||!M11_GameView_CopyDm1FloorItemProjectedRgba(state,rgba,
           sizeof(rgba),&width,&height)||
       M11_GameView_CopyDm1FloorItemProjectedRgba(state,rgba,
           sizeof(rgba)-1u,&width,&height))goto done;
    {
        unsigned char palette[256][3];
        if(!M11_Render_CopyIndexedPaletteRgb8(palette))goto done;
        for(unsigned int i=0;i<27u*10u;++i){
            unsigned char pixel=indexed[i];
            if(pixel==10u){if(rgba[i*4u+3u])goto done;continue;}
            ++opaque;
            unsigned char banked=(unsigned char)(0x10u|(pixel&15u));
            if(frame[(119u+i/27u)*320u+72u+i%27u]==banked)++finalMatches;
            if(rgba[i*4u]!=palette[banked][0]||
               rgba[i*4u+1u]!=palette[banked][1]||
               rgba[i*4u+2u]!=palette[banked][2]||rgba[i*4u+3u]!=255u)
                goto done;
        }
    }
    if(opaque!=129u||finalMatches!=opaque)goto done;
    printf("PASS: original PC34 unguarded Thing0xe8f2 graphic527 at (72,119) 27x10; opaque%u final-bank-matches%u\n",opaque,finalMatches);
    {
        /* Original GRAPHICS.DAT F0115 source plans and final viewport bank.
         * Only poses admitted by the host table get a Modern billboard. */
        const int poses[5][11]={
            {0,16,2,147,153,27,10,-1,32,0,129},
            {0,16,3,55,153,27,10,-1,32,0,129},
            {1,16,3,72,119,27,10,-1,32,0,129},
            {1,17,3,192,124,18,6,1,21,1,48},
            {2,17,3,166,106,12,4,3,14,2,26}
        };
        for(int p=0;p<5;++p){
            unsigned int pw=0,ph=0,visible=0,matched=0;
            int transparent=-1;
            unsigned char posePalette[256][3];
            state->world.party.mapX=poses[p][0];
            state->world.party.mapY=poses[p][1];
            state->world.party.direction=poses[p][2];
            M11_GameView_Draw(state,frame,320,200);
            M11_GameView_GetDm1FloorItemHostPresentationReceipt(&item);
            if(!item.valid||item.sourceThing!=0xe8f2u||
               item.sourceMapIndex!=0||item.sourceMapX!=0||
               item.sourceMapY!=16||item.sourceCell!=3||
               item.graphicsId!=527||item.assetWidth!=27||
               item.assetHeight!=10||item.sourceMirrored||
               item.destinationX!=poses[p][3]||
               item.destinationY!=poses[p][4]||
               item.destinationW!=poses[p][5]||
               item.destinationH!=poses[p][6]||
               item.sourceScaleIndex!=poses[p][7]||
               item.sourceScaleUnits!=poses[p][8]||
               item.sourcePaletteIndex!=poses[p][9]||
               !M11_GameView_CopyDm1FloorItemProjectedIndexed(state,indexed,
                   sizeof(indexed),&pw,&ph,&transparent)||
               !M11_GameView_CopyDm1FloorItemProjectedRgba(state,rgba,
                   sizeof(rgba),&width,&height)||
               !M11_Render_CopyIndexedPaletteRgb8(posePalette)||
               pw!=(unsigned)poses[p][5]||ph!=(unsigned)poses[p][6]||
               width!=pw||height!=ph||transparent!=10)goto done;
            for(unsigned int i=0;i<pw*ph;++i){
                int sx=item.destinationX+(int)(i%pw);
                int sy=item.destinationY+(int)(i/pw);
                if(indexed[i]==transparent){if(rgba[i*4u+3u])goto done;continue;}
                if(sx<0||sx>=320||sy<0||sy>=200)goto done;
                ++visible;
                unsigned char banked=(unsigned char)(0x10u|(indexed[i]&15u));
                if(frame[sy*320+sx]==banked)++matched;
                if(rgba[i*4u]!=posePalette[banked][0]||
                   rgba[i*4u+1u]!=posePalette[banked][1]||
                   rgba[i*4u+2u]!=posePalette[banked][2]||
                   rgba[i*4u+3u]!=255u)goto done;
            }
            if(visible!=(unsigned)poses[p][10]||matched!=visible)goto done;
        }
        printf("PASS: original PC34 Thing0xe8f2 F0115 plans and final RGBA/indexed pixels match at five source poses\n");
    }
    ok=1;
done:
    if(!ok)fprintf(stderr,"FAIL: PC34 unguarded item valid%d thing%04x graphic%d opaque%u final%u\n",item.valid,item.sourceThing,item.graphicsId,opaque,finalMatches);
    M11_GameView_Shutdown(state);free(state);return ok;
}

int main(void)
{
    const char* graphicsPath = pc34_graphics_path();
    M11_GameViewState state;
    M11_Dm1WallOrnamentHostPresentationReceipt receipt;
    unsigned char framebuffer[320 * 200];

    if (getenv("FIRESTAFF_DM1_UNGUARDED_ITEM_ONLY")) {
        M11_GameLaunchSpec spec={0};
        if (!graphicsPath) return 77;
        if (!asset_file_matches_md5(graphicsPath,
                "fa6b1aa29e191418713bf2cda93d962e")) return 1;
        spec.title="Dungeon Master";
        spec.gameId=spec.sourceId="dm1";
        spec.dataDir=getenv("FIRESTAFF_DM1_DATA_DIR");
        spec.verifiedAssetPath=graphicsPath;
        spec.verifiedAssetMd5="fa6b1aa29e191418713bf2cda93d962e";
        return check_original_pc34_unguarded_item(&spec)?0:1;
    }

    if (getenv("FIRESTAFF_DM1_D0_WALLS_ONLY")) {
        M11_GameLaunchSpec spec = {0};
        FILE* graphicsFile;
        char dungeonPath[2048];
        int dungeonPathLength;
        if (!graphicsPath) return 77;
        graphicsFile = fopen(graphicsPath, "rb");
        if (!graphicsFile) return 77;
        fclose(graphicsFile);
        if (!asset_file_matches_md5(graphicsPath,
                "fa6b1aa29e191418713bf2cda93d962e")) return 1;
        spec.title = "Dungeon Master";
        spec.gameId = spec.sourceId = "dm1";
        spec.dataDir = getenv("FIRESTAFF_DM1_DATA_DIR");
        spec.verifiedAssetPath = graphicsPath;
        spec.verifiedAssetMd5 = "fa6b1aa29e191418713bf2cda93d962e";
        if (!check_original_pc34_d0_walls(&spec)) return 1;
        dungeonPathLength = snprintf(dungeonPath, sizeof(dungeonPath),
            "%s/DUNGEON.DAT", spec.dataDir);
        if (dungeonPathLength < 0 ||
            (size_t)dungeonPathLength >= sizeof(dungeonPath)) return 1;
        graphicsFile = fopen(dungeonPath, "rb");
        if (!graphicsFile) return 77;
        fclose(graphicsFile);
        if (!asset_file_matches_md5(dungeonPath,
                "766450c940651fc021c92fe5d0d0b3a6")) return 1;
        spec.sourceKind = M11_GAME_SOURCE_DIRECT_DUNGEON;
        spec.dungeonPath = dungeonPath;
        return check_original_pc34_d0_walls(&spec) ? 0 : 1;
    }
    if (getenv("FIRESTAFF_DM1_LIVE_ORNAMENT_ONLY")) {
        M11_GameLaunchSpec spec = {0};
        FILE* graphicsFile;
        const char* dataDir = getenv("FIRESTAFF_DM1_DATA_DIR");
        if (!graphicsPath || !dataDir) return 77;
        graphicsFile = fopen(graphicsPath, "rb");
        if (!graphicsFile) return 77;
        fclose(graphicsFile);
        if (!asset_file_matches_md5(graphicsPath,
                "fa6b1aa29e191418713bf2cda93d962e")) return 1;
        spec.title = "Dungeon Master";
        spec.gameId = spec.sourceId = "dm1";
        spec.dataDir = dataDir;
        spec.verifiedAssetPath = graphicsPath;
        spec.verifiedAssetMd5 = "fa6b1aa29e191418713bf2cda93d962e";
        return check_original_pc34_live_wall_ornament(&spec) ? 0 : 1;
    }
    if (getenv("FIRESTAFF_DM1_FRONT_MIRROR_ONLY")) {
        M11_GameLaunchSpec spec = {0};
        FILE* graphicsFile;
        if (!graphicsPath) return 77;
        graphicsFile = fopen(graphicsPath, "rb");
        if (!graphicsFile) return 77;
        fclose(graphicsFile);
        if (!asset_file_matches_md5(graphicsPath,
                "fa6b1aa29e191418713bf2cda93d962e")) return 1;
        spec.title = "Dungeon Master";
        spec.gameId = spec.sourceId = "dm1";
        spec.dataDir = getenv("FIRESTAFF_DM1_DATA_DIR");
        spec.verifiedAssetPath = graphicsPath;
        spec.verifiedAssetMd5 = "fa6b1aa29e191418713bf2cda93d962e";
        return check_original_pc34_front_mirror(&spec) ? 0 : 1;
    }
    if (getenv("FIRESTAFF_DM1_FAKE_WALL_ONLY")) {
        M11_GameLaunchSpec spec = {0};
        FILE* graphicsFile;
        const char* dataDir = getenv("FIRESTAFF_DM1_DATA_DIR");
        char dungeonPath[2048];
        int dungeonPathLength;
        if (!graphicsPath || !dataDir) return 77;
        graphicsFile = fopen(graphicsPath, "rb");
        if (!graphicsFile) return 77;
        fclose(graphicsFile);
        if (!asset_file_matches_md5(graphicsPath,
                "fa6b1aa29e191418713bf2cda93d962e")) return 1;
        dungeonPathLength = snprintf(dungeonPath, sizeof(dungeonPath),
            "%s/DUNGEON.DAT", dataDir);
        if (dungeonPathLength < 0 ||
            (size_t)dungeonPathLength >= sizeof(dungeonPath)) return 1;
        graphicsFile = fopen(dungeonPath, "rb");
        if (!graphicsFile) return 77;
        fclose(graphicsFile);
        if (!asset_file_matches_md5(dungeonPath,
                "766450c940651fc021c92fe5d0d0b3a6")) return 1;
        spec.title = "Dungeon Master";
        spec.gameId = spec.sourceId = "dm1";
        spec.dataDir = dataDir;
        spec.verifiedAssetPath = graphicsPath;
        spec.verifiedAssetMd5 = "fa6b1aa29e191418713bf2cda93d962e";
        return check_original_pc34_fake_wall_random_ornament(&spec) ? 0 : 1;
    }
    if (getenv("FIRESTAFF_DM1_SENSOR_RECEIPT_ONLY")) {
        M11_GameLaunchSpec spec = {0};
        FILE* graphicsFile;
        if (!graphicsPath) return 77;
        graphicsFile = fopen(graphicsPath, "rb");
        if (!graphicsFile) return 77;
        fclose(graphicsFile);
        if (!asset_file_matches_md5(graphicsPath,
                "fa6b1aa29e191418713bf2cda93d962e")) return 1;
        spec.title = "Dungeon Master";
        spec.gameId = spec.sourceId = "dm1";
        spec.dataDir = getenv("FIRESTAFF_DM1_DATA_DIR");
        spec.verifiedAssetPath = graphicsPath;
        spec.verifiedAssetMd5 = "fa6b1aa29e191418713bf2cda93d962e";
        return check_original_pc34_live_wall_ornament(&spec) ? 0 : 1;
    }
    if (!check_original_amiga_background()) return 1;
    if (!check_original_legacy_arrows("FIRESTAFF_DM1_AMIGA_DEMO_ARROWS_ARCHIVE",
            "amiga-demo-en", "491ca939f9abb33ceeb26619b841fe91", 0) ||
        !check_original_legacy_arrows("FIRESTAFF_DM1_ATARI_ARROWS_ARCHIVE",
            "st12-en", "9ce2eaf7a9e78620e3f17594437caffa", 1)) return 1;
    if (!graphicsPath) {
        puts("SKIP: FIRESTAFF_DM1_DATA_DIR is not selected");
        return 77;
    }
    {
        FILE* graphicsFile = fopen(graphicsPath, "rb");
        if (!graphicsFile) {
            puts("SKIP: authentic PC34 GRAPHICS.DAT is unavailable");
            return 77;
        }
        fclose(graphicsFile);
    }
    if (!asset_file_matches_md5(graphicsPath, "fa6b1aa29e191418713bf2cda93d962e")) {
        fprintf(stderr, "original I34E graphics identity mismatch\n");
        return 1;
    }
    {
        M11_GameLaunchSpec spec={0};
        spec.title="Dungeon Master";spec.gameId=spec.sourceId="dm1";
        spec.dataDir=getenv("FIRESTAFF_DM1_DATA_DIR");
        spec.verifiedAssetPath=graphicsPath;
        spec.verifiedAssetMd5="fa6b1aa29e191418713bf2cda93d962e";
        if(!check_original_pc34_fake_wall_random_ornament(&spec) ||
           !check_original_pc34_front_mirror(&spec) ||
           !check_original_pc34_live_wall_ornament(&spec) ||
           !check_original_door_orientation(&spec,"PC34") ||
           !check_original_pc34_d0_walls(&spec))return 1;
        {
            char dungeonPath[2048];
            const int length = snprintf(dungeonPath, sizeof(dungeonPath), "%s/DUNGEON.DAT", spec.dataDir);
            if (length < 0 || (size_t)length >= sizeof(dungeonPath)) return 1;
            spec.sourceKind = M11_GAME_SOURCE_DIRECT_DUNGEON;
            spec.dungeonPath = dungeonPath;
            if (!check_original_pc34_d0_walls(&spec)) return 1;
        }
    }
    M11_GameView_Init(&state);
    if (!M11_AssetLoader_Init(&state.assetLoader, graphicsPath)) {
        M11_GameView_Shutdown(&state);
        fprintf(stderr, "configured PC34 GRAPHICS.DAT failed to load\n");
        return 1;
    }
    state.assetsAvailable = 1;
    state.sourceKind = M11_GAME_SOURCE_DIRECT_DUNGEON;
    strcpy(state.sourceId, "dm1");
    if (!check_original_pc34_wall_ornaments(&state, graphicsPath) ||
        !check_original_d2_pixels(&state)) {
        M11_GameView_Shutdown(&state);
        return 1;
    }
    memset(framebuffer, 0, sizeof(framebuffer));
    if (!M11_GameView_ProbeDrawDm1SideWallOrnamentHostReceipt(
            &state, framebuffer, 320, 200)) {
        fprintf(stderr, "real PC34 side-wall ornament material draw failed\n");
        M11_GameView_Shutdown(&state);
        return 1;
    }
    memset(&receipt, 0, sizeof(receipt));
    M11_GameView_GetDm1WallOrnamentHostPresentationReceipt(&receipt);
    if (!receipt.valid || receipt.globalOrnamentIndex != 1 ||
        receipt.viewWallIndex != 1 || receipt.graphicIndex != 261 ||
        receipt.transparentColor != 10 || !receipt.flipHorizontal ||
        !receipt.paletteMapValid || receipt.paletteMap[2] != 12 ||
        receipt.width <= 0 || receipt.height <= 0) {
        fprintf(stderr, "real PC34 side-wall ornament receipt incomplete\n");
        M11_GameView_Shutdown(&state);
        return 1;
    }
    M11_GameView_Shutdown(&state);
    puts("ok: real PC34 F0107 side-wall ornament host material receipt");
    return 0;
}
