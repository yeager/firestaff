#include "theron_v1_scene_scan_resume.h"

#define RESUME_TAG UINT32_C(0x53525331)
#define RESUME_US_TAG UINT32_C(0x53525332)

bool theron_v1_scene_scan_resume_read_jp(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneScanResumeSource *out)
{
    TheronV1SceneScanResumeSource result;
    if (!out ||
        !theron_v1_scene_handler_return_read_jp(track,size,md5,&result.handler) ||
        !theron_v1_scene_render_slot_scan_read_jp(track,size,md5,&result.scan))
        return false;
    result.tag=RESUME_TAG;
    *out=result;
    return true;
}

bool theron_v1_scene_scan_resume_read_us(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneScanResumeSource *out)
{
    TheronV1SceneScanResumeSource result;
    if (!out ||
        !theron_v1_scene_handler_return_read_us(track,size,md5,&result.handler) ||
        !theron_v1_scene_render_slot_scan_read_us(track,size,md5,&result.scan))
        return false;
    result.tag=RESUME_US_TAG;
    *out=result;
    return true;
}

static bool scan_resume(const TheronV1SceneScanResumeSource *source,
    uint16_t saved_handle, uint8_t saved_y, uint8_t saved_cursor,
    uint8_t x, uint8_t direction, const uint8_t *ram, size_t ram_size,
    TheronV1SceneScanResume *out, bool us)
{
    TheronV1SceneHandlerReturn ret;
    TheronV1SceneRenderSlotScanItem item;
    TheronV1SceneScanResume result;
    if (!source || source->tag!=(us ? RESUME_US_TAG : RESUME_TAG) || !out ||
        !(us ? theron_v1_scene_handler_return_us : theron_v1_scene_handler_return_jp)(
            &source->handler,saved_handle,
            saved_y,saved_cursor,&ret))
        return false;
    TheronV1SceneRenderSlotScanResult scan =
        (us ? theron_v1_scene_render_slot_scan_next_us : theron_v1_scene_render_slot_scan_next_jp)(
            &source->scan,direction,
            ret.cursor,ram,ram_size,&item);
    if (scan==THERON_RENDER_SCAN_INVALID) return false;
    result.x=x;
    result.y=ret.pose_y;
    if (scan==THERON_RENDER_SCAN_ITEM) {
        result.kind=THERON_SCAN_RESUME_ITEM;
        result.handle=item.handle;
        result.cursor=item.stage;
        result.index=item.index;
    } else {
        result.kind=THERON_SCAN_RESUME_GROUND;
        /* Empty slots load $FFFF into $36/$37. If the handler was the
         * final slot, no load occurs before $CDC8. */
        result.handle=ret.cursor<30u ? 0xffffu : ret.handle;
        result.cursor=30;
        result.index=0xffu;
    }
    *out=result;
    return true;
}

bool theron_v1_scene_scan_resume_jp(const TheronV1SceneScanResumeSource *s,
    uint16_t h,uint8_t y,uint8_t cursor,uint8_t x,uint8_t direction,
    const uint8_t *ram,size_t size,TheronV1SceneScanResume *out)
{ return scan_resume(s,h,y,cursor,x,direction,ram,size,out,false); }

bool theron_v1_scene_scan_resume_us(const TheronV1SceneScanResumeSource *s,
    uint16_t h,uint8_t y,uint8_t cursor,uint8_t x,uint8_t direction,
    const uint8_t *ram,size_t size,TheronV1SceneScanResume *out)
{ return scan_resume(s,h,y,cursor,x,direction,ram,size,out,true); }
