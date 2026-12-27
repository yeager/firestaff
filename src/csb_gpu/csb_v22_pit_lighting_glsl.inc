/* The Modern shaft is inset 0.2 units from each edge of a source square.
 * Limit indirect light by the visible opening and test direct rays against
 * that opening. The soft edge approximates an extended dungeon light. */
"float pit_indirect_visibility(float depth){"
"float d=max(depth,0.0)/0.6;"
"return 0.25+0.75/(1.0+4.0*d*d);}"
"float pit_light_visibility(vec3 p,vec3 light){"
"if(p.y>=-0.0001)return 1.0;"
"if(light.y<=0.0)return 0.0;"
"vec2 center=floor(p.xz+vec2(0.5));"
"float t=clamp(-p.y/(light.y-p.y),0.0,1.0);"
"vec2 crossing=mix(p.xz,light.xz,t)-center;"
"float edge=max(abs(crossing.x),abs(crossing.y));"
"float softness=0.006+0.025*t;"
"return 1.0-smoothstep(0.3-softness,0.3+softness,edge);}"
