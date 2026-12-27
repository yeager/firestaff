# LYGIA shader workflow

The Modern OpenGL renderer uses GLSL 330 core and embeds shader source in C.
GLSL has no portable standard include mechanism. The offline tool
`tools/expand_glsl.py` expands local includes and can emit a C string for
embedding. It preserves comments and preprocessor guards and emits numeric
source IDs for compiler diagnostics. The optional source map records the
corresponding paths relative to the input roots.

For a locally obtained, appropriately licensed LYGIA checkout, a shader
snippet can be prepared with

```sh
python3 tools/expand_glsl.py /path/to/lygia/lighting/common/henyeyGreenstein.glsl \
  -I /path/to/lygia -o /path/to/generated_hg.h --c-symbol lygia_hg \
  --source-map /path/to/generated_hg.json
```

Include the generated header in the C translation unit and concatenate its
string after the shader's `#version` line and before its callers. The tool
expands all includes, including those inside conditional branches. Provide
all required roots with `-I`. Recursive includes and paths outside those
roots are rejected. Standalone shaders must keep their `#version` directive
first. Snippets should not contain a second version directive.

Review the selected function's signature, macro dependencies and GLSL
version before integration. LYGIA's volumetric scattering shader expects
camera and shadow inputs that the Modern renderer does not expose in the
same form. The renderer currently uses its own bounded scattering and GGX
implementation. An expanded snippet alone does not integrate a lighting pass.

LYGIA's [public license](https://github.com/patriciogonzalezvivo/lygia/blob/main/LICENSE.md)
is the Prosperity Public License 3.0.0, which permits noncommercial use and
a 30 day commercial trial. Its separate [Patron License](https://lygia.xyz/license)
requires a qualifying patron subscription and specified notices. Review
the license and notices on each selected file before distributing generated
shader code. No LYGIA source is included in Firestaff by this workflow.
