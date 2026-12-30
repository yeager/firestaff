#include "theron_v1_native_frontend.h"
#include "theron_v1_jp_original_disc.h"
#include "theron_v1_huc_timer.h"
#include "theron_v1_psg.h"
#include "theron_v1_host_physical_pad.h"
#include "theron_v1_host_pad_adapter.h"
#include "theron_v1_host_inventory_target.h"
#include "theron_v1_track02.h"
#include "theron_v1_native_bram_file.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Register events are retained until the matching host sample is mixed.
 * A block transfer can issue up to 65536 writes before the next step. */
#define PSG_EVENT_CAPACITY 131072u
typedef struct { uint64_t tick; uint16_t offset; uint8_t value; } PsgEvent;
struct TheronV1NativeFrontend {
    Theron_V1_BootProfile profile;
    TheronV1JpFontAsset jp_font;
    TheronV1CdMedia *track02,*track19;
    TheronV1CdSubchannel *subchannel;
    TheronV1CdDrive cd;
    Theron_V1_VdcDevice vdc;
    TheronV1VdcDisplayClock display;
    TheronV1VcePalettePorts vce;
    TheronV1AdpcmSchedule audio;
    TheronV1Psg psg;
    TheronV1SceneColdBusStorage storage;
    uint8_t committed_backup[THERON_COLD_BUS_BACKUP_BYTES];
    uint8_t accepted_backup[THERON_COLD_BUS_BACKUP_BYTES];
    PsgEvent *psg_events;
    unsigned psg_head,psg_count;
    uint64_t psg_clock,sample_tick,sample_fraction,psg_writes;
    TheronV1HucTimer timer;
    TheronV1NativePowerOn power;
    TheronV1NativePowerMachine machine;
    TheronV1NativeBootBridge *bridge;
    Theron_V1_Viewport *viewport;
    uint32_t *pixels;
    const uint8_t *source;
    size_t source_size;
    const char *cue,*ccd,*img;
    const uint8_t *ccd_bytes,*img_bytes;
    size_t ccd_size,img_size;
    const uint8_t *jp_audio13,*jp_audio17;
    size_t jp_size13,jp_size17;
    char *jp_zip_path;
    uint16_t vector;
    uint8_t control,key_pending;
    TheronV1HostPointerPad pointer;
    bool mouse,frame,scan,boundary,failed,pointer_seen,debug_loaded_trace;
    bool debug_input,debug_nibble_seen[2];
    uint8_t debug_nibble[2];
    enum { POINTER_BUTTON_IDLE, POINTER_BUTTON_DIRECT, POINTER_BUTTON_STEER,
        POINTER_BUTTON_BLOCKED } pointer_button_mode;
    int pointer_x,pointer_y;
    int pointer_raster_x,pointer_raster_y;
    bool pointer_left,pointer_right,pointer_detached,pointer_hover_reacquire;
    uint8_t pointer_pending, pointer_inventory_mode, pointer_world_down, pointer_chord;
    /* Pointer-derived makes can be cancelled without discarding keyboard makes. */
    uint8_t pointer_chord_pending;
    /* Physical key identities distinguish aliases and preserve the order
     * of overlapping direction and Button II makes and breaks. */
    struct { unsigned key; uint8_t bits; } key_controls[32];
};

static bool pointer_frame_stale(const TheronV1NativeFrontend *s);

static uint8_t held_pointer_buttons(const TheronV1NativeFrontend *s)
{
    return (uint8_t)((s->pointer_left ? THERON_PAD_I : 0u) |
                     (s->pointer_right ? THERON_PAD_II : 0u));
}

static bool pointer_chord_eligible(const TheronV1NativeFrontend *s)
{
    /* A delivered chord blocks pointer steering until button release,
     * but still owns the held button for subsequent direction makes. */
    return s->pointer_seen &&
        (s->pointer_button_mode!=POINTER_BUTTON_BLOCKED || s->pointer_chord) &&
        !pointer_frame_stale(s);
}

static bool frontend_read(void *context,uint32_t address,uint8_t *value)
{
    TheronV1NativeFrontend *s=context;
    return s->storage.read_other(s->storage.other_context,address,value);
}
static bool frontend_write(void *context,uint32_t address,uint8_t value)
{
    TheronV1NativeFrontend *s=context;
    if (address>=0x1fe800u && address<=0x1febffu) {
        if (!s->power.io_line || s->psg_count>=PSG_EVENT_CAPACITY) return false;
        unsigned tail=(s->psg_head+s->psg_count)%PSG_EVENT_CAPACITY;
        s->psg_events[tail]=(PsgEvent){s->power.io_line->master.elapsed_master,
            (uint16_t)(address-0x1fe800u),value};
        ++s->psg_count; ++s->psg_writes;
        return true;
    }
    return s->storage.write_other(s->storage.other_context,address,value);
}
static void psg_advance_to(TheronV1NativeFrontend *s,uint64_t tick)
{
    uint64_t target=tick/6u;
    while (s->psg_clock<target) {
        uint64_t delta=target-s->psg_clock;
        uint32_t part=delta>UINT32_MAX ? UINT32_MAX : (uint32_t)delta;
        theron_v1_psg_advance(&s->psg,part);
        s->psg_clock+=part;
    }
}
static int16_t mix_sample(int16_t a,int16_t b)
{
    int sum=(int)a+b;
    return (int16_t)(sum>32767 ? 32767 : sum< -32768 ? -32768 : sum);
}

static bool scan_event(void *context,TheronV1HostScanEvent event,unsigned line,int flags)
{
    (void)context; (void)event; (void)line; (void)flags;
    return true;
}

/* Firmware uses the standard pad until the game handoff, even when a
 * mouse was requested. Consume each key make only on the matching port
 * nibble, just as the live game pad does. */
static uint8_t sample_power_keys(void *context,uint8_t held)
{
    TheronV1NativeFrontend *s=context;
    if (!s || s->bridge) return held;
    TheronV1ScenePhysicalPad *p=theron_v1_native_power_on_pad(&s->power);
    if (!p) return held;
    bool buttons=!(p->select&1u);
    uint8_t value=(uint8_t)(held|s->key_pending);
    s->key_pending&=(uint8_t)~(buttons ? 0x0fu : 0xf0u);
    return value;
}

static bool bind_power_keys(TheronV1NativeFrontend *s)
{
    TheronV1ScenePhysicalPad *p=s ? theron_v1_native_power_on_pad(&s->power) : NULL;
    if (!p) return false;
    p->sample_held=sample_power_keys;
    p->sample_context=s;
    return true;
}

