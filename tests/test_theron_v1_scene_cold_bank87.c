#include "theron_v1_scene_cold_mapped_bus.h"
#include "theron_v1_scene_cold_boot_call.h"
#include "theron_v1_scene_cold_boot_init.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_bitmap_initial_banks.h"
#include "theron_v1_track02.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool check_boot_bus(const TheronV1SceneColdBootstrap *bootstrap, bool jp)
{
    uint8_t *main_ram=calloc(1,THERON_COLD_BUS_MAIN_BYTES);
    uint8_t *cd=malloc(THERON_COLD_BUS_CD_BYTES);
    uint8_t *rom=calloc(1,THERON_COLD_BUS_ROM_BYTES);
    uint8_t backup[THERON_COLD_BUS_BACKUP_BYTES]={0};
    uint8_t mpr[8]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0x00};
    TheronV1SceneColdMappedBus bus={0};
    TheronV1SceneColdBusStorage storage={main_ram,THERON_COLD_BUS_MAIN_BYTES,
        cd,THERON_COLD_BUS_CD_BYTES,backup,sizeof backup,rom,THERON_COLD_BUS_ROM_BYTES,
        NULL,NULL,NULL};
    TheronV1SceneColdBootInit init;
    TheronV1SceneCold4179Result finish;
    TheronV1SceneColdClearTransfer transfer;
    TheronV1SceneColdParameters parameters;
    uint8_t code[36], caller[8], routine[12], op, value;
    bool ok=false;
    if (!main_ram || !cd || !rom) goto done;
    memset(cd,0xa5,THERON_COLD_BUS_CD_BYTES);
    memcpy(cd+24u*8192u,bootstrap->bytes,sizeof bootstrap->bytes);
    if (!theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false)) goto done;
    for (unsigned i=0;i<36u;++i)
        if (!theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x40fau+i),&code[i])) goto done;
    if (!theron_v1_scene_cold_boot_init(code,sizeof code,&init)) goto done;
    for (unsigned i=0;i<8u;++i)
        if (!theron_v1_scene_cold_bus_write(&bus,init.stores[i].address,init.stores[i].value)) goto done;
    for (unsigned i=0;i<8u;++i)
        if (!theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x4179u+i),&caller[i])) goto done;
    for (unsigned i=0;i<12u;++i)
        if (!theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x4512u+i),&routine[i])) goto done;
    if (!theron_v1_scene_cold_bus_read(&bus,0x41ab,&op) ||
        !theron_v1_scene_cold_4179_finish(caller,8,routine,12,op,0xde,7,false,&finish) ||
        !finish.store || !theron_v1_scene_cold_bus_write(&bus,finish.store_address,0)) goto done;
    for (unsigned i=0;i<7u;++i)
        if (!theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x4181u+i),&code[i])) goto done;
    if (!theron_v1_scene_cold_clear_transfer(code,7,&transfer)) goto done;
    for (unsigned i=0;i<transfer.length;++i)
        if (!theron_v1_scene_cold_bus_read(&bus,(uint16_t)(transfer.source+i),&value) ||
            !theron_v1_scene_cold_bus_write(&bus,(uint16_t)(transfer.destination+i),value)) goto done;
    for (unsigned i=0;i<=transfer.length;++i)
        if (!theron_v1_scene_cold_bus_read(&bus,(uint16_t)(transfer.source+i),&value) || value) goto done;
    uint8_t params[35];
    for (unsigned i=0;i<35u;++i)
        if (!theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x4188u+i),&params[i])) goto done;
    if (!theron_v1_scene_cold_parameters(params,sizeof params,&parameters)) goto done;
    for (unsigned i=0;i<8u;++i)
        if (!theron_v1_scene_cold_bus_write(&bus,parameters.stores[i].address,parameters.stores[i].value) ||
            !theron_v1_scene_cold_bus_read(&bus,parameters.stores[i].address,&value) ||
            value!=parameters.stores[i].value) goto done;
    if (!theron_v1_scene_cold_bus_read(&bus,0x20fa,&value) || value!=(jp ? 0xc5u : 0x80u)) goto done;
    ok=true;
done:
    free(main_ram); free(cd); free(rom);
    return ok;
}

