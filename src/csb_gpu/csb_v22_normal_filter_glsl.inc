    /* Filtered tangent-space normals shorten when their directions vary
     * within a mip footprint. Add bounded variance to GGX alpha squared
     * before converting back to perceptual roughness. Source atlas and
     * unmipped materials pass length 1 and retain their original response. */
    "float filtered_normal_length(vec3 encoded){return length(encoded*2.0-1.0);}"
    "float filtered_roughness(float rough,float normal_length){"
    "if(normal_length>=1.0)return rough;"
    "float variance=clamp((1.0-normal_length)/max(normal_length,0.5),0.0,0.25);"
    "float alpha=rough*rough;"
    "return sqrt(sqrt(min(alpha*alpha+variance,1.0)));}\n"
