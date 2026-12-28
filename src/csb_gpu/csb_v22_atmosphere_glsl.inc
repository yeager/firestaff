/* Homogeneous medium transmittance along a nonnegative path length. */
"float atmospheric_transmission(float density,float distance_to_point){"
"return exp(-max(density,0.0)*max(distance_to_point,0.0));}\n"
