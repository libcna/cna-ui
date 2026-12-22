# 16. Accessibility works inside the program only

Status: accepted

## Context

JavaFX applications describe their nodes for people who cannot see them: `setAccessibleText()`, `setAccessibleHelp()`,
`setAccessibleRole()`. Controls of their own override `queryAccessibleAttribute()` and `executeAccessibleAction()`, and tests use the
two methods to examine and drive a user interface. Until now CNAUI had none of these, because CNA has no interface to the
accessibility of a platform (AT-SPI, UI Automation, NSAccessibility), so every such line had to be deleted from a port.

## Decision

- The four properties, the three enumerations and the three methods of `Node` exist with the names of JavaFX. Roles, answers and
  actions follow what JavaFX 21 gives for the same nodes; the tests in `tests/unit/AccessibilityTests.cpp` hold those numbers.
- Nothing is passed on to a platform. `notifyAccessibleAttributeChanged()` has nobody to notify and does nothing; its comment says so.
- The properties of a node are created when one of them is first used, so that the many nodes that are never described pay only
  for a pointer and the role.
- An answer is a `std::any`. The comment of `Node::queryAccessibleAttribute()` and those of the overriding controls name the types.
- Controls are covered step by step; [differences.md](../api-compatibility/differences.md) lists what answers so far.

## Consequences

A port keeps its accessibility code, and a program can examine itself, but a blind user is not helped by it. A bridge to a platform
would need an interface in CNA or a library of its own next to CNA; the answers and actions made here are what such a bridge would
call.
