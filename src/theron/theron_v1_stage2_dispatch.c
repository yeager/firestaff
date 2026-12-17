#include "theron_v1_stage2_dispatch.h"

static bool mapped_byte(const uint8_t mpr[8], const uint8_t *ram,
    uint16_t address, TheronV1Stage2BankRead read_bank, void *context,
    uint8_t *out)
{
    uint8_t bank=mpr[address>>13];
    const uint8_t *bytes=ram;
    size_t size=8192u, offset=address&0x1fffu;
    if (bank!=mpr[1] &&
        (!read_bank || !read_bank(context,bank,&bytes,&size))) return false;
    if (!bytes || offset>=size) return false;
    *out=bytes[offset];
    return true;
}

bool theron_v1_stage2_dispatch(const TheronV1Stage2PollGate *gate,
    const uint8_t mpr[8], const uint8_t *ram, size_t size,
    TheronV1Stage2BankRead read_bank, void *context,
    TheronV1Stage2Dispatch *out)
{
    if (!gate || !gate->gate_executed || gate->next_pc!=0x40dcu ||
        !mpr || !ram || size<8192u || !out) return false;
    uint16_t cursor=(uint16_t)(ram[0x1c]|((uint16_t)ram[0x1d]<<8));
    uint8_t opcode, lo, hi;
    if (!mapped_byte(mpr,ram,cursor,read_bank,context,&opcode) ||
        opcode>=0x5cu) return false;
    uint8_t shifted=(uint8_t)(opcode<<1);
    uint16_t vector=(uint16_t)(0x410du+shifted);
    if (!mapped_byte(mpr,ram,vector,read_bank,context,&lo) ||
        !mapped_byte(mpr,ram,(uint16_t)(vector+1u),read_bank,context,&hi))
        return false;
    TheronV1Stage2Dispatch result={
        (uint16_t)(lo|((uint16_t)hi<<8)),opcode,shifted,shifted,0,
        (opcode&0x80u)!=0,shifted==0,(shifted&0x80u)!=0
    };
    *out=result;
    return true;
}

TheronV1Stage2HandlerRoute theron_v1_stage2_dispatch_id0b(
    const TheronV1Stage2PollGate *gate, const uint8_t mpr[8],
    uint8_t *ram, size_t size, bool decimal_mode,
    TheronV1Stage2BankRead read_bank, void *context, TheronV1Stage2Handler *out)
{
    if (!out) return THERON_STAGE2_HANDLER_INVALID;
    TheronV1Stage2Handler result={0};
    if (!theron_v1_stage2_dispatch(gate,mpr,ram,size,read_bank,context,
                                   &result.dispatch))
        return THERON_STAGE2_HANDLER_INVALID;
    if (result.dispatch.opcode!=0x0bu) {
        *out=result;
        return THERON_STAGE2_HANDLER_OTHER;
    }
    if (result.dispatch.target!=0x4259u ||
        !theron_v1_stage2_id0b_advance(mpr,ram,size,decimal_mode,read_bank,
                                       context,&result.advance))
        return THERON_STAGE2_HANDLER_INVALID;
    *out=result;
    return THERON_STAGE2_HANDLER_ID0B;
}
