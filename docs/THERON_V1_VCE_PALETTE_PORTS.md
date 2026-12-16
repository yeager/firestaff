# Theron HuC6260 palette ports

The native palette transport implements the address and data ports at
$0402–$0405. Each entry holds nine bits. A high-byte data write or read
advances the address modulo 512. The snapshot exports 512 little-endian
words for the native frame renderer. Initialization clears host state and
does not model hardware power-on contents. Clock control, display timing
and interrupt behavior remain outside this transport.

The stage-2 adapter applies the verified $E0 address and 64-byte TIA payload
from the Track 02 routine. The caller supplies the receipt from the original
media reader and owns dispatch. The adapter leaves other palette entries
unchanged. Its media test checks original JP and US identities and compares
the resulting entries with the existing source decoder.

The native frame adapter combines a stable VDC snapshot with the VCE
palette and converts indexed pixels to 0xAARRGGBB. The private frame
regression uploads the captured palette through the ports and compares
the resulting pixels with both authenticated JP frame surfaces.

The host palette adapter compacts a contiguous 9-bit VCE index frame into
8-bit indices with an exact source-entry mapping. It rejects frames with
more than 256 distinct entries before writing output. The private frame
regression checks the compacted colors against the native RGBA render.
