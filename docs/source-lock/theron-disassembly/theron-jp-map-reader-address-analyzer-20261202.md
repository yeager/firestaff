# JP map-reader address analyzer (2026-12-02)

## Purpose and evidence boundary

[`analyze_theron_jp_map_reader_addresses.py`](../../../scripts/analyze_theron_jp_map_reader_addresses.py)
authenticates the Japanese Rev. 1 Track 02 BIN by its known size and MD5,
parses the Akutuba dimensions from the source descriptor, derives each
column-major map-array span, and classifies `map_array_read` logical addresses
from an existing PCE Fast movement-context trace. It emits candidate map
number, dimensions, and array offsets only. It does not assign an active map,
party pose, tile meaning, collision behavior, or renderer mapping.

The source identity, descriptor/table offsets, array starts, and address
conversion are recorded in the [JP source-sector report](theron-jp-akutuba-map-source-sector-20261101.md)
and [map-index reader analysis](theron-jp-akutuba-map-index-reader-20261101.md).
The r17–r19 observations establish two distinct code paths: caller-filtered
`$50EC → $44E7` reads into Map 0 and `$AE66` reads into Map 3. This analyzer
checks only the data-address-to-source-span relationship; it does not add
missing caller, selector, or pose provenance.

## Invocation

```sh
python3 scripts/analyze_theron_jp_map_reader_addresses.py \
  "$FIRESTAFF_THERON_TRACK02_BIN" \
  "$TRACE_R17" "$TRACE_R18" "$TRACE_R19"
```

The input BIN must be the authentic Japanese Rev. 1 Track 02 image. The tool
rejects a size or hash mismatch and does not create or modify game data. Each
trace argument is a read-only reference log. The output lists source-derived
dimensions and candidate address counts and ends with the evidence boundary.

## Follow-up

The next trace should capture `$AE66`'s PCE Fast stack-mapped return address,
source-map its caller, and follow the reads and uses of `$AEC0-$AEC2` in shared
event order. Join those observations to an independently source-bound active
selector and party pose before calling any read a pose-bound tile consumer.
Keep the save-state result separate from cold CD-to-RAM loader evidence.