TheronV1NativeFrontend *theron_v1_native_frontend_open(const TheronV1NativeFrontendConfig *c)
{
    if (!c || !c->track02 || !c->track19 || !c->md5_02 || !c->md5_19 ||
        !c->toc || !c->viewport || !c->audio_rate ||
        !c->storage.main_ram || !c->storage.cd_ram || !c->storage.backup_ram ||
        !c->storage.read_other || !c->storage.write_other ||
        ((c->ccd!=NULL)!=(c->img!=NULL)) || (c->cue && c->ccd) ||
        ((c->subchannel!=NULL)!=(c->subchannel_size!=0)) ||
        ((c->ccd_bytes!=NULL)!=(c->ccd_size!=0)) ||
        ((c->img_bytes!=NULL)!=(c->img_size!=0)) ||
        ((c->ccd_bytes!=NULL)!=(c->img_bytes!=NULL)) ||
        (c->ccd_bytes && (c->cue || c->ccd)) ||
        ((c->jp_audio13!=NULL)!=(c->jp_size13!=0)) ||
        ((c->jp_audio17!=NULL)!=(c->jp_size17!=0)) ||
        ((c->jp_audio13!=NULL)!=(c->jp_audio17!=NULL)) ||
        (c->jp_audio13 && (c->cue || c->ccd || c->ccd_bytes)) ||
        ((c->jp_font!=NULL)!=(c->jp_font_size!=0)) ||
        ((c->jp_font_small!=NULL)!=(c->jp_font_small_size!=0)) ||
        (c->jp_font_small && !c->jp_font) ||
        (c->jp_zip_path && !c->jp_audio13)) return NULL;
    TheronV1NativeFrontend *s=calloc(1,sizeof *s);
    if (!s) return NULL;
    s->viewport=c->viewport; s->mouse=c->mouse; s->debug_loaded_trace=c->debug_loaded_trace;
    s->storage=c->storage;
    if (c->jp_font) {
        if (!theron_v1_jp_font_asset_bind(&s->jp_font,c->jp_font,c->jp_font_size)) goto fail;
        if (c->jp_font_small && !theron_v1_jp_font_asset_bind_small(&s->jp_font,
                c->jp_font_small,c->jp_font_small_size)) goto fail;
        s->profile.native_jp_font=&s->jp_font;
    }
    s->psg_events=calloc(PSG_EVENT_CAPACITY,sizeof *s->psg_events);
    if (!s->psg_events) goto fail;
    theron_v1_psg_init(&s->psg);
    TheronV1SceneColdBusStorage storage=c->storage;
    storage.read_other=frontend_read;
    storage.write_other=frontend_write;
    storage.other_context=s;
    s->source=c->track02; s->source_size=c->size02;
    s->cue=c->cue; s->ccd=c->ccd; s->img=c->img;
    s->ccd_bytes=c->ccd_bytes; s->ccd_size=c->ccd_size;
    s->img_bytes=c->img_bytes; s->img_size=c->img_size;
    s->jp_audio13=c->jp_audio13; s->jp_size13=c->jp_size13;
    s->jp_audio17=c->jp_audio17; s->jp_size17=c->jp_size17;
    if (c->jp_zip_path) {
        size_t n=strlen(c->jp_zip_path);
        if (!n || n>=4096u || !(s->jp_zip_path=malloc(n+1u))) goto fail;
        memcpy(s->jp_zip_path,c->jp_zip_path,n+1u);
    }
    s->track02=theron_v1_cd_media_open(c->track02,c->size02,c->md5_02);
    s->track19=theron_v1_cd_media_open_track19(c->track19,c->size19,c->md5_19);
    if (!s->track02 || !s->track19 ||
        !theron_v1_scene_cold_bootstrap_read(c->track02 ? c->track02 : NULL,
            c->size02,c->md5_02,&s->profile.scene_cold_bootstrap)) goto fail;
    s->profile.assets_verified=1;
    memcpy(s->profile.graphics_md5,c->md5_02,33);
    if (!theron_v1_cd_drive_bind_disc(&s->cd,s->track02,s->track19,c->toc)) goto fail;
    if (c->subchannel) {
        s->subchannel=theron_v1_cd_subchannel_open(c->subchannel,c->subchannel_size);
        if (!s->subchannel || !theron_v1_cd_drive_bind_subchannel(&s->cd,s->subchannel))
            goto fail;
    } else if (theron_v1_cd_media_region(s->track02)==1u &&
        theron_v1_jp_original_toc_matches(c->toc)) {
        s->subchannel=theron_v1_cd_subchannel_open_jp_original(c->toc);
        if (!s->subchannel || !theron_v1_cd_drive_bind_subchannel(&s->cd,s->subchannel))
            goto fail;
    }
    theron_v1_vdc_device_init(&s->vdc);
    theron_v1_vce_palette_init(&s->vce);
    theron_v1_huc_timer_init(&s->timer);
    if (!theron_v1_vdc_display_frame_begin(&s->display,&s->vdc) ||
        !theron_v1_adpcm_schedule_init(&s->audio,c->audio_rate) ||
        !theron_v1_native_power_on_bind(&s->power,&storage,&s->cd,&s->display,
            &s->vce,&s->control,&s->audio,scan_event,s) ||
        !theron_v1_scene_cold_bus_track_backup(&s->power.bus,
            s->committed_backup,sizeof s->committed_backup) ||
        !theron_v1_native_power_on_attach_timer(&s->power,&s->timer) ||
        !bind_power_keys(s) ||
        !theron_v1_native_power_machine_bind(&s->machine,&s->power) ||
        (c->direct_start && !theron_v1_native_power_machine_enable_direct_start(&s->machine)))
        goto fail;
    memcpy(s->accepted_backup,s->committed_backup,sizeof s->accepted_backup);
    s->power.bus.backup_accepted=s->accepted_backup;
    s->power.bus.backup_accept=theron_v1_native_bram_game_valid;
    s->pixels=calloc(1024u*512u,sizeof *s->pixels);
    if (!s->pixels) goto fail;
    /* CD-DA is bound after the live $4002 handoff, before the first game step. */
    return s;
fail:
    theron_v1_native_frontend_close(s);
    return NULL;
}

static TheronV1ScenePhysicalPad *pad(TheronV1NativeFrontend *s)
{
    if (!s || s->failed) return NULL;
    return s->bridge ? theron_v1_native_boot_bridge_pad(s->bridge) :
        theron_v1_native_power_on_pad(&s->power);
}

bool theron_v1_native_frontend_pad(TheronV1NativeFrontend *s,uint8_t held,bool focused)
{
    TheronV1ScenePhysicalPad *p=pad(s);
    /* Focus can be lost and regained within one SDL event drain. Drop
     * unconsumed makes and pointer edges at the loss event itself. */
    if (s && !focused) {
        s->key_pending=0;
        memset(s->key_controls,0,sizeof s->key_controls);
        s->pointer_pending=0;
        s->pointer_detached=false;
        s->pointer_hover_reacquire=false;
        s->pointer_world_down=0;
        s->pointer_chord=0;
        s->pointer_chord_pending=0;
        s->pointer_seen=false;
        s->pointer_left=false;
        s->pointer_right=false;
        s->pointer_button_mode=POINTER_BUTTON_IDLE;
        theron_v1_host_pointer_pad_release(&s->pointer);
        if (p && p->mouse_clock) {
            (void)theron_v1_scene_physical_pad_mouse_button(p,1u,false,false);
            p->mouse_key_pending=0;
        }
    }
    if (p && !s->bridge && s->machine.direct_start_phase==1) {
        if (!focused) held=0;
        held|=THERON_PAD_RUN;
        focused=true; /* The opt-in firmware Run pulse owns this bit. */
    }
    if (s && focused && p && (held&0xf0u) && pointer_chord_eligible(s)) {
        uint8_t buttons=held_pointer_buttons(s);
        if (buttons & (uint8_t)~s->pointer_chord) {
            s->pointer_chord|=buttons;
            s->pointer_chord_pending|=(uint8_t)((held&0xf0u)|buttons);
        }
    }
    return p && theron_v1_host_physical_pad_publish(p,held,focused);
}

bool theron_v1_native_frontend_key_press(TheronV1NativeFrontend *s,uint8_t bits)
{
    if (!s || (s->bridge && s->mouse) || s->failed || !bits) return false;
    /* Match the held-pad policy when a complete tap occurs between reads.
     * Pointer events retain their order even if SDL has already pumped a
     * subsequent release. */
    if ((bits&0xf0u) && pointer_chord_eligible(s)) {
        uint8_t buttons=held_pointer_buttons(s);
        s->pointer_chord|=buttons;
        if (buttons)
            s->pointer_chord_pending|=theron_v1_host_native_direction_chord(bits,
                (buttons&THERON_PAD_I)!=0,(buttons&THERON_PAD_II)!=0,true);
    }
    s->key_pending|=bits;
    return true;
}

