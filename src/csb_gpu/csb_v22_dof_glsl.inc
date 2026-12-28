/* Recover distance along the camera axis from a perspective depth sample.
 * projection_z contains A, B, C, D in clip_z=A*z+B and clip_w=C*z+D. */
"float dof_distance(float depth,vec4 projection_z){"
"float ndc=depth*2.0-1.0;"
"float denominator=ndc*projection_z.z-projection_z.x;"
"if(abs(denominator)<1e-6||abs(projection_z.z)<1e-6)return -1.0;"
"float z=(projection_z.y-ndc*projection_z.w)/denominator;"
"float camera_z=-projection_z.w/projection_z.z;"
"return abs(z-camera_z);}\n"
/* Thin-lens pupil radius in source-square units, f / (2 * f-number).
 * At the viewport's 0.65 strength use f/3.2. Full strength opens to f/2.08.
 * The vertical projection already supplies the focal length in pixels. */
"float dof_radius(float distance_to_eye,float focus,float pixels_per_unit,"
"float strength){"
"const float focal=0.025;"
"if(distance_to_eye<=1e-4||focus<=focal||strength<=0.0)return 0.0;"
"float radius=focal*strength/(2.0*2.08);"
"float coc=abs(1.0/distance_to_eye-1.0/focus);"
"return pixels_per_unit*radius*coc/max(1.0-focal/focus,0.1);}\n"
