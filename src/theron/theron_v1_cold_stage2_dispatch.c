#include "theron_v1_cold_stage2_dispatch.h"
#include "theron_v1_cold_stage2_prefix.h"
#include "theron_v1_cold_stage2_fade.h"
#include "theron_v1_cold_stage2_psg.h"
#include "theron_v1_cold_stage2_psg_return.h"
#include "theron_v1_cold_stage2_video.h"
#include "theron_v1_cold_stage2_entry.h"
#include "theron_v1_cold_stage2_bank.h"
#include "theron_v1_cold_stage2_cd_return.h"
#include "theron_v1_cold_startup_tiles.h"
#include "theron_v1_cold_startup_colors.h"
#include "theron_v1_cold_startup_boot.h"

TheronStage2DispatchResult theron_v1_cold_stage2_dispatch_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,unsigned *cycles)
{
    if (!b || !b->bound || !c || !cycles) return THERON_STAGE2_DISPATCH_INVALID;
    switch (c->pc) {
    case 0x4002: case 0x4009: case 0x4010: {
        TheronStage2PrefixResult r=theron_v1_cold_stage2_prefix_step(b,c,cycles);
        return r==THERON_STAGE2_PREFIX_STEP ? THERON_STAGE2_DISPATCH_STEP :
            THERON_STAGE2_DISPATCH_INVALID;
    }
    case 0x4011: case 0xe02d: case 0xf379: case 0xf37b: case 0xf37e:
    case 0x4014: case 0x4016: {
        TheronStage2FadeResult r=theron_v1_cold_stage2_fade_step(b,c,cycles);
        return r==THERON_STAGE2_FADE_STEP ? THERON_STAGE2_DISPATCH_STEP :
            THERON_STAGE2_DISPATCH_INVALID;
    }
    case 0x4018: case 0xe0d8:
    case 0xfe0c: case 0xfe0d: case 0xfe0e: case 0xfe10: case 0xfe11:
    case 0xfe13: case 0xfe15: case 0xfe17: case 0xfe19: case 0xfe1b:
    case 0xfe1c: case 0xfe1d: case 0xfe1f: case 0xfe2a: {
        TheronStage2PsgResult r=theron_v1_cold_stage2_psg_step(b,c,cycles);
        return r==THERON_STAGE2_PSG_STEP ? THERON_STAGE2_DISPATCH_STEP :
            THERON_STAGE2_DISPATCH_INVALID;
    }
    case 0xc019: case 0xc01b: case 0xc01d: case 0xc020: case 0xc022:
    case 0xc024: case 0xc026: case 0xc029: case 0xfe22: case 0xfe23:
    case 0xfe24: case 0xfe26: case 0xfe27: case 0xfe28: case 0xfe29: {
        TheronStage2PsgReturnResult r=theron_v1_cold_stage2_psg_return_step(b,c,cycles);
        if (r==THERON_STAGE2_PSG_RETURN_STEP) return THERON_STAGE2_DISPATCH_STEP;
        if (r==THERON_STAGE2_PSG_RETURN_BOUNDARY && c->pc==0xc01d)
            return THERON_STAGE2_DISPATCH_UNSUPPORTED;
        return THERON_STAGE2_DISPATCH_INVALID;
    }
    case 0x401b: case 0x401c: case 0x401e: case 0x401f:
    case 0x4020: case 0x4022: case 0x4024: case 0x4026: case 0x4028:
    case 0x402b: case 0x402d: case 0x4030: case 0x4031: case 0x4032:
    case 0x4034: case 0x4037: case 0x403a: case 0x403d: case 0x4040:
    case 0x4041: case 0x4043: case 0x4044: case 0x4046: case 0xe05a:
    case 0xf02d: case 0xf030: case 0xf033: case 0x4049: case 0x404b:
    case 0x404d: {
        TheronStage2VideoResult r=theron_v1_cold_stage2_video_step(b,c,cycles);
        if (r==THERON_STAGE2_VIDEO_STEP) return THERON_STAGE2_DISPATCH_STEP;
        return THERON_STAGE2_DISPATCH_INVALID;
    }
    case 0x40fa: case 0x40fd: case 0x4100: case 0x4102: case 0x4105: case 0x4107:
    case 0x410a: case 0x410c: case 0x410f: case 0x4111: case 0x4114: case 0x4116:
    case 0x4119: case 0x411b: case 0x411e: case 0x42d1: {
        TheronV1ColdHostResult r=theron_v1_cold_startup_boot_step(b,c,cycles);
        if (r==THERON_COLD_HOST_STEP) return THERON_STAGE2_DISPATCH_STEP;
        if (r==THERON_COLD_HOST_BOUNDARY && c->pc==0x42d1) return THERON_STAGE2_DISPATCH_UNSUPPORTED;
        return THERON_STAGE2_DISPATCH_INVALID;
    }
    case 0x40f7: case 0xe07b: case 0x4b4d: case 0x4b4e: case 0x4b4f:
    case 0x4b50: case 0x4b53: case 0x4b54: case 0x4b57: case 0x4b5a: case 0x4b5b:
    case 0x4b5e: case 0x4b61: case 0x4b68: case 0x4b69: case 0x4b6a: case 0x4b6b:
    case 0x4bb2: case 0x4bb3: case 0x4bb4: case 0x4bb5: case 0x4bb8: case 0x4bb9:
    case 0x4bbc: case 0x4bbf: case 0x4bc0: case 0x4bc3: case 0x4bc6: case 0x4bcd:
    case 0x4bce: case 0x4bcf: case 0x4bd0: {
        TheronStage2EntryResult r=theron_v1_cold_startup_colors_step(b,c,cycles);
        if (r==THERON_STAGE2_ENTRY_STEP) return THERON_STAGE2_DISPATCH_STEP;
        if (r==THERON_STAGE2_ENTRY_BOUNDARY && c->pc==0xe07b) return THERON_STAGE2_DISPATCH_SERVICE;
        if (r==THERON_STAGE2_ENTRY_BOUNDARY && c->pc==0x40fa) return THERON_STAGE2_DISPATCH_UNSUPPORTED;
        return THERON_STAGE2_DISPATCH_INVALID;
    }
    case 0x40f4: case 0x4438: case 0x443a: case 0x443c: case 0x443e:
    case 0x4440: case 0x4441: case 0x4443: case 0x4445: case 0x4447: case 0x4449:
    case 0x444b: case 0x444c: case 0x444e: case 0x444f: case 0x4451: case 0x4453:
    case 0x4455: case 0x4457: case 0x4459: case 0x445a: case 0x445b: case 0x445d:
    case 0x445e: case 0x445f: case 0x4460: case 0x4462: case 0x4464: case 0x4467:
    case 0x446a: case 0x446b: case 0x446c: case 0x446e: case 0x4470: case 0x4472:
    case 0x4475: case 0x4478: case 0x4479: case 0x447b: {
        TheronStage2EntryResult r=theron_v1_cold_startup_tiles_step(b,c,cycles);
        if (r==THERON_STAGE2_ENTRY_STEP) return THERON_STAGE2_DISPATCH_STEP;
        if (r==THERON_STAGE2_ENTRY_BOUNDARY && c->pc==0x40f7)
            return THERON_STAGE2_DISPATCH_UNSUPPORTED;
        return THERON_STAGE2_DISPATCH_INVALID;
    }
    case 0x40e3: case 0x40e6: case 0x40e8: case 0x40e9: case 0x40eb: case 0x40ee:
    case 0x447c: case 0x447e: case 0x4481: case 0x4483: case 0x4486: case 0x4488: case 0x448b: case 0x448d: case 0x4490: case 0x4492: case 0x4495: case 0x4497: case 0x449a: case 0x449c: case 0x449f: case 0x44a1: case 0x44a4: case 0x44a6: case 0x44a9: case 0x44ab: case 0x44ae: case 0x44b0: case 0x44b3: case 0x44b5: case 0x44b8: case 0x44ba: case 0x44bd: case 0x44bf: case 0x44c2: case 0x44c4: case 0x44c7: case 0x44c9: case 0x44cc:
    case 0x40f1: case 0x44cd: case 0x44ce: case 0x44d0: case 0x44d2:
    case 0x44d4: case 0x44d6: case 0x44d9: case 0x44db: case 0x44dd:
    case 0x44df: case 0x44e1: case 0x44e3: case 0x44e5: case 0x44ec:
    case 0x44ed: case 0x44ef: case 0x44f1: case 0x44f3: case 0x44f5:
    case 0x44f7: case 0x44f9: case 0x44fb: case 0x4502: case 0x4503:
    case 0x4505: case 0x4507: case 0x4509: case 0x450b: case 0x450d:
    case 0x4510: case 0x4511:
    case 0xe069: case 0xe267: case 0xe269: case 0xe26a: case 0xe26b:
    case 0xe26c: case 0xe26d: case 0xe26e: case 0xe270: case 0xe277:
    case 0xe27a: case 0xe27d: case 0xe27e: case 0xe281: case 0xe284:
    case 0xe286: case 0xe288: case 0xe28b: case 0xe28e: case 0xe291:
    case 0x4143: case 0x4145: case 0x4147: case 0x4149: case 0x414b:
    case 0x414d: case 0x414f: case 0x4151: case 0x4153: case 0x4155:
    case 0x4157: case 0x4159: case 0x415b: case 0x415d: case 0x415f:
    case 0x4161: case 0x4163: case 0xe04e: case 0x4166: case 0x4168:
    case 0x416a: case 0x416c: case 0x416e: case 0x4170: case 0x4172: case 0xe054: case 0x4175: case 0x4176:
    case 0x4177: case 0x4178: {
        TheronStage2EntryResult r=theron_v1_cold_stage2_entry_step(b,c,cycles);
        if (r==THERON_STAGE2_ENTRY_STEP) return THERON_STAGE2_DISPATCH_STEP;
        if (r==THERON_STAGE2_ENTRY_BOUNDARY && (c->pc==0xe04e || c->pc==0xe054))
            return THERON_STAGE2_DISPATCH_SERVICE;
        return THERON_STAGE2_DISPATCH_INVALID;
    }
    case 0x406c: case 0x4080: case 0x4081: case 0x4084: case 0x4086:
    case 0x4087: case 0x408a: case 0x408c: case 0x408d: case 0x4090:
    case 0x4092: case 0x4093: case 0x4096: case 0x4098: case 0x409a:
    case 0x409c: case 0x409e: case 0x40a0: case 0x40a2: case 0x40a4:
    case 0x40a7: case 0x40d0: case 0x40d2: case 0x40d4: case 0xe00f: {
        TheronStage2CdReturnResult r=theron_v1_cold_stage2_cd_return_step(b,c,cycles);
        if (r==THERON_STAGE2_CD_RETURN_STEP) return THERON_STAGE2_DISPATCH_STEP;
        if (r==THERON_STAGE2_CD_RETURN_SERVICE) return THERON_STAGE2_DISPATCH_SERVICE;
        return THERON_STAGE2_DISPATCH_INVALID;
    }
    case 0x4050: case 0x4053: case 0x4055: case 0x405c: case 0x405e:
    case 0x405f: case 0x4061: case 0x4062: case 0x4064: case 0x4065:
    case 0x4067: case 0x4068: case 0x406a: case 0x40a9: case 0x40aa:
    case 0x40ad: case 0x40af: case 0x40b0: case 0x40b3: case 0x40b5:
    case 0x40b6: case 0x40b9: case 0x40bb: case 0x40bc: case 0x40bf:
    case 0x40c1: case 0x40c3: case 0x40c5: case 0x40c7: case 0x40c9:
    case 0x40cb: case 0x40cd: case 0xe009: {
        TheronStage2BankResult r=theron_v1_cold_stage2_bank_step(b,c,cycles);
        if (r==THERON_STAGE2_BANK_STEP) return THERON_STAGE2_DISPATCH_STEP;
        if (r==THERON_STAGE2_BANK_BOUNDARY && c->pc==0xe009)
            return THERON_STAGE2_DISPATCH_SERVICE;
        return THERON_STAGE2_DISPATCH_INVALID;
    }
    default: return THERON_STAGE2_DISPATCH_INVALID;
    }
}
