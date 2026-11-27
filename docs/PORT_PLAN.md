# Mine-DS -> PSP port plan

## TL;DR

This document is the concrete roadmap for porting Mine-DS to PSP.
The `libnds_compat` shim in this portkit gets the source compiling
under devkitPro/devkitPSP in minutes; the real work is replacing
each no-op stub with a real pspsdk implementation, in the order
described below.

## What works out of the box

After dropping `psp_compat/` and `Makefile.psp` into a Mine-DS fork:

- The smoke binary (`make -f Makefile.psp smoke`) builds a real
  `EBOOT.PBP` that runs on PPSSPP and prints "Mine-DS PSP smoke test".
  This proves the devkitPro toolchain, the libnds shim, and the PSP
  control pipeline are wired up.
- The full Mine-DS build (`make -f Makefile.psp all`) attempts every
  `.cpp` under `source/`. Files that don't compile yet are skipped
  with a `[skip]` line; the build keeps going and links what it can.

## What the shim handles (no-op or thin wrapper)

| libnds API used in Mine-DS | Shim behavior |
| --- | --- |
| `keysHeld() / keysDown() / scanKeys()` | Real PSP button sampling via `sceCtrl*`; buttons remapped to NDS key bits |
| `touchRead()` | Synthesised from analog stick position; touch bit set when stick pushed past 0.5 |
| `swiWaitForVBlank()` | `sceDisplayWaitVblankStart()` |
| `dmaCopy*()` | `memcpy` (no PSP GE DMA in this shim) |
| `REG_*` hardware registers | Volatile placeholders, no effect |
| `bgInit/bgInitSub/oamInit` | No-op (NDS 2D tile engine not on PSP) |
| `irqSet/irqEnable` | No-op (no IRQs registered) |
| All `gl*` calls (3D) | No-op; `psp_compat_set_clear` weak-stubbed for `glClearColor` |
| `nitroFSInit/fatInitDefault` | Return 1 (PSP uses host filesystem via stdio) |
| `consoleDemoInit` | `pspDebugScreenInit()` |

## What the shim does NOT handle (must port manually)

1. **3D rendering** — `glBegin/glEnd/glVertex3v16/glColor3b/glPolyFmt`
   are no-ops. To actually see Mine-DS's Minecraft world, replace
   `graphics/3DHandler.cpp` with a PSP GE implementation using
   `sceGuBeginObject`, `sceGuVertex`, `sceGuColor`. This is the single
   largest piece of work.
2. **Background / tile rendering** — `subBgHandler.cpp` uses `bgInitSub`
   for the second screen. PSP has one screen; collapse the sub-screen
   UI onto the main framebuffer.
3. **Touch UX** — 55 call sites. PSP has no touch; replace each
   touch-read + button-check with a cursor model (analog stick moves a
   virtual pointer, CROSS confirms).
4. **Sound** — `initSound()` and `sounds.cpp` use `maxmod` and the NDS
   SSEQ format. PSP uses `sceAudio*`; SSEQ files need converting to
   WAV/AT3.
5. **Wifi multiplayer** — `communications.cpp` and `nifi.cpp` use
   `dswifi`. PSP uses `sceNet*` in ad-hoc mode. Drop or stub for v1.

## Suggested porting order

Each step ends with a runnable binary, so CI can track progress.

1. **Smoke** — done by the shim. Run `make -f Makefile.psp smoke` in
   GitHub Actions. CI should be green at this point.
2. **Stub all subsystems** — comment out the body of every
   `init*()` function in `source/main.cpp` except `initFile()` and
   `loadConfig()`. The PSP entry point (`main_psp.cpp`) calls them all,
   so this gets a "black screen that doesn't crash" binary.
3. **Console + font** — wire `pspDebugScreen` into Mine-DS's
   `fontHandler.cpp` instead of NDS tile fonts. Title screen should
   print text on the PSP.
4. **2D UI buttons** — `graphics/UI.cpp`, `Button.cpp`, `Menu.cpp`
   don't depend on 3D. Replace their tile-based rendering with
   `sceGu*` textured quads. Title screen should render its menus.
5. **Input rewrite** — pick a cursor model and replace all 55 touch
   sites. Recommend `KEY_TOUCH` triggers an on-screen cursor driven by
   the analog stick, CROSS confirms.
