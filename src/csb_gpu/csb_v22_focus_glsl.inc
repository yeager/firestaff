/* Each candidate is a pixel center inside a projected upper-body triangle.
 * Compare against the completed scene depth to reject hidden subjects. */
"#version 330 core\n"
"out float result;uniform sampler2D scene_depth;"
"uniform vec4 candidates[128];uniform int candidate_count;"
"void main(){float nearest=2.0;ivec2 size=textureSize(scene_depth,0);"
"for(int i=0;i<candidate_count;i++){vec4 c=candidates[i];"
"ivec2 p=clamp(ivec2(c.xy*vec2(size)),ivec2(0),size-1);"
"float d=texelFetch(scene_depth,p,0).r;"
"if(d<0.99999&&abs(d-c.z)<=c.w)nearest=min(nearest,d);}"
"result=nearest<=1.0?nearest:-1.0;}\n"
