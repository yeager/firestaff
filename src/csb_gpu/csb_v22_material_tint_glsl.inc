/* Keep source masonry and iron colors under their authored palette.
 * The shared map supplies fine luminance detail and retains a little of
 * its color. Unmasked materials keep the previous shared-map weighting. */
"vec3 shared_material_tint(vec3 stone,vec3 source,int layer,int masked){"
"vec3 weights=vec3(0.2126,0.7152,0.0722);"
"float source_luma=dot(source,weights);"
"vec3 tint=mix(vec3(1.0),source/max(source_luma,0.001),"
"smoothstep(0.01,0.08,source_luma));"
"float palette_weight=masked!=0?0.9:(layer<3?0.9:0.35);"
"float gain=(layer==0||layer==1)&&masked!=0?clamp(pow(source_luma/0.344,1.35),0.25,2.2):"
"layer==2&&masked!=0?clamp(source_luma/0.32,0.3,1.2):"
"min(1.0,source_luma/0.344);"
"return mix(stone,dot(stone,weights)*tint,palette_weight)*gain;}\n"
/* The source-derived environment contains both neutral masonry and a brown
 * floor. Limit its color cast on near-neutral source walls. */
"vec3 source_masonry_indirect(vec3 source,vec3 light){"
"vec3 w=vec3(0.2126,0.7152,0.0722);"
"float chroma=(max(max(source.r,source.g),source.b)-"
"min(min(source.r,source.g),source.b))/max(dot(source,w),0.02);"
"float adapt=0.82*(1.0-smoothstep(0.02,0.20,chroma));"
"return mix(light,vec3(dot(light,w)),adapt);}\n"
/* Grazing source masonry receives a diffuse bounce as the key light
 * becomes tangential. The source light row controls its strength. */
"float source_masonry_grazing_bounce(float normal_light,float source_light){"
"return 0.80*(1.0-smoothstep(0.15,0.65,max(normal_light,0.0)))*source_light;}\n"
/* F31's intermediate front-wall paintings retain more diffuse light
 * than inverse-square shading alone. Near side paintings and the
 * distant horizon keep their original response. */
"float source_masonry_front_bounce(float depth,float source_light){"
"return (0.60+0.55*smoothstep(0.7,1.3,depth)*"
"(1.0-smoothstep(1.7,2.4,depth)))*source_light;}\n"
/* Side-wall paintings retain a little more light in the middle
 * distance. The narrower lobe preserves the adjacent near and far art. */
"float source_masonry_side_bounce(float depth,float source_light){"
"return 0.30*source_light*smoothstep(0.9,1.4,depth)*"
"(1.0-smoothstep(1.6,2.05,depth));}\n"
/* The source floor raster retains bright near flagstones. Add a
 * restrained diffuse lobe before the distant floor fill takes over. */
"float source_floor_near_bounce(float depth,float source_light){"
"return 0.35*source_light*(1.0-smoothstep(0.7,1.3,depth));}\n"
/* The D3 floor painting retains light beyond the middle floor.
 * Fade the extra lobe before the source horizon, where the original
 * image and the projected world geometry no longer agree precisely. */
"float source_floor_far_bounce(float depth,float source_light){"
"return 0.90*source_light*smoothstep(2.0,2.4,depth)*"
"(1.0-smoothstep(2.8,3.4,depth));}\n"
"float source_masonry_ceiling_bounce(float normal_light,float source_light){"
"return 0.45*source_light+0.4375*source_masonry_grazing_bounce(normal_light,source_light);}\n"
/* Broaden the indirect ceiling lobe at intermediate torch distances.
 * The falloff leaves nearby surfaces and the dark horizon unchanged. */
/* Intermediate F31 ceiling paintings retain more light than the
 * local key and grazing bounce provide. Preserve the near ceiling
 * and fade the extra fill before the dark horizon. */
"float source_ceiling_depth_bounce(float depth,float source_light){"
"return 1.20*source_light*smoothstep(0.7,1.3,depth)*"
"(1.0-smoothstep(1.7,2.4,depth));}\n"
"float source_ceiling_bounce_spread(float distance_to_light){"
"return 1.0+0.8*smoothstep(0.7,1.5,distance_to_light)*"
"(1.0-smoothstep(1.5,2.4,distance_to_light));}\n"
