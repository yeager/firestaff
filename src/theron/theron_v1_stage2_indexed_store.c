#include "theron_v1_stage2_indexed_store.h"

static bool stage2_read(const uint8_t mpr[8], const uint8_t *ram,
    uint16_t address, TheronV1Stage2BankRead read_bank, void *context,
    uint8_t *out)
{
    uint8_t bank = mpr[address >> 13];
    size_t offset = address & 0x1fffu, size = 8192u;
    const uint8_t *view = ram;
    if (bank != mpr[1] &&
        (!read_bank || !read_bank(context, bank, &view, &size))) return false;
    if (!view || offset >= size) return false;
    *out = view[offset];
    return true;
}

static uint16_t stage2_pointer(const uint8_t *ram)
{
    return (uint16_t)(ram[0x1cu] | ((uint16_t)ram[0x1du] << 8));
}

bool theron_v1_stage2_operand_reader(const uint8_t mpr[8], const uint8_t *ram,
    size_t size, uint8_t initial_y, TheronV1Stage2BankRead read_bank,
    void *context, TheronV1Stage2Operand *out)
{
    if (!mpr || !ram || size < 8192u || !out) return false;
    uint16_t pointer = stage2_pointer(ram);
    uint8_t y1 = (uint8_t)(initial_y + 1u), y2 = (uint8_t)(y1 + 1u);
    uint8_t x, operand;
    /* 1F8 INY/LDA (C),Y/TAX/LDA 780,X/INY/CMP (C),Y. */
    if (!stage2_read(mpr,ram,(uint16_t)(pointer+y1),read_bank,context,&x))
        return false;
    uint8_t a = ram[0x780u+x];
    if (!stage2_read(mpr,ram,(uint16_t)(pointer+y2),read_bank,context,&operand))
        return false;
    uint8_t diff = (uint8_t)(a-operand);
    TheronV1Stage2Operand result = {x,y2,a,operand,a>=operand,
                                   diff==0,(diff&0x80u)!=0};
    *out = result;
    return true;
}

bool theron_v1_stage2_indexed_store(const uint8_t mpr[8], uint8_t *ram,
    size_t size, uint8_t x, uint8_t y, TheronV1Stage2BankRead read_bank,
    void *context, TheronV1Stage2IndexedStore *out)
{
    if (!mpr || !ram || size < 8192u || !out) return false;
    uint16_t source = (uint16_t)(stage2_pointer(ram) + y);
    uint16_t destination = (uint16_t)(0x2780u + x);
    uint8_t value;
    if (!stage2_read(mpr,ram,source,read_bank,context,&value)) return false;
    TheronV1Stage2IndexedStore result = {
        source, destination, 0x4261u, value, x, y, value == 0,
        (value & 0x80u) != 0
    };
    ram[destination - 0x2000u] = value;
    *out = result;
    return true;
}

bool theron_v1_stage2_id0b_store(const uint8_t mpr[8], uint8_t *ram,
    size_t size, uint8_t initial_y, TheronV1Stage2BankRead read_bank,
    void *context, TheronV1Stage2Id0B *out)
{
    if (!out) return false;
    TheronV1Stage2Id0B result;
    if (!theron_v1_stage2_operand_reader(mpr,ram,size,initial_y,read_bank,
                                         context,&result.reader) ||
        !theron_v1_stage2_indexed_store(mpr,ram,size,result.reader.x,
                                         result.reader.y,read_bank,context,
                                         &result.store)) return false;
    *out = result;
    return true;
}

bool theron_v1_stage2_id0b_advance(const uint8_t mpr[8], uint8_t *ram,
    size_t size, bool decimal_mode, TheronV1Stage2BankRead read_bank,
    void *context, TheronV1Stage2Id0BAdvance *out)
{
    if (!mpr || !ram || size < 8192u || !out || decimal_mode) return false;
    uint16_t cursor = stage2_pointer(ram);
    uint8_t opcode;
    /* 0DC..0E1 dispatches through the source table to 259 for bashB. */
    if (!stage2_read(mpr,ram,cursor,read_bank,context,&opcode) || opcode != 0x0bu)
        return false;
    TheronV1Stage2Id0BAdvance result;
    if (!theron_v1_stage2_id0b_store(mpr,ram,size,0,read_bank,context,
                                     &result.id0b)) return false;
    /* 0F9 LDA #bash3; 0E4 CLC/ADC C/STA C/CLA/
     * ADC D/STA D. Preserve the byte carry into the high addition. */
    unsigned low = (cursor & 0xffu) + 3u;
    unsigned high = (cursor >> 8) + (low >> 8);
    ram[0x1c] = (uint8_t)low;
    ram[0x1d] = (uint8_t)high;
    result.cursor = (uint16_t)(low & 0xffu) | (uint16_t)((high & 0xffu) << 8);
    result.next_pc = 0x40ccu;
    result.a = (uint8_t)high;
    result.carry = high > 0xffu;
    result.zero = result.a == 0;
    result.negative = (result.a & 0x80u) != 0;
    result.overflow = (cursor >> 8) == 0x7fu && low > 0xffu;
    *out = result;
    return true;
}
