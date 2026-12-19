#include <stdio.h>
#include <string.h>
#include "../src/engine/m11_csb_dialog_version.h"

int main(void)
{
    static const struct {
        CSB_V1_VariantId id;
        const char *version;
    } cases[] = {
        {CSB_V1_VARIANT_ST20_EN, "V2.0"},
        {CSB_V1_VARIANT_ST21_EN, "V2.1"},
        {CSB_V1_VARIANT_AMIGA31_EN, "V3.1"},
        {CSB_V1_VARIANT_AMIGA31_MULTI, "V3.1"},
        {CSB_V1_VARIANT_FMTOWNS_EN, "V3.1"},
        {CSB_V1_VARIANT_FMTOWNS_JA, "V3.1"},
        {CSB_V1_VARIANT_AMIGA35_EN, "V3.5"},
        {CSB_V1_VARIANT_AMIGA35_MULTI, "V3.5"},
        {CSB_V1_VARIANT_REFERENCE_I34_EN, "V3.4"},
        {CSB_V1_VARIANT_REFERENCE_I34_MULTI, "V3.4"}
    };
    size_t i;
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        const char *actual = m11_csb_dialog_version(cases[i].id);
        if (!actual || strcmp(actual, cases[i].version)) {
            fprintf(stderr, "CSB variant %d: expected %s, got %s\n",
                    (int)cases[i].id, cases[i].version, actual ? actual : "(none)");
            return 1;
        }
    }
    if (m11_csb_dialog_version(CSB_V1_VARIANT_UNKNOWN)) return 1;
    return 0;
}
