#ifndef FIRESTAFF_DM1_PC34_C77_C79_NATIVE_TIMELINE_H
#define FIRESTAFF_DM1_PC34_C77_C79_NATIVE_TIMELINE_H
#include <stdint.h>
struct GameWorld_Compat;
/* Shared original F0403 owner: M11 action rows and M10 F0412 fire shield.
 * Return means valid completed source operation; successful distinguishes
 * the ordinary 0/partial-mana result. No World/View/context layout changes. */
int DM1_PC34_C77C78CreateShield(struct GameWorld_Compat* world,int champion,
    int spellShield,uint16_t ticks,int useMana,int* successful);
#endif
