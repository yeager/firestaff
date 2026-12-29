/* F0115 source graphic selection for catalog comparisons. */
#include "csb_v1_viewport_pc34_compat.h"
#include <string.h>
static int object_reference(const char *name, int variant, int *type, int *subtype, int *graphic)
{
    if (!strncmp(name,"distant_",8)) name+=8;
    if (!strcmp(name,"chest") || !strcmp(name,"shared_chest")) {
        *type=9; *subtype=0; *graphic=498; return 1;
    }
    if (!strcmp(name,"food") || !strcmp(name,"shared_food") ||
        !strcmp(name,"gem") || !strcmp(name,"shared_gem") || !strcmp(name,"f31_coin")) {
        *type=10; *subtype=variant;
        *graphic=csb_v1_viewport_f0115_first_object_native_graphic_pc34(*type,*subtype);
        return *graphic>0;
    }
    if (!strcmp(name,"amulet")) { *type=10; *subtype=2; *graphic=514; return 1; }
    if (!strcmp(name,"arrow")) { *type=5; *subtype=27; *graphic=515; return 1; }
    if (!strcmp(name,"ashes")) { *type=10; *subtype=4; *graphic=539; return 1; }
    if (!strcmp(name,"axe")) { *type=5; *subtype=18; *graphic=512; return 1; }
    if (!strcmp(name,"blue_box")) { *type=10; *subtype=42; *graphic=578; return 1; }
    if (!strcmp(name,"bones")) { *type=10; *subtype=5; *graphic=540; return 1; }
    if (!strcmp(name,"boots")) { *type=6; *subtype=18; *graphic=528; return 1; }
    if (!strcmp(name,"boulder")) { *type=10; *subtype=25; *graphic=575; return 1; }
    if (!strcmp(name,"bow")) { *type=5; *subtype=25; *graphic=513; return 1; }
    if (!strcmp(name,"choker")) { *type=10; *subtype=48; *graphic=574; return 1; }
    if (!strcmp(name,"closed_helmet")) { *type=6; *subtype=38; *graphic=551; return 1; }
    if (!strcmp(name,"compass")) { *type=10; *subtype=0; *graphic=533; return 1; }
    if (!strcmp(name,"complete_staff")) { *type=5; *subtype=45; *graphic=581; return 1; }
    if (!strcmp(name,"corbum")) { *type=10; *subtype=47; *graphic=573; return 1; }
    if (!strcmp(name,"crossbow")) { *type=5; *subtype=26; *graphic=544; return 1; }
    if (!strcmp(name,"dagger")) { *type=5; *subtype=8; *graphic=516; return 1; }
    if (!strcmp(name,"dart")) { *type=5; *subtype=31; *graphic=547; return 1; }
    if (!strcmp(name,"dawn_mirror")) { *type=10; *subtype=44; *graphic=563; return 1; }
    if (!strcmp(name,"arrow")) { *type=5; *subtype=27; *graphic=515; return 1; }
    if (!strcmp(name,"ashes")) { *type=10; *subtype=4; *graphic=539; return 1; }
    if (!strcmp(name,"axe")) { *type=5; *subtype=18; *graphic=512; return 1; }
    if (!strcmp(name,"bones")) { *type=10; *subtype=5; *graphic=540; return 1; }
    if (!strcmp(name,"bow")) { *type=5; *subtype=25; *graphic=513; return 1; }
    if (!strcmp(name,"choker")) { *type=10; *subtype=48; *graphic=574; return 1; }
    if (!strcmp(name,"corbum")) { *type=10; *subtype=47; *graphic=573; return 1; }
    if (!strcmp(name,"crossbow")) { *type=5; *subtype=26; *graphic=544; return 1; }
    if (!strcmp(name,"dagger")) { *type=5; *subtype=8; *graphic=516; return 1; }
    if (!strcmp(name,"dart")) { *type=5; *subtype=31; *graphic=547; return 1; }
    if (!strcmp(name,"dawn_mirror")) { *type=10; *subtype=44; *graphic=563; return 1; }
    if (!strcmp(name,"dragon_spit")) { *type=5; *subtype=41; *graphic=531; return 1; }
    if (!strcmp(name,"flamitt")) { *type=5; *subtype=3; *graphic=536; return 1; }
    if (!strcmp(name,"horn")) { *type=5; *subtype=43; *graphic=564; return 1; }
    if (!strcmp(name,"lock_picks")) { *type=10; *subtype=49; *graphic=576; return 1; }
    if (!strcmp(name,"moonstone")) { *type=10; *subtype=39; *graphic=557; return 1; }
    if (!strcmp(name,"pendant")) { *type=10; *subtype=40; *graphic=558; return 1; }
    if (!strcmp(name,"rock")) { *type=5; *subtype=30; *graphic=546; return 1; }
    if (!strcmp(name,"rope")) { *type=10; *subtype=45; *graphic=571; return 1; }
    if (!strcmp(name,"round_potion")) { *type=8; *subtype=0; *graphic=566; return 1; }
    if (!strcmp(name,"sceptre")) { *type=5; *subtype=42; *graphic=529; return 1; }
    if (!strcmp(name,"serpent_staff")) { *type=5; *subtype=40; *graphic=550; return 1; }
    if (!strcmp(name,"slayer")) { *type=5; *subtype=28; *graphic=545; return 1; }
    if (!strcmp(name,"staff")) { *type=5; *subtype=4; *graphic=510; return 1; }
    if (!strcmp(name,"stick")) { *type=5; *subtype=33; *graphic=549; return 1; }
    if (!strcmp(name,"stone_club")) { *type=5; *subtype=24; *graphic=543; return 1; }
    if (!strcmp(name,"sword")) { *type=5; *subtype=5; *graphic=511; return 1; }
    if (!strcmp(name,"throwing_star")) { *type=5; *subtype=32; *graphic=548; return 1; }
    if (!strcmp(name,"vorpal_blade")) { *type=5; *subtype=16; *graphic=541; return 1; }
    if (!strcmp(name,"waterskin")) { *type=10; *subtype=1; *graphic=505; return 1; }
    if (!strcmp(name,"wood_club")) { *type=5; *subtype=23; *graphic=542; return 1; }
    if (!strcmp(name,"dragon_spit")) { *type=5; *subtype=41; *graphic=531; return 1; }
    if (!strcmp(name,"f31_flask")) { *type=8; *subtype=6; *graphic=501; return 1; }
    if (!strcmp(name,"f31_waterskin")) { *type=10; *subtype=1; *graphic=505; return 1; }
    if (!strcmp(name,"firestaff")) { *type=5; *subtype=7; *graphic=538; return 1; }
    if (!strcmp(name,"flamitt")) { *type=5; *subtype=3; *graphic=536; return 1; }
    if (!strcmp(name,"golden_halter")) { *type=6; *subtype=57; *graphic=583; return 1; }
    if (!strcmp(name,"green_box")) { *type=10; *subtype=43; *graphic=562; return 1; }
    if (!strcmp(name,"horn")) { *type=5; *subtype=43; *graphic=564; return 1; }
    if (!strcmp(name,"iron_helmet")) { *type=6; *subtype=25; *graphic=508; return 1; }
    if (!strcmp(name,"jeweled_crown")) { *type=6; *subtype=23; *graphic=552; return 1; }
    if (!strcmp(name,"key")) { *type=10; *subtype=9; *graphic=517; return 1; }
    if (!strcmp(name,"leather_jerkin")) { *type=6; *subtype=0; *graphic=522; return 1; }
    if (!strcmp(name,"leather_sandals")) { *type=6; *subtype=3; *graphic=554; return 1; }
    if (!strcmp(name,"lock_picks")) { *type=10; *subtype=49; *graphic=576; return 1; }
    if (!strcmp(name,"mace")) { *type=5; *subtype=20; *graphic=520; return 1; }
    if (!strcmp(name,"magnifier")) { *type=10; *subtype=50; *graphic=577; return 1; }
    if (!strcmp(name,"mail_aketon")) { *type=6; *subtype=32; *graphic=518; return 1; }
    if (!strcmp(name,"moonstone")) { *type=10; *subtype=39; *graphic=557; return 1; }
    if (!strcmp(name,"morningstar")) { *type=5; *subtype=22; *graphic=532; return 1; }
    if (!strcmp(name,"pendant")) { *type=10; *subtype=40; *graphic=558; return 1; }
    if (!strcmp(name,"plate_cuirass")) { *type=6; *subtype=39; *graphic=519; return 1; }
    if (!strcmp(name,"plate_gauntlets")) { *type=6; *subtype=40; *graphic=521; return 1; }
    if (!strcmp(name,"plate_greaves")) { *type=6; *subtype=41; *graphic=555; return 1; }
    if (!strcmp(name,"rabbit_foot")) { *type=10; *subtype=46; *graphic=572; return 1; }
    if (!strcmp(name,"ring")) { *type=5; *subtype=0; *graphic=537; return 1; }
    if (!strcmp(name,"rock")) { *type=5; *subtype=30; *graphic=546; return 1; }
    if (!strcmp(name,"rope")) { *type=10; *subtype=45; *graphic=571; return 1; }
    if (!strcmp(name,"round_shield")) { *type=6; *subtype=28; *graphic=553; return 1; }
    if (!strcmp(name,"sceptre")) { *type=5; *subtype=42; *graphic=529; return 1; }
    if (!strcmp(name,"serpent_staff")) { *type=5; *subtype=40; *graphic=550; return 1; }
    if (!strcmp(name,"shared_round_potion")) { *type=8; *subtype=0; *graphic=566; return 1; }
    if (!strcmp(name,"shared_scroll")) { *type=7; *subtype=0; *graphic=500; return 1; }
    if (!strcmp(name,"slayer")) { *type=5; *subtype=28; *graphic=545; return 1; }
    if (!strcmp(name,"staff")) { *type=5; *subtype=4; *graphic=510; return 1; }
    if (!strcmp(name,"stick")) { *type=5; *subtype=33; *graphic=549; return 1; }
    if (!strcmp(name,"stone_club")) { *type=5; *subtype=24; *graphic=543; return 1; }
    if (!strcmp(name,"sword")) { *type=5; *subtype=5; *graphic=511; return 1; }
    if (!strcmp(name,"throwing_star")) { *type=5; *subtype=32; *graphic=548; return 1; }
    if (!strcmp(name,"torch")) { *type=5; *subtype=2; *graphic=534; return 1; }
    if (!strcmp(name,"torch_lit")) { *type=5; *subtype=2; *graphic=534; return 1; }
    if (!strcmp(name,"upright_boots")) { *type=6; *subtype=56; *graphic=580; return 1; }
    if (!strcmp(name,"vorpal_blade")) { *type=5; *subtype=16; *graphic=541; return 1; }
    if (!strcmp(name,"wand")) { *type=5; *subtype=35; *graphic=530; return 1; }
    if (!strcmp(name,"wood_club")) { *type=5; *subtype=23; *graphic=542; return 1; }
    if (!strcmp(name,"wooden_shield")) { *type=6; *subtype=30; *graphic=509; return 1; }
    if (!strcmp(name,"woven_robe")) { *type=6; *subtype=5; *graphic=523; return 1; }
    return 0;
}
