#include "csb_native_rest_pointer.h"
#include <stdio.h>
#define CHECK(e) do { if (!(e)) { fprintf(stderr,"FAIL line %d\n",__LINE__); ++failures; } } while (0)
int main(void) {
    int failures = 0;
    /* Atari C007 is (0,33), with C002 owning right clicks. */
    CHECK(csb_native_rest_pointer_wakes(1,0,33,0,33,2));
    CHECK(csb_native_rest_pointer_wakes(1,0,33,223,168,1));
    CHECK(!csb_native_rest_pointer_wakes(0,0,33,224,168,2));
    CHECK(csb_native_rest_pointer_wakes(1,0,33,319,199,1));
    CHECK(csb_native_rest_pointer_wakes(1,48,33,48,33,2));
    CHECK(csb_native_rest_pointer_wakes(1,48,33,271,168,2));
    CHECK(!csb_native_rest_pointer_wakes(1,48,33,272,168,2));
    CHECK(!csb_native_rest_pointer_wakes(1,48,33,0,0,2));
    CHECK(csb_native_rest_pointer_wakes(1,48,33,0,0,1));
    CHECK(csb_native_rest_pointer_wakes(1,48,33,319,199,1));
    CHECK(!csb_native_rest_pointer_wakes(1,48,33,320,199,1));
    CHECK(!csb_native_rest_pointer_wakes(0,48,33,0,0,1));
    CHECK(csb_native_rest_pointer_wakes(0,48,33,48,33,1));
    CHECK(csb_native_rest_pointer_wakes(0,48,33,271,168,1));
    CHECK(csb_native_rest_pointer_wakes(0,0,31,223,166,2));
    CHECK(!csb_native_rest_pointer_wakes(0,0,31,224,166,2));
    CHECK(!csb_native_rest_pointer_wakes(0,48,33,48,33,0));
    /* Keyboard ownership is independent of pointer wake geometry. */
    CHECK(csb_native_rest_atari_ignores_host_keys(1,1,1,0,0,0));
    CHECK(!csb_native_rest_atari_ignores_host_keys(0,1,1,0,0,0));
    CHECK(!csb_native_rest_atari_ignores_host_keys(1,0,1,0,0,0));
    CHECK(!csb_native_rest_atari_ignores_host_keys(1,1,0,0,0,0));
    CHECK(!csb_native_rest_atari_ignores_host_keys(1,1,1,1,0,0));
    CHECK(!csb_native_rest_atari_ignores_host_keys(1,1,1,0,1,0));
    CHECK(!csb_native_rest_atari_ignores_host_keys(1,1,1,0,0,1));
    return failures != 0;
}
