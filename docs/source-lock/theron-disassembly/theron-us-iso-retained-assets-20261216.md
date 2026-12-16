# US ISO retained scene assets

The authenticated US ISO has MD5 `ceb02343868f80cec899e9b239aff2da`
and SHA-256 `8584f174d776cc9b6f14d3620a0648d3911b1dabf7fec33bb3dd7e773ed297b7`.
Its complete user-data stream equals the authenticated US MODE1/2352
BIN after the 225-sector prefix. The ISO coordinate adapter subtracts
that prefix before copying bytes. It never synthesizes raw sectors.

The initial commands, stage bands, draw dispatch, neighbors and surface
table use the existing US BIN source addresses and instruction checks.
The complete ISO identity is checked before any data is published.
The compact font uses the US BIN user-data address as well. Boot retains
these bounded copies before releasing the source image.

The optional test uses `FIRESTAFF_THERON_TRACK02_RAW` and
`FIRESTAFF_THERON_TRACK02_US_ISO`. It checks the complete projection,
compares each retained scene structure and font rows, and verifies
rejection of changed or misidentified media without altering outputs.

These copies describe source assets. They do not establish live scene
selection, palette ownership, a complete rendered frame or gameplay parity.