/* Mouse mode still accepts the keyboard's two button bindings. Sample
 * their live levels at the guest's button read, independently of host mouse
 * buttons and of the pending makes that preserve short taps. */
static uint8_t sample_mouse_keys(void *context,uint8_t held)
{
    (void)held;
    TheronV1NativeFrontend *s=context;
    if (!s) return held;
    /* Makes retain their original mapping until release. The host's
     * published level is resolved in the current mode, so a held key
     * crossing a title/game transition must use that level here. */
    TheronV1ScenePhysicalPad *p=pad(s);
    return p ? (uint8_t)(p->held & 15u) : 0;
}

bool theron_v1_native_frontend_key_make(TheronV1NativeFrontend *s,unsigned key,uint8_t bits)
{
    if (!s || s->failed || !bits) return false;
    TheronV1ScenePhysicalPad *p=s && s->mouse ? pad(s) : NULL;
    bool mouse=p && p->mouse_clock;
    if (mouse && (s->failed || (bits!=THERON_PAD_I && bits!=THERON_PAD_II &&
            bits!=THERON_PAD_RUN && bits!=THERON_PAD_SELECT))) return false;
    unsigned free_slot=32;
    uint8_t held=0;
    for (unsigned i=0;i<32;i++) {
        if (s->key_controls[i].bits && s->key_controls[i].key==key) return true;
        if (!s->key_controls[i].bits && free_slot==32) free_slot=i;
        held|=s->key_controls[i].bits;
    }
    /* A repeated make must not create another pending press. Reject an
     * untracked key before changing either the standard or mouse latch. */
    if (free_slot==32) return false;
    if (!mouse && !theron_v1_native_frontend_key_press(s,bits)) return false;
    if (mouse) {
        if (!theron_v1_scene_physical_pad_mouse_key_make(p,bits))
            return false;
        s->key_controls[free_slot].key=key;
        s->key_controls[free_slot].bits=bits;
        return true;
    }
    /* The source interprets II plus a direction as a turn. A complete
     * overlap can occur between two physical port reads, after the first
     * key's make was already consumed. Latch both bits at the second make. */
    if ((bits&THERON_PAD_II) && (held&0xf0u))
        s->key_pending|=(uint8_t)(THERON_PAD_II|(held&0xf0u));
    if ((bits&0xf0u) && (held&THERON_PAD_II))
        s->key_pending|=(uint8_t)((bits&0xf0u)|(held&0xf0u)|THERON_PAD_II);
    if (free_slot<32) {
        s->key_controls[free_slot].key=key;
        s->key_controls[free_slot].bits=bits;
    }
    return true;
}

void theron_v1_native_frontend_key_release(TheronV1NativeFrontend *s,unsigned key)
{
    if (!s) return;
    for (unsigned i=0;i<32;i++)
        if (s->key_controls[i].bits && s->key_controls[i].key==key)
            s->key_controls[i].bits=0;
}

/* Inventory markers use active raster pixels, before normalization. */
static TheronV1InventorySteer inventory_steer_at(const TheronV1NativeFrontend *s,
    const TheronV1HostInventoryView *view,int x,int y,bool physical,bool validate)
{
    if (!s || !s->viewport || !view || !view->valid ||
        x<0 || y<0) return THERON_INVENTORY_UNSUPPORTED;
    const Theron_V1_Viewport *v=s->viewport;
    int w=v->native_projection.width ? v->native_projection.active_width : v->fb.w;
    int h=v->native_projection.width ? v->native_projection.active_height : v->fb.h;
    if (w<=0 || w>1024 || h<=0 || h>1024 || x>=w || y>=h) return THERON_INVENTORY_UNSUPPORTED;
    TheronV1InventoryTarget current;
    if (!theron_v1_host_inventory_target(view->mode,view->aux,view->table,
            sizeof view->table,&current)) return THERON_INVENTORY_UNSUPPORTED;
    /* Event validation checks the target even when the sprite is in flight.
     * Actual steering requires the live sprite to match the current entry.
     */
    return theron_v1_host_inventory_steer(view->mode,view->aux,view->table,
        sizeof view->table,validate?current.sprite_x:view->x,
        validate?current.sprite_y:view->y,x,y,physical);
}

/* Match the bounded source cursor region used by the pointer adapter.
 * Coordinates here are in the normalized active image after unprojection. */
static bool pointer_target_supported(const TheronV1NativeFrontend *s,int x,int y,
    int raster_x,int raster_y)
{
    if (!s || !s->viewport || x<0 || x>=320 || y<0 || y>=200) return false;
    TheronV1HostInventoryView view;
    if (s->bridge && theron_v1_native_boot_bridge_inventory(s->bridge,&view))
        return inventory_steer_at(s,&view,raster_x,raster_y,false,true)!=THERON_INVENTORY_UNSUPPORTED;
    const Theron_V1_Viewport *v=s->viewport;
    int w=v->native_projection.width ? v->native_projection.active_width : v->fb.w;
    int h=v->native_projection.width ? v->native_projection.active_height : v->fb.h;
    if (w<=0 || w>1024 || h<=0 || h>1024) return false;
    /* The displayed raster may have more rows than the 320x200
     * compatibility coordinates can represent. Use the exact source pixel. */
    return raster_x>=0 && raster_x<w && raster_x<222 &&
        raster_y>=46 && raster_y<h && raster_y<182;
}

static void block_pointer_target(TheronV1NativeFrontend *s)
{
    s->pointer_chord=0;
    s->pointer_chord_pending=0;
    s->pointer_inventory_mode=0;
    s->pointer_world_down=0;
    s->pointer_pending=0;
    s->pointer_button_mode=(s->pointer_left || s->pointer_right) ?
        POINTER_BUTTON_BLOCKED : POINTER_BUTTON_IDLE;
    theron_v1_host_pointer_pad_release(&s->pointer);
}

static uint8_t sample_pointer_pad_at(TheronV1NativeFrontend *s,uint8_t held,
    TheronV1HostPointerCursor cursor)
{
    /* Unsupported targets cannot consume a pending click. Keep a held
     * button blocked until release instead of retargeting it on re-entry. */
    if (cursor.valid && s->pointer.owned &&
        !pointer_target_supported(s,s->pointer.x,s->pointer.y,s->pointer_raster_x,s->pointer_raster_y)) {
        block_pointer_target(s);
        return held;
    }
    if (held && (s->pointer_button_mode==POINTER_BUTTON_STEER ||
        (s->pointer_button_mode==POINTER_BUTTON_IDLE && cursor.valid))) {
        s->pointer_pending=0;
        s->pointer_button_mode=POINTER_BUTTON_BLOCKED;
    }
    bool buttons=s->pointer_seen && (s->pointer_left || s->pointer_right || s->pointer_pending);
    if (!buttons) s->pointer_button_mode=POINTER_BUTTON_IDLE;
    else if (s->pointer_button_mode==POINTER_BUTTON_IDLE) {
        s->pointer_button_mode=cursor.valid ? POINTER_BUTTON_STEER : POINTER_BUTTON_DIRECT;
    } else if (s->pointer_button_mode==POINTER_BUTTON_STEER && !cursor.valid) {
        s->pointer_pending=0;
        s->pointer_button_mode=POINTER_BUTTON_BLOCKED;
    }

    /* A press begun in a nonsteerable mode remains physical. A press begun
     * while steering must never turn into a click at the old selection if
     * the source cursor disappears before the target is reached. */
    if (!cursor.valid || s->pointer_button_mode==POINTER_BUTTON_DIRECT ||
        s->pointer_button_mode==POINTER_BUTTON_BLOCKED) {
        theron_v1_host_pointer_pad_release(&s->pointer);
        if (s->pointer_button_mode==POINTER_BUTTON_DIRECT) {
            if (s->pointer_left) held|=THERON_PAD_I;
            if (s->pointer_right) held|=THERON_PAD_II;
            held|=s->pointer_pending;
        }
        return held;
    }
    return theron_v1_host_pointer_pad_sample(&s->pointer,cursor,
        s->viewport->native_projection.width ? s->viewport->native_projection.active_width : s->viewport->fb.w,
        s->viewport->native_projection.width ? s->viewport->native_projection.active_height : s->viewport->fb.h,held);
}

