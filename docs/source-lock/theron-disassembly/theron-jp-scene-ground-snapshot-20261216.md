# Initial ground reference to scene bounds

The JP $5034 path stores the initial ground word from $503B in
$36/$37. The subsequent scene-record chain uses that handle to
select the first type-2 record. The retained initial-ground lookup
and the JP scene-record snapshot can be joined for a caller-supplied
coordinate and independent stage offset.

The caller authenticates the complete Track 02 image and supplies its exact
MD5 for both the loaded world and the scene snapshot. The adapter accepts
only JP BIN `b7afb338ad31be1025b53f9aff12d73a` and JP CUE ISO
`62a39bbf43415c9739c41c2481080a49`. The string is an identity assertion,
not a new authentication of the world or snapshot. The source snapshot
reader authenticates the image before retaining data. US and the distinct
JP Rev 1 ISO identity are outside this source proof.

The JP CUE ISO starts at BIN sector 224. The focused test authenticates
both images and compares every ISO sector against the corresponding BIN
user-data sector before using the BIN-decoded initial world with the ISO
snapshot. This establishes the association for these two exact images.

An unflagged or out-of-map coordinate, unavailable initial directory,
unsupported chain, invalid record or short destination fails without
writing the result. The receipt includes the initial word and its
ground-table ordinal. This is an initial source lookup. Runtime linked
lists, movement, stage selection and gameplay triggers remain outside
the adapter.
