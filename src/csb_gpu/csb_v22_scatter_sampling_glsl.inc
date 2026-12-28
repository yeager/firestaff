/* Concentrate samples around the closest approach to a nearby flame.
 * The angular coordinate spreads samples by inverse-square importance.
 * Distant rays retain the inexpensive uniform midpoint rule. */
"vec4 scatter_interval(float b,float perpendicular2,float lo,float hi){"
"if(perpendicular2<0.16&&b>lo-0.4&&b<hi+0.4){"
"float radius=sqrt(max(perpendicular2,0.04));"
"float start=atan(lo-b,radius),end=atan(hi-b,radius);"
"return vec4(b,radius,start,end-start);}"
"return vec4(0.0,0.0,lo,hi-lo);}\n"
"float scatter_sample(vec4 interval,int index,out float weight){"
"float u=(float(index)+0.5)/6.0;"
"if(interval.y==0.0){weight=interval.w/6.0;return interval.z+u*interval.w;}"
"float theta=interval.z+u*interval.w;"
"float slope=tan(theta);"
"weight=interval.y*interval.w*(1.0+slope*slope)/6.0;"
"return interval.x+interval.y*slope;}\n"