/* Deliver a short host click after the source cursor arrives. Consume it
 * only when the game reads the button nibble, so directional reads cannot
 * discard the click. Physical holds remain held after that read. */
static uint8_t sample_pointer_pad_read(TheronV1NativeFrontend *s,uint8_t held,
    TheronV1HostPointerCursor cursor,bool button_read)
{
    uint8_t value=sample_pointer_pad_at(s,held,cursor);
    if (button_read && (s->pointer_button_mode==POINTER_BUTTON_DIRECT ||
        (!held && s->pointer_button_mode==POINTER_BUTTON_STEER))) {
        s->pointer_pending&=(uint8_t)~value;
        if (!s->pointer_left && !s->pointer_right && !s->pointer_pending)
            s->pointer_inventory_mode=0;
        s->pointer.left=s->pointer_left || (s->pointer_pending&THERON_PAD_I);
        s->pointer.right=s->pointer_right || (s->pointer_pending&THERON_PAD_II);
    }
    return value;
}

static bool pointer_frame_stale(const TheronV1NativeFrontend *s)
{
    return s->viewport && s->viewport->native_vdc_frame_ready &&
        !s->viewport->native_vdc_frame_current;
}

static void block_stale_pointer(TheronV1NativeFrontend *s)
{
    /* Resume only hover interrupted by a stale frame, never keyboard
     * suppression or a held click. */
    if (s->pointer.owned && s->pointer_seen && !s->pointer_left &&
        !s->pointer_right && !s->pointer_pending)
        s->pointer_hover_reacquire=true;
    s->pointer_pending=0;
    s->pointer_inventory_mode=0;
    s->pointer_world_down=0;
    s->pointer_chord=0;
    s->pointer_chord_pending=0;
    s->pointer_button_mode=POINTER_BUTTON_BLOCKED;
    theron_v1_host_pointer_pad_release(&s->pointer);
}

/* Source pad directions move the inventory selection by one accepted
 * step. Re-read the live selection on each poll. Never issue a button
 * while travelling, and never turn a stale or unsupported target into a
 * direct click. The existing pending-button latch owns short presses.
 */
static uint8_t sample_inventory_pad(TheronV1NativeFrontend *s,
    const TheronV1HostInventoryView *view,uint8_t held,bool button_read)
{
    if (pointer_frame_stale(s)) { block_stale_pointer(s); return held; }
    if (!s->pointer.owned || !s->pointer_seen) return held;
    bool buttons=s->pointer_left || s->pointer_right || s->pointer_pending;
    if (held || s->pointer_button_mode==POINTER_BUTTON_BLOCKED ||
        s->pointer_button_mode==POINTER_BUTTON_DIRECT) {
        if (held || buttons) block_pointer_target(s);
        else s->pointer_button_mode=POINTER_BUTTON_IDLE;
        return held;
    }
    if (!buttons) s->pointer_button_mode=POINTER_BUTTON_IDLE;
    else if (s->pointer_button_mode==POINTER_BUTTON_IDLE)
        s->pointer_button_mode=POINTER_BUTTON_STEER;
    TheronV1InventorySteer route=inventory_steer_at(s,view,
        s->pointer_raster_x,s->pointer_raster_y,false,false);
    uint8_t pointer_buttons=0, pending=0;
    if (s->pointer_button_mode==POINTER_BUTTON_STEER) {
        if (s->pointer_left) pointer_buttons|=THERON_PAD_I;
        if (s->pointer_right) pointer_buttons|=THERON_PAD_II;
        pending=s->pointer_pending;
    }
    TheronV1InventorySample sample=theron_v1_host_inventory_sample(
        route,held,pointer_buttons,pending,button_read);
    if (sample.block) {
        block_pointer_target(s);
        return held;
    }
    s->pointer_pending&=(uint8_t)~sample.consumed;
    if (!s->pointer_left && !s->pointer_right && !s->pointer_pending)
        s->pointer_inventory_mode=0;
    s->pointer.left=s->pointer_left || (s->pointer_pending&THERON_PAD_I);
    s->pointer.right=s->pointer_right || (s->pointer_pending&THERON_PAD_II);
    return sample.pad;
}

static uint8_t sample_pointer_pad(void *ctx,uint8_t held)
{
    TheronV1NativeFrontend *s=ctx;
    if (!s || !s->bridge) return held;
    TheronV1HostPointerCursor cursor={0};
    if (pointer_frame_stale(s)) {
        /* A click against the retained image must not become a direct click
         * or steer the live cursor. Require release before accepting it. */
        block_stale_pointer(s);
    } else if (s->viewport && s->viewport->native_vdc_frame_ready) {
        cursor=theron_v1_native_boot_bridge_cursor(s->bridge);
    }
    TheronV1ScenePhysicalPad *port=pad(s);
    bool buttons=port && !(port->select&1u);
    TheronV1HostInventoryView inventory;
    bool inventory_mode=theron_v1_native_boot_bridge_inventory(s->bridge,&inventory);
    bool world_mode=theron_v1_native_boot_bridge_world_mode(s->bridge);
    bool world_cursor_unavailable=world_mode && !cursor.valid;
    if (world_cursor_unavailable) block_pointer_target(s);
    /* A click belongs to the source mode in which it was pressed. A mode
     * transition before the next pad read must not turn it into a direct
     * click or a selection in a different inventory table. */
    if (!theron_v1_host_inventory_latch_valid(s->pointer_inventory_mode,
        inventory_mode,inventory.mode))
        block_pointer_target(s);
    uint8_t physical=(uint8_t)(held|s->key_pending|s->pointer_chord_pending);
    if (s->pointer_world_down && (!world_mode || physical))
        block_pointer_target(s);
    uint8_t value;
    if (s->pointer_chord && (physical&0xf0u)) {
        /* Once a direction/button chord starts, retain the button level
         * across source polls. It no longer owns pointer steering. */
        value=(uint8_t)(physical|s->pointer_chord);
        s->pointer_button_mode=POINTER_BUTTON_BLOCKED;
        theron_v1_host_pointer_pad_release(&s->pointer);
        if (buttons) s->pointer_pending&=(uint8_t)~s->pointer_chord;
    } else if (world_mode && s->pointer_world_down && !physical) {
        /* Keep the drag at its original target. A second make at that
         * target is independent, and is acknowledged on a button read.
         * Direction reads must not consume a short second click. */
        value=s->pointer_world_down;
        if (buttons) {
            uint8_t down=(uint8_t)((s->pointer_left ? THERON_PAD_I : 0u) |
                                  (s->pointer_right ? THERON_PAD_II : 0u));
            value|=s->pointer_pending;
            s->pointer_pending&=(uint8_t)~value;
            s->pointer_world_down=theron_v1_host_pointer_world_buttons(
                s->pointer_world_down,down,value,true);
        }
    } else {
        value=world_cursor_unavailable ? physical :
            inventory_mode ? sample_inventory_pad(s,&inventory,physical,buttons) :
            sample_pointer_pad_read(s,physical,cursor,buttons);
        if (world_mode && !physical &&
            s->pointer_button_mode==POINTER_BUTTON_STEER) {
            uint8_t down=(uint8_t)((s->pointer_left ? THERON_PAD_I : 0u) |
                                  (s->pointer_right ? THERON_PAD_II : 0u));
            s->pointer_world_down=theron_v1_host_pointer_world_buttons(
                s->pointer_world_down,down,value,buttons);
        }
    }
    if (s->debug_input) {
        unsigned kind=buttons ? 0u : 1u;
        uint8_t nibble=buttons ? value&15u : value>>4u;
        if (!s->debug_nibble_seen[kind] || s->debug_nibble[kind]!=nibble) {
            fprintf(stderr,"firestaff: theron-native-pad master=%llu nibble=%s held=%02x port=%x\n",
                (unsigned long long)theron_v1_native_frontend_master(s),
                buttons ? "buttons" : "directions",(unsigned)value,(unsigned)(nibble^15u));
            s->debug_nibble_seen[kind]=true;
            s->debug_nibble[kind]=nibble;
        }
    }
    /* A completed click may have left the window before the source read.
     * Its original target survives until delivery, then relinquish hover. */
    if (s->pointer_detached && !s->pointer_pending) {
        s->pointer_detached=false;
        s->pointer_seen=false;
        s->pointer_inventory_mode=0;
        s->pointer_button_mode=POINTER_BUTTON_IDLE;
        theron_v1_host_pointer_pad_release(&s->pointer);
    }
    /* Each nibble is consumed only by its actual physical-port read. */
    if (port) {
        uint8_t consumed=(uint8_t)(buttons ? 0x0fu : 0xf0u);
        s->key_pending&=(uint8_t)~consumed;
        s->pointer_chord_pending&=(uint8_t)~consumed;
    }
    return value;
}

