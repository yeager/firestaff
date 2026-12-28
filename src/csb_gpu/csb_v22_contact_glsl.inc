    "float contact_occlusion(sampler2D depth_map,vec2 coord,float center){"
    "if(center>=0.9999)return 0.0;"
    "ivec2 ds=textureSize(depth_map,0);"
    "ivec2 dc=clamp(ivec2(coord*vec2(ds)),ivec2(0),ds-1);"
    /* A projected plane has affine depth. Compare each neighbor against
     * that plane so grazing floors do not occlude themselves. */
    "vec2 slope=post_depth_plane(depth_map,dc,ds,center);"
    "float scale=max(abs(slope.x)+abs(slope.y),0.00005);"
    "float occlusion=0.0;"
    "for(int k=0;k<8;k++){"
    "vec2 direction=k%4==0?vec2(1.0,0.0):"
    "k%4==1?vec2(-1.0,0.0):"
    "k%4==2?vec2(0.0,1.0):vec2(0.0,-1.0);"
    "ivec2 sc=dc+ivec2(direction)*(k<4?1:2);"
    "if(any(lessThan(sc,ivec2(0)))||any(greaterThanEqual(sc,ds)))continue;"
    "float predicted=center+dot(slope,vec2(sc-dc));"
    "float delta=predicted-texelFetch(depth_map,sc,0).r;"
    "occlusion+=smoothstep(0.4,3.0,delta/scale)*"
    "(1.0-smoothstep(0.008,0.04,delta));}"
    "return min(occlusion/8.0,1.0);}\n"

    "float contact_resolve(sampler2D depths,sampler2D cache,vec2 coord,bool enabled){"
    /* When upscaling, every scene texel has a cached result. Use the
     * same texel as the direct kernel. Interpolating the cache can
     * spread a thin shadow even where neighboring depths are equal. */
    "if(enabled){ivec2 size=textureSize(cache,0);"
    "if(all(equal(size,textureSize(depths,0)))){"
    "ivec2 p=clamp(ivec2(coord*vec2(size)),ivec2(0),size-1);"
    "return texelFetch(cache,p,0).r;}}"
    /* Native half-resolution caches still require depth validation. */
    "float center=texture(depths,coord).r;"
    "float scale=max(fwidth(center),0.00005);"
    "if(center>=0.9999)return 0.0;"
    "if(enabled){vec2 cached=texture(cache,coord).rg;"
    "if(abs(cached.y-center)<=min(0.0005,max(0.00005,scale*2.0)))return cached.x;}"
    "return contact_occlusion(depths,coord,center);}\n"
