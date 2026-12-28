/* Approximate the visible cone of the environment for a GGX lobe.
 * Normalize at full visibility so unoccluded materials retain their
 * original reflection response. */
"float specular_occlusion(float nv,float ao,float rough){"
"if(ao>=0.99999)return 1.0;if(ao<=0.0)return 0.0;"
"float exponent=exp2(-16.0*rough-1.0);"
"float full=pow(max(nv+1.0,1e-4),exponent);"
"float visible=pow(max(nv+ao,1e-4),exponent)-1.0+ao;"
"return clamp(visible/max(full,1e-4),0.0,1.0);}\n"
