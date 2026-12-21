#ifndef THERON_V1_STARTUP_LIVE_JP_FAR_H
#define THERON_V1_STARTUP_LIVE_JP_FAR_H
/* The live JP display's nested glyph retains this frame across the
 * $45DD gateway. Saved register and mapper bytes remain opaque. */
static bool live_jp_return_host_frame(const TheronV1HostCpuIrqBus *b)
{
    static const uint8_t outer[]={0x77,0x45,0x5c,0xd1,0x77,0x45,0x21,0x46,
      0x6a,0x30,0xdb,0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,
      0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
    if(b->peek(b->context,0x4036)!=0x4a) return false;
    for(unsigned i=0;i<sizeof outer;i++)
      if(b->peek(b->context,(uint16_t)(0x21e4u+i))!=outer[i]) return false;
    return b->peek(b->context,0x21d5)==0x2e &&
      b->peek(b->context,0x21d6)==0xa1 && b->peek(b->context,0x21d9)==0xaa &&
      b->peek(b->context,0x21da)==0xa4 && b->peek(b->context,0x21dc)==0x54 &&
      b->peek(b->context,0x21dd)==0x5e &&
      b->peek(b->context,0x5de9)==0x20 && b->peek(b->context,0x5dea)==0xdd &&
      b->peek(b->context,0x5deb)==0x45 && b->peek(b->context,0x5dec)==0x2c &&
      b->peek(b->context,0x5ded)==0xba &&
      b->peek(b->context,0xa415)==0x20 && b->peek(b->context,0xa416)==0xe6 &&
      b->peek(b->context,0xa417)==0x5d;
}

/* The mapper's RTS consumes the $A417 return. The popped slots may
 * subsequently be reused by an interrupt. */
static bool live_jp_far_host_frame(const TheronV1HostCpuIrqBus *b)
{
    return live_jp_return_host_frame(b) &&
      b->peek(b->context,0x21d3)==0x17 && b->peek(b->context,0x21d4)==0xa4;
}

#endif
