/* Exercise native tile and VDC continuations at an authenticated gameplay
 * snapshot. The driver supplies CPU, RAM and VDC state from the private reference. */
#include "theron_v1_native_scene_tile_planes.h"
#include "theron_v1_native_scene_tile_address.h"
#include "theron_v1_native_scene_vdc_kernel.h"
#include "theron_v1_native_scene_tile_cursor.h"
#include "theron_v1_native_scene_row_call.h"
#include "theron_v1_native_scene_row_resume.h"
#include "theron_v1_native_scene_bitmap_setup.h"
#include "theron_v1_native_scene_tile_entry.h"
#include "theron_v1_scene_physical_video_io.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

typedef struct {
    uint32_t address[16];
    uint8_t value[16];
    unsigned count;
    TheronV1ScenePhysicalVideoIo *video;
} VdcWrites;

static bool record_vdc_write(void *context,uint32_t address,uint8_t value)
{
    VdcWrites *writes=context;
    if (address<0x1fe000u || address>0x1fe003u)
        return false;
    if (writes->count<16u) {
        writes->address[writes->count]=address;
        writes->value[writes->count]=value;
    }
    ++writes->count;
    return theron_v1_scene_physical_video_io_write(writes->video,address,value);
}

static bool read_vdc(void *context,uint32_t address,uint8_t *value)
{
    VdcWrites *writes=context;
    return theron_v1_scene_physical_video_io_read(writes->video,address,value);
}

static int read_exact(void *out,size_t size)
{
    return fread(out,1,size,stdin)==size;
}

