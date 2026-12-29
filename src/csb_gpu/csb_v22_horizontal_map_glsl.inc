/* Convert view-relative X/Z to the source map's east/south axes. The
 * shared PBR textures repeat every four map squares and use GL_REPEAT.
 * The F31 tint uses the canonical source-camera projection. */
"vec2 horizontal_map_uv(vec3 pos,vec3 pose){"
"vec2 q=pos.xz;vec2 m;"
"if(pose.z<0.5)m=vec2(q.x,q.y);"
"else if(pose.z<1.5)m=vec2(-q.y,q.x);"
"else if(pose.z<2.5)m=vec2(-q.x,-q.y);"
"else m=vec2(q.y,-q.x);"
"return (pose.xy+m)*0.25;}\n"
