# Theron JP retained scene records

The snapshot projects the authenticated JP $74 source table entries and
predecodes the three $D55F bounds words for supported type-2 records.
It retains 896 bytes on the tested ABI, with no raw sector or bank buffers.
Initialization checks the same source instructions and cold record as the
media-backed chain bridge. The caller must authenticate the Track 02 MD5.

The four source bases are $753B, $75B7, $774F and $7793 with strides
4, 6, 4 and 8. The projection stops each of the first three spans at
the next base and the fourth at the mapped $8000 boundary. These are
conservative storage limits, not asserted original object counts.
Records whose ASCII bounds cannot be decoded by the bounded source
bridge are marked unavailable. Traversal has a 64-handle limit and
rejects cycles and unsupported entries.

After initialization the runtime accepts a caller-owned $36/$37 handle
and stage offset. Coordinate lookup, stage selection and mutable world
state remain the caller's responsibility. The media-backed bridge
remains available as an independent comparison. US is excluded until
its source table and record mapping are verified.
