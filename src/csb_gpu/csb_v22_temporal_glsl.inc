    "#version 330 core\n"
    "in vec2 uv; out vec4 result;"
    "uniform sampler2D current_hdr,motion_map,history_hdr,history_depth;"
    "uniform float history_weight;\n"
#include "csb_v22_post_glsl.inc"
    /* Scaled scene color is linearly filtered for display. At the
     * temporal grid even a slight subtexel error can import a bright
     * neighbor before the owner checks. Read the current texel exactly. */
    "void main(){ivec2 size=textureSize(current_hdr,0);"
    "ivec2 cell=clamp(ivec2(uv*vec2(size)),ivec2(0),size-1);"
    "vec4 sample_now=texelFetch(current_hdr,cell,0);"
    "vec3 current=sample_now.rgb;float owner=round(sample_now.a);"
    /* Scaled first frames copy scene color without reprojecting. */
    "if(history_weight<=0.0||owner==0.0){result=vec4(current,owner);return;}"
    "vec4 motion=texture(motion_map,uv);"
    "vec2 old_uv=uv+motion.xy;"
    "bool valid=motion.w>0.999&&"
    "all(greaterThanEqual(old_uv,vec2(0.0)))&&"
    "all(lessThanEqual(old_uv,vec2(1.0)));"
    "if(!valid){result=vec4(current,owner);return;}"
    /* Reconstruct bilinear history only from depth-compatible texels.
     * Filtering color before testing depth leaks the other surface into
     * silhouettes during subpixel reprojection. */
    "vec2 position=old_uv*vec2(size)-0.5;"
    "ivec2 base=ivec2(floor(position));vec2 f=fract(position);"
    "bool inside=all(greaterThanEqual(base,ivec2(0)))&&all(lessThan(base+1,size));"
    "float predicted_depth=1.0-motion.z,coverage=0.0;"
    "vec4 accepted=vec4(0.0),depths;"
    "for(int y=0;y<2;y++)for(int x=0;x<2;x++){"
    "ivec2 p=clamp(base+ivec2(x,y),ivec2(0),size-1);"
    "float d=texelFetch(history_depth,p,0).r;depths[y*2+x]=d;"
    "if(abs(d-predicted_depth)<post_history_depth_tolerance("
    "max(d,predicted_depth)))accepted[y*2+x]=1.0;}"
    /* The reprojected depth is at a subpixel position. On a slope
     * it may disagree with every texel center. Recover full history
     * only if the local gradient also predicts all four depths. A
     * bilinear depth match alone could straddle an occluder. */
    "bool complete=all(equal(accepted,vec4(1.0)));"
    "if(!complete&&inside){"
    "vec2 row=mix(depths.xz,depths.yw,f.x);"
    "float interpolated=mix(row.x,row.y,f.y);"
    "if(abs(interpolated-predicted_depth)<post_history_depth_tolerance("
    "max(interpolated,predicted_depth))){"
    "ivec2 q=ivec2(f+0.5);"
    "vec2 slope=post_depth_plane(history_depth,base+q,size,depths[q.y*2+q.x]);"
    "vec4 plane=predicted_depth-dot(slope,f)+vec4(0.0,slope,slope.x+slope.y);"
    "complete=true;"
    "for(int i=0;i<4;i++)if(abs(plane[i]-depths[i])>=post_history_depth_tolerance("
    "max(plane[i],depths[i])))complete=false;}}"
    /* Scene alpha is the maximum owner value (1). Only an all-scene
     * footprint can filter to that value. Actor ranks can interpolate
     * to a different valid rank, so compare those taps individually. */
    "vec3 prior=vec3(0.0);"
    "if(complete&&inside&&owner==1.0){"
    "vec4 filtered=texture(history_hdr,old_uv);"
    "if(filtered.a==1.0){prior=filtered.rgb;coverage=1.0;}}"
    "if(coverage==0.0){for(int y=0;y<2;y++)for(int x=0;x<2;x++){"
    "if(!complete&&accepted[y*2+x]==0.0)continue;"
    "float w=(x==0?1.0-f.x:f.x)*(y==0?1.0-f.y:f.y);"
    "ivec2 p=base+ivec2(x,y);"
    /* Missing previous-viewport taps reduce coverage instead of
     * replicating the edge texel, even when old_uv itself is inside. */
    "if(w>0.0&&(inside||(all(greaterThanEqual(p,ivec2(0)))&&all(lessThan(p,size))))){"
    "vec4 tap=texelFetch(history_hdr,p,0);"
    "if(tap.a==owner){prior+=tap.rgb*w;coverage+=w;}}}}"
    "if(coverage<0.01){result=vec4(current,owner);return;}"
    "prior/=coverage;"
    /* The jitter moves the history by part of a texel in every frame. Linear
     * filtering would blur it again each time, until carved stone and skin are flat.
     * A Catmull-Rom filter keeps it sharp. Nine linear taps read its 4 x 4
     * texels. The color bounds below also remove its overshoot. */
    "if(complete&&coverage>0.999&&all(greaterThan(base,ivec2(0)))&&"
    "all(lessThan(base+2,size))){"
    "vec2 center=vec2(base)+0.5,texel=1.0/vec2(size);"
    "vec2 w0=f*(-0.5+f*(1.0-0.5*f)),w1=1.0+f*f*(1.5*f-2.5);"
    "vec2 w3=f*f*(0.5*f-0.5),w2=1.0-w0-w1-w3,w12=w1+w2;"
    "vec2 at[3]=vec2[3]((center-1.0)*texel,(center+w2/w12)*texel,(center+2.0)*texel);"
    "vec2 weight[3]=vec2[3](w0,w12,w3);"
    "vec4 sharp=vec4(0.0);bool same=true;"
    "for(int y=0;y<3;y++)for(int x=0;x<3;x++){"
    "vec4 tap=texture(history_hdr,vec2(at[x].x,at[y].y));"
    "sharp+=tap*weight[x].x*weight[y].y;same=same&&tap.a==owner;}"
    "if(same)prior=sharp.rgb;}"
    /* The current neighborhood can include an independently lit
     * actor or reactive surface. Neither can supply a bound for this
     * owner's history, even at matching depths. */
    "vec3 lo=current,hi=current;"
    "for(int k=0;k<4;k++){"
    "ivec2 o=k==0?ivec2(1,0):k==1?ivec2(-1,0):k==2?ivec2(0,1):ivec2(0,-1);"
    "vec4 tap=texelFetch(current_hdr,clamp(cell+o,ivec2(0),size-1),0);"
    "if(tap.a==owner){lo=min(lo,tap.rgb);hi=max(hi,tap.rgb);}}"
    "prior=clamp(prior,lo,hi);"
    "result=vec4(mix(current,prior,history_weight*coverage),owner);}\n"
