# CI setup

The workflow uses the official `pspdev/pspdev:latest` Docker image.
You do not need to install PSPDEV on your phone or PC to run GitHub Actions.

1. Open the repository's **Actions** tab.
2. Enable workflows if GitHub asks.
3. Push a commit to `main`, or select **Build PSP → Run workflow**.
4. Open the run and inspect **Build with official PSPDEV container**.
5. Download the artifact at the bottom of the run.

## Expected checks

- `psp-gcc` is available in the PSPDEV container.
- `psp-config --pspsdk-path` returns the PSPSDK path.
- The smoke target compiles and packages a test `EBOOT.PBP`.
- The full Mine-DS source build is attempted separately and may still fail
  while NDS-specific rendering and APIs are being ported.

## Common failures

| Symptom | Next check |
| --- | --- |
| Actions tab is empty | Confirm `.github/workflows/build-psp.yml` is on the default branch and Actions are enabled. |
| Docker pull fails | Retry and inspect the Docker pull error for `pspdev/pspdev:latest`. |
| `psp-gcc: command not found` | Check the PSPDEV image and `/usr/local/pspdev/bin` on PATH. |
| `PSPSDK was not found` | Check `psp-config --pspsdk-path` inside the container. |
| Smoke build fails | Inspect the first compiler or linker error in the smoke step. |
| Full Mine-DS build fails | This is best-effort; inspect the first source error and extend the compatibility shim. |
