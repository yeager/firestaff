# PC34 NW key drop after pursuit

The campaign's pursuit helper may perform real route combat while approaching
the NW Vexirk. If combat retires the carrier, pursuit correctly returns false
because its original group no longer has a location. The caller checked the
key-drop predicate only before pursuit, then short-circuited on that false
return without observing the completed objective.

The caller now rechecks the same existing drop predicate immediately after
pursuit. If it is false, pursuit must still succeed before the original kill
routine runs. The final original floor-key and unique-owner checks remain
mandatory. The generic pursuit helper, staged-entry behavior, early-drop
predicate, resource policy and complete ending oracle are unchanged. No
creature, key, pose, timer or RNG state is installed by this correction.

## Actual original-data witness

A separate unpublished assisted replay used the same local English DOS PC3.4
data as the [map5 witness](dm1_pc34_map5_live_retry_and_stair_boundary.md).

- Before pursuit, carrier74 was alive at map8 `(1,7)`, carrying the original
  Skeleton Key `0x284b`. The key had no floor owner and one total owner.
- After actual paid Fireball combat, pursuit returned 0. The carrier had zero
  HP in all four words, Next=NONE, and no physical, AI or reaction owner.
- At T40781 the same original key was on map8 `(1,6)`, with unchanged native
  subtype/payload and exactly one floor and total owner. The unchanged
  drop predicate returned 1. This is stronger than accepting carrier HP0.
- Ordinary recovery then retained the unique key. The continuation reached
  map9 Zoooom and exited 1 at T45096 in its fixed timed crossing, with real
  feet wounds and exhausted party stamina. It did not reach END.

The replay executable SHA256 was
`52a665eeedb7cf6a395da12a4f25dd22c3a5f968f0eb3c30123b4766dc8c7fda`.
These observations verify the named key endpoint, not complete cast-to-damage
attribution, normal-resource traversal or overall campaign parity.

## Independent public integration check

All 60 test files came from public
`63e46902e7d5faf8bbfbd71ab63e097dfa3d4e2b`, with only
`dm1_pc34_gem_return_ra_stair_real.h` replaced by SHA256
`3d19a57ae9b4ea21f8073fa71dce6caf723a9df2b139403d7b75f5e4ec3b37bd`.
The unchanged public entry compiled and linked as one translation unit with
the genuine recorded flags and library order. All 433 actual dependencies
were checked against public objects or this override; object/member layouts,
all 15 public runtime archives and the generated include remained unchanged.
No game or original media ran on the build host.

The public-entry integration executable SHA256 was
`a511f99a8fcf4bd27cccc6068f98e5310d53ec80003a3d659dd640773fd16b37`.
The assisted surrounding controller remains unpublished. Continue the
[open campaign work](../../TODO-dm1.md).
