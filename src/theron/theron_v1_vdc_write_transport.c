#include "theron_v1_vdc_write_transport.h"

bool theron_v1_vdc_write_port(Theron_V1_VdcWriteTransport *transport,
                              uint8_t vram[THERON_V1_VDC_VRAM_BYTES],
                              uint8_t port, uint8_t value,
                              uint16_t *committed_address) {
    static const uint16_t increments[4] = {1u, 32u, 64u, 128u};
    uint8_t selected;
    if (!transport || !vram || transport->selected >= THERON_V1_VDC_REGISTER_COUNT)
        return false;
    selected = transport->selected;
    switch (port & 3u) {
    case 0u:
        transport->selected = value & 0x1fu;
        break;
    case 2u:
        if (selected == 2u) transport->vwr_low = value;
        else transport->registers[selected] = (uint16_t)(
            (transport->registers[selected] & 0xff00u) | value);
        break;
    case 3u:
        if (selected == 2u) {
            uint16_t address = transport->registers[0];
            bool mapped = address < THERON_V1_VDC_VRAM_WORDS;
            if (mapped) {
                vram[2u * address] = transport->vwr_low;
                vram[2u * address + 1u] = value;
                if (committed_address) *committed_address = address;
            }
            transport->registers[0] = (uint16_t)(address +
                increments[(transport->registers[5] >> 11u) & 3u]);
            return mapped;
        }
        transport->registers[selected] = (uint16_t)(
            (transport->registers[selected] & 0x00ffu) | ((uint16_t)value << 8u));
        break;
    default:
        break;
    }
    return false;
}
