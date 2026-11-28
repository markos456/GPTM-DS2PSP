# Building Mine-DS for PSP on Windows 11

This is the fastest path: devkitPro on your PC + one `.bat` file that
does everything else.

## Step 1 — Install devkitPro with devkitPSP

1. Download the devkitPro installer from
   https://github.com/devkitPro/installer/releases
   (file: `devkitProUpdater-3.0.3.exe` or newer).
2. Run it as administrator.
3. When the component selection screen appears:
   - ✅ Check **devkitPSP** (the PSP toolchain + pspsdk)
   - ❌ Uncheck devkitARM (NDS — we have the source, not needed)
   - ❌ Uncheck devkitPPC (GameCube/Wii — not needed)
   - The installer downloads ~700 MB.
4. Default install path: `C:\devkitPro`. Leave it.
5. When it finishes, verify in `cmd`:
   ```cmd
   "C:\devkitPro\devkitPSP\bin\mipsallegrex-elf-gcc.exe" --version
   ```
   You should see something like:
   ```
   mipsallegrex-elf-gcc (GCC) 14.1.0
   ```

## Step 2 — Install PPSSPP

1. Download from https://www.ppsspp.org/downloads.html
2. The Windows installer is straightforward — next, next, finish.
3. We'll use it to run the smoke ELF once it's built.

## Step 3 — Clone Mine-DS and run the build script

Open `cmd` (or PowerShell) and:

```cmd
cd C:\Users\YourName\Documents
git clone https://github.com/MatthewScholefield/mine-ds.git
cd mine-ds
```

Now you need two files in this folder:

1. `mine-ds-psp-portkit.zip` — from this portkit download.
2. `build_psp_windows.bat` — same portkit, just extract this one file.

Easiest way: extract the portkit zip somewhere temporary, then copy
just the `.bat` next to your `mine-ds` folder.

Then double-click `build_psp_windows.bat`. It will:

1. Verify devkitPro is installed.
2. Extract the portkit zip into the current folder.
3. Patch every `#include <nds.h>` to `#include "libnds_compat.h"`.
4. Build `build_psp\smoke.elf` (the toolchain sanity check).
5. Attempt the full Mine-DS build (`make -f Makefile.psp all`).
6. Print the list of compiled `.o` files and ELF binaries.

## Step 4 — Run smoke.elf in PPSSPP

1. Open PPSSPP.
2. File → Load...
3. Navigate to `C:\Users\YourName\Documents\mine-ds\build_psp\`
4. Select `smoke.elf`.
5. You should see:
   ```
   Mine-DS PSP smoke test
   libnds_compat shim loaded OK
   scanKeys + keysHeld exercise:
   frame    0  keys=0x00000000
   frame    1  keys=0x00000000
   ...
   ```
6. Press some buttons on your keyboard (X, O, etc. — PPSSPP maps them
   to PSP controls) — the `keys=0x...` value will change.

If you see this — **the entire chain works**: devkitPro toolchain,
libnds compat shim, PSP runtime, PPSSPP. You're ready to start
porting Mine-DS file by file.

## Step 5 — Iterating on the full build

The smoke build will succeed immediately. The full Mine-DS build will
skip most files with `[skip] source/...cpp (does not yet compile under
PSP)` because:

- Mine-DS uses NDS-specific features (3D hardware, sub-screen,
  touchscreen) that the shim stubs out as no-ops.
- Some headers include other NDS-only headers not covered by the shim.

To make progress, work through `docs/PORT_PLAN.md`:

1. Open the `[skip]` lines in the build output.
2. For each skipped file, run `mipsallegrex-elf-g++ -c ... source\X.cpp`
   directly to see the specific error.
3. Fix the error (usually: add another stub to `libnds_compat.h`,
   or replace an NDS-only call with a pspsdk equivalent).
4. Rerun `make -f Makefile.psp all` — that file moves from `[skip]`
   to `[ok]`.

## Common gotchas on Windows

| Symptom | Fix |
| --- | --- |
| `'mipsallegrex-elf-gcc' is not recognized` | The `.bat` sets PATH, but if you ran `make` directly in another cmd window, you need to set PATH manually: `set PATH=C:\devkitPro\devkitPSP\bin;C:\devkitPro\pspsdk\bin;%PATH%` |
| `make: *** No rule to make target 'smoke'` | You're not in the Mine-DS repo root, or `Makefile.psp` isn't there. `cd` to where the `.bat` ran. |
| PowerShell execution policy error | Run `Set-ExecutionPolicy -Scope CurrentUser RemoteSigned` once, then rerun the `.bat`. |
| `git clone` fails | Mine-DS is public; you don't need a GitHub account. Make sure git is installed (https://git-scm.com/download/win). |
| PPSSPP can't load `smoke.elf` | PPSSPP prefers `.PBP` files. Use `make -f Makefile.psp build_psp/EBOOT.PBP` instead — needs `pack-pbp` from pspsdk. |
| Build is very slow the first time | Yes — devkitPro compiles a 13K LOC C++ codebase. Subsequent builds use the cached `.o` files and are fast. |

## Need help?

Paste the full output of the `.bat` (or the specific error message)
back to me and I'll tell you exactly what to fix.
