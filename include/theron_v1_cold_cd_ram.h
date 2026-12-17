#ifndef THERON_V1_COLD_CD_RAM_H
#define THERON_V1_COLD_CD_RAM_H

#include "theron_v1_scene_cold_bank87.h"

/* Mutable storage for banks $68–$87. Only a source transfer receipt can
 * initialize a bank. The caller owns transfer order and intervening writes. */
typedef struct {
    uint8_t bytes[32][THERON_SCENE_COLD_BANK87_BYTES];
    uint32_t valid;
    uint8_t valid_pages[32];
    char track02_md5[33];
} TheronV1ColdCdRam;

/* Begin a new cold transfer sequence. No bank is readable until applied. */
bool theron_v1_cold_cd_ram_begin(TheronV1ColdCdRam *,const char *track02_md5);
/* Read and write fail for banks without a receipt and for invalid offsets. */
bool theron_v1_cold_cd_ram_read(const TheronV1ColdCdRam *,uint8_t bank,
    uint16_t offset,uint8_t *value);
bool theron_v1_cold_cd_ram_write(TheronV1ColdCdRam *,uint8_t bank,
    uint16_t offset,uint8_t value);

/* Apply one authenticated transfer at its source-owned boundary. A repeated
 * application replaces live bytes in that group. No other banks change. */
bool theron_v1_cold_cd_ram_apply_bootstrap(TheronV1ColdCdRam *,const TheronV1SceneColdBootstrap *);
bool theron_v1_cold_cd_ram_apply_87(TheronV1ColdCdRam *,const TheronV1SceneColdBank87 *);
bool theron_v1_cold_cd_ram_apply_84_86(TheronV1ColdCdRam *,const TheronV1SceneColdBanks84To86 *);
bool theron_v1_cold_cd_ram_apply_80_83(TheronV1ColdCdRam *,const TheronV1SceneColdBanks80To83 *);
bool theron_v1_cold_cd_ram_apply_7c_7f(TheronV1ColdCdRam *,const TheronV1SceneColdBanks7CTo7F *);
bool theron_v1_cold_cd_ram_apply_78_7b(TheronV1ColdCdRam *,const TheronV1SceneColdBanks78To7B *);
bool theron_v1_cold_cd_ram_apply_74_77(TheronV1ColdCdRam *,const TheronV1SceneColdBanks74To77 *);
bool theron_v1_cold_cd_ram_apply_70_73(TheronV1ColdCdRam *,const TheronV1SceneColdBanks70To73 *);
bool theron_v1_cold_cd_ram_apply_6c_6f(TheronV1ColdCdRam *,const TheronV1SceneColdBanks6CTo6F *);
bool theron_v1_cold_cd_ram_apply_68_6b(TheronV1ColdCdRam *,const TheronV1SceneColdBanks68To6B *);

#endif
