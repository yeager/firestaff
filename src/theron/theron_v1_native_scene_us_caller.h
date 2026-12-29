#ifndef THERON_V1_NATIVE_SCENE_US_CALLER_H
#define THERON_V1_NATIVE_SCENE_US_CALLER_H
/* The far-call cursor identifies a particular source caller. The first
 * caller has no $B0A9 requirement. Keep each cursor and JSR paired. */
static inline bool ub_us_bitfield_caller(TheronV1SceneColdMappedBus *b)
{
    static const struct {
        uint16_t cursor, jsr, dispatch;
    } variants[] = {
        {0xb5af,0xb5ad,0},
        {0xb67c,0xb67a,0xb651},
        {0xb747,0xb745,0xb71e},
        {0xb7fa,0xb7f8,0xb7f8},
        {0xb8ac,0xb8aa,0xb8aa},
        {0xb853,0xb851,0xb851}
    };
    static const uint8_t jsr[]={0x20,0x0b,0xb0};
    for (unsigned i=0;i<sizeof variants/sizeof variants[0];i++) {
        const uint8_t cursor[]={(uint8_t)variants[i].cursor,
                                (uint8_t)(variants[i].cursor>>8)};
        const uint8_t dispatch[]={(uint8_t)variants[i].dispatch,
                                  (uint8_t)(variants[i].dispatch>>8)};
        if (ub0_code(b,0x21f6,cursor,sizeof cursor) &&
            ub0_code(b,variants[i].jsr,jsr,sizeof jsr) &&
            (!variants[i].dispatch || ub0_code(b,0xb0a9,dispatch,sizeof dispatch)))
            return true;
    }
    return false;
}
#endif
