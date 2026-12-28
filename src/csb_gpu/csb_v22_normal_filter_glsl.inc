    /* Filtered tangent-space normals shorten when their directions vary
     * within a mip footprint. Add bounded variance to GGX alpha squared
     * before converting back to perceptual roughness. Source atlas and
     * unmipped materials pass length 1 and retain their original response. */
    /* Each RGBA8 channel rounded to the nearest byte can differ by
     * 1/255 after decoding to [-1,1]. Use the largest plausible length
     * so rounding alone cannot make a uniform normal map look rough. */
    "float filtered_normal_length(vec3 encoded){"
    "vec3 upper=abs(encoded*2.0-1.0)+vec3(1.0/255.0);"
    "return min(1.0,length(upper));}"
    "float filtered_roughness(float rough,float normal_length){"
    "if(normal_length>=1.0)return rough;"
    "float variance=clamp((1.0-normal_length)/max(normal_length,0.5),0.0,0.25);"
    "float alpha=rough*rough;"
    "return sqrt(sqrt(min(alpha*alpha+variance,1.0)));}\n"

    /* A grazing pixel covers a long, narrow region. The material sampler
     * filters along its major axis, so retain detail resolved across the
     * minor axis up to the sampler's anisotropy limit. */
    "float ceiling_pixel_footprint(vec3 dx,vec3 dy,float anisotropy){"
    "float a=dot(dx,dx),b=dot(dy,dy),c=dot(dx,dy);"
    "float major=sqrt(max(0.0,0.5*(a+b+sqrt((a-b)*(a-b)+4.0*c*c))));"
    "float minor=length(cross(dx,dy))/max(major,1e-8);"
    "return max(minor,major/max(anisotropy,1.0));}\n"
    /* The 2K CSB grain mixes in 30% of a 512-cell diagonal octave.
     * Its weighted frequency relative to the 256-cell grid is about
     * 0.70 + 0.30 * 2 * sqrt(2). Filter color and slope together. */
    "float ceiling_grain_footprint(vec3 dx,vec3 dy,float anisotropy,int resolution){"
    "float size=ceiling_pixel_footprint(dx,dy,anisotropy);"
    "return resolution>=2048?size*1.55:size;}\n"
    /* Reduce unresolved tangent slopes as the effective footprint grows. */
    "vec3 ceiling_filtered_normal(vec3 n,float footprint){"
    "n.xy*=mix(1.0,0.12,smoothstep(0.001,0.008,footprint));"
    "return normalize(n);}\n"
