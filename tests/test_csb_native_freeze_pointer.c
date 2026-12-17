#include "csb_native_freeze_pointer.h"
#include <stdio.h>
#define CHECK(e) do { if (!(e)) { fprintf(stderr,"FAIL line %d\n",__LINE__); ++failures; } } while (0)
int main(void) {
    int failures = 0;
    CHECK(csb_native_freeze_pointer_route(0,0,0,198,2)==1);
    CHECK(csb_native_freeze_pointer_route(0,0,1,199,2)==1);
    CHECK(csb_native_freeze_pointer_route(0,0,2,199,2)==0);
    CHECK(csb_native_freeze_pointer_route(0,0,1,197,2)==0);
    CHECK(csb_native_freeze_pointer_route(0,0,1,199,1)==0);
    CHECK(csb_native_freeze_pointer_route(0,1,1,199,2)==0);
    CHECK(csb_native_freeze_pointer_route(1,0,0,0,2)==1);
    CHECK(csb_native_freeze_pointer_route(1,0,319,199,1)==1);
    CHECK(csb_native_freeze_pointer_route(1,0,320,199,1)==-1);
    CHECK(csb_native_freeze_pointer_route(1,0,0,-1,2)==-1);
    CHECK(csb_native_freeze_pointer_route(1,0,50,50,0)==-1);
    return failures != 0;
}
