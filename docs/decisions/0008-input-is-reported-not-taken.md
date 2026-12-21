# 8. The game asks whether input was used

Status: accepted

## Context

A game reads input as state; a component cannot remove a key press from it.

## Decision

`processInput()`, `wantsMouse()` and `wantsKeyboard()`. Embedded scenes take the focus only after a click.

## Consequences

The game has to ask. Forgetting it is visible at once and does no harm to the user interface.
