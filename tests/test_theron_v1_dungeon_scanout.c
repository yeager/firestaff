/* Static, test-only VDC/VCE replay. The driver authenticates and decodes the
 * Mednafen state. This does not execute game code or advance device clocks. */
#include "theron_v1_vdc_vce_frame.h"
#include <stdio.h>
#include <stdint.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

int main(void)
{
    static Theron_V1_VdcDevice vdc;
    static TheronV1VcePalettePorts vce;
    static uint32_t pixels[320u*200u];
    uint8_t words[1024], registers[8];
    const unsigned indices[]={5,7,8,9};
#ifdef _WIN32
    if (_setmode(_fileno(stdin),_O_BINARY)<0 ||
        _setmode(_fileno(stdout),_O_BINARY)<0) return 1;
#endif
    theron_v1_vdc_device_init(&vdc);
    theron_v1_vce_palette_init(&vce);
    if (fread(vdc.vram,1,sizeof vdc.vram,stdin)!=sizeof vdc.vram ||
        fread(vdc.sat,1,sizeof vdc.sat,stdin)!=sizeof vdc.sat ||
        fread(words,1,sizeof words,stdin)!=sizeof words ||
        fread(registers,1,sizeof registers,stdin)!=sizeof registers ||
        fgetc(stdin)!=EOF || ferror(stdin)) return 1;
    for (unsigned i=0;i<512;i++)
        vce.colors[i]=(uint16_t)(words[2*i]|((unsigned)words[2*i+1]<<8));
    for (unsigned i=0;i<4;i++)
        vdc.ports.registers[indices[i]]=(uint16_t)(registers[2*i]|
            ((unsigned)registers[2*i+1]<<8));
    if (!theron_v1_vdc_vce_render_frame(&vdc,&vce,vdc.ports.registers[7],
        vdc.ports.registers[8],320,200,pixels,320,64000)) return 1;
    for (unsigned i=0;i<64000;i++) {
        uint8_t rgb[]={(uint8_t)(pixels[i]>>16),(uint8_t)(pixels[i]>>8),
                       (uint8_t)pixels[i]};
        if (fwrite(rgb,1,3,stdout)!=3) return 1;
    }
    return fflush(stdout)!=0;
}
