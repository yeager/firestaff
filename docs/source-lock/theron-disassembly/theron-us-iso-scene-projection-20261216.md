# US ISO scene records and initial pose

The complete US ISO has MD5 `ceb02343868f80cec899e9b239aff2da`
and SHA-256 `8584f174d776cc9b6f14d3620a0648d3911b1dabf7fec33bb3dd7e773ed297b7`.
Its 6,596,608 bytes match the authenticated US MODE1/2352 BIN's
2048-byte user-data sectors after the first 225 sectors. The optional
`FIRESTAFF_THERON_TRACK02_US_ISO` source test checks the whole-file
identity and this projection against `FIRESTAFF_THERON_TRACK02_RAW`.

The US scene reader retains the same source records and instruction
checks for either identity. ISO reads subtract the 225-sector prefix
from the US user-data coordinates. No raw sectors are fabricated.
The source test compares complete snapshots and eight supported direct
bounds results between the BIN and ISO. The other nine type-2 records
remain unavailable under the existing bounded decoder.

The US initializer and first Akutuba teleporter are described in
`theron-us-start-initializer-route-20261216.md`. The ISO projection
uses those same authenticated source bytes and the existing
coordinate resolver. The native test checks the resulting (2,3,1)
pose and the initial ground-reference scene bounds.

This supports US ISO scene-record snapshots and the bounded direct
startup route. It does not establish a captured US startup execution,
full US ISO rendering assets, live scene ownership or gameplay parity.
