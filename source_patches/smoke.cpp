/* smoke.cpp — minimal PSP hello world proving the devkitPro toolchain
 * and libnds_compat shim are wired up correctly. CI runs this before
 * attempting the full Mine-DS build so that "toolchain isn't installed"
 * fails are visible before "Mine-DS doesn't compile" fails. */

#include <pspkernel.h>
#include <pspdebug.h>
#include "libnds_compat.h"

PSP_MODULE_INFO("mine-ds-smoke", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    pspDebugScreenInit();
    pspDebugScreenClear();
    pspDebugScreenPrintf("Mine-DS PSP smoke test\n");
    pspDebugScreenPrintf("libnds_compat shim loaded OK\n");
    pspDebugScreenPrintf("scanKeys + keysHeld exercise:\n");
    for (int i = 0; i < 60 * 5; ++i) {  /* ~5 seconds at 60 fps */
        scanKeys();
        u32 k = keysHeld();
        pspDebugScreenSetXY(0, 4);
        pspDebugScreenPrintf("frame %4d  keys=0x%08x", i, k);
        swiWaitForVBlank();
    }
    pspDebugScreenPrintf("\nsmoke test done.\n");
    return 0;
}
