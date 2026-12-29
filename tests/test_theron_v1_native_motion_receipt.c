/* Test-only adapter for an observed TII. No game data is embedded here. */
#include "theron_v1_native_game_command.h"
#include "theron_v1_host_pad_adapter.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned hex(const char *s, unsigned limit)
{
    char *end;
    unsigned long v=strtoul(s,&end,16);
    if (!*s || *end || v>limit) exit(2);
    return (unsigned)v;
}

static int snapshot_transfer(const char *path, const char *code_hex, const char *track_path)
{
    uint8_t main_ram[THERON_COLD_BUS_MAIN_BYTES]={0};
    uint8_t cd_ram[THERON_COLD_BUS_CD_BYTES]={0};
    uint8_t backup[THERON_COLD_BUS_BACKUP_BYTES]={0};
    uint8_t record[8207], code[7];
    FILE *f=fopen(path,"rb");
    if (!f) return 2;
    bool complete=fread(record,1,sizeof record,f)==sizeof record &&
        fgetc(f)==EOF && !ferror(f);
    fclose(f);
    if (!complete || (!track_path && strlen(code_hex)!=14) || record[0]!=0xfc ||
        record[1]!=0xc1 || record[8]!=0xf8 || record[13]!=0x6e) return 2;
    if (track_path) {
        /* Python authenticates the complete JP ISO before invoking this
         * adapter. Only bank $6E is supplied, as this continuation accesses
         * that bank and captured main RAM exclusively. */
        const long bank_offset=0x81800L+(0x6eL-0x68L)*8192L-224L*2048L;
        FILE *track=fopen(track_path,"rb");
        if (!track) return 2;
        bool bank_ok=!fseek(track,bank_offset,SEEK_SET) &&
            fread(cd_ram+(0x6e - 0x68)*8192,1,8192,track)==8192;
        fclose(track);
        if (!bank_ok) return 2;
    } else {
        for (unsigned i=0;i<7;i++) {
            char byte[3]={code_hex[2*i],code_hex[2*i+1],0};
            code[i]=(uint8_t)hex(byte,255);
        }
        memcpy(cd_ram+(0x6e - 0x68)*8192+0x1fc,code,sizeof code);
    }
    memcpy(main_ram,record+15,8192);
    TheronV1PadReads reads=theron_v1_host_pad_reads(0x42);
    TheronV1SceneJoypadIrq pad={0};
    if (reads.first!=0x0b || reads.second!=0x0d ||
        theron_v1_host_pad_latch(&pad,0x42)==THERON_PAD_INVALID ||
        pad.input_28b8!=0x42) return 1;
    TheronV1SceneColdBusStorage storage={main_ram,sizeof main_ram,cd_ram,sizeof cd_ram,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    TheronV1SceneColdMappedBus bus;
    TheronV1ColdCpu cpu={.pc=0xc1fc,.a=record[2],.x=record[3],.y=record[4],
                         .p=record[5],.sp=record[6]}, before=cpu;
    unsigned cycles=0;
    if (!theron_v1_scene_cold_bus_bind(&bus,&storage,record+7,false)) return 1;
    if (track_path) {
        /* Isolated branch tests use the captured RAM. The two initial
         * Z values are instruction controls, not captured gameplay states. */
        TheronV1ColdCpu gate=before;
        gate.pc=0xc1f4u; gate.p|=2u;
        unsigned n=0;
        if (record[15+0xbb]!=0xffu) return 1;
        if (!theron_v1_scene_cold_bus_set_mpr(&bus,6,0x69u) ||
            theron_v1_native_game_command_owns(&bus,0xc1f4u) ||
            !theron_v1_scene_cold_bus_set_mpr(&bus,6,0x6eu)) return 1;
        const uint16_t pcs[]={0xc1f6u,0xc1f8u,0xc1fau,0xc1fcu};
        const unsigned clocks[]={2u,4u,2u,2u};
        for (unsigned i=0;i<4;i++)
            if (!theron_v1_native_game_command_owns(&bus,gate.pc) ||
                !theron_v1_native_game_command_step(&bus,&gate,true,&n) ||
                gate.pc!=pcs[i] || n!=clocks[i] ||
                memcmp(main_ram,record+15,sizeof main_ram)) return 1;
        gate=before; gate.pc=0xc1f4u; gate.p&=(uint8_t)~2u;
        if (!theron_v1_native_game_command_step(&bus,&gate,true,&n) ||
            gate.pc!=0xc1fau || n!=4u ||
            !theron_v1_native_game_command_step(&bus,&gate,true,&n) ||
            gate.pc!=0xc218u || n!=4u) return 1;
        gate=before; gate.pc=0xc1f4u;
        cd_ram[(0x6e - 0x68)*8192+0x1f5]^=1u;
        bool accepted=theron_v1_native_game_command_step(&bus,&gate,true,&n);
        cd_ram[(0x6e - 0x68)*8192+0x1f5]^=1u;
        if (accepted || gate.pc!=0xc1f4u) return 1;
    }
    /* TII also writes its temporary Y/A/X saves to the live hardware
     * stack. Compare every captured main-RAM byte, including those writes,
     * so unrelated memory corruption cannot pass a position-only check. */
    uint8_t expected_ram[THERON_COLD_BUS_MAIN_BYTES];
    memcpy(expected_ram,record+15,sizeof expected_ram);
    expected_ram[0x100u+before.sp]=before.y;
    expected_ram[0x100u+(uint8_t)(before.sp-1u)]=before.a;
    expected_ram[0x100u+(uint8_t)(before.sp-2u)]=before.x;
    expected_ram[0x40]=record[15+0xb4];
    expected_ram[0x41]=record[15+0xb5];
    if (!theron_v1_native_game_command_step(&bus,&cpu,true,&cycles) ||
        memcmp(main_ram,expected_ram,sizeof expected_ram) ||
        cpu.pc!=0xc203 || cpu.sp!=before.sp || cpu.a!=before.a ||
        cpu.x!=before.x || cpu.y!=before.y || cpu.p!=before.p || cycles!=29 ||
        main_ram[0x40]!=main_ram[0xb4] || main_ram[0x41]!=main_ram[0xb5] ||
        memcmp(main_ram+0x40,record+15+0xb4,2)) return 1;
    if (track_path) {
        /* The first three instructions after the observed TII are
         * LDA #$02, STA $B3, LDA $DB. No map or input decisions are
         * inferred from this bounded continuation. */
        if (!theron_v1_native_game_command_step(&bus,&cpu,true,&cycles) ||
            cpu.pc!=0xc205 || cpu.a!=2 || cycles!=2 ||
            !theron_v1_native_game_command_step(&bus,&cpu,true,&cycles) ||
            cpu.pc!=0xc207 || main_ram[0xb3]!=2 || cycles!=4 ||
            !theron_v1_native_game_command_step(&bus,&cpu,true,&cycles) ||
            cpu.pc!=0xc209 || cpu.a!=record[15+0xdb] || cycles!=4)
            return 1;
        /* Resume the source-qualified caller until its next JSR. Stop
         * before the target, whose live bank contents are not in the
         * pre-TII capture. The owner checks each instruction's source. */
        for (unsigned step=0;cpu.pc!=0xc22eu &&
             cpu.pc!=0xc23fu;step++) {
            if (step>=32 || cpu.pc<0xc209u || cpu.pc>0xc23fu ||
                !theron_v1_native_game_command_step(&bus,&cpu,true,&cycles) ||
                !cycles || cycles>7) return 1;
        }
        if (cpu.pc!=0xc22eu && cpu.pc!=0xc23fu) return 1;
        if (memcmp(main_ram+0x40,record+15+0xb4,2)) return 1;
    }
    return 0;
}

int main(int argc,char **argv)
{
    if (argc==4 && !strcmp(argv[1],"--snapshot"))
        return snapshot_transfer(argv[2],argv[3],NULL);
    if (argc==4 && !strcmp(argv[1],"--snapshot-track"))
        return snapshot_transfer(argv[2],NULL,argv[3]);
    uint8_t main_ram[THERON_COLD_BUS_MAIN_BYTES]={0};
    uint8_t cd_ram[THERON_COLD_BUS_CD_BYTES]={0};
    uint8_t backup[THERON_COLD_BUS_BACKUP_BYTES]={0};
    uint8_t mpr[8], code[7];
    TheronV1SceneColdBusStorage storage={main_ram,sizeof main_ram,cd_ram,sizeof cd_ram,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    TheronV1SceneColdMappedBus bus;
    TheronV1ColdCpu cpu={0}, before;
    unsigned cycles=0;
    /* code, MPRs, SP, old X/Y, staged X/Y, observed new X/Y */
    if ((argc!=12 && argc!=10) || (argc==10 && strcmp(argv[9],"--tii-only")) ||
        strlen(argv[1])!=14 || strlen(argv[2])!=16 ||
        strlen(argv[4])!=4 || strlen(argv[5])!=4 || strlen(argv[6])!=4) return 2;
    /* argv[7] is the observed direction; argv[8] selects the region. */
    (void)hex(argv[7],255);
    bool jp=!strcmp(argv[8],"jp");
    if (!jp && strcmp(argv[8],"us")) return 2;
    for (unsigned i=0;i<7;i++) {
        char b[3]={argv[1][2*i],argv[1][2*i+1],0}; code[i]=(uint8_t)hex(b,255);
    }
    for (unsigned i=0;i<8;i++) {
        char b[3]={argv[2][2*i],argv[2][2*i+1],0}; mpr[i]=(uint8_t)hex(b,255);
    }
    if (mpr[1]!=0xf8 || mpr[6]!=0x6e) return 2;
    /* Compare the captured physical port reads with the native input adapter.
     * PCE selection 1 supplies directions, selection 0 supplies buttons. */
    if (argc==12) {
        unsigned host=hex(argv[9],255), buttons=hex(argv[10],15), dirs=hex(argv[11],15);
        TheronV1PadReads reads=theron_v1_host_pad_reads((uint8_t)host);
        TheronV1SceneJoypadIrq pad={0};
        if (reads.first!=dirs || reads.second!=buttons ||
            theron_v1_host_pad_latch(&pad,(uint8_t)host)==THERON_PAD_INVALID ||
            pad.input_28b8!=host) return 1;
    }
    /* The --tii-only receipt lacks pad reads and makes no input causality claim. */
    memcpy(cd_ram+(0x6e - 0x68)*8192+0x1fc,code,sizeof code);
    for (unsigned i=0;i<2;i++) {
        char a[3]={argv[4][2*i],argv[4][2*i+1],0};
        char b[3]={argv[5][2*i],argv[5][2*i+1],0};
        main_ram[0x40+i]=(uint8_t)hex(a,255);
        main_ram[0xb4+i]=(uint8_t)hex(b,255);
    }
    if (!theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false)) return 1;
    cpu.pc=0xc1fc; cpu.sp=(uint8_t)hex(argv[3],255);
    /* Other registers are neutral test controls, not captured game state. */
    before=cpu;
    /* A changed opcode must fail before writing the destination. */
    cd_ram[(0x6e - 0x68)*8192+0x1fc]^=1;
    if (theron_v1_native_game_command_step(&bus,&cpu,jp,&cycles) ||
        cpu.pc!=before.pc || cpu.sp!=before.sp ||
        main_ram[0x40]!=(uint8_t)(hex(argv[4],65535)>>8) ||
        main_ram[0x41]!=(uint8_t)hex(argv[4],65535)) return 1;
    cd_ram[(0x6e - 0x68)*8192+0x1fc]^=1;
    if (!theron_v1_native_game_command_step(&bus,&cpu,jp,&cycles) ||
        cpu.pc!=0xc203 || cpu.sp!=before.sp || cpu.a!=before.a ||
        cpu.x!=before.x || cpu.y!=before.y || cpu.p!=before.p || cycles!=29 ||
        main_ram[0x40]!=(uint8_t)(hex(argv[6],65535)>>8) ||
        main_ram[0x41]!=(uint8_t)hex(argv[6],65535)) return 1;
    return 0;
}