void theron_v1_native_frontend_debug_input(TheronV1NativeFrontend *s,bool enabled)
{
    if (!s || s->debug_input==enabled) return;
    s->debug_input=enabled;
    s->debug_nibble_seen[0]=s->debug_nibble_seen[1]=false;
}

static void pointer_framebuffer(TheronV1NativeFrontend *s,int fx,int fy,int fw,int fh,
    bool left,bool right,bool focused)
{
    if (!s) return;
    s->pointer_chord&=(uint8_t)((left ? THERON_PAD_I : 0u) |
                               (right ? THERON_PAD_II : 0u));
    int x=-1,y=-1,raster_x=-1,raster_y=-1;
    if (theron_v1_host_pointer_presented_point(fx,fy,fw,fh,&x,&y) && s->viewport) {
        const Theron_V1_Viewport *v=s->viewport;
        /* Match the presenter sampling the framebuffer before converting
         * coordinates to the legacy 320x200 world/pad coordinate space. */
        int w=v->native_projection.width, h=v->native_projection.height;
        if (w) {
            if (w>0 && w<=1024 && h>0 && h<=1024 &&
                v->native_projection.x>=-1024 && v->native_projection.x<=1024 &&
                v->native_projection.y>=-1024 && v->native_projection.y<=1024) {
                raster_x=(int)((uint64_t)(unsigned)fx*(unsigned)w/(unsigned)fw)-v->native_projection.x;
                raster_y=(int)((uint64_t)(unsigned)fy*(unsigned)h/(unsigned)fh)-v->native_projection.y;
            }
        } else if (v->fb.w>0 && v->fb.w<=1024 && v->fb.h>0 && v->fb.h<=1024) {
            raster_x=(int)((uint64_t)(unsigned)fx*(unsigned)v->fb.w/(unsigned)fw);
            raster_y=(int)((uint64_t)(unsigned)fy*(unsigned)v->fb.h/(unsigned)fh);
        }
    }
    /* Project from the actual displayed pixel before reducing to the
     * 320x200 pad coordinates. Quantizing the full display first can
     * turn a visible edge pixel into a border pixel or shift the target. */
    if (s->viewport && s->viewport->native_projection.width) {
        const Theron_V1_Viewport *v=s->viewport;
        if (!theron_v1_host_pointer_normalize_raster(raster_x,raster_y,
            v->native_projection.active_width,v->native_projection.active_height,&x,&y))
            x=y=-1;
    }
    if (!focused || !s->bridge || s->mouse || x<0 || y<0 || x>=320 || y>=200) {
        theron_v1_host_pointer_pad_release(&s->pointer);
        s->pointer_seen=false; s->pointer_pending=0; s->pointer_inventory_mode=0;
        s->pointer_detached=false;
        s->pointer_hover_reacquire=false;
        s->pointer_world_down=0;
        s->pointer_chord=0;
        s->pointer_chord_pending=0;
        s->pointer_button_mode=POINTER_BUTTON_IDLE;
        return;
    }
    /* Host events can arrive between physical pad reads. Discard edges
     * against a retained frame even if a newer frame arrives before a read. */
    /* Reject an out-of-region make at event time as well. A complete
     * move and click may precede the next physical pad read. */
    TheronV1HostInventoryView inventory;
    bool inventory_mode=theron_v1_native_boot_bridge_inventory(s->bridge,&inventory);
    bool world_mode=theron_v1_native_boot_bridge_world_mode(s->bridge);
    /* Once a world button has reached the source, retain its original
     * target until release. A second held button cannot retarget it.
     */
    if (s->pointer_world_down) {
        uint8_t down=(uint8_t)((left ? THERON_PAD_I : 0u) |
                              (right ? THERON_PAD_II : 0u));
        bool same_target=raster_x==s->pointer_raster_x &&
            raster_y==s->pointer_raster_y;
        if (world_mode && !pointer_frame_stale(s))
            s->pointer_pending|=theron_v1_host_pointer_world_make(
                s->pointer_world_down,
                (uint8_t)((s->pointer_left ? THERON_PAD_I : 0u) |
                          (s->pointer_right ? THERON_PAD_II : 0u)),
                down,same_target);
        s->pointer_world_down=theron_v1_host_pointer_world_buttons(
            s->pointer_world_down,down,0,false);
        if (s->pointer_world_down && world_mode && !pointer_frame_stale(s)) {
            s->pointer_left=left; s->pointer_right=right;
            return;
        }
        if ((!s->pointer_pending && (left || right)) ||
            !world_mode || pointer_frame_stale(s) || !same_target) {
            s->pointer_left=left; s->pointer_right=right;
            block_pointer_target(s);
            return;
        }
    }
    bool world_cursor_unavailable=world_mode &&
        !theron_v1_native_boot_bridge_cursor(s->bridge).valid;
    /* Direction chords use the physical pad, independently of the
     * pointer's steerable region. Keep stale frames and blocked held
     * buttons ineligible, and retain an already established chord.
     */
    TheronV1ScenePhysicalPad *chord_port=pad(s);
    uint8_t chord_directions=chord_port ? (uint8_t)(chord_port->held&0xf0u) : 0;
    for (unsigned i=0;i<32;i++) chord_directions|=s->key_controls[i].bits&0xf0u;
    bool button_make=(left && (!s->pointer_seen || !s->pointer_left)) ||
        (right && (!s->pointer_seen || !s->pointer_right));
    bool world_chord=world_mode && !inventory_mode && !world_cursor_unavailable &&
        !pointer_frame_stale(s) && (chord_directions&0xf0u) &&
        (s->pointer_chord ||
         (s->pointer_button_mode!=POINTER_BUTTON_BLOCKED && button_make));
    if (world_cursor_unavailable || (!world_chord && s->viewport && s->viewport->native_vdc_frame_ready &&
        (inventory_mode || world_mode || theron_v1_native_boot_bridge_cursor(s->bridge).valid) &&
        !pointer_target_supported(s,x,y,raster_x,raster_y))) {
        s->pointer_seen=true; s->pointer_x=x; s->pointer_y=y;
        s->pointer_left=left; s->pointer_right=right;
        block_pointer_target(s);
        return;
    }
    if (pointer_frame_stale(s)) block_stale_pointer(s);
    else if (s->pointer_button_mode==POINTER_BUTTON_BLOCKED &&
        !s->pointer_left && !s->pointer_right && !s->pointer_pending)
        s->pointer_button_mode=POINTER_BUTTON_IDLE;
    bool moved=s->pointer_seen && (s->pointer_raster_x!=raster_x ||
        s->pointer_raster_y!=raster_y);
    bool changed=!s->pointer_seen || moved || s->pointer_hover_reacquire ||
        s->pointer_left!=left || s->pointer_right!=right;
    /* Record non-inventory makes too. Without this sentinel a short
     * direct click can be reinterpreted as inventory steering before the
     * first source pad read. Retain the latch until delivery or release.
     */
    if (!s->pointer_left && !s->pointer_right && !s->pointer_pending &&
        s->pointer_button_mode!=POINTER_BUTTON_BLOCKED && (left || right))
        s->pointer_inventory_mode=inventory_mode ? inventory.mode :
            THERON_INVENTORY_LATCH_OTHER;
    /* Capture edges at host events, including a complete click between
     * source pad reads. A held button contributes only its initial edge. */
    if (s->pointer_button_mode!=POINTER_BUTTON_BLOCKED) {
        if (left && (!s->pointer_seen || !s->pointer_left)) s->pointer_pending|=THERON_PAD_I;
        if (right && (!s->pointer_seen || !s->pointer_right)) s->pointer_pending|=THERON_PAD_II;
    }
    /* A button pressed after a held direction starts a chord too. The
     * physical port also contains gamepad directions, which have no key
     * make event. Retain the chord across a short mouse click. */
    if (s->pointer_button_mode!=POINTER_BUTTON_BLOCKED && !pointer_frame_stale(s) &&
        ((left && (!s->pointer_seen || !s->pointer_left)) ||
         (right && (!s->pointer_seen || !s->pointer_right)))) {
        uint8_t directions=chord_directions;
        if ((directions&0xf0u) && s->pointer_button_mode!=POINTER_BUTTON_BLOCKED) {
            s->pointer_chord|=(uint8_t)((left ? THERON_PAD_I : 0u) |
                                        (right ? THERON_PAD_II : 0u));
            s->pointer_chord_pending|=theron_v1_host_native_direction_chord(
                directions,left,right,true);
        }
    }
    /* Each released click owns its old target independently. Moving while
     * the other button is held must not retarget that released click. */
    if (moved) {
        if (!s->pointer_left && !left) s->pointer_pending&=(uint8_t)~THERON_PAD_I;
        if (!s->pointer_right && !right) s->pointer_pending&=(uint8_t)~THERON_PAD_II;
    }
    s->pointer_seen=true; s->pointer_x=x; s->pointer_y=y;
    s->pointer_raster_x=raster_x; s->pointer_raster_y=raster_y;
    s->pointer_left=left; s->pointer_right=right;
    if (!left && !right && !s->pointer_pending)
        s->pointer_inventory_mode=0;
    if (changed && s->viewport && !pointer_frame_stale(s)) {
        s->pointer_hover_reacquire=false;
        const Theron_V1_Viewport *v=s->viewport;
        int w=v->native_projection.width ? v->native_projection.active_width : v->fb.w;
        int h=v->native_projection.width ? v->native_projection.active_height : v->fb.h;
        theron_v1_host_pointer_pad_event(&s->pointer,raster_x,raster_y,w,h,
            left || (s->pointer_pending&THERON_PAD_I),
            right || (s->pointer_pending&THERON_PAD_II));
    }
}

