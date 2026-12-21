# Third-party notices

CNAUI's own code is licensed under the MIT license. The following components keep their own licenses.

| Component | Used for | How | License |
|---|---|---|---|
| DejaVu Sans, DejaVu Sans Bold | default font | bundled in `third_party/dejavu`, compiled into the library | Bitstream Vera / Arev license, see `third_party/dejavu/LICENSE` |
| stb_image | decoding images | bundled in `third_party/stb` | MIT or public domain, see `third_party/stb/LICENSE` |
| FreeType | glyph outlines and metrics | linked, not bundled | FreeType License (FTL) or GPLv2; CNAUI uses it under the FTL |
| HarfBuzz | text shaping | linked, not bundled | “Old MIT” |
| CNA | window, input, graphics; only the `cnaui::cna` target | linked, not bundled | Ms-PL; it brings further components, see CNA's notices |
| GoogleTest | tests only | from CNA's checkout, not distributed | BSD 3-Clause |

An application that ships a binary has to include the notices of the components in it. FreeType asks for this credit:

> Portions of this software are copyright © The FreeType Project (www.freetype.org). All rights reserved.
