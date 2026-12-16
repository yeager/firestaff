# Theron initial palette bank ownership

The JP cold CD-RAM join and `theron_v1_bitmap_initial_banks_read`
authenticate Track 02 and retain the initial physical banks $72–$78.
The display palette routines map MPR3 to $00+$0E. For the cold
mapping with $00=$68 this selects physical bank $76. The
`theron_v1_scene_palette_initial_bank_init` bridge requires the
exact same JP BIN or ISO identity as the retained source and copies
the complete $76 bank into caller-owned mutable storage. It rejects
US identities and mismatched representations. The palette owner
must separately authenticate the regional source against the same
media identity.

The view borrows the caller's storage. Keep it alive and stationary
until all views have been discarded. Later writes to the mutable
bank are visible to palette consumers and leave the initial CD snapshot
unchanged. Reinitialization invalidates prior views. The bridge does
not establish when the game selects a palette, the current bank base,
or whether cold contents remain valid at a later point. The caller
must supply the correct live mapping and track subsequent writes.
Bank $74 and other live banks remain caller-owned. No US cold bank
assignment is inferred.
