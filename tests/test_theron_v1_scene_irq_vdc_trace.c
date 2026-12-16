#include "theron_v1_scene_irq_display_source.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Replay the actual port writes from a private cold trace against the
 * source projection. This covers the VDC work boundary before DMA cycles. */
static Theron_V1_VdcDevice projected, replayed;
static const unsigned pcs[] = {
    0x4300,0x4302,0x4305,0x4308,0x430a,0x430c,0x430e,0x4310,
    0x4312,0x4314,0x4317,0x4323,0x4325,0x4328,0x432b,0x432d,
    0x432f,0x433c,0x433e,0x4341,0x4344
};

/* The source clears two words before the overlapping copy. Check every
 * observed DMA write against the device's alternating read/write cycles. */
static bool replay_dma(FILE *trace, unsigned *writes)
{
    char line[1024];
    for (unsigned i = 0; i < 1790u; ++i) {
        unsigned seq, event, address, value, source;
        if (!fgets(line, sizeof line, trace) ||
            sscanf(line, "vdc_dma_write sequence=%u event_sequence=%u address=%x value=%x source_address=%x",
                   &seq, &event, &address, &value, &source) != 5 ||
            seq != *writes || source != projected.ports.registers[0x10] ||
            address != projected.ports.registers[0x11]) return false;
        (void)event;
        if (theron_v1_vdc_device_dma_cycle(&projected) != THERON_V1_DMA_READ ||
            projected.dma.read_buffer != value) return false;
        Theron_V1_VdcDmaStep step = theron_v1_vdc_device_dma_cycle(&projected);
        if (step != (i == 1789u ? THERON_V1_DMA_COMPLETE : THERON_V1_DMA_WRITE))
            return false;
        ++*writes;
    }
    return !projected.dma.running;
}

int main(int argc, char **argv)
{
    if (argc != 2 && argc != 3) return 77;
    FILE *f = fopen(argv[1], "r");
    FILE *dma = argc == 3 ? fopen(argv[2], "r") : NULL;
    if (!f || (argc == 3 && !dma)) return 2;
    char header[1024];
    if (dma && (!fgets(header, sizeof header, dma) ||
                strcmp(header, "FIRESTAFF_THERON_PCE_FAST_VDC_DMA_WRITE_TRACE_V1\n") ||
                !fgets(header, sizeof header, dma))) goto fail;
    char line[1024];
    unsigned phase = 0, calls = 0, sides = 0, writes = 0;
    while (fgets(line, sizeof line, f)) {
        unsigned seq, addr, value, pc;
        if (sscanf(line, "vdc_io_write sequence=%u %*[^\n]", &seq) != 1) continue;
        char *a = strstr(line, "logical_address=");
        char *v = strstr(line, " value=");
        char *p = strstr(line, " writer_pc=");
        if (!a || !v || !p ||
            sscanf(a, "logical_address=%x", &addr) != 1 ||
            sscanf(v, " value=%x", &value) != 1 ||
            sscanf(p, " writer_pc=%x", &pc) != 1) continue;
        if (!phase && pc != pcs[0]) continue;
        if (pc != pcs[phase] || value > 255 || (addr & 3u) == 1u) goto fail;
        if (!phase) {
            theron_v1_vdc_device_init(&projected);
            theron_v1_vdc_device_init(&replayed);
        }
        (void)theron_v1_vdc_device_write(&replayed, addr & 3u, (uint8_t)value, NULL);
        /* The first VWR address low byte distinguishes the two branches. */
        static unsigned source_low;
        if (pc == 0x4302) source_low = value;
        if (++phase == sizeof pcs / sizeof pcs[0]) {
            if (source_low != 0x80 && source_low != 0x40) goto fail;
            uint8_t flag = 1, select = source_low == 0x80 ? 1 : 0;
            if (!theron_v1_scene_irq_vdc_work(&projected, &flag, select) ||
                flag || memcmp(&projected.ports, &replayed.ports, sizeof projected.ports) ||
                memcmp(&projected.dma, &replayed.dma, sizeof projected.dma) ||
                memcmp(projected.vram, replayed.vram, sizeof projected.vram)) goto fail;
            if (dma && !replay_dma(dma, &writes)) goto fail;
            sides |= select ? 1u : 2u;
            ++calls;
            phase = 0;
        }
    }
    if (ferror(f) || phase || !calls) goto fail;
    if (dma) {
        unsigned boundary, next;
        if (!fgets(header, sizeof header, dma) ||
            sscanf(header, "vdc_dma_boundary sequence=%u next_event_sequence=%u",
                   &boundary, &next) != 2 || boundary != writes || !next ||
            fgets(header, sizeof header, dma)) goto fail;
    }
    if (dma) fclose(dma);
    fclose(f);
    printf("PASS: %u traced VDC IRQ work calls, branches=%u, DMA writes=%u\n",
           calls, sides, writes);
    return 0;
fail:
    fprintf(stderr, "Invalid VDC IRQ trace at call %u phase %u\n", calls, phase);
    if (dma) fclose(dma);
    fclose(f);
    return 1;
}
