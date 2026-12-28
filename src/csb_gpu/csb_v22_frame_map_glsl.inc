/* Frame returns and lintels use their geometric plane. A front-projected
 * source UV collapses on these faces. Project the material and its tangent
 * frame along the same axes, using derivatives captured before branching. */
"void frame_map_uv(vec3 p,vec3 px,vec3 py,out vec2 uv,out vec2 gx,out vec2 gy){"
"vec3 face=abs(cross(px,py));"
"vec3 axis_u=vec3(1.0,0.0,0.0),axis_v=vec3(0.0,1.0,0.0);"
"if(face.x>face.y&&face.x>face.z)axis_u=vec3(0.0,0.0,1.0);"
"else if(face.y>face.z)axis_v=vec3(0.0,0.0,1.0);"
"uv=vec2(dot(p,axis_u),dot(p,axis_v))*3.2+vec2(0.31,0.17);"
"gx=vec2(dot(px,axis_u),dot(px,axis_v))*3.2;"
"gy=vec2(dot(py,axis_u),dot(py,axis_v))*3.2;}\n"
