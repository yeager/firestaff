#ifndef M11_DM1_CLI_SOURCE_UI_WAIT_H
#define M11_DM1_CLI_SOURCE_UI_WAIT_H
/* CLI/test-only const UI observation. Existing View/World layouts are unchanged. */
#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include <stddef.h>
#include <string.h>

typedef struct M11_Dm1SourceUiWaitState {
    const M11_GameViewState *owner;
    const void *dungeonIdentity;
    int valid, sourceIdle, portraitSurface, portraitIdle, candidateFrameReady;
    int map, x, y, direction, candidateOrdinal, candidatePartyIndex;
    unsigned int tick, sensorGeneration, panelGeneration, hocMaterialHash;
} M11_Dm1SourceUiWaitState;
#ifdef __cplusplus
extern "C" {
#endif
int M11_GameView_ReadDm1SourceUiWaitState(const M11_GameViewState *state,
    M11_Dm1SourceUiWaitState *out);
#ifdef __cplusplus
}
#endif

enum { M11_DM1_CLI_WAIT_NONE=0, M11_DM1_CLI_WAIT_SOURCE_IDLE=1,
       M11_DM1_CLI_WAIT_CANDIDATE=2 };
typedef struct M11_Dm1CliSourceWait {
    int kind;
    int expected[4];
    const char *tokenEnd;
} M11_Dm1CliSourceWait;

/* Returns1 for a valid new token,0 for an unrelated old token,-1 for
 * malformed new-token arguments. No cursor/engine/cache mutation. */
static inline int M11_Dm1CliSourceWait_Parse(const char *token,size_t len,
    M11_Dm1CliSourceWait *out)
{
    static const char idle[]="wait-source-ui-idle";
    static const char candidate[]="wait-candidate";
    static const unsigned int idleMax[4]={DUNGEON_MAX_MAPS-1u,31u,31u,3u};
    static const unsigned int candidateMax[2]={23u,3u};
    size_t pos;
    int count;
    const unsigned int *maximum;
    M11_Dm1CliSourceWait parsed={0};
    if(!token||!out)return -1;
    if(len>=sizeof(idle)-1u&&!memcmp(token,idle,sizeof(idle)-1u)){
        pos=sizeof(idle)-1u;count=4;maximum=idleMax;
        parsed.kind=M11_DM1_CLI_WAIT_SOURCE_IDLE;
    }else if(len>=sizeof(candidate)-1u&&!memcmp(token,candidate,sizeof(candidate)-1u)){
        pos=sizeof(candidate)-1u;count=2;maximum=candidateMax;
        parsed.kind=M11_DM1_CLI_WAIT_CANDIDATE;
    }else return 0;
    for(int i=0;i<count;i++){
        unsigned int value=0;
        if(pos>=len||token[pos++]!=':'||pos>=len||token[pos]<'0'||token[pos]>'9')return -1;
        do {
            unsigned int digit=(unsigned int)(token[pos++]-'0');
            if(value>maximum[i]/10u||value*10u+digit>maximum[i])return -1;
            value=value*10u+digit;
        }while(pos<len&&token[pos]>='0'&&token[pos]<='9');
        parsed.expected[i]=(int)value;
    }
    if(pos!=len)return -1;
    parsed.tokenEnd=token+len;
    *out=parsed;
    return 1;
}

static inline int M11_Dm1CliSourceWait_Ready(const M11_Dm1CliSourceWait *wait,
    const M11_Dm1SourceUiWaitState *now,const M11_Dm1SourceUiWaitState *presented)
{
    if(!wait||!now||!presented||!now->valid||!presented->valid||
       !now->sourceIdle||now->owner!=presented->owner||
       now->dungeonIdentity!=presented->dungeonIdentity||
       now->map!=presented->map||now->x!=presented->x||now->y!=presented->y||
       now->direction!=presented->direction)return 0;
    if(wait->kind==M11_DM1_CLI_WAIT_SOURCE_IDLE)
        return now->portraitIdle&&presented->portraitSurface&&now->map==wait->expected[0]&&
            now->x==wait->expected[1]&&now->y==wait->expected[2]&&
            now->direction==wait->expected[3];
    if(wait->kind==M11_DM1_CLI_WAIT_CANDIDATE)
        return now->candidateFrameReady&&presented->candidateFrameReady&&
            now->candidateOrdinal==wait->expected[0]&&
            now->candidatePartyIndex==wait->expected[1]&&
            now->candidateOrdinal==presented->candidateOrdinal&&
            now->candidatePartyIndex==presented->candidatePartyIndex&&
            now->tick==presented->tick&&
            now->sensorGeneration==presented->sensorGeneration&&
            now->panelGeneration==presented->panelGeneration&&
            now->hocMaterialHash&&now->hocMaterialHash==presented->hocMaterialHash;
    return 0;
}
static inline int M11_Dm1CliSourceWait_Poll(M11_Dm1CliSourceWait *wait,
    const M11_Dm1SourceUiWaitState *now,const M11_Dm1SourceUiWaitState *presented,
    const char **cursor)
{
    if(!cursor||!M11_Dm1CliSourceWait_Ready(wait,now,presented))return 0;
    *cursor=wait->tokenEnd;
    memset(wait,0,sizeof(*wait));
    return 1;
}
#endif
