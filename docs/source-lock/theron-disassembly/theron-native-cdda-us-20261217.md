# US native CD-DA source binding

The original US source is the retained CloneCD CCD/IMG pair from
Dungeon-Master-Therons-Quest_TurboGrafx-CD_EN.zip. The CCD has MD5
e0f4423bae78518365e0760057ad4640. The complete IMG has SHA-256
1f6b0e72019ff0818b1379854fd509ff9f4994ef984d4195511584237bac7de0.
The binder authenticates the CCD and each consumed raw span independently,
and compares every Track 02 user sector with the live authenticated drive.

| Track | INDEX 01 LBA range, end exclusive | Raw span MD5 |
| --- | --- | --- |
| 02 | 3234–6605 | 168bd6a63784e91885df8c47be62ab5a |
| 13 | 101454–109138 | 6e9a05c80a62e57b31262dfadaa2aa02 |
| 17 | 136090–168602 | ab9e3d95b9913de6390af91f78732ca7 |

The first 3221 Track 02 MODE1 user sectors match the established US ISO
identity ceb02343868f80cec899e9b239aff2da. The final 150 sectors of the
CCD Track 02 span precede Track 03 INDEX 01. The source-locked US
$43DA–$4480 CD_PLAY sequence uses BCD $13/$14 and $17/$18. The CCD
Point/PLBA entries establish the distinct US addresses. The pinned Ares
sector and seek model remains the same as the JP implementation.

Use theron_v1_native_cdda_bind_us_clonecd with the original CCD and IMG
paths after binding the US drive and ADPCM DMA. The test reads
FIRESTAFF_THERON_US_CCD and FIRESTAFF_THERON_US_IMG and skips when absent.
No other audio tracks or subchannel behavior are implied.
