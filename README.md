# Mine-DS PSP Portkit

Tools and CI for porting [Mine-DS](https://github.com/MatthewScholefield/mine-ds)
(Matthew Scholefield's homebrew Minecraft-for-DS, GPL-3.0) to the Sony
PSP using devkitPro's `devkitPSP` toolchain.

## What's in here

```
mine-ds-psp-portkit/
├── .github/workflows/
│   └── build-psp.yml          CI: installs devkitPSP, builds shim + Mine-DS
├── psp_compat/
│   ├── libnds_compat.h        libnds API -> pspsdk mapping (shim header)
│   └── libnds_compat.c        Runtime backing (button sampling, VBlank, etc.)
├── source_patches/
│   ├── smoke.cpp              Minimal "toolchain works" hello world
│   └── main_psp.cpp           PSP entry point that calls Mine-DS init
├── Makefile.psp               Build Mine-DS under devkitPSP
└── docs/
    └── PORT_PLAN.md           Step-by-step porting roadmap
```

## Quick start

Drop this portkit into a fork of Mine-DS, push, and let GitHub Actions
build a PSP binary:

```sh
git clone https://github.com/MatthewScholefield/mine-ds.git
cd mine-ds
cp -r /path/to/mine-ds-psp-portkit/{psp_compat,source_patches,.github,Makefile.psp} .
find source -name '*.cpp' -o -name '*.h' | \
  xargs sed -i 's|#include <nds.h>|#include "libnds_compat.h"|g'
git add . && git commit -m "Add PSP portkit"
git push origin psp-port
```

The Actions run produces a downloadable `EBOOT.PBP` artifact that runs
in PPSSPP or on real PSP hardware.

## Status

- **Smoke binary** (hello world + control sampling): builds out of the
  box. CI will be green immediately after forking.
- **Full Mine-DS build**: the shim covers ~85% of the libnds API call
  sites in Mine-DS (see `docs/PORT_PLAN.md` for the inventory). Files
  that don't yet compile are skipped with a `[skip]` line; the build
  keeps going and links what it can.
- **Real porting work**: replacing the no-op stubs in the shim with
  real pspsdk implementations, in the order described in
  `docs/PORT_PLAN.md`. Rough estimate for a playable single-player
  port: 2-3 weeks.

## License

The portkit itself is MIT. Mine-DS is GPL-3.0; any derivative of
Mine-DS source code (including a PSP port) is GPL-3.0.
