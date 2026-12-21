# 9. Text positions are UTF-8 byte offsets

Status: accepted

## Context

JavaFX counts UTF-16 units because Java strings do.

## Decision

Text is `std::string` in UTF-8 and positions are byte offsets at character boundaries.

## Consequences

Positions work directly with `std::string`. Ported code that calculates with positions of non-ASCII text needs a look.
