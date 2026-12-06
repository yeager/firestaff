# Partial-death HP compaction

ReDMCSB `GROUP.C` F0190:831–905 shifts HP words from the killed member
through `Count-1`. It preserves the old last HP word. `Count` is the last
live index, so that word becomes unused after decrementing Count.
F0191:964–969 and the projectile/melee callers pass damage to F0190 without
first clearing Health. Whole-group deletion is a separate F0189 operation.

Firestaff's F0738 helper cleared the killed HP word before shifting. When
the last member died in a multi-creature group, this changed the unused tail
to zero. Move that clear into the existing final-member branch. The partial
branch now preserves physical HP outside the copied range. Existing final
kill behavior and the separate moving/fall owner are outside this change.

## Evidence

A bounded local execution of original English PC34 FIRES instructions covers
72 partial-compaction cases: Count 1–3, every killed index, distinct four-word
HP patterns, party-map presence/absence, exact lethal damage and overkill.
The original lethal entry performs no HP write; the compaction stores only
the copied range and preserves the old tail. The proof executes fragments,
not the whole original function or game. Original executable bytes remain
local in RAM and are not included here.

The authentic-media UM campaign replay reaches an actual partial Worm death
at tick 28144. A read-only debugger replay matches all 14,154 ordinary log
lines. Its chronological F0191 transaction starts at HP 48/26/157/155 and
kills index 1 with damage 28. Two Round drops, their optional/placement RNG,
first-free JUNK allocation, source cell 2 and unique floor owners pass the
source oracle. Later index 0 damage changes HP 48 to 20. The old implementation
ends at 20/0/157/155; source compaction requires 20/26/157/155.

Release and strict ASan/UBSan library tests distinguish this mismatch:
42 checks pass with the correction; the old helper fails six exact/overkill
last-slot cases. Nonlethal, final-kill and invalid-index controls pass.
The existing GRP-02 damage, group split, split sequence and throw/shoot
regressions pass in both modes. CMake configuration registers the new test
only with BUILD_TESTING enabled. These checks do not prove complete campaign
or edition parity.

The corrected authentic-media replay reaches the same partial death at
T28144 with HP 20/26/157/155. All 14,154 ordinary log lines match the corrected
ASan/UBSan replay and read-only debugger replay. Compared with the old
normal trace, only the logged typed/raw HP-tail value changes. The independent
off-party F0191 oracle verifies all four HP words, the two food drops and
six chronological RNG calls, including the later survivor damage. Its final
captured boundary is the completed damage fanout; no additional player/timer
step is accepted after the first-death stop. This verifies the named native
transaction, not original-executable lockstep or the rest of the campaign.
