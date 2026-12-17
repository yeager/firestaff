#include "theron_v1_cold_cd_ram.h"
#include "theron_v1_track02.h"
#include <string.h>

static bool known_md5(const char *md5)
{
    return md5 && (!strcmp(md5,THERON_TRACK02_MD5_JP_BIN) ||
        !strcmp(md5,THERON_TRACK02_MD5_JP_ISO) ||
        !strcmp(md5,THERON_TRACK02_MD5_US_BIN) ||
        !strcmp(md5,THERON_TRACK02_MD5_US_ISO));
}

bool theron_v1_cold_cd_ram_begin(TheronV1ColdCdRam *ram,const char *md5)
{
    if (!ram || !known_md5(md5)) return false;
    char identity[33];
    memcpy(identity,md5,sizeof identity);
    ram->valid=0;
    memset(ram->valid_pages,0,sizeof ram->valid_pages);
    memcpy(ram->track02_md5,identity,sizeof identity);
    return true;
}

static bool address_ok(const TheronV1ColdCdRam *ram,uint8_t bank,uint16_t offset)
{
    return ram && bank>=0x68u && bank<=0x87u &&
        offset<THERON_SCENE_COLD_BANK87_BYTES &&
        (ram->valid_pages[bank-0x68u] & (1u<<(offset/2048u)))!=0;
}
bool theron_v1_cold_cd_ram_read(const TheronV1ColdCdRam *ram,uint8_t bank,
    uint16_t offset,uint8_t *value)
{
    if (!value || !address_ok(ram,bank,offset)) return false;
    *value=ram->bytes[bank-0x68u][offset];
    return true;
}
bool theron_v1_cold_cd_ram_write(TheronV1ColdCdRam *ram,uint8_t bank,
    uint16_t offset,uint8_t value)
{
    if (!address_ok(ram,bank,offset)) return false;
    ram->bytes[bank-0x68u][offset]=value;
    return true;
}

static bool apply(TheronV1ColdCdRam *ram,uint8_t first,unsigned count,
    const void *bytes,bool ready,const char md5[33])
{
    if (!ram || !bytes || !ready || !known_md5(ram->track02_md5) ||
        !memchr(md5,0,33) || strcmp(ram->track02_md5,md5) ||
        first<0x68u || count>32u || (unsigned)(first-0x68u)+count>32u)
        return false;
    unsigned index=first-0x68u;
    memcpy(ram->bytes[index],bytes,(size_t)count*THERON_SCENE_COLD_BANK87_BYTES);
    for (unsigned i=0;i<count;++i) {
        ram->valid|=UINT32_C(1)<<(index+i);
        ram->valid_pages[index+i]=15u;
    }
    return true;
}

bool theron_v1_cold_cd_ram_apply_87(TheronV1ColdCdRam *ram,const TheronV1SceneColdBank87 *receipt)
{
    return receipt && apply(ram,0x87u,1u,receipt->bytes,receipt->ready,receipt->track02_md5);
}

bool theron_v1_cold_cd_ram_apply_84_86(TheronV1ColdCdRam *ram,const TheronV1SceneColdBanks84To86 *receipt)
{
    return receipt && apply(ram,0x84u,3u,receipt->bytes,receipt->ready,receipt->track02_md5);
}

bool theron_v1_cold_cd_ram_apply_80_83(TheronV1ColdCdRam *ram,const TheronV1SceneColdBanks80To83 *receipt)
{
    return receipt && apply(ram,0x80u,4u,receipt->bytes,receipt->ready,receipt->track02_md5);
}

bool theron_v1_cold_cd_ram_apply_7c_7f(TheronV1ColdCdRam *ram,const TheronV1SceneColdBanks7CTo7F *receipt)
{
    return receipt && apply(ram,0x7cu,4u,receipt->bytes,receipt->ready,receipt->track02_md5);
}

bool theron_v1_cold_cd_ram_apply_78_7b(TheronV1ColdCdRam *ram,const TheronV1SceneColdBanks78To7B *receipt)
{
    return receipt && apply(ram,0x78u,4u,receipt->bytes,receipt->ready,receipt->track02_md5);
}

bool theron_v1_cold_cd_ram_apply_74_77(TheronV1ColdCdRam *ram,const TheronV1SceneColdBanks74To77 *receipt)
{
    return receipt && apply(ram,0x74u,4u,receipt->bytes,receipt->ready,receipt->track02_md5);
}

bool theron_v1_cold_cd_ram_apply_70_73(TheronV1ColdCdRam *ram,const TheronV1SceneColdBanks70To73 *receipt)
{
    return receipt && apply(ram,0x70u,4u,receipt->bytes,receipt->ready,receipt->track02_md5);
}

bool theron_v1_cold_cd_ram_apply_6c_6f(TheronV1ColdCdRam *ram,const TheronV1SceneColdBanks6CTo6F *receipt)
{
    return receipt && apply(ram,0x6cu,4u,receipt->bytes,receipt->ready,receipt->track02_md5);
}

bool theron_v1_cold_cd_ram_apply_68_6b(TheronV1ColdCdRam *ram,const TheronV1SceneColdBanks68To6B *receipt)
{
    return receipt && apply(ram,0x68u,4u,receipt->bytes,receipt->ready,receipt->track02_md5);
}


bool theron_v1_cold_cd_ram_apply_bootstrap(TheronV1ColdCdRam *ram,
    const TheronV1SceneColdBootstrap *receipt)
{
    if (!ram || !receipt || !receipt->ready ||
        !known_md5(ram->track02_md5) || !memchr(receipt->track02_md5,0,33u) ||
        strcmp(ram->track02_md5,receipt->track02_md5)) return false;
    unsigned index=0x80u-0x68u;
    memcpy(ram->bytes[index],receipt->bytes,THERON_SCENE_COLD_BOOTSTRAP_BYTES);
    ram->valid_pages[index]|=7u;
    if (ram->valid_pages[index]==15u) ram->valid|=UINT32_C(1)<<index;
    return true;
}
