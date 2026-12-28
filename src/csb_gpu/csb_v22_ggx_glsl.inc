/* Exact separable Smith GGX masking, matching the BRDF LUT integration. */
"float ggx_smith_g1(float cosine,float alpha2){"
"float c=clamp(cosine,0.0,1.0);"
"return 2.0*c/(c+sqrt(alpha2+(1.0-alpha2)*c*c));}\n"
"float ggx_smith_g(float nl,float nv,float alpha2){"
"return ggx_smith_g1(nl,alpha2)*ggx_smith_g1(nv,alpha2);}\n"
