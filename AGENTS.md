# Notes for working in this repository

- Read `CONTRIBUTING.md` first; its rules about JavaFX sources and names are binding.
- To continue the work: `HANDOFF.md` has the state, the agreements with the owner, how a step is done and what is open.
  `tools/setup_environment.sh` prepares a clean machine.
- The sibling repositories (`cna`, `sharp-runtime`, `easy-gl`, `meta-gl`) are read-only from here.
- Build directories: `build` (with CNA) and `build-asan` (without CNA, sanitizers). Do not create others. At most 8 jobs
  (`tools/build_target.sh <directory> <target>` builds with `CNAUI_JOBS` jobs, 3 unless set, and prints errors only).
- The modules, from bottom to top: `base`, `graphics`, `controls`, `application`, `cna-adapter`. A module knows only those below it.
- Tests need no display. Renderer tests use CNA's SOFTWARE renderer, which never shows a window; to see an example run it with
  `CNA_GRAPHICS_RENDERER=OPENGLES3`, in a private X server (`xvfb-run`) when it is automated.
- After changing public headers regenerate the compatibility table: `tools/api_compat.py <directory with OpenJFX 21 jars>`.
