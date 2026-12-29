/* Source square edge contacts. The 0.16-unit radius is a Modern ambient
 * approximation, not an original bitmap or a direct-light shadow. */
"uniform uvec4 contact_tiles[6];\n"
"vec2 contact_wall_distance(vec2 p,uint mask){"
"vec2 d=vec2(10.0);vec2 q=max(abs(p)-vec2(0.5),vec2(0.0));"
"if((mask&1u)!=0u)d.x=min(d.x,length(vec2(p.x+0.5,q.y)));"
"if((mask&2u)!=0u)d.x=min(d.x,length(vec2(p.x-0.5,q.y)));"
"if((mask&4u)!=0u)d.y=min(d.y,length(vec2(q.x,p.y-0.5)));"
"if((mask&8u)!=0u)d.y=min(d.y,length(vec2(q.x,p.y+0.5)));return d;}\n"
"float wall_contact_ao(vec2 position){"
"ivec2 cell=ivec2(floor(position+vec2(0.5)));"
"vec2 local=position-vec2(cell);"
"if(max(abs(local.x),abs(local.y))<0.34)return 1.0;"
"ivec2 side=ivec2(local.x<0.0?-1:1,local.y<0.0?-1:1);"
"vec2 d=vec2(10.0);"
"for(int z=0;z<=1;z++)for(int x=0;x<=1;x++){"
"if((x!=0&&abs(local.x)<0.34)||(z!=0&&abs(local.y)<0.34))continue;"
"ivec2 c=cell+ivec2(x,z)*side;vec2 p=position-vec2(c);"
"if(c.x< -16||c.x>16||c.y< -4||c.y>0)continue;"
"int index=(-c.y)*33+c.x+16;int word=index/8;"
"uint bits=contact_tiles[word/4][word%4];"
"uint mask=(bits>>uint((index%8)*4))&15u;"
"d=min(d,contact_wall_distance(p,mask));}"
/* Independent perpendicular walls occlude more of the ambient hemisphere.
 * Parallel segments share the nearest distance and are not counted twice. */
/* The source floor already carries dark stone joints. Keep the
 * ambient contact restrained so those joints do not double-darken. */
"vec2 visibility=mix(vec2(0.80),vec2(1.0),smoothstep(vec2(0),vec2(0.16),d));"
"return visibility.x*visibility.y;}\n"
/* The same source wall meets the floor and ceiling at Y=0 and Y=1.
 * Fade ambient occlusion over the contact radius on the wall face. */
"float wall_vertical_contact(float y){"
"float distance=min(y,1.0-y);"
"return mix(0.55,1.0,smoothstep(0.0,0.16,distance));}\n"
