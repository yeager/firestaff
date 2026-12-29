/* Fade subpixel displacement continuously. The lower bound still avoids
 * marching for a displacement that cannot be resolved. */
"float wall_parallax_pixel_weight(float pixels){"
"return smoothstep(0.25,1.0,pixels);}\n"
/* A bounded Modern interpretation of the source wall luminance as height.
 * Dark mortar recedes into the stone. The source rectangle remains clamped
 * so the march cannot sample a neighboring atlas image. */
"vec2 wall_parallax_uv(sampler2D atlas,vec2 uv,vec4 rect,vec3 p,vec3 n,"
"vec3 eye,vec3 px,vec3 py,vec2 ux,vec2 uy){"
"vec3 v=normalize(eye-p);float facing=dot(v,n);"
"float fade=(1.0-smoothstep(1.5,3.0,length(eye-p)))*"
"smoothstep(0.18,0.45,facing);"
"if(fade<=0.0)return uv;"
/* A bright first sample has zero height. The original march exits at
 * depth zero and returns the input UV. Avoid its tangent and ray work. */
"vec3 first=textureGrad(atlas,clamp(uv,rect.xy,rect.zw),ux,uy).rgb;"
"if(dot(first,vec3(0.2126,0.7152,0.0722))>=0.20)return uv;"
"float det=ux.x*uy.y-ux.y*uy.x;"
"if(!valid_uv_jacobian(ux,uy))return uv;"
"vec3 t=(px*uy.y-py*ux.y)/det,b=(py*ux.x-px*uy.x)/det;"
"float tl=length(t),bl=length(b);"
"if(tl<1e-5||bl<1e-5)return uv;"
"t/=tl;b/=bl;"
"vec2 ray=vec2(dot(v,t)/tl,dot(v,b)/bl)*"
"(0.012*fade/max(facing,0.18));"
/* Bound the combined horizontal and vertical travel in atlas texels.
 * Longer rays can bridge a narrow mortar groove and produce a sharp
 * split in the otherwise continuous rock texture at an oblique angle. */
"vec2 extent=abs(ray)*vec2(textureSize(atlas,0));"
"ray*=min(1.0,0.25/max(extent.x+extent.y,1e-6));"
/* Skip a march whose projected displacement is below a quarter pixel.
 * The UV Jacobian converts the displacement to screen pixels. */
"vec2 pixels=vec2(ray.x*uy.y-ray.y*uy.x,ux.x*ray.y-ux.y*ray.x)/det;"
"float pixel_weight=wall_parallax_pixel_weight(length(pixels));"
"if(pixel_weight<=0.0)return uv;"
"ray*=pixel_weight;"
"vec2 current=uv,previous=uv;float depth=0.0,old_depth=0.0;"
"float h=1.0,old_h=1.0;"
"for(int i=0;i<6;i++){"
"vec3 c=i==0?first:textureGrad(atlas,clamp(current,rect.xy,rect.zw),ux,uy).rgb;"
"h=1.0-smoothstep(0.06,0.20,dot(c,vec3(0.2126,0.7152,0.0722)));"
"if(depth>=h)break;"
"previous=current;old_depth=depth;old_h=h;"
"current-=ray*(1.0/6.0);depth+=1.0/6.0;}"
"float a=old_h-old_depth,bh=h-depth;"
"float f=clamp(a/max(a-bh,1e-5),0.0,1.0);"
"return clamp(mix(previous,current,f),rect.xy,rect.zw);}"
