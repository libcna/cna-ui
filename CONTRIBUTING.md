# Contributing

## Rules that protect the license

- Do not copy, translate or paraphrase source code of JavaFX/OpenJFX, including its style sheets (`modena.css`), tests and comments.
  OpenJFX is licensed under the GPL with an exception that does not cover derived implementations.
- Describe behaviour from the public API documentation or from watching a JavaFX program run. When a detail is not obvious, say in the
  commit message where it comes from.
- New dependencies need a decision record, a compatible license and an entry in `THIRD_PARTY_NOTICES.md`.

## API

- Names of packages, classes, methods and enumerators are those of JavaFX: `javafx.scene.control.Button` is
  `cnaui::scene::control::Button` in `CNAUI/scene/control/Button.hpp`. Ported programs depend on it.
- When C++ forces a difference, describe it in `docs/api-compatibility/differences.md`, add a rule to
  `tools/api_compat_rules.txt` and run `tools/api_compat.py`.
- Do not add a class or method that does nothing. Leave it out until it works.

## Code

- C++23, four spaces, braces on their own line, `SPDX-License-Identifier: MIT` in the first line of every file.
- Only `modules/cna-adapter` may include CNA headers, and only CNA's public ones. A gap in CNA is described in
  `docs/architecture/cna-integration.md`, not worked around through CNA's internals.
- Behaviour comes with a test. Run `ctest --preset asan` and `ctest --preset default` before you hand in a change.
