/* F31 F0098/F0674 copies 224x97 floor and 224x39 ceiling viewport
 * rasters once, including their painted perspective. Modern projects their
 * tint through the canonical camera while retaining world-space PBR.
 * The central 224:136 view retains the source projection.
 * Clamp vertically to the corresponding raster at its horizon. */
"vec2 horizontal_tint_uv(vec2 frag,vec2 extent,vec4 rect,int ceiling,int flipped){"
"vec2 screen=frag/extent;"
"float x=(screen.x-0.5)*extent.x/(extent.y*(224.0/136.0))+0.5;"
"x=1.0-abs(mod(x,2.0)-1.0);if(flipped!=0)x=1.0-x;"
"float y=ceiling!=0?(screen.y*136.0-97.0)/39.0:screen.y*136.0/97.0;"
"vec2 p=clamp(vec2(x,y),0.0,1.0);"
"return mix(rect.xy,rect.zw,p);}\n"

/* Reproject a world point through the canonical F31 camera. The painted
 * G078/G079 rasters are view-relative at the source pose, but Modern's
 * moving camera must see the same point sample the same source texel. */
"vec3 horizontal_reference_frag(vec3 p,mat4 reference,vec2 extent){"
"vec4 clip=reference*vec4(p,1.0);"
"if(clip.w<=0.05)return vec3(0.0);"
"vec2 screen=clip.xy/clip.w*0.5+0.5;"
/* A moving camera can see beyond the painted raster or behind its eye.
 * Fade to world material before the projection becomes singular. */
"float weight=smoothstep(0.05,0.3,clip.w)*smoothstep(-0.04,0.0,screen.y)*"
"(1.0-smoothstep(1.0,1.04,screen.y));"
"return vec3(screen*extent,weight); }\n"

/* Fade the projected source color outside the original aperture. The
 * underlying map space material continues across the entire wide view. */
"float horizontal_source_weight(vec2 frag,vec2 extent){"
"float x=abs((frag.x/extent.x-0.5)*extent.x/(extent.y*(224.0/136.0)));"
"return 1.0-smoothstep(0.5,0.75,x);}\n"

/* Filter projected source tint while leaving world-space PBR detail sharp.
 * The ceiling is stippled and uses a wider kernel than the floor.
 * Clamp every tap to this atlas region, including at the horizon. */
"vec4 horizontal_filtered_tint(sampler2D atlas,vec2 p,vec4 rect,float radius){"
"vec2 d=radius/vec2(textureSize(atlas,0));vec4 sum=vec4(0.0);"
"for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x){"
"float w=(x==0?2.0:1.0)*(y==0?2.0:1.0);"
"sum+=texture(atlas,clamp(p+vec2(x,y)*d,rect.xy,rect.zw))*w;}"
"return sum*(1.0/16.0);}"

/* Exact separable [1,2,1] filtering of bilinear samples at offsets
 * -1, 0, +1 texels. Pair adjacent texels into one linear fetch per
 * quadrant, reducing the floor tint from nine texture reads to four.
 * Requires a linear-filtered atlas and texel-center rectangle bounds.
 * At the rectangle edge, individually clamped taps retain the original
 * kernel weights. */
"vec4 horizontal_floor_tint(sampler2D atlas,vec2 p,vec4 rect){"
"vec2 size=vec2(textureSize(atlas,0)),px=1.0/size;"
"if(any(lessThan(p,rect.xy+px))||any(greaterThan(p,rect.zw-px)))"
"return horizontal_filtered_tint(atlas,p,rect,1.0);"
"vec2 t=p*size-0.5;"
"vec2 base=floor(t),f=fract(t),wl=3.0-2.0*f,wr=1.0+2.0*f;"
"vec2 l=(base-1.0+(2.0-f)/wl+0.5)/size;"
"vec2 r=(base+1.0+f/wr+0.5)/size;"
"vec4 a=texture(atlas,clamp(vec2(l.x,l.y),rect.xy,rect.zw));"
"vec4 b=texture(atlas,clamp(vec2(r.x,l.y),rect.xy,rect.zw));"
"vec4 c=texture(atlas,clamp(vec2(l.x,r.y),rect.xy,rect.zw));"
"vec4 d=texture(atlas,clamp(vec2(r.x,r.y),rect.xy,rect.zw));"
"return (a*wl.x*wl.y+b*wr.x*wl.y+c*wl.x*wr.y+d*wr.x*wr.y)/16.0;}\n"

/* Pair each four-texel kernel into two linear samples per axis.
 * Both kernels keep the first derivative continuous across source texels. */
"vec4 source_spline_tint(sampler2D atlas,vec2 p,vec4 rect,bool stippled){"
"vec2 size=vec2(textureSize(atlas,0)),t=p*size-0.5;"
"vec2 base=floor(t),f=fract(t),f2=f*f,w0,w1,w2,w3;"
/* Reconstruct [1,2,1]/4 at texel centers. Equal even and odd weights
 * cancel alternating stipple at every phase. Their first moment is f,
 * preserving the position of the original stone joints. */
