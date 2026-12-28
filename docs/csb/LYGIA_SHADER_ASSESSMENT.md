# LYGIA and CSB Modern

LYGIA offers modular shader functions for several shading languages. The
upstream snapshot reviewed was
[5a0a523](https://github.com/patriciogonzalezvivo/lygia/tree/5a0a52309830c71c67782699d0e92d73f28f42ef).
Its [license](https://github.com/patriciogonzalezvivo/lygia/blob/5a0a52309830c71c67782699d0e92d73f28f42ef/LICENSE.md)
is the Prosperity Public License 3.0.0. It permits noncommercial use and a
30-day commercial trial and requires the license and contributor/source
notices with copies. Firestaff is distributed under MIT. No LYGIA source
is included in the repository.

The upstream [GLSL guide](https://github.com/patriciogonzalezvivo/lygia/blob/5a0a52309830c71c67782699d0e92d73f28f42ef/README_GLSL.md)
requires project-side include resolution. In a private offline smoke
check, recursively expanded GGX and correlated Smith functions and the
ACES tone curve compiled as fragment shaders with Mesa OpenGL 3.3 core
and GLSL 330. This checks compilation only. It does not establish linked
program compatibility, image quality, performance or portability to other
drivers.

CSB Modern already has its own GGX, environment lighting and display
mapping. LYGIA's full PBR entry point also expects its own material and
light abstractions. Replacing the existing shader would require an
adapter and separate visual and performance verification. A local
include resolver alone would add maintenance without changing the
rendered result. Keep the independent CSB shader and revisit reuse only
if a specific missing effect and suitable licensing justify it.