void theron_v1_native_frontend_pointer(TheronV1NativeFrontend *s,int x,int y,
    bool left,bool right,bool focused)
{
    pointer_framebuffer(s,x,y,320,200,left,right,focused);
}

bool theron_v1_native_frontend_pointer_motion_framebuffer(TheronV1NativeFrontend *s,
    int x,int y,int width,int height,bool focused)
{
    if (!s || !s->bridge || s->mouse) return false;
    /* Leave/reentry is ordered with button events. A completed click owns
     * its original target until the guest reads it. A held drag still
     * follows the existing leave cancellation path. */
    if (focused && s->pointer_detached) return true;
    if (focused && (x<0 || y<0 || x>=width || y>=height) &&
        s->pointer_pending && !s->pointer_left && !s->pointer_right) {
        s->pointer_detached=true;
        return true;
    }
    bool left=s->pointer_seen && s->pointer_left;
    bool right=s->pointer_seen && s->pointer_right;
    pointer_framebuffer(s,x,y,width,height,left,right,focused);
    if (focused && (left || right) && !s->pointer_seen) {
        /* pointer() rejected the coordinate, including an unprojected
         * border. Remember the held buttons until their actual breaks. */
        s->pointer_seen=true;
        s->pointer_left=left;
        s->pointer_right=right;
        block_pointer_target(s);
    }
    return true;
}

bool theron_v1_native_frontend_pointer_motion(TheronV1NativeFrontend *s,int x,int y,
    bool focused)
{
    return theron_v1_native_frontend_pointer_motion_framebuffer(s,x,y,320,200,focused);
}

bool theron_v1_native_frontend_pointer_button_framebuffer(TheronV1NativeFrontend *s,
    int x,int y,int width,int height,bool right,bool down,bool focused)
{
    if (!s || s->failed) return false;
    if (!s->bridge) {
        /* Firmware uses the standard pad even when a mouse is selected
         * for the game. A complete title click must reach Run. */
        if (down && focused && x>=0 && x<width && y>=0 && y<height)
            (void)theron_v1_native_frontend_key_press(s,
                right ? THERON_PAD_II : THERON_PAD_RUN);
        return true;
    }
    if (s->mouse) return false;
    /* Before dungeon handoff the held SDL mouse maps left to Run.
     * Preserve the same make when both edges arrive between host samples. */
    if (!theron_v1_native_boot_bridge_gameplay_ready(s->bridge)) {
        if (down && focused && x>=0 && x<width && y>=0 && y<height)
            (void)theron_v1_native_frontend_key_press(s,
                right ? THERON_PAD_II : THERON_PAD_RUN);
        return true;
    }
    if (s->pointer_detached && !focused) {
        pointer_framebuffer(s,-1,-1,width,height,false,false,false);
        return true;
    }
    if (s->pointer_detached) {
        /* A new make supersedes the undelivered click. An unrelated break
         * cannot retarget it. */
        if (!down) return true;
        s->pointer_detached=false;
        s->pointer_pending=0;
        s->pointer_inventory_mode=0;
        s->pointer_seen=false;
        s->pointer_left=false; s->pointer_right=false;
        s->pointer_button_mode=POINTER_BUTTON_IDLE;
        theron_v1_host_pointer_pad_release(&s->pointer);
    }
    bool left_held=s->pointer_seen && s->pointer_left;
    bool right_held=s->pointer_seen && s->pointer_right;
    if (right) right_held=down;
    else left_held=down;
    pointer_framebuffer(s,x,y,width,height,left_held,right_held,focused);
    return true;
}

bool theron_v1_native_frontend_pointer_button(TheronV1NativeFrontend *s,int x,int y,
    bool right,bool down,bool focused)
{
    return theron_v1_native_frontend_pointer_button_framebuffer(s,x,y,320,200,right,down,focused);
}

bool theron_v1_native_frontend_mouse_button(TheronV1NativeFrontend *s,
    bool right,bool down,bool focused)
{
    if (!s || !s->mouse || s->failed || !s->bridge) return false;
    TheronV1ScenePhysicalPad *p=pad(s);
    uint8_t bit=theron_v1_host_mouse_buttons(0,!right,right);
    return p && theron_v1_scene_physical_pad_mouse_button(p,bit,down,focused);
}