"if(stippled){w0=0.25*(1.0-f)*(1.0-f);w3=0.25*f2;"
"w1=0.5-w3;w2=0.5-w0;}"
"else{vec2 f3=f2*f;w0=pow(1.0-f,vec2(3.0))/6.0;"
"w1=(3.0*f3-6.0*f2+4.0)/6.0;"
"w2=(-3.0*f3+3.0*f2+3.0*f+1.0)/6.0;w3=f3/6.0;}"
"vec2 wl=w0+w1,wr=w2+w3;"
"vec2 l=(base-1.0+w1/wl+0.5)/size;"
"vec2 r=(base+1.0+w3/wr+0.5)/size;"
"vec4 a=texture(atlas,clamp(vec2(l.x,l.y),rect.xy,rect.zw));"
"vec4 b=texture(atlas,clamp(vec2(r.x,l.y),rect.xy,rect.zw));"
"vec4 c=texture(atlas,clamp(vec2(l.x,r.y),rect.xy,rect.zw));"
"vec4 d=texture(atlas,clamp(vec2(r.x,r.y),rect.xy,rect.zw));"
"return a*wl.x*wl.y+b*wr.x*wl.y+c*wl.x*wr.y+d*wr.x*wr.y;}\n"

/* The source wall is reused on distant and oblique faces. Integrate the
 * reconstructed tint over the pixel footprint once it spans multiple
 * source texels. Two-point Gaussian quadrature per screen axis keeps
 * the filter bounded and preserves the center of the painted joints. */
"vec4 wall_source_tint(sampler2D atlas,vec2 p,vec4 rect,vec2 dx,vec2 dy){"
"vec2 size=vec2(textureSize(atlas,0));"
"float footprint=max(length(dx*size),length(dy*size));"
"vec4 center=source_spline_tint(atlas,p,rect,true);"
"float blend=smoothstep(1.25,2.25,footprint);"
"if(blend<=0.0)return center;"
"vec2 a=dx*0.288675135,b=dy*0.288675135;"
"vec4 filtered=source_spline_tint(atlas,p-a-b,rect,true)+"
"source_spline_tint(atlas,p+a-b,rect,true)+"
"source_spline_tint(atlas,p-a+b,rect,true)+"
"source_spline_tint(atlas,p+a+b,rect,true);"
"return mix(center,filtered*0.25,blend); }\n"

"vec4 source_cubic_tint(sampler2D atlas,vec2 p,vec4 rect){"
"return source_spline_tint(atlas,p,rect,false);}\n"

/* A contiguous 5x5 binomial kernel, evaluated with nine bilinear taps.
 * The old spaced taps could retain the ceiling's alternating stipple.
 * The paired weights [1,4,6,4,1]/16 suppress that source pixel pattern
 * while the independent world-space PBR normal supplies fine detail. */
"vec4 horizontal_ceiling_tint(sampler2D atlas,vec2 p,vec4 rect){"
"vec2 d=1.2/vec2(textureSize(atlas,0));vec4 sum=vec4(0.0);"
"for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x){"
"float w=(x==0?6.0:5.0)*(y==0?6.0:5.0);"
"sum+=texture(atlas,clamp(p+vec2(x,y)*d,rect.xy,rect.zw))*w;}"
"return sum*(1.0/256.0);}"

/* Interpolate source color inside one atlas rectangle. Coverage is sampled
 * separately at native texel precision. */
"vec4 source_linear_tint(sampler2D atlas,vec2 p,vec4 rect){"
"vec2 size=vec2(textureSize(atlas,0));"
"vec2 lo=rect.xy*size-0.5,hi=rect.zw*size-0.5;"
"vec2 t=clamp(p*size-0.5,lo,hi);ivec2 a=ivec2(floor(t+0.00001));"
"ivec2 b=min(a+ivec2(1),ivec2(round(hi)));vec2 f=clamp(t-vec2(a),0.0,1.0);"
"return mix(mix(texelFetch(atlas,a,0),texelFetch(atlas,ivec2(b.x,a.y),0),f.x),"
"mix(texelFetch(atlas,ivec2(a.x,b.y),0),texelFetch(atlas,b,0),f.x),f.y);}"

/* G079's broad light gradient survives a four-tap box filter. The
 * bilinear taps cover a 4x4 source-texel footprint, suppressing the
 * alternating stipple before its luminance drives the PBR material.
 * Outside the source aperture, retain the stable material mean. */
"vec3 horizontal_ceiling_source_tint(sampler2D atlas,vec2 p,vec4 rect,vec3 mean,float weight){"
"if(weight<=0.0)return mean;vec2 d=1.5/vec2(textureSize(atlas,0));vec3 sum=vec3(0.0);"
"for(int y=-1;y<=1;y+=2)for(int x=-1;x<=1;x+=2)"
"sum+=texture(atlas,clamp(p+vec2(x,y)*d,rect.xy,rect.zw)).rgb;"
"return mix(mean,sum*0.25,0.75*weight);}" "\n"
