    /* Half-resolution cache centers lie on scene texel boundaries.
     * Hardware nearest filtering can pick a different row from the
     * integer slope stencil. Use one cell for both. */
    "ivec2 contact_cell(vec2 coord,ivec2 size){"
    "return clamp(ivec2(coord*vec2(size)),ivec2(0),size-1);}\n"
    "float contact_occlusion(sampler2D depth_map,ivec2 ds,ivec2 dc,float center){"
    "if(center>=0.9999)return 0.0;"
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

    "vec2 contact_sample(sampler2D depths,vec2 coord){"
    "ivec2 ds=textureSize(depths,0),dc=contact_cell(coord,ds);"
    "float center=texelFetch(depths,dc,0).r;"
    "return vec2(contact_occlusion(depths,ds,dc,center),center);}\n"

    "float contact_resolve(sampler2D depths,sampler2D cache,vec2 coord,bool enabled){"
    "ivec2 ds=textureSize(depths,0),dc=contact_cell(coord,ds);"
    /* A scene-resolution cache has an exact value for this cell.
     * Native half-resolution caches still require depth validation. */
    "if(enabled&&all(equal(textureSize(cache,0),ds)))return texelFetch(cache,dc,0).r;"
    "float center=texelFetch(depths,dc,0).r;"
    "float scale=max(fwidth(center),0.00005);"
    "if(center>=0.9999)return 0.0;"
    "if(enabled){vec2 cached=texture(cache,coord).rg;"
    "if(abs(cached.y-center)<=min(0.0005,max(0.00005,scale*2.0)))return cached.x;}"
    "return contact_occlusion(depths,ds,dc,center);}\n"
