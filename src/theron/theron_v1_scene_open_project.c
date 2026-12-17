#include "theron_v1_scene_open_project.h"
#include "theron_v1_scene_media_internal.h"

#define PROJECT_TAG UINT32_C(0x4f505231)
static const uint8_t code_jp[]={
    0x20,0x3a,0x45,0x06,0x85,0xbb,0x86,0xba,0x64,0xb9,0xa5,0x42,
    0x0a,0x26,0xb9,0x0a,0x26,0xb9,0x0a,0x26,0xb9,0x0a,0x26,0xb9,
    0x0a,0x26,0xb9,0x18,0x65,0x43,0x90,0x02,0xe6,0xb9,0x18,0x69,
    0xd0,0x85,0xb8,0xa9,0x07,0x65,0xb9,0x85,0xb9,0x64,0xb7,0xa5,
    0x29,0x0a,0x26,0xb7,0x0a,0x26,0xb7,0x0a,0x26,0xb7,0x0a,0x26,
    0xb7,0x0a,0x26,0xb7,0x0a,0x26,0xb7,0x18,0x65,0x2d,0x90,0x02,
    0xe6,0xb7,0x18,0x65,0x2e,0x90,0x02,0xe6,0xb7,0x18,0x69,0xb8,
    0x85,0xb6,0xa5,0xb7,0x69,0x0b,0x85,0xb7,0x20,0x0d,0x57,0xc5,
    0xbb,0x90,0x02,0xa9,0xff,0x1a,0x60,
};
static const uint8_t code_us[]={
    0x20,0x40,0x45,0x06,0x85,0xbb,0x86,0xba,0x64,0xb9,0xa5,0x42,
    0x0a,0x26,0xb9,0x0a,0x26,0xb9,0x0a,0x26,0xb9,0x0a,0x26,0xb9,
    0x0a,0x26,0xb9,0x18,0x65,0x43,0x90,0x02,0xe6,0xb9,0x18,0x69,
    0xd0,0x85,0xb8,0xa9,0x07,0x65,0xb9,0x85,0xb9,0x64,0xb7,0xa5,
    0x29,0x0a,0x26,0xb7,0x0a,0x26,0xb7,0x0a,0x26,0xb7,0x0a,0x26,
    0xb7,0x0a,0x26,0xb7,0x0a,0x26,0xb7,0x18,0x65,0x2d,0x90,0x02,
    0xe6,0xb7,0x18,0x65,0x2e,0x90,0x02,0xe6,0xb7,0x18,0x69,0xb8,
    0x85,0xb6,0xa5,0xb7,0x69,0x0b,0x85,0xb7,0x20,0x0f,0x57,0xc5,
    0xbb,0x90,0x02,0xa9,0xff,0x1a,0x60,
};

bool theron_v1_scene_open_project_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneOpenProjectSource *out)
{
    if (!out || !md5 || !theron_v1_track02_raw_bytes_match_md5(track,size,md5))
        return false;
    bool jp=scene_media_jp(md5);
    uint8_t actual[sizeof code_jp];
    if (!scene_media_copy_user(track,size,md5,(jp ? 0x81800u+0x1764u :
        0x82000u+0x1766u),actual,sizeof actual) ||
        memcmp(actual,jp ? code_jp : code_us,sizeof actual)) return false;
    *out=(TheronV1SceneOpenProjectSource){jp,PROJECT_TAG}; return true;
}

bool theron_v1_scene_open_project_begin(const TheronV1SceneOpenProjectSource *s,
    const TheronV1SceneOpenScanStep *step,TheronV1SceneOpenProject *state,
    TheronV1SceneOpenProjectCall *out)
{
    if (!s || s->tag!=PROJECT_TAG || !step || !state || state->phase || !out ||
        step->next_pc!=(s->jp ? 0x5764u : 0x5766u)) return false;
    state->phase=1;
    *out=(TheronV1SceneOpenProjectCall){step->next_pc,step->a,step->x,step->y};
    return true;
}

bool theron_v1_scene_open_project_after_save(const TheronV1SceneOpenProjectSource *s,
    TheronV1SceneOpenProject *state,uint8_t *ram,size_t size,uint8_t a,uint8_t x,uint8_t y,
    bool decimal,TheronV1SceneOpenProjectCall *out)
{
    if (!s || s->tag!=PROJECT_TAG || !state || state->phase!=1 ||
        !ram || size<8192u || decimal || !out) return false;
    /* $5768/$576A begins with STA $BB, then STX $BA and STZ $B9.
     * Each subsequent source ADC starts with CLC. */
    ram[0xbb]=a; ram[0xba]=x; ram[0xb9]=0;
    uint16_t p=(uint16_t)(32u*ram[0x42]+ram[0x43]+0x7d0u);
    ram[0xb8]=(uint8_t)p; ram[0xb9]=(uint8_t)(p>>8);
    ram[0xb7]=0;
    p=(uint16_t)(64u*ram[0x29]);
    ram[0xb7]=(uint8_t)(p>>8);
    unsigned sum=(unsigned)(uint8_t)p+ram[0x2d];
    if (sum>255u) ++ram[0xb7];
    sum=(unsigned)(uint8_t)sum+ram[0x2e];
    if (sum>255u) ++ram[0xb7];
    sum=(unsigned)(uint8_t)sum+0xb8u;
    ram[0xb6]=(uint8_t)sum;
    ram[0xb7]=(uint8_t)(ram[0xb7]+0x0bu+(sum>>8));
    state->phase=2;
    /* Registers at the JSR $570D are A=final high byte, X/Y unchanged
     * by the scratch-save trampoline and operand construction. */
    *out=(TheronV1SceneOpenProjectCall){(uint16_t)(s->jp ? 0x570du : 0x570fu),
                                      ram[0xb7],x,y};
    return true;
}

bool theron_v1_scene_open_project_finish(const TheronV1SceneOpenProjectSource *s,
    TheronV1SceneOpenProject *state,const uint8_t *ram,size_t size,uint8_t a,
    TheronV1SceneOpenProjectCall *out)
{
    if (!s || s->tag!=PROJECT_TAG || !state || state->phase!=2 ||
        !ram || size<8192u || !out) return false;
    uint8_t value=a<ram[0xbb] ? (uint8_t)(a+1u) : 0;
    *out=(TheronV1SceneOpenProjectCall){(uint16_t)(s->jp ? 0x57cau : 0x57ccu),
                                      value,0,0};
    state->phase=3; return true;
}


bool theron_v1_scene_open_project_resolve(const TheronV1SceneOpenProjectSource *s,
    const TheronV1SceneProjectArithmeticSource *arithmetic,TheronV1SceneOpenProject *state,
    uint8_t *ram,size_t size,bool decimal,TheronV1SceneOpenProjectCall *out)
{
    TheronV1SceneProjectArithmeticResult result;
    if (!s || s->tag!=PROJECT_TAG || !arithmetic || s->jp!=arithmetic->jp ||
        !state || state->phase!=2 || !ram || size<8192u || decimal || !out)
        return false;
    if (!theron_v1_scene_project_arithmetic(arithmetic,ram,size,false,&result))
        return false;
    return theron_v1_scene_open_project_finish(s,state,ram,size,result.a,out);
}
