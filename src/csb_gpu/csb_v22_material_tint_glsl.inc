/* Keep source masonry and iron colors under their authored palette.
 * The shared map supplies fine luminance detail and retains a little of
 * its color. Unmasked materials keep the previous shared-map weighting. */
"vec3 shared_material_tint(vec3 stone,vec3 source,int layer,int masked){"
"vec3 weights=vec3(0.2126,0.7152,0.0722);"
"float source_luma=dot(source,weights);"
"vec3 tint=mix(vec3(1.0),source/max(source_luma,0.001),"
"smoothstep(0.01,0.08,source_luma));"
"float palette_weight=masked!=0?0.9:(layer<3?0.9:0.35);"
"float gain=layer==0&&masked!=0?clamp(pow(source_luma/0.344,1.35),0.25,2.2):"
"layer==2&&masked!=0?clamp(source_luma/0.32,0.3,1.2):"
"min(1.0,source_luma/0.344);"
"return mix(stone,dot(stone,weights)*tint,palette_weight)*gain;}\n"
