/* ReDMCSB DUNVIEW.C F0094:2053-2054, F0095:2214-2218 and
 * F0124:7839-7843 supply the F31 G078 floor, G079 ceiling and G097
 * wall. Rotate only the Modern stone textures. Orthogonal integer
 * columns keep square texels and preserve the map's four-square wrap.
 * Horizontal surfaces follow map space. Walls follow the source face. */
"const mat2 floor_grain=mat2(2.0,1.0,-1.0,2.0);"
"const mat2 ceiling_grain=mat2(3.0,1.0,-1.0,3.0);"
"const mat2 wall_grain=mat2(1.0,-2.0,2.0,1.0);"
/* Use the larger projected step for both filter axes. This limits
 * stretched floor detail at grazing angles without changing the map's
 * tangent frame or taking extra anisotropic taps. */
"void floor_grain_filter(inout vec2 gx,inout vec2 gy){"
"float width=max(length(gx),length(gy));"
"gx=vec2(width,0.0);gy=vec2(0.0,width);}"
/* Bring wall slopes back to the original mortar frame. Remove the
 * frequency multiplier so a finer grain does not steepen the relief. */
"vec2 wall_grain_slope(vec2 slope){"
"return transpose(wall_grain)*slope*inversesqrt(5.0);}\n"
