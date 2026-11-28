# First-time setup: enabling GitHub Actions on your Mine-DS fork

If your Actions tab is empty or shows a "Workflows aren't being run"
banner, do this once:

1. Open your fork on GitHub (e.g.
   `https://github.com/YOUR_USERNAME/mine-ds`)
2. Click the **Settings** tab (the gear icon near the top right of the
   repo, not your account settings).
3. In the left sidebar, click **Actions** → **General**.
4. Under "Actions permissions", select:
   **"Allow all actions and reusable workflows"**
5. Click **Save**.
6. Go back to the **Actions** tab.
7. If you see a yellow banner saying workflows are disabled, click
   **"I understand my workflows, go ahead and enable them"**.
8. Push a commit to the default branch (or use the "Run workflow"
   button on the workflow page) — the build should start within ~10
   seconds.

## How to trigger the workflow manually

If you don't want to push a commit just to test:

1. Go to the **Actions** tab.
2. In the left sidebar, click **Build PSP**.
3. Top right, click **Run workflow** → choose your branch → click
   **Run workflow**.

## What "didn't start" usually means

| Symptom | Fix |
| --- | --- |
| Actions tab is completely empty | Workflow file is not on the default branch. Move `.github/workflows/build-psp.yml` to `main` (or `master`) and push. |
| Yellow banner "Workflows are disabled" | Click "I understand..." in the Actions tab (see step 7 above). |
| Workflow visible but no runs ever appear | Trigger filters don't match your branch. Push to `master`/`main`/`psp-port`, or use the "Run workflow" button. |
| Workflow runs but fails immediately at `Install devkitPro` step | The official `install-devkitpro.sh` script requires `sudo`; on `ubuntu-latest` that's available. If you're using a self-hosted runner, make sure `sudo` works. |
| `make: mipsallegrex-elf-gcc: Command not found` | PATH wasn't picked up — check that the "Add devkitPro to PATH" step ran without errors. |
| Build succeeds but no `EBOOT.PBP` artifact | `pack-pbp` not installed. The workflow falls back to a bare `.elf`. Install `psp-packer` via dkp-pacman if you need PBP. |

## Quick sanity check before pushing

If you want to verify the portkit is laid out correctly, run this in
your local Mine-DS checkout:

```sh
test -f .github/workflows/build-psp.yml && echo "workflow OK" || echo "workflow MISSING"
test -f Makefile.psp && echo "makefile OK" || echo "makefile MISSING"
test -f psp_compat/libnds_compat.h && echo "shim header OK" || echo "shim MISSING"
test -f psp_compat/libnds_compat.c && echo "shim source OK" || echo "shim source MISSING"
test -f source_patches/smoke.cpp && echo "smoke OK" || echo "smoke MISSING"
test -f source_patches/main_psp.cpp && echo "entry OK" || echo "entry MISSING"
```

All six should say "OK". If any say "MISSING", you haven't copied the
portkit files into the right place — go back to the README and redo the
`cp` commands.