static int check(const char *path, const char *md5, bool iso, bool jp)
{
    FILE *f=fopen(path,"rb");
    if (!f || fseek(f,0,SEEK_END)) { if (f) fclose(f); return 1; }
    long n=ftell(f);
    if (n<=0 || fseek(f,0,SEEK_SET)) { fclose(f); return 1; }
    uint8_t *track=malloc((size_t)n);
    if (!track || fread(track,1,(size_t)n,f)!=(size_t)n) {
        free(track); fclose(f); return 1;
    }
    fclose(f);
    TheronV1SceneColdBank87 bank={0}, before;
    if (!theron_v1_scene_cold_bank87_read(track,(size_t)n,md5,&bank) ||
        !bank.ready || strcmp(bank.track02_md5,md5)) { free(track); return 1; }
    uint64_t hash=UINT64_C(14695981039346656037);
    for (size_t i=0;i<sizeof bank.bytes;++i) {
        size_t sector=0x9fu+i/2048u, offset=i%2048u;
        size_t raw=iso ? sector*2048u+offset :
            ((jp ? 224u : 225u)+sector)*2352u+16u+offset;
        if (raw>=(size_t)n || bank.bytes[i]!=track[raw]) { free(track); return 1; }
        hash=(hash^bank.bytes[i])*UINT64_C(1099511628211);
    }
    /* FNV-1a of all 8192 observed $87 writes in each cold capture. */
    if (hash!=(jp ? UINT64_C(0x0953e7a05beca320) : UINT64_C(0x2873fd6b0ab7e576))) { free(track); return 1; }
    TheronV1SceneColdBanks84To86 preceding={0}, saved;
    if (!theron_v1_scene_cold_banks84_86_read(track,(size_t)n,md5,&preceding) ||
        !preceding.ready || strcmp(preceding.track02_md5,md5)) { free(track); return 1; }
    for (unsigned b=0;b<3u;++b) {
        uint64_t fingerprint=UINT64_C(14695981039346656037);
        for (size_t i=0;i<8192u;++i) {
            size_t sector=0x93u+4u*b+i/2048u, offset=i%2048u;
            size_t raw=iso ? sector*2048u+offset :
                ((jp ? 224u : 225u)+sector)*2352u+16u+offset;
            if (raw>=(size_t)n || preceding.bytes[b][i]!=track[raw]) { free(track); return 1; }
            fingerprint=(fingerprint^preceding.bytes[b][i])*UINT64_C(1099511628211);
        }
        static const uint64_t expected[2][3]={
            {UINT64_C(0x5a85ab63f9e39c85),UINT64_C(0x74147c0232ea1517),
             UINT64_C(0x377ab630a2138c42)}, /* JP */
            {UINT64_C(0xb437a43fdea9d57b),UINT64_C(0x8ec60828308c1028),
             UINT64_C(0xee6f16c56c8ce220)} /* US */
        };
        if (fingerprint!=expected[jp ? 0 : 1][b]) { free(track); return 1; }
    }
    saved=preceding;
    TheronV1SceneColdBanks80To83 earlier={0}, earlier_saved;
    if (!theron_v1_scene_cold_banks80_83_read(track,(size_t)n,md5,&earlier) ||
        !earlier.ready || strcmp(earlier.track02_md5,md5)) { free(track); return 1; }
    for (unsigned b=0;b<4u;++b) {
        uint64_t fingerprint=UINT64_C(14695981039346656037);
        for (size_t i=0;i<8192u;++i) {
            size_t sector=0x83u+4u*b+i/2048u, offset=i%2048u;
            size_t raw=iso ? sector*2048u+offset :
                ((jp ? 224u : 225u)+sector)*2352u+16u+offset;
            if (raw>=(size_t)n || earlier.bytes[b][i]!=track[raw]) { free(track); return 1; }
            fingerprint=(fingerprint^earlier.bytes[b][i])*UINT64_C(1099511628211);
        }
        static const uint64_t expected[2][4]={
            {UINT64_C(0xdbbd0a236321d39f),UINT64_C(0xaf5c9e2b3290259b),
             UINT64_C(0x47096d7faf82ca74),UINT64_C(0xe36a38bf2707bec5)}, /* JP */
            {UINT64_C(0x134e3013d73cb080),UINT64_C(0x5f76c29af837196e),
             UINT64_C(0x9c3f788deb2d2f6f),UINT64_C(0x49d9f40b8a739f64)} /* US */
        };
        if (fingerprint!=expected[jp ? 0 : 1][b]) { free(track); return 1; }
    }
    earlier_saved=earlier;
    TheronV1SceneColdBanks7CTo7F code_banks={0}, code_saved;
    if (!theron_v1_scene_cold_banks7c_7f_read(track,(size_t)n,md5,&code_banks) ||
        !code_banks.ready || strcmp(code_banks.track02_md5,md5)) { free(track); return 1; }
    for (unsigned b=0;b<4u;++b) {
        uint64_t fingerprint=UINT64_C(14695981039346656037);
        for (size_t i=0;i<8192u;++i) {
            size_t sector=0x73u+4u*b+i/2048u, offset=i%2048u;
            size_t raw=iso ? sector*2048u+offset :
                ((jp ? 224u : 225u)+sector)*2352u+16u+offset;
            if (raw>=(size_t)n || code_banks.bytes[b][i]!=track[raw]) { free(track); return 1; }
            fingerprint=(fingerprint^code_banks.bytes[b][i])*UINT64_C(1099511628211);
        }
        static const uint64_t expected[2][4]={
            {UINT64_C(0x2fdef5da4d4dc5fb),UINT64_C(0x9040fbafd0f4655f),
             UINT64_C(0xdabf91b21c0fbfd9),UINT64_C(0xece3250627dfaacf)}, /* JP */
            {UINT64_C(0xba1f3564c09221a8),UINT64_C(0x9ce293769f6836ac),
             UINT64_C(0xc1e2304d4e764c7c),UINT64_C(0xe3a8e351ceb77859)} /* US */
        };
        if (fingerprint!=expected[jp ? 0 : 1][b]) { free(track); return 1; }
    }
    code_saved=code_banks;
    TheronV1SceneColdBanks78To7B overlap={0}, overlap_saved;
    if (!theron_v1_scene_cold_banks78_7b_read(track,(size_t)n,md5,&overlap) ||
        !overlap.ready || strcmp(overlap.track02_md5,md5)) { free(track); return 1; }
    for (unsigned b=0;b<4u;++b) {
        uint64_t fingerprint=UINT64_C(14695981039346656037);
        for (size_t i=0;i<8192u;++i) {
            size_t sector=0x63u+4u*b+i/2048u, offset=i%2048u;
            size_t raw=iso ? sector*2048u+offset :
                ((jp ? 224u : 225u)+sector)*2352u+16u+offset;
            if (raw>=(size_t)n || overlap.bytes[b][i]!=track[raw]) { free(track); return 1; }
            fingerprint=(fingerprint^overlap.bytes[b][i])*UINT64_C(1099511628211);
        }
        static const uint64_t expected[2][4]={
            {UINT64_C(0xc90a0321ac047f28),UINT64_C(0xde3208e7c1d6b8bf),
             UINT64_C(0xabf04eb20ec957a4),UINT64_C(0x0e99e93289ad73cd)}, /* JP */
            {UINT64_C(0x708c1e3dc006d159),UINT64_C(0x869e96e5cc2cdaca),
             UINT64_C(0xcb4757caf5cdbf54),UINT64_C(0x68d17422ba477d70)} /* US */
        };
        if (fingerprint!=expected[jp ? 0 : 1][b]) { free(track); return 1; }
    }
    if (jp) {
        TheronV1BitmapInitialBanks *bitmap=malloc(sizeof *bitmap);
        if (!bitmap || !theron_v1_bitmap_initial_banks_read(track,(size_t)n,md5,bitmap)) {
            free(bitmap); free(track); return 1;
        }
        const uint8_t *bank78=theron_v1_bitmap_initial_bank(bitmap,0x78u);
        bool equal=bank78 && !memcmp(bank78,overlap.bytes[0],8192u);
        free(bitmap);
        if (!equal) { free(track); return 1; }
    }
    overlap_saved=overlap;
    TheronV1SceneColdBanks74To77 overlap_early={0}, early_saved;
    if (!theron_v1_scene_cold_banks74_77_read(track,(size_t)n,md5,&overlap_early) ||
        !overlap_early.ready || strcmp(overlap_early.track02_md5,md5)) { free(track); return 1; }
    for (unsigned b=0;b<4u;++b) {
        uint64_t fingerprint=UINT64_C(14695981039346656037);
        for (size_t i=0;i<8192u;++i) {
            size_t sector=0x53u+4u*b+i/2048u, offset=i%2048u;
            size_t raw=iso ? sector*2048u+offset :
                ((jp ? 224u : 225u)+sector)*2352u+16u+offset;
            if (raw>=(size_t)n || overlap_early.bytes[b][i]!=track[raw]) { free(track); return 1; }
            fingerprint=(fingerprint^overlap_early.bytes[b][i])*UINT64_C(1099511628211);
        }
        static const uint64_t expected[2][4]={
            {UINT64_C(0xf41de2465991c61b),UINT64_C(0xef90919bccfbd473),
             UINT64_C(0x635494aed75d9f29),UINT64_C(0xe744299f0548d7b7)}, /* JP */
            {UINT64_C(0x19bac014bcbba110),UINT64_C(0x9bae4fd2df0ba2d9),
             UINT64_C(0x6f4590ccd9d43a8f),UINT64_C(0xc13d8e248c31f81e)} /* US */
        };
        if (fingerprint!=expected[jp ? 0 : 1][b]) { free(track); return 1; }
    }
    if (jp) {
        TheronV1BitmapInitialBanks *bitmap=malloc(sizeof *bitmap);
        if (!bitmap || !theron_v1_bitmap_initial_banks_read(track,(size_t)n,md5,bitmap)) {
            free(bitmap); free(track); return 1;
        }
        bool equal=true;
        for (unsigned b=0;b<4u;++b) {
            const uint8_t *bank_bytes=theron_v1_bitmap_initial_bank(bitmap,(uint8_t)(0x74u+b));
            if (!bank_bytes || memcmp(bank_bytes,overlap_early.bytes[b],8192u)) equal=false;
        }
        free(bitmap);
        if (!equal) { free(track); return 1; }
    }
    early_saved=overlap_early;
    TheronV1SceneColdBanks70To73 overlap_first={0}, first_saved;
    if (!theron_v1_scene_cold_banks70_73_read(track,(size_t)n,md5,&overlap_first) ||
        !overlap_first.ready || strcmp(overlap_first.track02_md5,md5)) { free(track); return 1; }
    for (unsigned b=0;b<4u;++b) {
        uint64_t fingerprint=UINT64_C(14695981039346656037);
        for (size_t i=0;i<8192u;++i) {
            size_t sector=0x43u+4u*b+i/2048u, offset=i%2048u;
            size_t raw=iso ? sector*2048u+offset :
                ((jp ? 224u : 225u)+sector)*2352u+16u+offset;
            if (raw>=(size_t)n || overlap_first.bytes[b][i]!=track[raw]) { free(track); return 1; }
            fingerprint=(fingerprint^overlap_first.bytes[b][i])*UINT64_C(1099511628211);
        }
        static const uint64_t expected[2][4]={
            {UINT64_C(0x04efe478208604eb),UINT64_C(0xa721e04136ab43a6),
             UINT64_C(0xf077fe4e95e9d00f),UINT64_C(0xf2a4e98a617bbbbb)}, /* JP */
            {UINT64_C(0x843f6729630d7dd4),UINT64_C(0x5b3ec0fd077b739a),
             UINT64_C(0x2d34228eda30e8b0),UINT64_C(0x22477e7b56bd7cd9)} /* US */
        };
        if (fingerprint!=expected[jp ? 0 : 1][b]) { free(track); return 1; }
    }
    if (jp) {
        TheronV1BitmapInitialBanks *bitmap=malloc(sizeof *bitmap);
        if (!bitmap || !theron_v1_bitmap_initial_banks_read(track,(size_t)n,md5,bitmap)) {
            free(bitmap); free(track); return 1;
        }
        bool equal=true;
        for (unsigned b=0;b<4u;++b) {
            const uint8_t *bank_bytes=theron_v1_bitmap_initial_bank(bitmap,(uint8_t)(0x70u+b));
            if (b>=2u && (!bank_bytes || memcmp(bank_bytes,overlap_first.bytes[b],8192u))) equal=false;
        }
        free(bitmap);
        if (!equal) { free(track); return 1; }
    }
    first_saved=overlap_first;
    TheronV1SceneColdBanks6CTo6F overlap_prev={0}, prev_saved;
    if (!theron_v1_scene_cold_banks6c_6f_read(track,(size_t)n,md5,&overlap_prev) ||
        !overlap_prev.ready || strcmp(overlap_prev.track02_md5,md5)) { free(track); return 1; }
    for (unsigned b=0;b<4u;++b) {
        uint64_t fingerprint=UINT64_C(14695981039346656037);
        for (size_t i=0;i<8192u;++i) {
            size_t sector=0x33u+4u*b+i/2048u, offset=i%2048u;
            size_t raw=iso ? sector*2048u+offset :
                ((jp ? 224u : 225u)+sector)*2352u+16u+offset;
            if (raw>=(size_t)n || overlap_prev.bytes[b][i]!=track[raw]) { free(track); return 1; }
            fingerprint=(fingerprint^overlap_prev.bytes[b][i])*UINT64_C(1099511628211);
        }
        static const uint64_t expected[2][4]={
            {UINT64_C(0x3819d31758c360de),UINT64_C(0x56d10346f9e79c21),
             UINT64_C(0xbe54e38be68113a6),UINT64_C(0x24a306b36878294c)}, /* JP */
            {UINT64_C(0x1b49724610e6e522),UINT64_C(0xe19c99d04a2e6319),
             UINT64_C(0x2485b76d1834f6e7),UINT64_C(0x4f337571d29fdff2)} /* US */
        };
        if (fingerprint!=expected[jp ? 0 : 1][b]) { free(track); return 1; }
    }
    prev_saved=overlap_prev;
    TheronV1SceneColdBanks68To6B overlap_older={0}, older_saved;
    if (!theron_v1_scene_cold_banks68_6b_read(track,(size_t)n,md5,&overlap_older) ||
        !overlap_older.ready || strcmp(overlap_older.track02_md5,md5)) { free(track); return 1; }
    for (unsigned b=0;b<4u;++b) {
        uint64_t fingerprint=UINT64_C(14695981039346656037);
        for (size_t i=0;i<8192u;++i) {
            size_t sector=0x23u+4u*b+i/2048u, offset=i%2048u;
            size_t raw=iso ? sector*2048u+offset :
                ((jp ? 224u : 225u)+sector)*2352u+16u+offset;
            if (raw>=(size_t)n || overlap_older.bytes[b][i]!=track[raw]) { free(track); return 1; }
            fingerprint=(fingerprint^overlap_older.bytes[b][i])*UINT64_C(1099511628211);
        }
        static const uint64_t expected[2][4]={
            {UINT64_C(0xe819d707c6fce554),UINT64_C(0x6f2ce47e29cc5e98),
             UINT64_C(0x2c9bd1401dbd2826),UINT64_C(0x745af35da345d361)}, /* JP */
            {UINT64_C(0x032f2016b0665261),UINT64_C(0x64c7055a6dae2b2e),
             UINT64_C(0x56885d8954609f1e),UINT64_C(0x7e1da227e6d9e004)} /* US */
        };
        if (fingerprint!=expected[jp ? 0 : 1][b]) { free(track); return 1; }
    }
    older_saved=overlap_older;
    TheronV1SceneColdBootstrap bootstrap={0}, bootstrap_saved;
    if (!theron_v1_scene_cold_bootstrap_read(track,(size_t)n,md5,&bootstrap) ||
        !bootstrap.ready || strcmp(bootstrap.track02_md5,md5)) { free(track); return 1; }
    uint64_t boot_hash=UINT64_C(14695981039346656037);
    for (size_t i=0;i<sizeof bootstrap.bytes;++i) {
        size_t sector=0x3a3u+i/2048u, offset=i%2048u;
        size_t raw=iso ? sector*2048u+offset :
            ((jp ? 224u : 225u)+sector)*2352u+16u+offset;
        if (raw>=(size_t)n || bootstrap.bytes[i]!=track[raw]) { free(track); return 1; }
        boot_hash=(boot_hash^bootstrap.bytes[i])*UINT64_C(1099511628211);
    }
    if (boot_hash!=(jp ? UINT64_C(0x5bb6e03bffeb3f08) :
                         UINT64_C(0x01658261d55661b4))) { free(track); return 1; }
    if (!check_boot_bus(&bootstrap,jp)) { free(track); return 1; }
    bootstrap_saved=bootstrap;
    TheronV1SceneColdBootInit plan={0}, plan_saved;
    const uint8_t *code=bootstrap.bytes+0xfau;
    static const uint16_t pcs[8]={0x40fa,0x40fd,0x4102,0x4107,0x410c,0x4111,0x4116,0x411b};
    const uint16_t addresses[8]={jp ? 0x4ec0 : 0x517b,0x475b,0x476c,0x476d,
        0x476a,0x476b,0x4757,jp ? 0x4ebe : 0x5179};
    const uint8_t values[8]={0,0,0,0x30,jp ? 0xca : 0x85,jp ? 0x50 : 0x53,
        jp ? 0xf0 : 0,1};
    if (!theron_v1_scene_cold_boot_init(code,THERON_SCENE_COLD_BOOT_INIT_CODE_BYTES,&plan) ||
        plan.next_pc!=0x411e || plan.accumulator!=1) { free(track); return 1; }
    for (size_t i=0;i<8u;++i)
        if (plan.stores[i].pc!=pcs[i] || plan.stores[i].address!=addresses[i] ||
            plan.stores[i].value!=values[i]) { free(track); return 1; }
    const uint8_t *call_code=bootstrap.bytes+0x2d1u;
    TheronV1SceneColdCallEntry entry={0}, entry_saved;
    TheronV1SceneColdCallReturn ret={0}, ret_saved;
    if (!theron_v1_scene_cold_call_entry(call_code,THERON_SCENE_COLD_BOOT_CALL_CODE_BYTES,&entry) ||
        entry.call_pc!=0x42e0 || entry.target!=0xe057 || entry.resume_pc!=0x42e3 ||
        entry.accumulator!=0xff) { free(track); return 1; }
    const uint16_t call_addresses[4]={jp ? 0x4ebd : 0x5178,0x20fa,0x20fb,0x20f8};
    const uint8_t call_values[4]={0,jp ? 0x5e : 0x19,jp ? 0x50 : 0x53,0xff};
    const uint16_t call_pcs[4]={0x42d1,0x42d6,0x42da,0x42de};
    for (size_t i=0;i<4u;++i)
        if (entry.stores[i].pc!=call_pcs[i] || entry.stores[i].address!=call_addresses[i] ||
            entry.stores[i].value!=call_values[i]) { free(track); return 1; }
    /* First authentic cold call returned A=$01 and $20F8=$00 in both regions. */
    if (!theron_v1_scene_cold_call_return(call_code,THERON_SCENE_COLD_BOOT_CALL_CODE_BYTES,1,0,&ret) ||
        !ret.store || ret.write.pc!=0x42e9 || ret.write.address!=call_addresses[0] ||
        ret.write.value!=0 || ret.next_pc!=0x42ed || ret.accumulator || ret.nz_value || ret.carry) {
        free(track); return 1;
    }
    for (unsigned a=0;a<256u;++a) for (unsigned f=0;f<256u;f+=17u) {
        if (!theron_v1_scene_cold_call_return(call_code,THERON_SCENE_COLD_BOOT_CALL_CODE_BYTES,
                                               (uint8_t)a,(uint8_t)f,&ret) ||
            ret.store!=(a!=255u) || ret.carry!=(a==255u) ||
            ret.next_pc!=(a==255u ? 0x42ee : 0x42ed) ||
            ret.accumulator!=(a==255u ? 255u : f) ||
            ret.nz_value!=(a==255u ? 0u : f)) { free(track); return 1; }
    }
    TheronV1SceneColdBootRoute route={0}, route_saved;
    uint8_t *branch=bootstrap.bytes+0x121u, *common=bootstrap.bytes+0x13fu;
    for (unsigned c=0;c<2u;++c) for (unsigned z=0;z<2u;++z) {
        if (!theron_v1_scene_cold_boot_route(branch,4,common,4,c!=0,z!=0,&route) ||
            route.branch!=(c ? THERON_COLD_BOOT_BRANCH_CARRY :
                z ? THERON_COLD_BOOT_BRANCH_ZERO : THERON_COLD_BOOT_FALLTHROUGH) ||
            route.next_pc!=((c || z) ? 0x413f : 0x4125) ||
            route.call!=(c || z) || route.call_target!=((c || z) ? 0x4179 : 0) ||
            route.call_resume_pc!=((c || z) ? 0x4142 : 0)) { free(track); return 1; }
    }
    TheronV1SceneCold4179Result finish={0}, finish_saved;
    uint8_t *caller4179=bootstrap.bytes+0x179u, *routine4512=bootstrap.bytes+0x512u;
    if (!theron_v1_scene_cold_4179_finish(caller4179,8,routine4512,12,bootstrap.bytes[0x1abu],
                                          0xde,7,false,&finish) ||
        !finish.store || finish.store_address!=(jp ? 0x4ec5 : 0x5180) ||
        finish.next_pc!=0x4181 || finish.accumulator!=6 || finish.nz_value!=6 ||
        !finish.carry || finish.overflow) { free(track); return 1; }
    for (unsigned fc=0;fc<256u;++fc) for (unsigned fd=0;fd<256u;++fd) {
        int signed_result=(int)(int8_t)fd-1-(fc<0x9bu);
        int diff=(int)fd-1-(fc<0x9bu);
        uint8_t value=(uint8_t)diff;
        if (!theron_v1_scene_cold_4179_finish(caller4179,8,routine4512,12,0x60,
                                              (uint8_t)fc,(uint8_t)fd,false,&finish) ||
            finish.accumulator!=value || finish.nz_value!=value || finish.carry!=(diff>=0) ||
            finish.overflow!=(signed_result < -128 || signed_result > 127) ||
            finish.store!=((value&0x80u)==0) ||
            finish.next_pc!=((value&0x80u) ? 0x41ab : 0x4181) ||
            finish.store_address!=((value&0x80u) ? 0 : (jp ? 0x4ec5 : 0x5180))) {
            free(track); return 1;
        }
    }
    TheronV1SceneColdClearTransfer transfer={0}, transfer_saved;
    uint8_t *tii=bootstrap.bytes+0x181u, *params=bootstrap.bytes+0x188u;
    uint16_t base=jp ? 0x4ec5u : 0x5180u;
    if (!theron_v1_scene_cold_clear_transfer(tii,7,&transfer) ||
        transfer.source!=base || transfer.destination!=base+1u ||
        transfer.length!=408u || transfer.next_pc!=0x4188u ||
        transfer.destination+transfer.length!=(jp ? 0x505eu : 0x5319u)) { free(track); return 1; }
    transfer_saved=transfer;
    /* Exercise forward overlap with a live seed, including a nonzero seed. */
    for (unsigned seed=0;seed<256u;++seed) {
        uint8_t memory[409]={0};
        memory[0]=(uint8_t)seed;
        for (size_t i=0;i<transfer.length;++i)
            memory[transfer.destination-base+i]=memory[transfer.source-base+i];
        for (size_t i=0;i<sizeof memory;++i)
            if (memory[i]!=seed) { free(track); return 1; }
    }
    TheronV1SceneColdParameters parameters={0}, parameters_saved;
    const uint8_t expected_values[8]={0xac,0x41,jp ? 0xc5 : 0x80,
        jp ? 0x4e : 0x51,0x99,1,0,0};
    if (!theron_v1_scene_cold_parameters(params,35,&parameters) ||
        parameters.call_pc!=0x41a8 || parameters.target!=0xe051 ||
        parameters.resume_pc!=0x41ab || parameters.accumulator!=0) { free(track); return 1; }
    for (size_t i=0;i<8u;++i)
        if (parameters.stores[i].pc!=0x418au+4u*i ||
            parameters.stores[i].address!=0x20f8u+i ||
            parameters.stores[i].value!=expected_values[i]) { free(track); return 1; }
    parameters_saved=parameters;
    for (size_t i=0;i<7u+35u;++i) {
        uint8_t *byte=i<7u ? tii+i : params+i-7u;
        *byte^=1u;
        bool a=theron_v1_scene_cold_clear_transfer(tii,7,&transfer);
        bool b=theron_v1_scene_cold_parameters(params,35,&parameters);
        *byte^=1u;
        if ((i<7u ? a : !a) || (i<7u ? !b : b) ||
            memcmp(&transfer,&transfer_saved,sizeof transfer) ||
            memcmp(&parameters,&parameters_saved,sizeof parameters)) { free(track); return 1; }
    }
    finish_saved=finish;
    if (theron_v1_scene_cold_4179_finish(caller4179,8,routine4512,12,0x60,0,0,true,&finish) ||
        memcmp(&finish,&finish_saved,sizeof finish)) { free(track); return 1; }
    for (size_t i=0;i<20u;++i) {
        uint8_t *byte=i<8u ? caller4179+i : routine4512+i-8u;
        *byte^=1u;
        bool accepted=theron_v1_scene_cold_4179_finish(caller4179,8,routine4512,12,0x60,
                                                       0xde,7,false,&finish);
        *byte^=1u;
        if (accepted || memcmp(&finish,&finish_saved,sizeof finish)) { free(track); return 1; }
    }
    route_saved=route;
    for (size_t i=0;i<8u;++i) {
        uint8_t *byte=i<4u ? branch+i : common+i-4u;
        *byte^=1u;
        bool accepted=theron_v1_scene_cold_boot_route(branch,4,common,4,0,1,&route);
        *byte^=1u;
        if (accepted || memcmp(&route,&route_saved,sizeof route)) { free(track); return 1; }
    }
    entry_saved=entry;
    ret_saved=ret;
    for (size_t i=0;i<THERON_SCENE_COLD_BOOT_CALL_CODE_BYTES;++i) {
        bootstrap.bytes[0x2d1u+i]^=1u;
        bool a=theron_v1_scene_cold_call_entry(call_code,THERON_SCENE_COLD_BOOT_CALL_CODE_BYTES,&entry);
        bool b=theron_v1_scene_cold_call_return(call_code,THERON_SCENE_COLD_BOOT_CALL_CODE_BYTES,1,0,&ret);
        bootstrap.bytes[0x2d1u+i]^=1u;
        if (a || b || memcmp(&entry,&entry_saved,sizeof entry) || memcmp(&ret,&ret_saved,sizeof ret)) {
            free(track); return 1;
        }
    }
    plan_saved=plan;
    for (size_t i=0;i<THERON_SCENE_COLD_BOOT_INIT_CODE_BYTES;++i) {
        bootstrap.bytes[0xfau+i]^=1u;
        bool accepted=theron_v1_scene_cold_boot_init(code,THERON_SCENE_COLD_BOOT_INIT_CODE_BYTES,&plan);
        bootstrap.bytes[0xfau+i]^=1u;
        if (accepted || memcmp(&plan,&plan_saved,sizeof plan)) { free(track); return 1; }
    }
    if (theron_v1_scene_cold_boot_init(code,35u,&plan) ||
        memcmp(&plan,&plan_saved,sizeof plan)) { free(track); return 1; }

    before=bank;
    track[0]^=1;
    if (theron_v1_scene_cold_bootstrap_read(track,(size_t)n,md5,&bootstrap) ||
        memcmp(&bootstrap,&bootstrap_saved,sizeof bootstrap)) { free(track); return 1; }
    if (theron_v1_scene_cold_banks68_6b_read(track,(size_t)n,md5,&overlap_older) ||
        memcmp(&overlap_older,&older_saved,sizeof overlap_older)) { free(track); return 1; }

    if (theron_v1_scene_cold_banks6c_6f_read(track,(size_t)n,md5,&overlap_prev) ||
        memcmp(&overlap_prev,&prev_saved,sizeof overlap_prev)) { free(track); return 1; }

    if (theron_v1_scene_cold_banks70_73_read(track,(size_t)n,md5,&overlap_first) ||
        memcmp(&overlap_first,&first_saved,sizeof overlap_first)) { free(track); return 1; }

    if (theron_v1_scene_cold_bank87_read(track,(size_t)n,md5,&bank) ||
        memcmp(&bank,&before,sizeof bank) ||
        theron_v1_scene_cold_banks84_86_read(track,(size_t)n,md5,&preceding) ||
        memcmp(&preceding,&saved,sizeof saved) ||
        theron_v1_scene_cold_banks80_83_read(track,(size_t)n,md5,&earlier) ||
        memcmp(&earlier,&earlier_saved,sizeof earlier) ||
        theron_v1_scene_cold_banks7c_7f_read(track,(size_t)n,md5,&code_banks) ||
        memcmp(&code_banks,&code_saved,sizeof code_banks) ||
        theron_v1_scene_cold_banks78_7b_read(track,(size_t)n,md5,&overlap) ||
        memcmp(&overlap,&overlap_saved,sizeof overlap) ||
        theron_v1_scene_cold_banks74_77_read(track,(size_t)n,md5,&overlap_early) ||
        memcmp(&overlap_early,&early_saved,sizeof overlap_early)) { free(track); return 1; }
    free(track);
    return 0;
}

int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned tested=0;
    for (unsigned i=0;i<4u;++i) if (paths[i]) {
        if (check(paths[i],ids[i],(i&1u)!=0u,i<2u)) return 1;
        ++tested;
    }
    if (!tested) return 77;
    puts("PASS: cold regional bank $87 CD transfer projection");
    return 0;
}
