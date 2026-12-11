#include "dm1_pc34_native_end_player_m11.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    static M11_GameViewState view;
    int result;

    memset(&view, 0, sizeof(view));
    strcpy(view.bootAssetMd5, "fa6b1aa29e191418713bf2cda93d962e");

    view.dm1Pc34F0446Phase = 2;
    result = M11_PlayDm1Pc34NativeEnd(&view, NULL, 0);
    if (result != 0 || view.dm1Pc34F0446Phase != 2) {
        fprintf(stderr, "FAIL END owner must reject phase 2 without changing it\n");
        return 1;
    }

    view.dm1Pc34F0446Phase = 3;
    result = M11_PlayDm1Pc34NativeEnd(&view, NULL, 0);
    if (result != 0 || view.dm1Pc34F0446Phase != 3) {
        fprintf(stderr, "FAIL END owner must reject missing authenticated media without setting phase 4\n");
        return 1;
    }

    view.dm1Pc34F0446Phase = 4;
    result = M11_PlayDm1Pc34NativeEnd(&view, NULL, 0);
    if (result != 0 || view.dm1Pc34F0446Phase != 4) {
        fprintf(stderr, "FAIL END owner must reject replay after phase 4\n");
        return 1;
    }

    if (M11_PlayDm1Pc34NativeEnd(NULL, NULL, 0) != 0) {
        fprintf(stderr, "FAIL END owner must reject a missing game view\n");
        return 1;
    }

    puts("PASS native PC34 END rejects invalid phase, missing media, replay, and null state");
    return 0;
}
