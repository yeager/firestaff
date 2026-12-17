#include "theron_v1_stage2_indexed_store.h"
#include "theron_v1_stage2_return.h"
#include "theron_v1_stage2_runtime_handoff.h"
#include "theron_v1_scene_media_internal.h"

#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t bytes[8192];
    bool available;
} Bank;

static bool read_bank(void *context, uint8_t bank, const uint8_t **bytes,
                      size_t *size)
{
    Bank *b = context;
    if (bank != 0x80 || !b->available) return false;
    *bytes = b->bytes;
    *size = sizeof b->bytes;
    return true;
}

static void exercise(Bank *bank)
{
    uint8_t ram[8192] = {0}, mpr[8] = {0};
    TheronV1Stage2IndexedStore r = {0};
    mpr[1] = 0xf8; mpr[2] = 0x80;
    /* Controlled live operand state, using the original instruction byte
     * at $425C as data in the mapped bank. */
    ram[0x1c] = 0x5b; ram[0x1d] = 0x42;
    bank->available = true;
    assert(theron_v1_stage2_indexed_store(mpr,ram,sizeof ram,0x0a,1,
                                         read_bank,bank,&r));
    assert(r.source == 0x425c && r.destination == 0x278a &&
           r.next_pc == 0x4261 && r.a == bank->bytes[0x25c] &&
           r.x == 0x0a && r.y == 1 && r.negative && !r.zero &&
           ram[0x78a] == r.a);
    /* ID $0B reads the index and compares the old state to the
     * second operand, then loads that operand again for the store. */
    ram[0x1c] = 0x5b; ram[0x1d] = 0x42;
    ram[0x780+0xb1] = 0x20;
    TheronV1Stage2Id0B id = {0};
    assert(theron_v1_stage2_id0b_store(mpr,ram,sizeof ram,0,
                                      read_bank,bank,&id));
    assert(id.reader.x == 0xb1 && id.reader.y == 2 &&
           id.reader.a == 0x20 && id.reader.operand == 0x1c &&
           id.reader.carry && !id.reader.zero && !id.reader.negative);
    assert(id.store.a == 0x1c && id.store.destination == 0x2831 &&
           ram[0x831] == 0x1c && !id.store.zero && !id.store.negative);
    /* INY wraps as a byte; CMP flags survive the final LDA/STA. */
    ram[0x1c] = 0x00; ram[0x1d] = 0x21;
    ram[0x100] = 0x0a; ram[0x101] = 0xfe; ram[0x78a] = 1;
    assert(theron_v1_stage2_id0b_store(mpr,ram,sizeof ram,0xff,
                                      NULL,NULL,&id));
    assert(id.reader.y == 1 && !id.reader.carry &&
           !id.reader.zero && !id.reader.negative &&
           id.store.a == 0xfe && id.store.negative && ram[0x78a] == 0xfe);
    /* The second operand crosses a page into an unavailable bank. */
    ram[0x1c] = 0xfe; ram[0x1d] = 0x5f; bank->bytes[0x1fff] = 0x0a;
    mpr[3] = 0x81;
    TheronV1Stage2Id0B old_id = id;
    assert(!theron_v1_stage2_id0b_store(mpr,ram,sizeof ram,0,
                                       read_bank,bank,&id));
    assert(ram[0x78a] == 0xfe && id.store.a == old_id.store.a);
    /* The ID $0B tail advances the source cursor by three and stops
     * before the external calls at $40CC. */
    ram[0x1c]=0xfe; ram[0x1d]=0x21;
    ram[0x1fe]=0x0b; ram[0x1ff]=0x0a; ram[0x200]=0xfe;
    TheronV1Stage2Id0BAdvance advance={0};
    assert(theron_v1_stage2_id0b_advance(mpr,ram,sizeof ram,false,
                                         read_bank,bank,&advance));
    assert(advance.cursor==0x2201 && advance.next_pc==0x40cc &&
           advance.a==0x22 && !advance.carry && !advance.zero &&
           !advance.negative && !advance.overflow &&
           ram[0x1c]==1 && ram[0x1d]==0x22 && ram[0x78a]==0xfe);
    /* Cursor crosses the signed high-byte boundary. */
    mpr[3]=0xf8; mpr[4]=0xf8;
    ram[0x1c]=0xfe; ram[0x1d]=0x7f;
    ram[0x1ffe]=0x0b; ram[0x1fff]=0x0a; ram[0]=0x81;
    assert(theron_v1_stage2_id0b_advance(mpr,ram,sizeof ram,false,
                                         NULL,NULL,&advance));
    assert(advance.cursor==0x8001 && advance.negative && advance.overflow &&
           !advance.carry && ram[0x78a]==0x81);
    /* $FFFF wraps to $0000 in the operand address and cursor. */
    mpr[7]=0xf8; mpr[0]=0xf8;
    ram[0x1c]=0xfe; ram[0x1d]=0xff;
    assert(theron_v1_stage2_id0b_advance(mpr,ram,sizeof ram,false,
                                         NULL,NULL,&advance));
    assert(advance.cursor==1 && advance.carry && advance.zero &&
           !advance.overflow && ram[0x78a]==0x81);
    ram[0x1c]=0xfe; ram[0x1d]=0xff;
    assert(!theron_v1_stage2_id0b_advance(mpr,ram,sizeof ram,true,
                                          NULL,NULL,&advance));
    ram[0x1ffe]=0x0c;
    assert(!theron_v1_stage2_id0b_advance(mpr,ram,sizeof ram,false,
                                          NULL,NULL,&advance));
    assert(ram[0x1c]==0xfe && ram[0x1d]==0xff);
    /* Source aliases the destination. The read happens before the store. */
    ram[0x1c] = 0x89; ram[0x1d] = 0x27; ram[0x78a] = 0;
    assert(theron_v1_stage2_indexed_store(mpr,ram,sizeof ram,0x0a,1,
                                         NULL,NULL,&r));
    assert(r.source == 0x278a && r.zero && !r.negative && !r.a);
    /* 16-bit indirect indexing wraps across $FFFF. */
    ram[0x1c] = 0xff; ram[0x1d] = 0xff; ram[0] = 0x81;
    mpr[0] = 0xf8;
    assert(theron_v1_stage2_indexed_store(mpr,ram,sizeof ram,0xff,1,
                                         NULL,NULL,&r));
    assert(r.source == 0 && r.destination == 0x287f &&
           r.a == 0x81 && r.negative && ram[0x87f] == 0x81);
    /* Missing mapping must leave the result and destination untouched. */
    ram[0x1c] = 0x5b; ram[0x1d] = 0x42; bank->available = false;
    TheronV1Stage2IndexedStore before = r;
    uint8_t old = ram[0x78a];
    assert(!theron_v1_stage2_indexed_store(mpr,ram,sizeof ram,0x0a,1,
                                          read_bank,bank,&r));
    assert(ram[0x78a] == old && r.source == before.source && r.a == before.a);
    assert(!theron_v1_stage2_indexed_store(mpr,ram,8191,0,0,
                                          read_bank,bank,&r));
}

