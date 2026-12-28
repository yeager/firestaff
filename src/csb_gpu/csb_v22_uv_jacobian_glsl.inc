/* UV derivatives shrink with output resolution. Test the angle between
 * derivative vectors relative to their scale, with a numerical floor. */
"bool valid_uv_jacobian(vec2 dx,vec2 dy){"
"float det=dx.x*dy.y-dx.y*dy.x;"
"float scale=max(abs(dx.x),abs(dx.y))*max(abs(dy.x),abs(dy.y));"
"return abs(det)>max(1e-20,scale*1e-5);}\n"