bool theron_v1_native_frontend_mouse(TheronV1NativeFrontend *s,int16_t dx,int16_t dy,
    uint8_t buttons,bool focused)
{
    TheronV1ScenePhysicalPad *p=pad(s);
    if (!p || !s->mouse) return false;
    /* Firmware starts with a standard pad. Attach the selected mouse at
     * the live game handoff, after the physical Run has been accepted. */
    if (!s->bridge) return true;
    if (!focused && p->mouse_clock)
        (void)theron_v1_scene_physical_pad_mouse_button(p,1u,false,false);
    return theron_v1_scene_physical_pad_mouse_update(p,
        focused ? dx : 0,focused ? dy : 0,focused ? buttons : 0);
}

size_t theron_v1_native_frontend_mix(TheronV1NativeFrontend *s,int16_t *out,size_t frames)
{
    if (!s || s->failed || !out) return 0;
    size_t count=theron_v1_adpcm_schedule_mix(&s->audio,out,frames);
    uint64_t denominator=(uint64_t)s->audio.rate*THERON_V1_MASTER_HZ_DEN;
    for (size_t i=0;i<count;i++) {
        s->sample_fraction+=THERON_V1_MASTER_HZ_NUM;
        s->sample_tick+=s->sample_fraction/denominator;
        s->sample_fraction%=denominator;
        /* A register write at the next integer master tick cannot affect
         * a sample taken before that tick. Match the DMA sampling clock. */
        uint64_t tick=s->sample_tick;
        while (s->psg_count && s->psg_events[s->psg_head].tick<=tick) {
            PsgEvent e=s->psg_events[s->psg_head];
            psg_advance_to(s,e.tick);
            (void)theron_v1_psg_write(&s->psg,e.offset,e.value);
            s->psg_head=(s->psg_head+1u)%PSG_EVENT_CAPACITY;
            --s->psg_count;
        }
        psg_advance_to(s,tick);
        int16_t left,right;
        theron_v1_psg_sample(&s->psg,&left,&right);
        out[2*i]=mix_sample(out[2*i],left);
        out[2*i+1]=mix_sample(out[2*i+1],right);
    }
    return count;
}

static TheronV1NativeFrontendResult failed(TheronV1NativeFrontend *s)
{
    s->failed=true; return THERON_FRONTEND_ERROR;
}

TheronV1NativeFrontendResult theron_v1_native_frontend_step(
    TheronV1NativeFrontend *s,uint64_t budget)
{
    if (!s || s->failed || budget<200) return THERON_FRONTEND_ERROR;
    if (s->boundary) return THERON_FRONTEND_BOUNDARY;
    if (s->frame) return THERON_FRONTEND_FRAME;
    if (s->psg_count>=4096u && s->audio.pending) return THERON_FRONTEND_AUDIO;
    if (!s->bridge) {
        TheronV1PowerMachineResult r=theron_v1_native_power_machine_step(&s->machine,budget);
        if (r==THERON_POWER_MACHINE_STEP) return THERON_FRONTEND_STEP;
        if (r==THERON_POWER_MACHINE_BLOCKED) return THERON_FRONTEND_AUDIO;
        if (r==THERON_POWER_MACHINE_FRAME) { s->frame=true; return THERON_FRONTEND_FRAME; }
        if (r!=THERON_POWER_MACHINE_BOUNDARY) return failed(s);
        if (s->power.cpu.pc!=0x4002 || s->machine.vector) {
            s->vector=s->machine.vector; s->boundary=true; return THERON_FRONTEND_BOUNDARY;
        }
        if (s->mouse && !theron_v1_native_power_on_enable_mouse(&s->power))
            return failed(s);
        /* A firmware make cannot become a game command after handoff.
         * The host continues to publish keys that remain physically held. */
        s->key_pending=0;
        s->bridge=theron_v1_native_boot_bridge_open_power(&s->machine,&s->profile);
        if (s->bridge && s->debug_loaded_trace &&
            !theron_v1_native_boot_bridge_set_trace(s->bridge,true)) return failed(s);
        if (!s->bridge || !theron_v1_native_boot_bridge_enable_game_sources(
                s->bridge,s->source,s->source_size,s->profile.graphics_md5))
            return failed(s);
        {
            TheronV1ScenePhysicalPad *p=theron_v1_native_boot_bridge_pad(s->bridge);
            if (!p) return failed(s);
            p->sample_held=s->mouse ? sample_mouse_keys : sample_pointer_pad;
            p->sample_context=s;
        }
        if ((s->cue && !theron_v1_native_boot_bridge_bind_cdda_cue(s->bridge,s->cue)) ||
            (s->ccd && !theron_v1_native_boot_bridge_bind_cdda_clonecd(s->bridge,s->ccd,s->img)) ||
            (s->ccd_bytes && !theron_v1_native_boot_bridge_bind_cdda_clonecd_bytes(
                s->bridge,s->ccd_bytes,s->ccd_size,s->img_bytes,s->img_size)) ||
            (s->jp_audio13 && !theron_v1_native_boot_bridge_bind_cdda_jp_original(
                s->bridge,s->jp_audio13,s->jp_size13,s->jp_audio17,s->jp_size17)) ||
            (s->jp_zip_path && !theron_v1_native_boot_bridge_enable_cdda_jp_zip(
                s->bridge,s->jp_zip_path)))
            return failed(s);
        return THERON_FRONTEND_STEP;
    }
    TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(s->bridge,budget);
    if (r==THERON_BOOT_BRIDGE_STEP) return THERON_FRONTEND_STEP;
    if (r==THERON_BOOT_BRIDGE_FRAME) {
        if (s->scan && !theron_v1_native_boot_bridge_scanout_finish(s->bridge)) return failed(s);
        if (pointer_frame_stale(s)) block_stale_pointer(s);
        s->scan=false; s->frame=true; return THERON_FRONTEND_FRAME;
    }
    if (r==THERON_BOOT_BRIDGE_BOUNDARY) {
        s->vector=theron_v1_native_boot_bridge_vector(s->bridge);
        s->boundary=true; return THERON_FRONTEND_BOUNDARY;
    }
    return failed(s);
}

bool theron_v1_native_frontend_next_frame(TheronV1NativeFrontend *s)
{
    if (!s || s->failed || s->boundary || !s->frame) return false;
    bool ok=s->bridge ? theron_v1_native_boot_bridge_next_frame(s->bridge) :
        theron_v1_native_power_machine_next_frame(&s->machine);
    if (!ok) return false;
    s->frame=false;
    if (s->bridge) {
        TheronV1HostScanout scan={
            .viewport=s->viewport,.vce=&s->vce,.vce_control=&s->control,
            .background_y=&s->display.background_y_offset,.staging_rgba=s->pixels,
            .stride=1024,.capacity=1024u*512u,
            .width=((s->vdc.ports.registers[0x0b]&0x7fu)+1u)*8u,
            .project_display=true,
            .height=(s->vdc.ports.registers[0x0d]&0x1ffu)+1u
        };
        if (!theron_v1_native_boot_bridge_scanout_begin(s->bridge,&scan)) {
            s->failed=true; return false;
        }
        s->scan=true;
    }
    return true;
}

bool theron_v1_native_frontend_committed_bram(const TheronV1NativeFrontend *s,
    uint8_t *out,size_t size)
{
    if (!s || !out || size!=sizeof s->committed_backup) return false;
    memcpy(out,s->committed_backup,size);
    return true;
}

bool theron_v1_native_frontend_accepted_bram(const TheronV1NativeFrontend *s,
    uint8_t *out,size_t size)
{
    if (!s || !out || size!=sizeof s->accepted_backup) return false;
    memcpy(out,s->accepted_backup,size);
    return true;
}

uint64_t theron_v1_native_frontend_psg_writes(const TheronV1NativeFrontend *s)
{ return s ? s->psg_writes : 0; }

