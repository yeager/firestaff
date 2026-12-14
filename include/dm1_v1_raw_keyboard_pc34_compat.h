#ifndef DM1_V1_RAW_KEYBOARD_PC34_COMPAT_H
#define DM1_V1_RAW_KEYBOARD_PC34_COMPAT_H
#include <stdint.h>
#include <string.h>

/* IBMIO.C F8087:353-363 / F8088:405-573. Frontend-owned, nonserialized
 * source driver state. A F0357 ring discard never clears the key bitmap. */
typedef struct DM1RawKeyboardPc34_Compat {
    uint16_t down[10];
    uint16_t modifiers, mouseDirections, mouseMask;
    uint16_t ring[10];
    unsigned readIndex, writeIndex, count, mouseSpeedIndex;
} DM1RawKeyboardPc34_Compat;

static inline void DM1RawKeyboard_InitPc34(DM1RawKeyboardPc34_Compat *s)
{
    memset(s, 0, sizeof(*s));
}
static inline void DM1RawKeyboard_DiscardPc34(DM1RawKeyboardPc34_Compat *s)
{
    s->readIndex = s->writeIndex = s->count = 0;
}
static inline int DM1RawKeyboard_TakePc34(DM1RawKeyboardPc34_Compat *s, uint16_t *out)
{
    if (!s || !out || !s->count) return 0;
    *out = s->ring[s->readIndex];
    s->readIndex = (s->readIndex + 1u) % 10u;
    --s->count;
    return 1;
}
static inline void DM1RawKeyboard_ByteForOwnerPc34(
    DM1RawKeyboardPc34_Compat *s, unsigned byte, int sourceRing)
{
    unsigned scan, mask, mouse = 0;
    int handled = 0;
    if (!s || byte > 255u) return;
    if (byte == 224u) { s->modifiers |= 0x1000u; return; }
    scan = byte & 127u;
    mask = 1u << (scan & 15u);
    switch (scan) {
        case 72: mouse=1; break; case 75: mouse=4; break;
        case 77: mouse=8; break; case 80: mouse=2; break;
        case 71: mouse=0x20; break; case 73: mouse=0x40; break;
        case 79: mouse=0x80; break; case 81: mouse=0x100; break;
        case 78: mouse=0x10; break; default: break;
    }
    if ((s->modifiers & 0x0800u) && !(byte & 128u) && mouse) {
        s->mouseDirections |= (uint16_t)mouse;
        handled = 1;
    }
    if (!handled) {
        switch (byte) {
            case 42: s->modifiers |= 0x8000u; break;
            case 54: s->modifiers |= 0x4000u; break;
            case 29: s->modifiers |= 0x0400u; break;
            case 56: s->modifiers |= 0x0800u; break;
            case 170: s->modifiers &= 0x7fffu; break;
            case 182: s->modifiers &= 0xbfffu; break;
            case 157: s->modifiers &= 0xfbffu; break;
            case 184: s->modifiers &= 0xf7ffu; break;
            case 200: case 203: case 205: case 208: case 199:
            case 201: case 207: case 209: case 206:
                s->mouseDirections &= (uint16_t)~mouse; break;
            default:
                if (!(byte & 128u)) {
                    if (byte == 59u) {
                        if (s->mouseSpeedIndex) --s->mouseSpeedIndex;
                    } else if (byte == 60u) {
                        if (s->mouseSpeedIndex < 7u) ++s->mouseSpeedIndex;
                    } else if (sourceRing && !(s->down[scan >> 4] & mask) && s->count < 10u) {
                        s->ring[s->writeIndex] = (uint16_t)(byte | (s->modifiers & 0x1effu));
                        s->writeIndex = (s->writeIndex + 1u) % 10u;
                        ++s->count;
                    }
                }
                break;
        }
        if (byte & 128u) s->down[scan >> 4] &= (uint16_t)~mask;
        else s->down[scan >> 4] |= (uint16_t)mask;
        if (s->modifiers & 0xc000u) s->modifiers |= 0x0200u;
        else s->modifiers &= 0xfdffu;
    }
    s->mouseMask = (uint16_t)((s->mouseDirections & 0x61u ? 1u : 0u) |
        (s->mouseDirections & 0x182u ? 2u : 0u) |
        (s->mouseDirections & 0x148u ? 8u : 0u) |
        (s->mouseDirections & 0xa4u ? 4u : 0u) |
        (s->mouseDirections & 0x10u ? 16u : 0u));
    s->modifiers &= 0xefffu;
}
/* Explicit host UI owns its physical events without later source replay.
 * Only ring admission differs; every original driver bit/projection changes. */
static inline void DM1RawKeyboard_BytePc34(DM1RawKeyboardPc34_Compat *s, unsigned byte)
{
    DM1RawKeyboard_ByteForOwnerPc34(s, byte, 1);
}
/* SDL2/3 scancodes use USB usage identities. This explicit bounded map is
 * independent of layout/keycode and repeat flags. Right Alt/Ctrl, GUI,
 * international and Pause/PrintScreen sequences remain unsupported. */
static inline unsigned DM1RawKeyboard_Set1ForUsbPc34(unsigned usb)
{
    static const unsigned char letters[26] = {
        30,48,46,32,18,33,34,35,23,36,37,38,50,49,24,25,16,19,31,20,22,47,17,45,21,44
    };
    static const unsigned char punctuation[17] = {
        28,1,14,15,57,12,13,26,27,43,0,39,40,41,51,52,53
    };
    if (usb >= 4u && usb <= 29u) return letters[usb-4u];
    if (usb >= 30u && usb <= 38u) return usb-28u;
    if (usb == 39u) return 11;
    if (usb >= 40u && usb <= 56u) return punctuation[usb-40u];
    if (usb == 57u) return 58;
    if (usb >= 58u && usb <= 67u) return usb+1u;
    if (usb == 68u || usb == 69u) return usb+19u;
    switch (usb) {
        case 225: return 42; case 229: return 54;
        case 224: return 29; case 226: return 56;
        case 79: return 0x100u|77u; case 80: return 0x100u|75u;
        case 81: return 0x100u|80u; case 82: return 0x100u|72u;
        case 73: return 0x100u|82u; case 74: return 0x100u|71u;
        case 75: return 0x100u|73u; case 76: return 0x100u|83u;
        case 77: return 0x100u|79u; case 78: return 0x100u|81u;
        case 71: return 70; case 83: return 69;
        case 84: return 0x100u|53u; case 85: return 55;
        case 86: return 74; case 87: return 78;
        case 88: return 0x100u|28u;
        case 89: return 79; case 90: return 80; case 91: return 81;
        case 92: return 75; case 93: return 76; case 94: return 77;
        case 95: return 71; case 96: return 72; case 97: return 73;
        case 98: return 82; case 99: return 83;
        default: return 0;
    }
}
static inline int DM1RawKeyboard_UsbForOwnerPc34(
    DM1RawKeyboardPc34_Compat *s, unsigned usb, int down, int sourceRing)
{
    unsigned scan = DM1RawKeyboard_Set1ForUsbPc34(usb);
    if (!scan || !s || (down != 0 && down != 1)) return 0;
    if (scan & 0x100u) DM1RawKeyboard_ByteForOwnerPc34(s, 224, sourceRing);
    DM1RawKeyboard_ByteForOwnerPc34(s, (scan & 127u) | (down ? 0u : 128u), sourceRing);
    return 1;
}
static inline int DM1RawKeyboard_UsbPc34(DM1RawKeyboardPc34_Compat *s, unsigned usb, int down)
{
    return DM1RawKeyboard_UsbForOwnerPc34(s, usb, down, 1);
}
#endif
