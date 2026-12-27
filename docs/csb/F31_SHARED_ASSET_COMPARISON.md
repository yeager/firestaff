# CSB F31 shared asset comparison

ReDMCSB DEFS.H M612 and DUNVIEW.C F0115 identify the native object
graphics in the range G498–G583. The local comparison tool decodes those
CSB rasters and searches the supplied DM1 FM Towns container for equal
dimensions and indexed pixels. It handles the legacy DM1 container and
the CSB 0x8001 container separately and uses the existing CSB IMG2 decoder.

Build the tool outside the checkout, using the local CSB decoder.

```sh
cc -std=c11 -O2 -Wall -Wextra -Werror -Iinclude \
  tools/compare_csb_fmtowns_assets.c \
  src/csb/csb_v1_fmtowns_graphics_dat.c -o /path/to/compare-csb-f31
/path/to/compare-csb-f31 --self-test
/path/to/compare-csb-f31 /path/to/DM1/GRAPHICS.DAT /path/to/CSB/GRAPHICS.DAT
```

With the local English and Japanese F31 files, each of the four language
pairings matched 67 of 86 CSB object graphics. Examples include CSB G533
and DM1 G395, CSB G534 and DM1 G396, and CSB G538 and DM1 G400.
The self-test and English comparison also passed with AddressSanitizer
and UndefinedBehaviorSanitizer.

This comparison establishes equality of decoded indices only. It does
not compare active palettes, object semantics, animation, geometry, or
other platforms. Multiple matching records may exist. Check the source
object mapping and the intended material before reusing a model.
The remaining 19 graphics need separate inspection. The
[Greatstone CSB graphics index](http://greatstone.free.fr/dm/g_csb.html)
can help locate platform references. The tool uses only the locally
supplied game files and downloads no artwork.
