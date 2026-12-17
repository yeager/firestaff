#include "theron_v1_vdc_vrr.h"

void theron_v1_vdc_vrr_init(Theron_V1_VdcVrr *vrr)
{
    if (vrr) *vrr = (Theron_V1_VdcVrr){.buffer = 0xffffu, .valid = true};
}

static uint16_t read_word(const uint8_t *vram, unsigned address)
{
    return (uint16_t)vram[2u * address] | ((uint16_t)vram[2u * address + 1u] << 8u);
}

void theron_v1_vdc_vrr_marr_loaded(Theron_V1_VdcVrr *vrr,
    Theron_V1_VdcWriteTransport *ports, const uint8_t vram[65536])
{
    unsigned address;
    if (!vrr || !ports || !vram) return;
    address = ports->registers[1];
    vrr->valid = address < THERON_V1_VDC_VRAM_WORDS;
    if (vrr->valid) vrr->buffer = read_word(vram, address);
    static const uint16_t increments[4] = {1, 32, 64, 128};
    ports->registers[1] = (uint16_t)(address +
        increments[(ports->registers[5] >> 11u) & 3u]);
}

bool theron_v1_vdc_vrr_read(Theron_V1_VdcVrr *vrr,
    Theron_V1_VdcWriteTransport *ports, const uint8_t vram[65536],
    uint8_t port, uint8_t *value)
{
    static const uint16_t increments[4] = {1, 32, 64, 128};
    if (!vrr || !ports || !vram || !value || !vrr->valid ||
        ((port & 3u) != 2u && (port & 3u) != 3u)) return false;
    *value = (uint8_t)(vrr->buffer >> (((port & 3u) == 3u) ? 8u : 0u));
    if ((port & 3u) == 3u && ports->selected == 2u) {
        /* MARR already points at the next word after the initial prefetch. */
        vrr->buffer = read_word(vram, ports->registers[1] & 0x7fffu);
        ports->registers[1] = (uint16_t)(ports->registers[1] +
            increments[(ports->registers[5] >> 11u) & 3u]);
    }
    return true;
}
