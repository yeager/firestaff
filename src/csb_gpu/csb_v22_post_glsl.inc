/* Scale display-space limits with vertical resolution. Horizontal resolution
 * may grow independently on ultrawide displays. Keep small render targets
 * within the existing minimum budgets. */
"float post_pixel_scale(float height){return max(1.0,height/1080.0);}\n"
"float post_dof_limit(float height){return 24.0*post_pixel_scale(height);}\n"
"vec2 post_blur_velocity(vec2 velocity,vec2 extent){"
"vec2 pixels=velocity*extent;float magnitude=length(pixels);"
"float limit=8.0*post_pixel_scale(extent.y);"
"return velocity*min(1.0,limit/max(magnitude,1e-6));}\n"
