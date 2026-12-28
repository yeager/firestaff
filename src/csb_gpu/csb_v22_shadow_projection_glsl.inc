/* Project a spherical flame onto a vertical wall. Return the horizontal
 * UV radius, vertical world radius and their correlation. */
"vec3 flame_wall_footprint(vec2 ray,vec2 edge,float dy,float radius,float t){"
"float edge_len=max(length(edge),1e-6);"
"float normal_distance=abs(ray.x*edge.y-ray.y*edge.x)/edge_len;"
"float along=dot(ray,edge)/edge_len;"
"float base=radius*(1.0-t);"
"float horizontal=length(ray);"
"float vertical=length(vec2(normal_distance,dy));"
"float ru=base*horizontal/max(normal_distance*edge_len,1e-6);"
"float ry=base*vertical/max(normal_distance,1e-6);"
"float correlation=along*dy/max(horizontal*vertical,1e-6);"
"return vec3(clamp(ru,1e-5,0.25),clamp(ry,1e-5,0.25),"
"clamp(correlation,-0.999,0.999));}\n"
