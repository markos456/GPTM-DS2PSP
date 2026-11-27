/* libnds_compat.h — translates the libnds API surface used by Mine-DS
 * into PSP SDK (pspsdk) equivalents.
 *
 * This is a *compatibility shim*, not a complete reimplementation. It
 * covers the API calls Mine-DS actually uses (inventoried from the
 * source tree) so the C++ files compile and link under devkitPSP. Most
 * of the body is no-op or return-default for hardware features that do
 * not exist on the PSP; the real porting work is to progressively
 * replace these stubs with proper pspsdk code.
 *
 * Usage: in each Mine-DS .cpp that does `#include <nds.h>`, change to
 *   #include "libnds_compat.h"
 * either with a sed pass at apply time or by editing the source files.
 *
 * Inventoried usage in Mine-DS (call counts):
 *   keysHeld()           36   scanKeys()           10
 *   keysDown()           20   dmaCopy*             20
 *   touchRead*           16   swiWaitForVBlank      3
 *   glMatrixMode/glLoadIdentity/Init/Viewport/...  ~17 (3D pipeline)
 *   REG_BLDALPHA/BLDCNT/DISPCNT/VCOUNT/BG0CNT      5
 *   bgInit/bgInitSub     2    oamInit               2
 *   nitroFSInit/fatInitDefault 2
 *
 * License: same as the portkit (MIT). */

#ifndef LIBNDS_COMPAT_H
#define LIBNDS_COMPAT_H

#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspdebug.h>
#include <psputility.h>
#include <pspge.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ----- NDS integer / fixed-point types (libnds typedefs) ---------- */
typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int8_t   s8;
typedef int16_t  s16;
typedef int32_t  s32;
typedef uint64_t u64;
typedef int64_t  s64;

typedef u16     uint16;
typedef u32     uint32;
typedef s16     int16;
typedef s32     int32;

/* NDS fixed-point types: 12.4 and 20.12 (v16 = 12-bit fraction). */
typedef s16     v16;
typedef s32     v32;
typedef s32     t16;

/* ----- NDS key codes ---------------------------------------------- */
/* libnds KEY_A == 0x0001, KEY_B == 0x0002, ... KEY_TOUCH == 0x0400
 * PSP has fewer buttons; we map a logical superset so Mine-DS code
 * compiles unchanged. Touch maps to a synthetic bit set when the
 * analog stick is pressed (since PSP has no touch). */
#define KEY_A      (1 << 0)
#define KEY_B      (1 << 1)
#define KEY_SELECT (1 << 2)
#define KEY_START  (1 << 3)
#define KEY_RIGHT  (1 << 4)
#define KEY_LEFT   (1 << 5)
#define KEY_UP     (1 << 6)
#define KEY_DOWN   (1 << 7)
#define KEY_R      (1 << 8)
#define KEY_L      (1 << 9)
#define KEY_X      (1 << 10)
#define KEY_Y      (1 << 11)
#define KEY_TOUCH  (1 << 12)  /* synthetic — set when analog > 0.5 */
#define KEY_LID    (1 << 13)

/* NDS scanKeys() / keysHeld() / keysDown() pattern: libnds samples
 * hardware every frame and exposes a debounced snapshot. We rebind
 * these to a PSP control cache. */
static inline void scanKeys(void) {
    extern void psp_compat_scan_keys(void);
    psp_compat_scan_keys();
}
static inline u32 keysHeld(void) {
    extern u32 psp_compat_keys_held(void);
    return psp_compat_keys_held();
}
static inline u32 keysDown(void) {
    extern u32 psp_compat_keys_down(void);
    return psp_compat_keys_down();
}
static inline u32 keysUp(void) {
    extern u32 psp_compat_keys_up(void);
    return psp_compat_keys_up();
}

/* ----- Touchscreen (NDS) -> analog stick + button (PSP) ----------- */
typedef struct {
    u16 x, y;       /* pixel coords NDS reports, range 0..255 / 0..191 */
    u16 z1, z2;     /* pressure; PSP has none, always 0x100 */
    u16 px, py;     /* raw touchpad coords */
    u8  touch;      /* 1 = touching */
} touchPosition;
static inline void touchRead(touchPosition *t) {
    extern void psp_compat_touch_read(touchPosition *t);
    psp_compat_touch_read(t);
}

/* ----- Hardware register shims ------------------------------------ */
/* libnds accesses the NDS's memory-mapped video registers directly:
 *   REG_DISPCNT, REG_BG0CNT, REG_BLDALPHA, REG_BLDCNT, REG_VCOUNT
 * On PSP these don't exist — the GE is driven through sceGu* commands
 * and the framebuffer lives in VRAM. We expose volatile placeholders
 * so legacy assignments compile, but they have no effect at runtime
 * until a real PSP backend is wired up. */
extern volatile u32 REG_DISPCNT;
extern volatile u32 REG_BG0CNT;
extern volatile u32 REG_BG2CNT;
extern volatile u32 REG_BLDALPHA;
extern volatile u32 REG_BLDCNT;
extern volatile u32 REG_VCOUNT;

/* Register bitfield values libnds uses (subset). */
#define MODE_0_2D       0
#define MODE_5_2D       0
#define DISPLAY_BG0_ACTIVE  (1 << 8)
#define DISPLAY_BG2_ACTIVE  (1 << 10)
#define DISPLAY_BG3_ACTIVE  (1 << 11)
#define BLEND_ALPHA     0x0400
#define BLEND_SRC_BG0   0x0001
#define BLEND_DST_BG2   0x0010

