# Native CD table of contents

The native resolver accepts the supported 19-track, one-file-per-track
CUE layout. It reads a bounded CUE snapshot, resolves local basenames,
and uses actual audio lengths and explicit pregaps to calculate INDEX 01
positions and leadout. WAV and raw CDDA are supported. OGG requires the
optional Vorbis library. Missing or unsupported inputs fail without
changing the output.

Track 02 and Track 19 named by the CUE are authenticated and compared
sector by sector with the media bound to the drive. Audio format and
length are checked. Audio content authentication and filesystem symlink
confinement remain open. The resolver supports stored data-track pregaps declared with INDEX 00/01
when their lengths match the authenticated media. Shared-file CUEs and
postgaps remain unsupported.

CTest compares the resolver against an independent layout calculation
using the original JP and US CUEs and files, and checks malformed CUE rejection.
The result can be passed to the native CD drive and launch handoff.
