/* Convert screen derivatives of projected source luminance into a
 * world-space surface gradient. Bound the slope at sharp source texels. */
"vec3 horizontal_relief_normal(vec3 n,vec3 dpdx,vec3 dpdy,float hx,float hy){"
"float area=dot(dpdx,cross(dpdy,n));"
"if(abs(area)<=1e-10)return n;"
"vec3 grad=(cross(dpdy,n)*hx+cross(n,dpdx)*hy)*(0.025/area);"
"grad*=min(1.0,0.35/max(length(grad),1e-6));"
"return normalize(n-grad);}\n"
