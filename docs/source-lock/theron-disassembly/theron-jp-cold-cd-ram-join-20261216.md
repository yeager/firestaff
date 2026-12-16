# Cold JP CD-RAM write provenance

The isolated cold JP replay joined every write to banks $72–$78 with
the preceding System Card CD data read. The writer was $EA9C
(`STA ($FA),Y`) and the preceding read was $EA99
(`LDA $1808`). All 57,344 offsets were written once, with 8,192
bytes per bank. Each value and within-sector offset matched the
original Track 02 user data.

The observed track start was LBA 3738. Bank $72 started at LBA 3813,
and subsequent banks started four sectors apart through bank $78 at
LBA 3837. The private raw Track 02 BIN contains a 224-sector prefix
before the extracted ISO. For this capture, the raw user-data sector
is `lba - track_start + 224`. The corresponding raw user-data byte
offset is `$81800 + (bank - $68) * $2000 + offset`. Raw sector
payload begins 16 bytes into each 2,352-byte sector.

The original JP BIN MD5 is `b7afb338ad31be1025b53f9aff12d73a`.
The private complete trace SHA-256 is
`13ae01774566c17dfb96c886f00d36e206bc664b1fa2832caca09fa4a78192af`.
The System Card file SHA-256 is
`df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1`.
The raw user projection also matched all 6,596,608 bytes of the
extracted ISO, whose SHA-256 is
`9af44aa835cc34c06904a7fa09aa21e38df2d92e2577fa112e66b6f1daeab4d5`.

The private trace was emitted by an isolated instrumented Mednafen
PCE Fast replay. Its CD-port hook retained the last valid data
origin, including LBA and user-data offset. Its CD-RAM write hook
logged only $EA9C writes to banks $72–$78, with the physical bank,
bank offset, written value, retained CD origin and track start.
The text row format is
`bank=72 offset=0000 value=ff lba=3813 user=0 track_start=3738 valid=1`.
The verifier checks all rows, unique complete coverage and exact
original bytes. The trace must come from the stated trusted hook.
The row format alone cannot authenticate its producer or prove the
instruction addresses.

Set `FIRESTAFF_THERON_CD_RAM_JOIN_TRACE` to the private trace and
`FIRESTAFF_THERON_TRACK02_JP_RAW` to the original JP BIN, then run
`python3 tests/test_theron_v1_cold_cd_ram_join.py`. Missing inputs
return status 77. Invalid or incomplete inputs return status 1.

This establishes the cold JP contents at CD write time for these
banks. It does not establish later mutability, other banks, US
execution, or live bitmap dispatch ownership. No original media or
trace is included in the repository.
