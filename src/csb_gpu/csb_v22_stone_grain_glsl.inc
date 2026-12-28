/* ReDMCSB DUNVIEW.C F0094:2053-2054, F0095:2214-2218 and
 * F0124:7839-7843 supply the F31 G079 ceiling and G097 wall.
 * Rotate only their Modern rock grain. Orthogonal integer columns
 * preserve the square texel aspect and wrap across whole tiles.
 * The ceiling follows map space, the wall follows its source face. */
"const mat2 ceiling_grain=mat2(3.0,1.0,-1.0,3.0);"
"const mat2 wall_grain=mat2(1.0,-2.0,2.0,1.0);"
/* Bring wall slopes back to the original mortar frame. Remove the
 * frequency multiplier so a finer grain does not steepen the relief. */
"vec2 wall_grain_slope(vec2 slope){"
"return transpose(wall_grain)*slope*inversesqrt(5.0);}\n"
