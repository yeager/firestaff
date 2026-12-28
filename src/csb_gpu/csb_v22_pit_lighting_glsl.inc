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

/* A scattering sample below the floor can see a flame through the same
 * opening as the shaft wall. Other squares are solid at floor height. */
"float pit_scatter_visibility(vec3 p,vec3 light,vec2 shaft_center){"
"if(p.y>=-0.0001)return 1.0;"
"if(any(notEqual(floor(p.xz+vec2(0.5)),shaft_center)))return 0.0;"
"return pit_light_visibility(p,light);}\n"

/* Shaft walls are inset 0.3 from the square center. Descending stair
 * risers also lie below the floor, but follow quarter-square boundaries. */
"bool pit_shaft_surface(vec3 p,vec3 n){"
"if(p.y>=-0.0001||abs(n.y)>0.05)return false;"
"vec2 local=p.xz-floor(p.xz+vec2(0.5));"
"float plane=abs(dot(local,abs(n.xz)));"
"return abs(plane-0.3)<0.001;}"
