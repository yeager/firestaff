/* Homogeneous medium transmittance along a nonnegative path length. */
"float atmospheric_transmission(float density,float distance_to_point){"
"return exp(-max(density,0.0)*max(distance_to_point,0.0));}\n"
/* The F31 source viewport ends its horizontal geometry at the back of D4.
 * Fade the last tile into the unlit background at that boundary. */
"float source_horizon_visibility(float forward_distance){"
"return 1.0-smoothstep(3.25,4.5,forward_distance);}\n"
