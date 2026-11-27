/* main_psp.cpp — entry point for the Mine-DS PSP build.
 *
 * Replaces the libnds main() sequence with the PSP equivalent and then
 * hands off to the Mine-DS title screen. This is the smallest possible
 * entry point: it sets up PSP kernel/display/control, runs the existing
 * Mine-DS initialisation calls, and starts the title screen.
 *
 * Note: many Mine-DS init calls (subBgInit, graphicsInit, init3D, ...)
 * still touch NDS hardware through the shim. They will run as no-ops
 * until those subsystems are replaced with PSP implementations. */

#include <pspkernel.h>
#include <pspdebug.h>
#include "libnds_compat.h"

/* Forward declarations from Mine-DS source files. The compat shim makes
 * the libnds API names available, so existing declarations in the .h
 * files match. */
extern void initFile();
extern void initBlockProperties();
extern void loadConfig(void *cfg);
extern void *getGlobalSettings();
extern void setLanguage(int id);
extern void subBgInit();
extern void setupFont();
extern void graphicsInit();
extern void gradientHandler();
extern void mobHandlerInit();
extern void proceduralBlockUpdateInit();
extern void initSound();
extern void clear_messages();
extern void init3D();
extern void titleScreen();

PSP_MODULE_INFO("mine-ds-psp", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    pspDebugScreenInit();
    pspDebugScreenClear();
    pspDebugScreenPrintf("Mine-DS PSP booting...\n");

    /* This mirrors source/main.cpp's main() sequence, but the NDS-only
     * calls are routed through the compat shim. They will mostly be
     * no-ops until the corresponding PSP backend is wired in. */
    defaultExceptionHandler();
    initFile();
    initBlockProperties();
    loadConfig(getGlobalSettings());   /* may fail silently */

    /* setLanguage(getGlobalSettings()->languageID);  // requires struct */
    subBgInit();
    setupFont();
    graphicsInit();
    irqSet(IRQ_HBLANK, gradientHandler);
    irqEnable(IRQ_HBLANK);
    mobHandlerInit();
    proceduralBlockUpdateInit();
    initSound();
    clear_messages();
    init3D();
    titleScreen();

    /* Mine-DS enters its main loop inside titleScreen() on NDS; on PSP
     * if it returns, fall back to the smoke test pattern so we don't
     * exit silently. */
    for (;;) {
        scanKeys();
        swiWaitForVBlank();
    }
    return 0;
}