static void original(const char *path, const char *md5, bool jp)
{
    FILE *f = fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length = ftell(f); assert(length > 0 && !fseek(f,0,SEEK_SET));
    uint8_t *media = malloc((size_t)length); assert(media);
    assert(fread(media,1,(size_t)length,f) == (size_t)length); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(media,(size_t)length,md5));
    Bank bank = {{0},true};
    size_t sector = (jp ? THERON_TRACK02_IPL_JP_INDEX01_RAW_SECTOR :
                         THERON_TRACK02_IPL_US_INDEX01_RAW_SECTOR) +
                    THERON_TRACK02_IPL_STAGE2_RECORD;
    assert(scene_media_copy_user(media,(size_t)length,md5,sector*2048u,
                                 bank.bytes,2048u));
    static const uint8_t reader[] = {0xc8,0xb1,0x1c,0xaa,0xbd,0x80,0x27,
                                     0xc8,0xd1,0x1c,0x60};
    static const uint8_t store[] = {0x20,0xf8,0x41,0xb1,0x1c,0x9d,0x80,
                                    0x27,0x80,0x1a};
    assert(!memcmp(bank.bytes+0x1f8,reader,sizeof reader));
    assert(!memcmp(bank.bytes+0x259,store,sizeof store));
    static const uint8_t advance_tail[] = {
        0x18,0x65,0x1c,0x85,0x1c,0x62,0x65,0x1d,0x85,0x1d,0x80,0xdc
    };
    static const uint8_t step3[] = {0xa9,0x03,0x80,0xe7};
    static const uint8_t tail[] = {0x4c,0xf9,0x40};
    assert(!memcmp(bank.bytes+0xe4,advance_tail,sizeof advance_tail));
    assert(!memcmp(bank.bytes+0xf9,step3,sizeof step3));
    assert(!memcmp(bank.bytes+0x27d,tail,sizeof tail));
    assert(bank.bytes[0x123]==0x59 && bank.bytes[0x124]==0x42);
    exercise(&bank);
    /* Compose the indexed store with the stage-two return for raw media.
     * The pointer and X/Y are controlled test inputs, while the copied byte
     * and the returned sector are authenticated original-media bytes. */
    if (!scene_media_iso(md5)) {
        uint8_t ram[8192]={0},mpr[8]={0};
        TheronV1Stage2IndexedStore store;
        TheronV1Stage2ReturnRegisters regs;
        Theron_V1Stage2RuntimeHandoff handoff;
        mpr[1]=0xf8; mpr[2]=0x80;
        ram[0x1c]=0x5b; ram[0x1d]=0x42;
        ram[0x78b]=0x0f; ram[0x78c]=0;
        bank.available=true;
        assert(theron_v1_stage2_indexed_store(mpr,ram,sizeof ram,0x0a,1,
                                             read_bank,&bank,&store));
        assert(theron_v1_stage2_runtime_handoff_from_original_media(
            media,(size_t)length,md5,&handoff));
        assert(theron_v1_stage2_return_from_media(media,(size_t)length,md5,
            handoff.stage3_cd_read_record,0,ram,sizeof ram,&regs)==
            THERON_STAGE2_RETURN_STAGE3);
        assert(regs.a==store.a && regs.x==0x0f && regs.y==1 && regs.pc==0x3800);
        assert(!ram[0x78a]); /* The return clears the consumed seed. */
    }
    free(media);
}

int main(void)
{
    const char *paths[] = {getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),
        getenv("FIRESTAFF_THERON_TRACK02_US_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *hashes[] = {THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
                            THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    bool ran = false;
    for (unsigned i=0; i<4; ++i) if (paths[i] && *paths[i]) {
        original(paths[i],hashes[i],i<2); ran=true;
    }
    if (!ran) return 77;
    puts("PASS: authenticated stage-two indexed store and live bank projection");
    return 0;
}
