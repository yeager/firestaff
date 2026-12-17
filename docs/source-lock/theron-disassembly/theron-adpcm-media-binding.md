# Owned ADPCM media binding

Opening a binding copies the complete Track 02 image and verifies the
copy against its known MD5. The opaque handle owns that immutable copy
until close. No raw image is written to disk. The input must remain
stable during open and can be changed or released after it returns.

The four admitted images have exact sizes. A raw binding owns
8,102,640 bytes for JP or 8,104,992 bytes for US. An ISO binding owns
6,596,608 bytes for either region. Each handle also has a small
allocation header. Failed opens release the copy. Repeated sector
transfers perform no hashing or allocation.

The binding uses the same disc coordinates and bounded payload
windows as the [sector bridge](theron-adpcm-media-sector.md).
Callers own command selection, destination, timing and device state.
A handle can be read concurrently while it remains open, provided
callers synchronize access to any shared device. Closing requires all
reads to have completed.

The test uses authenticated JP/US BIN images from
FIRESTAFF_THERON_TRACK02_JP_RAW and FIRESTAFF_THERON_TRACK02_RAW.
It reconstructs the ISO in memory and verifies its full expected
identity on open. It tests input mutation and release, wrong identities,
sector boundaries and failed-transfer atomicity. It returns 77 when no
images are supplied.
