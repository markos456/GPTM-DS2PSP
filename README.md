# Mine-DS PSP Portkit

Tools and CI for porting [Mine-DS](https://github.com/MatthewScholefield/mine-ds)
to Sony PSP using the official [PSPDEV](https://github.com/pspdev/pspdev)
toolchain and PSPSDK.

## Build

GitHub Actions checks out Mine-DS, applies this compatibility shim, and
builds inside the official `pspdev/pspdev:latest` container.

For a manual build in a Mine-DS checkout:

```sh
cp -r psp_compat source_patches /path/to/mine-ds/
cp Makefile.psp /path/to/mine-ds/
cd /path/to/mine-ds
find source -type f \( -name '*.cpp' -o -name '*.h' \) -print0 |
  xargs -0 sed -i 's|#include <nds.h>|#include "libnds_compat.h"|g'
make -f Makefile.psp smoke
```

The smoke target checks the PSP compiler, PSPSDK, shim and EBOOT packaging.
The full Mine-DS build is best-effort and is not yet a playable port.

## Toolchain

This project uses PSPDEV/PSPSDK (`psp-gcc`, `psp-g++`, `psp-config`,
`pack-pbp`). It does not use devkitPro's Nintendo toolchains.

## License

The portkit itself is MIT. Mine-DS is GPL-3.0; derivatives of Mine-DS
source code must respect that license.
