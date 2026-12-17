# Theron directional shadow display continuation

The authenticated JP $D5C1–$D615 and US $D5CF–$D623 routines
inspect the sprite Y shadow and its low flag bit. The $6F–$CF
range clamps Y, clears flags, masks the live pad latch with $A0,
and calls $D60F/$D61D. That helper clears $2912 and calls
$D2F9/$D307. On return the routine checks the live $290D before
continuing to the X bounds. A low or wrapped X clamps to $2E and
calls the same helper. The $B6–$E1 range clamps to $B6 without it.

The display projection shares the live IRQ pad and sprite shadows
and requires the outstanding mode-zero continuation. The caller
owns the actual $D312 subroutine reached by $D2F9, including nested
calls and memory changes. The refresh continuation saves the old
mode and compares the two live page-3 table values after $D312.
It increments $2922/$2923 only if those values differ. The page-3
mapping and memory are caller-owned at the time of the reads.

The source reader checks authenticated regional instruction spans.
Tests cover the clipping boundaries, live-mode changes, repeated
continuations, table comparisons and counter wrapping with private
JP/US BIN/ISO inputs. The earlier cold trace confirms directional
sprite updates, but does not establish a world-coordinate write or
exercise every clipping branch. No IRQ timing or world movement is
inferred by this projection.
