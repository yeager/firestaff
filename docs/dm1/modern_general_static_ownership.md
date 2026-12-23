# PC34 Modern static source ownership

`FIRESTAFF_DM1_MODERN_GENERAL_STATIC_OWNERSHIP=1` opts the original PC34
viewport into a frame-local static owner page beyond the earlier named poses.
The page starts with F0098 floor and ceiling pixels and follows the actual
F0128/F0104 wall blits, including their source transparency and clipping.
Authenticated floor-item draw receipts clear static ownership for opaque item
pixels on any PC34 map. The original, narrower opt-in flag remains available.

This owner page covers static surfaces only. The copy call rejects frames with
inscription or wall-sensor draw receipts until those raster passes have precise
ownership masks. Creature, projectile and other dynamic material binding is a
separate renderer responsibility; this page does not claim their source pixels.
Missing PC34 assets or unsupported editions leave the page unavailable.

A local original-media test boots the English DOS PC3.4 archive and uses two
public right turns. It checks wall, floor and ceiling classes on the first two
poses, a changed owner page after the first turn, and rejection of the third
pose when an original wall-sensor draw appears. The existing authentic chest,
scroll and Green Gem test still passes with the new flag absent. This is
incremental static coverage, not full Modern visual parity.
