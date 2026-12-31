#include "dm1_v1_f0600_f0620_memory_graphics_source_audit_pc34_compat.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    const DM1_V1_F0600F0620SourceAuditPc34 *entries;
    size_t count;
    size_t index;

    entries = dm1_v1_f0600_f0620_source_audit_pc34(&count);
    if (!entries || count != 21u) return 1;
    for (index = 0u; index < count; ++index) {
        const DM1_V1_F0600F0620SourceAuditPc34 *found;
        if (entries[index].symbol_number != 600u + index ||
            !entries[index].raw_source_or_pc34_material_required ||
            /* F0619 has a live margin wrapper; the others are audit-only. */
            entries[index].fail_closed_when_unavailable != (index != 19u) ||
            entries[index].audit_only_no_synthetic_render_or_ui != (index != 19u) ||
            !entries[index].redmcsb_anchor || !entries[index].firestaff_owner) return 1;
        found = dm1_v1_f0600_f0620_source_audit_find_pc34(entries[index].symbol_number);
        if (found != &entries[index]) return 1;
    }
    {
        const DM1_V1_F0600F0620SourceAuditPc34 *f0619 =
            dm1_v1_f0600_f0620_source_audit_find_pc34(619u);
        if (!f0619 || !strstr(f0619->firestaff_owner,
                              "redmcsb_f0619_slot_box_border"))
            return 1;
    }
    if (dm1_v1_f0600_f0620_source_audit_find_pc34(599u) ||
        dm1_v1_f0600_f0620_source_audit_find_pc34(621u) ||
        !strstr(dm1_v1_f0600_f0620_source_audit_evidence_pc34(), "does not render")) return 1;
    puts("PASS: DM1 F0600-F0620 memory/graphics source-owner audit");
    return 0;
}
