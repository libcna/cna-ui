# Notes for working in this repository

- Read `CONTRIBUTING.md` first; its rules about JavaFX sources and names are binding.
- The sibling repositories (`cna`, `sharp-runtime`, `easy-gl`, `meta-gl`) are read-only from here.
- Build directories: `build` (with CNA) and `build-asan` (without CNA, sanitizers). Do not create others. At most 8 jobs.
- The modules, from bottom to top: `base`, `graphics`, `controls`, `application`, `cna-adapter`. A module knows only those below it.
- Tests need no display. Renderer tests use CNA's SOFTWARE renderer, which never shows a window; to see an example run it with
  `CNA_GRAPHICS_RENDERER=OPENGLES3`, in a private X server (`xvfb-run`) when it is automated.
- After changing public headers regenerate the compatibility table: `tools/api_compat.py <directory with OpenJFX 21 jars>`.
