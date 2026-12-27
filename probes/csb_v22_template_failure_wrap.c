#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
static int fail(const char *name) {
    const char *selected = getenv("CSB_FAIL_TEMPLATE");
    if (selected && strcmp(selected, name) == 0) {
        fprintf(stderr, "Injected CSB %s model failure\n", name);
        return 1;
    }
    return 0;
}
#define WRAP(name, label) \
int __real_##name(float *, size_t, int *); \
int __wrap_##name(float *v, size_t n, int *count) { \
    return fail(label) ? 0 : __real_##name(v, n, count); \
}
WRAP(csb_v22_key_build, "key")
WRAP(csb_v22_coin_build, "coin")
WRAP(csb_v22_waterskin_build, "waterskin")
WRAP(csb_v22_shared_scroll_build, "scroll")
WRAP(csb_v22_wooden_shield_build, "shield")
WRAP(csb_v22_iron_helmet_build, "helmet")
WRAP(csb_v22_boots_build, "boots")
WRAP(csb_v22_mail_aketon_build, "mail")
WRAP(csb_v22_plate_cuirass_build, "plate")
WRAP(csb_v22_plate_gauntlets_build, "gauntlets")
WRAP(csb_v22_plate_greaves_build, "greaves")
WRAP(csb_v22_leather_jerkin_build, "jerkin")
WRAP(csb_v22_closed_helmet_build, "closed-helmet")
WRAP(csb_v22_woven_robe_build, "robe")
WRAP(csb_v22_jeweled_crown_build, "crown")
WRAP(csb_v22_leather_sandals_build, "sandals")
WRAP(csb_v22_upright_boots_build, "upright-boots")
WRAP(csb_v22_golden_halter_build, "halter")
WRAP(csb_v22_boulder_build, "boulder")
WRAP(csb_v22_compass_build, "compass")
WRAP(csb_v22_firestaff_build, "firestaff")
WRAP(csb_v22_torch_build, "torch")
WRAP(csb_v22_torch_lit_build, "lit-torch")
