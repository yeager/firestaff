# Theron live scene descriptor lookup

The successful $502F/$5034 path calls $4FC2 with X/Y, saves the
returned reference handle to $36/$37, and then enters $5142. The
caller can pass the handle from this projection to the scene pose loop.

The $4FB2/$4FBB bounds checks reject negative coordinates and compare
against $2D/$2E. $4FC2 requires bit 4 of the selected live column byte.
It starts with the word at $34+2*X and counts bit 4 in preceding rows.
$503B doubles that ordinal and reads the word at $705D+2*ordinal in JP
or $7031+2*ordinal in US, mapped through $00+$0C. The helper requires
the entire reference word to fit in MPR3. The $453A/$4578 frame restores
the temporary $B9–$BB writes. The caller retains the other scratch state.

The caller supplies the live column and prefix associated with X,
the active bounds and the live bank view. It owns the mapping and
source identity of those inputs. The helper does not establish a
tile trigger, perform $5142, or mutate live memory. Unsupported
coordinates, missing flags and unavailable views leave the output
unchanged.

The source reader checks the regional instruction spans on authenticated
Track 02 media. Tests derive columns and reference words from the
original first-dungeon data for both regions and both containers.