6. **3D world render** — this is the big one. Replace `3DHandler.cpp`
   wholesale with a PSP GE renderer. Start with flat-shaded quads (no
   textures) to get a visible world, then add textures from `gfx/`.
7. **Sound** — convert SSEQ to WAV using `psp-vgmstream` or similar,
   wire into `sceAudioSrcOutput`.
8. **Wifi** — optional. Skip for v1.

## Inventory: API call sites in Mine-DS

Run this from a Mine-DS checkout to see every call site:

```sh
grep -rE "\b(gl[A-Z][a-zA-Z]+|REG_[A-Z]+|swiWait|videoBg|consoleDemoInit|\
irqSet|IPC_|dmaCopy|touchRead|scanKeys|keysHeld|keysDown|bgInit|oamInit|\
mm_[a-zA-Z]+|fatInit|nitroFSInit)" source/ | \
  grep -oE "(gl[A-Z][a-zA-Z]+|REG_[A-Z]+|swiWait[A-Za-z]+|videoBg[A-Za-z]*|\
consoleDemoInit|irqSet[A-Za-z]*|IPC_[a-z]+|dmaCopy[A-Za-z]*|touchRead[A-Za-z]*|\
scanKeys|keysHeld|keysDown|bgInit[A-Za-z]*|oamInit[A-Za-z]*|mm_[a-zA-Z]+|\
fatInit[A-Za-z]*|nitroFSInit)" | sort | uniq -c | sort -rn
```

Top entries (call counts):

| API | Calls | Shim status |
| --- | --- | --- |
| `keysHeld` | 36 | implemented |
| `keysDown` | 20 | implemented |
| `dmaCopy`  | 20 | implemented (memcpy) |
| `touchRead` | 16 | implemented (analog stick) |
| `scanKeys` | 10 | implemented |
| `swiWaitForVBlank` | 3 | implemented |
| `glMatrixMode/glLoadIdentity/glInit/...` | ~17 | no-op (port 3DHandler.cpp) |
| `REG_BLDALPHA/BLDCNT/DISPCNT/VCOUNT/BG*` | 5 | placeholder |
| `bgInit/bgInitSub/oamInit` | 4 | no-op |
| `nitroFSInit/fatInitDefault` | 2 | return 1 |

## CI workflow

The included `.github/workflows/build-psp.yml` runs on every push to
`master`/`psp-port` and on PRs. It:

1. Installs devkitPro + devkitPSP in a Docker container.
2. Clones the upstream Mine-DS source.
3. Applies the shim by copying `psp_compat/` and `source_patches/`.
4. Runs `make -f Makefile.psp smoke` — must pass.
5. Runs `make -f Makefile.psp all` — links whatever compiles.
6. Uploads `EBOOT.PBP` and build logs as a GitHub Actions artifact
   (30-day retention).

To use in your own Mine-DS fork:

```sh
git clone https://github.com/MatthewScholefield/mine-ds.git
cd mine-ds
# Apply the portkit files
cp -r /path/to/mine-ds-psp-portkit/psp_compat .
cp -r /path/to/mine-ds-psp-portkit/source_patches .
cp /path/to/mine-ds-psp-portkit/Makefile.psp .
cp -r /path/to/mine-ds-psp-portkit/.github .
# Rewrite the libnds include in every source file
find source -name '*.cpp' -o -name '*.h' | \
  xargs sed -i 's|#include <nds.h>|#include "libnds_compat.h"|g'
# Push to your fork; GitHub Actions takes it from there
git add . && git commit -m "Add PSP portkit (devkitPro + libnds_compat shim)"
git push
```

## Realistic effort estimate

- Step 1 (smoke): **done by this portkit**, 0 effort.
- Steps 2-3 (stub subsystems, console): 1-2 days.
- Step 4 (2D UI): 2-3 days.
- Step 5 (input/cursor): 1 day.
- Step 6 (3D world render): 1-2 weeks (largest piece).
- Step 7 (sound): 2-3 days.
- Step 8 (wifi): optional, 1+ week.

**v1 PSP port (single-player, no wifi, no sound): ~2-3 weeks** of
focused work after the shim is in place.
