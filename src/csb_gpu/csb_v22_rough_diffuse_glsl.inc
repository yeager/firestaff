/* Oren-Nayar diffuse response. The bounded slope variance is derived
 * from the material roughness. Blend with Lambert for source readability. */
"float rough_diffuse(vec3 n,vec3 v,vec3 l,float rough,float strength){"
"float nv=max(dot(n,v),0.0),nl=max(dot(n,l),0.0);"
"float variance=0.36*rough*rough;"
"float a=1.0-0.5*variance/(variance+0.33);"
"float b=0.45*variance/(variance+0.09);"
"float azimuth=max(dot(v,l)-nv*nl,0.0);"
"float response=a+b*azimuth/max(max(nv,nl),0.001);"
"return mix(1.0,response,strength);}\n"
