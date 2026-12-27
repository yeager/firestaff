#include "nexus_v1_scene_vdp1_packet.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>

int main(void)
{
    Nexus_V1_SceneTextureFace face = {{0x12345678,0xabcdef01,0,0xffffffff},0,
                                      {0x1002,0x1234,0x5678,0x9abc,0xdef0}};
    Nexus_V1_SceneVdp1PacketState state = {0x1357,0x2468,0x9876};
    const uint8_t expected[32] = {
        0x10,0x02,0x13,0x57,0x12,0x34,0x56,0x78,0x9a,0xbc,0xde,0xf0,
        0x12,0x34,0x56,0x78,0xab,0xcd,0xef,0x01,0,0,0,0,0xff,0xff,0xff,0xff,
        0x24,0x68,0x98,0x76
    };
    uint8_t output[32], saved[32];
    uint16_t link = 0x1234;
    assert(!nexus_v1_scene_vdp1_link(0x80000, &link) && link == 0x1234);
    assert(!nexus_v1_scene_vdp1_link(0x21, &link) && link == 0x1234);
    assert(nexus_v1_scene_vdp1_link(0x7ffe0, &link) && link == 0xfffc);
    assert(nexus_v1_scene_vdp1_link(0, &link) && link == 0);
    memset(output,0x5a,sizeof(output)); memcpy(saved,output,sizeof(output));
    assert(!nexus_v1_scene_vdp1_packet(&face,&state,output,31));
    assert(!memcmp(output,saved,sizeof(output)));
    face.words.control=0x8002;
    assert(!nexus_v1_scene_vdp1_packet(&face,&state,output,32));
    assert(!memcmp(output,saved,sizeof(output)));
    face.words.control=0x1002;
    assert(nexus_v1_scene_vdp1_packet(&face,&state,output,32));
    assert(!memcmp(output,expected,sizeof(output)));
    {
        Nexus_V1_SceneTextureFace decoded;
        Nexus_V1_SceneVdp1PacketState fields;
        assert(nexus_v1_scene_vdp1_packet_decode(output, sizeof(output), 42, &decoded, &fields));
        assert(decoded.descriptor_index == 42 && !memcmp(decoded.corners, face.corners, sizeof(face.corners)));
        assert(nexus_v1_scene_vdp1_packet(&decoded, &fields, saved, sizeof(saved)));
        assert(!memcmp(saved, expected, sizeof(saved)));
        assert(!nexus_v1_scene_vdp1_packet_decode(output, sizeof(output), 0x800, &decoded, &fields));
        assert(!nexus_v1_scene_vdp1_packet_decode(output, 31, 42, &decoded, &fields));
        output[0] |= 0x80;
        assert(!nexus_v1_scene_vdp1_packet_decode(output, sizeof(output), 42, &decoded, &fields));
        assert(nexus_v1_scene_vdp1_packet(&decoded, &fields, output, sizeof(output)));
        assert(!memcmp(output, expected, sizeof(output)));
    }
    return 0;
}
