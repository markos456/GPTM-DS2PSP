/* libnds_compat.c — runtime backing for the libnds -> pspsdk shim.
 *
 * Implements the psp_compat_* externs declared in libnds_compat.h:
 *   - One-time PSP setup (sceKernel, sceDisplay, sceCtrl, sceGu)
 *   - Per-frame key sampling mirroring libnds's scanKeys/keysHeld API
 *   - TouchPosition shim driven by the PSP analog stick
 *   - VBlank wait driven by sceDisplayWaitVblankStart
 *   - Clear color and console backed by sceDebug and pspDebugScreen
 *
 * License: MIT (same as the portkit). */

#include "libnds_compat.h"

#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspdebug.h>
#include <pspge.h>
#include <pspgu.h>
#include <pspkernel.h>
#include <string.h>

volatile u32 REG_DISPCNT   = 0;
volatile u32 REG_BG0CNT    = 0;
volatile u32 REG_BG2CNT    = 0;
volatile u32 REG_BLDALPHA  = 0;
volatile u32 REG_BLDCNT    = 0;
volatile u32 REG_VCOUNT    = 0;

static SceCtrlData s_ctrl_old;
static SceCtrlData s_ctrl_now;
static u32         s_keys_held;
static u32         s_keys_down;
static u32         s_keys_up;
static int         s_initialised = 0;

/* PSP buttons -> libnds key bits */
static u32 translate_psp_buttons(u32 buttons)
{
    u32 k = 0;
    if (buttons & PSP_CTRL_CROSS)    k |= KEY_A;
    if (buttons & PSP_CTRL_CIRCLE)   k |= KEY_B;
    if (buttons & PSP_CTRL_TRIANGLE) k |= KEY_X;
    if (buttons & PSP_CTRL_SQUARE)   k |= KEY_Y;
    if (buttons & PSP_CTRL_START)    k |= KEY_START;
    if (buttons & PSP_CTRL_SELECT)   k |= KEY_SELECT;
    if (buttons & PSP_CTRL_UP)       k |= KEY_UP;
    if (buttons & PSP_CTRL_DOWN)     k |= KEY_DOWN;
    if (buttons & PSP_CTRL_LEFT)     k |= KEY_LEFT;
    if (buttons & PSP_CTRL_RIGHT)    k |= KEY_RIGHT;
    if (buttons & PSP_CTRL_LTRIGGER) k |= KEY_L;
    if (buttons & PSP_CTRL_RTRIGGER) k |= KEY_R;
    if (buttons & PSP_CTRL_HOLD)     k |= KEY_LID;
    return k;
}

static void ensure_init(void)
{
    if (s_initialised) return;
    pspDebugScreenInit();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    memset(&s_ctrl_old, 0, sizeof(s_ctrl_old));
    memset(&s_ctrl_now, 0, sizeof(s_ctrl_now));
    s_keys_held = s_keys_down = s_keys_up = 0;
    s_initialised = 1;
}

void psp_compat_console_init(void)
{
    ensure_init();
}

void psp_compat_scan_keys(void)
{
    u32 now, old;
    ensure_init();
    s_ctrl_old = s_ctrl_now;
    sceCtrlReadBufferPositive(&s_ctrl_now, 1);
    now  = translate_psp_buttons(s_ctrl_now.Buttons);
    old  = translate_psp_buttons(s_ctrl_old.Buttons);
    s_keys_held = now;
    s_keys_down = now & ~old;
    s_keys_up   = ~now & old;

    /* Touch emulation: if the analog stick is pushed hard, pretend
     * the touchscreen is being touched at a derived screen location.
     * Mine-DS uses touch primarily for inventory / menus, where an
     * analog-stick cursor + CROSS-confirm is the natural PSP UX. */
    if ((s_ctrl_now.Ly > 160 || s_ctrl_now.Ly < 96) ||
        (s_ctrl_now.Lx > 160 || s_ctrl_now.Lx < 96)) {
        s_keys_held |= KEY_TOUCH;
    }
}

u32 psp_compat_keys_held(void) { return s_keys_held; }
u32 psp_compat_keys_down(void) { return s_keys_down; }
u32 psp_compat_keys_up(void)   { return s_keys_up; }

void psp_compat_touch_read(touchPosition *t)
{
    ensure_init();
    if (t) {
        /* Map the analog stick (range 0..255, center 128) to NDS
         * screen coords (256x192). */
        int lx = (int)s_ctrl_now.Lx - 128;
        int ly = (int)s_ctrl_now.Ly - 128;
        t->px = s_ctrl_now.Lx;
        t->py = s_ctrl_now.Ly;
        t->x  = (u16)(128 + lx);  /* 0..256 */
        t->y  = (u16)(96  + ly);  /* 0..192 */
        t->z1 = t->z2 = 0x100;
        t->touch = (s_keys_held & KEY_TOUCH) ? 1 : 0;
    }
}

void psp_compat_wait_vblank(void)
{
    sceDisplayWaitVblankStart();
}

void psp_compat_clear_color(u8 r, u8 g, u8 b, u8 a)
{
    /* NDS uses 5-bit RGB; PSP GE uses 8-bit. Pass through. */
    extern void psp_compat_set_clear(u8 r, u8 g, u8 b, u8 a);
    psp_compat_set_clear(r, g, b, a);
    (void)a;
}

/* Weak default for the clear color so 3DHandler.cpp can link without
 * a full PSP GE backend. The Mine-DS PSP main loop overrides this. */
__attribute__((weak)) void psp_compat_set_clear(u8 r, u8 g, u8 b, u8 a)
{
    (void)r; (void)g; (void)b; (void)a;
}
