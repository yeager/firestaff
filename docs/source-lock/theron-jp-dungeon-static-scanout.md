# Japanese dungeon static scanout reference

The private Mednafen 1.32.1 PCE Fast state `verified-dungeon.mca` has SHA-256
`d9f596eaeee63a88ec2b955b296b8358a08c9b96d310119c5fe48114415c3791`.
The separately captured SDL window screenshot `10-dungeon.png` has SHA-256
`ff932c1fbbc6985c845a7b3ca206f46b52d0de4b35df61d0c97f495ba7f6586d`.
The original JP Track 02 ISO has MD5 `62a39bbf43415c9739c41c2481080a49`.
System Card 3 SHA-256 is
`df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1`.

The state has an empty preview. The test reads its named VDC0 VRAM and SAT,
VCE palette, and CR/BXR/BYR/MWR registers using the existing source-locked
state parser. The native VDC/VCE renderer produces a 320x200 static raster.
Sampling the separately captured 864x696 screenshot at the pixel centers
`round(26 + 2.53*(x+0.5)), round(56 + 3*(y+0.5))` matches all 64,000
RGB pixels. This mapping is specific to these pinned captures. The source
capture used ordinary input through an isolated PCE Fast session. The
screenshot sequence after the initial view is byte-identical, so it supplies
no evidence of movement. The test does not establish native boot, live timing,
gameplay, or a common capture timestamp. It is a static renderer regression.

Set `FIRESTAFF_THERON_DUNGEON_STATE` and
`FIRESTAFF_THERON_DUNGEON_SCREEN` to the respective operator-owned files.
The optional test requires Pillow and runs with
`ctest -R '^theron_v1_dungeon_scanout_reference$' --output-on-failure`.
Without the files it is skipped. A supplied hash mismatch fails closed.
No original state, screenshot or game data is distributed here.