uint16_t theron_v1_native_frontend_vector(const TheronV1NativeFrontend *s)
{ return s ? s->vector : 0; }
bool theron_v1_native_frontend_debug_cd_irq(const TheronV1NativeFrontend *s,
    uint8_t *mask,uint8_t *status)
{
    if (!s || !s->cd.bound || !mask || !status) return false;
    *mask=s->cd.port2;
    *status=(uint8_t)(((s->cd.irq_flags|s->cd.port3)&0x72u) |
        (s->power.adpcm_bus.half ? 4u : 0u) | (s->power.adpcm_bus.end ? 8u : 0u));
    return true;
}
bool theron_v1_native_frontend_debug_cd_state(const TheronV1NativeFrontend *s,
    TheronV1NativeCdDebug *out)
{
    if (!out) return false;
    *out=(TheronV1NativeCdDebug){0};
    if (!s || !s->cd.bound || !s->power.adpcm_bus.bound) return false;
    const TheronV1CdDrive *cd=&s->cd;
    const TheronV1AdpcmDma *ad=&s->power.adpcm_bus;
    *out=(TheronV1NativeCdDebug){
        .now=cd->now,.sector_due=cd->sector_due,.ack_due=cd->ack_due,
        .write_due=ad->write_due,.read_due=ad->read_due,.next_lba=cd->next_lba,
        .sectors_left=cd->sectors_left,.sector_pos=cd->sector_pos,
        .sector_len=cd->sector_len,.phase=cd->phase,.irq_flags=cd->irq_flags,
        .irq_mask=cd->port2,.dma_enable=s->power.adpcm_dma,
        .write_data=ad->write_data,.command=cd->command[0],.data_bus=cd->db,
        .req=cd->req,.ack=cd->ack,
        .sector_pending=cd->sector_pending,.ack_pending=cd->ack_pending,
        .write_pending=ad->write_pending,.read_pending=ad->read_pending,
        .dma_ack_pending=ad->dma_ack_pending
    };
    return true;
}
bool theron_v1_native_frontend_debug_vdc_state(const TheronV1NativeFrontend *s,
    TheronV1NativeVdcDebug *out)
{
    if (!out) return false;
    *out=(TheronV1NativeVdcDebug){0};
    if (!s || s->display.device!=&s->vdc) return false;
    *out=(TheronV1NativeVdcDebug){
        .control=s->vdc.ports.registers[5],.status=s->display.status,
        .vblank_phase=s->display.vblank_phase,.irq_asserted=s->display.irq_asserted
    };
    return true;
}
bool theron_v1_native_frontend_snapshot(const TheronV1NativeFrontend *s,
    TheronV1NativeSnapshot *out)
{
    if (!out) return false;
    *out=(TheronV1NativeSnapshot){0};
    if (!s) return false;
    bool available=false;
    if (s->bridge) {
        available=theron_v1_native_boot_bridge_snapshot(s->bridge,out);
    } else {
        if (s->machine.bound) {
            out->phase=THERON_NATIVE_PHASE_POWER; out->phase_valid=true;
        }
        if (s->power.bound && s->power.bus.bound && !s->power.handed_off) {
            out->cpu=s->power.cpu; memcpy(out->mpr,s->power.bus.mpr,sizeof out->mpr);
            out->cpu_valid=true;
        }
        out->irq_active=s->machine.irq_depth!=0;
        available=out->cpu_valid || out->phase_valid;
    }
    out->boundary=out->boundary || s->boundary;
    out->failed=out->failed || s->failed;
    if (s->boundary) out->vector=s->vector;
    return available;
}

bool theron_v1_native_frontend_set_debug_trace(TheronV1NativeFrontend *s,bool enabled)
{
    if (!s) return false;
    if (s->debug_loaded_trace==enabled) return true;
    if (s->bridge && !theron_v1_native_boot_bridge_set_trace(s->bridge,enabled)) return false;
    s->debug_loaded_trace=enabled;
    return true;
}

size_t theron_v1_native_frontend_cd_events(const TheronV1NativeFrontend *s,
    TheronV1NativeCdEvent *out,size_t cap)
{
    return s ? theron_v1_native_boot_bridge_cd_events(s->bridge,out,cap) : 0;
}

size_t theron_v1_native_frontend_debug_trace(const TheronV1NativeFrontend *s,
    TheronV1NativeTraceEntry *out,size_t capacity)
{
    return s ? theron_v1_native_boot_bridge_trace(s->bridge,out,capacity) : 0;
}

bool theron_v1_native_frontend_debug_stack(const TheronV1NativeFrontend *s,
    uint8_t *bytes,size_t count)
{
    if (!s || !s->bridge || !bytes || !count || count>THERON_NATIVE_DEBUG_STACK_MAX) return false;
    TheronV1NativeColdStage2 *stage=theron_v1_native_boot_bridge_stage(s->bridge);
    if (!stage) return false;
    TheronV1SceneColdHost *host=&stage->runtime.host;
    if (!host->bound || !host->bus.bound || host->bus.mpr[1]<0xf8u ||
        host->bus.mpr[1]>0xfbu) return false;
    uint8_t copy[THERON_NATIVE_DEBUG_STACK_MAX];
    for (size_t i=0;i<count;i++) {
        uint16_t address=(uint16_t)(0x2100u|(uint8_t)(host->cpu.sp+1u+i));
        if (!theron_v1_scene_cold_bus_read(&host->bus,address,&copy[i])) return false;
    }
    memcpy(bytes,copy,count);
    return true;
}

bool theron_v1_native_frontend_debug_active_raster(const TheronV1NativeFrontend *s,
    const uint32_t **pixels,size_t *stride,unsigned *width,unsigned *height)
{
    if (!s || !s->frame || s->scan || s->failed || !s->pixels || !s->viewport ||
        !pixels || !stride || !width || !height ||
        !s->viewport->native_vdc_frame_current || !s->viewport->native_projection.width)
        return false;
    int w=s->viewport->native_projection.active_width;
    int h=s->viewport->native_projection.active_height;
    if (w<=0 || w>1024 || h<=0 || h>512) return false;
    *pixels=s->pixels; *stride=1024u; *width=(unsigned)w; *height=(unsigned)h;
    return true;
}

uint16_t theron_v1_native_frontend_pc(const TheronV1NativeFrontend *s)
{
    if (!s) return 0;
    if (s->bridge) {
        TheronV1NativeColdStage2 *stage=theron_v1_native_boot_bridge_stage(s->bridge);
        return stage ? stage->runtime.host.cpu.pc : 0;
    }
    return s->power.cpu.pc;
}

void theron_v1_native_frontend_close(TheronV1NativeFrontend *s)
{
    if (!s) return;
    if (s->bridge) {
        if (s->scan) theron_v1_native_boot_bridge_scanout_abort(s->bridge);
        theron_v1_native_boot_bridge_close(s->bridge);
    }
    theron_v1_cd_media_close(s->track19);
    theron_v1_cd_media_close(s->track02);
    theron_v1_cd_subchannel_close(s->subchannel);
    free(s->psg_events);
    free(s->pixels);
    free(s->jp_zip_path);
    free(s);
}

bool theron_v1_native_frontend_game_started(const TheronV1NativeFrontend *s)
{ return s && s->bridge; }

bool theron_v1_native_frontend_gameplay_ready(const TheronV1NativeFrontend *s)
{ return s && theron_v1_native_boot_bridge_gameplay_ready(s->bridge); }

TheronV1ScenePhysicalPad *theron_v1_native_frontend_port(TheronV1NativeFrontend *s)
{ return pad(s); }
uint64_t theron_v1_native_frontend_master(const TheronV1NativeFrontend *s)
{
    if (!s) return 0;
    if (s->bridge) {
        TheronV1NativeColdStage2 *stage=theron_v1_native_boot_bridge_stage(s->bridge);
        return stage ? stage->runtime.line.master.elapsed_master : 0;
    }
    return s->power.line.master.elapsed_master;
}
