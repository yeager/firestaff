/* F31 F0098/F0674 copies 224x97 floor and 224x39 ceiling viewport
 * rasters once, including their painted perspective. Modern projects their
 * tint in viewport space while retaining world-space PBR coordinates.
 * Outside the central 224:136 view, reflect horizontally at the source edge.
 * Clamp vertically to the corresponding raster at its horizon. */
"vec2 horizontal_tint_uv(vec2 frag,vec2 extent,vec4 rect,int ceiling,int flipped){"
"vec2 screen=frag/extent;"
"float x=(screen.x-0.5)*extent.x/(extent.y*(224.0/136.0))+0.5;"
"x=1.0-abs(mod(x,2.0)-1.0);if(flipped!=0)x=1.0-x;"
"float y=ceiling!=0?(screen.y*136.0-97.0)/39.0:screen.y*136.0/97.0;"
"vec2 p=clamp(vec2(x,y),0.0,1.0);"
"return mix(rect.xy,rect.zw,p);}\n"
