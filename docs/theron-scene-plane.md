# Theron direct plane cursor

The $CBF9 routine called by the $CB5A direct renderer scans four encoded
records for the A=$04 entry. It maps the $C1 bank and successor through
MPR3/MPR4, reads the live ($BE),Y stream and the $C547 table, updates
$9E, $BE/$BF and $C0, and returns to $CB81. Its source contains no VDC
writes. The later $CC9B path owns the row rendering.

After a PLANE result from direct_begin or direct_plane_return, call
theron_v1_scene_plane_execute with the same live bus and immediate MPR
callback. Then pass the returned PC to direct_plane_return. The result
reports A/X/Y and carry. The source return has X=0 and Z=1; CPU stack,
other flags, interrupts and timing remain caller-owned. Binary arithmetic
and MPR6=$69 are required.

The source reader checks the regional instruction bytes and mapper against
authenticated media. Tests exercise real JP/US stream bytes, controlled
page rollover, carry propagation, and rejected input using BIN and ISO
images. The routine models only the A=$04 entry used by direct dispatch.
