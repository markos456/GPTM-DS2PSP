# Mine-DS -> PSP port plan

## Overview

This port uses PSPDEV/PSPSDK. The `libnds_compat` shim maps part of the
libnds API to PSP equivalents or temporary stubs; it is not a complete port.

## Smoke target

The smoke target is intended to compile a small PSP executable using
`psp-gcc`, PSPSDK headers/libraries, the compatibility shim, and the EBOOT
packaging tools. A successful smoke build verifies the build environment
and packaging path only. It does not prove that Mine-DS itself is playable.

## Remaining port work

1. **3D rendering** — replace the NDS rendering path with a PSP GE renderer.
2. **2D UI** — adapt the dual-screen UI to the PSP's single display.
3. **Touch UX** — replace touchscreen interactions with an analog-stick cursor.
4. **Sound** — replace NDS sound playback with PSPSDK audio APIs and converted assets.
5. **Filesystem** — map NitroFS assets to files available on the PSP memory stick.
6. **Networking** — optional; replace NDS Wi-Fi APIs or omit multiplayer.

## CI workflow

1. Check out this portkit and upstream Mine-DS.
2. Apply the compatibility shim and PSP entry-point source.
3. Build inside the official `pspdev/pspdev:latest` container.
4. Build and upload the smoke-test `EBOOT.PBP`.
5. Attempt the full Mine-DS build separately as best-effort.

A successful smoke test is a toolchain check, not a finished game port.
