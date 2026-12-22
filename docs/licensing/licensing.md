# Licensing

CNAUI is licensed under the [MIT license](../../LICENSE).

## Relation to JavaFX

OpenJFX is licensed under the GPL version 2 with the Classpath Exception. CNAUI is an independent implementation of the same *interface*:

- The names and signatures come from the public API documentation and from the public declarations in the released class files, listed by
  `javap`. `tools/api_compat.py` uses nothing else.
- Behaviour comes from the documentation, from published books and from small programs that were run with JavaFX 21 and watched from
  outside (sizes, order of events, notifications). Where a rule has numbers of its own, they were measured in this way and the tests
  hold the measurements: the bounds of stroked shapes (`tests/unit/ShapeTests.cpp`), the sizes of a grid with shares
  (`LayoutTests.cpp`), the bands of the CSS function `derive()` (`CssTests.cpp`, 27 colors with three amounts each), what keys and
  the mouse do (`KeyTests.cpp`) and what lists, properties and animations report (`CollectionTests.cpp`, `AnimationTests.cpp`).
- No OpenJFX source file was used, translated or adapted. That includes `modena.css`; the default style sheet and all icons are original.

Contributions have to follow the same rules, see [CONTRIBUTING.md](../../CONTRIBUTING.md).

“Java” and “JavaFX” are trademarks of Oracle. CNAUI uses the names only to describe compatibility.

## Relation to CNA

CNA is licensed under the Ms-PL. CNAUI contains no CNA code. The Ms-PL lets a larger work use its own license, but source code of CNA has to stay
under the Ms-PL, and its notices have to be kept. The modules other than `cnaui::cna` and `cnaui::cna_media` do not depend on CNA.

## Components

See [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md). This page describes the project's practice and is not legal advice.
