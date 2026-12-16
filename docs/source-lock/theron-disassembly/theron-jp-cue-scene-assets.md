# JP CUE scene assets

The authenticated JP CUE Track 02 ISO has MD5
`62a39bbf43415c9739c41c2481080a49`. Its INDEX 01 starts 224 sectors
after the raw JP BIN's user-data coordinate origin. A raw user-data
coordinate is therefore mapped to the ISO by subtracting
`224 * 2048` bytes. The reader copies only requested source windows
directly from the 2048-byte ISO. It does not construct a raw image or
substitute a BIN identity.

The retained scene commands, compact font and record snapshot require
a complete-image MD5 match. The JP Rev. 1 ISO with a different hash
remains unsupported by this path. The source-lock instruction checks
still apply. Boot retains the bounded results before releasing input.

The regression compares all retained scene fields, font rows and
snapshot fields from the authenticated JP BIN and ISO. It also checks
that a modification outside the retained windows is rejected.
