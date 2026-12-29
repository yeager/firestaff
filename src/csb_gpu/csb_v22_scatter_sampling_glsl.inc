/* Concentrate samples around the closest approach to a nearby flame.
 * Blend the coordinate transform at the boundary so small camera moves
 * do not abruptly replace all six sample positions. */
"struct ScatterInterval{float center;float radius;float theta;float span;"
"float lo;float extent;float blend;};"
"ScatterInterval scatter_interval(float b,float perpendicular2,float lo,float hi){"
"float outside=max(max(lo-b,b-hi),0.0);"
"if(perpendicular2<0.16&&outside<0.4){"
"float blend=(1.0-smoothstep(0.09,0.16,perpendicular2))*"
"(1.0-smoothstep(0.2,0.4,outside));"
"float radius=sqrt(max(perpendicular2,0.04));"
"float start=atan(lo-b,radius),end=atan(hi-b,radius);"
"return ScatterInterval(b,radius,start,end-start,lo,hi-lo,blend);}"
"return ScatterInterval(0.0,0.0,0.0,0.0,lo,hi-lo,0.0);}\n"
"float scatter_sample(ScatterInterval interval,int index,out float weight){"
"float u=(float(index)+0.5)/6.0;"
"float uniform_t=interval.lo+u*interval.extent;"
"if(interval.blend<=0.0){weight=interval.extent/6.0;return uniform_t;}"
"float theta=interval.theta+u*interval.span;"
"float slope=tan(theta);"
"float angular_t=interval.center+interval.radius*slope;"
/* The derivative of the blended coordinate is the same blend of
 * the uniform and angular Jacobians. */
"float jacobian=interval.radius*interval.span*(1.0+slope*slope);"
"weight=mix(interval.extent,jacobian,interval.blend)/6.0;"
"return mix(uniform_t,angular_t,interval.blend);}\n"
