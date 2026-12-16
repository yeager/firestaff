# Live map projection for the first eight $A000 calls

The $A097 source calls $A000 at $A0C6, $A0CE, $A0D6, $A0DE, $A0E6, $A0FB, $A116 and $A137
in JP and US. The first five following STX instructions store to $2702,
$2703, $2704, $2706 and $2705 respectively. The tail owner handles
conditional writes after the fifth through seventh returns. The eighth
call remains pending after its last resume. The authenticated call owner retains
the inline arguments and order. The $A000 projection uses the camera
transform and $50F1's map-byte result, returning its high three bits in X.

The world adapter takes the pending call owner and the current world
at each call. It supplies the party coordinates and direction, loaded
level dimensions, and the Track 02 runtime map-byte reader. That reader
includes only the world model's validated pit and fake-wall bit overlays.
Out-of-range targets return zero through the existing $A000 projection.
The source owner retains the authenticated media identity and the caller
must supply the identity of the media used to load the world. The adapter also checks the world’s authenticated Track 02 source receipt against that identity. The adapter
rejects mismatched identities and invalid world or call state.

This projects target, tile and returned X only. The caller must model
$A000 scratch writes, interrupt interleavings, and the $A097 return
handling. The eighth return and subsequent branches remain caller-owned. It does not establish a complete live RAM or bank mapping.
The world-to-source pose correspondence depends on the world owner
maintaining the authenticated party pose. No rendering or timing is
implied.

The optional C test loads authentic JP and US BIN and ISO media through
the startup loader. It checks all eight pending calls across the loaded
map and all four facings, compares target and return values, checks the
ordered stores, and rejects invalid state. Its separate overlay case
temporarily modifies a tile as a format-only fixture and restores it.
Set any of FIRESTAFF_THERON_TRACK02_JP_RAW,
FIRESTAFF_THERON_TRACK02_JP_ISO, FIRESTAFF_THERON_TRACK02_RAW or
FIRESTAFF_THERON_TRACK02_US_ISO to run it. With none staged it exits 77.
