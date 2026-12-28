/* Reverse pose_vertex in csb_v22_tripo_golem.c for material coordinates
 * only. The lean depends on rest height. The lower legs and upper body
 * are rigid and only vertices near the hips need the bounded search. */
"vec3 golem_rest(vec2 yz,vec2 uv,float facing){"
/* G612 stores its exact rest coordinates in the two spare texture
 * components. Only non-front diagnostic poses use the old inverse. */
"if(facing==1.0){vec2 rest=uv-vec2(0.01,0.5);"
"return vec3(rest,0.20*smoothstep(0.40,0.55,rest.x));}"
"vec2 q=yz-vec2(0.45,0);float a=0.55;"
"if(yz.x<=0.40)return vec3(yz,0);"
"if(dot(q,vec2(cos(a),sin(a)))<0.10){"
"float lo=0.0,hi=a;"
"for(int i=0;i<12;i++){"
"a=(lo+hi)*0.5;"
"float y=0.45+dot(q,vec2(cos(a),sin(a)));"
"if(0.55*smoothstep(0.40,0.55,y)>a)lo=a;else hi=a;}"
"a=(lo+hi)*0.5;}"
"vec2 rest=mat2(cos(a),-sin(a),sin(a),cos(a))*q;"
"return vec3(0.45+rest.x,rest.y,a);}"
