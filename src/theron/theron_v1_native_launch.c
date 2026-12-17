#include "theron_v1_native_launch.h"
#include <stdlib.h>
#include <string.h>

struct TheronV1NativeLaunch {
    TheronV1NativeColdRuntime runtime;
    TheronV1CdDrive drive;
    TheronV1CdMedia *track02,*track19;
};
TheronV1NativeLaunch *theron_v1_native_launch_handoff(
    const Theron_V1_BootProfile *profile,const uint8_t *track02,size_t size02,
    const uint8_t *track19,size_t size19,const char *md5_19,
    const TheronV1CdToc *toc,const TheronV1SceneColdBusStorage *storage,
    const uint8_t mpr[8],const TheronV1ColdCpu *cpu,TheronV1VdcDisplayClock *display,
    TheronV1VcePalettePorts *vce,uint8_t *control,TheronV1AdpcmSchedule *audio,
    uint16_t phase,uint64_t lines,TheronV1HostScanCallback scan,void *scan_context,
    TheronV1CpuClockSpeed speed,TheronColdServiceSpeed changed,void *speed_context)
{
    const TheronV1SceneColdBootstrap *receipt=theron_v1_boot_cold_bootstrap(profile);
    TheronV1SceneColdBootstrap verified;
    if (!receipt || !toc || !storage || !cpu || cpu->pc!=0x40fau ||
        !theron_v1_scene_cold_bootstrap_read(track02,size02,receipt->track02_md5,&verified) ||
        memcmp(verified.bytes,receipt->bytes,sizeof verified.bytes) ||
        ((!track19 && (size19 || md5_19)) || (track19 && (!size19 || !md5_19))))
        return NULL;
    TheronV1NativeLaunch *l=calloc(1,sizeof *l);
    if (!l) return NULL;
    l->track02=theron_v1_cd_media_open(track02,size02,receipt->track02_md5);
    if (track19) l->track19=theron_v1_cd_media_open_track19(track19,size19,md5_19);
    if (!l->track02 || (track19 && !l->track19) ||
        !(l->track19 ? theron_v1_cd_drive_bind_disc(&l->drive,l->track02,l->track19,toc) :
          theron_v1_cd_drive_bind(&l->drive,l->track02,toc)) ||
        !theron_v1_native_cold_runtime_bind(&l->runtime,profile,storage,mpr,cpu,
            display,vce,control,audio,phase,lines,scan,scan_context,speed,changed,speed_context) ||
        !theron_v1_native_cold_runtime_attach_cd(&l->runtime,&l->drive) ||
        !theron_v1_native_cold_runtime_attach_pad(&l->runtime)) {
        theron_v1_native_launch_close(l); return NULL;
    }
    return l;
}
TheronV1NativeColdRuntime *theron_v1_native_launch_runtime(TheronV1NativeLaunch *l)
{ return l && l->runtime.bound ? &l->runtime : NULL; }
TheronV1CdDrive *theron_v1_native_launch_drive(TheronV1NativeLaunch *l)
{ return l && l->drive.bound ? &l->drive : NULL; }
void theron_v1_native_launch_close(TheronV1NativeLaunch *l)
{
    if (!l) return;
    theron_v1_cd_media_close(l->track19);
    theron_v1_cd_media_close(l->track02);
    free(l);
}
