#include "theron_v1_syscard_cdda_play_handshake.h"
#include "theron_v1_syscard_cd_hw_prefix.h"
#include "theron_v1_syscard_cd_select.h"
#include "theron_v1_syscard_cd_handshake.h"

TheronV1CddaPlayHandshakeResult theron_v1_syscard_cdda_play_handshake_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !cpu || !cycles) return THERON_CDDA_PLAY_HANDSHAKE_INVALID;
    uint16_t pc=cpu->pc;
    bool ok=false;
    if ((pc>=0xe900u && pc<=0xe911u) || (pc>=0xe944u && pc<=0xe94du)) {
        TheronV1CdHwPrefixResult r=theron_v1_syscard_cd_hw_prefix_step(b,cpu,cycles);
        ok=r==THERON_CD_HW_PREFIX_STEP;
    } else if (pc==0xe933u || pc==0xe985u ||
        (pc>=0xe988u && pc<=0xe9c4u) || (pc>=0xea27u && pc<=0xea3au)) {
        TheronV1CdHandshakeResult r=theron_v1_syscard_cd_handshake_step(b,cpu,cycles);
        ok=r==THERON_CD_HANDSHAKE_STEP;
    } else if ((pc>=0xe913u && pc<0xe985u)) {
        TheronV1CdSelectResult r=theron_v1_syscard_cd_select_step(b,cpu,cycles);
        ok=r==THERON_CD_SELECT_STEP;
    }
    if (!ok) return THERON_CDDA_PLAY_HANDSHAKE_INVALID;
    if (cpu->pc==0xee43u || cpu->pc==0xeec1u || cpu->pc==0xefd2u || cpu->pc==0xefb2u) return THERON_CDDA_PLAY_HANDSHAKE_RETURN;
    return THERON_CDDA_PLAY_HANDSHAKE_STEP;
}