/* ----- VBlank wait ------------------------------------------------- */
static inline void swiWaitForVBlank(void) {
    extern void psp_compat_wait_vblank(void);
    psp_compat_wait_vblank();
}

/* ----- dmaCopy (NDS hardware 2D DMA) -> memcpy -------------------- */
/* NDS uses DMA channels for fast memory copies between VRAM and
 * buffers. On PSP this is a normal memcpy; the GE has its own DMA
 * but the libnds call sites don't need it. */
static inline void dmaCopy(const void *src, void *dst, u32 size) {
    memcpy(dst, src, size);
}
static inline void dmaCopyHalfWords(u8 channel, const void *src, void *dst, u32 size) {
    (void)channel;
    memcpy(dst, src, size);
}
static inline void dmaCopyWordsAsynch(u8 channel, const void *src, void *dst, u32 size) {
    (void)channel;
    memcpy(dst, src, size);
}

/* ----- Background / OAM init (NDS 2D tile engine) ------------------ */
/* NDS has a hardware 2D tile engine; PSP does not. These are no-ops;
 * the real port replaces 2D UI rendering with PSP GE textured quads. */
typedef int bg_state;
static inline int bgInit(int layer, int type, int size, int blank, int base) {
    (void)layer; (void)type; (void)size; (void)blank; (void)base;
    return layer;
}
static inline int bgInitSub(int layer, int type, int size, int blank, int base) {
    (void)layer; (void)type; (void)size; (void)blank; (void)base;
    return layer;
}
static inline void oamInit(u16 *oam, int layer) {
    (void)oam; (void)layer;
}

/* ----- IRQ handling (NDS) -> PSP callback registration ------------- */
#define IRQ_HBLANK  1
#define IRQ_VBLANK  2
#define IRQ_VCOUNT  3
static inline void irqSet(int irq, void (*handler)(void)) {
    (void)irq; (void)handler;
}
static inline void irqEnable(int irq) { (void)irq; }
static inline void irqDisable(int irq) { (void)irq; }

/* ----- NDS 3D GPU (gl* functions) ---------------------------------- */
/* libnds ships an OpenGL-style wrapper around the NDS's 3D hardware.
 * The full API is large; we stub the calls Mine-DS uses so 3DHandler.cpp
 * compiles. Real PSP porting replaces each with a sceGu* equivalent
 * (sceGuBeginObject, sceGuVertex, etc.). */
#define GL_PROJECTION  0x1701
#define GL_MODELVIEW   0x1700
#define GL_BLEND       0x0BE2
#define GL_QUADS       0x0007

typedef u32 GLenum;
typedef u8  GLboolean;
typedef s32 GLint;
typedef u32 GLuint;
typedef s16 GLshort;
typedef s32 GLsizei;
typedef float GLfloat;

static inline void glInit(void)                 { /* sceGuInit in PSP main */ }
static inline void glEnable(GLenum cap)         { (void)cap; }
static inline void glDisable(GLenum cap)        { (void)cap; }
static inline void glViewport(GLint x, GLint y, GLsizei w, GLsizei h) {
    (void)x; (void)y; (void)w; (void)h;
}
static inline void glClearColor(u8 r, u8 g, u8 b, u8 a) {
    extern void psp_compat_clear_color(u8 r, u8 g, u8 b, u8 a);
    psp_compat_clear_color(r, g, b, a);
}
static inline void glClearDepth(u16 d)          { (void)d; }
static inline void glClearPolyID(u8 id)         { (void)id; }
static inline void glMatrixMode(GLenum mode)    { (void)mode; }
static inline void glLoadIdentity(void)         {}
static inline void glPushMatrix(void)           {}
static inline void glPopMatrix(int n)           { (void)n; }
static inline void glOrthof32(float l, float r, float b, float t, float n, float f) {
    (void)l; (void)r; (void)b; (void)t; (void)n; (void)f;
}
static inline void glPolyFmt(u32 fmt)           { (void)fmt; }
static inline void glBegin(GLenum mode)         { (void)mode; }
static inline void glEnd(void)                  {}
static inline void glColor3b(u8 r, u8 g, u8 b)  { (void)r; (void)g; (void)b; }
static inline void glVertex3v16(v16 x, v16 y, v16 z) {
    (void)x; (void)y; (void)z;
}
static inline void glFlush(int flags)           { (void)flags; }
static inline void glFlushf32(void)             {}

#define POLY_ALPHA(n)  ((n) << 8)
#define POLY_CULL_NONE 0

/* ----- File system init (libfat / nitroFS) ------------------------ */
/* On NDS, Mine-DS uses libfat to access the SD card and nitroFS to
 * access files packed inside the .nds ROM. On PSP, we just use the
 * host filesystem directly through stdio. */
static inline int fatInitDefault(void) {
    /* PSP: no setup needed; stdio works on host paths. */
    return 1;
}
static inline int nitroFSInit(const char *rom_path) {
    (void)rom_path;
    /* PSP: we ship files next to EBOOT.PBP; no NitroFS. */
    return 1;
}

/* ----- Misc helpers ----------------------------------------------- */
static inline void consoleDemoInit(void) {
    extern void psp_compat_console_init(void);
    psp_compat_console_init();
}
static inline void defaultExceptionHandler(void) {}

#ifdef __cplusplus
}
#endif

#endif /* LIBNDS_COMPAT_H */
