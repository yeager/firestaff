/* The moving water of the Medusa fountain, shared by DM1 and CSB Modern.
 * tools/add_dm1_fountain_water.py made the surface and the stream and painted
 * them as they are at time zero. Keep the numbers here equal to those there.
 *
 * page: place in the detail maps, 0 to 1. pageX, pageY, placeX, placeY: how
 * the page and the place in the room change from pixel to pixel. Every speed
 * is a multiple of 0.1 radians a second, so a clock that wraps at 20 pi
 * seconds does not jump. The linear color has the gain of the mesh left out. */
"bool fountainWater(vec2 page){\n"
" return all(greaterThan(page,vec2(0.0535,0.0585)))&&all(lessThan(page,vec2(0.3015,0.2715)))||\n"
"        all(greaterThan(page,vec2(0.3085,0.0885)))&&all(lessThan(page,vec2(0.3465,0.2515)));}\n"
"vec3 fountainWaterColor(vec2 page,vec2 pageX,vec2 pageY,vec3 placeX,vec3 placeY,float time,inout vec3 n){\n"
" const float depths[9]=float[9](0.03,0.12,0.20,0.28,0.32,0.36,0.40,0.425,0.445);\n"
" const float widths[9]=float[9](0.475,0.475,0.445,0.405,0.365,0.325,0.24,0.14,0.06);\n"
" const vec3 deep=vec3(0.0030,0.0105,0.0160),light=vec3(0.055,0.080,0.088),foam=vec3(0.110,0.125,0.120);\n"
" if(page.x>0.305){\n"
"  float turn=6.2831853*(page.x-0.310)/0.035,fall=(page.y-0.090)/0.160;\n"
"  float streak=0.5+0.5*sin(3.0*turn+9.0*fall-23.0*time+1.7*sin(17.0*fall-43.0*time));\n"
"  return mix(mix(light,deep,0.75),foam,clamp(streak*streak+2.0*max(0.0,fall-0.8),0.0,1.0));}\n"
/* Across the basin, and out from the wall. */
" float side=2.0*(page.x-0.055)/0.245-1.0,z=0.03+0.415*(page.y-0.060)/0.210,w=0.06,bend=0.0;\n"
" for(int i=0;i<8;i++)if(z<depths[i+1]){bend=(widths[i+1]-widths[i])/(depths[i+1]-depths[i]);\n"
"  w=widths[i]+bend*(z-depths[i]);break;}\n"
" float x=w*side;vec2 away=vec2(x,z-0.262);float reach=max(length(away),0.0001);\n"
/* Rings run out from the stream through small waves of the basin. */
" float ring=62.0*reach-13.0*time,fade=0.0045*exp(-6.0*reach);\n"
" vec2 rise=away/reach*fade*(-62.0*sin(ring)-6.0*cos(ring));\n"
" rise+=0.0014*(vec2(17.0,41.0)*cos(17.0*x+41.0*z+1.9*time)+vec2(13.0,-53.0)*cos(13.0*x-53.0*z+1.3-2.3*time)+\n"
"  vec2(29.0,23.0)*cos(29.0*x+23.0*z+0.4+2.9*time));\n"
/* The way across and the way out, from how the place changes on the screen. */
" vec2 gx=vec2(0.0,pageX.y*0.415/0.210),gy=vec2(0.0,pageY.y*0.415/0.210);\n"
" gx.x=2.0*w*pageX.x/0.245+bend*side*gx.y;gy.x=2.0*w*pageY.x/0.245+bend*side*gy.y;\n"
" float area=gx.x*gy.y-gx.y*gy.x;\n"
" vec3 across=(placeX*gy.y-placeY*gx.y)*sign(area),front=(placeY*gx.x-placeX*gy.x)*sign(area);\n"
" across.y=front.y=0.0;\n"
" if(dot(across,across)>0.0&&dot(front,front)>0.0)\n"
"  n=normalize(vec3(0.0,1.0,0.0)-normalize(across)*rise.x-normalize(front)*(rise.y-0.0747));\n"
" float glint=pow(clamp(6.0*rise.y+0.6*rise.x,0.0,1.0),1.6);\n"
" return mix(mix(deep,light,min(0.06+glint,1.0)),foam,clamp(1.15-reach/0.030,0.0,1.0));}\n"