int main(int argc,char **argv)
{
    if (argc!=3) return 2;
#ifdef _WIN32
    if (_setmode(_fileno(stdin),_O_BINARY)<0) return 2;
#endif
    FILE *track=fopen(argv[1],"rb");
    if (!track || fseek(track,0,SEEK_END)) return 2;
    long length=ftell(track);
    if (length<=0 || fseek(track,0,SEEK_SET)) return 2;
    uint8_t *media=malloc((size_t)length);
    uint8_t *main_ram=malloc(8192),*cd_ram=malloc(262144),backup[2048];
    if (!media || !main_ram || !cd_ram) return 2;
    int ok=fread(media,1,(size_t)length,track)==(size_t)length;
    fclose(track);
    TheronV1NativeSceneTilePlanesSource source={0};
    if (!ok || !theron_v1_native_scene_tile_planes_read(media,(size_t)length,argv[2],&source))
        return 2;
    TheronV1NativeSceneTileAddressSource address_source={0};
    if (!theron_v1_native_scene_tile_address_read(media,(size_t)length,argv[2],
            &address_source)) return 2;
    TheronV1NativeSceneVdcKernelSource kernel_source={0};
    TheronV1NativeSceneTileCursorSource cursor_source={0};
    TheronV1NativeSceneRowCallSource row_source={0};
    TheronV1NativeSceneRowResumeSource resume_source={0};
    TheronV1NativeSceneBitmapSetupSource setup_source={0};
    TheronV1NativeSceneTileEntrySource entry_source={0};
    if (!theron_v1_native_scene_vdc_kernel_read(media,(size_t)length,argv[2],&kernel_source) ||
        !theron_v1_native_scene_tile_cursor_read(media,(size_t)length,argv[2],&cursor_source) ||
        !theron_v1_native_scene_row_call_read(media,(size_t)length,argv[2],&row_source) ||
        !theron_v1_native_scene_row_resume_read(media,(size_t)length,argv[2],&resume_source) ||
        !theron_v1_native_scene_bitmap_setup_read(media,(size_t)length,argv[2],&setup_source) ||
        !theron_v1_native_scene_tile_entry_read(media,(size_t)length,argv[2],&entry_source))
        return 2;
    free(media);
    uint8_t header[7],mpr[8];
    if (!read_exact(header,sizeof header) || !read_exact(mpr,sizeof mpr) ||
        !read_exact(main_ram,8192) || !read_exact(cd_ram,262144) ||
        !read_exact(backup,sizeof backup)) return 2;
    static Theron_V1_VdcDevice vdc;
    TheronV1VdcDisplayClock display={.device=&vdc};
    TheronV1VcePalettePorts vce={0};
    TheronV1ScenePhysicalVideoIo video={0};
    uint8_t control=0,port_bytes[64],latches[5];
    theron_v1_vdc_device_init(&vdc);
    theron_v1_vce_palette_init(&vce);
    if (!read_exact(vdc.vram,sizeof vdc.vram) || !read_exact(port_bytes,sizeof port_bytes) ||
        !read_exact(latches,sizeof latches) || fgetc(stdin)!=EOF || ferror(stdin)) return 2;
    for (unsigned i=0;i<32u;i++)
        vdc.ports.registers[i]=(uint16_t)(port_bytes[2*i]|((unsigned)port_bytes[2*i+1]<<8));
    vdc.ports.selected=latches[0];
    vdc.ports.vwr_low=latches[1];
    vdc.vrr.buffer=(uint16_t)(latches[2]|((unsigned)latches[3]<<8));
    vdc.vrr.valid=true;
    display.status=latches[4];
    TheronV1ColdCpu cpu={(uint16_t)(header[0]|((unsigned)header[1]<<8)),
        header[2],header[3],header[4],header[5],header[6]};
    if (cpu.pc!=0xc603u || mpr[1]!=0xf8u || mpr[6]!=0x69u) return 2;
    VdcWrites writes={.video=&video};
    TheronV1SceneColdBusStorage storage={main_ram,8192,cd_ram,262144,backup,2048,
        NULL,0,read_vdc,record_vdc_write,&writes};
    TheronV1SceneColdMappedBus bus={0};
    if (!theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false)) return 2;
    if (!theron_v1_scene_physical_video_io_bind(&video,&bus,&display,&vce,&control,
            NULL,NULL,NULL)) return 2;

    /* The captured code must still match the original track. */
    uint8_t opcode=cd_ram[8192u+0x603u];
    cd_ram[8192u+0x603u]^=1u;
    unsigned rejected_cycles=0;
    TheronV1ColdCpu rejected_cpu=cpu;
    int rejected=theron_v1_native_scene_tile_planes_step(&source,&bus,&rejected_cpu,
        &rejected_cycles)==THERON_NATIVE_TILE_PLANES_INVALID;
    cd_ram[8192u+0x603u]=opcode;
    if (!rejected) return 1;

    /* $C603..$C611 is the indexed bitmap helper's second return path.
     * Derive the expected result independently from the captured operands. */
    TheronV1ColdCpu expected=cpu;
    uint8_t high=main_ram[0xa1];
    unsigned sum=high+(cpu.p&1u);
    high=(uint8_t)sum;
    unsigned ysum=cpu.y+8u;
    uint8_t y=(uint8_t)ysum;
    expected.pc=(uint16_t)((main_ram[0x100u+(uint8_t)(cpu.sp+1u)] |
        ((unsigned)main_ram[0x100u+(uint8_t)(cpu.sp+2u)]<<8))+1u);
    expected.sp=(uint8_t)(cpu.sp+2u);
    expected.x=cpu.a; expected.y=y; expected.a=high;
    expected.p=(uint8_t)((cpu.p&~0xc3u)|(ysum>255u?1u:0u)|
        ((~(cpu.y^8u)&(cpu.y^y)&0x80u)?0x40u:0u)|
        (high&0x80u)|(high?0u:2u));
    unsigned total=0,steps=0;
    while (cpu.pc!=expected.pc && steps<16u) {
        unsigned cycles=0;
        if (theron_v1_native_scene_tile_planes_step(&source,&bus,&cpu,&cycles)
                ==THERON_NATIVE_TILE_PLANES_INVALID || !cycles) return 1;
        total+=cycles; ++steps;
    }
    ok=steps==10u && total==31u && cpu.pc==expected.pc && cpu.sp==expected.sp &&
        cpu.a==expected.a && cpu.x==expected.x && cpu.y==expected.y &&
        cpu.p==expected.p && main_ram[0x15]==high;
    printf("Native captured tile helper: %u steps, %u cycles, return $%04X\n",
        steps,total,cpu.pc);
    /* Continue the captured tile through the remaining plane setup. */
    for (unsigned i=0;ok && cpu.pc!=0xc6b2u && i<10000u;i++) {
        unsigned cycles=0;
        if (theron_v1_native_scene_tile_planes_step(&source,&bus,&cpu,&cycles)
                ==THERON_NATIVE_TILE_PLANES_INVALID || !cycles) {
            fprintf(stderr,"Native tile continuation stopped at $%04X\n",cpu.pc);
            ok=0; break;
        }
        total+=cycles;
    }
    printf("Native captured tile continuation: %u cycles, PC $%04X\n",total,cpu.pc);
    ok=ok && cpu.pc==0xc6b2u && total==435u;
    for (unsigned i=0;ok && cpu.pc!=0xc70du && i<10000u;i++) {
        unsigned cycles=0;
        if (theron_v1_native_scene_tile_address_step(&address_source,&bus,&cpu,&cycles)
                ==THERON_NATIVE_TILE_ADDRESS_INVALID || !cycles) {
            fprintf(stderr,"Native tile address stopped at $%04X\n",cpu.pc);
            ok=0; break;
        }
        total+=cycles;
    }
    static const uint32_t ports[]={0x1fe000u,0x1fe002u,0x1fe003u,
        0x1fe000u,0x1fe002u,0x1fe003u,0x1fe000u};
    uint8_t low=(uint8_t)(main_ram[0x21]+main_ram[0x92]);
    ok=ok && cpu.pc==0xc70du && total==564u && writes.count==7u;
    for (unsigned i=0;ok && i<7u;i++) ok=writes.address[i]==ports[i];
    ok=ok && writes.value[0]==1u && writes.value[1]==low &&
        writes.value[2]==main_ram[0x22] && writes.value[3]==0u &&
        writes.value[4]==low && writes.value[5]==main_ram[0x22] &&
        writes.value[6]==2u && main_ram[0x99]==(uint8_t)(low+8u) &&
        main_ram[0x9a]==main_ram[0x22];
    printf("Native captured tile address: %u cycles, PC $%04X, %u VDC writes\n",
        total,cpu.pc,writes.count);
    /* Continue through the source-owned VDC kernel and its cursor return. */
    unsigned before=total,old_writes=writes.count;
    opcode=cd_ram[8192u+0x70du];
    cd_ram[8192u+0x70du]^=1u;
    rejected_cpu=cpu; rejected_cycles=0;
    rejected=theron_v1_native_scene_vdc_kernel_step(&kernel_source,&bus,
        &rejected_cpu,&rejected_cycles)==THERON_NATIVE_VDC_KERNEL_INVALID;
    cd_ram[8192u+0x70du]=opcode;
    if (!rejected || rejected_cycles) return 1;
    for (unsigned i=0;ok && cpu.pc!=0xc71au && i<100000u;i++) {
        unsigned cycles=0;
        if (theron_v1_native_scene_vdc_kernel_step(&kernel_source,&bus,&cpu,&cycles)
                == THERON_NATIVE_VDC_KERNEL_INVALID || !cycles) {
            uint8_t live=0;
            bool readable=theron_v1_scene_cold_bus_read(&bus,cpu.pc,&live);
            fprintf(stderr,"Native VDC kernel stopped at $%04X live=%02X source=%02X readable=%d\n",
                cpu.pc,live,cpu.pc>=0xc70du && cpu.pc<0xca98u ?
                kernel_source.kernel[cpu.pc-0xc70du] : 0,readable);
            if (cpu.pc>=0xc70du && cpu.pc<0xca96u) {
                unsigned offset=cpu.pc-0xc70du;
                fprintf(stderr,"Source operands %02X %02X, MPR0=%02X MPR1=%02X\n",
                    kernel_source.kernel[offset+1],kernel_source.kernel[offset+2],
                    bus.mpr[0],bus.mpr[1]);
            }
            ok=0; break;
        }
        total+=cycles;
    }
    printf("Native captured VDC kernel: %u cycles, PC $%04X, %u VDC writes\n",
        total-before,cpu.pc,writes.count-old_writes);
    ok=ok && cpu.pc==0xc71au && total-before==468u &&
        writes.count-old_writes==23u;
    before=total; old_writes=writes.count;
    opcode=cd_ram[8192u+0x71au];
    cd_ram[8192u+0x71au]^=1u;
    rejected_cpu=cpu; rejected_cycles=0;
    rejected=theron_v1_native_scene_tile_cursor_step(&cursor_source,&bus,
        &rejected_cpu,&rejected_cycles)==THERON_NATIVE_TILE_CURSOR_INVALID;
    cd_ram[8192u+0x71au]=opcode;
    if (!rejected || rejected_cycles) return 1;
    for (unsigned i=0;ok && cpu.pc!=0xc525u && i<100000u;i++) {
        unsigned cycles=0;
        if (theron_v1_native_scene_tile_cursor_step(&cursor_source,&bus,&cpu,&cycles)
                == THERON_NATIVE_TILE_CURSOR_INVALID || !cycles) {
            fprintf(stderr,"Native tile cursor stopped at $%04X\n",cpu.pc);
            ok=0; break;
        }
        total+=cycles;
    }
    printf("Native captured tile cursor: %u cycles, PC $%04X, %u VDC writes, SP $%02X\n",
        total-before,cpu.pc,writes.count-old_writes,cpu.sp);
    ok=ok && cpu.pc==0xc525u && cpu.sp==0xf0u &&
        total-before==634u && writes.count-old_writes==30u;
    before=total; old_writes=writes.count;
    TheronV1NativeRowCallResult row=THERON_NATIVE_ROW_CALL_STEP;
    for (unsigned i=0;ok && row==THERON_NATIVE_ROW_CALL_STEP && i<100000u;i++) {
        unsigned cycles=0;
        row=theron_v1_native_scene_row_call_step(&row_source,&bus,&cpu,&cycles);
        if (row==THERON_NATIVE_ROW_CALL_INVALID || !cycles) {
            fprintf(stderr,"Native row call stopped at $%04X\n",cpu.pc);
            ok=0; break;
        }
        total+=cycles;
    }
    printf("Native captured row call: %u cycles, PC $%04X, %u VDC writes, result %d\n",
        total-before,cpu.pc,writes.count-old_writes,row);
    ok=ok && row==THERON_NATIVE_ROW_CALL_TILE && cpu.pc==0xc522u &&
        total-before==10u && writes.count==old_writes;
    before=total;
    TheronV1NativeTileEntryResult entry=THERON_NATIVE_TILE_ENTRY_STEP;
    for (unsigned i=0;ok && entry==THERON_NATIVE_TILE_ENTRY_STEP && i<100000u;i++) {
        unsigned cycles=0;
        entry=theron_v1_native_scene_tile_entry_step(&entry_source,&bus,&cpu,&cycles);
        if (entry==THERON_NATIVE_TILE_ENTRY_INVALID || !cycles) {
            fprintf(stderr,"Native tile entry stopped at $%04X\n",cpu.pc);
            ok=0; break;
        }
        total+=cycles;
    }
    printf("Native captured tile entry: %u cycles, PC $%04X, result %d\n",
        total-before,cpu.pc,entry);
    ok=ok && entry==THERON_NATIVE_TILE_ENTRY_PLANES && cpu.pc==0xc64du &&
        total-before==40u;
    before=total; old_writes=writes.count;
    for (unsigned i=0;ok && cpu.pc!=0xc6b2u && i<100000u;i++) {
        unsigned cycles=0;
        if (theron_v1_native_scene_tile_planes_step(&source,&bus,&cpu,&cycles)
                == THERON_NATIVE_TILE_PLANES_INVALID || !cycles) {
            fprintf(stderr,"Second tile planes stopped at $%04X\n",cpu.pc);
            ok=0; break;
        }
        total+=cycles;
    }
    for (unsigned i=0;ok && cpu.pc!=0xc70du && i<100000u;i++) {
        unsigned cycles=0;
        if (theron_v1_native_scene_tile_address_step(&address_source,&bus,&cpu,&cycles)
                == THERON_NATIVE_TILE_ADDRESS_INVALID || !cycles) {
            fprintf(stderr,"Second tile address stopped at $%04X\n",cpu.pc);
            ok=0; break;
        }
        total+=cycles;
    }
    for (unsigned i=0;ok && cpu.pc!=0xc71au && i<100000u;i++) {
        unsigned cycles=0;
        if (theron_v1_native_scene_vdc_kernel_step(&kernel_source,&bus,&cpu,&cycles)
                == THERON_NATIVE_VDC_KERNEL_INVALID || !cycles) {
            fprintf(stderr,"Second VDC kernel stopped at $%04X\n",cpu.pc);
            ok=0; break;
        }
        total+=cycles;
    }
    for (unsigned i=0;ok && cpu.pc!=0xc525u && i<100000u;i++) {
        unsigned cycles=0;
        if (theron_v1_native_scene_tile_cursor_step(&cursor_source,&bus,&cpu,&cycles)
                == THERON_NATIVE_TILE_CURSOR_INVALID || !cycles) {
            fprintf(stderr,"Second tile cursor stopped at $%04X\n",cpu.pc);
            ok=0; break;
        }
        total+=cycles;
    }
    printf("Native second captured tile: %u cycles, PC $%04X, %u VDC writes\n",
        total-before,cpu.pc,writes.count-old_writes);
    ok=ok && cpu.pc==0xc525u && total-before==1830u &&
        writes.count-old_writes==60u;
    /* Follow subsequent row calls until the live trampoline returns or
     * transfers to a separately owned far routine. */
    enum { ROW, ENTRY, PLANES, ADDRESS, KERNEL, CURSOR, FINISHED } phase=ROW;
    unsigned tiles=0;
    before=total; old_writes=writes.count;
    for (unsigned i=0;ok && phase!=FINISHED && i<1000000u;i++) {
        unsigned cycles=0;
        switch (phase) {
        case ROW: {
            TheronV1NativeRowCallResult r=theron_v1_native_scene_row_call_step(
                &row_source,&bus,&cpu,&cycles);
            if (r==THERON_NATIVE_ROW_CALL_INVALID) ok=0;
            else if (r==THERON_NATIVE_ROW_CALL_TILE) { phase=ENTRY; ++tiles; }
            else if (r==THERON_NATIVE_ROW_CALL_RETURN || r==THERON_NATIVE_ROW_CALL_FAR)
                phase=FINISHED;
            break;
        }
        case ENTRY: {
            TheronV1NativeTileEntryResult r=theron_v1_native_scene_tile_entry_step(
                &entry_source,&bus,&cpu,&cycles);
            if (r==THERON_NATIVE_TILE_ENTRY_INVALID) ok=0;
            else if (r==THERON_NATIVE_TILE_ENTRY_PLANES) phase=PLANES;
            else if (r==THERON_NATIVE_TILE_ENTRY_EMPTY) phase=CURSOR;
            break;
        }
        case PLANES: {
            TheronV1NativeTilePlanesResult r=theron_v1_native_scene_tile_planes_step(
                &source,&bus,&cpu,&cycles);
            if (r==THERON_NATIVE_TILE_PLANES_INVALID) ok=0;
            else if (r==THERON_NATIVE_TILE_PLANES_READY) phase=ADDRESS;
            break;
        }
        case ADDRESS: {
            TheronV1NativeTileAddressResult r=theron_v1_native_scene_tile_address_step(
                &address_source,&bus,&cpu,&cycles);
            if (r==THERON_NATIVE_TILE_ADDRESS_INVALID) ok=0;
            else if (r==THERON_NATIVE_TILE_ADDRESS_TRANSFER) phase=KERNEL;
            break;
        }
        case KERNEL: {
            TheronV1NativeVdcKernelResult r=theron_v1_native_scene_vdc_kernel_step(
                &kernel_source,&bus,&cpu,&cycles);
            if (r==THERON_NATIVE_VDC_KERNEL_INVALID) ok=0;
            else if (r==THERON_NATIVE_VDC_KERNEL_DONE) phase=CURSOR;
            break;
        }
        case CURSOR: {
            TheronV1NativeTileCursorResult r=theron_v1_native_scene_tile_cursor_step(
                &cursor_source,&bus,&cpu,&cycles);
            if (r==THERON_NATIVE_TILE_CURSOR_INVALID) ok=0;
            else if (r==THERON_NATIVE_TILE_CURSOR_RETURN) phase=ROW;
            break;
        }
        case FINISHED: break;
        }
        if (!ok || !cycles) {
            fprintf(stderr,"Captured row stopped in phase %d at $%04X\n",phase,cpu.pc);
            ok=0; break;
        }
        total+=cycles;
    }
    printf("Native captured row continuation: %u cycles, PC $%04X, %u VDC writes, %u tiles\n",
        total-before,cpu.pc,writes.count-old_writes,tiles);
    ok=ok && phase==FINISHED && cpu.pc==0xc52eu && tiles==8u &&
        total-before==15745u && writes.count-old_writes==500u;
    before=total;
    TheronV1NativeRowResumeResult resume=THERON_NATIVE_ROW_RESUME_STEP;
    for (unsigned i=0;ok && resume==THERON_NATIVE_ROW_RESUME_STEP && i<100000u;i++) {
        unsigned cycles=0;
        resume=theron_v1_native_scene_row_resume_step(&resume_source,&bus,&cpu,&cycles);
        if (resume==THERON_NATIVE_ROW_RESUME_INVALID || !cycles) {
            fprintf(stderr,"Captured row resume stopped at $%04X\n",cpu.pc);
            ok=0; break;
        }
        total+=cycles;
    }
    printf("Native captured row resume: %u cycles, PC $%04X, result %d\n",
        total-before,cpu.pc,resume);
    ok=ok && resume==THERON_NATIVE_ROW_RESUME_SKIP && cpu.pc==0xc597u &&
        total-before==41u;
    before=total;
    for (unsigned i=0;ok && cpu.pc!=0xc540u && i<100000u;i++) {
        unsigned cycles=0;
        if (theron_v1_native_scene_bitmap_setup_step(&setup_source,&bus,&cpu,&cycles)
                == THERON_NATIVE_BITMAP_SETUP_INVALID || !cycles) {
            fprintf(stderr,"Captured bitmap skip stopped at $%04X\n",cpu.pc);
            ok=0; break;
        }
        total+=cycles;
    }
    printf("Native captured bitmap skip: %u cycles, PC $%04X\n",total-before,cpu.pc);
    ok=ok && cpu.pc==0xc540u && total-before==13u;
    before=total;
    unsigned skips=0;
    resume=THERON_NATIVE_ROW_RESUME_STEP;
    for (unsigned i=0;ok && i<100000u;i++) {
        unsigned cycles=0;
        resume=theron_v1_native_scene_row_resume_step(&resume_source,&bus,&cpu,&cycles);
        if (resume==THERON_NATIVE_ROW_RESUME_INVALID || !cycles) {
            fprintf(stderr,"Captured bitmap resume stopped at $%04X\n",cpu.pc);
            ok=0; break;
        }
        total+=cycles;
        if (resume==THERON_NATIVE_ROW_RESUME_SKIP) {
            ++skips;
            for (unsigned j=0;ok && cpu.pc!=0xc540u && j<100000u;j++) {
                cycles=0;
                if (theron_v1_native_scene_bitmap_setup_step(&setup_source,&bus,&cpu,&cycles)
                        == THERON_NATIVE_BITMAP_SETUP_INVALID || !cycles) {
                    ok=0; break;
                }
                total+=cycles;
            }
            if (cpu.pc!=0xc540u) ok=0;
        } else if (resume!=THERON_NATIVE_ROW_RESUME_STEP) break;
    }
    printf("Native captured bitmap resume: %u cycles, PC $%04X, SP $%02X, %u skips, result %d\n",
        total-before,cpu.pc,cpu.sp,skips,resume);
    ok=ok && resume==THERON_NATIVE_ROW_RESUME_RETURN && cpu.pc==0xc1f4u &&
        cpu.sp==0xf4u && total-before==21u && skips==0u;
    free(main_ram); free(cd_ram);
    return ok?0:1;
}
