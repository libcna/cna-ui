# 10. An own default style sheet

Status: accepted

## Context

`modena.css` is part of OpenJFX.

## Decision

The default style sheet is written from scratch. It uses the documented names of colors, so that `-fx-base` or `-fx-accent` in ported style sheets work.

## Consequences

A different look. Style sheets that depend on undocumented parts of a control may not match.
